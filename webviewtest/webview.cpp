// Opens the exact same page as Safari, inside a WKWebView. Nothing else.
#include "webview/core/include/webview/webview.h"
#include <iostream>
int main(){
    try{
        webview::webview w(true, nullptr); // true = you can inspect it from Safari's Develop menu
        w.set_title("webview playback test");
        w.set_size(760, 640, WEBVIEW_HINT_NONE);
        w.navigate("http://127.0.0.1:8889/");
        w.run();
    }
    catch(const webview::exception& e){
        std::cerr << "webview failed: " << e.what() << '\n';
        return 1;
    }
}
