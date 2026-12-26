#!/bin/bash
set -eu
cd -- "$(dirname "$0")/../.."
builder=duck-and-cover/packaging/portmaster/build.sh
bash -n "$builder"
"$builder" >/dev/null
work=$(mktemp -d "$PWD/build/duck-check.XXXXXX")
trap 'rm -rf -- "$work"' EXIT
cart=duckandcover/DuckAndCover-1.0.2.love
ports=build/knulli/ports
bash -n "$ports/Duck & Cover.sh"
test -x "$ports/Duck & Cover.sh"
KNULLI_BUILD_PORTS="$work/export" "$builder" >/dev/null
cmp "$work/export/$cart" "$ports/$cart"
unzip -qq "$ports/$cart" -d "$work/cart"
diff -r duck-and-cover/game "$work/cart"
if grep -inE 'glove|punch|quack|shield' "$work/cart/"*.lua; then
    echo "Removed action in archive" >&2
    exit 1
fi
# Check argument quoting, isolated saves and inherited controls with a local
# stand-in for PortMaster. No device, runtime install or mount is involved.
runtime=$work/PortMaster/runtimes/love_11.5
mkdir -p "$runtime"
printf '%s\n' 'LOVE_BINARY=/bin/bash' 'LOVE_RUN="/bin/bash inspect.sh"' > "$runtime/love.txt"
cat > "$work/export/duckandcover/inspect.sh" <<'SH'
set -eu
[[ $# == 1 && $1 == "$PWD/DuckAndCover-1.0.2.love" && -r $1 ]]
[[ $XDG_DATA_HOME == "$PWD/conf" && -d $XDG_DATA_HOME ]]
[[ -z ${LIBGL_ALWAYS_SOFTWARE-} && -z ${GALLIUM_DRIVER-} && -z ${SDL_RENDER_DRIVER-} ]]
case $mapping in
    supplied) [[ $SDL_GAMECONTROLLERCONFIG == mapped && -z ${SDL_GAMECONTROLLERCONFIG_FILE-} ]] ;;
    custom|generated) [[ $SDL_GAMECONTROLLERCONFIG_FILE == "$mapping.txt" && -z ${SDL_GAMECONTROLLERCONFIG-} ]] ;;
    fallback)
        [[ $SDL_GAMECONTROLLERCONFIG == 19000000010000000100000000010000,ANBERNIC-keys,* ]]
        for binding in b:b3 a:b4 y:b6 x:b5 leftx:a0 lefty:a1 dpup:h0.1 dpright:h0.2 dpdown:h0.4 dpleft:h0.8 back:b9 start:b10; do
            [[ $SDL_GAMECONTROLLERCONFIG == *,"$binding",* ]]
        done ;;
esac
echo "PASS isolated launcher / $mapping"
SH
launch() {
    env -i HOME="$work" XDG_DATA_HOME="$work" PATH=/usr/bin:/bin "$@" \
        /bin/bash -c 'uname() { echo "Linux aarch64"; }; source "$0"' "$work/export/Duck & Cover.sh"
}
launch mapping=supplied SDL_GAMECONTROLLERCONFIG=mapped
# Redirect only the generated database lookup into the disposable port.
sed 's|/tmp/gamecontrollerdb.txt|generated.txt|g' "$ports/Duck & Cover.sh" > "$work/export/Duck & Cover.sh"
launch mapping=fallback
touch "$work/export/duckandcover/generated.txt"
launch mapping=generated
launch mapping=custom SDL_GAMECONTROLLERCONFIG_FILE=custom.txt
grep -F 'PASS isolated launcher' "$work/export/duckandcover/log.txt"
mkdir "$work/pond" "$work/progress" "$work/retry"
luajit duck-and-cover/tests/check.lua "$work"
