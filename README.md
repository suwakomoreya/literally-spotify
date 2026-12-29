# literally-not-spotify
spotify wrapper (hate qt)
---
### Run the application from the [releases page](https://github.com/suwakomoreya/literally-spotify/releases)
Music player 
Uses spotifys web sdk + api to play tracks using the users account
Modular little tabs (move your ui around and have fun with it)

---
## Features:
### - Modular and draggable windows
### - Automatic accent change (based on your background)
### - Changeable background (Drag and drop)
### - Volume and background saves
---
##Libraries used:
### Raylibs 
### Libcurl 
### Openssl 
### WKWebview
### Nlohmann/json
### cpp-httplib
---
How it works, (or will work):
Raylibs acts as a frontend while it fetches user data and controls the tracks through the spotify api. It's basically your controller
Openssl helps with the oauth sha256 authentication using pcke that spotify uses so users can connect their account.
Libcurl pulls data from the spotify api and is parsed through nlohmann json. Raylibs will display this data
Webview2 acts as a messenger between Spotify's web sdk because audio can't be acquired from the api

How it works:
Raylibs acts as a frontend for the application, connecting with libcurl as a remote to send requests towards spotify's api
Spotify doesnt give you the actual audio so using wkwebview, a 1px webpage is hidden in the corner that runs spotifys webplayback sdk. A local server on 127.0.0.1/2000 handles communication
Logins are oauth with pcke

For the background, drag and drop a file from your finder. Png should work
---
### "unknown developer" / "Apple could not verify" warning
macOS shows this the first time you open the app because it isn't notarized (that needs a paid Apple developer account). To open it anyway:

1. Move Literally Spotify.app to Applications, open it, and close the warning
2. Go to System Settings > Privacy & Security, scroll down, and click Open Anyway

You only have to do this once per download. On macOS 14 or older you can also right click the app > Open.

If the button doesn't show up, run this in Terminal:
```
xattr -dr com.apple.quarantine "/Applications/Literally Spotify.app"
```

If you don't want to trust a random app, build it yourself with the steps below.

---
### How2build
Macos needed (but you can technically port it to windows with webview2)

(heads up) You need your own spotify client id for logins (https://developer.spotify.com/dashboard)
(Spotify dashboard)
Set redirect URI to http://127.0.0.1:8888/callback
Put your clientid in main.cpp (// clientid)

1. xcode-select --install
    brew install cmake openssl@4

2. Build raylibs with jpg support (jpg is turned off for some reason??)
git clone --depth 1 --branch 6.2 https://github.com/raysan5/raylib
cd raylib
cmake -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_EXAMPLES=OFF -DCMAKE_C_FLAGS="-DSUPPORT_FILEFORMAT_JPG=1" -DCMAKE_INSTALL_PREFIX="$HOME/raylib-jpg"
cmake --build build
cmake --install build
3. Build and run
git clone https://github.com/suwakomoreya/literally-spotify.git
cd literally-spotify
./build.sh run

### Making a release
./build_release.sh 0.10
Builds raylib + openssl itself (first run takes a minute or two) and puts a zipped .app that runs on Apple Silicon and Intel in builds/
