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
  check) set -- --headless --script "$PWD/check.gd" ;;
  render|trial) set -- --rendering-method gl_compatibility --rendering-driver opengl3 --position 8192,8192 --script "$PWD/check.gd" -- "--$1" ;;
  *) exit 2 ;;
esac
"$engine" --audio-driver Dummy --path ../game "$@"
