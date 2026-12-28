#include "httplib.h"
#include "playerserver.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <algorithm>
#include <chrono>
#include <mutex>
#include <nlohmann/json.hpp>

static httplib::Server server;
static std::thread serverThread;
static std::string accessToken;
static std::mutex deviceLock; // lock b4 deviceid
static std::string deviceId;

std::string getDeviceId(){
    std::lock_guard<std::mutex> lock(deviceLock);
    return deviceId;
}

static std::mutex statelock;
static playerstate laststate;
static std::chrono::steady_clock::time_point lastUpdate;

playerstate getplayerstate(){
    std::lock_guard<std::mutex> lock(statelock);
    playerstate now = laststate;
    if(!now.paused){
        // time since last update
        std::chrono::duration<float, std::milli> passed = std::chrono::steady_clock::now() - lastUpdate;
        now.position = std::min(now.position + passed.count(),now.duration);
    }
    return now;
}
static std::mutex tokenLock;
void setServerToken(const SpotifyToken& token){
    std::lock_guard<std::mutex> lock(tokenLock);
    accessToken = token.accessToken;
}
void startPlayerServer(const SpotifyToken& token){
    setServerToken(token);
    //send player page
    server.Get("/",[](const httplib::Request& req, httplib::Response& res){
        std::ifstream file("assets/player.html");
        std::stringstream page;
        page << file.rdbuf();
        res.set_content(page.str(),"text/html");
    });

    server.Get("/token",[](const httplib::Request& req, httplib::Response& res){
        if(req.get_header_value("Host")!= "127.0.0.1:2000"){
            res.status = 403;
            return;
        }
        res.set_header("Cache-Control","no-store");
        std::lock_guard<std::mutex> lock(tokenLock);
        res.set_content(accessToken, "text/plain");
    });
    
    //send the deviceid

    server.Post("/ready",[](const httplib::Request& req, httplib::Response& res){
        std::lock_guard<std::mutex> lock(deviceLock);
        deviceId = req.body;
        std::cout << "player ready, device id: " << deviceId << std::endl;
        res.status = 204;
    });
    server.Post("/state",[](const httplib::Request& req, httplib::Response& res){
        auto data = nlohmann::json::parse(req.body);
        std::lock_guard<std::mutex> lock(statelock);
        laststate.paused = data.value("paused",true);
        laststate.position = data.value("position", 0.0f);
        laststate.duration = data.value("duration", 0.0f);
        laststate.uri = data.value("uri","");
        lastUpdate = std::chrono::steady_clock::now();
        res.status = 204;
    });
    if(!server.bind_to_port("127.0.0.1",2000)){
        std::cerr << "port 2k busy" << std::endl;
        return;
    }
    serverThread = std::thread([](){
        server.listen_after_bind();
    });
    server.wait_until_ready();
}
void stopPlayerServer(){
    server.stop();
    if(serverThread.joinable()){
        serverThread.join();
    }
}