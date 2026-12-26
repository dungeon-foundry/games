#!/bin/zsh -f
# Finder owns the mount. Never mount, mirror, or run anything from the share.
set -eu -o pipefail
export PATH=/usr/bin:/bin:/usr/sbin:/sbin LC_ALL=C COPYFILE_DISABLE=1

fail() { print -ru2 -- "sync-knulli: $*"; exit 1; }
usage() { fail "Usage: ./sync-knulli.sh [--apply] /Volumes/share [pocketdigger|monstergarden|boomcaves|tinydungeon]"; }

mode=Preview
if [[ ${1-} == --apply ]]; then
    mode=Apply
    shift
fi
(( $# == 1 || $# == 2 )) || usage
share=${1%/}
[[ $share == /* && $share != *$'\n'* ]] || usage
root=${0:A:h}
src=$root/build/knulli/ports

# Only these paths are managed, even if a game has run in the build tree.
for dir in "$root/build" "$root/build/knulli" "$src"; do
    [[ ! -L $dir ]] || fail "Symlink in build: $dir"
done
typeset -A programs
launchers=()
missing=()
for title in 'Pocket Digger' 'Monster Garden' 'Boom Caves' 'Tiny Dungeon'; do
    game=${${title:l}// /}
    [[ $# == 1 || $2 == "$game" ]] || continue
    [[ ! -L $src/$game ]] || fail "Symlink in build: $game"
    launcher="$title.sh"
    launchers+=("$launcher")
    if [[ $game == tinydungeon ]]; then
        programs[$launcher]=$game/TinyDungeon-1.1.1-provisional.love
        required=("$programs[$launcher]" "$launcher")
    else
        programs[$launcher]=$game/$game.aarch64
        required=("$programs[$launcher]" "$game/SDL3-LICENSE.txt" "$launcher")
    fi
    for f in "${required[@]}"; do
        [[ ! -L $src/$f && -f $src/$f && -s $src/$f ]] || missing+=("$f")
    done
done
(( $#launchers )) || usage
(( ! $#missing )) || fail "Missing or invalid build in build/knulli/ports: ${(j:, :)missing}"

tiny=$root/tiny-dungeon
lua=("$tiny"/game/{actors,art}.lua "$tiny/packaging/love/conf.lua"
     "$tiny"/game/{game,ink}.lua "$tiny/packaging/love/main.lua"
     "$tiny"/game/{routes,save,sound,view}.lua)
names=("${lua[@]:t}")
valid_program() {
    local binary=$1 title=$2
    if [[ $binary == *.love ]]; then
        [[ $(unzip -Z1 "$binary") == "${(F)names}" ]] && unzip -tqq "$binary"
    else
        local description=$(file -b "$binary")
        [[ $description == 'ELF 64-bit LSB '*executable,' ARM aarch64,'*'interpreter /lib/ld-linux-aarch64.so.1'* &&
           $description != *'missing section headers'* ]] &&
            grep -aFq "$title" "$binary" && grep -aFq SDL_CreateWindow "$binary"
    fi
}

valid_launcher() {
    local script=$1 program=$2
    [[ $(head -n 1 "$script") == '#!/bin/bash' ]] &&
        grep -Fq 'cd -- "$(dirname "$0")/'"${program:h}"'"' "$script" &&
        grep -Fq '="$PWD/conf"' "$script" && /bin/bash -n "$script" || return 1
    if [[ $program == *.love ]]; then
        grep -Fq "${program:t}" "$script" && grep -Fxq 'exec $LOVE_RUN "$payload"' "$script"
    else
        grep -Fxq "exec ./${program:t}" "$script"
    fi
}

valid_notice() { grep -Fq 'Sam Lantinga' "$1"; }

check_exec() {
    local file=$1 phase=$2
    [[ $file == *.sh || $file == *.aarch64 ]] || return 0
    [[ -x $file && $(stat -f %Sp "$file") == *[xst]* ]] && return 0
    if [[ $phase == build ]]; then
        fail "Missing execute permission on $file. Rebuild the port using SYNC.md."
    fi
    fail "Missing execute permission on $phase file $file. Use a transfer that preserves executable bits. See SYNC.md."
}

for launcher in "${launchers[@]}"; do
    program=$programs[$launcher]
    valid_program "$src/$program" "${launcher:r}" || fail "Invalid build: $program"
    valid_launcher "$src/$launcher" "$program" || fail "Invalid build: $launcher"
    check_exec "$src/$launcher" build
    check_exec "$src/$program" build
    if [[ $program == *.love ]]; then
        rebuild="Rebuild Tiny Dungeon with ./tiny-dungeon/packaging/portmaster/build.sh"
        cmp -s "$tiny/packaging/portmaster/$launcher" "$src/$launcher" || fail "$rebuild"
        # Check both module boundaries and contents without extracting files.
        sizes=$(unzip -l "$src/$program" | awk '$4 ~ /\.lua$/ {print $1}')
        [[ $sizes == $(stat -f %z "${lua[@]}") ]] &&
            unzip -p "$src/$program" | cmp -s - <(cat "${lua[@]}") || fail "$rebuild"
    else
        cmp -s "$root/pocket-digger/SDL3-LICENSE.txt" "$src/${program:h}/SDL3-LICENSE.txt" ||
            fail "Invalid SDL notice for $program"
    fi
done

# Match the kernel's complete mount point, including spaces, before looking inside.
mounted=no
while IFS= read -r line; do
    remote=${line%% on /*}
    if [[ ${remote:l} =~ '^//([^/]+@)?knulli([.]local)?/share$' &&
          ${line% \(*} == "$remote on $share" && ${line##* \(} =~ '^smbfs[,)]' ]]; then
        mounted=yes
        break
    fi
done < <(/sbin/mount)
[[ $mounted == yes ]] || fail "Expected the mounted root of smb://KNULLI/share (smbfs): $share"
for dir in "$share" "$share/roms" "$share/roms/ports"; do
    [[ ! -L $dir && -d $dir ]] || fail "Missing or unsafe directory: $dir"
done
cd -P -- "$share/roms/ports"
[[ $PWD == "$share/roms/ports" ]] || fail "Unexpected mount path: $PWD"
device=$(stat -f %d "$share")
[[ $(stat -f %d .) == "$device" ]] || fail "Ports folder is on a different volume"

# Identical bytes can still have lost execute permission on the share.
payloads=()
scripts=()
plan() {
    local f=$1 validate=$2
    [[ ! -L $f ]] || fail "Refusing symlink: $f"
    if [[ -e $f ]]; then
        [[ -f $f ]] || fail "Unexpected target: $f"
        if cmp -s "$src/$f" "$f"; then
            check_exec "$f" installed
            return
        else
            (( $? == 1 )) || fail "Cannot compare $f"
        fi
        "$validate" "$f" "${3-}" || fail "Unrecognized install: $f"
    fi
    if [[ $f == *.sh ]]; then scripts+=("$f"); else payloads+=("$f"); fi
}

typeset -A folder_program
for launcher in "${launchers[@]}"; do
    program=$programs[$launcher]
    game=${program:h}
    folder_program[$game]=$program
    [[ ! -L $game && ! -L $launcher ]] || fail "Symlink at $game or $launcher"
    if [[ -e $game || -e $launcher ]]; then
        [[ -d $game && $(stat -f %d "$game") == "$device" &&
           ! -L $program && -f $program ]] ||
            fail "Unrecognized install: $game and $launcher"
    fi
    before=$#payloads
    plan "$program" valid_program "${launcher:r}"
    if [[ $program == *.aarch64 ]]; then plan "$game/SDL3-LICENSE.txt" valid_notice; fi
    # An interrupted first install can need just the launcher. Never repair unknown data.
    if [[ -d $game && ! -e $launcher && $#payloads != $before ]]; then
        fail "Unrecognized install: $game has no launcher and does not match the build"
    fi
    plan "$launcher" valid_launcher "$program"
done

print -r -- "$mode $PWD"
changes=("${payloads[@]}" "${scripts[@]}")
if (( ! $#changes )); then
    print 'Already up to date.'
    exit 0
fi
for f in "${changes[@]}"; do
    if [[ -e $f ]]; then print -r -- "  Update $f"; else print -r -- "  Add $f"; fi
done
[[ $mode == Apply ]] || exit 0

# Finish and verify every transfer before replacing any installed file.
stage=$(mktemp -d .sync-knulli.XXXXXX)
trap 'rm -rf -- "$stage"' EXIT
trap 'exit 1' HUP INT TERM
typeset -aU moves  # Move each new game folder once, existing files individually.
for f in "${changes[@]}"; do
    mkdir -p "$stage/${f:h}"
    cp -X "$src/$f" "$stage/$f"
    cmp "$src/$f" "$stage/$f"
    check_exec "$stage/$f" staged
    if [[ -d ${f:h} ]]; then moves+=("$f"); else moves+=("${f:h}"); fi
done
for f in "${moves[@]}"; do
    [[ ! -L ${f:h} && ! -L $f && ! -d $f ]] || fail "Target changed: $f"
    mv -fh "$stage/$f" "$f"
    check_exec "${folder_program[$f]-$f}" installed
done
print "Installed $#changes file(s)."
