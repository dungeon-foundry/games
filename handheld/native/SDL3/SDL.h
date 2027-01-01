// Only the SDL3 calls used by these games, backed by KNULLI's Mali-enabled SDL2.
// This include directory is private to the handheld build.
#pragma once
#include <SDL2/SDL.h>
#include <errno.h>
#include <sys/stat.h>
#ifdef __cplusplus
#include <SDL2/SDL_image.h>
#endif

#define SDL_Init(flags) (SDL_Init(flags) == 0)
#define SDL_InitSubSystem(flags) (SDL_InitSubSystem(flags) == 0)
#define SDL_GetTicksNS() (SDL_GetTicks64() * 1000000ULL)
#define SDL_DelayNS(ns) SDL_Delay((Uint32)(((ns) + 999999) / 1000000))
#define SDL_DelayPrecise SDL_DelayNS

#define SDL_INIT_GAMEPAD SDL_INIT_GAMECONTROLLER
#define SDL_Gamepad SDL_GameController
#define SDL_OpenGamepad SDL_GameControllerOpen
#define SDL_CloseGamepad SDL_GameControllerClose
#define SDL_GetGamepadType SDL_GameControllerGetType
#define SDL_GAMEPAD_TYPE_XBOX360 SDL_CONTROLLER_TYPE_XBOX360
#define SDL_GAMEPAD_TYPE_XBOXONE SDL_CONTROLLER_TYPE_XBOXONE
#define SDL_GetGamepadID(p) SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(p))
#define SDL_GAMEPAD_AXIS_LEFTX SDL_CONTROLLER_AXIS_LEFTX
#define SDL_GAMEPAD_AXIS_LEFTY SDL_CONTROLLER_AXIS_LEFTY
#define SDL_GAMEPAD_BUTTON_DPAD_UP SDL_CONTROLLER_BUTTON_DPAD_UP
#define SDL_GAMEPAD_BUTTON_DPAD_RIGHT SDL_CONTROLLER_BUTTON_DPAD_RIGHT
#define SDL_GAMEPAD_BUTTON_DPAD_DOWN SDL_CONTROLLER_BUTTON_DPAD_DOWN
#define SDL_GAMEPAD_BUTTON_DPAD_LEFT SDL_CONTROLLER_BUTTON_DPAD_LEFT
#define SDL_GAMEPAD_BUTTON_SOUTH SDL_CONTROLLER_BUTTON_A
#define SDL_GAMEPAD_BUTTON_EAST SDL_CONTROLLER_BUTTON_B
#define SDL_GAMEPAD_BUTTON_WEST SDL_CONTROLLER_BUTTON_X
#define SDL_GAMEPAD_BUTTON_NORTH SDL_CONTROLLER_BUTTON_Y
#define SDL_GAMEPAD_BUTTON_LEFT_SHOULDER SDL_CONTROLLER_BUTTON_LEFTSHOULDER
#define SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER SDL_CONTROLLER_BUTTON_RIGHTSHOULDER
#define SDL_GAMEPAD_BUTTON_START SDL_CONTROLLER_BUTTON_START
#define SDL_GAMEPAD_BUTTON_BACK SDL_CONTROLLER_BUTTON_BACK
#define SDL_EVENT_GAMEPAD_ADDED SDL_CONTROLLERDEVICEADDED
#define SDL_EVENT_GAMEPAD_REMOVED SDL_CONTROLLERDEVICEREMOVED
#define SDL_EVENT_GAMEPAD_AXIS_MOTION SDL_CONTROLLERAXISMOTION
#define SDL_EVENT_GAMEPAD_BUTTON_DOWN SDL_CONTROLLERBUTTONDOWN
#define SDL_EVENT_GAMEPAD_BUTTON_UP SDL_CONTROLLERBUTTONUP
#define SDL_EVENT_QUIT SDL_QUIT
#define SDL_EVENT_KEY_DOWN SDL_KEYDOWN
#define SDL_EVENT_KEY_UP SDL_KEYUP
#define SDL_EVENT_WINDOW_CLOSE_REQUESTED SDL_WINDOWEVENT_CLOSE
#define SDL_EVENT_WINDOW_FOCUS_LOST SDL_WINDOWEVENT_FOCUS_LOST
#define SDL_KMOD_GUI KMOD_GUI
#define SDLK_Z SDLK_z
#define SDLK_X SDLK_x
#define SDLK_P SDLK_p
#define SDLK_Q SDLK_q
#define SDLK_R SDLK_r
#define SDLK_M SDLK_m

// SDL2 adds by device index and removes by instance ID. Keep those paired
// with SDL_OpenGamepad and SDL_GetGamepadID above.
typedef struct {
    Uint32 type;
    struct { Uint64 timestamp; } common;
    SDL_ControllerDeviceEvent gdevice;
    SDL_ControllerAxisEvent gaxis;
    struct { SDL_JoystickID which; Uint8 button, down; } gbutton;
    struct { SDL_Scancode scancode; SDL_Keycode key; Uint16 mod; Uint8 repeat, down; } key;
} HandheldEvent;

static inline int pollEvent(HandheldEvent *out) {
    // Each port opens one controller. SDL2 can hold a Guide release for
    // 250 ms, so track its mapped joystick button in event order instead.
    static SDL_JoystickID menu = -1, start = -1;
    SDL_Event e;
    if (!SDL_PollEvent(&e)) return 0;
    out->type = e.type;
    out->common.timestamp = e.common.timestamp * 1000000ULL;
    switch (e.type) {
    case SDL_WINDOWEVENT:
        out->type = e.window.event;
        if (out->type == SDL_WINDOWEVENT_FOCUS_LOST) menu = start = -1;
        break;
    case SDL_CONTROLLERDEVICEADDED: case SDL_CONTROLLERDEVICEREMOVED:
        out->gdevice = e.cdevice;
        if (e.type == SDL_CONTROLLERDEVICEREMOVED) {
            if (menu == e.cdevice.which) menu = -1;
            if (start == e.cdevice.which) start = -1;
        }
        break;
    case SDL_JOYBUTTONDOWN: case SDL_JOYBUTTONUP: {
        SDL_GameController *pad = SDL_GameControllerFromInstanceID(e.jbutton.which);
        if (!pad) break;
        SDL_GameControllerButtonBind bind = SDL_GameControllerGetBindForButton(pad, SDL_CONTROLLER_BUTTON_GUIDE);
        if (bind.bindType == SDL_CONTROLLER_BINDTYPE_BUTTON && bind.value.button == e.jbutton.button)
            menu = e.type == SDL_JOYBUTTONDOWN ? e.jbutton.which : -1;
        break;
    }
    case SDL_CONTROLLERAXISMOTION:
        out->gaxis = e.caxis;
        break;
    case SDL_CONTROLLERBUTTONDOWN: case SDL_CONTROLLERBUTTONUP:
        out->gbutton.which = e.cbutton.which;
        out->gbutton.button = e.cbutton.button;
        out->gbutton.down = e.cbutton.state;
        if (e.cbutton.button == SDL_CONTROLLER_BUTTON_START) {
            if (e.type == SDL_CONTROLLERBUTTONUP) {
                if (start == e.cbutton.which) start = -1;
            } else if (start == e.cbutton.which) {
                out->type = SDL_FIRSTEVENT;
            } else {
                start = e.cbutton.which;
                // Use each game's normal close handler, including saves where supported.
                if (menu == start) out->type = SDL_QUIT;
            }
        }
        break;
    case SDL_KEYDOWN: case SDL_KEYUP:
        out->key.scancode = e.key.keysym.scancode;
        out->key.key = e.key.keysym.sym;
        out->key.mod = e.key.keysym.mod;
        out->key.repeat = e.key.repeat;
        out->key.down = e.key.state;
        break;
    }
    return 1;
}

// Pocket Digger's offscreen replay injects key and controller buttons.
static inline int pushEvent(const HandheldEvent *in) {
    SDL_Event e = {0};
    e.type = in->type;
    if (e.type == SDL_CONTROLLERAXISMOTION) {
        e.caxis = in->gaxis;
        e.type = SDL_CONTROLLERAXISMOTION;
    } else if (e.type == SDL_CONTROLLERBUTTONDOWN || e.type == SDL_CONTROLLERBUTTONUP) {
        e.cbutton.which = in->gbutton.which;
        e.cbutton.button = in->gbutton.button;
        e.cbutton.state = in->gbutton.down;
    } else {
        e.key.keysym.scancode = in->key.scancode;
        e.key.keysym.sym = in->key.key;
        e.key.state = in->key.down;
    }
    return SDL_PushEvent(&e) == 1;
}
#define SDL_Event HandheldEvent
#define SDL_PollEvent pollEvent
#define SDL_PushEvent pushEvent

// Each game uses one queued output stream. Let SDL2 convert to the device format.
typedef struct { SDL_AudioFormat format; Uint8 channels; int freq; } HandheldSpec;
static inline SDL_AudioDeviceID *openPlayback(const HandheldSpec *spec) {
    static SDL_AudioDeviceID device;
    SDL_AudioSpec want;
    SDL_zero(want);
    want.freq = spec->freq;
    want.format = spec->format;
    want.channels = spec->channels;
    want.samples = 512;
    device = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
    return device ? &device : NULL;
}
#define SDL_AudioSpec HandheldSpec
#define SDL_AudioStream SDL_AudioDeviceID
#define SDL_AUDIO_S16 AUDIO_S16SYS
#define SDL_AUDIO_F32 AUDIO_F32SYS
#define SDL_OpenAudioDeviceStream(device, spec, cb, data) openPlayback(spec)
#define SDL_ResumeAudioStreamDevice(s) SDL_PauseAudioDevice(*(s), 0)
#define SDL_GetAudioStreamQueued(s) SDL_GetQueuedAudioSize(*(s))
#define SDL_ClearAudioStream(s) SDL_ClearQueuedAudio(*(s))
#define SDL_PutAudioStreamData(s, buf, size) (SDL_QueueAudio(*(s), buf, size) == 0)
#define SDL_DestroyAudioStream(s) SDL_CloseAudioDevice(*(s))

#define SDL_CreateWindow(title, w, h, flags) SDL_CreateWindow(title, 0, 0, w, h, flags)
static inline int createDisplay(const char *title, int w, int h, Uint32 flags,
                                SDL_Window **window, SDL_Renderer **renderer) {
    *window = SDL_CreateWindow(title, w, h, flags);
    if (!*window) return 0;
    *renderer = SDL_CreateRenderer(*window, -1, 0);
    return *renderer != NULL;
}
#define SDL_CreateWindowAndRenderer createDisplay
#define SDL_SetRenderLogicalPresentation(r, w, h, mode) SDL_RenderSetLogicalSize(r, w, h)
#define SDL_SCALEMODE_NEAREST SDL_ScaleModeNearest
#define SDL_RenderTexture SDL_RenderCopy
#define SDL_RenderPresent(r) (SDL_RenderPresent(r), 1)
#define SDL_CreateSurface(w, h, fmt) SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, fmt)
#define SDL_DestroySurface SDL_FreeSurface
#define SDL_FillSurfaceRect(s, rect, c) (SDL_FillRect(s, rect, c) == 0)
#define SDL_BlitSurfaceScaled(src, from, dst, to, mode) (SDL_BlitScaled(src, from, dst, to) == 0)
#define SDL_UpdateWindowSurface(w) (SDL_UpdateWindowSurface(w) == 0)

#ifdef __cplusplus
// Boom Caves also has a test-only screenshot path in its render method.
static inline SDL_Surface *readFrame(SDL_Renderer *renderer) {
    int w, h;
    if (SDL_GetRendererOutputSize(renderer, &w, &h)) return NULL;
    SDL_Surface *s = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_ARGB8888);
    if (s && SDL_RenderReadPixels(renderer, NULL, s->format->format, s->pixels, s->pitch)) {
        SDL_FreeSurface(s);
        return NULL;
    }
    return s;
}
#define SDL_RenderReadPixels(r, rect) readFrame(r)
#define SDL_SavePNG(s, path) (IMG_SavePNG(s, path) == 0)
#endif

// Launchers create the parent directories before starting the game.
static inline int SDL_CreateDirectory(const char *path) {
    return mkdir(path, 0755) == 0 || errno == EEXIST;
}
typedef Sint64 SDL_Time;
typedef struct { int type; SDL_Time modify_time; } SDL_PathInfo;
#define SDL_PATHTYPE_FILE 1
static inline int SDL_GetPathInfo(const char *path, SDL_PathInfo *info) {
    struct stat st;
    if (stat(path, &st)) return 0;
    info->type = S_ISREG(st.st_mode);
    info->modify_time = st.st_mtim.tv_sec * 1000000000LL + st.st_mtim.tv_nsec;
    return 1;
}
