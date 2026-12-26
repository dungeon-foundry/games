#!/bin/bash
set -euo pipefail
CDPATH= cd -- "$(dirname "$0")/../.."
work="$PWD/build/knulli-native"
ports="$PWD/build/knulli/ports"

for_each_game() {
    "$1" pocketdigger 'Pocket Digger' POCKET_SAVE_DIR
    "$1" monstergarden 'Monster Garden' HOME '/Library/Application Support'
    "$1" boomcaves 'Boom Caves' BOOM_CAVES_SAVE
}

# Check parents first, before creating anything. -L also catches dangling links.
check_output() {
    local type=$1 path=$2
    if [[ -L $path ]] || { [[ -e $path ]] && ! test "$type" "$path"; }; then
        printf 'Refusing symlink or unexpected file type: %s\n' "$path" >&2
        exit 1
    fi
}
check_game() {
    local game=$1 title=$2
    check_output -d "$ports/$game"
    check_output -f "$ports/$game/$game.aarch64"
    check_output -f "$ports/$game/SDL3-LICENSE.txt"
    check_output -f "$ports/$title.sh"
}
for dir in build "$work" "$work/deb" build/knulli "$ports"; do
    check_output -d "$dir"
done
for_each_game check_game
while read -r sha path; do
    check_output -f "$work/deb/${path##*/}"
done < handheld/native/arm64.sha256

mkdir -p "$work/deb"
stage=$(mktemp -d "$work/build.XXXXXX")
export TMPDIR="$stage" COPYFILE_DISABLE=1
trap 'rm -rf "$stage"' EXIT

# Extract the pinned ARM64 headers and link libraries without running package scripts.
sysroot="$stage/sysroot"
mkdir "$sysroot"
while read -r sha path; do
    deb="$work/deb/${path##*/}"
    if [[ ! -f $deb ]]; then
        curl -qfsSL --proto '=https' "https://snapshot.debian.org/archive/debian/20260712T000000Z/$path" -o "$stage/package"
        mv "$stage/package" "$deb"
    fi
    echo "$sha  $deb" | shasum -a 256 -c -
    /usr/bin/tar -xOf "$deb" data.tar.xz | /usr/bin/tar -xJf - -C "$sysroot"
done < handheld/native/arm64.sha256

flags=(--target=aarch64-linux-gnu -mcpu=cortex-a53 -fsigned-char --sysroot="$sysroot"
       -fuse-ld=lld -O2 -Wall -Wextra -Ihandheld/native -Wl,--as-needed,-s)
# Debian's libm.so symlink is absolute. Name the shared library explicitly
# so the cross linker never picks up static libm and its private glibc ABI.
libs=(-lSDL2 -l:libm.so.6)
cflags=(-std=c11 -D_POSIX_C_SOURCE=200809L)
/usr/bin/clang "${flags[@]}" "${cflags[@]}" pocket-digger/src/main.c "${libs[@]}" -o "$stage/pocketdigger"
/usr/bin/clang "${flags[@]}" "${cflags[@]}" monster-garden/src/{main,art,game}.c "${libs[@]}" -o "$stage/monstergarden"
# LTO removes the unused screenshot path, keeping SDL2_image out of the game.
/usr/bin/clang++ "${flags[@]}" -std=c++17 -flto boom-caves/src/main.cpp "${libs[@]}" -o "$stage/boomcaves"

launchers=()
package() {
    local game=$1 title=$2 save=$3 parent=${4:-}
    local bin="$stage/$game" launcher="$stage/$title.sh"
    file "$bin" | grep 'ELF 64-bit LSB .*ARM aarch64.*interpreter /lib/ld-linux-aarch64.so.1'
    sed -e "s/@game@/$game/g" -e "s/@save@/$save/" -e "s|@parent@|$parent|" handheld/native/launcher.sh > "$launcher"
    bash -n "$launcher"
    launchers+=("$launcher")
    mkdir -p "$ports/$game"
    install -m 755 "$bin" "$ports/$game/$game.aarch64"
    install -m 644 pocket-digger/SDL3-LICENSE.txt "$ports/$game/SDL3-LICENSE.txt"
}
for_each_game package
install -m 755 "${launchers[@]}" "$ports/"
