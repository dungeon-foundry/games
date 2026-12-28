#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
work=$(mktemp -d "$PWD/build/Archive Check.XXXXXX")
version=2.1.0
app="Pocket Digger $version.app"
zip="dist/Pocket-Digger-$version-$(uname -m)-macOS.zip"
unzip -tq "$zip"
unzip -q "$zip" -d "$work"
cmp PLAY.md "$work/PLAY.md"
cmp LICENSE "$work/$app/Contents/Resources/LICENSE"
cmp "${SDL_LICENSE:-SDL3-LICENSE.txt}" "$work/$app/Contents/Resources/SDL3-LICENSE.txt"
(
  cd "$work"
  exe="$app/Contents/MacOS/Pocket Digger"
  lib="$app/Contents/Frameworks/libSDL3.0.dylib"
  test "$(plutil -extract CFBundleShortVersionString raw "$app/Contents/Info.plist")" = "$version"
  test "$(plutil -extract SDL_FILESYSTEM_BASE_DIR_TYPE raw "$app/Contents/Info.plist")" = parent
  minimum=$(plutil -extract LSMinimumSystemVersion raw "$app/Contents/Info.plist")
  test "$minimum" = 26.0
  plutil -lint "$app/Contents/Info.plist"
  codesign --verify --deep --strict --verbose=1 "$app"
  test -x "$exe"
  test -s "$app/Contents/Resources/Pocket.icns"
  test -s PLAY.md
  grep -q 'misrepresented' "$app/Contents/Resources/SDL3-LICENSE.txt"
  test "$(find . -type f | wc -l)" -eq 8
  for f in "$exe" "$lib" "$app/Contents/Info.plist" PLAY.md; do
    if strings "$f" | grep -Eq '/(Users/|home/|opt/homebrew|private/tmp|Cellar/)'; then
      echo "unexpected private or build path" >&2
      exit 1
    fi
    case "$f" in *.plist|*.md) continue;; esac
    target=$(otool -arch arm64 -l "$f" | awk '$1=="minos" {print $2}')
    echo "$f arm64 minos=$target Finder=$minimum"
    test "$target" = "$minimum"
    if otool -L "$f" | tail -n +2 | grep -vE '^[[:space:]]+(/System/|/usr/lib/|@executable_path/|@rpath/libSDL3.0.dylib)'; then exit 1; fi
  done
  otool -L "$exe"
  mkdir 'Different Working Directory' 'Local Profile'
  cd 'Different Working Directory'
  env -i PATH=/usr/bin:/bin HOME="$work/Local Profile" TMPDIR="$work" \
      DYLD_PRINT_LIBRARIES=1 SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy \
      POCKET_OFFSCREEN=1 POCKET_SAVE_DIR="$work/Isolated Check" \
      "../$exe" 2> "$work/loader.log"
  grep -Fq "/$lib" "$work/loader.log"
  if grep -Eq '/(opt/homebrew|usr/local|Cellar)/' "$work/loader.log"; then exit 1; fi
  test -d "$work/Isolated Check"
  rm "$work/loader.log"
  echo 'PASS. Dynamic loader reported bundled SDL3, no installed third-party paths. Private save root used.'
)
diff -r "dist/$app" "$work/$app"
python3 tests/extracted.py "$work"
