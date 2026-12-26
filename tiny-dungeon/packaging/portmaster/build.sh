#!/bin/bash
# Build just Tiny Dungeon for the local KNULLI export, independently of the Mac app.
set -eu
cd "$(dirname "$0")/../../.."

ports=build/knulli/ports
launcher='Tiny Dungeon.sh'
archive=TinyDungeon-1.1.1-provisional.love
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
trap 'rm -f "$stage/$archive" "$stage/$launcher" && rmdir "$stage"' EXIT

# Start with a new archive so deleted modules cannot survive a rebuild.
COPYFILE_DISABLE=1 /usr/bin/zip -0qXj -MM "$stage/$archive" \
    tiny-dungeon/game/{actors,art}.lua tiny-dungeon/packaging/love/conf.lua \
    tiny-dungeon/game/{game,ink}.lua tiny-dungeon/packaging/love/main.lua \
    tiny-dungeon/game/{routes,save,sound,view}.lua
/usr/bin/install -m 755 "tiny-dungeon/packaging/portmaster/$launcher" "$stage/$launcher"

mkdir -p "$ports/tinydungeon"
mv -f "$stage/$archive" "$ports/tinydungeon/$archive"
mv -f "$stage/$launcher" "$ports/$launcher"
printf '%s\n' "$PWD/$ports"
