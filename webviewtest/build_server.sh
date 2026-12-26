#!/bin/sh
# run from anywhere: sh webviewtest/build_server.sh
cd "$(dirname "$0")" || exit 1
SSL=/opt/homebrew/opt/openssl@3
clang++ -std=c++17 -O1 -I. -I../src/spotify -I../include -I$SSL/include server.cpp auth.cpp -o server \
  -L$SSL/lib -lcurl -lssl -lcrypto -framework CoreFoundation -framework CFNetwork -framework Security
