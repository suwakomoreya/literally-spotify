#include "httplib.h"
#include "playerserver.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
static httplib::Server server;
static std::thread serverThread;
static std::string accessToken;
static std::mutex deviceLock; // lock b4 deviceid
static std::string deviceId;

std::string getDeviceId(){
    std::lock_guard<std::mutex> lock(deviceLock);
    return deviceId;
}

void startPlayerServer(const SpotifyToken& token){
    accessToken = token.accessToken;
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
        res.set_content(accessToken, "text/plain");
    });
    
    //send the deviceid
    server.Post("/ready",[](const httplib::Request& req, httplib::Response& res){
        std::lock_guard<std::mutex> lock(deviceLock);
        deviceId = req.body;
        std::cout << "player ready, device id: " << deviceId << std::endl;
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