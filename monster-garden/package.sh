#!/bin/sh
set -eu
cd "$(dirname "$0")"
sh build.sh
export TMPDIR="$PWD/build/tmp"
. ./tools/sdl.sh
# A shared installation prefix can contain a package manager's own license.
license="${SDL_LICENSE:-SDL3-LICENSE.txt}"
test -s "$license" || { echo 'Set SDL_LICENSE to the SDL3 LICENSE.txt'; exit 1; }
clang -std=c11 -O2 -I"$inc" -L"$lib" -lSDL3 tools/icon.c src/game.c -o build/icon
./build/icon
mkdir -p dist
app="dist/Monster Garden.app"
d="$app/Contents"
mkdir -p "$d/MacOS" "$d/Frameworks" "$d/Resources"
cp src/Info.plist "$d/"
cp build/Garden.icns LICENSE "$d/Resources/"
cp "$license" "$d/Resources/SDL3-LICENSE.txt"
cp build/garden "$d/MacOS/"
dylib=libSDL3.0.dylib
cat "$lib/$dylib" > "$d/Frameworks/$dylib"
install_name_tool -id "@loader_path/$dylib" "$d/Frameworks/$dylib"
old=$(otool -L build/garden | awk '/libSDL3/{print $1; exit}')
install_name_tool -change "$old" "@executable_path/../Frameworks/$dylib" "$d/MacOS/garden"
codesign --force --sign - --timestamp=none "$d/Frameworks/$dylib"
codesign --force --sign - --timestamp=none "$app"
codesign --verify --deep --strict "$app"
version=$(plutil -extract CFBundleShortVersionString raw "$d/Info.plist")
archive="dist/Monster-Garden-$version-mac-$(uname -m).zip"
cp README.md PLAY.md LICENSE dist/
(cd dist && zip -q -X -r "../build/archive-$$.zip" 'Monster Garden.app' README.md PLAY.md LICENSE)
mv "build/archive-$$.zip" "$archive"
printf '%s\n' "$archive"
