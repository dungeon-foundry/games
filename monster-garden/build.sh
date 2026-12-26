#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build/tmp
export TMPDIR="$PWD/build/tmp"
. ./tools/sdl.sh
clang -std=c11 -O2 -Wall -Wextra -Wpedantic -I"$inc" -L"$lib" -lSDL3 src/*.c -o build/garden "$@"
