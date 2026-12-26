// Exercise the real main loop with a failing presentation after a dirty move.
#include <SDL3/SDL.h>
static bool failAfterMove(SDL_Window *w){
    static int frames;
    return ++frames<3&&SDL_UpdateWindowSurface(w);
}
#define SDL_UpdateWindowSurface failAfterMove
#include "../src/main.c"
