#!/bin/bash
set -eu
cd "$(dirname "$0")/../.."
export SDL_AUDIODRIVER=dummy SDL_AUDIO_DRIVER=dummy ALSOFT_DRIVERS=null
ports=$(./crate-quay/packaging/portmaster/build.sh)
root=$PWD
out=$(mktemp -d "$root/build/quay.XXXXXX")
trap 'rm -rf "$out"' EXIT
mkdir -p "$out/pier" "$out/recovery" "$out/unreadable/pier/quay0.sav"
unzip -q "$ports/cratequay/CrateQuay-0.1.0.love" -d "$out/game"
(cd "$out/game" && luajit "$root/crate-quay/tests/proof.lua" "$root/crate-quay/tests" "$out")
if [[ $# == 1 ]]; then
    # Compare the served cartridge to this same source tree before replay.
    PYTHONPATH=web python3 - "$out" <<'PY'
import sys
from pathlib import Path
import arcade
arcade.package('crate-quay', arcade.LUA['crate-quay'], Path(sys.argv[1]))
PY
    PLAYWRIGHT_BROWSERS_PATH="$root/web/build/browsers" node web/tests/quay.mjs "$1" "$out"
fi
