#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build evidence
dir=$(mktemp -d "$PWD/build/check.XXXXXX")
export HOME="$dir"
unset POCKET_LEGACY_DIR POCKET_FALLBACK_DIR
export SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy
./build.sh tests/check.c build/check
export POCKET_SAVE_DIR="$dir/player"
POCKET_SAVE_DIR="$dir/stick" build/check stick
build/check basic
cp -R "$POCKET_SAVE_DIR" "$dir/read-error"
build/check resume
cp -R "$POCKET_SAVE_DIR" "$dir/stable"
cp -R "$POCKET_SAVE_DIR" "$dir/another"
touch -t 202501010001 "$dir/stable"/*.sav
latest=$(ls -t "$POCKET_SAVE_DIR"/*.sav | head -1)
# Copying files in arbitrary order must not roll back a checkpoint.
touch -t 202501010001 "$dir/another/${latest##*/}"
POCKET_SAVE_DIR="$dir/another" build/check reordered
# Put the newest checkpoint first so an equal serial in a later slot
# would lose on reload if we simply took the first match.
protected="$dir/read-error/flight-1.sav"
cp -p "$latest" "$protected"
chmod 000 "$protected"
test ! -r "$protected"
POCKET_SAVE_DIR="$dir/read-error" build/check unreadable
chmod 600 "$protected"
cmp "$latest" "$protected"
POCKET_SAVE_DIR="$dir/read-error" build/check restored
# Disrupt only the newest of our throwaway saves.
printf 'truncated' > "$latest"
build/check corrupt
test "$(cat "$latest")" = truncated
# Keep the rest of the future slot, including its valid payload checksum.
cp "$dir/stable/flight-1.sav" "$dir/future"
printf '3GDP' | dd of="$dir/future" conv=notrunc 2>/dev/null
cp "$dir/future" "$POCKET_SAVE_DIR/flight-1.sav"
printf 'bad' > "$POCKET_SAVE_DIR/flight-2.sav"
printf 'bad' > "$POCKET_SAVE_DIR/flight-3.sav"
build/check both
cmp "$dir/future" "$POCKET_SAVE_DIR/flight-1.sav"
export POCKET_SAVE_DIR="$dir/legacy"
build/check legacy
cp "$dir/legacy/dawn.sav" "$dir/original"
# Current profiles always outrank late writes by old versions.
cp "$dir/original" "$dir/stable/dusk.sav"
POCKET_SAVE_DIR="$dir/stable" build/check reordered
POCKET_SAVE_DIR="$dir/another" POCKET_LEGACY_DIR="$dir/legacy" build/check reordered
cp -R "$dir/legacy" "$dir/old-primary"
POCKET_SAVE_DIR="$dir/old-primary" POCKET_FALLBACK_DIR="$dir/stable" build/check reordered
cmp "$dir/original" "$dir/stable/dusk.sav"
cmp "$dir/original" "$dir/legacy/dawn.sav"
# Import is still allowed when there is no valid current save.
export POCKET_SAVE_DIR="$dir/import"
POCKET_LEGACY_DIR="$dir/legacy" build/check migrated
build/check migrated
cmp "$dir/original" "$dir/legacy/dawn.sav"
echo "PASS mixed backups, current-first across locations and legacy-only migration."
# A regular file blocks creation of both child directories without chmod.
: > "$dir/locked"
export POCKET_SAVE_DIR="$dir/locked/unwritable"
export POCKET_FALLBACK_DIR="$dir/fallback"
build/check readonly
build/check fallback
export POCKET_FALLBACK_DIR="$dir/locked/blocked"
build/check nosave
unset POCKET_FALLBACK_DIR
export POCKET_SAVE_DIR="$dir/choice"
build/check choice
POCKET_SAVE_DIR="$dir/clues" build/check clues
export POCKET_SAVE_DIR="$dir/opening"
build/check loop
./build.sh tests/draw-failure.c build/draw-failure
export POCKET_SAVE_DIR="$dir/draw"
# Move right, then fail before the periodic checkpoint.
status=0
printf '1 0 79 1\n5 0 79 0\n' | POCKET_OFFSCREEN=replay build/draw-failure || status=$?
test "$status" = 2
build/check draw
