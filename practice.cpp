#include "src/spotify/httplib.h"
#include <iostream>
int main(){
    httplib::Server server;
    server.Get("/", [](const httplib::Request& req, httplib::Response& res){
        res.set_content("<h1>hello from el app</h1>", "text/html");

    });
    std::cout << "open http://127.0.0.1:2000/" << std::endl;
    server.listen("127.0.0.1",2000);
}