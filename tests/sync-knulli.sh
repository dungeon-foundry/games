#!/bin/zsh -f
# Run /bin/zsh tests/sync-knulli.sh after building all four ports.
set -eu -o pipefail
export PATH=/usr/bin:/bin:/usr/sbin:/sbin COPYFILE_DISABLE=1
repo=${0:A:h:h}
cd "$repo"
[[ ! -L build ]] || exit 1
mkdir -p build
work=$(mktemp -d "$repo/build/sync-tests.XXXXXX")
trap 'rm -rf -- "$work"' EXIT
export TMPDIR=$work
cd "$work"
share="$work/Finder share 1"
ports=$share/roms/ports
src=build/knulli/ports
game=tinydungeon
launcher='Tiny Dungeon.sh'
archive=$game/TinyDungeon-1.1.1-provisional.love
mkdir -p "$ports" "$src/$game" tiny-dungeon/{game,packaging/{portmaster,love}}
mkdir pocket-digger
cp -X "$repo/pocket-digger/SDL3-LICENSE.txt" pocket-digger/
cp -X "$repo"/tiny-dungeon/game/*.lua tiny-dungeon/game/
cp -X "$repo"/tiny-dungeon/packaging/love/*.lua tiny-dungeon/packaging/love/
cp -X "$repo"/tiny-dungeon/packaging/portmaster/*.sh tiny-dungeon/packaging/portmaster/
cp -X "$repo/$src/$archive" "$src/$game/"
cp -X "$repo/$src/$launcher" "$src/"

# Simulate mount output and transfer faults only in this disposable copy.
cat > simulate <<'ZSH'
cp() {
    /bin/cp "$@" || return 1
    case ${fault-} in
        "stage:${argv[-1]#*/}") chmod a-x "$argv[-1]" ;;
        "stop-copy:${argv[-1]#*/}") kill -TERM $$ ;;
    esac
}
mv() {
    /bin/mv "$@" || return 1
    local dest=$argv[-1]
    print -r -- "$dest" >> "$root/moves"
    case ${fault-} in
        "stop:$dest") kill -TERM $$ ;;
        "installed:$dest") chmod a-x "$dest" ;;
        "installed:$dest/$dest.aarch64") chmod a-x "$dest/$dest.aarch64" ;;
    esac
}
ZSH
sed 's|/sbin/mount|cat "$root/mounts"|' "$repo/sync-knulli.sh" >> simulate
run_sync() { /bin/zsh -f simulate "$@"; }
apply_tiny() { run_sync --apply "$share" "$game"; }
tiny_ids() { stat -f '%i %m' "$ports/$archive" "$ports/$launcher"; }
reject() {
    local expected=$1
    shift
    if "$@" >output 2>&1 || ! grep -Fq "$expected" output; then
        print -ru2 -- "Expected '$expected' from $*"
        cat output >&2
        exit 1
    fi
}
mount_line="//guest@KNULLI/share on $share (smbfs, nodev, nosuid)"
print -r -- "$mount_line" > mounts
reject 'Usage' run_sync
reject 'Usage' run_sync --apply
reject 'Usage' run_sync --force "$share"
reject 'Usage' run_sync --apply relative/path
reject 'Usage' run_sync "$share" --apply
reject 'Usage' run_sync --apply "$share" "$game" extra
reject 'Missing or invalid build' run_sync --apply "$share"
grep -q 'pocketdigger.aarch64' output
grep -q 'Monster Garden.sh' output
grep -q 'boomcaves/SDL3-LICENSE.txt' output
reject 'Usage' run_sync --apply "$share" ../tinydungeon
reject 'mounted root' run_sync --apply "$ports" "$game"
for wrong in "${mount_line/smbfs/apfs}" "${mount_line/KNULLI/other}" "${mount_line/\/share /\/other }"; do
    print -r -- "$wrong" > mounts
    reject 'mounted root' apply_tiny
done
print -r -- "$mount_line" > mounts
mv "$share/roms" real
reject 'unsafe directory' apply_tiny
ln -s "$work/real" "$share/roms"
reject 'unsafe directory' apply_tiny
rm "$share/roms"
mv real "$share/roms"
print 'PASS missing builds and wrong targets'

# Add the three native builds after testing the missing-build report.
for title in 'Pocket Digger' 'Monster Garden' 'Boom Caves'; do
    id=${${title:l}// /}
    mkdir "$src/$id"
    cp -X "$repo/$src/$title.sh" "$src/"
    cp -X "$repo/$src/$id/"{"$id.aarch64",SDL3-LICENSE.txt} "$src/$id/"
done
native=pocketdigger/pocketdigger.aarch64
mv "$src/$native" original
head -c "$(( $(stat -f %z original) - 1 ))" original > truncated
for bad in /usr/bin/true "$src/Pocket Digger.sh" truncated "$src/boomcaves/boomcaves.aarch64"; do
    cp -X "$bad" "$src/$native"
    reject 'Invalid build' run_sync --apply "$share"
done
mv original "$src/$native"
print 'PASS Mac, placeholder, truncated and swapped executables rejected'
run_sync "$share" > output
[[ -z $(ls -A "$ports") && ! -e moves ]]
for f in "$native" "$launcher"; do
    chmod a-x "$src/$f"
    reject 'Missing execute permission' run_sync "$share"
    chmod a+x "$src/$f"
    fault="stage:$f" reject 'Missing execute permission' run_sync --apply "$share"
    grep -Fq "$f" output
    [[ -z $(ls -A "$ports") && ! -e moves ]]
done
run_sync --apply "$share"
diff -r "$src" "$ports"
[[ $(find "$ports" -type f | wc -l) -eq 11 ]]
[[ $(head -n 4 moves | grep -c '^[a-z]*$') == 4 && $(tail -n 4 moves | grep -c '\.sh$') == 4 ]]
: > moves
run_sync --apply "$share" > output
grep -q 'up to date' output
[[ ! -s moves ]]
for f in "$native" "$launcher"; do
    chmod a-x "$ports/$f"
    reject 'Missing execute permission' run_sync "$share"
    reject 'Missing execute permission' run_sync --apply "$share"
    [[ ! -x $ports/$f && ! -s moves ]]
    chmod a+x "$ports/$f"
done
print 'old' >> "$ports/$native"
print 'unrelated' > "$ports/boomcaves/SDL3-LICENSE.txt"
reject 'Unrecognized install' run_sync --apply "$share"
[[ ! -s moves ]]
cp -X "$src/boomcaves/SDL3-LICENSE.txt" "$ports/boomcaves/"
fault="stage:$native" reject 'Missing execute permission' run_sync --apply "$share"
[[ ! -s moves ]]
run_sync --apply "$share" > output
[[ $(<moves) == "$native" ]]
diff -r "$src" "$ports"
mv "$ports" all-installed
mkdir "$ports"
print 'PASS 11 real files, launchers last, repeat, collision and one-file update'

# A failed mode check after renaming a new folder must stop its launcher.
fault="installed:$native" reject 'Missing execute permission' run_sync --apply "$share" pocketdigger
[[ ! -x $ports/$native && ! -e "$ports/Pocket Digger.sh" ]]
chmod a+x "$ports/$native"
fault='installed:Pocket Digger.sh' reject 'Missing execute permission' run_sync --apply "$share" pocketdigger
[[ ! -x "$ports/Pocket Digger.sh" ]]
mv "$ports" lost-modes
mkdir "$ports"
print 'PASS staged, unchanged and installed executable checks'

# Stop after the last new folder, before the first launcher.
fault="stop:$game" reject "Add $launcher" run_sync --apply "$share"
[[ -d $ports/$game && -z $(find "$ports" -name '*.sh') ]]
: > moves
notice=pocketdigger/SDL3-LICENSE.txt
for f in "$native" "$notice" "$archive"; do
    mv "$ports/$f" original
    reject 'Unrecognized install' run_sync --apply "$share"
    cp -X original "$ports/$f"
    print 'different' >> "$ports/$f"
    reject 'Unrecognized install' run_sync --apply "$share"
    [[ ! -s moves ]]
    mv original "$ports/$f"
done
run_sync "$share" > output
[[ $(grep -c '  Add .*\.sh$' output) == 4 && ! -s moves ]]
run_sync --apply "$share" > output
[[ $(grep -c '\.sh$' moves) == 4 && $(wc -l < moves) -eq 4 ]]
diff -r "$src" "$ports"
mv "$ports" recovered
mkdir "$ports"
print 'PASS exact first-install retry and partial collisions'

mv "$src/$archive" original
ln -s "$work/original" "$src/$archive"
reject 'invalid build' apply_tiny
rm "$src/$archive"
cp -X /usr/bin/true "$src/$archive"
reject 'Invalid build' apply_tiny
mv original "$src/$archive"
mv "$src/$game" real
ln -s "$work/real" "$src/$game"
reject 'Symlink in build' apply_tiny
rm "$src/$game"
mv real "$src/$game"
print 'test' > "$src/$game/log.txt"
print 'test' > "$src/$game/.DS_Store"
print 'test' > "$src/$game/trail0.dat"
run_sync "$share/" "$game" > output
grep -q 'Preview' output
[[ -z $(ls -A "$ports") ]]
mkdir "$ports/$game"
reject 'Unrecognized install' apply_tiny
rmdir "$ports/$game"
ln -s "$work/$src/$game" "$ports/$game"
reject 'Symlink' apply_tiny
rm "$ports/$game"
ln -s "$work/missing" "$ports/$launcher"
reject 'Symlink' apply_tiny
rm "$ports/$launcher"
print '#!/bin/sh' > "$ports/$launcher"
reject 'Unrecognized install' apply_tiny
rm "$ports/$launcher"
: > moves
apply_tiny > output
[[ $(<moves) == "$game"$'\n'"$launcher" ]]
cmp "$ports/$archive" "$src/$archive"
cmp "$ports/$launcher" "$src/$launcher"
[[ $(ls -A "$ports/$game") == ${archive:t} ]]
print 'PASS source checks, preview, unknown pairs and first install'

mkdir -p "$ports/$game/conf"
print save > "$ports/$game/conf/trail0.dat"
print log > "$ports/$game/log.txt"
print runtime > "$ports/$game/runtime"
print other > "$ports/Other Game.sh"
before=$(tiny_ids)
apply_tiny > output
grep -q 'up to date' output
[[ $before == $(tiny_ids) ]]
mv "$ports/$archive" old
ln -s "$work/old" "$ports/$archive"
reject 'Unrecognized install' apply_tiny
rm "$ports/$archive"
mv old "$ports/$archive"
mv "$ports/$launcher" previous
print '#!/bin/bash' > "$ports/$launcher"
reject 'Unrecognized install' apply_tiny
mv previous "$ports/$launcher"
print 'PASS unchanged repeat, symlink and launcher collisions'

print '# launcher only' >> "tiny-dungeon/packaging/portmaster/$launcher"
cp -X "tiny-dungeon/packaging/portmaster/$launcher" "$src/"
apply_tiny > output
grep -q 'Update Tiny Dungeon.sh' output
[[ ${before%%$'\n'*} == $(stat -f '%i %m' "$ports/$archive") ]]
before=$(tiny_ids)
print -- '-- next build' >> tiny-dungeon/game/game.lua
reject 'Rebuild Tiny Dungeon' apply_tiny
print '# next build' >> "tiny-dungeon/packaging/portmaster/$launcher"
/bin/bash tiny-dungeon/packaging/portmaster/build.sh >/dev/null
# Interrupt while the second file is staged. Neither old file should change.
fault="stop-copy:$launcher" reject "Update $launcher" apply_tiny
[[ $before == $(tiny_ids) ]]
[[ -z $(find "$ports" -name '.sync-knulli.*') ]]
apply_tiny
cmp "$ports/$archive" "$src/$archive"
cmp "$ports/$launcher" "$src/$launcher"
[[ $(<"$ports/$game/conf/trail0.dat") == save && $(<"$ports/$game/log.txt") == log &&
   $(<"$ports/$game/runtime") == runtime && $(<"$ports/Other Game.sh") == other ]]
print 'PASS interruption, update and preservation'
