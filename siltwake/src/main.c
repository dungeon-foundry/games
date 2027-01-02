#include "game.h"
#include <SDL3/SDL.h>
#include <stdlib.h>
#ifdef __EMSCRIPTEN__
#include "browser.h"
#endif

static Game game;
static SDL_Gamepad *pad;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static uint32_t pixels[240][320];
static int keyboard, closing, keys, alias, buttons, axis[2], pressed;
enum { ENGAGE=15000, RELEASE=10000 };
static int strong[2], singleTicks;

static int face(int id) {
    switch (id) {
    case SDL_GAMEPAD_BUTTON_DPAD_LEFT: return LEFT;
    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: return RIGHT;
    case SDL_GAMEPAD_BUTTON_DPAD_UP: return UP;
    case SDL_GAMEPAD_BUTTON_DPAD_DOWN: return DOWN;
    case SDL_GAMEPAD_BUTTON_EAST: return FIRE;
    case SDL_GAMEPAD_BUTTON_SOUTH: return JET;
    case SDL_GAMEPAD_BUTTON_WEST: return SHOOT;
    case SDL_GAMEPAD_BUTTON_NORTH: return CYCLE;
    case SDL_GAMEPAD_BUTTON_BACK: return BUILD_KEY;
    case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: return PREV;
    case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: return BRACE;
    case SDL_GAMEPAD_BUTTON_START: return START;
    default: return 0;
    }
}

#ifndef __EMSCRIPTEN__ // The arcade maps keyboard, touch and mouse to a virtual pad.
static const char *padLabels(int type) {
    return type==SDL_GAMEPAD_TYPE_XBOX360 || type==SDL_GAMEPAD_TYPE_XBOXONE ? "ABXY" : "BAYX";
}

static int key(int code) {
    switch (code) {
    case SDL_SCANCODE_LEFT: case SDL_SCANCODE_A: return LEFT;
    case SDL_SCANCODE_RIGHT: case SDL_SCANCODE_D: return RIGHT;
    case SDL_SCANCODE_UP: case SDL_SCANCODE_W: return UP;
    case SDL_SCANCODE_DOWN: case SDL_SCANCODE_S: return DOWN;
    case SDL_SCANCODE_SPACE: case SDL_SCANCODE_C: return FIRE;
    case SDL_SCANCODE_Z: return JET;
    case SDL_SCANCODE_Y: return SHOOT;
    case SDL_SCANCODE_X: return CYCLE;
    case SDL_SCANCODE_G: return BUILD_KEY;
    case SDL_SCANCODE_L: return PREV;
    case SDL_SCANCODE_R: return BRACE;
    case SDL_SCANCODE_ESCAPE: case SDL_SCANCODE_RETURN: return START;
    default: return 0;
    }
}
#endif

static int held(void) { return keys|alias|buttons|axis[0]|axis[1]; }

#ifdef __EMSCRIPTEN__
EMSCRIPTEN_KEEPALIVE void webClimb(int down) {
    alias=down ? CLIMB : 0;
    if (down) pressed|=CLIMB;
}

// Browser coordinates are already scaled to the 320 by 240 scene.
EMSCRIPTEN_KEEPALIVE int webPoint(int x,int y,int click) {
    if (x<0) { game.mouseAim=0; return 0; }
    if (game.mode==BUILD) return pointBuild(&game,x,y,click);
    if (game.mode!=PLAY) return 1;
    Point cam=camera(&game);
    x-=game.wheel ? 160 : cam.x+game.x/128+1;
    y-=game.wheel ? 120 : cam.y+game.y/128+1;
    int d=0;
    if (abs(x)*100>abs(y)*41) d|=x<0 ? LEFT : RIGHT;
    if (abs(y)*100>abs(x)*41) d|=y<0 ? UP : DOWN;
    game.mouseAim=d;
    if (game.wheel==WHEEL && d) game.direction=d;
    return game.wheel!=WHEEL;
}
#endif

static void aimWheel(int previous) {
#ifdef __EMSCRIPTEN__
    if (game.mouseAim) { game.direction=game.mouseAim; return; }
#endif
    int d=held()&15;
    // On the way to center one axis often releases a few samples first.
    // A new press wins immediately. A remaining axis must stay engaged.
    if (!(d&(keys|buttons|strong[0]|strong[1]))) {
        singleTicks=0;
        return;
    }
    if (!(d&~previous) && d!=game.direction && (d&game.direction)==d && ++singleTicks<3) return;
    singleTicks=0;
    for (int i=0;i<MATERIALS;i++) if (compass[i]==d) game.direction=d;
}

static void input(void) {
    SDL_Event e;
    int initial=held()&15;
    game.tapMaterial=0;
    while (SDL_PollEvent(&e)) {
        int before=held();
        switch (e.type) {
        case SDL_EVENT_QUIT: case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            closing=1; game.mode=EXIT;
            return;
        case SDL_EVENT_GAMEPAD_ADDED:
            if (!pad) pad=SDL_OpenGamepad(e.gdevice.which);
            break;
        case SDL_EVENT_GAMEPAD_REMOVED:
            if (pad && e.gdevice.which!=SDL_GetGamepadID(pad)) break;
            if (pad) SDL_CloseGamepad(pad);
            pad=NULL;
            // fall through
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            keys=alias=buttons=axis[0]=axis[1]=strong[0]=strong[1]=pressed=game.wheel=0;
            if (game.mode==PLAY || game.mode==BUILD) pressed=START;
            break;
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN: case SDL_EVENT_GAMEPAD_BUTTON_UP:
            if (pad && e.gbutton.which!=SDL_GetGamepadID(pad)) break;
            if (e.gbutton.down) { keyboard=0; buttons|=face(e.gbutton.button); }
            else buttons&=~face(e.gbutton.button);
            break;
#ifdef __EMSCRIPTEN__
        case SDL_EVENT_GAMEPAD_UPDATE_COMPLETE:
            // A new direction counts between ticks. Only a simulation
            // tick advances the grace period for a releasing diagonal.
            if (game.wheel==WHEEL && (before&15&~initial)) aimWheel(initial);
            initial=before&15;
            break;
#endif
        case SDL_EVENT_GAMEPAD_AXIS_MOTION: {
            if (pad && e.gaxis.which!=SDL_GetGamepadID(pad)) break;
            if (e.gaxis.axis!=SDL_GAMEPAD_AXIS_LEFTX && e.gaxis.axis!=SDL_GAMEPAD_AXIS_LEFTY) break;
            int y=e.gaxis.axis==SDL_GAMEPAD_AXIS_LEFTY, v=e.gaxis.value;
            int direction=v>0 ? (y ? DOWN : RIGHT) : (y ? UP : LEFT);
            int dead=axis[y]==direction ? RELEASE : ENGAGE;
            axis[y]=abs(v)>dead ? direction : 0;
            if (axis[y]) keyboard=0;
            strong[y]=abs(v)>ENGAGE ? axis[y] : 0;
            break;
        }
#ifndef __EMSCRIPTEN__
        case SDL_EVENT_KEY_DOWN: case SDL_EVENT_KEY_UP:
            if (e.key.repeat) break;
            if (e.key.down) keyboard=1;
            if (e.key.scancode==SDL_SCANCODE_V) alias=e.key.down ? SHOOT : 0;
            else if (e.key.down) keys|=key(e.key.scancode);
            else keys&=~key(e.key.scancode);
            break;
#endif
        }
        int down=held()&~before;
        // A later selection in this batch must not recolor a completed tap.
        if (down&SHOOT) game.tapMaterial=game.material;
        if (down&(START|BUILD_KEY)) game.wheel=0;
        if ((down&CYCLE) && game.mode==PLAY && !((pressed|down)&(START|BUILD_KEY))) {
            game.wheel=1;
            game.direction=singleTicks=0;
        }
        // Sample stick axes together. Keep digital taps even within a tick.
        if (game.wheel==WHEEL && (down&15) && e.type!=SDL_EVENT_GAMEPAD_AXIS_MOTION) aimWheel(0);
        if (game.wheel && !(held()&CYCLE)) {
            if (game.wheel<WHEEL) cycleMaterial(&game);
            else {
                if (held()&15&~initial) aimWheel(initial);
                selectMaterial(&game,game.direction);
                game.blocked|=held();
                pressed&=START;
            }
            game.wheel=0;
        }
        pressed|=down&~CYCLE;
    }
    if (game.wheel>=WHEEL-1) aimWheel(initial);
}

static void webTick(void) {
    if (game.mode==EXIT) return;
    int before=game.mode;
    input();
    if (game.mode!=EXIT) step(&game,held(),pressed);
#ifdef __EMSCRIPTEN__
    game.clicked=0;
    if (game.mode!=before) game.mouseAim=game.pinned=0;
#endif
    int discard=before==DISCARD && game.mode==EXIT && (pressed&FIRE) && !closing;
    pressed=closing=0;
    if (!discard && (game.mode==EXIT || game.saveNow ||
        (game.mode==PLAY && game.wheel!=WHEEL && game.tick && !(game.tick%900)))) {
        game.saveError=!saveGame(&game);
        game.saveNow=0;
        if (game.saveError && game.mode==EXIT) {
            if (before!=FAILED && before!=DISCARD) {
                game.exitFrom=before; game.exitChoice=game.choice;
            }
            game.mode=FAILED; game.choice=game.neutral=0;
        }
    }
}

// A browser callback can run several ticks or skip presentation entirely.
static void present(Uint64 now) {
    static Uint64 start,last;
    static unsigned frames,fps;
    if (game.mode!=PLAY || now-last>=1000000000) frames=fps=0;
    last=now;
    if (!frames) start=now;
    Uint64 elapsed=now-start;
    if (elapsed>=500000000) {
        fps=(frames*1000000000ULL+elapsed/2)/elapsed;
        frames=0;
        start=now;
    }
    if (game.mode==PLAY) drawFPS(fps);
    SDL_UpdateTexture(texture,NULL,pixels,sizeof pixels[0]);
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer,texture,NULL,NULL);
    if (SDL_RenderPresent(renderer) && game.mode==PLAY) frames++;
}

static void frame(void) {
#ifdef __EMSCRIPTEN__
    // Start halfway between tick boundaries so small variations in callback
    // timing don't alternate skipped frames with double ticks at 60 Hz.
    static double previous, debt=0.5;
    double now=emscripten_get_now();
    debt+=previous ? (now-previous)*0.06 : 1;
    previous=now;
    if (debt<1) {
        // The arcade polls both axes every animation frame. Keep the
        // sample boundary even when the next tick will drain two polls.
        if (game.wheel==WHEEL) {
            SDL_Event sample={.type=SDL_EVENT_GAMEPAD_UPDATE_COMPLETE};
            SDL_PushEvent(&sample);
        }
        return;
    }
    if (debt>6.5) debt=6.5; // At most six ticks, then one presentation.
    while (debt>=1) {
        debt-=1;
        webTick();
    }
#else
    webTick();
#endif
    if (game.mode!=EXIT) {
        const char *labels=NULL;
        if (game.mode==PAUSED || game.mode==BUILD || game.mode==PLAY) {
#ifdef __EMSCRIPTEN__
            static char layout[5];
            for (int i=0;i<4;i++) layout[i]=*webLabel(i);
            labels=layout;
#else
            labels=keyboard ? "ZCYX" : padLabels(pad ? SDL_GetGamepadType(pad) : 0);
#endif
        }
        draw(&game,pixels,labels);
        present(SDL_GetTicksNS());
    }
#ifdef __EMSCRIPTEN__
    EM_ASM({ Module['wheel'] = $0; }, game.wheel==WHEEL);
    webStatus(game.mode,0,game.mode==EXIT);
#endif
}

#ifdef __EMSCRIPTEN__
// A page can disappear before SDL processes the focus event.
EMSCRIPTEN_KEEPALIVE void leaveDive(void) {
    if (game.mode!=EXIT) game.saveError=!saveGame(&game);
}
#endif

int main(void) {
    SDL_Window *window=NULL;
    if (!SDL_Init(SDL_INIT_VIDEO)) return 1;
#ifndef __EMSCRIPTEN__
    SDL_InitSubSystem(SDL_INIT_GAMEPAD);
#endif
    if (!SDL_CreateWindowAndRenderer("Siltwake",640,480,0,&window,&renderer)) return 1;
    texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,320,240);
    if (!texture) return 1;
    SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST);
    if (!loadGame(&game) && !game.saveError) game.saveError=!saveGame(&game);
#ifdef __EMSCRIPTEN__
    EM_ASM({ window.addEventListener('pagehide', () => Module['_leaveDive']()); });
    // SDL3 applies the WebGL swap interval on the first event pump.
    // Its default of zero would switch the arcade loop to setTimeout.
    if (SDL_GL_GetCurrentContext()) SDL_GL_SetSwapInterval(1);
    emscripten_set_main_loop(frame,0,1);
#else
    Uint64 next=SDL_GetTicksNS();
    while (game.mode!=EXIT) {
        frame();
        next+=1000000000/60;
        Uint64 now=SDL_GetTicksNS();
        if (next>now) SDL_DelayNS(next-now);
        else if (now-next>100000000) next=now;
    }
    if (pad) SDL_CloseGamepad(pad);
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
#endif
    return 0;
}
