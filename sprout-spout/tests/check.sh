#!/bin/bash
# Work only on a fresh copy. No engine, device, shared scripts or mounts.
set -eu
cd "$(dirname "$0")/.."
root=$PWD
export LC_ALL=C COPYFILE_DISABLE=1
mkdir -p build
work=$(mktemp -d "$root/build/check.XXXXXX")
trap 'rm -rf "$work"' EXIT
export TMPDIR="$work"
mkdir -p "$work/clean source/sprout-spout" "$work/save" "$work/lua"
cp -R game packaging "$work/clean source/sprout-spout/"
cd "$work/clean source"
builder=sprout-spout/packaging/portmaster/build.sh
launcher='Sprout Spout.sh'
archive='sproutspout/SproutSpout-1.0.1.love'
unset KNULLI_BUILD_PORTS
bash -n "$builder"
ports=$("./$builder")
test -x "$ports/$launcher"
bash -n "$ports/$launcher"
cmp "$ports/$launcher" "sprout-spout/packaging/portmaster/$launcher"
unzip -tq "$ports/$archive"
unzip -q "$ports/$archive" -d "$work/lua"
diff -r sprout-spout/game "$work/lua"
(
    cd "$work/lua"
    export LUA_PATH="./?.lua;$root/tests/?.lua"
    luajit "$root/tests/routes.lua"
    luajit "$root/tests/flow.lua"
    luajit "$root/tests/controls.lua"
    luajit "$root/tests/saves.lua" "$work/save"
)
# A different output root with a pre-existing game save.
export KNULLI_BUILD_PORTS="$work/upgrade"
saves="$KNULLI_BUILD_PORTS/sproutspout/conf/love/sprout-spout/beds"
mkdir -p "$saves"
cp "$work/save"/bed?.sav "$saves/"
touch -t 202412311201 sprout-spout/game/*.lua
"./$builder" >/dev/null
cmp "$ports/$archive" "$KNULLI_BUILD_PORTS/$archive"
cmp "$ports/$launcher" "$KNULLI_BUILD_PORTS/$launcher"
for slot in bed0.sav bed1.sav; do cmp "$saves/$slot" "$work/save/$slot"; done
(cd "$work/lua" && luajit -e "assert(require('save').new([[$saves]]).read().won)")
mv sprout-spout/game/main.lua "$work/held.lua"
if "./$builder" > /dev/null 2>&1; then echo 'Missing main.lua accepted'; exit 1; fi
cmp "$ports/$archive" "$KNULLI_BUILD_PORTS/$archive"
echo 'PASS clean archive, launcher, byte-identical rebuild, upgrade with progress, failed build'

# The only launched program is this local observer. Stand in for the two
# runtime exports and the architecture check without touching system files.
mkdir -p "$work/bin" "$work/data/PortMaster/runtimes/love_11.5"
printf '#!/bin/bash\necho "Linux aarch64"\n' > "$work/bin/uname"
cat > "$work/bin/testlove" <<'STUB'
#!/bin/bash
set -eu
[[ $1 == --smoke && $2 == "$PWD/SproutSpout-1.0.1.love" && -r $2 ]]
[[ $XDG_DATA_HOME == "$PWD/conf" && -d $XDG_DATA_HOME ]]
printf '%s\n' "${SDL_GAMECONTROLLERCONFIG-}" > "$PWD/seen"
printf '%s\n' "${SDL_GAMECONTROLLERCONFIG_FILE-}" > "$PWD/seen-file"
STUB
chmod +x "$work/bin/"*
runtime="$work/data/PortMaster/runtimes/love_11.5/love.txt"
sed -i '' "s|/tmp/gamecontrollerdb.txt|$work/generated-db|g" "$ports/$launcher"
launch() {
    env -i PATH="$work/bin:/usr/bin:/bin" XDG_DATA_HOME="$work/data" \
        SDL_GAMECONTROLLERCONFIG_FILE="${2-}" SDL_GAMECONTROLLERCONFIG="$1" "$ports/$launcher"
}
if launch ''; then echo 'Missing runtime accepted'; exit 1; fi
cat > "$runtime" <<'STUB'
[[ $DEVICE_ARCH == aarch64 ]] || return 1
LOVE_BINARY=$(command -v testlove)
LOVE_RUN='testlove --smoke'
STUB
guid=19000000010000000100000000010000
seen="$ports/sproutspout/seen"
launch ''
grep -q "^$guid,ANBERNIC-keys,b:b3,a:b4,.*leftx:a0,lefty:a1,.*y:b6,x:b5," "$seen"
launch 'other,controller,'
[[ $(cat "$seen") == 'other,controller,' ]]
launch "$guid,custom,"
[[ $(cat "$seen") == "$guid,custom," ]]
echo "$guid,custom-file," > "$work/map"
launch '' "$work/map"
[[ -z $(cat "$seen") && $(cat "$seen-file") == "$work/map" ]]
cp "$work/map" "$work/generated-db"
launch ''
[[ -z $(cat "$seen") && $(cat "$seen-file") == "$work/generated-db" ]]
echo 'PASS simulated launcher, missing runtime, payload, private conf, fallback, inherited and file mappings'
