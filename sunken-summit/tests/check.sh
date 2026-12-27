#!/bin/bash
# macOS: build with system tools, then run only the unpacked game modules.
set -eu
cd -- "$(dirname "$0")/.."
case ${1:-} in ''|--capture|--endurance) ;; *) echo 'Usage: check.sh [--capture|--endurance]' >&2; exit 2 ;; esac
unset KNULLI_BUILD_PORTS
export COPYFILE_DISABLE=1 LC_ALL=C
builder=packaging/portmaster/build.sh
cart=sunken-summit/SunkenSummit-1.0.0.love
launcher='Sunken Summit.sh'
bash -n "$builder"
[[ ! -L build && ! -L build/frames ]]
mkdir -p build
work=$(mktemp -d "$PWD/build/check.XXXXXX")
trap 'rm -rf -- "$work"' EXIT
mkdir -p "$work"/{home,tmp,copy,recovery}
export HOME=$work/home CFFIXED_USER_HOME=$work/home XDG_DATA_HOME=$work/home TMPDIR=$work/tmp
ports="$work/package"
KNULLI_BUILD_PORTS="$ports" /bin/bash "$builder" >/dev/null
[[ -x "$ports/$launcher" ]]
bash -n "$ports/$launcher"
unzip -tqq "$ports/$cart"
cp -R game packaging "$work/copy/"
exportDir="$work/export with spaces"
KNULLI_BUILD_PORTS="$exportDir" /bin/bash "$work/copy/$builder" >/dev/null
cmp "$ports/$cart" "$exportDir/$cart"
cmp "$ports/$launcher" "$exportDir/$launcher"
[[ $(find "$exportDir" -type f | wc -l) -eq 2 ]]
unzip -qq "$ports/$cart" -d "$work/cart"
diff -r game "$work/cart"
mv "$work/copy/game/main.lua" "$work/copy/absent.lua"
if KNULLI_BUILD_PORTS="$exportDir" /bin/bash "$work/copy/$builder" 2>/dev/null; then exit 1; fi
cmp "$ports/$cart" "$exportDir/$cart"
echo 'PASS reproducible clean build, flat archive, exact sources, executable launcher, failed build'

# The only "runtime" executed by this fixture is a local shell inspecting argv.
runtime="$work/home/PortMaster/runtimes/love_11.5"
mkdir -p "$runtime"
printf '%s\n' 'LOVE_BINARY=/bin/bash' 'LOVE_RUN="/bin/bash inspect.sh"' > "$runtime/love.txt"
cat > "$exportDir/sunken-summit/inspect.sh" <<'STUB'
set -eu
[[ $# == 1 && $1 == "$PWD/SunkenSummit-1.0.0.love" && -r $1 ]]
[[ $XDG_DATA_HOME == "$PWD/conf" && -d $XDG_DATA_HOME ]]
case "$check" in
    inherited) [[ $SDL_GAMECONTROLLERCONFIG == supplied ]] ;;
    custom|generated) [[ $SDL_GAMECONTROLLERCONFIG_FILE == "$check.txt" ]] ;;
    fallback)
        for key in b:b3 a:b4 y:b6 x:b5 leftx:a0 lefty:a1 dpup:h0.1 dpright:h0.2 dpdown:h0.4 dpleft:h0.8 back:b9 start:b10; do
            [[ $SDL_GAMECONTROLLERCONFIG == *,"$key",* ]]
        done ;;
esac
echo "PASS isolated launcher / $check"
STUB
launch() {
    env -i HOME="$HOME" XDG_DATA_HOME="$HOME" PATH=/usr/bin:/bin "$@" \
        /bin/bash -c 'uname() { echo "Linux aarch64"; }; source "$0"' "$exportDir/$launcher"
}
launch check=inherited SDL_GAMECONTROLLERCONFIG=supplied
sed 's|/tmp/gamecontrollerdb.txt|generated.txt|g' "$ports/$launcher" > "$exportDir/$launcher"
launch check=fallback
touch "$exportDir/sunken-summit/generated.txt"
launch check=generated
launch check=custom SDL_GAMECONTROLLERCONFIG_FILE=custom.txt
grep -F 'PASS isolated launcher' "$exportDir/sunken-summit/log.txt"

export LUA_PATH="$work/cart/?.lua;$PWD/tests/?.lua;;"
export SDL_JOYSTICK_HIDAPI=0 SDL_JOYSTICK_MFI=0 SDL_JOYSTICK_IOKIT=0
export SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS=1 SDL_AUDIODRIVER=dummy SDL_VIDEODRIVER=dummy
luajit -joff tests/physics.lua "$work/recovery"
for hz in 30 60; do
    export SUMMIT_HOME="$work/restore$hz"
    mkdir -p "$SUMMIT_HOME/climb"
    printf 'LS1 1 81 259 3 0 3 0 49392\n' > "$SUMMIT_HOME/climb/summit1.dat"
    luajit -joff tests/session.lua stick restore "$hz"
done
luajit -joff tests/timing.lua
luajit -joff tests/ledges.lua "$work/home"
for control in dpad stick; do
    export SUMMIT_HOME="$work/$control"
    mkdir -p "$SUMMIT_HOME/climb"
    for phase in play resume won; do luajit -joff tests/session.lua "$control" "$phase"; done
    export SUMMIT_HOME="$work/$control/maps"
    mkdir -p "$SUMMIT_HOME/climb"
    for phase in climbs switch; do luajit -joff tests/session.lua "$control" "$phase"; done
    cp "$SUMMIT_HOME"/{third,summits}.bmp "$work/$control/"
    export SUMMIT_HOME="$work/$control/journey"
    mkdir -p "$SUMMIT_HOME/climb"
    luajit -joff tests/session.lua "$control" journey
    cp "$SUMMIT_HOME"/{home,harbor1,harbor2,harbor3}.bmp "$work/$control/"
done
# Exercise a rebuild over a populated local port, including the checkpoint
# just written by the real save-and-exit path.
export SUMMIT_HOME="$exportDir/sunken-summit/conf/love/sunken-summit"
mkdir -p "$SUMMIT_HOME"
cp -R "$work/dpad/climb" "$SUMMIT_HOME/"
cp "$exportDir/sunken-summit/log.txt" "$work/prior.log"
printf 'prior build\n' > "$exportDir/$cart"
KNULLI_BUILD_PORTS="$exportDir" /bin/bash "$builder" >/dev/null
cmp "$ports/$cart" "$exportDir/$cart"
cmp "$work/prior.log" "$exportDir/sunken-summit/log.txt"
diff -r "$work/dpad/climb" "$SUMMIT_HOME/climb"
luajit -joff tests/session.lua dpad won
echo 'PASS local upgrade preserved both save slots and the port log'

mkdir -p build/frames
for bmp in "$work"/dpad/*.bmp; do
    name=${bmp##*/}
    cmp "$bmp" "$work/stick/$name"
    /usr/bin/sips -s format png "$bmp" --out "build/frames/${name%.bmp}.png" >/dev/null
done
echo 'PASS matching 640x480 D-pad and stick captures (build/frames/)'
# Remove only captions in a throwaway copy of the menu. Preserve ABXY caps.
export SUMMIT_HOME="$work/wordless"
mkdir -p "$SUMMIT_HOME/climb"
awk '{print} /^local function text\(/ {print "    if #s>1 then return end"}' \
    "$work/cart/menu.lua" > "$SUMMIT_HOME/menu.lua"
LUA_PATH="$SUMMIT_HOME/?.lua;$LUA_PATH" luajit -joff tests/session.lua dpad pictures
for name in intro pause beacon; do
    if cmp -s "$work/dpad/$name.bmp" "$SUMMIT_HOME/$name.bmp"; then exit 1; fi
    /usr/bin/sips -s format png "$SUMMIT_HOME/$name.bmp" --out "build/frames/$name-icons.png" >/dev/null
done
if [[ ${1:-} == --capture ]]; then
    mkdir -p screenshots
    for name in gameplay intro wall pause beacon home; do
        cp "build/frames/$name.png" "screenshots/$name.png"
    done
fi

# The standalone export includes artwork, so it comes after regeneration.
preview=$(/bin/bash "$builder")
[[ "$preview" == "$PWD/build/knulli/ports" && -x "$preview/$launcher" ]]
cmp "$ports/$cart" "$preview/$cart"
cmp "$ports/$launcher" "$preview/$launcher"
entry="build/knulli/Sunken Summit.entry.xml"
[[ $(xmllint --xpath 'string(/game/path)' "$entry") == "./$launcher" ]]
[[ $(xmllint --xpath 'string(/game/name)' "$entry") == "Sunken Summit" ]]
hash=$(shasum -a 256 screenshots/gameplay.png)
image=$(xmllint --xpath 'string(/game/image)' "$entry")
[[ $image == "./images/sunken-summit-gameplay-${hash:0:16}.png" ]]
cmp screenshots/gameplay.png "$preview/$image"
echo 'PASS standalone package, KNULLI entry and matching artwork'
if [[ ${1:-} == --endurance ]]; then
    export SUMMIT_HOME="$work/endurance"
    mkdir -p "$SUMMIT_HOME/climb"
    /usr/bin/time -l luajit -joff tests/endurance.lua
fi
