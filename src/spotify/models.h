//GET https://api.spotify.com/v1/search
/*q=Wave%20To%20Earth
type=track
limit=10*/
#pragma once
#include <string>
struct SpotifyTrack {
    std::string name;
    std::string artist;
    std::string album;
    std::string id;
    std::string uri;
    std::string albumImageUrl;
    std::string shareURL;
};