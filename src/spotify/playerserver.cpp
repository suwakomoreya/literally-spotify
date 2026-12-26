#include "httplib.h"
#include "playerserver.h"
#include <iostream>
#include <thread>
static httplib::Server server;
static std::thread serverThread;

void startPlayerServer(){
    server.Get("/",[](const httplib::Request& req, httplib::Response& res){
        res.set_content("<h1>app aple apple pen</h1>","text/html");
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