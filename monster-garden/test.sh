#!/bin/sh
set -eu
cd "$(dirname "$0")"
version=$(plutil -extract CFBundleShortVersionString raw src/Info.plist)
mkdir -p "evidence/$version" build
work=$(mktemp -d "$PWD/build/run.XXXXXX")
mkdir -p "$work/build" "$work/evidence" "$work/Test App"
export HOME="$work" TMPDIR="$work" SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy
sh build.sh -DTEST -o "$work/Test App/driver"
before=$(cksum "$work/Test App/driver")
(
    cd "$work"
    RUN="${1:-check}" "./Test App/driver"
    if test "${1:-check}" = check; then
        mkdir -p stick/build cards/build cards/evidence
        (cd stick && RUN=stick "../Test App/driver")
        (cd cards && RUN=cards "../Test App/driver")
        cp cards/evidence/*.png evidence/
        RUN=cold "./Test App/driver"
        RUN=restored "./Test App/driver"
    fi
)
test "$before" = "$(cksum "$work/Test App/driver")"
for image in "$work"/evidence/*.png; do
    if test -f "$image"; then cp "$image" "evidence/$version/"; fi
done
