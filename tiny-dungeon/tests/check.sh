#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
work=$(mktemp -d "$PWD/build/check.XXXXXX")
trap 'rm -rf "$work"' EXIT
version=$(plutil -extract CFBundleShortVersionString raw packaging/Info.plist)
bundle="Tiny Dungeon $version.app"
base="$work/Unpacked Game"
app="$base/$bundle"
export HOME="$work" TMPDIR="$work"
unzip -qq dist/TinyDungeon-$version-mac-arm64.zip -d "$base"
codesign --verify --strict --deep "$app"
cmp packaging/Info.plist "$app/Contents/Info.plist"
cmp packaging/Play.txt "$app/Contents/Resources/Play.txt"
for binary in "$app"/Contents/MacOS/* "$app"/Contents/Frameworks/*; do
 lipo -verify_arch arm64 "$binary"
 vtool -show-build "$binary" | grep -Eq 'minos 26\.0$'
done
diff -r game "$app/Contents/Resources/game"
test ! -d "$app/Contents/Resources/tests"
cmp LICENSE "$app/Contents/Resources/Licenses/LICENSE"
for license in LuaJIT SDL2-compat SDL3; do
 cmp "packaging/licenses/$license.txt" "$app/Contents/Resources/Licenses/$license.txt"
done
echo 'PASS extracted signature, matching game files and runtime notices'
tests/run trace "$work/isolated home" "$app" >"$work/launch" 2>"$work/trace"
for lib in libSDL2.dylib libSDL3.dylib; do
 grep -F "$app/Contents/Frameworks/$lib" "$work/trace" >/dev/null
done
if grep -E '/(opt/homebrew|usr/local|Cellar)/' "$work/trace" >/dev/null; then
 echo 'Unexpected external dependency' >&2
 exit 1
fi
test -s "$work/isolated home/Library/Application Support/Tiny Dungeon/trail0.dat"
echo 'PASS relocated app, local SDL libraries, isolated HOME, default save folder'
TINY_DUNGEON_SAVE="$work" "$app/Contents/MacOS/luajit" tests/passive.lua
mkdir -p "$work/state/trail0.dat"
(cd "$app/Contents/Resources" && ../MacOS/luajit "$OLDPWD/tests/checkpoints.lua" "$work/state")
tests/run checks "$work/combat" "$app"
tests/run charm "$work/combat" "$app" >/dev/null
tests/run health "$work/combat" "$app" >/dev/null
echo 'PASS charm checkpoint, damage, mute, mid-room save and room-entry health on relaunch'
tests/run smoke "$work/exit" "$app" >/dev/null
for slot in 0 1 both; do
 locked="$work/locked-$slot"
 mkdir "$locked"
 cp -R "$work/exit/save" "$locked/"
 if [ "$slot" = both ]; then chmod 000 "$locked/save/"*.dat
 else chmod 000 "$locked/save/trail$slot.dat"; fi
 tests/run locked "$locked" "$app" >"$locked/log"
 chmod 600 "$locked/save/"*.dat
 diff -r "$work/exit/save" "$locked/save"
 tests/run resume "$locked" "$app" >/dev/null
done
echo 'PASS unreadable newest, older or both in writable folders preserve both slots and recover on relaunch'
mkdir "$work/backup"
cp -R "$work/exit/save" "$work/backup/"
tests/run resume "$work/exit" "$app" >/dev/null
printf truncated >"$work/backup/save/trail0.dat"
tests/run backup "$work/backup" "$app" >/dev/null
printf broken >"$work/backup/save/trail0.dat"
printf broken >"$work/backup/save/trail1.dat"
tests/run reset "$work/backup" "$app" >/dev/null
tests/run deny "$work/deny" "$app" >/dev/null
echo 'PASS save and exit, resume, one and two corrupt slots, blocked storage warning and exit'
unzip -qq dist/TinyDungeon-$version-provisional.love -d "$work/portable"
test -f "$work/portable/main.lua"
test ! -e "$work/portable/mac.lua"
for module in "$work/portable/"*.lua; do
 "$app/Contents/MacOS/luajit" -e 'assert(loadfile(arg[1]))' - "$module" </dev/null
done
mkdir -p "$work/controller/trails"
(cd "$work/portable" && "$app/Contents/MacOS/luajit" "$OLDPWD/tests/love-pad.lua" "$work/controller")
if [ "${1:-}" = full ]; then
 tests/run fast "$work/fast" "$app"
 tests/run again "$work/fast" "$app"
 tests/run walk "$work/walk" "$app"
fi
diff -r "dist/$bundle" "$app"
