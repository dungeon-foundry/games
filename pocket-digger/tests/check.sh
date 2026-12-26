#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build evidence
dir=$(mktemp -d "$PWD/build/check.XXXXXX")
export HOME="$dir" SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy
unset POCKET_FALLBACK_DIR
./build.sh tests/check.c build/check
POCKET_SAVE_DIR="$dir/controls" build/check controls
POCKET_SAVE_DIR="$dir/limit" build/check limit
for step in lose lost retried; do POCKET_SAVE_DIR="$dir/lost" build/check "$step"; done
export POCKET_SAVE_DIR="$dir/conf"
mkdir "$dir/conf" "$dir/original"
for name in flight-1 flight-2 flight-3 dawn dusk; do
    echo "$name" > "$dir/original/$name.sav"
done
cp "$dir/original/"* "$dir/conf/"
build/check write
touch -t 202501010001 "$dir/conf/rescue-v1-3.sav"
build/check resume
printf broken > "$dir/conf/rescue-v1-1.sav"
build/check backup
test "$(cat "$dir/conf/rescue-v1-1.sav")" = broken
for file in "$dir/original/"*; do cmp "$file" "$dir/conf/${file##*/}"; done
printf unknown > "$dir/conf/rescue-v1-3.sav"
build/check full
test "$(cat "$dir/conf/rescue-v1-3.sav")" = unknown
: > "$dir/blocked"
export POCKET_SAVE_DIR="$dir/blocked/save"
build/check full
build/check picnic
POCKET_FALLBACK_DIR="$dir/fallback" build/check write
POCKET_SAVE_DIR="$dir/fallback" build/check resume
export POCKET_SAVE_DIR="$dir/damaged"
mkdir "$dir/damaged"
printf broken > "$dir/damaged/rescue-v1-1.sav"
build/check damaged
export POCKET_SAVE_DIR="$dir/crunch"
build/check connect
build/check reload
build/check home
./build.sh tests/draw-failure.c build/draw-failure
export POCKET_SAVE_DIR="$dir/draw"
status=0
printf '1 0 79 1\n5 0 79 0\n' | POCKET_OFFSCREEN=replay build/draw-failure || status=$?
test "$status" = 2
build/check draw
echo "PASS isolated legacy saves, lost cave resume, rotation, backups, blocked writes, retry, fallback, reload and presentation failure"
