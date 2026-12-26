#!/bin/bash
# Pass the absolute path of an existing LÖVE 11.5 executable.
set -eu
engine=${1:?Supply the LÖVE executable}
[[ -x $engine && $engine == /* ]]
cd "$(dirname "$0")/.."
root=$PWD
unset KNULLI_BUILD_PORTS
ports=$(./packaging/portmaster/build.sh)
archive="$ports/sproutspout/SproutSpout-1.0.2.love"
mkdir -p build
work=$(mktemp -d "$root/build/engine.XXXXXX")
trap 'rm -rf "$work"' EXIT
mkdir "$work/captures" "$work/home" "$work/silent" "$work/tmp"
run() {
    env -i HOME="$work/$1" CFFIXED_USER_HOME="$work/$1" TMPDIR="$work/tmp" \
        PATH=/usr/bin:/bin SPROUT_TEST="$2" ALSOFT_DRIVERS=null SDL_AUDIODRIVER=dummy \
        SDL_JOYSTICK_HIDAPI=0 SDL_JOYSTICK_MFI=0 SDL_JOYSTICK_IOKIT=0 \
        SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS=1 \
        "$engine" "$root/tests/engine" "$archive" "$root/tests" "$work/captures"
}
if [[ ${2-} == --paced ]]; then
    shasum -a 256 "$archive"
    run home paced
    exit
fi
run home gold
run home resume
run silent silent
run silent resume-silent
bash tests/frames.sh "$work/captures"
