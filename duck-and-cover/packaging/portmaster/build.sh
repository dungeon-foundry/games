#!/bin/bash
# Match Tiny Dungeon's reproducible flat LÖVE archive. No native build tools.
set -eu
cd -- "$(dirname "$0")/../../.."
ports=${KNULLI_BUILD_PORTS:-"$PWD/build/knulli/ports"}
game=duckandcover
launcher='Duck & Cover.sh'
archive=DuckAndCover-1.0.2.love
sources=(duck-and-cover/game/{app,art,brain,conf,draw,game,icons,ink,input,main,menu,save,sound,worlds}.lua)
script="duck-and-cover/packaging/portmaster/$launcher"
for path in build build/knulli "$ports" "$ports/$game" "$ports/$launcher" "$ports/$game/$archive" \
            duck-and-cover/game "${sources[@]}" "$script"; do
    if [[ -L $path ]]; then
        printf 'Refusing to build through a symlink: %s\n' "$path" >&2
        exit 1
    fi
done
if [[ -d "$ports/$launcher" || -d "$ports/$game/$archive" ]]; then
    echo 'Expected files at the Duck & Cover output paths.' >&2
    exit 1
fi

mkdir -p build/knulli
stage=$(mktemp -d build/knulli/.duck.XXXXXX)
trap 'rm -rf -- "$stage"' EXIT
export COPYFILE_DISABLE=1 LC_ALL=C TZ=UTC
/usr/bin/install -m 644 "${sources[@]}" "$stage/"
touch -t 200001010000 "$stage"/*.lua
/usr/bin/zip -0qXj -MM "$stage/$archive" "$stage"/*.lua
/usr/bin/install -m 755 "$script" "$stage/$launcher"

mkdir -p "$ports/$game"
mv -f "$stage/$archive" "$ports/$game/$archive"
mv -f "$stage/$launcher" "$ports/$launcher"
printf '%s\n' "$ports"
