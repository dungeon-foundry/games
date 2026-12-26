# Source from the game root.
set -eu
mkdir -p build/tmp
export TMPDIR="$PWD/build/tmp"
export CLANG_MODULE_CACHE_PATH="$PWD/build/modules"
if [ -n "${SDL_PREFIX:-}" ]; then
    SDL_INCLUDE="$SDL_PREFIX/include"
    SDL_LIB="$SDL_PREFIX/lib"
else
    SDL_INCLUDE=$(pkg-config --variable=includedir sdl3)
    SDL_LIB=$(pkg-config --variable=libdir sdl3)
fi
SDL_VERSION=$(awk '
    $2 == "SDL_MAJOR_VERSION" { major=$3 }
    $2 == "SDL_MINOR_VERSION" { minor=$3 }
    $2 == "SDL_MICRO_VERSION" { micro=$3 }
    END { if (major != 3 || minor < 4 || micro == "") exit 1
          print major "." minor "." micro }
' "$SDL_INCLUDE/SDL3/SDL_version.h") || { echo "SDL 3.4+ headers required" >&2; exit 1; }
compile() {
    clang++ -std=c++17 -Wall -Wextra -O2 -I"$SDL_INCLUDE" "$1" -L"$SDL_LIB" -lSDL3 -o "$2"
}
