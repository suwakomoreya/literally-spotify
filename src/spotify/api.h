#pragma once

#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "auth.h"
#include "models.h"
#include <mutex>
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
        void sendCommand(const std::string& method, const std::string& path);
        void playTrack(const std::vector<std::string>& uris, const std::string& deviceid);
        void pauseTrack(const std::string& deviceid);
        void backTrack(const std::string& deviceid);
        void skipTrack(const std::string& deviceid);
        void resumeTrack( const std::string& deviceid);

        void seekTrack(int position, const std::string& deviceid);
        void setToken(const SpotifyToken& token);
        void setVolume(int percent, const std::string& deviceid);
        
    private:
        std::string accessToken;
        std::mutex tokenlock;
        std::string getToken();
};