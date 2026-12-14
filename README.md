# literally-not-spotify
spotify clone (using raylibs cause i HATE qt).
---
Music player (not done yet)
Uses spotifys web sdk + api to play tracks using the users account
Modular little tabs (move your ui around and have fun with it)
---
## Features:
### - Modular and draggable windows
### - Color theme editor
### - Changeable background
---
##Libraries used:
### Raylibs 
### Libcurl (willuse)
### Webview 2
---
How it works, (or will work):
Raylibs acts as a frontend while it fetches user data and controls the tracks through the spotify api. It's basically your controller
Webview2 acts as a messenger between Spotify's web sdk because audio can't be acquired from the api
---
## How to build
### Requirements:
-Windows
-MSYS2
-C++ 17 compiler
-Raylib
-Microsoft edge webview 2 runtime
-Microsoft webview 2 sdk
1. pacman -syu
    pacman -S --needed \
    mingw-w64-ucrt-x86_64-toolchain \
    mingw-w64-ucrt-x86_64-raylib \
    mingw-w64-ucrt-x86_64-cmake \
    mingw-w64-ucrt-x86_64-ninja \
    mingw-w64-ucrt-x86_64-pkgconf \
    git
2. winget install -id Microsoft.EdgeWebView2Runtime -e
3. git clone https://github.com/suwakomoreya/literally-spotify.git
cd literally-spotify
4. g++ main.cpp -o main.exe -lraylib -lopengl32 -lgdi32 -lwinmm