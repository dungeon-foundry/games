#!/bin/bash
set -eu
export SDL_AUDIODRIVER=dummy SDL_AUDIO_DRIVER=dummy ALSOFT_DRIVERS=null
cd "$(dirname "$0")"
mkdir -p build
out=$(mktemp -d "$PWD/build/check.XXXXXX")
trap 'rm -rf "$out"' EXIT
mkdir -p "$out"/{pad,stick}{1,2,3,4}/forge "$out"/unreadable/forge/bell0.sav "$out"/{backup,legacy,gift}/forge
mkdir -p "$out"/return/forge "$out"/failure/forge/bell1.sav.tmp
cd ../game
luajit ../tests/guardians.lua
luajit ../tests/proof.lua "$out" "${1:-256}"
