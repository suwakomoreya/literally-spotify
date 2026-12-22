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
heads up, you need your own spotify client id or logging in aint gonna work.
1. make an app on the spotify developer dashboard
2. set the redirect uri to `http://127.0.0.1:8888/callback` (has to be exactly that)
3. put your client id in `main.cpp` where it says `//clientid`

u only need the id, DONT put ur client secret anywhere (pkce doesnt need it)

then grab the code
```
git clone https://github.com/suwakomoreya/literally-spotify.git
cd literally-spotify
```
nlohmann json is already in `include/` so dont worry about that one. webview2 isnt hooked up yet so u dont need it rn.

---
### Windows (msys2)
havent tested this one with all the new spotify stuff so it might yell at u

open the UCRT64 terminal
```
pacman -Syu
pacman -S --needed mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-raylib mingw-w64-ucrt-x86_64-curl mingw-w64-ucrt-x86_64-openssl git
```
then build it
```
g++ -std=c++17 -Iinclude main.cpp src/spotify/auth.cpp src/spotify/api.cpp -o main.exe \
-DWIN32_LEAN_AND_MEAN -DNOGDI -DNOUSER -D_WIN32_WINNT=0x0A00 \
-lraylib -lcurl -lssl -lcrypto -lws2_32 -lcrypt32 -lopengl32 -lgdi32 -lwinmm
./main.exe
```
(the -D stuff is cause windows.h and raylib fight over function names. library conflicts my beloved)

---
### macOS
u need the command line tools (`xcode-select --install`), raylib and openssl. i got openssl from macports (`sudo port install openssl3`) and raylib sits in `/usr/local/lib`. curl already comes with ur mac.
```
clang++ -std=c++17 \
-Iinclude -I/usr/local/include -I/opt/local/include \
main.cpp src/spotify/auth.cpp src/spotify/api.cpp \
-o spotioo \
-L/usr/local/lib -L/opt/local/lib \
-lraylib -lcurl -lssl -lcrypto -lz \
-framework Cocoa -framework OpenGL -framework IOKit -framework CoreVideo \
-framework CoreFoundation -framework Security -framework CFNetwork -framework QuartzCore
./spotioo
```
if u use homebrew just swap the `/opt/local` paths for wherever brew put openssl (`brew --prefix openssl@3`)

run it from the project folder or it wont find `assets/` and everything looks broken.

## Making a shareable release
`build_release.ps1` is outdated rn. it only compiles `main.cpp` without curl n openssl so it wont work with the current code. gotta fix that later.
