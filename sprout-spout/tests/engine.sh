#!/bin/bash
# Pass the absolute path of an existing LÖVE 11.5 executable.
set -eu
engine=${1:?Supply the LÖVE executable}
[[ -x $engine && $engine == /* ]]
cd "$(dirname "$0")/.."
root=$PWD
unset KNULLI_BUILD_PORTS
ports=$(./packaging/portmaster/build.sh)
archive="$ports/sproutspout/SproutSpout-1.0.0.love"
mkdir -p build/captures
work=$(mktemp -d "$root/build/engine.XXXXXX")
trap 'rm -rf "$work"' EXIT
mkdir "$work/home" "$work/silent" "$work/tmp"
run() {
    env -i HOME="$work/$1" CFFIXED_USER_HOME="$work/$1" TMPDIR="$work/tmp" \
        PATH=/usr/bin:/bin SPROUT_TEST="$2" ALSOFT_DRIVERS=null SDL_AUDIODRIVER=dummy \
        SDL_JOYSTICK_HIDAPI=0 SDL_JOYSTICK_MFI=0 SDL_JOYSTICK_IOKIT=0 \
        SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS=1 \
        "$engine" "$root/tests/engine" "$archive" "$root/tests" "$root/build/captures"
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
for image in bloom controls first-bend leak; do
    cmp "screenshots/$image.png" "build/captures/$image.png"
done
cmp screenshots/gameplay.png build/captures/route-9.png
cmp screenshots/moon.png build/captures/route-96.png
echo 'PASS all six 640x480 pictures match the packaged game'
