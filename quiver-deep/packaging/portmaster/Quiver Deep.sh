#!/bin/bash
# KNULLI / RG40XX H. Use only the existing PortMaster runtime and input helper.
set -e
cd -- "$(dirname "$0")/quiverdeep"
fail() { echo "Quiver Deep: $*" >&2; exit 1; }
[[ $(uname -sm) == 'Linux aarch64' ]] || fail 'Expected aarch64 Linux'
exec >>log.txt 2>&1
pm="${XDG_DATA_HOME:-$HOME/.local/share}/PortMaster"
image="$pm/libs/frt_4.1.3.squashfs"
hash=@sha256@
pack="$PWD/QuiverDeep-$hash.pck"
[[ -x $pm/gptokeyb && -w /dev/uinput ]] || fail 'PortMaster gptokeyb needs writable /dev/uinput'
[[ -f $image && -r $image ]] || fail "Missing $image"
[[ $(sha256sum < "$image") == 3f827fe66741b9cee45dd4808a9d4303ca1ced3a8820084754d99b653455d07b\ * ]] || fail 'Unexpected FRT runtime'
[[ $(sha256sum < "$pack") == "$hash "* ]] || fail 'Missing or damaged pack'

# FRT 4.1.3 has no joypad support. KNULLI's SDL b/a are printed A/B.
if [[ -z $SDL_GAMECONTROLLERCONFIG && -z $SDL_GAMECONTROLLERCONFIG_FILE ]]; then
    if [[ -r /tmp/gamecontrollerdb.txt ]]; then
        export SDL_GAMECONTROLLERCONFIG_FILE=/tmp/gamecontrollerdb.txt
    else
        export SDL_GAMECONTROLLERCONFIG='19000000010000000100000000010000,ANBERNIC-keys,b:b3,a:b4,dpdown:h0.4,leftx:a0,lefty:a1,rightx:a2,righty:a3,lefttrigger:b13,leftstick:b12,dpleft:h0.8,rightshoulder:b8,leftshoulder:b7,righttrigger:b14,rightstick:b15,dpright:h0.2,back:b9,start:b10,dpup:h0.1,y:b6,x:b5,guide:b11,platform:Linux,'
    fi
fi
export XDG_DATA_HOME="$PWD/conf"
tmp=$(mktemp -d /tmp/quiverdeep.XXXXXX)
cleanup() {
    if [[ -n $mapper ]]; then
        kill "$mapper" 2>/dev/null || true
        wait "$mapper" 2>/dev/null || true
    fi
    if [[ -n $mounted ]]; then umount "$tmp/frt"; fi
    rm -f "$tmp/controls.gptk"
    rmdir "$tmp/frt" "$tmp"
}
mapper=
mounted=
trap cleanup EXIT
trap 'exit 1' HUP INT TERM
mkdir "$tmp/frt"
mount -t squashfs -o loop,ro,nosuid,nodev "$image" "$tmp/frt"
mounted=1
cat > "$tmp/controls.gptk" <<'KEYS'
up = up
down = down
left = left
right = right
left_analog_up = w
left_analog_down = s
left_analog_left = a
left_analog_right = d
deadzone_x = 9800
deadzone_y = 9800
b = c
a = esc
start = enter
y = t
KEYS
"$pm/gptokeyb" -c "$tmp/controls.gptk" &
mapper=$!
# Let uinput register the keyboard before SDL enumerates input devices.
sleep 0.3
kill -0 "$mapper" || fail 'Controller helper exited'
"$tmp/frt/frt_4.1.3" --fullscreen --rendering-method gl_compatibility --main-pack "$pack"
