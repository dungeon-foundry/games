#!/bin/bash
# KNULLI / RG40XX H. No installer, global controls helper or quit chord.
cd -- "$(dirname "$0")/sproutspout" || exit 1
fail() {
    printf 'Sprout Spout: %s\n' "$1" >&2
    exit 1
}
[[ $(uname -sm) == 'Linux aarch64' ]] || fail 'Expected aarch64 Linux'
exec >>log.txt 2>&1 || exit 1
payload="$PWD/SproutSpout-1.0.2.love"
[[ -r "$payload" ]] || fail 'Missing game archive'

controlfolder="${XDG_DATA_HOME:-$HOME/.local/share}/PortMaster"
DEVICE_ARCH=aarch64
source "$controlfolder/runtimes/love_11.5/love.txt" || fail 'Missing PortMaster LÖVE 11.5'
[[ -x $LOVE_BINARY && -n $LOVE_RUN ]] || fail 'LÖVE 11.5 unavailable'

export XDG_DATA_HOME="$PWD/conf"
mkdir -p "$XDG_DATA_HOME" || fail 'Cannot create save folder'

if [[ -z $SDL_GAMECONTROLLERCONFIG && -z $SDL_GAMECONTROLLERCONFIG_FILE ]]; then
    if [[ -r /tmp/gamecontrollerdb.txt ]]; then
        export SDL_GAMECONTROLLERCONFIG_FILE=/tmp/gamecontrollerdb.txt
    else
        # Same process-local RG40XX H fallback as the other ports.
        export SDL_GAMECONTROLLERCONFIG='19000000010000000100000000010000,ANBERNIC-keys,b:b3,a:b4,dpdown:h0.4,leftx:a0,lefty:a1,rightx:a2,righty:a3,lefttrigger:b13,leftstick:b12,dpleft:h0.8,rightshoulder:b8,leftshoulder:b7,righttrigger:b14,rightstick:b15,dpright:h0.2,back:b9,start:b10,dpup:h0.1,y:b6,x:b5,guide:b11,platform:Linux,'
    fi
fi

# The installed runtime supplies the command and its environment arguments.
exec $LOVE_RUN "$payload"
