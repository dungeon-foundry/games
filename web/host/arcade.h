#pragma once
#include <emscripten.h>

// Standard Gamepad API order is bottom, right, left, top. The browser
// supplies the matching legends or a blank for an unmarked controller.
static inline int webPad(void) {
    return EM_ASM_INT({ return !!Module['letters']; });
}

static inline const char *webLabel(int position) {
    static char labels[4][2];
    labels[position][0] = EM_ASM_INT({ return (Module['letters'] || Module['keys']).charCodeAt($0); }, position);
    return labels[position];
}

static inline void webStatus(int paused, int swapped, int quit) {
    EM_ASM({ Module['onFrame']($0, $1, $2); }, paused, swapped, quit);
}
