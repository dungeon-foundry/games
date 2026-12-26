#!/bin/bash
# Build just Tiny Dungeon for the local KNULLI export, independently of the Mac app.
set -eu
cd "$(dirname "$0")/../../.."

ports=${KNULLI_BUILD_PORTS:-"$PWD/build/knulli/ports"}
launcher='Tiny Dungeon.sh'
archive=TinyDungeon-1.2.0-provisional.love
for path in build build/knulli "$ports" "$ports/tinydungeon" "$ports/$launcher" "$ports/tinydungeon/$archive"; do
    if [[ -L "$path" ]]; then
        printf 'Refusing to build through a symlink: %s\n' "$path" >&2
        exit 1
    fi
done
if [[ -d "$ports/$launcher" || -d "$ports/tinydungeon/$archive" ]]; then
    echo 'Expected files at the Tiny Dungeon output paths.' >&2
    exit 1
fi

mkdir -p build/knulli
stage=$(mktemp -d build/knulli/.tiny.XXXXXX)
trap 'rm -f "$stage"/*.lua "$stage/$archive" "$stage/$launcher" && rmdir "$stage"' EXIT

# ZIP stores file times even with -X. Normalize only the staged copies so a
# fresh checkout of the same Lua sources produces the same archive.
export COPYFILE_DISABLE=1 LC_ALL=C TZ=UTC
/usr/bin/install -m 644 \
    tiny-dungeon/game/{actors,art}.lua tiny-dungeon/packaging/love/conf.lua \
    tiny-dungeon/game/{game,ink}.lua tiny-dungeon/packaging/love/main.lua \
    tiny-dungeon/game/{routes,save,sound,view}.lua "$stage/"
touch -t 200001010000 "$stage"/*.lua
/usr/bin/zip -0qXj -MM "$stage/$archive" "$stage"/*.lua
/usr/bin/install -m 755 "tiny-dungeon/packaging/portmaster/$launcher" "$stage/$launcher"

mkdir -p "$ports/tinydungeon"
mv -f "$stage/$archive" "$ports/tinydungeon/$archive"
mv -f "$stage/$launcher" "$ports/$launcher"
printf '%s\n' "$ports"
