#!/bin/bash
# Experimental KNULLI launcher. Use the frontend's native SDL controller mapping.
cd -- "$(dirname "$0")/tinydungeon" || exit 1

fail() {
    printf 'Tiny Dungeon: %s\n' "$1" >&2
    exit 1
}

[[ $(uname -sm) == "Linux aarch64" ]] || fail "Expected aarch64 Linux"
exec >>log.txt 2>&1 || exit 1
payload="$PWD/TinyDungeon-1.2.0-provisional.love"
[[ -r "$payload" ]] || fail "Missing $payload"

# Use only the installed LÖVE runtime. Resolve it before moving saves into the port.
controlfolder="${XDG_DATA_HOME:-$HOME/.local/share}/PortMaster"
DEVICE_ARCH=aarch64
source "$controlfolder/runtimes/love_11.5/love.txt" || fail "Missing PortMaster LÖVE 11.5"
[[ -x "$LOVE_BINARY" && -n "$LOVE_RUN" ]] || fail "LÖVE 11.5 is unavailable"

export XDG_DATA_HOME="$PWD/conf"
mkdir -p "$XDG_DATA_HOME" || fail "Cannot create save folder"

# Preserve KNULLI's SDL mapping. Some launches provide only its generated database.
if [[ -z $SDL_GAMECONTROLLERCONFIG && -z $SDL_GAMECONTROLLERCONFIG_FILE ]]; then
    if [[ -r /tmp/gamecontrollerdb.txt ]]; then
        export SDL_GAMECONTROLLERCONFIG_FILE=/tmp/gamecontrollerdb.txt
    else
        # Same process-local RG40XX H fallback as the native ports.
        export SDL_GAMECONTROLLERCONFIG='19000000010000000100000000010000,ANBERNIC-keys,b:b3,a:b4,dpdown:h0.4,leftx:a0,lefty:a1,rightx:a2,righty:a3,lefttrigger:b13,leftstick:b12,dpleft:h0.8,rightshoulder:b8,leftshoulder:b7,righttrigger:b14,rightstick:b15,dpright:h0.2,back:b9,start:b10,dpup:h0.1,y:b6,x:b5,guide:b11,platform:Linux,'
    fi
fi

# LOVE_RUN contains the command and its environment arguments.
exec $LOVE_RUN "$payload"
