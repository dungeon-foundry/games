#!/bin/bash
set -e
cd -- "$(dirname "$0")/@game@"

# KNULLI passes its live controls via configgen. Use PortMaster's ANBERNIC-keys
# entry for the RG40XX H when it didn't supply that GUID.
if [[ $SDL_GAMECONTROLLERCONFIG != *19000000010000000100000000010000,* ]]; then
    mapping='19000000010000000100000000010000,ANBERNIC-keys,b:b3,a:b4,dpdown:h0.4,leftx:a0,lefty:a1,rightx:a2,righty:a3,lefttrigger:b13,leftstick:b12,dpleft:h0.8,rightshoulder:b8,leftshoulder:b7,righttrigger:b14,rightstick:b15,dpright:h0.2,back:b9,start:b10,dpup:h0.1,y:b6,x:b5,guide:b11,platform:Linux,'
    export SDL_GAMECONTROLLERCONFIG="${SDL_GAMECONTROLLERCONFIG:+$SDL_GAMECONTROLLERCONFIG$'\n'}$mapping"
fi

unset POCKET_FALLBACK_DIR POCKET_LEGACY_DIR
export @save@="$PWD/conf"
mkdir -p "$PWD/conf@parent@"
exec ./@game@.aarch64
