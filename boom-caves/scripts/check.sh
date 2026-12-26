#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
. ./tests/env.sh
mkdir -p evidence/v1.1.2
export BOOM_CAVES_SAVE="$(mktemp -d "$PWD/build/check.XXXXXX")"
compile tests/check.cpp build/check
build/check > evidence/v1.1.2/check.log
cat evidence/v1.1.2/check.log
