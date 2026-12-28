#!/bin/zsh -f
# Let macOS handle authentication. Never mirror or run anything from the share.
set -eu -o pipefail
build_path=$PATH
export PATH=/usr/bin:/bin:/usr/sbin:/sbin LC_ALL=C COPYFILE_DISABLE=1

fail() { print -ru2 -- "sync-knulli: $*"; exit 1; }
digest() { shasum -a 256 | cut -d ' ' -f 1; }
usage='Usage: ./sync-knulli.sh [--apply] [/Volumes/share] [pocketdigger|monstergarden|boomcaves|tinydungeon|duckandcover|sproutspout|sunken-summit|cratequay|bellforge|quiverdeep|cairnkey|siltwake]'
if [[ $# == 1 && ( $1 == -h || $1 == --help ) ]]; then
    print -r -- "$usage"
    print 'Build locally and preview changes. Use --apply to write to the share.'
    exit 0
fi

mode=Preview
if [[ ${1-} == --apply ]]; then
    mode=Apply
    shift
fi
share=
if [[ ${1-} == /* ]]; then
    share=${1%/}
    [[ -n $share && $share != *$'\n'* ]] || fail "$usage"
    shift
fi
(( $# <= 1 )) || fail "$usage"
root=${0:A:h}
ports=$root/build/knulli/ports

# Only these paths are managed, even if a game has run in the build tree.
for dir in "$root/build" "$root/build/knulli" "$ports"; do
    [[ ! -L $dir ]] || fail "Symlink in build: $dir"
done
typeset -A programs folders
launchers=()
required=()
need_native=0
for title in 'Pocket Digger' 'Monster Garden' 'Boom Caves' 'Tiny Dungeon' 'Duck & Cover' 'Sprout Spout' 'Sunken Summit' 'Crate Quay' 'Bellforge' 'Quiver Deep' 'Cairn Key' Siltwake; do
    stem=${${title:l}//&/and}
    game=${stem// /}
    if [[ $title == "Sunken Summit" ]]; then game=sunken-summit; fi
    [[ $# == 0 || $1 == "$game" ]] || continue
    [[ ! -L $ports/$game ]] || fail "Symlink in build: $game"
    launcher="$title.sh"
    launchers+=("$launcher")
    folders[$launcher]=${stem// /-}
    if [[ $game == tinydungeon ]]; then
        programs[$launcher]=$game/TinyDungeon-1.2.0-provisional.love
    elif [[ $game == duckandcover ]]; then
        programs[$launcher]=$game/DuckAndCover-1.0.2.love
    elif [[ $game == sproutspout ]]; then
        programs[$launcher]=$game/SproutSpout-1.0.2.love
    elif [[ $game == quiverdeep || $game == cairnkey ]]; then
        godot=$root/handheld/godot
        folder=$folders[$launcher]
        for entry in "$root/$folder" "$root/handheld" "$godot" "$godot"/{build.sh,pack.pl,launcher.sh,render.sh}; do
            [[ ! -L $entry ]] || fail "Symlink in builder: $entry"
        done
        hash=$(/usr/bin/perl "$godot/pack.pl" "$folder" | digest) || fail "Cannot pack $title"
        programs[$launcher]=$game/${title// /}-$hash.pck
    elif [[ $game == bellforge ]]; then
        programs[$launcher]=$game/Bellforge-0.2.0.love
    elif [[ $game == cratequay ]]; then
        programs[$launcher]=$game/CrateQuay-0.1.2.love
    elif [[ $game == sunken-summit ]]; then
        programs[$launcher]=$game/SunkenSummit-1.0.0.love
    else
        need_native=1
        programs[$launcher]=$game/$game.aarch64
        required+=("$game/SDL3-LICENSE.txt")
    fi
    required+=("$programs[$launcher]" "$launcher")
done
(( $#launchers )) || fail "$usage"

# An empty output directory makes a successful but incomplete build detectable.
mkdir -p "$root/build/knulli"
src=$(mktemp -d "$root/build/knulli/.sync.XXXXXX")
cleanup=("$src")
trap 'rm -rf -- "${cleanup[@]}"' EXIT
trap 'exit 1' HUP INT TERM

# Build current sources before even looking for the share. Keep the caller's
# linker search path local to the native build.
build() {
    local script=$1 entry=$root part log
    shift
    for part in ${(s:/:)script}; do
        entry=$entry/$part
        [[ ! -L $entry ]] || fail "Symlink in builder: $entry"
    done
    [[ -f $entry && -s $entry ]] || fail "Missing or empty builder: $script"
    log=$(KNULLI_BUILD_PORTS="$src" /bin/bash "$entry" "$@") || {
        print -ru2 -- "$log"
        fail "Build failed: $script"
    }
}
titles=${(j:, :)${launchers[@]:r}}
print -r -- "Building $titles..."
if (( need_native )); then
    PATH=$PATH:$build_path build handheld/native/build.sh "$@"
fi
for launcher in "${launchers[@]}"; do
    if [[ $programs[$launcher] != *.aarch64 ]]; then
        build "$folders[$launcher]/packaging/portmaster/build.sh"
    fi
done

missing=()
for f in "${required[@]}"; do
    [[ ! -L $src/${f:h} ]] || fail "Symlink in build: ${f:h}"
    [[ ! -L $src/$f && -f $src/$f && -s $src/$f ]] || missing+=("$f")
    [[ ! -L $ports/$f && ( ! -e $ports/$f || -f $ports/$f ) ]] || fail "Unsafe local output: $ports/$f"
done
(( ! $#missing )) || fail "Missing or invalid build output: ${(j:, :)missing}"

arm64_executable() {
    local description
    description=$(file -b "$1") || return 1
    [[ $description == 'ELF 64-bit LSB '*executable,' ARM aarch64,'*'interpreter /lib/ld-linux-aarch64.so.1'* &&
       $description != *'missing section headers'* ]]
}

typeset -A love_names
valid_program() {
    local binary=$1 title=$2
    if [[ $binary == *.pck ]]; then
        [[ ${binary:t} == "${title// /}-$(digest < "$binary").pck" ]]
    elif [[ $binary == *.love ]]; then
        local expected=$love_names[$title.sh]
        [[ $(unzip -Z1 "$binary") == "$expected" ]] && unzip -tqq "$binary"
    else
        arm64_executable "$binary" &&
            grep -aFq "$title" "$binary" && grep -aFq SDL_CreateWindow "$binary"
    fi
}

valid_launcher() {
    local script=$1 program=$2
    if [[ $program == *.pck ]]; then
        local hash=${${program:t:r}##*-} title=${script:t:r}
        # Installed releases only. Normalize the verified pack hash, nothing else.
        if [[ $script == ${script:t} ]]; then
            case "$title:$(sed "s/^hash=$hash$/hash=@sha256@/" "$script" | digest)" in
                'Cairn Key:21a23d3a8fb8f5d44af014ef978a2d77bd71214aa94db2badba67917a7f4ce0e'|\
                'Quiver Deep:30c6efbcd4f064a5287b4969e9107c8612944d4b9f635e4a31bca70660e8e151'|\
                'Quiver Deep:488be8c4a359e6ea9dbf8eeccc3c60bd9fb0415c0292bd108bb8b2dc58ebe096') return 0 ;;
            esac
        fi
        /bin/bash "$godot/render.sh" "$title" "$hash" |
            cmp -s - "$script" && /bin/bash -n "$script"
        return
    fi
    # plan already matched identical files. Only known older cartridge names
    # may differ in installed scripts, plus Tiny Dungeon's first SDL mapping.
    if [[ $script == ${script:t} ]]; then
        [[ $script == 'Tiny Dungeon.sh' &&
           $original[$script] == f52766297a42b707a71d58e325c484d32ab1879fb5d0bcf3883b872ea168326f ]] && return 0
        [[ $program == *.love && $program != $programs[$script] ]] &&
            sed 's|^payload=.*|payload="$PWD/'"${program:t}"'"|' "$src/$script" | cmp -s - "$script"
        return
    fi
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
    [[ $file == *.sh || $file == *.aarch64 || ${file:t} == gptokeyb ]] || return 0
    [[ -x $file && $(stat -f %Sp "$file") == *[xst]* ]] && return 0
    if [[ $phase == build ]]; then
        fail "Missing execute permission on $file. Rebuild the port using SYNC.md."
    fi
    fail "Missing execute permission on $phase file $file. Use a transfer that preserves executable bits. See SYNC.md."
}

typeset -A artwork godot_art
metadata=()
for launcher in "${launchers[@]}"; do
    program=$programs[$launcher]
    dir=$root/$folders[$launcher]
    if [[ $program == *.love ]]; then
        if [[ $launcher == 'Tiny Dungeon.sh' ]]; then
            lua=("$dir"/game/{actors,art}.lua "$dir/packaging/love/conf.lua"
                 "$dir"/game/{game,ink}.lua "$dir/packaging/love/main.lua"
                 "$dir"/game/{routes,save,sound,view}.lua)
        elif [[ $launcher == 'Sprout Spout.sh' ]]; then
            lua=("$dir"/game/{beds,board,conf,friends,game,gardens,hose,input,main,menu,pixel,save,scenery,sound,ui,view}.lua)
        elif [[ $launcher == 'Bellforge.sh' ]]; then
            lua=("$dir"/game/{actors,combat,conf,game,input,main,pixel,rooms,save,scenery,sound,view}.lua)
        elif [[ $launcher == 'Crate Quay.sh' ]]; then
            lua=("$dir"/game/{board,conf,game,input,main,pixel,rooms,save,view}.lua)
        elif [[ $launcher == 'Sunken Summit.sh' ]]; then
            lua=("$dir"/game/{app,art,conf,draw,hunter,ink,input,main,menu,peak,ruins,save,scenery,sound}.lua)
        else
            lua=("$dir"/game/{app,art,brain,conf,draw,game,icons,ink,input,main,menu,save,sound,worlds}.lua)
        fi
        # The installed copy must carry the same module names as this build.
        names=("${lua[@]:t}")
        love_names[$launcher]="${(F)names}"
    fi
    valid_program "$src/$program" "${launcher:r}" || fail "Invalid build: $program"
    valid_launcher "$src/$launcher" "$program" || fail "Invalid build: $launcher"
    check_exec "$src/$launcher" build
    check_exec "$src/$program" build
    if [[ $program == *.love ]]; then
        rebuild="Rebuild ${launcher:r} with /bin/bash $folders[$launcher]/packaging/portmaster/build.sh"
        cmp -s "$dir/packaging/portmaster/$launcher" "$src/$launcher" || fail "$rebuild"
        # Check both module boundaries and contents without extracting files.
        sizes=$(unzip -l "$src/$program" | awk '$4 ~ /\.lua$/ {print $1}')
        [[ $sizes == $(stat -f %z "${lua[@]}") ]] &&
            unzip -p "$src/$program" | cmp -s - <(cat "${lua[@]}") || fail "$rebuild"
    elif [[ $program == *.aarch64 ]]; then
        cmp -s "$dir/SDL3-LICENSE.txt" "$src/${program:h}/SDL3-LICENSE.txt" ||
            fail "Invalid SDL notice for $program"
    fi

    shot=$dir/screenshots/gameplay.png
    # file(1) recognizes a truncated header. Require the empty IEND chunk and its CRC.
    [[ ! -L $dir && ! -L ${shot:h} && ! -L $shot && -f $shot &&
       $(file -b "$shot") == 'PNG image data, 640 x 480,'* &&
       $(tail -c 12 "$shot") == $'\0\0\0\0IEND\xae\x42\x60\x82' ]] || fail "Invalid screenshot: $shot"
    hash=$(digest < "$shot")
    png=images/${program:h}-gameplay-${hash[1,16]}.png
    artwork[$png]=$shot
    metadata+=("$launcher" "$png")
    if [[ $program == *.pck ]]; then godot_art[$launcher]=$png; fi
done
[[ ! -L $root/handheld && ! -L $root/handheld/gamelist.pl && -f $root/handheld/gamelist.pl ]] ||
    fail 'Missing or unsafe gamelist helper'

# Refresh only managed local files. Sync reads the verified private copies.
for f in "${required[@]}"; do
    mkdir -p "$ports/${f:h}"
    install -C -m "$(stat -f %Lp "$src/$f")" "$src/$f" "$ports/$f"
done

# Match the server, share and filesystem before touching any mount point.
url=smb://knulli/share
find_share() {
    local table line remote point
    table=$(/sbin/mount 2>/dev/null) || fail 'Cannot read mounted volumes'
    mounted=
    while IFS= read -r line; do
        remote=${line%% on /*}
        [[ ${line##* \(} =~ '^smbfs[,)]' ]] || continue
        [[ ${remote:l} =~ '^//([^/@]+@)?knulli/share$' ||
           ( -n $share && ${remote:l} =~ '^//([^/@]+@)?knulli[.]local/share$' ) ]] || continue
        point=${line% \(*}
        point=${point#"$remote on "}
        [[ $point == /* && ( -z $share || $point == "$share" ) ]] || continue
        [[ -z $mounted ]] || fail "Multiple mounts of $url. Specify the mounted path."
        mounted=$point
    done <<< "$table"
}
find_share
if [[ -z $mounted && -z $share ]]; then
    /usr/bin/osascript -e "mount volume \"$url\"" >/dev/null 2>&1 ||
        fail "Connection to $url canceled or unavailable."
    find_share
fi
[[ -n $mounted ]] || fail "Expected the mounted root of $url (smbfs)."
share=$mounted
for dir in "$share" "$share/roms" "$share/roms/ports"; do
    [[ ! -L $dir && -d $dir ]] || fail "Missing or unsafe directory: $dir"
done
cd -P -- "$share/roms/ports"
[[ $PWD == "$share/roms/ports" ]] || fail "Unexpected mount path: $PWD"
device=$(stat -f %d "$share")
[[ $(stat -f %d .) == "$device" ]] || fail "Ports folder is on a different volume"

# Both Godot games invoke these two files directly. Never run a PortMaster installer.
pm=$share/system/.local/share/PortMaster
cache=$HOME/Library/Caches/knulli-sync
runtimes=()
typeset -A pins urls
pins[gptokeyb]=38b4787b8870c5ff38f3d46c804cf239cf6a5a0717cc521d013700ce3eeb7d1d
pins[frt_4.1.3.squashfs]=3f827fe66741b9cee45dd4808a9d4303ca1ced3a8820084754d99b653455d07b
urls[gptokeyb]=https://raw.githubusercontent.com/PortsMaster/PortMaster-GUI/ab303d33da28a2a3d32882e20fc3bef882bbb9eb/PortMaster/gptokeyb
urls[frt_4.1.3.squashfs]=https://github.com/PortsMaster/PortMaster-New/releases/download/2024-02-11_0846/frt_4.1.3.squashfs

# Check each parent before descending, including on the final write.
runtime_dirs() {
    local action=$1 base=$2 dir=$2 part
    [[ $base == /* && ! -L $base && -d $base ]] || return 1
    shift 2
    for part in "$@"; do
        dir=$dir/$part
        [[ ! -L $dir ]] || return 1
        if [[ ! -e $dir ]]; then
            [[ $action == create ]] || return 0
            mkdir "$dir" || return 1
        fi
        [[ -d $dir && ( $base != "$share" || $(stat -f %d "$dir") == "$device" ) ]] || return 1
    done
}

pinned() {
    [[ ! -L $1 && -f $1 && $(digest < "$1") == "$pins[$2]" ]]
}

cache_runtime() {
    local name=$1 dest=$cache/$1 tmp
    [[ ! -L $dest ]] || return 1
    if [[ -e $dest ]]; then
        pinned "$dest" "$name"
        return
    fi
    tmp=$(mktemp "$cache/.download.XXXXXX") || return 1
    cleanup+=("$tmp")
    print -r -- "Downloading $name for $godot_titles"
    curl -qfsSL --proto '=https' --max-time 120 --max-filesize 24000000 "$urls[$name]" -o "$tmp" &&
        pinned "$tmp" "$name" && mv -nh "$tmp" "$dest" && pinned "$dest" "$name"
}

inspect_godot() {
    local f target
    runtime_dirs check "$share" system .local share PortMaster libs || return 1
    for f in gptokeyb libs/frt_4.1.3.squashfs; do
        target=$pm/$f
        [[ ! -L $target ]] || return 1
        if [[ ! -e $target ]]; then
            [[ $1 == plan ]] || return 1
            runtimes+=("$f")
        elif [[ $f == gptokeyb ]]; then
            # Keep compatible PortMaster releases even when their hashes differ.
            [[ -f $target && -x $target ]] && arm64_executable "$target" &&
                grep -aFq /dev/uinput "$target" || return 1
        else
            pinned "$target" "${f:t}" || return 1
        fi
    done
}

plan_godot() {
    local f
    inspect_godot plan || return 1
    if [[ $mode == Apply && $#runtimes != 0 ]]; then
        runtime_dirs create "$HOME" Library Caches knulli-sync || return 1
        for f in "${runtimes[@]}"; do
            cache_runtime "${f:t}" || return 1
        done
    fi
}
godot_titles=${(j:, :)${(Ok)godot_art:r}}
if (( $#godot_art )) && ! plan_godot; then
    reason='Each Godot game requires PortMaster gptokeyb and verified FRT 4.1.3. Check the share, cache and connection. See ANBERNIC.md.'
    (( $#launchers > 1 )) || fail "$reason"
    print -ru2 -- "Skipping $godot_titles. $reason"
    runtimes=()
    for launcher png in "${(@kv)godot_art}"; do
        launchers=("${(@)launchers:#$launcher}")
        metadata=("${(@)metadata:#$launcher}")
        metadata=("${(@)metadata:#$png}")
        unset "artwork[$png]"
    done
    godot_art=()
    titles=${(j:, :)${launchers[@]:r}}
fi

# Identical bytes can still have lost execute permission on the share.
payloads=()
scripts=()
typeset -A original
version() {
    [[ ! -L $1 ]] || fail "Refusing symlink: $1"
    if [[ ! -e $1 ]]; then print missing; return; fi
    [[ -f $1 ]] || fail "Unexpected target: $1"
    digest < "$1"
}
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
        original[$f]=$(version "$f")
        "$validate" "$f" "${3-}" || fail "Unrecognized install: $f"
    fi
    if [[ $f == *.sh ]]; then scripts+=("$f"); else payloads+=("$f"); fi
}

# The previous sync also installed the 1.0.0 launcher under the old name.
legacy='Butter Peak.sh'
summit='Sunken Summit.sh'
saved_launcher=$summit.sync-knulli.bak
released=fc5c0f71697c3d4de2de2317755bb5e853fa6cc0eebe0862ab40ce3ffa869fad
# The original 1.0.0 cartridge predates the movement update under the same filename.
released_cart=d8f6dea093c457015bfbbb3099b55aa6506137de66f70255b48eb9e1f161eb93
ice_cart=f3d2b63ea3ffe48671ba8700e069d5ce744838852baa2b4f903c2d224b492e86
stock_summit() {
    case $1 in
        "$released"|\
        ea8af764d50cc75fc630d1da3e144b298dab7f26c35c32e248aaeebdae113456|\
        ade828561449f7bf7fb57a70c6028e0e484c48672dc9a169e392155968bafa45|\
        523ca2d8fabb5e01b143fd1b04b6ad717481377eafb303b91c6b3378b24a5d00|\
        03279a052a553dcf8790e985d5162bca349fa3fba509c2f2541253948b752e69) return 0 ;;
        *) return 1 ;;
    esac
}

typeset -A folder_program
for launcher in "${launchers[@]}"; do
    program=$programs[$launcher]
    game=${program:h}
    folder_program[$game]=$program
    [[ ! -L $game && ! -L $launcher ]] || fail "Symlink at $game or $launcher"
    installed=$program
    # An upgrade installs the new archive before switching launchers.
    # Recognize the old pair even on retry, and leave the old archive intact.
    if [[ $program == *.pck && -f $launcher ]]; then
        hash=$(sed -n 's/^hash=\([a-f0-9]\{64\}\)$/\1/p' "$launcher")
        [[ ${#hash} == 64 ]] || fail "Unrecognized install: $launcher"
        installed=${program%-*}-$hash.pck
    elif [[ $game == duckandcover && -f $launcher ]]; then
        for old in DuckAndCover-1.0.0.love DuckAndCover-1.0.1.love; do
            if grep -Fxq 'payload="$PWD/'"$old"'"' "$launcher"; then
                installed=$game/$old
                break
            fi
        done
    elif [[ $game == sproutspout && -f $launcher ]]; then
        for old in SproutSpout-1.0.0.love SproutSpout-1.0.1.love; do
            if grep -Fxq 'payload="$PWD/'"$old"'"' "$launcher"; then
                installed=$game/$old
                break
            fi
        done
    elif [[ $game == bellforge && -f $launcher ]] &&
         grep -Fxq 'payload="$PWD/Bellforge-0.1.0.love"' "$launcher"; then
        installed=$game/Bellforge-0.1.0.love
    elif [[ $game == cratequay && -f $launcher ]]; then
        for old in CrateQuay-0.1.0.love CrateQuay-0.1.1.love; do
            if grep -Fxq 'payload="$PWD/'"$old"'"' "$launcher"; then
                installed=$game/$old
                break
            fi
        done
    elif [[ $game == tinydungeon && -f $launcher ]] &&
         grep -Fxq 'payload="$PWD/TinyDungeon-1.1.1-provisional.love"' "$launcher"; then
        installed=$game/TinyDungeon-1.1.1-provisional.love
    fi
    if [[ -e $game || -e $launcher ]]; then
        [[ -d $game && $(stat -f %d "$game") == "$device" &&
           ! -L $installed && -f $installed ]] ||
            fail "Unrecognized install: $game and $launcher"
        if [[ $installed != $program ]]; then
            valid_program "$installed" "${launcher:r}" || fail "Unrecognized install: $installed"
        fi
    fi
    before=$#payloads
    plan "$program" valid_program "${launcher:r}"
    if [[ $program == *.aarch64 ]]; then plan "$game/SDL3-LICENSE.txt" valid_notice; fi
    if [[ $launcher == "$summit" ]]; then
        for candidate in *.[sS][hH](N); do
            if [[ ${candidate:l} == ${legacy:l} || ${candidate:l} == ${summit:l} ]]; then
                [[ $candidate == "$legacy" || $candidate == "$summit" ]] ||
                    fail "Ambiguous launcher: $candidate"
                [[ ! -L $candidate && -f $candidate && $(stat -f %l "$candidate") == 1 ]] ||
                    fail "Unsafe launcher: $candidate"
            fi
        done
        if [[ -e $legacy || -L $legacy ]]; then
            [[ ! -e $launcher ]] || fail "Two launchers for Sunken Summit. See SYNC.md."
            [[ ! -e $saved_launcher && ! -L $saved_launcher ]] || fail "Backup already exists: $saved_launcher"
            original[$legacy]=$(version "$legacy")
            stock_summit "$original[$legacy]" || fail "Unrecognized install: $legacy"
            [[ $original[$legacy] != "$released" || -d $game ]] || fail "Missing install: $game"
        elif [[ ! -e $launcher && -d $game && ( -e $saved_launcher || -L $saved_launcher ) ]]; then
            # Retry between retiring the old launcher and installing the new one.
            stock_summit "$(version "$saved_launcher")" || fail "Unrecognized backup: $saved_launcher"
        fi
        # A similar-looking custom script is not evidence for a path migration.
        plan "$launcher" false
        if [[ -e $legacy || -e $launcher || ( -d $game && -e $saved_launcher ) ]]; then
            metadata=(--migrate-summit "${metadata[@]}")
        fi
    else
        plan "$launcher" valid_launcher "$installed"
    fi
    # The previous sync installed the exact 1.0.0 cartridge before switching launchers.
    if [[ -d $game && ! -e $launcher && $#payloads != $before ]]; then
        [[ $launcher == "$summit" && ( ${original[$program]-} == "$released_cart" ||
                                      ${original[$program]-} == "$ice_cart" ) ]] ||
            fail "Unrecognized install: $game has no launcher and does not match the build"
    fi
done

# Use immutable image names. Updating a screenshot never overwrites existing art.
[[ ! -L images && ( ! -e images || ( -d images && $(stat -f %d images) == "$device" ) ) ]] ||
    fail 'Missing or unsafe images directory'
for png in "${(@ok)artwork}"; do
    [[ ! -L $png ]] || fail "Refusing symlink: $png"
    if [[ -e $png ]]; then
        [[ -f $png ]] && cmp -s "$artwork[$png]" "$png" || fail "Conflicting artwork: $png"
    else
        payloads+=("$png")
    fi
done

xml=gamelist.xml
original[$xml]=$(version "$xml")
if [[ $original[$xml] == missing ]]; then
    # A new local list would shadow EmulationStation's per-system fallback.
    dir=$share
    for component in system configs emulationstation gamelists ports gamelist.xml; do
        dir=$dir/$component
        [[ ! -L $dir ]] || fail "Unsafe fallback path: $dir"
        [[ -e $dir ]] || break
        [[ -d $dir && $component != gamelist.xml ]] || fail "Check fallback gamelist before syncing: $dir"
    done
fi
render_list() {
    if [[ $original[$xml] == missing ]]; then
        print -rl -- '<?xml version="1.0" encoding="UTF-8"?>' '<gameList>' '</gameList>'
    else
        cat "$1"
    fi | /usr/bin/perl "$root/handheld/gamelist.pl" "${metadata[@]}"
}
planned=$(render_list "$xml" | digest) || fail "Cannot merge $xml. See SYNC.md."

print -r -- "$mode $PWD"
files=("${payloads[@]}" "${scripts[@]}")
changes=("${files[@]}")
if [[ -n ${original[$legacy]-} ]]; then print "  Back up previous Sunken Summit launcher"; fi
if [[ $planned != "$original[$xml]" ]]; then
    changes+=("$xml")
    print -r -- "  Ports metadata for $titles"
    if [[ $original[$xml] != missing ]]; then print "  Back up $xml before replacement"; fi
fi
for f in "${runtimes[@]}"; do
    print -r -- "  Add $pm/$f"
done
if (( ! $#changes && ! $#runtimes )); then
    print 'Already up to date.'
    exit 0
fi
for f in "${changes[@]}"; do
    if [[ -e $f ]]; then print -r -- "  Update $f"; else print -r -- "  Add $f"; fi
done
[[ $mode == Apply ]] || exit 0

check_target() {
    local f=$1
    [[ ! -L ${f:h} && -d ${f:h} && $(version "$f") == "${original[$f]-missing}" ]] ||
        fail "Target changed: $f. Preview again."
}

# Finish and verify every transfer before replacing any installed file.
stage=$(mktemp -d .sync-knulli.XXXXXX)
cleanup+=("$stage")
typeset -aU moves  # Move each new game folder once, existing files individually.
for f in "${files[@]}"; do
    if [[ -d ${f:h} ]]; then moves+=("$f"); else moves+=("${f:h}"); fi
    source_file=${artwork[$f]-$src/$f}
    mkdir -p "$stage/${f:h}"
    cp -X "$source_file" "$stage/$f"
    cmp "$source_file" "$stage/$f"
    if [[ $f == images/* ]]; then
        hash=$(digest < "$stage/$f")
        [[ $f == *-${hash[1,16]}.png ]] || fail "Screenshot changed: $source_file"
    fi
    check_exec "$stage/$f" staged
done

# Render from the verified backup and publish the list only after its files.
if [[ $planned != "$original[$xml]" ]]; then
    check_target "$xml"
    if [[ $original[$xml] != missing ]]; then
        cp -X "$xml" "$stage/backup"
        [[ $(digest < "$stage/backup") == "$original[$xml]" ]] || fail "Target changed: $xml"
    fi
    render_list "$stage/backup" > "$stage/$xml"
    [[ $(digest < "$stage/$xml") == "$planned" ]] || fail "Staged $xml differs from preview"
    xmllint --nonet --noout "$stage/$xml"
    check_target "$xml"
    moves+=("$xml")
fi

# Stage both prerequisites before publishing either. A retry can fill a partial pair.
for f in "${runtimes[@]}"; do
    name=${f:t}
    perm=644
    if [[ $f == gptokeyb ]]; then perm=755; fi
    install -m "$perm" "$cache/$name" "$stage/$name"
    pinned "$stage/$name" "$name" || fail "Invalid staged runtime: $name"
    check_exec "$stage/$name" staged
done
for f in "${runtimes[@]}"; do
    name=${f:t}
    runtime_dirs create "$share" system .local share PortMaster libs || fail 'Unsafe PortMaster directory'
    [[ ! -L $pm/$f && ! -e $pm/$f ]] || fail "Target appeared: $pm/$f"
    mv -nh "$stage/$name" "$pm/$f"
    [[ ! -e $stage/$name ]] && pinned "$pm/$f" "$name" || fail "Cannot verify $pm/$f"
    check_exec "$pm/$f" installed
done
# A retained dependency can disappear while the other one is being staged.
if (( $#godot_art )); then
    inspect_godot verify || fail "$godot_titles dependencies changed. Preview again."
fi

for f in "${moves[@]}"; do
    check_target "$f"
    if [[ $f == "$summit" && -n ${original[$legacy]-} ]]; then
        # Keep the original outside staging so even an interrupted move is recoverable.
        check_target "$xml"
        check_target "$legacy"
        [[ $(stat -f %l "$legacy") == 1 ]] || fail "Unsafe launcher: $legacy"
        check_target "$saved_launcher"
        mv -nh "$legacy" "$saved_launcher"
        [[ ! -e $legacy && ! -L $legacy && $(version "$saved_launcher") == "$original[$legacy]" ]] ||
            fail "Cannot verify backup: $saved_launcher"
        print -r -- "  Backup $saved_launcher"
        check_target "$f"
    fi
    if [[ $f == "$xml" && $original[$xml] != missing ]]; then
        backup=$xml.sync-knulli-${stage##*.}.bak
        [[ ! -e $backup && ! -L $backup ]] || fail "Backup already exists: $backup"
        mv -nh "$stage/backup" "$backup"
        [[ ! -e $stage/backup && $(version "$backup") == "$original[$xml]" ]] ||
            fail "Cannot verify backup: $backup"
        print -r -- "  Backup $backup"
        # An old image may have been replaced while the new files were moving.
        render_list "$backup" | cmp -s - "$stage/$xml" || fail 'Artwork changed. Preview again.'
        check_target "$xml"
    fi
    if [[ $f == "$summit" || ( $f == "$xml" && -n ${programs[$summit]-} ) ]]; then
        [[ ! -L $legacy && ! -e $legacy ]] || fail "Previous launcher appeared. Preview again."
        if [[ $f == "$xml" ]]; then
            [[ ! -L $summit && -f $summit ]] && cmp -s "$src/$summit" "$summit" ||
                fail "Target changed: $summit. Preview again."
        fi
    fi
    if [[ ${original[$f]-missing} == missing ]]; then
        mv -nh "$stage/$f" "$f"
        [[ ! -e $stage/$f ]] || fail "Target appeared: $f"
    else
        mv -fh "$stage/$f" "$f"
    fi
    check_exec "${folder_program[$f]-$f}" installed
done
print "Installed $(( $#changes + $#runtimes )) file(s)."
