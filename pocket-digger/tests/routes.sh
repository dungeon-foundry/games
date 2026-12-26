#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build evidence
unset POCKET_LEGACY_DIR POCKET_FALLBACK_DIR
export SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy
./build.sh tests/routes.c build/routes
for order in 0 1 2; do
    export POCKET_SAVE_DIR="$(mktemp -d "$PWD/build/order.XXXXXX")"
    export HOME="$POCKET_SAVE_DIR"
    build/routes "$order"
done
