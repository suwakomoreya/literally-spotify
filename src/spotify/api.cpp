#include "api.h"
#include <curl/curl.h>
#include "models.h"
#include <nlohmann/json.hpp>
#include <iostream>
#include <stdexcept>
using json = nlohmann::json;

SpotifyAPI::SpotifyAPI(const SpotifyToken& token) : accessToken(token.accessToken){}
void SpotifyAPI::setToken(const SpotifyToken& token){
    std::lock_guard<std::mutex> lock(tokenlock);
    accessToken = token.accessToken;
}
std::string SpotifyAPI::getToken(){
    std::lock_guard<std::mutex> lock(tokenlock);
    return accessToken;
}
void SpotifyAPI::setVolume(int percent, const std::string& deviceid){
    sendCommand("PUT", "/volume?volume_percent=" + std::to_string(percent) + "&device_id=" + deviceid);
}
std::string SpotifyAPI::getCurrentUser(){
    CURL* curl = curl_easy_init();

    if(!curl){
        throw std::runtime_error("failed to init curl");
    }
    
    std::string response;
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, ("Authorization: Bearer "+getToken()).c_str()); 
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl,CURLOPT_URL,"https://api.spotify.com/v1/me");
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, +[](char* ptr, size_t size, size_t nmemb, void* userdata){
        auto* data = static_cast<std::string*>(userdata);
        data->append(ptr,size * nmemb);
        return size * nmemb;
    });

    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    CURLcode result = curl_easy_perform(curl);

    long statusCode = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &statusCode);

    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    if(result != CURLE_OK){
        throw std::runtime_error("spotify api request failed: " + std::string(curl_easy_strerror(result)));
    }
    if(statusCode != 200){
        throw std::runtime_error("spot api returned http" + std::to_string(statusCode) + ": " + response);
    }
    json user = json::parse(response);
    std::cout << "username: " << user.value("display_name", "Unknown") << '\n';
    std::cout << "uid" << user.value("id","unknown") << '\n';

    return user.value("display_name", "Unknown");
}
void SpotifyAPI::sendCommand(const std::string& method, const std::string& path){
    CURL* curl = curl_easy_init();
    if(!curl){
        throw std::runtime_error("failed to init curl");
    }
    std::string url = "https://api.spotify.com/v1/me/player" + path;
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, ("Authorization: Bearer " + getToken()).c_str());
    std::string Response;
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, method.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS,"");
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &Response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 15L);
    CURLcode result = curl_easy_perform(curl);

    long statuscode =0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &statuscode);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    if(result != CURLE_OK){
        throw std::runtime_error(path + " request fail: " + std::string(curl_easy_strerror(result)));
    }
    if(statuscode<200 ||statuscode>= 300){
        throw std::runtime_error(path + " returned http " + std::to_string(statuscode) + ": " + Response);
    }
}
std::vector<SpotifyTrack> SpotifyAPI::searchTracks(const std::string& query){
    std::vector<SpotifyTrack> tracks;
    CURL* curl = curl_easy_init();
    if(!curl){
        throw std::runtime_error("failed to init curl");
    }
    //encode search query, url-safe
    char* encodedQuery = curl_easy_escape(curl, query.c_str(),static_cast<int>(query.length()));
    if(!encodedQuery){
        curl_easy_cleanup(curl);
        throw std::runtime_error("failed to encode search query");
    }
    std::string urlQuery = encodedQuery;
    curl_free(encodedQuery);
    // headers
    std::string authHeader = "Authorization: Bearer " + getToken();
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, authHeader.c_str());

    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);

    try{
        // spotify lowkey only does 10 tracks every request but ill just get around this by doing it multiple times
        for(int offset =0; offset< 30; offset += 10){
            std::string response;
            std::string url = "https://api.spotify.com/v1/search?q=" + urlQuery
            + "&type=track&limit=10&offset=" + std::to_string(offset); 
        
            curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
            curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
            CURLcode result = curl_easy_perform(curl);

            if(result!= CURLE_OK){
                throw std::runtime_error("spotify request failed "+ std::string(curl_easy_strerror(result)));
            }
            long statusCode;
            curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &statusCode);

            if(statusCode !=200){
                throw std::runtime_error("spotify api returned http " + std::to_string(statusCode) + ": " + response);
            }
            // parse response
            json data = json::parse(response);
            // track result
            for(const auto& item : data["tracks"]["items"]){
                SpotifyTrack track;
                track.name = item.value("name", "");
                track.id = item.value("id", "");
                track.uri = item.value("uri","");
                if(item.contains("external_urls")){
                    track.shareURL = item["external_urls"].value("spotify","");
                    
                }
                //firstartist
                if(!item["artists"].empty()){
                    track.artist = item["artists"][0].value("name","");
                }
                //album info
                if(item.contains("album")){
                    const auto& album = item["album"];
                    track.album = album.value("name","");
                    // ill write the code to pull the image here but i lowkey dont wanna adjust my ui..
                    
                    if(album.contains("images") && !album["images"].empty()){
                        track.albumImageUrl = album["images"][0].value("url",""); 
                    }
                    
                }
                tracks.push_back(track);
            }
        }
    }
    catch(...){
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
        throw;
    }
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    return tracks;
}

void SpotifyAPI::playTrack(const std::vector<std::string>& uris,const std::string& deviceid){
    CURL* curl = curl_easy_init();
    if(!curl){
        throw std::runtime_error("failed to init curl");
    }
    std::string url = "https://api.spotify.com/v1/me/player/play?device_id=" + deviceid;
    // {"uris":["spotify:track..."]}
    json body;
    body["uris"] = uris;
    std::string bodyText = body.dump();

    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, ("Authorization: Bearer " + getToken()).c_str());
    headers = curl_slist_append(headers, "Content-Type: application/json");

    std::string response;
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "PUT");
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, bodyText.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 15L);

    CURLcode result = curl_easy_perform(curl);
    long statuscode = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &statuscode);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    if(result != CURLE_OK){
        throw std::runtime_error("play request fail: " + std::string(curl_easy_strerror(result)));
    }
    if(statuscode <200 || statuscode >=300){
        throw std::runtime_error("play return http " + std::to_string(statuscode) +": " + response);
    }
}

void SpotifyAPI::pauseTrack(const std::string& deviceid){
    sendCommand("PUT", "/pause?device_id="+deviceid);
}
void SpotifyAPI::resumeTrack(const std::string& deviceid){
    sendCommand("PUT", "/play?device_id="+deviceid);
}
void SpotifyAPI::skipTrack(const std::string& deviceid){
    sendCommand("POST", "/next?device_id="+deviceid);
}
void SpotifyAPI::backTrack(const std::string& deviceid){
    sendCommand("POST", "/previous?device_id="+deviceid);
}
void SpotifyAPI::seekTrack(int positionMs, const std::string& deviceid){
    sendCommand("PUT", "/seek?position_ms=" + std::to_string(positionMs) + "&device_id=" + deviceid);
}