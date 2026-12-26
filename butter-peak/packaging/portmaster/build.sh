#!/bin/bash
# A standalone build stays under butter-peak/. The shared builder can supply
# an absolute KNULLI_BUILD_PORTS for a clean, pair-only export.
set -eu
cd -- "$(dirname "$0")/../.."
export COPYFILE_DISABLE=1 LC_ALL=C TZ=UTC
ports=${KNULLI_BUILD_PORTS:-"$PWD/build/knulli/ports"}
launcher='Butter Peak.sh'
script="packaging/portmaster/$launcher"
cart=ButterPeak-0.3.0.love
sources=(game/{app,art,conf,draw,hunter,ink,input,main,menu,peak,ruins,save,scenery,sound}.lua)
for path in build build/knulli "$ports" "$ports/butterpeak" "$ports/$launcher" "$ports/butterpeak/$cart" \
            game "${sources[@]}" "$script"; do
    if [[ -L $path ]]; then
        echo "Refusing to build through a symlink: $path" >&2
        exit 1
    fi
done
if [[ -d "$ports/$launcher" || -d "$ports/butterpeak/$cart" ]]; then
    echo 'Expected files at the Sunken Summit output paths.' >&2
    exit 1
fi

mkdir -p build/knulli
stage=$(mktemp -d build/knulli/.butter.XXXXXX)
trap 'rm -rf -- "$stage"' EXIT
/usr/bin/install -m 644 "${sources[@]}" "$stage/"
touch -t 200001010000 "$stage"/*.lua
/usr/bin/zip -9qXj -MM "$stage/$cart" "$stage"/*.lua
/usr/bin/install -m 755 "$script" "$stage/$launcher"

# Standalone preview only. Never write a shared gamelist or export it with
# the pair that the root sync helper expects.
if [[ -z ${KNULLI_BUILD_PORTS:-} ]]; then
    shot=screenshots/gameplay.png
    hash=$(shasum -a 256 "$shot")
    image="images/butterpeak-gameplay-${hash:0:16}.png"
    [[ ! -L "$ports/images" && ! -L "$ports/$image" && ! -L "$shot" ]]
    mkdir -p "$ports/images"
    /usr/bin/install -m 644 "$shot" "$ports/$image"
    cat > "$stage/entry.xml" <<XML
<game>
  <path>./$launcher</path>
  <name>Sunken Summit</name>
  <desc>Climb the sunken ruins with a pat of butter and wake the sleeping sun.</desc>
  <genre>Platform</genre>
  <players>1</players>
  <image>./$image</image>
</game>
XML
    mv -f "$stage/entry.xml" "build/knulli/Butter Peak.entry.xml"
fi

mkdir -p "$ports/butterpeak"
mv -f "$stage/$cart" "$ports/butterpeak/$cart"
mv -f "$stage/$launcher" "$ports/$launcher"
printf '%s\n' "$ports"
