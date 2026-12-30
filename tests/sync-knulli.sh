#!/bin/zsh -f
# Run /bin/zsh tests/sync-knulli.sh from a checkout with the native build tools.
set -eu -o pipefail
export PATH=/usr/bin:/bin:/usr/sbin:/sbin:$PATH COPYFILE_DISABLE=1
repo=${0:A:h:h}
cd "$repo"
[[ ! -L build ]] || exit 1
mkdir -p build
work=$(mktemp -d "$repo/build/sync tests.XXXXXX")
trap 'rm -rf -- "$work"' EXIT
export TMPDIR=$work
# Copy only the build and sync inputs, never previous outputs.
tar -cf - sync-knulli.sh handheld/{native,godot,gamelist.pl} */screenshots/gameplay.png \
    {quiver-deep,cairn-key}/{game/*.{gd,tscn,godot},packaging/portmaster} \
    {pocket-digger,monster-garden,boom-caves,siltwake}/{src,SDL3-LICENSE.txt} \
    {duck-and-cover,sprout-spout,sunken-summit,crate-quay,bellforge}/{game,packaging/portmaster} tiny-dungeon/{game,packaging/love,packaging/portmaster} | tar -xf - -C "$work"
cd "$work"
# Restore edited fixtures from this run's inputs even if the checkout changes.
mkdir originals
tar -cf - {sprout-spout,sunken-summit,crate-quay,bellforge}/game/main.lua \
    {duck-and-cover,tiny-dungeon}/game/game.lua {tiny-dungeon,boom-caves}/screenshots/gameplay.png |
    tar -xf - -C originals
share="$work/Finder share-1"
ports=$share/roms/ports
src=build/knulli/ports
titles=('Pocket Digger' 'Monster Garden' 'Boom Caves' 'Tiny Dungeon' 'Duck & Cover' 'Sprout Spout' 'Sunken Summit' 'Crate Quay' 'Bellforge' 'Quiver Deep' 'Cairn Key' Siltwake)
game=tinydungeon
launcher='Tiny Dungeon.sh'
archive=$game/TinyDungeon-1.2.0-provisional.love
sprout=sproutspout/SproutSpout-1.0.2.love
sprout_title='Sprout Spout.sh'
summit=sunken-summit/SunkenSummit-1.0.0.love
summit_title='Sunken Summit.sh'
quay=cratequay/CrateQuay-0.1.2.love
quay_title='Crate Quay.sh'
forge=bellforge/Bellforge-0.2.0.love
forge_title=Bellforge.sh
quiver_title='Quiver Deep.sh'
cairn_title='Cairn Key.sh'
native=pocketdigger/pocketdigger.aarch64
tiny_shot=tiny-dungeon/screenshots/gameplay.png
boom_shot=boom-caves/screenshots/gameplay.png
mkdir -p "$ports"

# Stub both macOS mount commands. Only the disposable copy can see these fixtures.
cat > simulate <<'ZSH'
curl() {
    local name=${argv[-3]:t}
    print -r -- "$name" >> "$root/downloads"
    case ${network-offline} in
        offline) return 1 ;;
        "bad:$name") print damaged > "$argv[-1]" ;;
        *) cat "$root/upstream/$name" > "$argv[-1]" ;;
    esac
}
install() {
    /usr/bin/install "$@" || return 1
    [[ $argv[-1] == .sync-knulli.*/gptokeyb ]] || return 0
    case ${fault-} in
        no-exec) chmod a-x "$argv[-1]" ;;
        late-helper) print custom > "$pm/gptokeyb" ;;
    esac
}
read_mounts() { : > "$root/read-mounts"; cat "$root/mounts"; }
connect_share() {
    print -r -- "$@" >> "$root/requests"
    print -u2 'private authentication output'
    [[ -f $root/connected ]] || return 1
    /bin/cp "$root/connected" "$root/mounts"
}
cp() {
    /bin/cp "$@" || return 1
    case ${fault-} in
        remove-helper) [[ $argv[-1] != */quiverdeep/*.pck ]] || rm "$pm/gptokeyb" ;;
        "stage:${argv[-1]#*/}") chmod a-x "$argv[-1]" ;;
        "stop-copy:${argv[-1]#*/}") kill -TERM $$ ;;
        "change:${argv[-1]#*/}") print '<!-- frontend edit -->' >> gamelist.xml ;;
        "corrupt:${argv[-1]#*/}") print damaged >> "$argv[-1]" ;;
    esac
}
mv() {
    /bin/mv "$@" || return 1
    local dest=$argv[-1]
    print -r -- "$dest" >> "$root/moves"
    if [[ $dest == gamelist.xml.*.bak ]]; then
        case ${fault-} in
            stop-backup) kill -TERM $$ ;;
            edit-backup) print '<!-- late edit -->' >> gamelist.xml ;;
            replace-art:*) print 'late edit' > "${fault#replace-art:}" ;;
            damage-backup) print damaged >> "$dest" ;;
        esac
    fi
    case ${fault-} in
        "stop:$dest") kill -TERM $$ ;;
        "create-list:$dest") print '<gameList source="frontend"/>' > gamelist.xml ;;
        "installed:$dest") chmod a-x "$dest" ;;
        "installed:$dest/$dest.aarch64") chmod a-x "$dest/$dest.aarch64" ;;
    esac
}
ZSH
sed -i '' -e '1r simulate' -e 's|/sbin/mount|read_mounts|g' -e 's|/usr/bin/osascript|connect_share|g' sync-knulli.sh
if grep -Eq '/sbin/mount|/usr/bin/osascript' sync-knulli.sh; then exit 1; fi
run_sync() { : > requests; ./sync-knulli.sh "$@"; }
requested_once() { [[ $(<requests) == '-e mount volume "smb://knulli/share"' ]]; }
apply_tiny() { run_sync --apply "$share" "$game"; }
tiny_ids() { stat -f '%i %m' "$ports/$archive" "$ports/$launcher"; }
list=$ports/gamelist.xml
xpath() { xmllint --nonet --xpath "$1" "$list"; }
check_all() {
    diff -r -x images -x gamelist.xml "$src" "$ports"
    [[ $(find "$ports" -type f | wc -l) -eq 41 && $(xpath 'count(/gameList/game)') == $#titles &&
       $(xpath 'count(/gameList/game/screenshot)') == 0 ]]
    local title node png
    for title in "${titles[@]}"; do
        node="/gameList/game[path='./$title.sh']"
        [[ $(xpath "count($node)") == 1 && $(xpath "string($node/name)") == "$title" &&
           $(xpath "string($node/players)") == 1 && $(xpath "string($node/family)") == 'Pixel Arcade (sync-knulli)' &&
           -n $(xpath "string($node/genre)") && -n $(xpath "string($node/desc)") ]]
        if [[ $title == 'Sprout Spout' ]]; then
            [[ $(xpath "count($node/developer)") == 0 && $(xpath "string($node/genre)") == Puzzle-Game &&
               $(xpath "string($node/desc)") == *otter* ]]
        elif [[ $title == 'Cairn Key' ]]; then
            [[ $(xpath "count($node/developer)") == 0 && $(xpath "string($node/genre)") == Adventure &&
               $(xpath "string($node/desc)") == *'Warrior, Archer or Mage'* ]]
        elif [[ $title == 'Quiver Deep' ]]; then
            [[ $(xpath "count($node/developer)") == 0 && $(xpath "string($node/genre)") == Shooter &&
               $(xpath "string($node/desc)") == *'B to dodge'* ]]
        elif [[ $title == Siltwake ]]; then
            [[ $(xpath "count($node/developer)") == 0 && $(xpath "string($node/genre)") == Action &&
               $(xpath "string($node/desc)") == *'underground lakes'*'Spray eight materials'* ]]
        elif [[ $title == Bellforge ]]; then
            [[ $(xpath "count($node/developer)") == 0 && $(xpath "string($node/genre)") == Action &&
               $(xpath "string($node/desc)") == *'sleeping bells'* ]]
        elif [[ $title == 'Crate Quay' ]]; then
            [[ $(xpath "string($node/genre)") == Puzzle-Game && $(xpath "string($node/desc)") == *puffin* ]]
        elif [[ $title == 'Duck & Cover' ]]; then
            [[ $(xpath "count($node/developer)") == 0 && $(xpath "string($node/genre)") == Action ]]
        elif [[ $title == 'Sunken Summit' ]]; then
            [[ $(xpath "count($node/developer)") == 0 && $(xpath "string($node/genre)") == Platform &&
               $(xpath "string($node/desc)") == *"beacons"* ]]
        else
            [[ $(xpath "string($node/developer)") == "$title contributors" ]]
        fi
        png=$(xpath "string($node/image)")
        [[ $png == ./images/*.png && $(xpath "count($node/image)") == 1 ]]
        cmp "$ports/$png" "${${${title:l}//&/and}// /-}/screenshots/gameplay.png"
    done
}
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
run_sync --help > output
grep -q 'Usage' output
run_sync -h > output
reject 'Usage' run_sync --force "$share"
reject 'Usage' run_sync --apply relative/path
reject 'Usage' run_sync "$share" --apply
reject 'Usage' run_sync --apply "$share" "$game" extra
reject 'Usage' run_sync --apply "$share" ../tinydungeon
reject 'Usage' run_sync --apply ''
reject 'Usage' /bin/bash handheld/native/build.sh tinydungeon
[[ ! -e build && ! -e read-mounts && ! -s requests ]]
print 'PASS help and invalid arguments do not build or look for a mount'

for shot in */screenshots/gameplay.png; do
    [[ $(grep -Fo "$shot" "$repo/README.md" | wc -l) -eq 1 ]]
done
print 'PASS one gameplay image per game in the root gallery'

# Reuse only pinned download inputs when available. The builder checks every SHA.
if [[ -d $repo/build/knulli-native/deb ]]; then
    mkdir -p build/knulli-native
    cp -R "$repo/build/knulli-native/deb" build/knulli-native/
fi
mkdir home
export HOME=$work/home
: > mounts
print -r -- "$mount_line" > connected
./sync-knulli.sh --apply > output
requested_once
rm connected
# Missing prerequisites must not add a dead launcher or block the other games.
[[ $(xpath 'count(/gameList/game)') == 10 && ! -e "$ports/$quiver_title" &&
   ! -e "$ports/quiverdeep" && ! -e "$ports/$cairn_title" && ! -e "$ports/cairnkey" &&
   $(find "$ports" -type f | wc -l) -eq 35 ]]
pm=$share/system/.local/share/PortMaster
helper=$pm/gptokeyb
image=$pm/libs/frt_4.1.3.squashfs
cache=$work/home/Library/Caches/knulli-sync
[[ $(<downloads) == gptokeyb && ! -e $share/system ]]
# Use an ARM64 build as inert ELF data. Substitute only the pins in the test copy.
mkdir upstream
cp -X "$src/$native" upstream/gptokeyb
print /dev/uinput >> upstream/gptokeyb
print fixture > upstream/frt_4.1.3.squashfs
pin=3f827fe66741b9cee45dd4808a9d4303ca1ced3a8820084754d99b653455d07b
grep -Fq "$pin" handheld/godot/launcher.sh
grep -Fq "$pin" sync-knulli.sh
for f in upstream/*; do
    fixture=$(shasum -a 256 < "$f" | cut -d ' ' -f 1)
    sed -i '' "s/^pins\[${f:t}\]=.*/pins[${f:t}]=$fixture/" sync-knulli.sh
done
: > moves
: > downloads
run_sync cairnkey > output
grep -Fq "Add $helper" output
grep -Fq "Add $image" output
run_sync quiverdeep > output
grep -Fq "Add $helper" output
grep -Fq "Add $image" output
run_sync --apply tinydungeon > output
[[ ! -s moves && ! -s downloads && ! -e $share/system ]]
reject 'requires PortMaster' run_sync --apply cairnkey
reject 'requires PortMaster' run_sync --apply quiverdeep
network=bad:gptokeyb reject 'requires PortMaster' run_sync --apply quiverdeep
network=bad:frt_4.1.3.squashfs reject 'requires PortMaster' run_sync --apply quiverdeep
[[ ! -e $share/system && ! -e $ports/quiverdeep && ! -e $cache/frt_4.1.3.squashfs ]]
cmp upstream/gptokeyb "$cache/gptokeyb"
[[ ! -x $cache/gptokeyb ]]
mv "$cache" saved-cache
ln -s "$work/saved-cache" "$cache"
: > downloads
reject 'requires PortMaster' run_sync --apply quiverdeep
rm "$cache"
mkdir -p "$pm/libs"
ln -s "$work/missing" "$image"
reject 'requires PortMaster' run_sync --apply quiverdeep
rm "$image"
ln -s "$work/upstream/gptokeyb" "$helper"
reject 'requires PortMaster' run_sync --apply quiverdeep
rm "$helper"
mv "$pm" saved-pm
ln -s "$work/saved-pm" "$pm"
reject 'requires PortMaster' run_sync --apply quiverdeep
rm "$pm"
mv saved-pm "$pm"
cp -X /usr/bin/true "$helper"
reject 'requires PortMaster' run_sync --apply quiverdeep
cmp /usr/bin/true "$helper"
rm "$helper"
print damaged > "$image"
: > moves
run_sync --apply > output 2>&1
grep -q 'Skipping Quiver Deep, Cairn Key' output
grep -q 'Already up to date' output
[[ ! -s moves && ! -s downloads && ! -e $helper && $(<"$image") == damaged ]]
rm "$image"
cp -X upstream/gptokeyb "$helper"
cp -X "$list" before-race
network=ok fault=remove-helper reject 'Quiver Deep dependencies changed' run_sync --apply quiverdeep
[[ -f $image && ! -e $helper && ! -e $ports/quiverdeep && ! -e "$ports/$quiver_title" &&
   -z $(find "$ports/images" -name 'quiverdeep-*') ]]
cmp before-race "$list"
rm "$cache/frt_4.1.3.squashfs"
: > downloads
: > moves
rm -r "$share/system"
print 'PASS offline fallback, preview, unrelated game, bad downloads, unsafe paths and existing files'
# Build the actual releases. Both cartridges changed without changing filenames.
mkdir base
git -C "$repo" archive 7e50a17d16842e3f1b89bc4d17210d2112f14788 \
    {sunken-summit,bellforge}/{game,packaging/portmaster} | tar -xf - -C base
for dir in sunken-summit bellforge; do
    KNULLI_BUILD_PORTS="$work/base/ports" /bin/bash "base/$dir/packaging/portmaster/build.sh" > output
done
for cart in "$summit" "$forge"; do
    if cmp -s "base/ports/$cart" "$ports/$cart"; then exit 1; fi
    cp -X "base/ports/$cart" "$ports/$cart"
done

network=ok run_sync --apply > output
[[ $(<downloads) == $'gptokeyb\nfrt_4.1.3.squashfs' && $(stat -f %Lp "$helper") == 755 &&
   $(stat -f %Lp "$image") == 644 ]]
cmp upstream/gptokeyb "$helper"
cmp upstream/frt_4.1.3.squashfs "$image"
grep -Fxq quiverdeep moves
grep -Fxq cairnkey moves
[[ $(tail -n 1 moves) == gamelist.xml ]]
mv "$ports"/gamelist.xml.*.bak previous-list
print 'PASS fresh runtime setup and ten games upgraded to twelve'
: > downloads
: > moves
# Runtime-only repair. A different executable PortMaster release must survive.
print older >> "$helper"
prior=$(stat -f '%i %m %z' "$helper")
rm "$image" "$cache/frt_4.1.3.squashfs"
network=ok run_sync --apply quiverdeep > output
[[ $(<downloads) == frt_4.1.3.squashfs && $(stat -f '%i %m %z' "$helper") == "$prior" ]]
cmp upstream/frt_4.1.3.squashfs "$image"
: > downloads
: > moves
chmod -x "$helper"
reject 'requires PortMaster' run_sync --apply quiverdeep
[[ ! -x $helper ]]
rm "$helper"
print stale > "$cache/gptokeyb"
reject 'requires PortMaster' run_sync --apply quiverdeep
[[ ! -s moves && ! -s downloads && ! -e $helper && $(<"$cache/gptokeyb") == stale ]]
mv saved-cache/gptokeyb "$cache/gptokeyb"
fault=no-exec reject 'Missing execute permission on staged file' run_sync --apply quiverdeep
[[ ! -e $helper ]]
fault=late-helper reject 'Target appeared' run_sync --apply quiverdeep
[[ $(<"$helper") == custom && ! -s moves ]]
rm "$helper"
run_sync --apply quiverdeep > output
[[ $(<moves) == "$helper" && -x $helper && ! -s downloads ]]
cmp upstream/gptokeyb "$helper"
mv "$cache" unused-cache
print 'PASS partial setup, offline cache repair, stale cache and existing helper preservation'
check_all
: > moves
touch -t 200101010000 {quiver-deep,cairn-key}/game/main.gd {tiny-dungeon,duck-and-cover,sprout-spout,sunken-summit,crate-quay,bellforge}/game/save.lua
run_sync --apply > output
grep -q 'Already up to date' output
[[ ! -s moves && ! -s downloads && ! -e $cache ]]
check_all
mapping=$(sed -n "s/.*mapping='\([^']*\)'.*/\1/p" handheld/native/launcher.sh)
[[ -n $mapping ]]
for script in "$src"/*.sh; do
    grep -Fq "$mapping" "$script"
done
print 'PASS direct apply from source, twelve byte-stable rebuilds, common controller fallback and no repeat writes'

# Build the last nine-stage release, including its original launcher templates.
campaign=b7cdaf6d7f8df5ee5532544b45b1a75f1118e1eb
mkdir -p campaign/build/knulli-native
git -C "$repo" archive "$campaign" handheld/native \
    {pocket-digger,monster-garden,boom-caves}/{src,SDL3-LICENSE.txt} \
    {tiny-dungeon,duck-and-cover,sprout-spout,sunken-summit,crate-quay,bellforge,quiver-deep}/{game,packaging} |
    tar -xf - -C campaign
cp -R build/knulli-native/deb campaign/build/knulli-native/
mv "$ports" current-twelve
mkdir "$ports"
for builder in campaign/handheld/native/build.sh campaign/*/packaging/portmaster/build.sh; do
    KNULLI_BUILD_PORTS="$ports" /bin/bash "$builder" > output
done
for folder in "$ports"/*(/); do
    mkdir "$folder/conf"
    print "${folder:t}" > "$folder/conf/save"
done
cp -R "$ports" campaign/previous
run_sync > output
diff -r campaign/previous "$ports"
run_sync --apply > output
for file in "$src"/*.sh "$src"/*/*; do
    cmp "$file" "$ports/${file#$src/}"
done
for folder in campaign/previous/*(/); do
    diff -r "$folder/conf" "$ports/${folder:t}/conf"
done
: > moves
run_sync --apply > output
grep -q 'Already up to date' output
[[ ! -s moves ]]
mv "$ports" campaign/upgraded
mv current-twelve "$ports"
print 'PASS ten released packages upgraded to twelve, saves preserved and no repeat writes'

# The first island release shared its launcher template with Quiver Deep.
mkdir island
git -C "$repo" archive 5ca1b61ee1e62e88f2e463eac9d11077cbecd4b0 handheld/{godot,gamelist.pl} \
    {quiver-deep,cairn-key}/{game,packaging/portmaster,screenshots/gameplay.png} | tar -xf - -C island
mv "$ports" current-twelve
mkdir -p "$ports/images"
entries=()
for title in 'Cairn Key' 'Quiver Deep'; do
    folder=${${title:l}// /-}
    id=${folder//-/}
    KNULLI_BUILD_PORTS="$ports" /bin/bash "island/$folder/packaging/portmaster/build.sh" > output
    shot="island/$folder/screenshots/gameplay.png"
    image_hash=$(shasum -a 256 < "$shot" | cut -c1-16)
    png=images/$id-gameplay-$image_hash.png
    cp -X "$shot" "$ports/$png"
    entries+=("$title.sh" "$png")
    print history > "$ports/$id/log.txt"
    saves="$ports/$id/conf/godot/app_userdata/$title"
    mkdir -p "$saves"
    if [[ $id == cairnkey ]]; then
        for file in cairn-{1,2}.sav cairn.tmp quest{0,1}.sav; do print "$file" > "$saves/$file"; done
    else
        for file in quiver-{1,2}.sav; do print "$file" > "$saves/$file"; done
    fi
done
print '<gameList/>' | /usr/bin/perl island/handheld/gamelist.pl "${entries[@]}" > "$list"
sed -i '' 's|<name>Cairn Key</name>|&<favorite>true</favorite><playcount>17</playcount>|' "$list"
cp -R "$ports" island/previous
: > moves
run_sync quiverdeep > output
run_sync cairnkey > output
diff -r island/previous "$ports"
print '# custom' >> "$ports/$cairn_title"
reject 'Unrecognized install' run_sync --apply cairnkey
cp -X "island/previous/$cairn_title" "$ports/$cairn_title"
run_sync --apply quiverdeep > output
run_sync --apply cairnkey > output
node="/gameList/game[path='./$cairn_title']"
[[ $(xpath "string($node/desc)") == *'Warrior, Archer or Mage'* && $(xpath "string($node/favorite)") == true &&
   $(xpath "string($node/playcount)") == 17 ]]
cmp "$ports/$(xpath "string($node/image)")" cairn-key/screenshots/gameplay.png
for title in "$cairn_title" "$quiver_title"; do
    cmp "$ports/$title" "current-twelve/$title"
done
for f in current-twelve/{quiverdeep,cairnkey}/*.pck; do cmp "$f" "$ports/${f#current-twelve/}"; done
cmp <(sed '/^hash=/d' "island/previous/$quiver_title") <(sed '/^hash=/d' "$ports/$quiver_title")
for f in island/previous/**/*(.D); do
    [[ ${f:t} == "$cairn_title" || ${f:t} == "$quiver_title" || ${f:t} == gamelist.xml ]] || cmp "$f" "$ports/${f#island/previous/}"
done
sed -i '' '/<name>Cairn Key<\/name>/,/<\/game>/s|<desc>.*</desc>|<desc>My island</desc>|' "$list"
: > moves
run_sync --apply quiverdeep > output
run_sync --apply cairnkey > output
[[ ! -s moves && $(xpath "string($node/desc)") == 'My island' ]]
mv "$ports" island/upgraded
mv current-twelve "$ports"
print 'PASS 5ca1b61 Godot upgrades, unchanged Quiver bindings, old and new saves, logs, artwork and metadata'

# Exercise the exact released scripts and the previous sync's 1.0.0 alias.
cp -R "$ports" fresh-twelve
old_title='Butter Peak.sh'
saved="$summit_title.sync-knulli.bak"
node="/gameList/game[path='./$summit_title']"
mv "$ports/sunken-summit" "$ports/butterpeak"
mkdir -p "$ports/butterpeak/conf/love/butter-peak/climb"
print old > "$ports/butterpeak/conf/love/butter-peak/climb/summit0.dat"
mv "$ports/butterpeak/SunkenSummit-1.0.0.love" "$ports/butterpeak/ButterPeak-0.4.0.love"
cp -R "$ports/butterpeak" dormant
mv "$ports/$summit_title" "$ports/$old_title"
sed -i '' 's/sunken-summit/butterpeak/g;s/SunkenSummit-1.0.0/ButterPeak-0.4.0/' "$ports/$old_title"
sed -i '' 's/Sunken Summit.sh/Butter Peak.sh/;s|<name>Sunken Summit</name>|<name>Butter Peak</name><title>Butter Peak</title><favorite>true</favorite><playcount>42</playcount><custom id="1">mine</custom>|;s|Light three beacons[^<]*|Climb the sunken ruins with a pat of butter and wake the sleeping sun.|;s/sunken-summit-gameplay/butterpeak-gameplay/' "$list"
cp -X "$ports/$old_title" stock
cp -X "$list" old-list
cp -R "$ports" previous-summit
run_sync sunken-summit > output
[[ $(<output) == *"Add $summit_title"* && $(<output) != *"$old_title"* && ! -s moves ]]
diff -r previous-summit "$ports"

print '# customized' >> "$ports/$old_title"
reject 'Unrecognized install' run_sync --apply sunken-summit
mv "$ports/$old_title" customized
ln -s "$work/stock" "$ports/$old_title"
reject 'Unsafe launcher' run_sync --apply sunken-summit
rm "$ports/$old_title"
reject 'Unverified previous launcher' run_sync --apply sunken-summit
cp -X stock "$ports/$old_title"
ln "$ports/$old_title" linked
reject 'Unsafe launcher' run_sync --apply sunken-summit
rm linked
ln -s missing "$ports/$summit_title"
reject 'Symlink' run_sync --apply sunken-summit
rm "$ports/$summit_title"
ln -s missing "$ports/$saved"
reject 'Backup already exists' run_sync --apply sunken-summit
rm "$ports/$saved"
for conflict in 'Sunken Summit.sh' 'Butter Peak.sh' 'butter peak.sh' '../Butter Peak.sh'; do
    sed "s|</gameList>|<game><path>./$conflict</path></game></gameList>|" old-list > "$list"
    reject 'Cannot merge gamelist.xml' run_sync --apply sunken-summit
done
cp -X old-list "$list"
[[ ! -s moves ]]
diff -r previous-summit "$ports"

check_summit() {
    [[ ! -e "$ports/$old_title" && -x "$ports/$summit_title" && $(<output) != *'Butter Peak'* &&
       $(xpath 'count(/gameList/game)') == $#titles && $(xpath "count($node)") == 1 &&
       $(xpath "string($node/name)") == 'Sunken Summit' && $(xpath "string($node/favorite)") == true &&
       $(xpath "string($node/playcount)") == 42 && $(xpath "string($node/custom[@id='1'])") == mine &&
       $(<"$list") != *'Butter Peak'* && $(<"$list") != *butterpeak-gameplay* ]]
    cmp "$ports/$summit_title" "$src/$summit_title"
    cmp "$ports/$summit" "$src/$summit"
    cmp "$ports/$(xpath "string($node/image)")" sunken-summit/screenshots/gameplay.png
    cmp "$ports/$saved" "$1"
    cmp "$ports"/gamelist.xml.sync-knulli-*.bak "$2"
    diff -r dormant "$ports/butterpeak"
    : > moves
    run_sync --apply sunken-summit > output
    [[ $(<output) == *'Already up to date'* && ! -s moves ]]
}

for release in 4 3 2 1; do
    sed -i '' "s/ButterPeak-0.4.0/ButterPeak-0.$release.0/" "$ports/$old_title"
    if [[ $release == 1 ]]; then
        sed -i '' 's/Sunken Summit/Butter Peak/' "$ports/$old_title"
        sed -i '' 's/Climb the sunken ruins[^<]*/Carry butter up a mountain of bread and make a giant waffle smile./' "$list"
    fi
    cp -X "$ports/$old_title" released
    cp -X "$list" prior-list
    if [[ $release == 4 ]]; then
        run_sync --apply > output
    else
        if [[ $release == 3 || $release == 2 ]]; then
            stop=$saved
            if [[ $release == 2 ]]; then stop=$summit_title; fi
            fault="stop:$stop" reject "Add $summit_title" run_sync --apply sunken-summit
            cmp prior-list "$list"
            cmp released "$ports/$saved"
            [[ ! -e "$ports/$old_title" ]]
        fi
        run_sync --apply sunken-summit > output
    fi
    check_summit released prior-list
    [[ $(xpath "string($node/desc)") == *beacons* ]]
    mv "$ports" "upgrade-$release"
    cp -R previous-summit "$ports"
done
print 'PASS four direct upgrades, safe preview, launcher and XML conflicts, interrupted moves and retry'

# The previous sync could stop after installing the cartridge but before switching scripts.
mkdir ice
git -C "$repo" archive 5a25333e905bf24455b3f62d3386e163332875f1 \
    sunken-summit/{game,packaging/portmaster} | tar -xf - -C ice
KNULLI_BUILD_PORTS="$work/ice/ports" /bin/bash ice/sunken-summit/packaging/portmaster/build.sh > output
for release in base ice; do
    cp -R "$release/ports/sunken-summit" "$ports/"
    print changed >> "$ports/$summit"
    reject 'Unrecognized install' run_sync --apply sunken-summit
    [[ ! -s moves ]]
    cp -X "$release/ports/$summit" "$ports/$summit"
    run_sync --apply sunken-summit > output
    check_summit stock old-list
    mv "$ports" "resumed-$release"
    cp -R previous-summit "$ports"
done
print 'PASS interrupted 1.0.0 upgrades resume only with either exact released cartridge'

# The previous sync finished, leaving the 1.0.0 script under its old name.
cp -R base/ports/sunken-summit "$ports/"
cp -X "base/ports/$forge" "$ports/$forge"
cp -X "base/ports/$summit_title" "$ports/$old_title"
sed -i '' 's|<name>Butter Peak</name>|<name>Sunken Summit</name>|;s/Climb the sunken ruins[^<]*/Custom description/;s/butterpeak-gameplay/sunken-summit-gameplay/' "$list"
cp -X "$list" prior-list
mkdir -p "$ports/sunken-summit/conf/love/sunken-summit/climb"
for slot in {summit,frost,ember}{0,1}.dat; do
    print "$slot" > "$ports/sunken-summit/conf/love/sunken-summit/climb/$slot"
done
cp -R "$ports/sunken-summit/conf" active-saves
cp -X "$src/$summit_title" "$ports/$summit_title"
reject 'Two launchers' run_sync --apply sunken-summit
mv "$ports/$old_title" alias-script
print '# custom' >> "$ports/$summit_title"
reject 'Unrecognized install' run_sync --apply sunken-summit
mv "$ports/$summit_title" custom-script
mv alias-script "$ports/$old_title"
[[ ! -s moves ]]
run_sync --apply > output
check_summit "base/ports/$summit_title" prior-list
[[ $(xpath "string($node/desc)") == 'Custom description' ]]
diff -r active-saves "$ports/sunken-summit/conf"
diff -r -x gamelist.xml -x 'gamelist.xml.*.bak' -x "$saved" -x butterpeak -x conf fresh-twelve "$ports"
print -- '-- changed cartridge' >> sunken-summit/game/main.lua
run_sync --apply sunken-summit > output
cmp "$ports/$summit" "$src/$summit"
diff -r active-saves "$ports/sunken-summit/conf"
diff -r dormant "$ports/butterpeak"
cp -X "originals/sunken-summit/game/main.lua" sunken-summit/game/main.lua
mv "$ports" upgraded-twelve
mv fresh-twelve "$ports"
run_sync --apply > output
: > moves
print 'PASS managed 1.0.0 alias, both save roots, other games, twelve-game update and repeat'

# A broken build must never reach mount discovery, even with usable old files.
rm read-mounts
for id builder in monstergarden handheld/native/build.sh tinydungeon tiny-dungeon/packaging/portmaster/build.sh \
                  duckandcover duck-and-cover/packaging/portmaster/build.sh \
                  sproutspout sprout-spout/packaging/portmaster/build.sh \
                  cairnkey cairn-key/packaging/portmaster/build.sh \
                  quiverdeep quiver-deep/packaging/portmaster/build.sh \
                  bellforge bellforge/packaging/portmaster/build.sh \
                  cratequay crate-quay/packaging/portmaster/build.sh \
                  sunken-summit sunken-summit/packaging/portmaster/build.sh; do
    mv "$builder" real-builder
    print 'exit 0' > "$builder"
    reject 'Missing or invalid build output' run_sync --apply "$id"
    reject 'Missing or invalid build output' run_sync "$id"
    : > "$builder"
    reject 'Missing or empty builder' run_sync --apply "$id"
    mv real-builder "$builder"
    [[ ! -e read-mounts && ! -s requests && ! -s moves ]]
done
check_all
print 'PASS successful no-output builders cannot reuse stale native, LÖVE or Godot files'

mv pocket-digger/src/main.c pocket.c
reject 'Build failed: handheld/native/build.sh' run_sync --apply
[[ ! -e read-mounts && ! -s requests && ! -s moves ]]
cmp "$src/$native" "$ports/$native"
mv "$src" built

# Give each selector only its own source folder.
mkdir unselected
mv pocket-digger monster-garden boom-caves tiny-dungeon duck-and-cover sprout-spout sunken-summit crate-quay bellforge quiver-deep cairn-key siltwake unselected/
for dir in monster-garden boom-caves siltwake; do
    id=${dir//-/}
    mv "unselected/$dir" .
    run_sync --apply "$id" > output
    grep -q 'Already up to date' output
    [[ ! -s moves && $(find "$src" -type f | wc -l) -eq 3 ]]
    cmp "$dir/SDL3-LICENSE.txt" "$src/$id/SDL3-LICENSE.txt"
    cmp "$src/$id/$id.aarch64" "built/$id/$id.aarch64"
    if [[ $id == siltwake ]]; then
        mkdir "$ports/siltwake/conf"
        print keep > "$ports/siltwake/conf/custom"
        print first > "$ports/siltwake/conf/siltwake-0.sav"
        print second > "$ports/siltwake/conf/siltwake-1.sav"
        print previous > "$ports/siltwake/conf/siltwake-v3-0.sav"
        print latest > "$ports/siltwake/conf/siltwake-v3-1.sav"
        print water > "$ports/siltwake/conf/siltwake-v4-0.sav"
        print lava > "$ports/siltwake/conf/siltwake-v4-1.sav"
        cp -R "$ports/siltwake/conf" diver-conf
        cp "$dir/src/main.c" diver.c
        sed 's/"Siltwake"/"Siltwake upgrade"/' diver.c > "$dir/src/main.c"
        run_sync --apply siltwake > output
        [[ $(<moves) == siltwake/siltwake.aarch64 ]]
        grep -aFq 'Siltwake upgrade' "$ports/siltwake/siltwake.aarch64"
        : > moves
        run_sync --apply siltwake > output
        [[ ! -s moves ]]
        # Exercise retired stock descriptions without copying them into the game.
        git -C "$repo" show ae1617875f60a42d8fc3320c17305bac201e3ef8:handheld/gamelist.pl |
            awk -F"'" '/^    .Siltwake. +=>/ {print $6} /^    .Siltwake.sh. =>/ {getline; print $2}' > diver-stock
        git -C "$repo" show 51ee99ffcccf1b18f1a45100c5ba4a9b8ccd1131:handheld/gamelist.pl |
            awk -F"'" '/^    .Siltwake. +=>/ {print $6}' >> diver-stock
        git -C "$repo" show dcf91662555da0cc382b337280069236404362ab:handheld/gamelist.pl |
            awk -F"'" '/^    .Siltwake. +=>/ {print $6}' >> diver-stock
        git -C "$repo" show 14ae4bb58805331164f91ed4dde737f60be437fc:handheld/gamelist.pl |
            awk -F"'" '/^    .Siltwake. +=>/ {print $6}' >> diver-stock
        git -C "$repo" show 5c4ed0072cf891ced9a6b6b332afd44e52ba15cd:handheld/gamelist.pl |
            awk -F"'" '/^    .Siltwake. +=>/ {print $6}' >> diver-stock
        git -C "$repo" show 9152c9fbecc4a982068e745cb5a52a4370f0ea30:handheld/gamelist.pl |
            awk -F"'" '/^    .Siltwake. +=>/ {print $6}' >> diver-stock
        [[ $(wc -l < diver-stock) -eq 7 ]]
        node="/gameList/game[path='./Siltwake.sh']/desc"
        cp "$list" diver-list
        while IFS= read -r description; do
            sed "/<name>Siltwake<\/name>/,/<\/game>/s|<desc>.*</desc>|<desc>$description</desc>|" diver-list > "$list"
            run_sync siltwake > output
            [[ ! -s moves && $(xpath "string($node)") == "$description" ]]
            run_sync --apply siltwake > output
            cmp "$list" diver-list
            : > moves
        done < diver-stock
        sed '/<name>Siltwake<\/name>/,/<\/game>/s|<desc>.*</desc>|<desc>My cave</desc>|' diver-list > "$list"
        run_sync --apply siltwake > output
        [[ ! -s moves && $(xpath "string($node)") == 'My cave' ]]
        mv diver-list "$list"
        diff -r diver-conf "$ports/siltwake/conf"
        mv diver.c "$dir/src/main.c"
    fi
    mv "$src" "$id-only"
    mv "$dir" unselected/
done
print 'PASS standalone Monster Garden, Boom Caves and Siltwake builds with their own SDL notices'

# Duck alone from a clean output with no native sources or compiler on PATH.
mv unselected/duck-and-cover .
mv handheld/native unselected/
duck=duckandcover/DuckAndCover-1.0.2.love
duck_title='Duck & Cover.sh'
duck_shot=duck-and-cover/screenshots/gameplay.png
duck_node="/gameList/game[path='./$duck_title']"
duck_only() { PATH=/usr/bin:/bin:/usr/sbin:/sbin run_sync "$@" duckandcover; }
print -- '-- next build' >> duck-and-cover/game/game.lua
duck_only > output
grep -Fq "Update $duck" output
[[ ! -s moves && $(find "$src" -type f | wc -l) -eq 2 ]]
cmp "$ports/$duck" "built/$duck"
pond=$ports/duckandcover/conf/love/duck-and-cover/pond
mkdir -p "$pond"
print previous > "$pond/nest0.dat"
print save > "$pond/nest1.dat"
print renderer > "$ports/duckandcover/log.txt"
# Verify both upgrades, including a retry with a missing old archive.
for version in 1.0.0 1.0.1; do
    old_duck=duckandcover/DuckAndCover-$version.love
    sed -i '' "s/DuckAndCover-1\.0\.2\.love/DuckAndCover-$version.love/" "$ports/$duck_title"
    : > moves
    cp "$ports/$duck" previous-build
    mv "$ports/$duck" "$ports/$old_duck"
    duck_only > output
    grep -Fq "Add $duck" output
    [[ ! -s moves && ! -e $ports/$duck ]]
    mv "$ports/$old_duck" previous-duck
    reject 'Unrecognized install' duck_only --apply
    mv previous-duck "$ports/$old_duck"
    duck_only --apply "$share" > output
    [[ $(<moves) == "$duck"$'\n'"$duck_title" &&
       $(<"$pond/nest0.dat") == previous && $(<"$pond/nest1.dat") == save &&
       $(<"$ports/duckandcover/log.txt") == renderer ]]
    cmp previous-build "$ports/$old_duck"
    cmp "$src/$duck" "$ports/$duck"
    cmp "$src/$duck_title" "$ports/$duck_title"
done
grep -Fq '<path>./Duck &amp; Cover.sh</path>' "$list"
grep -Fq '<name>Duck &amp; Cover</name>' "$list"
cmp "$ports/$(xpath "string($duck_node/image)")" "$duck_shot"
: > moves
duck_only --apply > output
grep -q 'Already up to date' output
rm read-mounts
mv duck-and-cover/game/game.lua edited-duck.lua
reject 'Build failed: duck-and-cover/packaging/portmaster/build.sh' duck_only --apply
[[ ! -e read-mounts && ! -s requests && ! -s moves ]]
cmp "$src/$duck" "$ports/$duck"
cp -X "originals/duck-and-cover/game/game.lua" duck-and-cover/game/
mv "$src" duck-only
mv duck-and-cover unselected/
print 'PASS Duck & Cover alone, ampersand, source update, save retention and failed build before discovery'

# Build each new port alone, then change its source with both save slots present.
for dir in sprout-spout sunken-summit crate-quay bellforge; do
    id=${dir//-/}
    if [[ $dir == sunken-summit ]]; then id=$dir; fi
    mv "unselected/$dir" .
    if [[ $id == sproutspout ]]; then
        program=$sprout title=$sprout_title
        slots=("$ports/$id/conf/love/$dir/beds/"bed{0,1}.sav)
    elif [[ $id == bellforge ]]; then
        program=$forge title=$forge_title
        slots=("$ports/$id/conf/love/$dir/forge/"bell{0,1}.sav)
    elif [[ $id == cratequay ]]; then
        program=$quay title=$quay_title
        slots=("$ports/$id/conf/love/$dir/pier/"quay{0,1}.sav)
    else
        program=$summit title=$summit_title
        slots=("$ports/$id/conf/love/$dir/climb/"summit{0,1}.dat)
    fi
    node="/gameList/game[path='./$title']"
    mv "$ports" before-update
    mkdir "$ports"
    PATH=/usr/bin:/bin:/usr/sbin:/sbin run_sync --apply "$id" > output
    [[ $(find "$ports" -type f | wc -l) -eq 4 && $(xpath 'count(/gameList/game)') == 1 &&
       $(xpath "count($node)") == 1 && -x "$ports/$title" ]]
    cmp "$ports/$program" "built/$program"
    cmp "$ports/$(xpath "string($node/image)")" "$dir/screenshots/gameplay.png"
    mv "$ports" "$id-fresh"
    mv before-update "$ports"
    : > moves
    mkdir -p "${slots[1]:h}"
    print first > "$slots[1]"
    print second > "$slots[2]"
    print renderer > "$ports/$id/log.txt"
    if [[ $id == sproutspout ]]; then
        for version in 1.0.0 1.0.1; do
            old_sprout=sproutspout/SproutSpout-$version.love
            sed -i '' "s/SproutSpout-1\.0\.2\.love/SproutSpout-$version.love/" "$ports/$title"
            reject 'Unrecognized install' run_sync --apply "$id"
            mv "$ports/$program" "$ports/$old_sprout"
            run_sync --apply "$id" > output
            [[ $(<moves) == "$program"$'\n'"$title" ]]
            cmp "built/$program" "$ports/$old_sprout"
            cmp "built/$title" "$ports/$title"
            : > moves
        done
    fi
    if [[ $id == bellforge ]]; then
        previous=bellforge/Bellforge-0.1.0.love
        mv "$ports/$program" "$ports/$previous"
        sed -i '' 's/Bellforge-0.2.0/Bellforge-0.1.0/' "$ports/$title"
        sed -i '' 's/Swing your sword, roll through foes and choose gifts from treasure chests!/Swing your sword, roll past danger and send out a mighty chime!/' "$list"
        run_sync --apply "$id" > output
        [[ $(head -n 2 moves) == "$program"$'\n'"$title" && $(tail -n 1 moves) == gamelist.xml ]]
        [[ $(xpath "string($node/desc)") == *'choose gifts'* ]]
        cmp "built/$program" "$ports/$previous"
        cmp "built/$title" "$ports/$title"
        : > moves
    fi
    if [[ $id == cratequay ]]; then
        for version in 0.1.0 0.1.1; do
            previous=cratequay/CrateQuay-$version.love
            mv "$ports/$program" "$ports/$previous"
            sed -i '' "s/CrateQuay-0\.1\.2/CrateQuay-$version/" "$ports/$title"
            run_sync --apply "$id" > output
            [[ $(<moves) == "$program"$'\n'"$title" ]]
            cmp "built/$program" "$ports/$previous"
            cmp "built/$title" "$ports/$title"
            : > moves
        done
    fi
    print -- '-- next build' >> "$dir/game/main.lua"
    run_sync "$id" > output
    grep -Fq "Update $program" output
    [[ ! -s moves && $(find "$src" -type f | wc -l) -eq 2 ]]
    cmp "$ports/$program" "built/$program"
    run_sync --apply "$share" "$id" > output
    [[ $(<moves) == "$program" && $(<"$slots[1]") == first && $(<"$slots[2]") == second &&
       $(<"$ports/$id/log.txt") == renderer && $(<"$pond/nest1.dat") == save ]]
    cmp "$src/$program" "$ports/$program"
    cmp "$ports/$(xpath "string($node/image)")" "$dir/screenshots/gameplay.png"
    : > moves
    run_sync --apply "$id" > output
    grep -q 'Already up to date' output
    rm read-mounts
    rm "$work/$dir/game/main.lua"
    reject "Build failed: $dir/packaging/portmaster/build.sh" run_sync --apply "$id"
    [[ ! -e read-mounts && ! -s requests && ! -s moves ]]
    cmp "$src/$program" "$ports/$program"
    cp -X "originals/$dir/game/main.lua" "$dir/game/"
    mv "$src" "$id-only"
    mv "$dir" unselected/
    print "PASS ${title:r} fresh alone, changed source, both saves, no-op and failed build before discovery"
done
# The launcher points to one immutable pack. A retry can finish an interrupted update.
mv unselected/quiver-deep .
quiver_desc="string(/gameList/game[path='./$quiver_title']/desc)"
quiver_saves="$ports/quiverdeep/conf/godot/app_userdata/Quiver Deep"
mkdir -p "$quiver_saves"
print previous > "$quiver_saves/quiver-1.sav"
print current > "$quiver_saves/quiver-2.sav"
for revision description in \
    0705378f16f7a8cd122ab0651ca03ec18180a55b 'Explore a dungeon with your bow. Dodge monsters and find the way down.' \
    bb40d296a308a491446cc2273aa5c57df09f46e4 'Tap A to shoot the ringed foe and B to dodge. Find a new bow and reach the glowing arch.' \
    "$campaign" 'Tap A to shoot the ringed foe and B to dodge. Choose a bow and beat three bosses across nine stages.'; do
    mkdir "$revision"
    git -C "$repo" archive "$revision" quiver-deep/{game,packaging/portmaster} | tar -xf - -C "$revision"
    old_ports="$work/$revision/ports"
    KNULLI_BUILD_PORTS="$old_ports" /bin/bash "$revision/quiver-deep/packaging/portmaster/build.sh" > output
    rm "$ports"/quiverdeep/*.pck
    cp -X "$old_ports/$quiver_title" "$ports/$quiver_title"
    cp -X "$old_ports"/quiverdeep/*.pck "$ports/quiverdeep/"
    sed -i '' "/<name>Quiver Deep<\/name>/,/<\/game>/s|<desc>.*</desc>|<desc>$description</desc>|" "$list"
    [[ $(xpath "$quiver_desc") == "$description" ]]
    print '# custom' >> "$ports/$quiver_title"
    reject 'Unrecognized install' run_sync --apply quiverdeep
    cp -X "$old_ports/$quiver_title" "$ports/$quiver_title"
    run_sync --apply quiverdeep > output
    cmp "built/$quiver_title" "$ports/$quiver_title"
    for pack in "$old_ports"/quiverdeep/*.pck; do cmp "$pack" "$ports/quiverdeep/${pack:t}"; done
    [[ $(xpath "$quiver_desc") == *'every crystal'*'three bosses'* ]]
    [[ $(<"$quiver_saves/quiver-1.sav") == previous && $(<"$quiver_saves/quiver-2.sav") == current ]]
done
grep -Fxq 'export XDG_DATA_HOME="$PWD/conf"' "$ports/$quiver_title"
[[ $(grep -E '^(a|b|x|y|start) = ' "$ports/$quiver_title") == $'b = c\na = z\nstart = enter' ]]
grep -Fxq 'guide = f8' "$ports/$quiver_title"
sed -i '' '/<name>Quiver Deep<\/name>/,/<\/game>/s|<desc>.*</desc>|<desc>My bow</desc>|' "$list"
: > moves
run_sync --apply quiverdeep > output
[[ ! -s moves && $(xpath "$quiver_desc") == 'My bow' ]]
print 'PASS three Quiver Deep releases, custom launcher and description protection, buttons and saves'
cp -X quiver-deep/game/main.gd pristine.gd
packs=(built/quiverdeep/*.pck)
quiver=${packs[1]#built/}
print '# new build' >> quiver-deep/game/main.gd
run_sync quiverdeep > output
next_pack=$(awk '/^  Add quiverdeep\// {print $2}' output)
[[ $next_pack == quiverdeep/QuiverDeep-*.pck && ! -s moves ]]
cmp "built/$quiver_title" "$ports/$quiver_title"
print damage >> "$ports/$quiver"
reject 'Unrecognized install' run_sync --apply quiverdeep
cp -X "built/$quiver" "$ports/$quiver"
print '# custom' >> "$ports/$quiver_title"
reject 'Unrecognized install' run_sync --apply quiverdeep
cp -X "built/$quiver_title" "$ports/$quiver_title"
[[ ! -s moves ]]
fault="stop:$next_pack" reject "Add $next_pack" run_sync --apply quiverdeep
cmp "built/$quiver_title" "$ports/$quiver_title"
cmp "built/$quiver" "$ports/$quiver"
run_sync --apply quiverdeep > output
[[ $(<moves) == "$next_pack"$'\n'"$quiver_title" ]]
cmp "$src/$next_pack" "$ports/$next_pack"
: > moves
run_sync --apply quiverdeep > output
grep -q 'Already up to date' output
rm read-mounts quiver-deep/game/main.gd
reject 'Cannot pack Quiver Deep' run_sync --apply quiverdeep
[[ ! -e read-mounts && ! -s moves ]]
mv pristine.gd quiver-deep/game/main.gd
mv "$src" quiver-only
mv quiver-deep unselected/
print 'PASS Quiver Deep isolated build, damaged pack, custom launcher, interrupted upgrade, retry and missing source'
mv unselected/cairn-key .
cairn_saves="$ports/cairnkey/conf/godot/app_userdata/Cairn Key"
mkdir -p "$cairn_saves"
print first > "$cairn_saves/cairn-1.sav"
print second > "$cairn_saves/cairn-2.sav"
packs=(built/cairnkey/*.pck)
cairn=${packs[1]#built/}
cp -X cairn-key/game/main.gd pristine-cairn.gd
print '# updated' >> cairn-key/game/main.gd
run_sync cairnkey > output
next_pack=$(awk '/^  Add cairnkey\// {print $2}' output)
[[ $next_pack == cairnkey/CairnKey-*.pck && ! -s moves && ! -e "$src/quiverdeep" ]]
cmp "built/$cairn_title" "$ports/$cairn_title"
cp -X "built/$quiver_title" "$ports/$cairn_title"
reject 'Unrecognized install' run_sync --apply cairnkey
cp -X "built/$cairn_title" "$ports/$cairn_title"
run_sync --apply cairnkey > output
[[ $(<moves) == "$next_pack"$'\n'"$cairn_title" ]]
cmp "built/$cairn" "$ports/$cairn"
: > moves
run_sync --apply cairnkey > output
grep -q 'Already up to date' output
[[ ! -s moves && $(<"$cairn_saves/cairn-1.sav") == first && $(<"$cairn_saves/cairn-2.sav") == second &&
   $(<"$quiver_saves/quiver-1.sav") == previous && $(<"$quiver_saves/quiver-2.sav") == current ]]
rm read-mounts cairn-key/game/main.gd
ln -s "$work/pristine-cairn.gd" cairn-key/game/main.gd
reject 'Cannot pack Cairn Key' run_sync --apply cairnkey
[[ ! -e read-mounts && ! -s moves ]]
rm cairn-key/game/main.gd
mv pristine-cairn.gd cairn-key/game/main.gd
mv "$src" cairn-only
mv cairn-key unselected/
print 'PASS Cairn Key isolated upgrade, crossed launcher, separate saves, repeat and unsafe source'
mv unselected/native handheld/

mv unselected/tiny-dungeon .
old_tiny=$game/TinyDungeon-1.1.1-provisional.love
trails=$ports/$game/conf/love/tiny-dungeon/trails
mkdir -p "$trails"
print previous > "$trails/trail0.dat"
print current > "$trails/trail1.dat"
sed -i '' 's/TinyDungeon-1\.2\.0-/TinyDungeon-1.1.1-/' "$ports/$launcher"
mv "$ports/$archive" "$ports/$old_tiny"
run_sync "$game" > output
grep -Fq "Add $archive" output
[[ ! -s moves && ! -e $ports/$archive ]]
mv "$ports/$old_tiny" previous-tiny
reject 'Unrecognized install' apply_tiny
mv previous-tiny "$ports/$old_tiny"
apply_tiny > output
[[ $(<moves) == "$archive"$'\n'"$launcher" &&
   $(<"$trails/trail0.dat") == previous && $(<"$trails/trail1.dat") == current ]]
cmp "built/$archive" "$ports/$old_tiny"
cmp "$src/$launcher" "$ports/$launcher"
: > moves
apply_tiny > output
grep -q 'Already up to date' output
print 'PASS Tiny Dungeon upgrade preserves the previous archive and both trails'
print -- '-- updated source' >> tiny-dungeon/game/game.lua
PATH=/usr/bin:/bin:/usr/sbin:/sbin run_sync --apply "$share" "$game" > output
[[ $(<moves) == "$archive" && $(find "$src" -type f | wc -l) -eq 2 ]]
cmp "$src/$archive" "$ports/$archive"
: > moves
rm read-mounts
mv tiny-dungeon/game/game.lua edited.lua
reject 'Build failed: tiny-dungeon/packaging/portmaster/build.sh' run_sync "$game"
[[ ! -e read-mounts && ! -s requests && ! -s moves ]]
cmp "$src/$archive" "$ports/$archive"
print 'PASS Tiny Dungeon alone and both build failures before mount discovery'

mv tiny-dungeon unselected/
mv unselected/pocket-digger .
mkdir -p "$ports/pocketdigger/conf"
for slot in flight-1 rescue-v1-1; do
    print "$slot" > "$ports/pocketdigger/conf/$slot.sav"
done
mv "$src" tiny-only
sed 's/"Pocket Digger"/"Pocket Digger preview"/' pocket.c > pocket-digger/src/main.c
run_sync pocketdigger > output
grep -Fq "Update $native" output
grep -aFq 'Pocket Digger preview' "$src/$native"
[[ ! -s moves && $(find "$src" -type f | wc -l) -eq 3 ]]
cmp "built/$native" "$ports/$native"
sed 's/"Pocket Digger"/"Pocket Digger applied"/' pocket.c > pocket-digger/src/main.c
run_sync --apply "$share" pocketdigger > output
[[ $(<moves) == "$native" ]]
grep -aFq 'Pocket Digger applied' "$ports/$native"
cmp "$src/$native" "$ports/$native"
for slot in flight-1 rescue-v1-1; do
    [[ $(<"$ports/pocketdigger/conf/$slot.sav") == "$slot" ]]
done
for desc in 'Dig tunnels, find sparkling gems and rescue friends hidden underground.' 'My own description'; do
    result=$(print -r -- "<gameList><game><path>./Pocket Digger.sh</path><desc>$desc</desc></game></gameList>" |
        /usr/bin/perl handheld/gamelist.pl 'Pocket Digger.sh' 'images/test.png')
    if [[ $desc == My* ]]; then
        [[ $result == *"$desc"* ]]
    else
        [[ $result == *"little rabbits"* ]]
    fi
done
mv unselected/* .
print 'PASS one native game, source changes, preview without share writes and explicit apply'

# Freeze the real builds for the fault tests below, including deliberately
# missing and corrupt output that a normal rebuild would replace.
mv "$ports" first-install
mkdir "$ports"
rm moves
mv "$src" native-only
src=fixtures
mkdir "$src"
mv "built/$game" "built/$launcher" "$src/"
cp -X "originals/tiny-dungeon/game/game.lua" tiny-dungeon/game/
mv tiny-dungeon/packaging/portmaster/{build.sh,rebuild.sh}
for builder in handheld/native/build.sh {tiny-dungeon,duck-and-cover,sprout-spout,sunken-summit,crate-quay,bellforge,quiver-deep,cairn-key}/packaging/portmaster/build.sh; do
    print 'cp -R fixtures/* "$KNULLI_BUILD_PORTS/"' > "$builder"
done
reject 'Missing or invalid build' run_sync
reject 'Missing or invalid build' run_sync --apply
reject 'Missing or invalid build' run_sync --apply "$share"
grep -q 'pocketdigger.aarch64' output
grep -q 'Monster Garden.sh' output
grep -q 'boomcaves/SDL3-LICENSE.txt' output
reject 'mounted root' run_sync --apply "$ports" "$game"
for wrong in "${mount_line/smbfs/apfs}" "${mount_line/KNULLI/other}" "${mount_line/KNULLI/knulli.example}" "${mount_line/\/share /\/other }"; do
    print -r -- "$wrong" > mounts
    reject 'mounted root' apply_tiny
    [[ ! -s requests ]]
done
print -r -- "${mount_line/KNULLI/KNULLI.local}" > mounts
run_sync "$share" "$game" > output
rm mounts
reject 'Cannot read mounted volumes' run_sync "$game"
[[ ! -s requests ]]
wrong="//other/share on $work/share (smbfs, nodev, nosuid)"
mkdir -p "$work/share/roms/ports"
print -r -- "$wrong" > mounts
reject 'canceled or unavailable' run_sync --apply "$game"
requested_once
[[ $(<output) != *'authentication output'* ]]
print -r -- "$wrong" > connected
reject 'mounted root' run_sync --apply "$game"
requested_once
print -rl -- "$mount_line" "//knulli/SHARE on $work/share (smbfs)" > connected
reject 'Multiple mounts' run_sync "$game"
requested_once
reject 'Multiple mounts' run_sync --apply "$game"
[[ ! -s requests ]]
run_sync "$share" "$game" > output
[[ ! -s requests ]]
print -r -- "$wrong" > mounts
print -rl -- "$wrong" "//Guest@KnUlLi/SHARE on $share (smbfs, mounted by test)" > connected
run_sync "$game" > output
grep -Fq "Preview $ports" output
requested_once
[[ -z $(ls -A "$work/share/roms/ports") && ! -e moves ]]
rm connected
run_sync "$game" > output
[[ ! -s requests ]]
print 'PASS default URL, mount discovery, explicit override, cancellation and ambiguity'

# The first 64 bytes still look like a 640x480 PNG to file(1).
: > mounts
head -c 64 "originals/$tiny_shot" > "$tiny_shot"
[[ $(file -b "$tiny_shot") == 'PNG image data, 640 x 480,'* ]]
reject 'Invalid screenshot' run_sync "$game"
reject 'Invalid screenshot' run_sync --apply "$game"
[[ ! -s requests && ! -e moves && -z $(ls -A "$ports") ]]
cp -X "originals/$tiny_shot" "$tiny_shot"
print 'PASS truncated PNG rejected before connecting'

print -r -- "$mount_line" > mounts
run_sync "$share" "$game" > output
grep -q 'Add gamelist.xml' output
grep -q 'Add images/tinydungeon-' output
[[ -z $(ls -A "$ports") ]]
mv "$share/roms" real
reject 'unsafe directory' apply_tiny
ln -s "$work/real" "$share/roms"
reject 'unsafe directory' apply_tiny
rm "$share/roms"
mv real "$share/roms"
print 'PASS missing builds and wrong targets'

# Restore the remaining builds and check that each LÖVE manifest is distinct.
mv built/* "$src/"
for target other in "$duck" "$archive" "$sprout" "$duck" "$summit" "$sprout" "$archive" "$summit" "$forge" "$quay"; do
    mv "$src/$target" original
    cp -X "$src/$other" "$src/$target"
    reject 'Invalid build' run_sync --apply "${target:h}"
    mv original "$src/$target"
done
cp -X sunken-summit/game/main.lua original
print -- '-- stale archive' >> sunken-summit/game/main.lua
reject 'Rebuild Sunken Summit with /bin/bash sunken-summit/packaging/portmaster/build.sh' run_sync --apply sunken-summit
mv original sunken-summit/game/main.lua
mv "$src/$native" original
head -c "$(( $(stat -f %z original) - 1 ))" original > truncated
for bad in /usr/bin/true "$src/Pocket Digger.sh" truncated "$src/boomcaves/boomcaves.aarch64"; do
    cp -X "$bad" "$src/$native"
    reject 'Invalid build' run_sync --apply "$share"
done
mv original "$src/$native"
print 'PASS Mac, placeholder, truncated and swapped executables rejected'
run_sync > output
grep -Fxq "  Ports metadata for ${(j:, :)titles}" output
[[ $(grep -c '^  Add ' output) == 41 && $(grep -c '^  Add images/' output) == $#titles &&
   -z $(ls -A "$ports") && ! -e moves ]]
for f in "$native" "$launcher"; do
    chmod a-x "$src/$f"
    reject 'Missing execute permission' run_sync "$share"
    chmod a+x "$src/$f"
    fault="stage:$f" reject 'Missing execute permission' run_sync --apply "$share"
    grep -Fq "$f" output
    [[ -z $(ls -A "$ports") && ! -e moves ]]
done
print -r -- "$wrong" > mounts
print -rl -- "$wrong" "$mount_line" > connected
run_sync --apply
requested_once
[[ -z $(ls -A "$work/share/roms/ports") ]]
rm connected
check_all
[[ $(head -n 13 moves | grep -c '^[a-z-]*$') == 13 && $(tail -n 13 moves | grep -c '\.sh$') == $#titles &&
   $(tail -n 1 moves) == gamelist.xml ]]
: > moves
before=$(stat -f '%i %m' "$list" "$ports"/images/*.png)
run_sync --apply > output
grep -q 'up to date' output
[[ ! -s moves && $before == $(stat -f '%i %m' "$list" "$ports"/images/*.png) ]]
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
check_all
rm "$list"
run_sync "$share" > output
grep -q 'Add gamelist.xml' output
[[ ! -e $list ]]
: > moves
run_sync --apply "$share" > output
[[ $(<moves) == gamelist.xml ]]
check_all
print 'PASS twelve real builds, screenshots, XML last, repeat, collision and existing install'

# Upgrade two pictures together. Only the original, unmodified one may advance.
tiny_image="/gameList/game[name='Tiny Dungeon']/image"
boom_image="/gameList/game[name='Boom Caves']/image"
custom=$(xpath "string($tiny_image)")
managed=$(xpath "string($boom_image)")
legacy="<screenshot>$managed</screenshot>"
sed "s|<image>$managed</image>|&$legacy|" "$list" > prior
cp -X prior "$list"
cp -X pocket-digger/screenshots/gameplay.png "$ports/$custom"
cp -X monster-garden/screenshots/gameplay.png "$tiny_shot"
cp -X pocket-digger/screenshots/gameplay.png "$boom_shot"
: > moves
mv "$ports/$managed" original
ln -s "$work/original" "$ports/$managed"
reject 'symlink' run_sync --apply
rm "$ports/$managed"
mv original "$ports/$managed"
run_sync > output
cmp prior "$list"
[[ ! -s moves && $(grep -c '^  Add images/' output) == 2 ]]
run_sync --apply > output
new_png=$(xpath "string($boom_image)")
[[ $(xpath "string($tiny_image)") == "$custom" && $new_png != "$managed" ]]
grep -Fq "$legacy" "$list"
cmp "$ports/$custom" pocket-digger/screenshots/gameplay.png
cmp "$ports/$managed" "originals/$boom_shot"
cmp "$ports/$new_png" "$boom_shot"
cmp prior "$ports"/gamelist.xml.*.bak
run_sync --apply > output
grep -q 'up to date' output
cp -X "originals/$tiny_shot" "$tiny_shot"
cp -X "originals/$boom_shot" "$boom_shot"
# A replacement after staging must still keep its display reference.
fault="replace-art:$new_png" reject 'Artwork changed' run_sync --apply boomcaves
[[ $(xpath "string($boom_image)") == "$new_png" && $(<"$ports/$new_png") == 'late edit' ]]
# A dangling link is unsafe. Once the old PNG is gone, repair just the reference.
rm "$ports/$new_png"
ln -s "$work/missing" "$ports/$new_png"
reject 'symlink' run_sync --apply boomcaves
rm "$ports/$new_png"
run_sync boomcaves > output
grep -q 'Update gamelist.xml' output
[[ $(xpath "string($boom_image)") == "$new_png" ]]
run_sync --apply boomcaves > output
[[ $(xpath "string($boom_image)") == "$managed" ]]
run_sync --apply boomcaves > output
grep -q 'up to date' output
mv "$ports" all-installed
mkdir "$ports"
print 'PASS original art upgraded, missing art repaired, custom art and legacy screenshot retained, symlinks refused'

# An external writer can create the first list during a transfer.
fault="create-list:$launcher" reject 'Target changed: gamelist.xml' run_sync --apply "$game"
[[ $(<"$list") == '<gameList source="frontend"/>' ]]
run_sync --apply "$game" > output
[[ $(xpath 'string(/gameList/@source)') == frontend ]]
for id in pocketdigger monstergarden boomcaves duckandcover; do
    run_sync --apply "$id" > output
    [[ $(grep -c '  Add .*\.sh$' output) == 1 ]]
done
[[ $(xpath 'count(/gameList/game)') == 5 && $(find "$ports/images" -type f | wc -l) -eq 5 ]]
# Add Sprout to the five original titles, then add each later title in release order.
sed -i '' 's|<name>Duck &amp; Cover</name>|&<favorite>true</favorite><playcount>17</playcount><screenshot>./my.png</screenshot>|' "$list"
cp -X "$duck_shot" "$ports/my.png"
mkdir -p "$pond"
print progress > "$pond/nest0.dat"
check_upgrade() {
    local dir=$1 title=$2 count=$3 additions=3
    if [[ $dir == siltwake ]]; then additions=4; fi
    local id=${dir//-/} node="/gameList/game[path='./$title']" f
    if [[ $dir == sunken-summit ]]; then id=$dir; fi
    shift 3
    cp -R "$ports" "before-$id"
    : > moves
    run_sync "$@" > output
    grep -Fq "Add $title" output
    [[ ! -s moves && $(grep -c '^  Add ' output) == $additions && $(grep -c '^  Update ' output) == 1 ]]
    grep -Fxq '  Update gamelist.xml' output
    diff -r "before-$id" "$ports"
    run_sync --apply "$@" > output
    [[ $(xpath 'count(/gameList/game)') == $count && $(xpath "count($node)") == 1 &&
       $(xpath "string($duck_node/favorite)") == true && $(xpath "string($duck_node/playcount)") == 17 &&
       $(xpath "string($duck_node/screenshot)") == ./my.png ]]
    cmp "$ports/$(xpath "string($node/image)")" "$dir/screenshots/gameplay.png"
    cmp "before-$id/gamelist.xml" "$ports/$(awk '/^  Backup /{print $2}' output)"
    for f in "before-$id"/**/*(.D); do
        [[ $f == "before-$id/gamelist.xml" ]] || cmp "$f" "$ports/${f#*/}"
    done
    : > moves
    run_sync --apply "$id" > output
    grep -q 'up to date' output
    [[ ! -s moves ]]
}
check_upgrade sprout-spout "$sprout_title" 6 sproutspout
beds=$ports/sproutspout/conf/love/sprout-spout/beds
mkdir -p "$beds"
print progress > "$beds/bed1.sav"
check_upgrade sunken-summit "$summit_title" 7 sunken-summit
check_upgrade crate-quay "$quay_title" 8 cratequay
# Older installs may have empty family fields. Fill them on the next full sync.
sed -i '' 's|<family>[^<]*</family>|<family/>|' "$list"
check_upgrade bellforge "$forge_title" 9 bellforge
check_upgrade quiver-deep "$quiver_title" 10 quiverdeep
check_upgrade cairn-key "$cairn_title" 11 cairnkey
check_upgrade siltwake Siltwake.sh 12
[[ $(xpath 'count(/gameList/game[family="Pixel Arcade (sync-knulli)"])') == $#titles ]]
run_sync --apply > output
grep -q 'up to date' output
[[ ! -s moves ]]
mv "$ports" selected
mkdir "$ports"
print 'PASS concurrent first list creation, successive upgrades from five to twelve games, saves, artwork, favorites, legacy screenshot and repeat'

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
fault=stop:siltwake reject "Add $launcher" run_sync --apply "$share"
[[ -d $ports/$game && -z $(find "$ports" -name '*.sh') ]]
: > moves
notice=pocketdigger/SDL3-LICENSE.txt
for f in siltwake/siltwake.aarch64 "$native" "$notice" "$archive" "$duck" "$sprout" "$summit" "$quay" "$forge" "$quiver" "$cairn"; do
    mv "$ports/$f" original
    reject 'Unrecognized install' run_sync --apply "$share"
    cp -X original "$ports/$f"
    print 'different' >> "$ports/$f"
    reject 'Unrecognized install' run_sync --apply "$share"
    [[ ! -s moves ]]
    mv original "$ports/$f"
done
run_sync "$share" > output
[[ $(grep -c '  Add .*\.sh$' output) == $#titles && ! -s moves ]]
run_sync --apply "$share" > output
[[ $(grep -c '\.sh$' moves) == $#titles && $(wc -l < moves) -eq 14 ]]
check_all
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
[[ $(<moves) == "$game"$'\nimages\n'"$launcher"$'\ngamelist.xml' ]]
[[ $(xpath 'count(/gameList/game)') == 1 && $(xpath 'string(/gameList/game/path)') == "./$launcher" ]]
png=$(xpath 'string(/gameList/game/image)')
cmp "$ports/$png" "$tiny_shot"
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

# A real previous launcher with both archives already present.
cp -X "$ports/$archive" "$ports/$old_tiny"
git -C "$repo" show "bbad89d:tiny-dungeon/packaging/portmaster/$launcher" > "$ports/$launcher"
apply_tiny > output
grep -q 'Update Tiny Dungeon.sh' output
[[ ${before%%$'\n'*} == $(stat -f '%i %m' "$ports/$archive") ]]
cp -X "$ports/$launcher" previous
print '# custom' >> "$ports/$launcher"
reject 'Unrecognized install' apply_tiny
mv previous "$ports/$launcher"
before=$(tiny_ids)
print -- '-- next build' >> tiny-dungeon/game/game.lua
reject 'Rebuild Tiny Dungeon' apply_tiny
print '# next build' >> "tiny-dungeon/packaging/portmaster/$launcher"
KNULLI_BUILD_PORTS="$work/$src" /bin/bash tiny-dungeon/packaging/portmaster/rebuild.sh >/dev/null
git -C "$repo" show "bbad89d:tiny-dungeon/packaging/portmaster/$launcher" > "$ports/$launcher"
before=$(tiny_ids)
# Interrupt while the second file is staged. Neither old file should change.
fault="stop-copy:$launcher" reject "Update $launcher" apply_tiny
[[ $before == $(tiny_ids) ]]
[[ -z $(find "$ports" -name '.sync-knulli.*') && -z $(find build/knulli -name '.sync.*') ]]
apply_tiny
cmp "$ports/$archive" "$src/$archive"
cmp "$ports/$launcher" "$src/$launcher"
[[ $(<"$ports/$game/conf/trail0.dat") == save && $(<"$ports/$game/log.txt") == log &&
   $(<"$ports/$game/runtime") == runtime && $(<"$ports/Other Game.sh") == other ]]
print 'PASS interruption, update and preservation'

# Refuse ambiguous lists before installing another port or modifying the share.
: > moves
for bad in '' '<gameList>' '<other/>' '<gameList>text</gameList>' '<gameList><game/></gameList>' \
    '<!DOCTYPE gameList [<!ENTITY x "test">]><gameList/>' \
    '<gameList><game><path xmlns="custom">Tiny Dungeon.sh</path></game></gameList>' \
    '<gameList><game><path>./Tiny<!-- split --> Dungeon.sh</path></game></gameList>' \
    '<gameList><game><path>./tiny dungeon.sh</path></game></gameList>' \
    '<gameList><game><path>./Tiny Dungeon.sh</path><path>other.sh</path></game></gameList>' \
    '<gameList><game><path>./Tiny Dungeon.sh</path><name>A</name><name>B</name></game></gameList>' \
    '<gameList><game><path>./Tiny Dungeon.sh</path><family>A</family><family>B</family></game></gameList>' \
    '<gameList><folder><path>Tiny Dungeon.sh</path></folder></gameList>' \
    '<gameList><game><path>./sub/../Tiny Dungeon.sh</path></game></gameList>' \
    '<gameList><game><path>Tiny Dungeon.sh</path></game><game><path>././Tiny&#32;Dungeon.sh</path></game></gameList>' \
    '<gameList><game><path>./Tiny Dungeon.sh</path></game><game><path>/userdata/roms/ports/Tiny Dungeon.sh</path></game></gameList>'; do
    print -r -- "$bad" > "$list"
    reject 'gamelist.xml' run_sync "$share" "$game"
    reject 'gamelist.xml' run_sync --apply "$share"
    [[ $(<"$list") == "$bad" && ! -s moves && ! -e $ports/pocketdigger ]]
done
rm "$list"
fallback=$share/system/configs/emulationstation/gamelists/ports
mkdir -p "$fallback"
print '<gameList/>' > "$fallback/gamelist.xml"
reject 'fallback' apply_tiny
rm "$fallback/gamelist.xml"
ln -s "$work/missing" "$list"
reject 'symlink' apply_tiny
rm "$list"
for f in "$ports/images" "$ports/$png" "${tiny_shot:h}" "$tiny_shot"; do
    mv "$f" original
    ln -s "$work/original" "$f"
    if [[ $f == "$ports/"* ]]; then reject 'image' apply_tiny; else reject 'Invalid screenshot' apply_tiny; fi
    rm "$f"
    mv original "$f"
done
print 'my own art' > "$ports/$png"
reject 'Conflicting artwork' apply_tiny
[[ $(<"$ports/$png") == 'my own art' && ! -s moves && ! -e $list ]]
rm "$ports/$png"
print 'PASS malformed XML, ambiguous paths, fallback, symlinks and image collisions'

# A previously played port may have local edits in any order. Keep unrelated
# entries, attributes and custom data verbatim, even when titles coincide.
cat > existing <<'XML'
<?xml version="1.0" encoding="UTF-8"?>
<?library keep?>
<gameList version="1">
  <!-- My games & favorites -->
  <folder><path>./extra</path><name>More</name></folder>
  <game><path>./extra/Tiny Dungeon.sh</path><name>Tiny Dungeon</name><desc>Fish &amp; Chips</desc></game>
  <game><path>./Pocket Digger.sh</path><favorite>true</favorite></game>
  <game id='7' custom="☀">
    <name>Keys &amp; Doors &lt;3</name><desc lang="en"/>
    <path>/userdata/roms/ports/Tiny Dungeon.sh</path>
    <favorite>true</favorite><playcount>17</playcount><lastplayed>20260501T122355</lastplayed><gametime>300</gametime>
    <image>./images/A &amp; B.png</image><thumbnail>./custom.png</thumbnail><rating>0.8</rating>
    <screenshot source='manual'><![CDATA[./images/A & B.png]]></screenshot>
    <genre><!-- choose later --></genre><extra xmlns="urn:custom">Café</extra>
    <custom key='a&#38;b'><note><![CDATA[<Hello & goodbye>]]></note></custom>
  </game>
</gameList>
XML
cp -X existing "$list"
print 'cover' > "$ports/images/A & B.png"
run_sync "$share" "$game" > output
grep -q 'Back up gamelist.xml' output
cmp existing "$list"
[[ ! -e $ports/$png && ! -s moves ]]
fault=corrupt:backup reject 'Target changed' apply_tiny
cmp existing "$list"
fault=change:backup reject 'Target changed' apply_tiny
grep -q 'frontend edit' "$list"
[[ ! -e $ports/$png && ! -s moves ]]
cp -X existing "$list"
fault=stop-backup reject 'Back up gamelist.xml' apply_tiny
cmp existing "$list"
cmp existing "$ports"/gamelist.xml.*.bak
cmp "$ports/$png" "$tiny_shot"
fault=damage-backup reject 'Cannot verify backup' apply_tiny
cmp existing "$list"
fault=edit-backup reject 'Target changed' apply_tiny
grep -q 'late edit' "$list"
cp -X "$list" latest
apply_tiny > output
cmp latest "$ports/$(awk '/^  Backup /{print $2}' output)"
[[ $(xpath 'count(/gameList/game)') == 3 && $(xpath "count(/gameList/game[path='./$launcher'])") == 1 &&
   $(xpath 'string(//game[@id="7"]/name)') == 'Keys & Doors <3' &&
   $(xpath 'count(//family)') == 1 && $(xpath 'string(//game[@id="7"]/family)') == 'Pixel Arcade (sync-knulli)' &&
   $(xpath 'string(//game[@id="7"]/image)') == './images/A & B.png' &&
   -n $(xpath 'string(//game[@id="7"]/desc[@lang="en"])') ]]
grep -v -e '<path>/userdata' -e '<desc lang=' existing | while IFS= read -r line; do
    grep -Fq "$line" "$list"
done
[[ $(<"$ports/images/A & B.png") == cover && $(<"$ports/$game/conf/trail0.dat") == save ]]
sed -i '' 's|<family>[^<]*</family>|<family>My games</family>|' "$list"
: > moves
apply_tiny > output
grep -q 'up to date' output
[[ $(xpath 'string(//game[@id="7"]/family)') == 'My games' ]]
[[ ! -s moves && -z $(find "$ports" -name '.sync-knulli.*') ]]
print 'PASS custom XML, stats, other ports, stale writes, backup interruption and retry'

print '<gameList/>' | /usr/bin/perl handheld/gamelist.pl "$launcher" 'images/A & B <1>.png' > escaped.xml
[[ $(xmllint --nonet --xpath 'string(/gameList/game/image)' escaped.xml) == './images/A & B <1>.png' ]]
print 'PASS XML escaping'

print '<gameList><game><path>./Duck &amp; Cover.sh</path></game><game><path>Duck &#38; Cover.sh</path></game></gameList>' > "$list"
reject 'Duplicate' duck_only --apply
[[ ! -s moves ]]
print 'PASS duplicate launcher paths with alternate XML escapes rejected'
