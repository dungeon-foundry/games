#!/bin/bash
set -eu
cd "$(dirname "$0")/../../.."
ports=${KNULLI_BUILD_PORTS:-"$PWD/build/knulli/ports"}
launcher='Crate Quay.sh'
archive=CrateQuay-0.1.0.love
sources=(crate-quay/game/{board,conf,game,input,main,pixel,rooms,save,view}.lua)
script="crate-quay/packaging/portmaster/$launcher"
for path in build build/knulli "$ports" "$ports/cratequay" "$ports/$launcher" "$ports/cratequay/$archive" \
            crate-quay/game "${sources[@]}" "$script"; do
    if [[ -L $path ]]; then
        printf 'Refusing symlink at %s\n' "$path" >&2
        exit 1
    fi
done
[[ ! -d "$ports/$launcher" && ! -d "$ports/cratequay/$archive" ]]
export COPYFILE_DISABLE=1 LC_ALL=C TZ=UTC
mkdir -p build/knulli
stage=$(mktemp -d build/knulli/.quay.XXXXXX)
trap 'rm -f "$stage"/*.lua "$stage/$archive" "$stage/$launcher" && rmdir "$stage"' EXIT

# Stable modes, timestamps, order and uncompressed bytes across fresh checkouts.
/usr/bin/install -m 644 "${sources[@]}" "$stage/"
touch -t 200001010000 "$stage"/*.lua
/usr/bin/zip -0qXj -MM "$stage/$archive" "$stage"/*.lua
/usr/bin/install -m 755 "$script" "$stage/$launcher"
mkdir -p "$ports/cratequay"
mv -f "$stage/$archive" "$ports/cratequay/$archive"
mv -f "$stage/$launcher" "$ports/$launcher"
printf '%s\n' "$ports"
