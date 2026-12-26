# Shared by the game and icon builds.
if [ -n "${SDL_PREFIX:-}" ]; then
    inc="$SDL_PREFIX/include"
    lib="$SDL_PREFIX/lib"
else
    pkg-config --atleast-version=3.4.0 sdl3
    inc=$(pkg-config --variable=includedir sdl3)
    lib=$(pkg-config --variable=libdir sdl3)
fi
