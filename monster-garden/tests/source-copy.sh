#!/bin/sh
# Build from only the editable inputs in a checkout with a different parent.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
copy="$(mktemp -d "$PWD/build/New checkout.XXXXXX")/monster-garden"
mkdir "$copy"
cp -R src tests tools README.md PLAY.md LICENSE SDL3-LICENSE.txt build.sh test.sh package.sh "$copy/"
(
    cd "$copy"
    test ! -e dist && test ! -e build && test ! -e evidence
    test -z "$(find . -type f \( -name '*.dylib' -o -name '*.sav' -o -name '*.zip' -o -name '*.o' \))"
    echo "Clean source copy in a new parent containing spaces"
    sh build.sh
    sh test.sh
    sh tests/physics.sh
    sh package.sh
    sh tests/unpack.sh
    sh test.sh full >evidence/campaign.log
    tail -n 5 evidence/campaign.log
)
echo "PASS source-only build, tests, package and isolated launch"
