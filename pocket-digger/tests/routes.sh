#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build evidence
unset POCKET_FALLBACK_DIR
export SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy
python3 tests/budgets.py > build/routes.txt
./build.sh tests/routes.c build/routes
for flower in 0 1; do
    export POCKET_SAVE_DIR="$(mktemp -d "$PWD/build/routes.XXXXXX")"
    export HOME="$POCKET_SAVE_DIR"
    build/routes "$flower" < build/routes.txt
done
