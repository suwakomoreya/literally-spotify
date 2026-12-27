#pragma once

#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "auth.h"
#include "models.h"

static size_t writeCallback(void* contents, size_t size, size_t nmemb, std::string* response){
    auto* userdata = static_cast<std::string*>(response);
    size_t totalSize = size *nmemb;
    response -> append(static_cast<char*>(contents),totalSize);
    return totalSize;
} // 
class SpotifyAPI{
    public:
        SpotifyAPI(const SpotifyToken& token);
        void getCurrentUser(); // grab authenticated users data
        std::vector<SpotifyTrack> searchTracks(const std::string& query);
        //  
        void playTrack(const std::string& uri, const std::string& deviceid);
        void pauseTrack(const std::string& uri, const std::string& deviceid);
        void backTrack(const std::string& uri, const std::string& deviceid);
        void skipTrack(const std::string& uri, const std::string& deviceid);
        void resumeTrack(const std::string& uri, const std::string& deviceid);
    private:
        std::string accessToken;
};