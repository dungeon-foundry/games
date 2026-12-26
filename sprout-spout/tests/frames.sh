#!/bin/bash
# Compare decoded pixels, allowing for the browser's lower color precision.
set -eu
frames=${1:?Supply the fresh capture directory}
guide=$(dirname "$0")/../screenshots
for name in first-bend controls leak pour paused still-paused resumed bloom settled gameplay moon; do
    [[ $(magick identify -format %wx%h "$frames/$name.png") == 640x480 ]] || exit 1
done
match() {
    local actual=$1 expected=$2
    magick compare -fuzz 4% -metric AE "$actual" "$expected" null: 2>/dev/null || {
        echo "Unexpected pixels in $actual (expected $expected)" >&2
        exit 1
    }
}
region() {
    match "$frames/$1.png[$2]" "$guide/${3:-$1}.png[$2]"
}
# Opening prompt, controls including the dimmed TEST label, and leak.
region first-bend 512x40+20+422
region first-bend 28x28+260+172
region controls 572x374+34+48
region controls 128x16+400+442
region leak 80x16+140+234
region leak 24x10+228+196
# A paused menu must be present and stay frozen. Only the pipe can
# satisfy the moving tip checks, irrespective of scenery or character motion.
region paused 276x48+308+100 controls
cmp "$frames/paused.png" "$frames/still-paused.png"
match "$frames/pour.png[4x4+178+238]" 'xc:white'
match "$frames/pour.png[4x4+256+224]" 'xc:#344c61'
match "$frames/resumed.png[4x4+178+238]" 'xc:#63f9ff'
match "$frames/resumed.png[4x4+256+224]" 'xc:white'
# Both detours show the tip and partial fill. The first bed stays filled after bloom.
region gameplay 52x56+338+166
region moon 24x20+322+346
region gameplay 148x40+180+422
region bloom 440x40+48+422
region bloom 368x144+136+122
region settled 368x144+136+122 bloom
echo 'PASS six guide references, TEST/SKIP/NEXT, frozen pause, tip movement and settled pipes'
