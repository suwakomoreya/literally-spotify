#!/bin/sh
cd "$(dirname "$0")" || exit 1
clang++ -std=c++17 -O1 webview.cpp -o webviewtest -framework WebKit -ldl
