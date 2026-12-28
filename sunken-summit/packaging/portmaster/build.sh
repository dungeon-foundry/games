#!/bin/bash
# A standalone build stays under sunken-summit/. The shared builder can supply
# an absolute KNULLI_BUILD_PORTS for a clean, pair-only export.
set -eu
cd -- "$(dirname "$0")/../.."
export COPYFILE_DISABLE=1 LC_ALL=C TZ=UTC
ports=${KNULLI_BUILD_PORTS:-"$PWD/build/knulli/ports"}
launcher='Sunken Summit.sh'
script="packaging/portmaster/$launcher"
cart=SunkenSummit-1.0.0.love
sources=(game/{app,art,conf,draw,hunter,ink,input,main,menu,peak,ruins,save,scenery,sound}.lua)
for path in build build/knulli "$ports" "$ports/sunken-summit" "$ports/$launcher" "$ports/sunken-summit/$cart" \
            game "${sources[@]}" "$script"; do
    if [[ -L $path ]]; then
        echo "Refusing to build through a symlink: $path" >&2
        exit 1
    fi
done
if [[ -d "$ports/$launcher" || -d "$ports/sunken-summit/$cart" ]]; then
    echo 'Expected files at the Sunken Summit output paths.' >&2
    exit 1
fi

mkdir -p build/knulli
stage=$(mktemp -d build/knulli/.summit.XXXXXX)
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
    image="images/sunken-summit-gameplay-${hash:0:16}.png"
    [[ ! -L "$ports/images" && ! -L "$ports/$image" && ! -L "$shot" ]]
    mkdir -p "$ports/images"
    /usr/bin/install -m 644 "$shot" "$ports/$image"
    cat > "$stage/entry.xml" <<XML
<game>
  <path>./$launcher</path>
  <name>Sunken Summit</name>
  <desc>Light three beacons, pick strawberries and guide a boat home through the fog.</desc>
  <genre>Platform</genre>
  <players>1</players>
  <image>./$image</image>
</game>
XML
    mv -f "$stage/entry.xml" "build/knulli/Sunken Summit.entry.xml"
fi

mkdir -p "$ports/sunken-summit"
mv -f "$stage/$cart" "$ports/sunken-summit/$cart"
mv -f "$stage/$launcher" "$ports/$launcher"
printf '%s\n' "$ports"
