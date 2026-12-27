#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/../../.."
ports=${KNULLI_BUILD_PORTS:-"$PWD/build/knulli/ports"}
dir=quiver-deep/packaging/portmaster
launcher='Quiver Deep.sh'
for path in build build/knulli "$ports" "$ports/quiverdeep" "$dir/pack.pl" "$dir/$launcher"; do
    [[ ! -L $path ]] || { echo "Refusing symlink at $path" >&2; exit 1; }
done
mkdir -p build/knulli
stage=$(mktemp -d build/knulli/.quiverdeep.XXXXXX)
trap 'rm -rf "$stage"' EXIT
/usr/bin/perl "$dir/pack.pl" > "$stage/game.pck"
hash=$(shasum -a 256 < "$stage/game.pck" | cut -d ' ' -f 1)
pack="quiverdeep/QuiverDeep-$hash.pck"
for path in "$ports/$pack" "$ports/$launcher"; do
    [[ ! -L $path && ( ! -e $path || -f $path ) ]] || exit 1
done
sed "s/@sha256@/$hash/" "$dir/$launcher" > "$stage/$launcher"
/bin/bash -n "$stage/$launcher"
mkdir -p "$ports/quiverdeep"
install -m 644 "$stage/game.pck" "$ports/$pack"
install -m 755 "$stage/$launcher" "$ports/$launcher"
printf '%s\n' "$ports"
