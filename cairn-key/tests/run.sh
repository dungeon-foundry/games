#!/bin/sh
set -eu
cd "$(dirname "$0")"
engine=${GODOT:-"$HOME/.local/bin/godot-4.1.3"}
mkdir -p work
home=$(mktemp -d "$PWD/work/test.XXXXXX")
trap 'rm -rf "$home"' EXIT
export HOME="$home" TMPDIR="$home/" XDG_CONFIG_HOME="$home" XDG_DATA_HOME="$home" XDG_CACHE_HOME="$home"
export SDL_AUDIODRIVER=dummy SDL_AUDIO_DRIVER=dummy ALSOFT_DRIVERS=null
case ${1:-check} in
  check) set -- --headless --fixed-fps 60 --script "$PWD/check.gd" ;;
  pack) perl ../../handheld/godot/pack.pl cairn-key >"$home/CairnKey.pck"
    set -- --headless --fixed-fps 60 --main-pack "$home/CairnKey.pck" --script "$PWD/check.gd" ;;
  render|profile) set -- --rendering-method gl_compatibility --rendering-driver opengl3 --position 8192,8192 --script "$PWD/check.gd" -- "--$1" ;;
  *) exit 2 ;;
esac
status=0
"$engine" --audio-driver Dummy --path ../game "$@" >"$home/log" 2>&1 || status=$?
cat "$home/log"
if grep -Eq 'ERROR:|FAIL|TIMEOUT' "$home/log" || ! grep -q 'Cairn Key PASS' "$home/log"; then
  exit 1
fi
exit "$status"
