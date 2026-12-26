#!/bin/bash
set -eu
cd "$(dirname "$0")/../.."
./duck-and-cover/packaging/portmaster/build.sh >/dev/null
export CART="$PWD/build/knulli/ports/duckandcover/DuckAndCover-1.0.0.love"
export PILOT="$PWD/duck-and-cover/tests/pilot.lua"
home=$(mktemp -d "$PWD/build/duck-pad.XXXXXX")
trap 'rm -rf -- "$home"' EXIT
export HOME=$home CFFIXED_USER_HOME=$home XDG_DATA_HOME=$home TMPDIR=$home DUCK_TEST_HOME=$home
export ALSOFT_DRIVERS=null SDL_AUDIODRIVER=dummy
export SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS=1
if [[ ${1:-} == --profile ]]; then
    PROFILE=1 "${LOVE:-love}" "$PWD/duck-and-cover/tests/love"
    exit
fi
for control in dpad stick; do
    CONTROL="$control" "${LOVE:-love}" "$PWD/duck-and-cover/tests/love"
    RELOAD=1 "${LOVE:-love}" "$PWD/duck-and-cover/tests/love"
done
