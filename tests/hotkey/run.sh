#!/bin/bash
# Run with bash from a checkout. No engine, sound device, share or user saves.
set -euo pipefail
cd "$(dirname "$0")/../.."
repo=$PWD
tools=$HOME/.local/share/pixel-games/native
export PATH="$tools/bin:$HOME/.local/bin:$PATH"
export SDL_AUDIODRIVER=dummy SDL_AUDIO_DRIVER=dummy ALSOFT_DRIVERS=null
export SDL_VIDEODRIVER=dummy SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software
export SDL_JOYSTICK_HIDAPI=0 SDL_JOYSTICK_MFI=0 SDL_JOYSTICK_IOKIT=0
export SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS=1 COPYFILE_DISABLE=1
[[ ! -L build ]]
mkdir -p build
work=$(mktemp -d "$repo/build/hotkey-tests.XXXXXX")
trap 'rm -rf "$work"' EXIT
export HOME=$work CFFIXED_USER_HOME=$work TMPDIR=$work XDG_DATA_HOME=$work
export KNULLI_BUILD_PORTS="$work/ports"
unset POCKET_FALLBACK_DIR POCKET_LEGACY_DIR TINY_DUNGEON_SAVE SDL_GAMECONTROLLERCONFIG SDL_GAMECONTROLLERCONFIG_FILE
mkdir "$work/ports"
for game in bellforge crate-quay duck-and-cover sprout-spout sunken-summit tiny-dungeon quiver-deep cairn-key; do
    /bin/bash "$game/packaging/portmaster/build.sh" >/dev/null
done
for launcher in "$work/ports/"*.sh handheld/native/launcher.sh; do
    /bin/bash -n "$launcher"
    for binding in back:b9 start:b10 guide:b11; do grep -q ",$binding," "$launcher"; done
done
export PAD_MAP=$(sed -n "s/^    mapping='\(.*\)'/\1/p" handheld/native/launcher.sh)
check_controls() (
    tmp=$work SDL_GAMECONTROLLERCONFIG=$1 SDL_GAMECONTROLLERCONFIG_FILE=$work/db
    source "$work/controls.sh"
    for binding in 'guide = f8' 'start = enter' 'b = c' 'a = z'; do
        grep -Fxq "$binding" "$tmp/controls.gptk"
    done
    if [[ $launcher == */'Cairn Key.sh' ]]; then
        [[ $(grep -E '^[xy] = ' "$tmp/controls.gptk") == 'y = x' ]]
    else
        ! grep -Eq '^[xy] = ' "$tmp/controls.gptk" || exit 1
    fi
    if [[ $2 == stock ]]; then
        grep -qx 'r3 = f8' "$tmp/controls.gptk"
        [[ $controls == *,rightstick:b11,* && $controls != *,rightstick:b15,* &&
           $controls == *,back:b9,* && $controls == *,start:b10,* && $controls != *,guide:* ]]
        echo "$controls" > "$work/mapper-db"
    else
        [[ $controls == "$1" ]]
        ! grep -q '^r3 =' "$tmp/controls.gptk" || exit 1
    fi
)
echo "$PAD_MAP" > "$work/db"
for launcher in "$work/ports/Quiver Deep.sh" "$work/ports/Cairn Key.sh"; do
    grep -Fq "$PAD_MAP" "$launcher"
    grep -Fxq 'HOTKEY=guide "$pm/gptokeyb" -c "$tmp/controls.gptk" &' "$launcher"
    # Extract only the mapper configuration. Require both boundaries before sourcing.
    awk '/^cat > .*controls.gptk/ {start=1}
         /^SDL_GAMECONTROLLERCONFIG=/ {done=start && /^SDL_GAMECONTROLLERCONFIG="\$controls" \\$/; exit}
         start {print}
         END {exit !done}' "$launcher" > "$work/controls.sh"
    check_controls "$PAD_MAP" stock
    check_controls "" stock
    check_controls "${PAD_MAP/guide:b11/guide:b16}" custom
    check_controls "$PAD_MAP"$'\n'"$PAD_MAP" multiple
done
export MAPPER_MAP="$(cat "$work/mapper-db")"
echo 'PASS launcher mappings and both Godot packages'
for cart in "$work/ports/"*/*.love; do
    game=$(basename "$(dirname "$cart")")
    mkdir -p "$work/$game"
    unzip -qq "$cart" -d "$work/$game"
    for phase in play menu reward failed locked; do
        dir="$work/$game/$phase"
        mkdir -p "$dir"/{forge,pier,pond,beds,climb,trails}
        (cd "$work/$game" && luajit "$repo/tests/hotkey/love.lua" "$game" "$phase" "$dir") >/dev/null
    done
    echo "PASS $game"
done

# Only the unused screenshot routine needs SDL_image. No image library
# is linked or called by the test. The handheld build uses its real header.
mkdir -p "$work/SDL2"
echo 'int IMG_SavePNG(SDL_Surface *, const char *);' > "$work/SDL2/SDL_image.h"
export PKG_CONFIG_PATH="$tools/lib/pkgconfig"
flags=(-Ihandheld/native -I"$work" -L"$tools/lib" -O1 -Wall -Wextra)
if [[ $(uname) == Darwin ]]; then flags+=(-Dst_mtim=st_mtimespec); fi
flags+=($(pkg-config --cflags --libs sdl2))
clang -std=c11 -DPOCKET tests/hotkey/native.c "${flags[@]}" -o "$work/pocket"
clang -std=c11 -DGARDEN tests/hotkey/native.c monster-garden/src/{game,art}.c "${flags[@]}" -o "$work/garden"
clang++ -x c++ -std=c++17 tests/hotkey/native.c "${flags[@]}" -o "$work/boom"
for game in pocket garden boom; do
    for phase in play menu reward failed locked; do
        dir=$work/$game-$phase
        mkdir -p "$dir/Library/Application Support"
        HOME="$dir" BOOM_CAVES_SAVE="$dir" POCKET_SAVE_DIR="$dir" "$work/$game" "$phase"
    done
    echo "PASS $game"
done
