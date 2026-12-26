#!/bin/bash
set -eu
cd "$(dirname "$0")/../../.."
ports=${KNULLI_BUILD_PORTS:-"$PWD/build/knulli/ports"}
launcher='Sprout Spout.sh'
archive=SproutSpout-1.0.2.love
sources=(sprout-spout/game/{beds,board,conf,friends,game,gardens,hose,input,main,menu,pixel,save,scenery,sound,ui,view}.lua)
script="sprout-spout/packaging/portmaster/$launcher"
for path in build build/knulli "$ports" "$ports/sproutspout" "$ports/$launcher" "$ports/sproutspout/$archive" \
            sprout-spout/game "${sources[@]}" "$script"; do
    if [[ -L $path ]]; then
        printf 'Refusing symlink at %s\n' "$path" >&2
        exit 1
    fi
done
[[ ! -d "$ports/$launcher" && ! -d "$ports/sproutspout/$archive" ]]
export COPYFILE_DISABLE=1 LC_ALL=C TZ=UTC
mkdir -p build/knulli
stage=$(mktemp -d build/knulli/.sprout.XXXXXX)
trap 'rm -f "$stage"/*.lua "$stage/$archive" "$stage/$launcher" && rmdir "$stage"' EXIT

# Stable modes, timestamps, order and uncompressed bytes across fresh checkouts.
/usr/bin/install -m 644 "${sources[@]}" "$stage/"
touch -t 200001010000 "$stage"/*.lua
/usr/bin/zip -0qXj -MM "$stage/$archive" "$stage"/*.lua
/usr/bin/install -m 755 "$script" "$stage/$launcher"
mkdir -p "$ports/sproutspout"
mv -f "$stage/$archive" "$ports/sproutspout/$archive"
mv -f "$stage/$launcher" "$ports/$launcher"
printf '%s\n' "$ports"
