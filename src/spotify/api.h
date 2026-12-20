#pragma once

#include <string>
#include "auth.h"

class SpotifyAPI{
    public:
        SpotifyAPI(const SpotifyToken& token);
        void getCurrentUser(); // grab authenticated users data
    private:
        std::string accessToken;
};