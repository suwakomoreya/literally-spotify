#!/bin/sh
# builds spotioo on macOS
#   ./build.sh       build
#   ./build.sh run   build, then run
cd "$(dirname "$0")" || exit 1

# own cmake build of raylib with SUPPORT_FILEFORMAT_JPG=ON.
# homebrew's raylib can't decode jpgs, so spotify album art won't load with it
RAYLIB="$HOME/raylib-jpg"
SSL=/opt/homebrew/opt/openssl@4

clang++ -std=c++17 -fobjc-arc -Iinclude -I"$RAYLIB/include" -I"$SSL/include" \
  main.cpp src/spotify/auth.cpp src/spotify/api.cpp src/spotify/playerserver.cpp src/hiddenwebview.mm -o spotioo \
  "$RAYLIB/lib/libraylib.a" \
  -L"$SSL/lib" -lcurl -lssl -lcrypto -lz \
  -framework Cocoa -framework WebKit -framework OpenGL -framework IOKit -framework CoreVideo \
  -framework CoreAudio -framework AudioToolbox -framework QuartzCore \
  -framework CoreFoundation -framework Security -framework CFNetwork || exit 1

echo "built ./spotioo"

if [ "$1" = "run" ]; then
  ./spotioo
fi
