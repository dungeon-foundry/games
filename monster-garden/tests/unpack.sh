#!/bin/sh
# Exercise the exact packaged executable. SDL dummy output stays in this scratch tree.
set -eu
cd "$(dirname "$0")/.."
version=$(plutil -extract CFBundleShortVersionString raw src/Info.plist)
mkdir -p build "evidence/$version"
dir=$(mktemp -d "$PWD/build/Extraction with spaces.XXXXXX")
mkdir "$dir/Relocated App" "$dir/Sandbox" "$dir/build" "$dir/evidence"
unzip -q "dist/Monster-Garden-$version-mac-$(uname -m).zip" -d "$dir/Relocated App"
app="$dir/Relocated App/Monster Garden.app"
exe="$app/Contents/MacOS/garden"
lib="$app/Contents/Frameworks/libSDL3.0.dylib"
codesign --verify --deep --strict "$app"
cmp README.md "$dir/Relocated App/README.md"
cmp LICENSE "$dir/Relocated App/LICENSE"
cmp LICENSE "$app/Contents/Resources/LICENSE"
cmp "${SDL_LICENSE:-SDL3-LICENSE.txt}" "$app/Contents/Resources/SDL3-LICENSE.txt"
test -x "$exe"
info="$app/Contents/Info.plist"
test "$(plutil -extract CFBundleShortVersionString raw "$info")" = "$version"
min=$(plutil -extract LSMinimumSystemVersion raw "$info")
for binary in "$exe" "$lib"; do
    actual=$(vtool -show-build "$binary" | awk '/minos/{print $2}')
    printf '%s minimum macOS %s (bundle %s)\n' "$(basename "$binary")" "$actual" "$min"
    test "$actual" = "$min"
    otool -L "$binary" | tail -n +2 | grep -Ev '^[[:space:]]+(@executable_path/../Frameworks/libSDL3.0.dylib|@loader_path/libSDL3.0.dylib|/System/Library/|/usr/lib/)' && exit 1
    if otool -l "$binary" | grep -q LC_RPATH; then exit 1; fi
done
printf 'PASS signature, executable, SDL license, system or bundle dependencies only, no rpaths\n'
launch_game(){
    (
        cd "$dir/Sandbox"
        /usr/bin/sandbox-exec -p '(version 1)(allow default)(deny network*)' /usr/bin/env -i PATH=/usr/bin:/bin HOME="$PWD" TMPDIR="$PWD" SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_VIDEO_DUMMY_SAVE_FRAMES=1 DYLD_PRINT_LIBRARIES=1 "$exe" >run.log 2>&1 &
        pid=$!
        i=0
        while [ "$i" -lt 100 ]; do
            set -- SDL_window*.bmp
            if [ "$#" -ge 5 ]; then break; fi
            if ! kill -0 "$pid" 2>/dev/null; then cat run.log; exit 1; fi
            sleep 0.05
            i=$((i+1))
        done
        kill -TERM "$pid"
        wait "$pid"
        test "$#" -ge 5
        grep -q 'Monster Garden.app/Contents/Frameworks/libSDL3.0.dylib' run.log
        if grep -E '/(opt/homebrew|usr/local|Cellar)/' run.log; then exit 1; fi
        printf 'PASS offline isolated offscreen launch and SDL signal exit, %s+ frames, bundled library loaded\n' "$#"
        cp "$4" "$dir/fourth.bmp"
        rm -f SDL_window*.bmp run.log
    )
}
launch_game
cp "$dir/fourth.bmp" "evidence/$version/unpacked.bmp"
# Make a real wave-two checkpoint in the driver, then cold-start the actual
# app with only this save in a throwaway HOME and compare its rendered frame.
sh build.sh -DTEST -o "$dir/fixture"
(cd "$dir" && HOME="$dir" TMPDIR="$dir" SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy RUN=fixture ./fixture)
cp -R "$dir/build/test-home/Library" "$dir/Sandbox/"
launch_game
diff -r "dist/Monster Garden.app" "$app"
for frame in "$dir"/evidence/expected*.bmp; do
    if cmp -s "$frame" "$dir/fourth.bmp"; then
        printf 'PASS extracted app loaded wave two, exact match to %s\n' "$(basename "$frame")"
        exit 0
    fi
done
echo 'Wave two screenshot mismatch' >&2
exit 1
