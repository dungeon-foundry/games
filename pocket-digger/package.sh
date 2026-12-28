#!/bin/sh
set -eu
cd "$(dirname "$0")"
export COPYFILE_DISABLE=1
mkdir -p build/Pocket.iconset
export TMPDIR="$PWD/build/tmp"
./build.sh packaging/icon.c build/icon
build/icon
for size in 16 32 128 256 512; do
    cp "build/icon$size.png" "build/Pocket.iconset/icon_${size}x$size.png"
    cp "build/icon$((size*2)).png" "build/Pocket.iconset/icon_${size}x$size@2x.png"
done
mkdir -p dist
stage=$(mktemp -d "$PWD/build/Package.XXXXXX")
name="Pocket Digger 2.1.0.app"
app="$stage/$name"
base="$app/Contents"
exe="$base/MacOS/Pocket Digger"
lib=libSDL3.0.dylib
mkdir -p "$base/MacOS" "$base/Frameworks" "$base/Resources"
iconutil -c icns build/Pocket.iconset -o "$base/Resources/Pocket.icns"
./build.sh src/main.c "$exe"
if [ -n "${SDL_PREFIX:-}" ]; then
    libdir="$SDL_PREFIX/lib"
else
    libdir=$(pkg-config --variable=libdir sdl3)
fi
notice="${SDL_LICENSE:-SDL3-LICENSE.txt}"
grep -q 'misrepresented' "$notice"
cat "$libdir/$lib" > "$base/Frameworks/$lib"
cp LICENSE "$base/Resources/"
cp "$notice" "$base/Resources/SDL3-LICENSE.txt"
original=$(otool -D "$base/Frameworks/$lib" | tail -1)
install_name_tool -id "@rpath/$lib" "$base/Frameworks/$lib"
install_name_tool -change "$original" "@executable_path/../Frameworks/$lib" "$exe"
cat > "$base/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>CFBundleIconFile</key><string>Pocket.icns</string>
<key>CFBundleName</key><string>Pocket Digger</string>
<key>CFBundleExecutable</key><string>Pocket Digger</string>
<key>CFBundleIdentifier</key><string>local.pocketdigger.game</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>CFBundleVersion</key><string>6</string>
<key>CFBundleShortVersionString</key><string>2.1.0</string>
<key>NSHighResolutionCapable</key><true/>
<key>SDL_FILESYSTEM_BASE_DIR_TYPE</key><string>parent</string>
</dict></plist>
PLIST
# Finder needs the higher deployment target, not the SDK version.
for file in "$exe" "$base/Frameworks/$lib"; do
    target=$(vtool -arch arm64 -show-build "$file" | awk '$1=="minos" {print $2}')
    test -n "$target"
    echo "$target"
done > "$stage/targets"
minimum=$(sort -V "$stage/targets" | tail -1)
plutil -insert LSMinimumSystemVersion -string "$minimum" "$base/Info.plist"
codesign --force --sign - --timestamp=none "$base/Frameworks/$lib"
codesign --force --sign - --timestamp=none "$app"
codesign --verify --deep --strict "$app"
for file in "$exe" "$base/Frameworks/$lib"; do
    if otool -L "$file" | tail -n +2 | grep -vE '^[[:space:]]+(/System/|/usr/lib/|@executable_path/|@rpath/libSDL3.0.dylib)'; then exit 1; fi
done
cp PLAY.md "$stage/"
archive=Pocket-Digger-2.1.0-$(uname -m)-macOS.zip
(cd "$stage" && zip -q -r "$archive" "$name" PLAY.md)
if test -e "dist/$name"; then mv "dist/$name" "$stage/Previous.app"; fi
mv "$app" "$stage/$archive" "$stage/PLAY.md" dist/
