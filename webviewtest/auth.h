#pragma once
#include <string>
struct SpotifyToken{
    std::string accessToken;
    std::string refreshToken;
    int expiresIn;
};
class SpotifyAuth {
    public:
        SpotifyToken exchCodeforToken(const std::string& code);
        SpotifyAuth(const std::string& clientID);
        void initializePCKE();
        void openAuthpage();
        std::string receiveAuthcode();
        std::string generateAuthURL();
        SpotifyToken authenticate();
        SpotifyToken refresh(const std::string& refreshToken); // TEST: tokens die after 1h, this gets a new one without logging in again
    private:
        std::string clientID;
        std::string redirectURI = "http://127.0.0.1:8888/callback";
        std::string codeverifier;
        std::string codechallenge;
        std::string state;

        std::string generatecodeVerifier();
        std::string generateCodeChallenge(const std::string& verifier);
};
