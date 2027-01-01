#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/../.."
mkdir -p build/siltwake
XDG_DATA_HOME=$(mktemp -d "$PWD/build/siltwake/saves.XXXXXX")
export XDG_DATA_HOME
trap 'rm -rf "$XDG_DATA_HOME"' EXIT
export HOME=$PWD/build/siltwake TMPDIR=$PWD/build/siltwake CFFIXED_USER_HOME=$PWD/build/siltwake
export SDL_VIDEODRIVER=dummy SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIODRIVER=dummy SDL_AUDIO_DRIVER=dummy ALSOFT_DRIVERS=null
export SDL_JOYSTICK_HIDAPI=0 SDL_JOYSTICK_MFI=0 SDL_JOYSTICK_IOKIT=0 SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS=1
unset SDL_GAMECONTROLLERCONFIG SDL_GAMECONTROLLERCONFIG_FILE
export PAD_MAP=$(sed -n "s/^    mapping='\(.*\)'/\1/p" handheld/native/launcher.sh)
clang -Dst_mtim=st_mtimespec -std=c11 -O2 -Wall -Wextra -Werror -Ihandheld/native siltwake/tests/play.c \
    siltwake/src/{game,art,save}.c $(pkg-config --cflags --libs sdl2) -o build/siltwake/test
for slot in {7,8,9,10,11,12}-{0,1}; do echo "legacy $slot" > "$XDG_DATA_HOME/siltwake-v$slot.sav"; done
build/siltwake/test
clang -std=c11 -O2 -Wall -Wextra -Werror siltwake/tests/breaches.c siltwake/src/{game,save}.c -o build/siltwake/breaches
mkdir "$XDG_DATA_HOME/breaches"
XDG_DATA_HOME="$XDG_DATA_HOME/breaches" build/siltwake/breaches
for slot in {7,8,9,10,11,12}-{0,1}; do echo "legacy $slot" | cmp - "$XDG_DATA_HOME/siltwake-v$slot.sav"; done
clang -std=c11 -O2 -Wall -Wextra -Werror -Isiltwake/src siltwake/tests/bench.c \
    siltwake/src/{game,art}.c -o build/siltwake/bench
mkdir "$XDG_DATA_HOME/durability"
clang -std=c11 -O2 -Wall -Wextra -Werror siltwake/tests/durability.c siltwake/src/game.c -o build/siltwake/durability
XDG_DATA_HOME="$XDG_DATA_HOME/durability" build/siltwake/durability
for scenario in 0 1 2 3 4 5 6 7 8 9 10 11 12; do build/siltwake/bench "$scenario"; done
