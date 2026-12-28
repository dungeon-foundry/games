#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build evidence/v1.1.2
dir=$(mktemp -d "$PWD/build/New Parent.XXXXXX")
mkdir "$dir/boom-caves"
cp -R README.md NOTES.md LICENSE scripts src tests "$dir/boom-caves/"
(
    cd "$dir/boom-caves"
    test ! -e dist && test ! -e build
    sh scripts/package.sh
    sh scripts/verify.sh
    sh scripts/check.sh
    sh scripts/play.sh fast
) > evidence/v1.1.2/relocated.log
tail -8 evidence/v1.1.2/relocated.log
