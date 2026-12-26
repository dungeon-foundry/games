#include "game.h"
#include <SDL3/SDL.h>
#include "local.h"
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static SDL_Window *window;
static SDL_Gamepad *pad;
static int keys,buttons,tapped;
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
        case SDL_GAMEPAD_BUTTON_START:return START;case SDL_GAMEPAD_BUTTON_BACK:return BACK;
    }
    return 0;
}
static void events(Game *g){
    SDL_Event e;
    while(SDL_PollEvent(&e)){
        int k;
        switch(e.type){
            case SDL_EVENT_WINDOW_FOCUS_LOST:
                keys=buttons=tapped=0;
                if(g->mode==PLAY)pauseGame(g);
                break;
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:case SDL_EVENT_QUIT:
                if(!g->exitPrompt)g->quit=1;
                break;
            case SDL_EVENT_KEY_DOWN:case SDL_EVENT_KEY_UP:
                k=keycode(e.key.key);
                if(e.key.down&&!e.key.repeat){
                    if(e.key.key==SDLK_Q&&(e.key.mod&SDL_KMOD_GUI)&&!g->exitPrompt)g->quit=1;
                    g->pad=0;tapped|=k;
                }
                if(e.key.down)keys|=k;else keys&=~k;
                break;
            case SDL_EVENT_GAMEPAD_ADDED:
                if(!pad){
                    pad=SDL_OpenGamepad(e.gdevice.which);
                    if(pad)g->pad=1;
                }
                break;
            case SDL_EVENT_GAMEPAD_REMOVED:
                if(pad&&e.gdevice.which==SDL_GetGamepadID(pad)){
                    SDL_CloseGamepad(pad);pad=NULL;buttons=tapped=0;
                    if(g->pad&&g->mode==PLAY)pauseGame(g);
                    g->pad=0;
                }break;
            case SDL_EVENT_GAMEPAD_BUTTON_DOWN:case SDL_EVENT_GAMEPAD_BUTTON_UP:
                k=buttoncode(e.gbutton.button);
                if(e.gbutton.down){g->pad=1;tapped|=k;buttons|=k;}else buttons&=~k;break;
        }
    }
}
#ifdef TEST
static Uint64 saveNS;
#endif
static void display(Game *g){
    events(g);
    if(!g->quit)step(g,keys|buttons|tapped);
    tapped=0;
#ifdef TEST
    Uint64 startSave=SDL_GetTicksNS();
#endif
    storeGame(g);
#ifdef TEST
    saveNS=SDL_GetTicksNS()-startSave;
#endif
    if(g->quit==1&&g->error){
        g->quit=0;g->prev=keys|buttons;
        g->exitPrompt=g->error==SAVE_LOCKED?EXIT_CONFIRM:EXIT_FAILED;
        if(g->mode==PLAY)pauseGame(g);
    }
    sound(g);
    draw(g);
    SDL_UpdateTexture(texture,NULL,pixels,W*4);
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer,texture,NULL,NULL);
    SDL_RenderPresent(renderer);
}
#ifdef TEST
#include "../tests/driver.h"
#endif
int main(void){
    Game game;
#ifdef TEST
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"dummy");
    SDL_SetHint(SDL_HINT_AUDIO_DRIVER,"dummy");
    if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO))goto fail;
    SDL_Surface *surface=SDL_CreateSurface(640,480,SDL_PIXELFORMAT_ARGB8888);
    renderer=SDL_CreateSoftwareRenderer(surface);
    if(!renderer)goto fail;
#else
    if(!SDL_Init(SDL_INIT_VIDEO))goto fail;
    if(strcmp(SDL_GetCurrentVideoDriver(),"dummy"))SDL_InitSubSystem(SDL_INIT_GAMEPAD);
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
