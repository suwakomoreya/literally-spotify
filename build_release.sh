#!/bin/sh
# builds a shareable macOS .app (Apple Silicon + Intel, macOS 12+) and zips it
#   ./build_release.sh 0.10
# needs: xcode-select --install, brew install cmake
# first run takes a few minutes because it builds raylib + openssl from source.
# the homebrew ones only run on the macOS version they were built for
set -eu
cd "$(dirname "$0")"

VERSION="${1:-}"
case "$VERSION" in
  ""|*[!0-9.]*) echo "usage: ./build_release.sh <version>, like 0.10"; exit 1 ;;
esac

MIN_MACOS=12.0
ARCHS="arm64 x86_64"
RAYLIB_TAG=6.2
OPENSSL_VERSION=4.1.1
OPENSSL_SHA256=cb6a1080edd2f71fd0cf785d57df479fe67998aa166151f407cb50e50db8fc62

ROOT="$PWD"
DEPS="$ROOT/builds/deps"
RAYLIB="$DEPS/raylib-$RAYLIB_TAG"
SSL="$DEPS/openssl-$OPENSSL_VERSION"
NAME=literally-spotify-macos-universal
OUT="$ROOT/builds/$NAME"
APP="$OUT/Literally Spotify.app"
ZIP="$ROOT/builds/$NAME.zip"
JOBS="$(sysctl -n hw.ncpu)"
mkdir -p "$DEPS"

# 1. raylib, with jpg on so album art loads
if [ ! -f "$RAYLIB/lib/libraylib.a" ]; then
  echo "building raylib $RAYLIB_TAG..."
  rm -rf "$RAYLIB-src"
  git -c advice.detachedHead=false clone -q --depth 1 --branch "$RAYLIB_TAG" https://github.com/raysan5/raylib "$RAYLIB-src"
  cmake -S "$RAYLIB-src" -B "$RAYLIB-src/build" -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_EXAMPLES=OFF -DBUILD_SHARED_LIBS=OFF \
    -DCMAKE_C_FLAGS="-DSUPPORT_FILEFORMAT_JPG=1" \
    -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
    -DCMAKE_OSX_DEPLOYMENT_TARGET="$MIN_MACOS" \
    -DCMAKE_INSTALL_PREFIX="$RAYLIB" > "$DEPS/raylib.log"
  cmake --build "$RAYLIB-src/build" -j "$JOBS" >> "$DEPS/raylib.log"
  cmake --install "$RAYLIB-src/build" >> "$DEPS/raylib.log"
fi

# 2. openssl, once per arch
if [ ! -f "$DEPS/openssl.tar.gz" ]; then
  curl -fsSL -o "$DEPS/openssl.tar.gz.part" \
    "https://github.com/openssl/openssl/releases/download/openssl-$OPENSSL_VERSION/openssl-$OPENSSL_VERSION.tar.gz"
  mv "$DEPS/openssl.tar.gz.part" "$DEPS/openssl.tar.gz"
fi
echo "$OPENSSL_SHA256  $DEPS/openssl.tar.gz" | shasum -a 256 -c - > /dev/null
build_openssl(){
  src="$SSL-src-$1"
  rm -rf "$src" "$SSL/$1"
  mkdir -p "$src"
  tar -xzf "$DEPS/openssl.tar.gz" -C "$src" --strip-components 1
  cd "$src"
  # openssl bakes these paths into the binary, so use generic ones and not this folder
  ./Configure "darwin64-$1-cc" no-shared no-tests no-apps no-docs no-autoload-config \
    "-mmacosx-version-min=$MIN_MACOS" --prefix=/usr/local --libdir=lib --openssldir=/etc/ssl
  make -j "$((JOBS / 2 + 1))" build_libs
  make install_dev DESTDIR="$SSL/$1"
}
pids=""
for arch in $ARCHS; do
  [ -f "$SSL/$arch/usr/local/lib/libcrypto.a" ] && continue
  echo "building openssl $OPENSSL_VERSION ($arch)..."
  (set -e; build_openssl "$arch") > "$DEPS/openssl-$arch.log" 2>&1 &
  pids="$pids $!"
done
for pid in $pids; do
  wait "$pid" || { echo "openssl build failed, see $DEPS/openssl-*.log"; exit 1; }
done

# 3. the app itself, one binary per arch glued together
rm -rf "$OUT" "$ZIP"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources/assets/fonts" "$APP/Contents/Resources/licenses"
pids=""
for arch in $ARCHS; do
  echo "compiling spotioo ($arch)..."
  clang++ -std=c++17 -O2 -fobjc-arc -arch "$arch" "-mmacosx-version-min=$MIN_MACOS" \
    -Iinclude -I"$RAYLIB/include" -I"$SSL/$arch/usr/local/include" \
    main.cpp src/spotify/auth.cpp src/spotify/api.cpp src/spotify/playerserver.cpp src/hiddenwebview.mm \
    -o "$DEPS/spotioo-$arch" \
    "$RAYLIB/lib/libraylib.a" "$SSL/$arch/usr/local/lib/libcrypto.a" -lcurl -lz \
    -framework Cocoa -framework WebKit -framework OpenGL -framework IOKit -framework CoreVideo \
    -framework CoreAudio -framework AudioToolbox -framework QuartzCore \
    -framework CoreFoundation -framework Security -framework CFNetwork &
  pids="$pids $!"
done
for pid in $pids; do
  wait "$pid" || { echo "compile failed"; exit 1; }
done
lipo -create "$DEPS/spotioo-arm64" "$DEPS/spotioo-x86_64" -output "$APP/Contents/MacOS/spotioo"
strip -x "$APP/Contents/MacOS/spotioo"

# anything outside /usr/lib and /System wont exist on other peoples macs
if otool -L "$APP/Contents/MacOS/spotioo" | grep '^[[:space:]]' | grep -vE '^[[:space:]]+(/usr/lib/|/System/Library/)'; then
  echo "^ these libraries arent part of macOS, not shipping this"; exit 1
fi

if strings - "$APP/Contents/MacOS/spotioo" | grep -F "$HOME/"; then
  echo "^ your home folder path is in the binary, not shipping this"; exit 1
fi

# 4. only the assets the app loads
cp assets/player.html assets/wallpaper.png assets/songalbum.png "$APP/Contents/Resources/assets/"
cp assets/fonts/SpotifyMix-Bold.ttf "$APP/Contents/Resources/assets/fonts/"
cp "$RAYLIB-src/LICENSE" "$APP/Contents/Resources/licenses/raylib.txt"
cp "$SSL-src-arm64/LICENSE.txt" "$APP/Contents/Resources/licenses/openssl.txt"

cat > "$APP/Contents/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>spotioo</string>
<key>CFBundleIdentifier</key><string>com.suwakomoreya.literally-spotify</string>
<key>CFBundleName</key><string>Literally Spotify</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>CFBundleShortVersionString</key><string>$VERSION</string>
<key>CFBundleVersion</key><string>$VERSION</string>
<key>LSMinimumSystemVersion</key><string>$MIN_MACOS</string>
<key>NSHighResolutionCapable</key><true/>
<key>NSAppTransportSecurity</key><dict><key>NSAllowsLocalNetworking</key><true/></dict>
</dict></plist>
PLIST
plutil -lint -s "$APP/Contents/Info.plist"

cat > "$OUT/README.txt" <<TXT
literally-spotify $VERSION (macOS 12+, Apple Silicon and Intel)

You need Spotify Premium, and your account has to be added to the app's
Spotify dashboard. If it isn't, build from source with your own client id:
https://github.com/suwakomoreya/literally-spotify

First launch (the app isn't notarized, so macOS blocks it once):
1. Move Literally Spotify.app to Applications and open it. Close the warning.
2. System Settings > Privacy & Security > scroll down > Open Anyway.

Log in to Spotify in the browser tab that opens, then go back to the app.
Drop a picture on the window to change the background. ESC quits.
TXT

# 5. ad-hoc signature (apple silicon wont run unsigned code), then zip
codesign --force --sign - "$APP"
codesign --verify --strict "$APP"
ditto -c -k --norsrc --keepParent "$OUT" "$ZIP"

echo "done: $ZIP"
shasum -a 256 "$ZIP"
