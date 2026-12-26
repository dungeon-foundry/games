#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build evidence
dir=$(mktemp -d "$PWD/build/flight.XXXXXX")
zip="dist/Pocket-Digger-1.1.2-$(uname -m)-macOS.zip"
unzip -q "$zip" -d "$dir"
app="Pocket Digger 1.1.2.app"
diff -r "dist/$app" "$dir/$app"
codesign --verify --deep --strict "$dir/$app"
echo "profile=build/${dir##*/}/save"
shasum -a 256 "$zip" "$dir/$app/Contents/MacOS/Pocket Digger" evidence/route.txt
env -i HOME="$dir" PATH=/usr/bin:/bin TMPDIR="$dir" SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy \
    POCKET_OFFSCREEN=replay POCKET_SAVE_DIR="$dir/save" "$dir/$app/Contents/MacOS/Pocket Digger" < evidence/route.txt
