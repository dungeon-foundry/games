#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build/tmp build/cache
export TMPDIR="$PWD/build/tmp" CLANG_MODULE_CACHE_PATH="$PWD/build/cache"
if [ -n "${SDL_PREFIX:-}" ]; then
    inc="$SDL_PREFIX/include"
    lib="$SDL_PREFIX/lib"
else
    pkg-config --atleast-version=3.4.0 sdl3
    inc=$(pkg-config --variable=includedir sdl3)
    lib=$(pkg-config --variable=libdir sdl3)
fi
"${CC:-clang}" -std=c11 -O2 -Wall -Wextra -Wpedantic -I"$inc" -L"$lib" \
    "${1:-src/main.c}" -o "${2:-build/pocket}" ${3:-} -lSDL3 -lm
