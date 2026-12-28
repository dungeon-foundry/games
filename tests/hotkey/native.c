// Feed the launcher's mapping through a virtual SDL controller, then run
// each handheld event loop and reload its real records. Never start audio.
#include <assert.h>
#include <SDL2/SDL.h>
static void repeatStart(SDL_JoystickID which) {
    SDL_Event e = {0};
    e.type = SDL_CONTROLLERBUTTONDOWN;
    e.cbutton.button = SDL_CONTROLLER_BUTTON_START;
    e.cbutton.which = which;
    e.cbutton.state = SDL_PRESSED;
    assert(SDL_PushEvent(&e)==1);
}
#define main unusedGameMain
#if defined(POCKET)
#include "../../pocket-digger/src/main.c"
static void pump(void){
    SDL_Event e;
    while(running && SDL_PollEvent(&e))event(&e);
}
#elif defined(GARDEN)
#include "../../monster-garden/src/main.c"
static Game g;
static void pump(void){display(&g);}
#else
#include "../../boom-caves/src/app.h"
static App app;
static void pump(){app.input();}
#endif
#undef main

static SDL_Joystick *js;
static void mapPad(const char *source){
    char guid[33],map[1024];
    SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(js),guid,sizeof guid);
    snprintf(map,sizeof map,"%s%s",guid,strchr(source,','));
    *strstr(map,"platform:Linux,")=0;
    assert(SDL_GameControllerAddMapping(map)>=0);
}
static void button(int id,int down){
    assert(SDL_JoystickSetVirtualButton(js,id,down)==0);
    SDL_JoystickUpdate();
}
static void tapStart(void){button(10,1);button(10,0);pump();pump();}
static void chord(void){
    button(11,1);
    button(10,1);
    button(11,0);
    repeatStart(SDL_JoystickInstanceID(js));
    button(10,0);
    pump();
}
static int paused(void){
#if defined(POCKET)
    return mode==PAUSE;
#elif defined(GARDEN)
    return g.mode==PAUSE;
#else
    return app.g.paused;
#endif
}
int main(int argc,char **argv){
    assert(argc==2 && !strcmp(getenv("SDL_AUDIODRIVER"),"dummy"));
    int menuCase=!strcmp(argv[1],"menu"), reward=!strcmp(argv[1],"reward");
    int failed=!strcmp(argv[1],"failed"),locked=!strcmp(argv[1],"locked");
    assert(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMEPAD));
    assert(!strcmp(SDL_GetCurrentVideoDriver(),"dummy"));
    int index=SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_UNKNOWN,4,16,1);
    assert(index>=0);
    js=SDL_JoystickOpen(index);
    assert(js);
    mapPad(getenv("MAPPER_MAP"));
    SDL_GameController *padTest=SDL_GameControllerOpen(index);
    assert(padTest);
    // Printed X is raw 6, routed to SDL Y for Cairn's arrow.
    button(6,1);
    assert(SDL_GameControllerGetButton(padTest,SDL_CONTROLLER_BUTTON_Y));
    assert(!SDL_GameControllerGetButton(padTest,SDL_CONTROLLER_BUTTON_X));
    button(6,0);
    assert(!SDL_GameControllerGetButton(padTest,SDL_CONTROLLER_BUTTON_Y));
    // Both Godot launchers route physical Menu through R3, never the stick click.
    button(15,1);assert(!SDL_GameControllerGetButton(padTest,SDL_CONTROLLER_BUTTON_RIGHTSTICK));
    button(15,0);button(11,1);
    assert(SDL_GameControllerGetButton(padTest,SDL_CONTROLLER_BUTTON_RIGHTSTICK));
    button(11,0);assert(!SDL_GameControllerGetButton(padTest,SDL_CONTROLLER_BUTTON_RIGHTSTICK));
    mapPad(getenv("PAD_MAP"));
    for(int i=0;i<3;i++){
        SDL_GameControllerButton names[]={SDL_CONTROLLER_BUTTON_BACK,SDL_CONTROLLER_BUTTON_START,SDL_CONTROLLER_BUTTON_GUIDE};
        SDL_GameControllerButtonBind bind=SDL_GameControllerGetBindForButton(padTest,names[i]);
        assert(bind.bindType==SDL_CONTROLLER_BINDTYPE_BUTTON && bind.value.button==9+i);
    }
    SDL_FlushEvents(SDL_FIRSTEVENT,SDL_LASTEVENT);
#if defined(POCKET)
    gamepad=padTest;
    loadGame();beginBoard();
    step(RIGHT);checkpoint();assert(serial==1);
#elif defined(GARDEN)
    pad=padTest;
    SDL_Surface *surface=SDL_CreateSurface(640,480,SDL_PIXELFORMAT_ARGB8888);
    renderer=SDL_CreateSoftwareRenderer(surface);
    texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,W,H);
    assert(texture);
    loadGame(&g);g.dirty=1;storeGame(&g);assert(serial==1);
#else
    app.controller=padTest;
    app.saves.directory=getenv("BOOM_CAVES_SAVE");
    app.saves.open(app.g);
    app.saves.write(app.g);assert(app.saves.serial==1);
#endif
    // Shortcut must not fire just after releasing M or while holding Select.
    button(11,1);button(11,0);
    tapStart();assert(paused());
    tapStart();assert(!paused());
    button(9,1);button(9,0);pump();
    if(paused())tapStart();
    assert(!paused());
    if(menuCase){tapStart();assert(paused());}
#if defined(POCKET)
    if(reward){save.picnic=1;beginBoard();}
    save.quiet=1;dirty=1;
    char target[4200];
    snprintf(target,sizeof target,"%s/%s",folder,names[1]);
    if(locked){
        // Hide the newer record behind a directory for one load. Restoring
        // it must not allow the older session to write into the third slot.
        checkpoint();assert(serial==2);
        char hidden[4200];snprintf(hidden,sizeof hidden,"%s/hidden",folder);
        assert(rename(target,hidden)==0&&mkdir(target,0700)==0);
        serial=0;loadGame();beginBoard();
        assert(serial==1&&readLocked&&!save.quiet);
        assert(rmdir(target)==0&&rename(hidden,target)==0);
        dirty=1;chord();pump();chord();pump();
        assert(running&&mode==SAVE_FAIL&&writeError&&serial==1);
        readLocked=0;serial=0;loadGame();
        assert(serial==2&&save.quiet&&!writeError);
        return 0;
    }
    if(failed){
        assert(mkdir(target,0700)==0);
        char other[4200];snprintf(other,sizeof other,"%s/%s",folder,names[2]);
        assert(mkdir(other,0700)==0);
        chord();pump();assert(running&&mode==SAVE_FAIL&&writeError&&serial==1);
        menu=1;chord();pump();assert(running&&mode==SAVE_FAIL&&serial==1);
        assert(rmdir(target)==0);
    }
    chord();assert(!running&&!writeError&&serial==2);
    assert(mode==(reward?PICNIC:menuCase?PAUSE:failed?SAVE_FAIL:FIELD));
    Record copy;assert(readRecord(target,&copy)>0&&copy.data.pos==44&&copy.data.quiet&&copy.data.picnic==reward);
#elif defined(GARDEN)
    if(reward){
        Progress p={0};p.wave=waveCount(0)-1;p.complete=2;p.unlocked=1;
        resume(&g,p);assert(g.mode==REST);
    }
    if(failed||locked){
        assert(mkdir(slots[0],0700)==0);
        if(locked){loadGame(&g);assert(g.error==SAVE_LOCKED);}
    }
    g.save.relax=g.relax=g.dirty=1;
    chord();
    if(failed||locked){
        assert(!g.quit&&g.exitPrompt&&serial==1);
        pump();chord();assert(!g.quit&&g.exitPrompt&&serial==1);
        assert(rmdir(slots[0])==0);
        if(locked){chord();assert(!g.quit&&serial==1);return 0;}
        g.exitPrompt=EXIT_CONFIRM;chord();
    }
    assert(g.quit==1&&serial==2&&!g.error);
    assert(g.mode==(reward?REST:menuCase||failed?PAUSE:PLAY));
    loadGame(&g);assert(g.relax&&serial==2&&(g.mode==REST)==reward);
#else
    if(reward){app.g.pause();app.g.panel=Ending;}
    if(failed||locked){
        auto path=locked?app.saves.slot(2):app.saves.directory/"grotto.tmp";
        assert(fs::create_directory(path));
        if(locked)app.saves.open(app.g);
        chord();pump();assert(!app.g.quit&&app.g.saveError&&app.saves.serial==1);
        app.g.panel=ConfirmDiscard;chord();pump();
        assert(!app.g.quit&&!app.g.discard&&app.saves.serial==1);
        assert(fs::remove(path));
        if(locked){chord();assert(!app.g.quit&&app.saves.serial==1);return 0;}
    }
    if(!menuCase&&!reward&&!failed){app.g.key(Go);assert(app.g.mode==Flying);}
    app.g.assist=true;
    chord();assert(app.g.quit&&!app.g.discard&&app.saves.serial==2);
    assert(app.g.paused==bool(menuCase||reward||failed));
    Saves fresh;fresh.directory=app.saves.directory;Game copy;fresh.open(copy);
    assert(fresh.serial==2&&copy.assist&&copy.b.shots==0);
#endif
    SDL_Quit();
    return 0;
}
