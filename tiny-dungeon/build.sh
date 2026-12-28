#!/bin/sh
set -eu
cd "$(dirname "$0")"
root=$PWD
mkdir -p dist build/tmp build/cache
export TMPDIR="$root/build/tmp" CLANG_MODULE_CACHE_PATH="$root/build/cache"
prefix=${PREFIX:-$(dirname "$(dirname "$(command -v luajit)")")}
if ! "$prefix/bin/luajit" -v 2>&1 | grep -q '^LuaJIT 2\.1\.1795877850 ' ||
   ! grep -Fxq 'Version: 2.32.76' "$prefix/lib/pkgconfig/sdl2-compat.pc" ||
   ! grep -Fxq 'Version: 3.4.22' "$prefix/lib/pkgconfig/sdl3.pc"; then
 echo 'Expected LuaJIT 2.1.1795877850, sdl2-compat 2.32.76 and SDL3 3.4.22. Check PREFIX and notices.' >&2
 exit 1
fi
version=$(plutil -extract CFBundleShortVersionString raw packaging/Info.plist)
bundle="Tiny Dungeon $version.app"
stage=$(mktemp -d "$root/build/stage.XXXXXX")
app="$stage/$bundle"
bin="$app/Contents/MacOS"
fw="$app/Contents/Frameworks"
res="$app/Contents/Resources"
mkdir -p "$bin" "$fw" "$res/game" "$res/Licenses"
cp game/*.lua "$res/game/"
cp packaging/Play.txt "$res/"
icon="$stage/Hood.iconset"
mkdir -p "$icon"
"$prefix/bin/luajit" packaging/icon.lua "$stage"
for size in 16 32 128 256 512; do
 for scale in 1 2; do
  suffix=""
  if [ "$scale" = 2 ]; then suffix=@2x; fi
  sips -s format png "$stage/$((size*scale)).ppm" --out "$icon/icon_${size}x${size}${suffix}.png" >/dev/null
 done
done
iconutil -c icns "$icon" -o "$res/Hood.icns"
cp packaging/Info.plist "$app/Contents/"
# Keep only relative module defaults in the bundled interpreter, preserving offsets.
/usr/bin/perl -0777 -pe 's{(\./\?\.(?:lua|so));/[^\0]+}{$1 . ("\0" x (length($&) - length($1)))}ge' "$prefix/bin/luajit" > "$bin/luajit"
chmod 755 "$bin/luajit"
cp LICENSE packaging/licenses/*.txt "$res/Licenses/"
clang -arch arm64 -mmacosx-version-min=26.0 -Os -Wall -o "$bin/Tiny Dungeon" packaging/launch.c
for name in libSDL2.dylib libSDL3.dylib; do
 cat "$prefix/lib/$name" > "$fw/$name"
 if [ "$name" = libSDL2.dylib ]; then
  install_name_tool -rpath '@loader_path/../../../../opt/sdl3/lib' '@loader_path' "$fw/$name"
 fi
 install_name_tool -id "@loader_path/$name" "$fw/$name"
 codesign -f -s - "$fw/$name"
done
codesign -f -s - "$bin/luajit"
codesign -f -s - "$app"
codesign -v --deep --strict "$app"
mkdir -p "$stage/love"
for module in game/*.lua; do
 [ "$module" = game/mac.lua ] || cp "$module" "$stage/love/"
done
cp packaging/love/*.lua "$stage/love/"
(cd "$stage/love" && COPYFILE_DISABLE=1 /usr/bin/zip -0qX ../portable.love *.lua)
mv "$stage/portable.love" dist/TinyDungeon-$version-provisional.love
if [ -d "dist/$bundle" ]; then
 mv "dist/$bundle" "$stage/previous.app"
fi
mv "$app" dist/
(cd dist && COPYFILE_DISABLE=1 /usr/bin/zip -qrX "$stage/mac.zip" "$bundle")
mv "$stage/mac.zip" dist/TinyDungeon-$version-mac-arm64.zip
rm -rf "$stage"
