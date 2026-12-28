#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/../.."
case $1 in
    'Quiver Deep'|'Cairn Key') title=$1 ;;
    *) exit 1 ;;
esac
name=${title// /}
folder=$(echo "$title" | tr 'A-Z ' 'a-z-')
game=${folder//-/}
ports=${KNULLI_BUILD_PORTS:-"$PWD/build/knulli/ports"}
dir=handheld/godot
launcher="$title.sh"
for path in build build/knulli "$ports" "$ports/$game" "$dir/pack.pl" "$dir/launcher.sh"; do
    [[ ! -L $path ]] || { echo "Refusing symlink at $path" >&2; exit 1; }
done
mkdir -p build/knulli
stage=$(mktemp -d build/knulli/.$game.XXXXXX)
trap 'rm -rf "$stage"' EXIT
/usr/bin/perl "$dir/pack.pl" "$folder" > "$stage/game.pck"
hash=$(shasum -a 256 < "$stage/game.pck" | cut -d ' ' -f 1)
pack="$game/$name-$hash.pck"
for path in "$ports/$pack" "$ports/$launcher"; do
    [[ ! -L $path && ( ! -e $path || -f $path ) ]] || exit 1
done
sed "s/@sha256@/$hash/;s/@game@/$game/g;s/@title@/$title/;s/@pack@/$name/" "$dir/launcher.sh" > "$stage/$launcher"
/bin/bash -n "$stage/$launcher"
mkdir -p "$ports/$game"
install -m 644 "$stage/game.pck" "$ports/$pack"
install -m 755 "$stage/$launcher" "$ports/$launcher"
printf '%s\n' "$ports"
