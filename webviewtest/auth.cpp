#include <stdlib.h>
#include <iostream>
#include "auth.h"
#include "httplib.h"
#include <nlohmann/json.hpp>
#include <curl/curl.h>
#include <sstream>
#include <openssl/rand.h>
#include <stdexcept>
#include "openssl/sha.h"
#include "openssl/evp.h"

std::string generateRandomString(size_t length, const std::string& charset){
    std::string result;
    while(result.size() < length){
        unsigned char randomBytes[64];
        if(RAND_bytes(randomBytes, sizeof(randomBytes))!=1){
            throw std::runtime_error("failed to gen random bytes");
        }
        for (unsigned char byte : randomBytes){ //rejecting whatever creates modulobias
            int limit = 256 - (256 % charset.size());
            if(byte >= limit){
                continue;
            }
            result += charset[byte% charset.size()];
            if(result.size() == length){
                break;
            }
        }
    }
    return result;
}
std::string SpotifyAuth::generatecodeVerifier(){
    const char charset[]=
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz"
        "0123456789-._~"; 

    return generateRandomString(64, charset);
} // wont work for now cuz 256/66 is not disvisible... ill get to it later 
std::string SpotifyAuth::generateCodeChallenge(const std::string& verifier){
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256(reinterpret_cast<const unsigned char*> (verifier.c_str()),
    verifier.length(),hash);
    //base64 encode 256 hash
    unsigned char encoded[EVP_ENCODE_LENGTH(SHA256_DIGEST_LENGTH)];
    int length = EVP_EncodeBlock(encoded, hash, SHA256_DIGEST_LENGTH);
    std::string challenge(reinterpret_cast<char*>(encoded), length);
    //conversion to base64ur
    for(char& c: challenge){
        if(c == '+'){
            c = '-';
        }
        else if(c == '/'){
            c = '_';
        }
    }
    //removep oadding
    while(!challenge.empty()&& challenge.back() == '='){
        challenge.pop_back();

    }
    return challenge;
}
void SpotifyAuth::initializePCKE(){ 
    const char charset[]="ABCDEFGHIJKLMNOPQRSTUVXYZ" "abcdefghijklmnopqrstuvxyz" "0123456789";
    state = generateRandomString(32, charset);
}

SpotifyAuth::SpotifyAuth(const std::string& clientID) : clientID(clientID){
    initializePCKE(); 
}
std::string SpotifyAuth::generateAuthURL(){
    
    CURL* curl = curl_easy_init();
    if(!curl){
        throw std::runtime_error("couldnt initialize libcurl");

    }
    // TEST: "streaming" is the one the web playback sdk needs, the playback-state ones are for the play request
    std::string scope = "streaming user-read-email user-read-private user-modify-playback-state user-read-playback-state";
    auto encode = [&](const std::string& value){ //url encodinbg
        char* escaped = curl_easy_escape(curl,value.c_str(),value.length());

        std::string result = escaped;
        curl_free(escaped);
        return result;
    };
    std::ostringstream url;
    url << "https://accounts.spotify.com/authorize?" // url result
        << "client_id=" << encode(clientID)
        << "&response_type=code"
        << "&redirect_uri=" << encode(redirectURI)
        << "&code_challenge_method=S256"
        << "&code_challenge=" << encode(codechallenge)
        << "&state=" << encode(state)
        << "&scope=" << encode(scope);
    curl_easy_cleanup(curl);
    return url.str();
}
void SpotifyAuth::openAuthpage(){
    std::string url =generateAuthURL();
    // crossplatform link opening (first time lowkey)
    #ifdef _WIN32
        std::string command = "start \"\" \"" +url + "\"";
    #elif __APPLE__
        std::string command = "open \""+ url +"\"";
    #else
        std::string command = "xdg-open \"" + url + "\"";   
    #endif
    int result = std::system(command.c_str());
    if(result!=0){
        throw std::runtime_error("failed to open browser");

    }
}
std::string SpotifyAuth::receiveAuthcode(){
    httplib::Server server;
    std::string authorizationCode;
    bool callbackreceived = false;
    server.Get("/callback", [&](const httplib::Request& req,httplib::Response& res){
        if(!req.has_param("state")){
            res.status = 400;
            res.set_content("missing state parameter", "text/plain");
            return;
        }
        std::string returnedState = req.get_param_value("state");
        if(returnedState != state){ //make sure auth belongs to app
            res.status = 403;
            res.set_content("invalid auth status", "text/plain");
            return;
        }
        if(req.has_param("error")){
            res.status = 400;
            res.set_content("spotify authentication denied", "text/plain");
            callbackreceived = true;
            server.stop();
            return;
        }
        if(!req.has_param("code")){ // tempcode
            res.status = 400;
            res.set_content("missing auth code", "text/plain");
            return;
        }
        authorizationCode = req.get_param_value("code");
        callbackreceived = true;
        res.set_content("spotify auth successful, u can close this window", "text/plain");

        server.stop();
    });
    if(!server.listen("127.0.0.1",8888)){
        throw std::runtime_error("failed to start callback server");

    }
    if(!callbackreceived || authorizationCode.empty()){
        throw std::runtime_error("spotify auth failed");
    }
    return authorizationCode;
} //first pass calback, callbackreceived isnt really good for coordinating state across http handler and serv threads.. ill work on that later
SpotifyToken SpotifyAuth::exchCodeforToken(const std::string& code){
    CURL* curl = curl_easy_init();
    if(!curl){
        throw std::runtime_error("failed to init curl");
    }
    std::string response;   
    auto encode = [&](const std::string& value){
        char* escaped = curl_easy_escape(curl, value.c_str(), value.length()); //url encoding
        if(!escaped){
            throw std::runtime_error("url encode fail");
        }
        std::string result(escaped);
        curl_free(escaped);
        return result;
    };

    std::string postData = "client_id=" + encode(clientID) +
        "&grant_type=authorization_code" +
        "&code=" + encode(code) +
        "&redirect_uri=" + encode(redirectURI) +
        "&code_verifier=" + encode(codeverifier); //url, brings pkce together lowk
    //curl setopt to use this link
    curl_easy_setopt(curl, CURLOPT_URL, "https://accounts.spotify.com/api/token"); 
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, postData.c_str());
    //call back written
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, +[](char* ptr, size_t size, size_t nmemb, void* userdata){
        auto* data = static_cast<std::string*>(userdata);
        data-> append(ptr,size * nmemb);
        return size * nmemb;
    });
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

    CURLcode result= curl_easy_perform(curl);
    long statusCode =0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &statusCode);
    
    curl_easy_cleanup(curl);
    
    if(result !=CURLE_OK){
        throw std::runtime_error("Spotify HTTP request failed");
    }
    if(statusCode != 200){
        throw std::runtime_error("spotify taken exchange failed: " + response);
    }

    auto json = nlohmann::json::parse(response);
    SpotifyToken token;

    token.accessToken = json.at("access_token").get<std::string>();
    token.refreshToken = json.value("refresh_token","");
    token.expiresIn = json.at("expires_in").get<int>();

    return token;
}
SpotifyToken SpotifyAuth::refresh(const std::string& refreshToken){
    CURL* curl = curl_easy_init();
    if(!curl) throw std::runtime_error("failed to init curl");
    char* escaped = curl_easy_escape(curl, refreshToken.c_str(), (int)refreshToken.length());
    std::string postData = "grant_type=refresh_token&client_id=" + clientID + "&refresh_token=" + escaped;
    curl_free(escaped);
    std::string response;
    curl_easy_setopt(curl, CURLOPT_URL, "https://accounts.spotify.com/api/token");
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, postData.c_str());
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 15L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, +[](char* ptr, size_t size, size_t nmemb, void* userdata){
        static_cast<std::string*>(userdata)->append(ptr, size * nmemb);
        return size * nmemb;
    });
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    CURLcode result = curl_easy_perform(curl);
    long statusCode = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &statusCode);
    curl_easy_cleanup(curl);
    if(result != CURLE_OK || statusCode != 200){
        throw std::runtime_error("token refresh failed, http " + std::to_string(statusCode));
    }
    auto json = nlohmann::json::parse(response);
    SpotifyToken token;
    token.accessToken = json.at("access_token").get<std::string>();
    token.refreshToken = json.value("refresh_token", refreshToken); // spotify doesnt always send a new one
    token.expiresIn = json.at("expires_in").get<int>();
    return token;
}
SpotifyToken SpotifyAuth::authenticate(){
    // gen verifier challenger and state

    initializePCKE();
    codeverifier = generatecodeVerifier();
    codechallenge = generateCodeChallenge(codeverifier);
    //open the auth page
    openAuthpage();
    
    std::string code = receiveAuthcode();
    SpotifyToken token = exchCodeforToken(code);
    return token;
}
/*
int main(){
    int a;
    try{
        SpotifyAuth auth("23bea16e2a8e479fb35233486ce6d8d4"); //clientidhere
        SpotifyToken token = auth.authenticate();
        SpotifyAPI spotify(token);
        spotify.getCurrentUser();
        /*
        std::string url = auth.generateAuthURL();
        std::cout << url;
        
        // std::cin >> a;
    }
    catch(const std::exception& e){
        std::cerr << "auth error: " << e.what();
        return 1;
    } // tteest
    return 0;
}
*/