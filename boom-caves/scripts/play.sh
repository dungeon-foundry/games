#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
. ./tests/env.sh
mkdir -p evidence/v1.1.2
mode=${1:-fast}
case "$mode" in fast|realtime|short|sprint|mastery|mastery-fast) ;; *) exit 2;; esac
export BOOM_CAVES_SAVE="$(mktemp -d "$PWD/build/session.XXXXXX")"
compile tests/play.cpp "build/play-$mode"
"build/play-$mode" "$mode" > "evidence/v1.1.2/$mode.log"
tail -5 "evidence/v1.1.2/$mode.log"
