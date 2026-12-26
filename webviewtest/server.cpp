// Logs in to spotify, then serves player.html + the token to this machine only.
// Everything the page reports gets printed here.
//   ./server               normal run (opens the spotify login)
//   ./server --fake-token  no login, hands out a junk token. for checking the plumbing
#include "httplib.h"
#include "auth.h"
#include <nlohmann/json.hpp>
#include <chrono>
#include <ctime>
#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>

using Clock = std::chrono::steady_clock;
const int PORT = 8889; // 8888 belongs to the login callback
const std::string HOST = "127.0.0.1:" + std::to_string(PORT);

std::mutex tokenLock, printLock;
SpotifyToken token;
Clock::time_point tokenExpires;

void setToken(const SpotifyToken& t){
    token = t;
    tokenExpires = Clock::now() + std::chrono::seconds(t.expiresIn);
}
void print(const std::string& who, std::string text){
    {   // safety net: even if the page ever sent the token back in an error, it wouldnt reach the terminal
        std::lock_guard<std::mutex> lock(tokenLock);
        for(const std::string& secret : {token.accessToken, token.refreshToken}){
            if(secret.empty()) continue;
            for(size_t at; (at = text.find(secret)) != std::string::npos;) text.replace(at, secret.size(), "[redacted]");
        }
    }
    std::time_t now = std::time(nullptr);
    char stamp[16];
    std::strftime(stamp, sizeof stamp, "%H:%M:%S", std::localtime(&now));
    std::lock_guard<std::mutex> lock(printLock);
    std::cout << stamp << "  " << who << "  " << text << std::endl;
}
// the user agent is the only difference between the two runs, so use it to label them
std::string whoIs(const httplib::Request& req){
    std::string ua = req.get_header_value("User-Agent");
    auto has = [&](const char* s){ return ua.find(s) != std::string::npos; };
    if(has("Chrome/") || has("Firefox/")) return "OTHER  ";
    if(has("Safari/")) return "SAFARI ";
    if(has("AppleWebKit/")) return "WEBVIEW";
    return "OTHER  ";
}

int main(int argc, char** argv){
    bool fake = argc > 1 && std::string(argv[1]) == "--fake-token";
    SpotifyAuth auth("23bea16e2a8e479fb35233486ce6d8d4"); // same public client id as main.cpp
    try{
        if(fake) setToken({"not-a-real-token", "", 3600});
        else{
            print("SERVER ", "waiting for you to log in (browser window)...");
            setToken(auth.authenticate());
            print("SERVER ", "login ok");
        }
    }
    catch(const std::exception& e){
        print("SERVER ", std::string("login FAILED: ") + e.what());
        return 1;
    }

    httplib::Server server;
    // binding to 127.0.0.1 keeps other machines out. checking Host keeps other websites out (dns rebinding)
    server.set_pre_routing_handler([](const httplib::Request& req, httplib::Response& res){
        if(req.get_header_value("Host") == HOST) return httplib::Server::HandlerResponse::Unhandled;
        res.status = 403;
        return httplib::Server::HandlerResponse::Handled;
    });
    server.Get("/", [](const httplib::Request&, httplib::Response& res){
        std::ifstream file("player.html");
        std::stringstream html;
        html << file.rdbuf();
        res.set_header("Cache-Control", "no-store");
        res.set_content(html.str(), "text/html; charset=utf-8");
    });
    server.Get("/token", [&](const httplib::Request& req, httplib::Response& res){
        // another website cant send this custom header without a CORS ok from us, and we never give one
        if(req.get_header_value("X-Webviewtest") != "1"){ res.status = 403; return; }
        std::string error;
        {
            std::lock_guard<std::mutex> lock(tokenLock);
            if(!fake && Clock::now() > tokenExpires - std::chrono::minutes(5)){
                try{ setToken(auth.refresh(token.refreshToken)); }
                catch(const std::exception& e){ error = e.what(); }
            }
            if(error.empty()){
                res.set_header("Cache-Control", "no-store"); // so the browser doesnt save it to disk
                res.set_content(token.accessToken, "text/plain");
            }
        }
        if(!error.empty()) res.status = 500;
        print(whoIs(req), error.empty() ? "(page asked for the token)" : error);
    });
    server.Post("/event", [](const httplib::Request& req, httplib::Response& res){
        auto e = nlohmann::json::parse(req.body, nullptr, false);
        if(e.is_discarded() || !e.is_object() || !e.contains("name") || !e["name"].is_string()){ res.status = 400; return; }
        std::string line = e["name"].get<std::string>();
        if(e.contains("data") && !e["data"].is_null()) line += "  " + e["data"].dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
        print(whoIs(req), line);
        res.status = 204;
    });
    print("SERVER ", "player page: http://" + HOST + "/");
    if(!server.listen("127.0.0.1", PORT)){
        print("SERVER ", "couldnt listen on port " + std::to_string(PORT));
        return 1;
    }
}
