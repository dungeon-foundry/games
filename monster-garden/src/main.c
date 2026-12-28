#include "game.h"
#include <SDL3/SDL.h>
#include "local.h"
#ifdef __EMSCRIPTEN__
#include "browser.h"
#endif
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static SDL_Window *window;
static SDL_Gamepad *pad;
static int keys,buttons,tapped,axes,stick,centering;
static void tilt(Game *g,int axis,int value){
    if(axis!=SDL_GAMEPAD_AXIS_LEFTX&&axis!=SDL_GAMEPAD_AXIS_LEFTY)return;
    int x=axis==SDL_GAMEPAD_AXIS_LEFTX,old=axes&(x?L|R:U|D);
    int next=x?(value<0?L:R):(value<0?U:D);
    if(abs(value)<(next==old?10000:16384))next=0;
    if(next==old)return;
    axes=(axes&~old)|next;
    stick&=~old;
    // Both axes work together in play. A diagonal in a menu is one choice.
    if(!next||(g->mode!=PLAY&&axes!=next))return;
    g->pad=1;
    tapped|=next;stick|=next;
}
static int keycode(SDL_Keycode k){
    switch(k){
        case SDLK_LEFT:return L;case SDLK_RIGHT:return R;
        case SDLK_UP:return U;case SDLK_DOWN:return D;
        case SDLK_Z:case SDLK_SPACE:return A;case SDLK_X:return B;
        case SDLK_RETURN:case SDLK_P:return START;case SDLK_R:return RESET;
        case SDLK_M:return MUTE;case SDLK_ESCAPE:return BACK;
    }
    return 0;
}
static int buttoncode(int k){
    switch(k){
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT:return L;case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:return R;
        case SDL_GAMEPAD_BUTTON_DPAD_UP:return U;case SDL_GAMEPAD_BUTTON_DPAD_DOWN:return D;
        case SDL_GAMEPAD_BUTTON_EAST:return A;case SDL_GAMEPAD_BUTTON_SOUTH:return B;
        case SDL_GAMEPAD_BUTTON_WEST:return Y;case SDL_GAMEPAD_BUTTON_NORTH:return X;
        case SDL_GAMEPAD_BUTTON_START:return START;case SDL_GAMEPAD_BUTTON_BACK:return BACK;
    }
    return 0;
}
#if SDL_MAJOR_VERSION==2
#define SDL_GetGamepadButton SDL_GameControllerGetButton
#define SDL_GetGamepadAxis SDL_GameControllerGetAxis
#define SDL_GAMEPAD_BUTTON_COUNT SDL_CONTROLLER_BUTTON_MAX
#endif
static void openPad(Game *g,SDL_JoystickID id){
    pad=SDL_OpenGamepad(id);
    if(!pad)return;
    g->pad=1;g->ready=0;
    // SDL can omit events for inputs already held when a controller opens.
    for(int i=0;i<SDL_GAMEPAD_BUTTON_COUNT;i++)
        if(SDL_GetGamepadButton(pad,i))buttons|=buttoncode(i);
    tilt(g,SDL_GAMEPAD_AXIS_LEFTX,SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFTX));
    tilt(g,SDL_GAMEPAD_AXIS_LEFTY,SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFTY));
    // A held control on a new pad must never fire, confirm or discard.
    centering=1;
}
static Point events(Game *g){
    int atPress=0,chord=0;
    SDL_Event e;
    while(SDL_PollEvent(&e)){
        int k,alreadyPressed=tapped&(A|Y);
        switch(e.type){
            case SDL_EVENT_WINDOW_FOCUS_LOST:
                keys=buttons=tapped=stick=axes=0;
#ifdef __EMSCRIPTEN__
                // Focus can return with a fresh press before the next tick.
                g->prev=0;
#endif
                g->ready=0;
                if(g->mode==PLAY)pauseGame(g);
                break;
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:case SDL_EVENT_QUIT:
                // Handheld Menu + Start always retries saving, even on the
                // discard prompt. Only an explicit menu choice can set quit=2.
                if(SDL_MAJOR_VERSION==2)g->exitPrompt=EXIT_NONE;
                if(!g->exitPrompt)g->quit=1;
                break;
            case SDL_EVENT_KEY_DOWN:case SDL_EVENT_KEY_UP:
                // A repeat after focus loss isn't a new press.
                if(e.key.repeat)break;
                k=keycode(e.key.key);
                if(e.key.down){
                    if(e.key.key==SDLK_Q&&(e.key.mod&SDL_KMOD_GUI)&&!g->exitPrompt)g->quit=1;
                    g->pad=0;tapped|=k;keys|=k;
                }else keys&=~k;
                break;
            case SDL_EVENT_GAMEPAD_ADDED:
                if(!pad)openPad(g,e.gdevice.which);
                break;
            case SDL_EVENT_GAMEPAD_REMOVED:
                if(pad?e.gdevice.which==SDL_GetGamepadID(pad):g->pad){
                    if(pad)SDL_CloseGamepad(pad);
                    pad=NULL;buttons=tapped=stick=axes=centering=0;
                    if(g->mode==PLAY)pauseGame(g);
                    g->pad=g->ready=0;
                }break;
            case SDL_EVENT_GAMEPAD_AXIS_MOTION:
                if(!pad||SDL_GetGamepadID(pad)==e.gaxis.which)tilt(g,e.gaxis.axis,e.gaxis.value);
                break;
            case SDL_EVENT_GAMEPAD_BUTTON_DOWN:case SDL_EVENT_GAMEPAD_BUTTON_UP:
                if(pad&&SDL_GetGamepadID(pad)!=e.gbutton.which)break;
                k=buttoncode(e.gbutton.button);
                if(e.gbutton.down){g->pad=1;tapped|=k;buttons|=k;}else buttons&=~k;break;
        }
        // Keep the direction at press. From neutral, accept the rest of a
        // same-tick chord only while shoot is still down.
        int held=keys|buttons|stick;
        if(!alreadyPressed&&(tapped&(A|Y))){
            atPress=held&(L|R|U|D);
            chord=0;
        }
        if(held&tapped&(A|Y))chord|=held;
    }
    return tapped&(A|Y)?direction(atPress?atPress:chord,g->facing):(Point){0};
}
#ifdef TEST
static Uint64 saveNS;
#endif
static void display(Game *g){
    Point tap=events(g);
    int mode=g->mode;
    // The cards need to see both axes until the stick is physically centered.
    int input=buttons|tapped|(g->mode==REST?axes:stick);
    if(centering){
        input=0;
        if(!buttons&&!axes)centering=0;
    }
    if(!g->quit)stepWithTap(g,keys|input,tap);
    if(mode!=g->mode)stick=0;
    tapped=0;
#ifdef TEST
    Uint64 startSave=SDL_GetTicksNS();
#endif
    storeGame(g);
#ifdef TEST
    saveNS=SDL_GetTicksNS()-startSave;
#endif
    if(g->quit==1&&g->error){
        g->quit=0;stick=0;g->prev=keys|buttons;
        g->exitPrompt=g->error==SAVE_LOCKED?EXIT_CONFIRM:EXIT_FAILED;
        if(g->mode==PLAY)pauseGame(g);
    }
    sound(g);
#ifdef __EMSCRIPTEN__
    g->pad=webPad();
#endif
    draw(g);
    SDL_UpdateTexture(texture,NULL,pixels,W*4);
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer,texture,NULL,NULL);
    SDL_RenderPresent(renderer);
}
#ifdef TEST
#include "../tests/driver.h"
#endif
#ifdef __EMSCRIPTEN__
static Game game;
static void webTick(void){
    display(&game);
    // Start has no action on the seed cards or while confirming a failed save.
    webStatus(game.exitPrompt?REST:game.mode,0,game.quit);
}
#endif
int main(void){
#ifndef __EMSCRIPTEN__
    Game game;
#endif
#ifdef TEST
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"dummy");
    SDL_SetHint(SDL_HINT_AUDIO_DRIVER,"dummy");
    if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO))goto fail;
    SDL_Surface *surface=SDL_CreateSurface(640,480,SDL_PIXELFORMAT_ARGB8888);
    renderer=SDL_CreateSoftwareRenderer(surface);
    if(!renderer)goto fail;
#else
    if(!SDL_Init(SDL_INIT_VIDEO))goto fail;
#ifndef __EMSCRIPTEN__
    if(strcmp(SDL_GetCurrentVideoDriver(),"dummy"))SDL_InitSubSystem(SDL_INIT_GAMEPAD);
#endif
    if(!SDL_CreateWindowAndRenderer("Monster Garden",640,480,SDL_WINDOW_RESIZABLE,&window,&renderer))goto fail;
#endif
    loadGame(&game);
    if(SDL_InitSubSystem(SDL_INIT_AUDIO)){
        SDL_AudioSpec spec={SDL_AUDIO_S16,1,24000};
        audio=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,NULL,NULL);
        if(audio)SDL_ResumeAudioStreamDevice(audio);
    }
    SDL_SetRenderLogicalPresentation(renderer,640,480,SDL_LOGICAL_PRESENTATION_LETTERBOX);
    texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,W,H);
    if(!texture)goto fail;
    SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST);
#ifdef TEST
    drive(&game);
#elif defined(__EMSCRIPTEN__)
    SDL_SetWindowResizable(window,false);
    emscripten_set_main_loop(webFrame,0,1);
#else
    Uint64 next=SDL_GetTicksNS();
    while(!game.quit){
        display(&game);
        next+=16666667;
        Uint64 now=SDL_GetTicksNS();
        if(next>now)SDL_DelayPrecise(next-now);
        else if(now-next>100000000)next=now;
    }
#endif
    if(audio)SDL_DestroyAudioStream(audio);
    if(pad)SDL_CloseGamepad(pad);
    SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);
#ifdef TEST
    SDL_DestroySurface(surface);
#endif
    SDL_DestroyWindow(window);SDL_Quit();return 0;
fail:
    fprintf(stderr,"%s\n",SDL_GetError());SDL_Quit();return 1;
}
