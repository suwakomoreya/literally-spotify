#include "api.h"
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <iostream>
#include <stdexcept>
using json = nlohmann::json;

SpotifyAPI::SpotifyAPI(const SpotifyToken& token) : accessToken(token.accessToken){}
void SpotifyAPI::getCurrentUser(){
    CURL* curl = curl_easy_init();

    if(!curl){
        throw std::runtime_error("failed to init curl");
    }
    
    std::string response;
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, ("Authorization: Bearer "+accessToken).c_str()); 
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
}

std::vector<SpotifyTrack> SpotifyAPI::searchTracks(const std::string& query){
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
    
}

