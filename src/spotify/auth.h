#pragma once
#include <string>

class SpotifyAuth {
    public:
        SpotifyAuth(const std::string& clientID);
        void initializePCKE();
        void openAuthpage();
        std::string receiveAuthcode();
        std::string generateAuthURL();
    private:
        std::string clientID;
        std::string redirectURI = "https://127.0.0.1:8888/callback";
        std::string codeverifier;
        std::string codechallenge;
        std::string state;

        std::string generatecodeVerifier();
        std::string generateCodeChallenge(const std::string& verifier);
};
