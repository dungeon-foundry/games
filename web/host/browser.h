#pragma once
#include "arcade.h"
#include <SDL3/SDL.h>

// Use each game's regular SDL event handling, including button swaps,
// stick hysteresis, menu edges and eight-way aiming.
#ifdef __cplusplus
extern "C"
#endif
EMSCRIPTEN_KEEPALIVE void webInput(int index, double value) {
    static const int buttons[] = {
        SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_EAST,
        SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_NORTH,
        SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, -1, -1, SDL_GAMEPAD_BUTTON_BACK, SDL_GAMEPAD_BUTTON_START,
        -1, -1, SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_GAMEPAD_BUTTON_DPAD_DOWN,
        SDL_GAMEPAD_BUTTON_DPAD_LEFT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT
    };
    SDL_Event e = {0};
    if (index == -1) {
        e.type = SDL_EVENT_WINDOW_FOCUS_LOST;
    } else if (index == -2) {
        e.type = SDL_EVENT_GAMEPAD_REMOVED;
    } else if (index == -3) {
        if (!value) return;
        e.type = SDL_EVENT_QUIT;
    } else if (index == 16 || index == 17) {
        e.type = SDL_EVENT_GAMEPAD_AXIS_MOTION;
        e.gaxis.axis = index == 16 ? SDL_GAMEPAD_AXIS_LEFTX : SDL_GAMEPAD_AXIS_LEFTY;
        e.gaxis.value = (Sint16)(value * 32767);
    } else {
        if (index < 0 || index >= 16 || buttons[index] < 0) return;
        e.type = value ? SDL_EVENT_GAMEPAD_BUTTON_DOWN : SDL_EVENT_GAMEPAD_BUTTON_UP;
        e.gbutton.button = buttons[index];
        e.gbutton.down = value != 0;
    }
    SDL_PushEvent(&e);
    if (index == -1) SDL_ResetKeyboard();
}

// requestAnimationFrame can run at 30, 60 or 120+ Hz. All four simulations
// consume fixed 60 Hz ticks, with at most six ticks after an interruption.
static void webTick(void);
static void webFrame(void) {
    static double previous, debt;
    double now = emscripten_get_now();
    debt += previous ? (now - previous) * .06 : 1;
    previous = now;
    if (debt > 6) debt = 6;
    while (debt >= 1) {
        debt -= 1;
        webTick();
    }
}
