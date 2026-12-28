#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
. ./scripts/common.sh
app="dist/Boom Caves.app"
dest="$app/Contents"
lib="libSDL3.0.dylib"
mkdir -p "$dest/MacOS" "$dest/Frameworks" "$dest/Resources" build/Caves.iconset
compile src/main.cpp build/BoomCaves
compile scripts/icon.cpp build/icon
build/icon
iconutil -c icns -o "$dest/Resources/Caves.icns" build/Caves.iconset
cp src/Info.plist "$dest/"
cp README.md NOTES.md LICENSE "$dest/Resources/"
cp build/BoomCaves "$dest/MacOS/"
cat "$SDL_LIB/$lib" > "$dest/Frameworks/$lib"
old=$(otool -D "$SDL_LIB/$lib" | tail -1)
ref="@executable_path/../Frameworks/$lib"
install_name_tool -id "@rpath/$lib" "$dest/Frameworks/$lib"
install_name_tool -change "$old" "$ref" "$dest/MacOS/BoomCaves"
# Copy upstream's full zlib notice directly from the installed official header.
sed -n '1,/^\*\//p' "$SDL_INCLUDE/SDL3/SDL.h" > "$dest/Resources/SDL3-LICENSE.txt"
grep -q 'notice may not be removed' "$dest/Resources/SDL3-LICENSE.txt"
printf '%s\n' "$SDL_VERSION" > "$dest/Resources/SDL3-VERSION.txt"
codesign --force -s - "$dest/Frameworks/$lib"
codesign --force -s - "$app"
codesign --verify --deep --strict "$app"
archive="Boom-Caves-1.1.2-macOS-$(uname -m).zip"
(cd dist && COPYFILE_DISABLE=1 zip -q -X -r "../build/$archive" "Boom Caves.app")
COPYFILE_DISABLE=1 zip -q -X "build/$archive" README.md NOTES.md LICENSE
mv -f "build/$archive" dist/
printf '%s\n' "Created $app and dist/$archive"
