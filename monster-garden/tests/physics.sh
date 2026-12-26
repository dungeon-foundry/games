#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/tmp
export TMPDIR="$PWD/build/tmp"
clang -std=c11 -O2 -Wall -Wextra -Wpedantic -fsanitize=undefined -fno-sanitize-recover=all tests/physics.c -o build/physics
./build/physics
clang -std=c11 -O2 -Wall -Wextra -Wpedantic tests/routes.c src/game.c -o build/routes
./build/routes
