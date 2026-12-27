#pragma once
#include <string>
#include "auth.h"
void startPlayerServer(const SpotifyToken& token);
void stopPlayerServer();

std::string getDeviceId();
