#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p evidence build
unset POCKET_FALLBACK_DIR
export SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy
export POCKET_SAVE_DIR="$(mktemp -d "$PWD/build/test.XXXXXX")"
python3 tests/budgets.py > build/routes.txt
./build.sh tests/play.c build/play
export HOME="$POCKET_SAVE_DIR"
build/play < build/routes.txt
