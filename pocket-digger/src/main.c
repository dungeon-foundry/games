#include <SDL3/SDL.h>
#ifdef __EMSCRIPTEN__
#include "browser.h"
#endif
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <stdint.h>
#include "pixels.h"
#include "sites.h"
#include "world.h"
#include "storage.h"
#include "play.h"
#include "draw.h"
#include "ui.h"

static SDL_Window *window;
static int boot(void){
    if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS))return 0;
#if !defined(TEST) && !defined(__EMSCRIPTEN__)
    if(!SDL_getenv("POCKET_OFFSCREEN"))SDL_InitSubSystem(SDL_INIT_GAMEPAD);
#endif
    screen=SDL_CreateSurface(640,480,SDL_PIXELFORMAT_ARGB8888);
    if(!screen)return 0;
    pixels=screen->pixels;pitch=screen->pitch/4;
    SDL_AudioSpec want={SDL_AUDIO_F32,1,24000};
    if(SDL_InitSubSystem(SDL_INIT_AUDIO))
        audio=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&want,NULL,NULL);
    if(audio)SDL_ResumeAudioStreamDevice(audio);
    loadGame();region=destination();
    if(save.atCabin)page(CABIN);
    if(recovered)note('!',serial?"BACKUP RESTORED":"NEW TRAIL  /  SAVES UNREADABLE",240);
    return 1;
}
static void finish(void){
    if(gamepad)SDL_CloseGamepad(gamepad);
    if(audio)SDL_DestroyAudioStream(audio);
    if(window)SDL_DestroyWindow(window);
    SDL_DestroySurface(screen);SDL_Quit();
}
static void frame(void){
    SDL_Event e;while(running&&SDL_PollEvent(&e))event(&e);
    if(running)update();
#ifdef __EMSCRIPTEN__
    pad=webPad();
#endif
    draw();
}
#ifdef __EMSCRIPTEN__
static void webTick(void){
    frame();
    if(dirty&&!writeError)checkpoint();
    SDL_Surface *out=SDL_GetWindowSurface(window);
    if(!out||!SDL_BlitSurface(screen,NULL,out,NULL)||!SDL_UpdateWindowSurface(window))abort();
    webStatus(mode==PAUSE,save.swapped,!running);
}
int main(void){
    if(!boot())return 1;
    window=SDL_CreateWindow("Pocket Digger",640,480,0);
    if(!window)return 1;
    emscripten_set_main_loop(webFrame,0,1);
}
#elif !defined(TEST)
static int drawFailure(void){
    // Respect an explicit unsaved exit even if the last presentation fails.
    if(running)checkpoint();
    finish();return 2;
}
// Feed timed SDL input only in the isolated dummy-driver launch mode.
// The shipped loop still handles every event, frame, save and exit.
static int replayInput(int frameNo){
    static int at=-1,padEvent,key,down;
    for(;;){
        if(at<0&&scanf("%d%d%d%d",&at,&padEvent,&key,&down)!=4)return 0;
        if(at>frameNo)return 1;
        if(at!=frameNo)return 0;
        SDL_Event e={0};
        if(padEvent){
            e.type=down?SDL_EVENT_GAMEPAD_BUTTON_DOWN:SDL_EVENT_GAMEPAD_BUTTON_UP;
            e.gbutton.button=key;e.gbutton.down=down;
        }else{
            e.type=down?SDL_EVENT_KEY_DOWN:SDL_EVENT_KEY_UP;
            e.key.scancode=key;e.key.down=down;
        }
        if(!SDL_PushEvent(&e))return 0;
        at=-1;
    }
}
int main(void){
    int off=SDL_getenv("POCKET_OFFSCREEN")!=NULL;
    if(off&&(!SDL_getenv("POCKET_SAVE_DIR")||!SDL_getenv("SDL_VIDEO_DRIVER")||
       strcmp(SDL_getenv("SDL_VIDEO_DRIVER"),"dummy")||!SDL_getenv("SDL_AUDIO_DRIVER")||
       strcmp(SDL_getenv("SDL_AUDIO_DRIVER"),"dummy")))return 3;
    int replay=off&&!strcmp(SDL_getenv("POCKET_OFFSCREEN"),"replay");
    if(!boot()){fprintf(stderr,"%s\n",SDL_GetError());return 1;}
    window=SDL_CreateWindow("Pocket Digger",640,480,SDL_WINDOW_RESIZABLE);
    if(!window){fprintf(stderr,"%s\n",SDL_GetError());finish();return 1;}
    SDL_SetWindowMinimumSize(window,640,480);
    Uint64 begin=SDL_GetTicksNS(),next=begin,worst=0,longest=0,last=begin;
    int frames=0,active=0,spikes=0;
    if(off)setvbuf(stdout,NULL,_IOLBF,0);
    while(running){
        Uint64 start=SDL_GetTicksNS();
        if(replay&&!replayInput(frames)){finish();return 4;}
        int old=mode,moving=cool,steps=stepCount;
        frame();
        SDL_Surface *out=SDL_GetWindowSurface(window);if(!out)return drawFailure();
        int m=low(out->w/4,out->h/3);
        SDL_Rect area={(out->w-m*4)/2,(out->h-m*3)/2,m*4,m*3};
        if(!SDL_FillSurfaceRect(out,NULL,0)||
           !SDL_BlitSurfaceScaled(screen,NULL,out,&area,SDL_SCALEMODE_NEAREST)||
           !SDL_UpdateWindowSurface(window))return drawFailure();
        Uint64 now=SDL_GetTicksNS();
        if(off){
            frames++;
            if(old==FIELD&&(moving||cool||steps!=stepCount||lifting))active++;
            if(now-start>worst)worst=now-start;
            if(now-last>longest)longest=now-last;
            if(now-last>33333333)spikes++;
            last=now;
            if(frames==1||mode!=old||!running)
                printf("frame=%d mode=%d site=%d xy=%d,%d finds=%d gems=%d hatched=%d finale=%d serial=%u error=%d active=%.3f wall=%.3f\n",
                    frames,mode,save.site,g.x,g.y,g.loot,total(GEM),save.hatched,finished(),serial,writeError,active/60.,(now-begin)/1e9);
            if(!replay&&frames==30)running=0;
        }
        next+=16666667;
        if(next>now)SDL_DelayNS(next-now);
        else if(now-next>50000000)next=now;
    }
    if(off)printf("Pocket Digger 1.1.2 %s/%s frames=%d steps=%d active=%.3f wall=%.3f maxWorkMs=%.3f maxFrameGapMs=%.3f gapsOver33ms=%d\n",
        SDL_GetCurrentVideoDriver(),SDL_GetCurrentAudioDriver(),frames,stepCount,active/60.,
        (SDL_GetTicksNS()-begin)/1e9,worst/1e6,longest/1e6,spikes);
    finish();return writeError&&off?2:0;
}
#endif
