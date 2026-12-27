#include <AppKit/AppKit.h>
#import <Cocoa/Cocoa.h>
#include <Foundation/Foundation.h>
#import <WebKit/WebKit.h>
#include "hiddenwebview.h"
const bool showwebview = false; //relax bro im just testing stuff (its kinda obvious what this does)
static WKWebView* webview = nil;

void openhiddenwebview(void *window, const std::string& url){
    NSWindow* appwindow = (__bridge NSWindow*)window;

    //play without click
    WKWebViewConfiguration* config = [[WKWebViewConfiguration alloc]init];
    config.mediaTypesRequiringUserActionForPlayback = WKAudiovisualMediaTypeNone;

    //hidden 1px left corner (genius amirite)
    NSRect size = showwebview ? NSMakeRect(0, 0,400,200) : NSMakeRect(0, 0, 1,1 ); //dude clangd formatting is pising me tf off
    webview = [[WKWebView alloc] initWithFrame:size configuration:config];
    [appwindow.contentView addSubview:webview];

    NSURL* address = [NSURL URLWithString:@(url.c_str())];
    [webview loadRequest:[NSURLRequest requestWithURL:address]];


}
void closehiddenwebview(){
    [webview removeFromSuperview];
    webview = nil;
}

