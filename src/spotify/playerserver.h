#pragma once
#include <string>
#include "auth.h"
void startPlayerServer(const SpotifyToken& token);
void stopPlayerServer();
void setServerToken(const SpotifyToken& token);
std::string getDeviceId();
struct playerstate{
    bool paused = true;
    float position=0; //ms
    float duration =0;
    std::string uri;
};
playerstate getplayerstate();
