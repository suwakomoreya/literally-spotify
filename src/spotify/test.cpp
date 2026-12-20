#include <bits/stdc++.h>
#include <stdlib.h>
#include <iostream>
#include "auth.h"
#include "api.h"
#include "models.h"
#include "httplib.h"
#include <nlohmann/json.hpp>
#include <curl/curl.h>
#include <sstream>
#include <openssl/rand.h>
#include <stdexcept>
#include "openssl/sha.h"
#include "openssl/evp.h"

int main(){
    std::string a;
    std::cout << "input song" << std::endl;
    std::getline(std::cin,a);
    try{
        SpotifyAuth auth("23bea16e2a8e479fb35233486ce6d8d4"); //clientidhere
        SpotifyToken token = auth.authenticate();
        SpotifyAPI spotify(token);
        spotify.getCurrentUser();
        std::vector<SpotifyTrack> tracks = spotify.searchTracks(a);
        std::cout << "\nFound: " << tracks.size() << " tracks: \n";
        for(const auto& track : tracks){
            std::cout << "name: " << track.name << std::endl;
        }
        /*
        std::string url = auth.generateAuthURL();
        std::cout << url;
        */
        std::cin >> a;
    }
    catch(const std::exception& e){
        std::cerr << "auth error: " << e.what();
        std::cin >> a;
        return 1;
    } // tteest
    return 0;
}