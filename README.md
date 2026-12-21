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
### Openssl 
### Webview 2
---
How it works, (or will work):
Raylibs acts as a frontend while it fetches user data and controls the tracks through the spotify api. It's basically your controller
Openssl helps with the oauth sha256 authentication using pcke that spotify uses so users can connect their account.
Libcurl pulls data from the spotify api and is parsed through nlohmann json. Raylibs will display this data
Webview2 acts as a messenger between Spotify's web sdk because audio can't be acquired from the api
---
## How to build
### Requirements:
-Windows
-MSYS2
-C++ 17 compiler
-Raylib
-Openssl
-Libcurl
-Nlohmann json  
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

## Making a shareable release
Run `build_release.ps1` (needs the MSYS2 UCRT64 toolchain from above). It builds
`builds/release/literally-spotify.exe`, copies the DLLs the exe actually needs
(libraylib, glfw3, libwinpthread), bundles `assets/`, and zips everything to
`builds/literally-spotify-win64.zip`. That folder is self-contained: no MSYS2,
no compiler, nothing to install except the WebView2 runtime.

```powershell
powershell -ExecutionPolicy Bypass -File .\build_release.ps1
```