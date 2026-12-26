#include <assert.h>
#include <time.h>
// This driver can read the playfield but controls it only with SDL events.
static int sent,source;
static int padEvents,keyEvents;
static void tiltPad(int axis,int value){
    if(pad)assert(SDL_SetJoystickVirtualAxis(SDL_GetGamepadJoystick(pad),axis,value));
    else{
        SDL_Event e={.type=SDL_EVENT_GAMEPAD_AXIS_MOTION};
        e.gaxis.axis=axis;e.gaxis.value=value;
        assert(SDL_PushEvent(&e));
    }
}
static void inject(int mask,int controller){
    const SDL_Keycode code[]={SDLK_LEFT,SDLK_RIGHT,SDLK_UP,SDLK_DOWN,SDLK_Z,SDLK_X,SDLK_RETURN,SDLK_R,SDLK_M,SDLK_ESCAPE};
    const int btn[]={SDL_GAMEPAD_BUTTON_DPAD_LEFT,SDL_GAMEPAD_BUTTON_DPAD_RIGHT,
        SDL_GAMEPAD_BUTTON_DPAD_UP,SDL_GAMEPAD_BUTTON_DPAD_DOWN,SDL_GAMEPAD_BUTTON_EAST,
        SDL_GAMEPAD_BUTTON_SOUTH,SDL_GAMEPAD_BUTTON_START,-1,-1,SDL_GAMEPAD_BUTTON_BACK};
    if(source!=controller&&sent)inject(0,source);
    if(controller==2)for(int i=0;i<2;i++){
        int dir=(mask>>(2*i))&3;
        if(dir==((sent>>(2*i))&3))continue;
        tiltPad(i?SDL_GAMEPAD_AXIS_LEFTY:SDL_GAMEPAD_AXIS_LEFTX,dir==1?-24000:dir==2?24000:0);
        padEvents++;
    }
    for(int i=controller==2?4:0;i<10;i++)if((mask^sent)&(1<<i)){
        int down=(mask>>i)&1,button=controller&&btn[i]>=0;
        if(button)padEvents++;else keyEvents++;
        if(button&&pad){
            assert(SDL_SetJoystickVirtualButton(SDL_GetGamepadJoystick(pad),btn[i],down));
            continue;
        }
        SDL_Event e={0};
        if(button){
            e.gbutton.down=down;e.gbutton.button=btn[i];
            e.type=down?SDL_EVENT_GAMEPAD_BUTTON_DOWN:SDL_EVENT_GAMEPAD_BUTTON_UP;
        }else{
            e.key.down=down;e.key.key=code[i];
            e.type=down?SDL_EVENT_KEY_DOWN:SDL_EVENT_KEY_UP;
        }
        assert(SDL_PushEvent(&e));
    }
    source=controller;sent=mask;
}
static void snap(const char *name){
    SDL_Surface *s=SDL_RenderReadPixels(renderer,NULL);
    assert(s&&s->w==640&&s->h==480);
    if(!SDL_SavePNG(s,name)){fprintf(stderr,"%s\n",SDL_GetError());exit(1);}
    SDL_DestroySurface(s);
}
static void frame(Game *g,int mask,int pad){
    inject(mask,pad);display(g);
    assert(!g->error);
    assert(g->stage>=0&&g->stage<STAGES);
    assert(g->x>=10&&g->x<310&&g->y<=FLOOR);
    assert(g->n>0&&g->n<=N);
    for(int i=0;i<g->n;i++)assert(g->veg[i].y>=TOP&&g->veg[i].y<=FLOOR);
}
static void press(Game *g,int mask,int pad){frame(g,mask,pad);frame(g,0,pad);}
static void axis(Game *g,int axis,int value){
    tiltPad(axis,value);
    display(g);
}
static SDL_VirtualJoystickDesc virtualPad(void){
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI,"0");
    SDL_SetHint(SDL_HINT_JOYSTICK_IOKIT,"0");
    SDL_SetHint(SDL_HINT_JOYSTICK_MFI,"0");
    assert(SDL_InitSubSystem(SDL_INIT_GAMEPAD));
    SDL_VirtualJoystickDesc desc;SDL_INIT_INTERFACE(&desc);
    desc.type=SDL_JOYSTICK_TYPE_GAMEPAD;desc.naxes=SDL_GAMEPAD_AXIS_COUNT;desc.nbuttons=SDL_GAMEPAD_BUTTON_COUNT;
    return desc;
}
static void reconnect(Game *g){
    SDL_VirtualJoystickDesc desc=virtualPad();
    SDL_JoystickID first=SDL_AttachVirtualJoystick(&desc);frame(g,0,1);
    assert(first&&pad&&g->pad&&SDL_GetGamepadID(pad)==first);
    // Removing a pad sends a release. It must not fire the held shot.
    int shots=g->shots;
    axis(g,SDL_GAMEPAD_AXIS_LEFTX,24000);
    assert(SDL_SetJoystickVirtualButton(SDL_GetGamepadJoystick(pad),SDL_GAMEPAD_BUTTON_EAST,true));
    frame(g,0,1);assert(g->held&&stick==R);
    assert(SDL_DetachVirtualJoystick(first));frame(g,0,1);
    assert(!pad&&!g->pad&&!g->held&&!buttons&&!axes&&!stick&&!g->prev&&g->mode==PAUSE&&g->shots==shots);
    SDL_JoystickID next=SDL_AttachVirtualJoystick(&desc);frame(g,0,1);
    assert(next&&next!=first&&pad&&g->pad&&SDL_GetGamepadID(pad)==next);
    assert(!g->menu&&!g->prev&&!g->held&&g->mode==PAUSE);
    axis(g,SDL_GAMEPAD_AXIS_LEFTY,22000);assert(g->menu==1);
    axis(g,SDL_GAMEPAD_AXIS_LEFTY,0);
    press(g,START,1);assert(g->mode==PLAY&&!g->prev&&g->shots==shots);
}
// Read the actual ink on the two gold buttons in the gameplay strip.
static void checkLetter(int x,int y,const int rows[7]){
    for(int j=0;j<7;j++){
        int row=0;
        for(int i=0;i<5;i++)row=2*row+(pixels[y+j-3][x+i-2]==pixels[0][0]);
        assert(row==rows[j]);
    }
}
static void comboTest(void){
    Game g={0};
    resume(&g,(Progress){.stage=17,.unlocked=17,.wave=4}); // 3-2, upper bug at (160,31)
    assert(g.flies);
    draw(&g);
    uint32_t bug[W],title[W];
    memcpy(bug,pixels[31],sizeof bug);
    memcpy(title,pixels[6],sizeof title);
    g.combo=2;g.comboTime=48;draw(&g);
    assert(!memcmp(bug,pixels[31],sizeof bug));
    assert(memcmp(title,pixels[6],sizeof title));
}
static void stickTest(Game *g){
    int x=SDL_GAMEPAD_AXIS_LEFTX,y=SDL_GAMEPAD_AXIS_LEFTY;
    axis(g,SDL_GAMEPAD_AXIS_RIGHTY,31000);axis(g,x,-11000);
    assert(!g->prev&&!g->pad);
    float start=g->x;
    axis(g,x,24000);axis(g,y,-22000);
    assert(g->x>start&&g->prev==(R|U));
    assert(buttoncode(SDL_GAMEPAD_BUTTON_EAST)==A&&buttoncode(SDL_GAMEPAD_BUTTON_SOUTH)==B);
    checkLetter(157,229,(int[]){14,17,17,31,17,17,17}); // A shoots
    checkLetter(77,234,(int[]){30,17,17,30,17,17,30}); // B jumps
    inject(R,1);axis(g,x,0);axis(g,y,0);assert(g->prev==R);
    axis(g,x,24000);inject(0,1);axis(g,x,12000);assert(g->prev==R);
    axis(g,x,4000);assert(!g->prev);
    frame(g,A,1);axis(g,x,24000);axis(g,x,16000);frame(g,A|R,1);
    assert(g->held&&g->route==1);
    frame(g,A,1);axis(g,x,-24000);assert(g->route==0);
    frame(g,0,1);assert(g->shots==1);
    press(g,START,1);axis(g,x,-25000);assert(g->mode==PAUSE&&!g->menu);
    axis(g,x,0);axis(g,y,20000);axis(g,x,21000);press(g,D,1);
    assert(g->menu==1);
    axis(g,y,0);axis(g,x,0);
    for(int i=0;i<2;i++){axis(g,y,25000);axis(g,y,0);}
    press(g,A,1);assert(g->mode==PLAY&&!g->shots);
    reconnect(g);
    axis(g,x,24000);assert(g->pad&&g->prev==R);
    axis(g,x,0);press(g,START,1);axis(g,y,-23000);assert(g->menu==5);
    press(g,A,1);assert(g->quit&&!g->error);
    puts("PASS left stick, D-pad overlap, drift, run, focus aim, pause, retry, virtual reopen and exit.");
}
static void saveFixture(Game *g){
    assert(!serial);
    press(g,A,0);
    for(int t=0;t<200&&!g->wave;t++)frame(g,0,0);
    assert(g->wave==1&&serial);
    loadGame(g);assert(g->wave==1);
    for(int i=1;i<=5;i++){
        frame(g,0,0);
        char file[80];snprintf(file,sizeof file,"evidence/expected%d.bmp",i);
        SDL_Surface *s=SDL_RenderReadPixels(renderer,NULL);assert(s);
        SDL_Surface *rgb=SDL_ConvertSurface(s,SDL_PIXELFORMAT_BGR24);
        assert(rgb&&SDL_SaveBMP(rgb,file));
        SDL_DestroySurface(rgb);SDL_DestroySurface(s);
    }
    SDL_Event e={.type=SDL_EVENT_QUIT};assert(SDL_PushEvent(&e));frame(g,0,0);assert(g->quit);
}
static void rawFrame(Game *g,int key){
    inject(key,0);display(g);
}
static void rawPress(Game *g,int key){rawFrame(g,key);rawFrame(g,0);}
static void requestQuit(Game *g,Uint32 type){
    SDL_Event e={.type=type};
    if(type==SDL_EVENT_KEY_DOWN){
        e.key.key=SDLK_Q;e.key.mod=SDL_KMOD_GUI;e.key.down=true;
    }
    assert(SDL_PushEvent(&e));rawFrame(g,0);
    assert(!g->quit&&g->exitPrompt&&g->dirty);
}
static void saveFailures(Game *g){
    // Put a directory in the replacement slot. Even a privileged process
    // can't atomically rename a regular file over it.
    uint32_t before=serial;
    const char *path=slots[(serial+1)%2];
    assert(remove(path)==0&&SDL_CreateDirectory(path));
    rawPress(g,MUTE);
    assert(g->dirty&&g->error&&serial==before);
    assert(rmdir(path)==0);
    for(int t=0;t<125&&g->dirty;t++)rawFrame(g,0);
    assert(!g->dirty&&!g->error&&serial==before+1);
    loadGame(g);assert(g->muted&&g->wave==1);

    path=slots[(serial+1)%2];
    assert(remove(path)==0&&SDL_CreateDirectory(path));
    rawPress(g,MUTE);
    requestQuit(g,SDL_EVENT_WINDOW_CLOSE_REQUESTED);
    requestQuit(g,SDL_EVENT_QUIT);
    snap("evidence/blocked.png");
    rawPress(g,B);assert(!g->exitPrompt&&g->mode==PAUSE);
    rawPress(g,U);rawPress(g,A);
    assert(!g->quit&&g->exitPrompt);
    rawPress(g,A);assert(g->exitPrompt==EXIT_FAILED&&g->dirty);
    rawPress(g,BACK);assert(!g->quit&&g->exitPrompt==EXIT_CONFIRM);
    snap("evidence/discard.png");
    rawPress(g,B);assert(!g->quit&&!g->exitPrompt&&g->dirty);
    requestQuit(g,SDL_EVENT_KEY_DOWN);
    rawPress(g,BACK);rawPress(g,A);
    assert(g->quit==2&&g->dirty);
    assert(rmdir(path)==0);
    loadGame(g);assert(g->muted&&!g->error);

    assert(SDL_CreateDirectory(path));
    rawPress(g,MUTE);
    requestQuit(g,SDL_EVENT_KEY_DOWN);
    assert(rmdir(path)==0);
    rawPress(g,A);
    assert(g->quit==1&&!g->dirty&&!g->error&&!g->muted);
    puts("PASS automatic retry, close, quit and Cmd-Q, cancel, discard confirmation and successful retry");
}
static void checkBytes(const char *path,const Record *expected){
    size_t n;
    void *bytes=SDL_LoadFile(path,&n);
    assert(bytes&&n==sizeof *expected&&!memcmp(bytes,expected,n));
    SDL_free(bytes);
}
static void readFailures(Game *g){
    assert(serial&&g->wave==1&&!g->muted&&g->relax&&!g->recovered);
    puts("PASS retry + quit preserved new settings on cold launch");
    for(int i=0;i<2;i++)assert(SDL_SaveFile(slots[i],"bad",3));
    loadGame(g);assert(g->recovered==2&&!serial&&!g->stage&&!g->wave);
    for(int i=0;i<2;i++)assert(remove(slots[i])==0);
    char path[4150];snprintf(path,sizeof path,"%s/bed0.sav",root);
    Record r={1,2,{.stage=15,.wave=4,.unlocked=16,.complete=2},0};
    r.check=checksum(&r);
    assert(SDL_SaveFile(path,&r,sizeof r));
    loadGame(g);assert(g->stage==15&&g->wave==5&&g->mode==REST);
    press(g,MUTE,0);checkBytes(path,&r);
    r.serial=100;r.check=checksum(&r);
    assert(SDL_SaveFile(path,&r,sizeof r));
    loadGame(g);assert(serial==3&&g->muted);
    puts("PASS both corrupt, legacy migration and independent new saves");

    Record pair[2];
    for(int i=0;i<2;i++){
        pair[i]=(Record){2,10+i,{.stage=17+4*i,.wave=4,.unlocked=21,.muted=1},0};
        pair[i].check=checksum(&pair[i]);
        assert(SDL_SaveFile(slots[i],pair+i,sizeof(Record)));
    }
    // Hide the older slot, the newer slot, both slots, then directory metadata.
    for(int mask=1;mask<=4;mask++){
        assert(access(root,W_OK)==0);
        for(int i=0;i<2;i++)if(mask&(1<<i))assert(chmod(slots[i],0000)==0);
        if(mask==4)assert(chmod(root,0000)==0);
        loadGame(g);
        assert(g->error==SAVE_LOCKED&&serial==(mask==1?11:mask==2?10:0));
        rawPress(g,MUTE);
        if(mask==4)assert(chmod(root,0700)==0);
        if(mask==2)snap("evidence/locked.png");
        if(mask!=3)for(int i=0;i<2;i++)assert(chmod(slots[i],0600)==0);
        rawPress(g,RESET);
        for(int i=0;i<125;i++)rawFrame(g,0);
        assert(g->dirty&&g->error==SAVE_LOCKED);
        requestQuit(g,SDL_EVENT_QUIT);
        assert(g->exitPrompt==EXIT_CONFIRM);
        rawPress(g,B);assert(!g->exitPrompt&&!g->quit);
        requestQuit(g,SDL_EVENT_WINDOW_CLOSE_REQUESTED);
        rawPress(g,A);assert(g->quit==2);
        if(mask==3)for(int i=0;i<2;i++)assert(chmod(slots[i],0600)==0);
        for(int i=0;i<2;i++)checkBytes(slots[i],pair+i);
        loadGame(g);assert(!g->error&&serial==11&&g->stage==21&&g->wave==4&&g->muted);
    }
    puts("PASS one/both unreadable or inaccessible directory, restored before/after quit, both slots byte-identical");
}
static void exercise(Game *g){
    comboTest();
    assert(g->stage==0&&g->wave==0&&serial==0);
    frame(g,0,0);snap("evidence/opening.png");
    press(g,A,0);
    for(int i=0;i<100&&!g->cleared;i++)frame(g,0,0);
    assert(g->kills==1&&g->banks==1);
    for(int i=0;i<8;i++)frame(g,0,0);
    snap("evidence/petals.png");
    while(!g->wave)frame(g,0,0);
    press(g,START,1);assert(g->mode==PAUSE);
    snap("evidence/guide.png");
    int tick=g->tick;
    for(int i=0;i<12;i++)frame(g,0,1);
    assert(g->tick==tick);
    press(g,D,1);press(g,A,1);assert(g->relax);
    press(g,START,1);
    press(g,MUTE,0);assert(g->muted);
    int before=sounds,shots=g->shots;
    for(int i=0;i<30;i++)frame(g,R|B,1);
    assert(g->x>100&&g->y<180&&before==sounds);
    snap("evidence/muted.png");
    press(g,A,0);press(g,A,0);assert(g->queued);
    frame(g,A|R,1);assert(g->held);
    SDL_Event e={.type=SDL_EVENT_WINDOW_FOCUS_LOST};
    assert(SDL_PushEvent(&e));frame(g,A|R,1);
    assert(!g->queued&&!g->held&&!keys&&!buttons&&!tapped&&g->mode==PAUSE);
    e=(SDL_Event){.type=SDL_EVENT_KEY_DOWN};
    e.key.key=SDLK_Z;e.key.down=e.key.repeat=true;
    assert(SDL_PushEvent(&e));frame(g,0,1);
    assert(!keys&&g->mode==PAUSE);
    press(g,START,1);
    for(int t=0;t<32;t++)frame(g,0,1);
    assert(g->shots==shots+1&&!SDL_GetAudioStreamQueued(audio)&&before==sounds);
    puts("PASS muted 640x480, focus loss while aiming and queued, clean resume");
    reconnect(g);
    press(g,RESET,0);assert(g->wave==1&&g->x==65);
    press(g,MUTE,0);
    loadGame(g);assert(!g->muted&&g->relax&&g->wave==1);
    FILE *f=fopen(slots[serial%2],"wb");assert(f);fputs("truncated",f);fclose(f);
    loadGame(g);assert(g->recovered==1&&g->muted&&g->wave==1);
    press(g,MUTE,0);
    loadGame(g);assert(!g->recovered&&!g->muted);
    press(g,START,1);press(g,U,1);press(g,A,1);assert(g->quit);
    assert(sounds>0&&padEvents&&keyEvents);
    loadGame(g);saveFailures(g);
    printf("PASS first bank, petals, pause freeze, relaxed, jump, mute, retry, resume, damaged latest > backup > repair, menu exit, %d sound buffers\n",sounds);
}
#include "play.h"
static void discardReconnect(Game g,const SDL_VirtualJoystickDesc *desc){
    // Simulate a locked checkpoint on the cards. Select opens the discard prompt.
    g.error=SAVE_LOCKED;
    inject(BACK,1);display(&g);inject(0,1);display(&g);
    assert(g.mode==REST&&g.exitPrompt==EXIT_CONFIRM&&!g.quit);
    assert(SDL_DetachVirtualJoystick(SDL_GetGamepadID(pad)));display(&g);
    assert(!pad&&!g.prev);
    SDL_JoystickID id=SDL_AttachVirtualJoystick(desc);
    SDL_Joystick *held=SDL_OpenJoystick(id);
    assert(held&&SDL_SetJoystickVirtualButton(held,SDL_GAMEPAD_BUTTON_EAST,true));
    for(int i=0;i<5;i++)display(&g);
    assert(pad&&(buttons&A)&&g.exitPrompt==EXIT_CONFIRM&&!g.quit);
    assert(SDL_SetJoystickVirtualButton(held,SDL_GAMEPAD_BUTTON_EAST,false));
    display(&g);SDL_CloseJoystick(held);
    assert(!buttons&&g.exitPrompt==EXIT_CONFIRM&&!g.quit);
    inject(A,1);display(&g);inject(0,1);display(&g);
    assert(g.quit==2&&!g.exitPrompt);
    puts("PASS held A on reconnect cannot discard, fresh A confirms");
}
static void cardTest(Game *g){
    extern int noText;
    SDL_VirtualJoystickDesc desc=virtualPad();
    SDL_JoystickID first=SDL_AttachVirtualJoystick(&desc);
    frame(g,0,1);assert(first&&pad&&g->pad);
    press(g,START,1);press(g,D,1);press(g,D,1);press(g,A,1);press(g,START,1);
    assert(g->muted&&g->mode==PLAY);
    int hush=sounds,x=SDL_GAMEPAD_AXIS_LEFTX,y=SDL_GAMEPAD_AXIS_LEFTY;
    for(int s=0;s<8;s++){
        for(int i=0;g->mode!=REST;i++){
            assert(i<6000);
            int done=g->cleared&&g->wave+1==waveCount(s);
            if(!s&&done&&g->cleared==1)axis(g,x,24000);
            frame(g,!s&&done?A|R:bot(g,0,PLAYTHROUGH),1);
        }
        int tick=g->tick;
        uint32_t saved=serial;
        if(!s){
            for(int i=0;i<120;i++)frame(g,A|R,1);
            frame(g,0,1);press(g,A,1);
            assert(g->mode==REST&&!g->menu&&!g->ready);
            axis(g,x,0);
            press(g,START,1);press(g,B,1);press(g,A|R,1);press(g,L|R,1);
            frame(g,U,1);press(g,A,1);
            assert(!g->menu&&g->mode==REST);
            press(g,R|U,1);press(g,R,1);assert(g->menu==1);
            // The previous pointer must disappear, even above the playfield.
            static uint32_t before[H][W];
            memcpy(before,pixels,sizeof before);memset(pixels,0,sizeof pixels);draw(g);
            assert(!memcmp(before,pixels,sizeof pixels));
            axis(g,y,23000);axis(g,x,-24000);assert(!g->menu);
            axis(g,x,24000);axis(g,y,0);press(g,A,1);
            assert(!g->menu&&g->mode==REST);
            axis(g,x,0);axis(g,x,23000);axis(g,y,-22000);assert(g->menu==1);
            assert(SDL_DetachVirtualJoystick(first));frame(g,0,1);
            assert(!pad&&!axes&&!stick&&g->mode==REST&&g->menu==1);
            SDL_JoystickID next=SDL_AttachVirtualJoystick(&desc);
            SDL_Joystick *replugged=SDL_OpenJoystick(next);
            assert(replugged&&SDL_SetJoystickVirtualButton(replugged,SDL_GAMEPAD_BUTTON_EAST,true));
            assert(SDL_SetJoystickVirtualAxis(replugged,x,-28000));
            for(int i=0;i<5;i++)frame(g,0,1);
            assert(next&&next!=first&&pad&&g->pad&&g->menu==1);
            assert((buttons&A)&&axes==L&&g->mode==REST);
            assert(SDL_SetJoystickVirtualButton(replugged,SDL_GAMEPAD_BUTTON_EAST,false));
            frame(g,0,1);SDL_CloseJoystick(replugged);
            press(g,A,1);assert(g->mode==REST&&g->menu==1);
            axis(g,x,0);assert(g->ready);
            axis(g,x,-22000);axis(g,x,-12000);press(g,A,1);
            assert(g->mode==REST&&!g->menu);
            axis(g,x,0);
            Uint64 start=SDL_GetTicksNS();
            for(int i=0;i<3600;i++)frame(g,0,1);
            printf("Idle choice, 3600 frames including software present, %.3f ms mean\n",(SDL_GetTicksNS()-start)/1e6/3600);
        }
        frame(g,0,1);
        int side=s%2;
        press(g,side?R:L,1);assert(g->menu==side);
        while(g->clock!=46)frame(g,0,1);
        if(!s)snap("evidence/choice.png");
        noText=1;
        for(int i=0;i<31;i++)frame(g,0,1);
        char path[80];snprintf(path,sizeof path,"evidence/quiet-%d.png",s+1);snap(path);
        noText=0;
        assert(g->mode==REST&&g->stage==s&&g->tick==tick&&serial==saved);
        if(s==2){
            Progress checkpoint=g->save;
            discardReconnect(*g,&desc);
            press(g,BACK,1);assert(g->quit);
            loadGame(g);assert(g->mode==REST&&!memcmp(&g->save,&checkpoint,sizeof checkpoint));
            press(g,A,1);assert(g->mode==REST); // Held on cold restore
        }
        unsigned kept=g->save.seed,pick=g->offers[side];
        press(g,A,1);
        assert(g->mode==PLAY&&!g->shots&&!g->held&&g->save.seed==pick&&g->save.old==kept);
        if(!s){
            snap("evidence/pickup.png");
            for(int i=0;i<21;i++)frame(g,B,1);
            frame(g,A|B,1);
            for(int i=0;i<15;i++)frame(g,B,1);
            int flying=0;
            for(int i=0;i<24;i++)flying+=g->arrow[i].life>0;
            assert(!g->pickup&&g->bloom[FORK].life&&flying==3);
            snap("evidence/gameplay.png");
            noText=1;frame(g,B,1);snap("evidence/gameplay-quiet.png");noText=0;
        }
    }
    assert(!keyEvents&&g->muted&&hush==sounds&&!SDL_GetAudioStreamQueued(audio));
    Progress checkpoint=g->save;
    loadGame(g);assert(g->stage==8&&!memcmp(&g->save,&checkpoint,sizeof checkpoint));
    puts("PASS controller-only first garden, held inputs, chords, both diagonals, re-center, reconnect, idle, mute and text-free captures");
}
static unsigned hist[10001];
static double percentile(unsigned n,double q){
    unsigned seen=0;
    for(int i=0;i<=10000;i++){seen+=hist[i];if(seen>=n*q)return i/100.0;}
    return 100;
}
static void drive(Game *g){
    const char *run=getenv("RUN");
    int real=run&&!strcmp(run,"real");
    if(run&&!strcmp(run,"stick")){stickTest(g);return;}
    if(run&&!strcmp(run,"cards")){cardTest(g);return;}
    if(run&&!strcmp(run,"fixture")){saveFixture(g);return;}
    if(run&&!strcmp(run,"cold")){readFailures(g);return;}
    if(run&&!strcmp(run,"restored")){
        assert(serial==11&&!g->error&&g->stage==21&&g->wave==4&&g->muted);
        press(g,A,0);
        for(int i=0;i<36;i++)frame(g,0,0);
        assert(g->flies&&g->shots==1&&!sounds&&!SDL_GetAudioStreamQueued(audio));
        snap("evidence/rescue-muted.png");
        puts("PASS cold launch recovered newer plot 22 wave 5, muted rescue at 640x480");
        return;
    }
    if(!run||!strcmp(run,"check")){exercise(g);return;}
    int fast=!strcmp(run,"fast");
    assert((fast||real||!strcmp(run,"full"))&&!serial&&audio);
    if(fast){
        SDL_VirtualJoystickDesc desc=virtualPad();
        assert(SDL_AttachVirtualJoystick(&desc));
        events(g);assert(pad&&g->pad);
    }
    Uint64 start=SDL_GetTicksNS(),deadline=start;
    int active=0,frames=0,pauses=0,clears=0,retries=0,shots=0,jumps=0,kills=0,hits=0,banks=0;
    int last=-1,visits[STAGES][6]={{0}},boss=0,seedMask=0,damage=0,seen[8]={0},late=0;
    int medalCount=0,idle=0,repeats=0,attempt=0,attemptIdle=0,picked=0,turns=0,targets=0;
    int repeatedInput=0,aimTicks=0,longAim=0;
    int peakFrame=0,peakStage=0,peakWave=0,peakTick=0,peakSave=0;
    int saves=0,saveFrame=0,saveStage=0,saveWave=0,longest=0,longStage=0,longWave=0;
    Uint64 total=0,max=0,maxSave=0;
    printf("SDL %s, %s video / %s audio, 640x480, %s\n",SDL_GetRevision(),SDL_GetCurrentVideoDriver(),SDL_GetCurrentAudioDriver(),real?"paced 60 Hz":"accelerated");
    for(;;){
        int playing=g->mode==PLAY&&!g->cleared;
        int s=g->stage,w=g->wave,m=g->mode;
        if(playing&&last!=s*6+w){
            last=s*6+w;visits[s][w]++;
            if(w==waveCount(s)-1&&s%8==7)boss++;
            if(!w)printf("plot %02d at %.2fs / %.2fs wall, seeds %d+%d, retries %d\n",s+1,active/60.,(SDL_GetTicksNS()-start)/1e9,g->save.seed,g->save.old,retries);
            seedMask|=1<<g->save.seed;
            fflush(stdout);
        }
        int k=bot(g,retries,fast?BANK:PLAYTHROUGH);
        int flies=g->flies,route=g->route,target=g->target;
        uint32_t saved=serial;
        int sh=g->shots,j=g->jumps,p=g->kills,b=g->banks,h=g->damage;
        Uint64 now=SDL_GetTicksNS();
        frame(g,k,fast?2:s%2);
        Uint64 dt=SDL_GetTicksNS()-now;
        if(dt>max){
            max=dt;peakFrame=frames+1;peakStage=g->stage+1;peakWave=g->wave+1;peakTick=g->tick;peakSave=saved!=serial;
        }
        if(saved!=serial){
            saves++;
            if(saveNS>maxSave){maxSave=saveNS;saveFrame=frames+1;saveStage=g->stage+1;saveWave=g->wave+1;}
        }
        total+=dt;hist[dt>100000000?10000:dt/10000]++;
        late+=dt>16666667;
        frames++;
        if(playing){
            attempt++;attemptIdle+=!k;
            aimTicks+=g->held>0;
            if(g->held>longAim)longAim=g->held;
            picked+=__builtin_popcount(flies&~g->flies);turns+=g->route!=route;
            targets+=!!(k&U)&&g->target!=target;
            shots+=g->shots-sh;jumps+=g->jumps-j;kills+=g->kills-p;banks+=g->banks-b;damage+=g->damage-h;
            if(g->comboTime==48&&g->combo>=2)hits++;
            if(g->mode==DOWN){printf("retry at plot %d wave %d\n",s+1,w+1);retries++;last=-1;repeats+=attempt;attempt=attemptIdle=0;}
            if(g->cleared){
                if(attempt>longest){longest=attempt;longStage=s+1;longWave=w+1;}
                clears++;
                if(visits[s][w]>1)repeatedInput+=attempt-attemptIdle;
                else active+=attempt-attemptIdle;
                idle+=attemptIdle;attempt=attemptIdle=0;
            }
            if(s==0&&w==0&&g->cleared)assert(g->banks>=1&&g->kills==1);
            if(g->tick>60*95){fprintf(stderr,"stall plot %d wave %d\n",s,w);abort();}
        }else pauses++;
        if(!real&&!fast){
            if(g->mode==REST&&s==2&&m==PLAY){
                snap("evidence/seed.png");
                Game again;
                loadGame(&again);
                assert(again.mode==REST&&again.stage==2&&!memcmp(g->offers,again.offers,sizeof g->offers));
            }
            if(g->mode==PLAY&&s%8==7&&w==waveCount(s)-1&&g->tick==45&&!seen[s/8]){
                assert(g->veg[0].hp&&g->veg[0].type>=GIANTVEG);
                char file[80];snprintf(file,sizeof file,"evidence/boss%d.png",s/8+1);snap(file);seen[s/8]++;
            }
            if(s==8&&w==0&&g->tick==1)snap("evidence/shield.png");
            if(s==54&&w==4&&g->tick==12)snap("evidence/rescue.png");
            if(s==35&&w==1&&g->tick==84)snap("evidence/moon.png");
            if(s==9&&w==3&&g->tick==177)snap("evidence/pods.png");
            if(s==12&&w==2&&g->tick==48)snap("evidence/dew.png");
        }
        if(real){
            deadline+=16666667;
            Uint64 end=SDL_GetTicksNS();
            if(end<deadline)SDL_DelayNS(deadline-end);
            else if(end-deadline>100000000)deadline=end;
        }
        if(g->mode==FINISH)break;
        assert(frames<400000);
    }
    double wall=(SDL_GetTicksNS()-start)/1e9;
    int distinct=0,repeated=0;
    for(int i=0;i<STAGES;i++)for(int j=0;j<6;j++)if(visits[i][j]){distinct++;repeated+=visits[i][j]-1;}
    for(int i=0;i<STAGES;i++)medalCount+=medal(g,i);
    printf("%d focus ticks, longest hold %d ticks, excluded %d retry input frames\n",aimTicks,longAim,repeatedInput);
    printf("%d medals, %d rescues, %d route changes, %d threat switches, %.3fs clear time, excluded %d no-input and %d failed frames\n",medalCount,picked,turns,targets,(active+idle+repeatedInput)/60.,idle,repeats);
    printf("peak frame %d plot %d wave %d tick %d save %d, slowest of %d saves %.3f ms frame %d plot %d wave %d, longest clear %.2fs plot %d wave %d\n",peakFrame,peakStage,peakWave,peakTick,peakSave,saves,maxSave/1e6,saveFrame,saveStage,saveWave,longest/60.,longStage,longWave);
    printf("active %.3fs, all ticks %.3fs, wall %.3fs, %d frames, %d menu/transition frames excluded\n",active/60.,frames/60.,wall,frames,pauses);
    printf("plot %d, wave %d, finish %d, unique waves %d, clears %d, repeated %d, downs %d, bosses entered %d, seed mask %x\n",g->stage+1,g->wave+1,g->mode==FINISH,distinct,clears,repeated,retries,boss,seedMask);
    printf("%d shots incl echo, %d banks, %d multi, %d jumps, %d pops, %d damage, %d key / %d pad events, %d dummy sound buffers\n",shots,banks,hits,jumps,kills,damage,keyEvents,padEvents,sounds);
    printf("update + software present ms mean %.3f p50 %.2f p95 %.2f p99 %.2f max %.3f over 16.67ms %d\n",total/1e6/frames,percentile(frames,.5),percentile(frames,.95),percentile(frames,.99),max/1e6,late);
    assert(active+idle+repeatedInput+repeats+pauses==frames);
    assert(distinct==366&&clears==distinct&&seedMask==511&&boss>=8&&picked>=301);
    if(fast)assert(padEvents&&!keyEvents);
    if(real)assert(active>=108000&&wall>=1800);
    if(!real&&!fast)snap("evidence/finish.png");
    loadGame(g);assert(g->mode==FINISH);
    press(g,A,1);assert(g->mode==MAP);
    if(!real&&!fast)snap("evidence/map.png");
    press(g,B,1);press(g,START,1);
    assert(g->quit);puts("clean exit");
}
