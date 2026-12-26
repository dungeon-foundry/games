// Exercise persistence and control edge cases in isolated, fresh processes.
#define main route_main
#include "play.c"
#undef main
static void pauseAt(int option){
    tap(START);check(mode==PAUSE,"pause");for(int i=0;i<option;i++)tap(DOWN);
    tap(PICK);
}
static void exitGame(void){
    pauseAt(7);check(!running&&!writeError,"exit");
}
static void axis(int which,int value){
    SDL_Event e={.type=SDL_EVENT_GAMEPAD_AXIS_MOTION};
    e.gaxis.axis=which;e.gaxis.value=value;
    check(SDL_PushEvent(&e),"push stick");run(1);
}
static SDL_JoystickID attachPad(const SDL_VirtualJoystickDesc *desc){
    SDL_JoystickID id=SDL_AttachVirtualJoystick(desc);run(1);
    check(id&&gamepad&&pad&&SDL_GetGamepadID(gamepad)==id,"opened virtual pad");
    return id;
}
static void padAxis(int which,int value){
    check(SDL_SetJoystickVirtualAxis(SDL_GetGamepadJoystick(gamepad),which,value),"virtual axis");
    run(1);
}
static void stickTest(void){
    int x=SDL_GAMEPAD_AXIS_LEFTX,y=SDL_GAMEPAD_AXIS_LEFTY;
    controller=1;
    check(!strcmp(faceLabel(PICK),"B")&&!strcmp(faceLabel(LIFT),"A"),"RG40XX H face labels");
    axis(SDL_GAMEPAD_AXIS_RIGHTX,32000);axis(x,12000);axis(y,-9000);
    check(!stepCount&&!pad,"ignore drift and right stick");
    axis(x,21000);axis(x,14000);axis(y,20000);
    check(g.x==20&&g.y==2&&queued<0,"one cardinal step");
    axis(y,0);button(RIGHT,1);axis(x,0);
    check(held[RIGHT]&&queued<0,"D-pad takes over without a second swing");
    axis(x,22000);button(RIGHT,0);run(1);
    check(held[RIGHT]&&queued<0,"stick takes over");
    axis(x,4000);run(20);
    check(!held[RIGHT]&&g.x==20,"release stops");
    axis(x,-24000);axis(x,0);run(cool);
    axis(y,26000);run(30);axis(y,23000);
    check(g.loot==GEM&&g.y==3,"pickup stops a held stick");
    tap(START);axis(y,21000);check(mode==PAUSE&&!menu,"pause ignores held axis");
    axis(y,0);axis(y,21000);axis(x,23000);axis(y,13500);
    button(DOWN,1);run(1);axis(y,0);button(DOWN,0);axis(x,0);
    check(menu==1,"one menu edge per diagonal and overlapping press");
    axis(y,26000);axis(y,0);axis(y,26000);axis(y,0);tap(PICK);
    check(mode==RESET,"retry chosen");tap(PICK);
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI,"0");
    SDL_SetHint(SDL_HINT_JOYSTICK_IOKIT,"0");
    SDL_SetHint(SDL_HINT_JOYSTICK_MFI,"0");
    check(SDL_InitSubSystem(SDL_INIT_GAMEPAD),"gamepad subsystem");
    SDL_VirtualJoystickDesc desc;SDL_INIT_INTERFACE(&desc);
    desc.type=SDL_JOYSTICK_TYPE_GAMEPAD;desc.naxes=SDL_GAMEPAD_AXIS_COUNT;desc.nbuttons=SDL_GAMEPAD_BUTTON_COUNT;
    SDL_JoystickID first=attachPad(&desc);
    padAxis(x,24000);check(held[RIGHT]&&g.x==20,"held before unplug");
    check(SDL_DetachVirtualJoystick(first),"unplug stick");run(1);
    check(mode==PAUSE&&!gamepad&&!pad&&!held[RIGHT]&&stick[0]<0,"paused and released on unplug");
    check(attachPad(&desc)!=first&&mode==PAUSE&&!menu&&!held[RIGHT],"new pad neutral");
    controller=0; // Keyboard can still resume while a pad is connected.
    tap(START);run(30);check(g.x==20,"no movement on resume");
    padAxis(x,25000);check(g.x==21,"fresh tilt after reconnect");
    tap(START);padAxis(x,0);padAxis(y,-25000);check(menu==7,"save selected");
    check(SDL_SetJoystickVirtualButton(SDL_GetGamepadJoystick(gamepad),SDL_GAMEPAD_BUTTON_SOUTH,true),"confirm");
    run(1);check(!running&&!writeError,"stick exit");
    puts("PASS left stick, D-pad overlap, drift, dig, pickup, pause, restart, virtual reopen and exit.");
}
static Col mapPixel(int x,int y){return pixels[y*pitch+x]&0xffffff;}
static int mapArrow(char spot){
    // The gold arrow shaft covers this pixel at both animation heights.
    int p=point(spot),x=86+12*placeX(p)+6,y=67+12*placeY(p)-13;
    return mapPixel(x,y)==GOLD;
}
static void gemRide(int back,int toggle){
    tap(back);
    check((g.loot&GEM)&&strstr(mapHint(save.site).text,"BACK THEN HOLD"),"gem ride instruction");
    // Sample the gold edge of both caps, right A or bottom B after a swap.
    int x=back==LIFT?172:160,y=back==LIFT?358:365;
    for(int on=0;on<=1;on++){
        check(mode==MAP&&hints==on,"post-gem map with and without clues");
        check(mapPixel(x,y)==GOLD&&mapPixel(x+190,y)==GOLD,"mapped Back and Hold");
        check(mapPixel(210,367)==MINT&&mapPixel(394,366)==GOLD&&mapPixel(434,360)==ROSE,"back arrow, hold dots and cabin roof");
        tap(toggle);
    }
    tap(back);check(mode==FIELD&&!lifting,"Back returns to the mine");
    button(back,1);run(35);button(back,0);run(1);
    check(mode==CABIN,"separate hold rides home");
}
static void verifySaves(const char *arg){
    if(!strcmp(arg,"stick"))stickTest();
    else if(!strcmp(arg,"basic")){
        check(!serial&&!writeError,"fresh");
        check(SDL_PauseAudioStreamDevice(audio),"pause dummy audio device");
        tap(PICK);check(g.loot==GEM&&g.y==3,"swing");
        check(sounds==1&&SDL_GetAudioStreamQueued(audio)>0,"generated geode waveform");
        run(20);
        uint32_t v=serial;
        tap(START);int t=tick;
        run(120);check(tick==t&&serial==v&&mode==PAUSE,"freeze");
        tap(DOWN);tap(PICK);check(mode==GUIDE,"guide");snap("guide");
        tap(LIFT);tap(START);
        tap(LIFT);check(mode==MAP,"tap to map");tap(PICK);check(hints,"optional clues");tap(LIFT);
        SDL_Event key={.type=SDL_EVENT_KEY_DOWN};
        key.key.scancode=SDL_SCANCODE_D;key.key.key=SDLK_Q;key.key.down=1;
        SDL_PushEvent(&key);run(1);check(g.x==20,"physical key moves immediately");
        key.type=SDL_EVENT_KEY_UP;key.key.down=0;SDL_PushEvent(&key);run(1);
        for(int i=0;i<3;i++)tap(LEFT);
        check(g.x==20,"no mash bypass");run(32);check(g.x==19,"one buffered tap");
        pauseAt(5);tap(START);
        int a=sounds;tap(LEFT);check(a==sounds&&save.quiet,"muted feedback");
        run(cool);pauseAt(5);tap(START);tap(RIGHT);run(cool);check(!save.quiet,"sound on");
        button(DOWN,1);run(26);button(DOWN,0);run(1);check(g.y==6,"hold dig");
        button(LEFT,1);run(80);button(LEFT,0);run(1);
        check(g.loot==3&&g.x==15,"pickup brakes");
        controller=1;tap(UP);check(g.tile[6][15]=='l'&&g.y==5,"climb");
        button(LIFT,1);run(3);
        button(LIFT,0); // SDL releases the button before reporting the disconnect.
        SDL_Event unplug={.type=SDL_EVENT_GAMEPAD_REMOVED};
        check(SDL_PushEvent(&unplug),"unplug");run(1);
        check(mode==PAUSE&&!pad&&!lifting&&!held[LIFT],"unplug cancels lift");
        tap(START);check(mode==FIELD&&pad,"controller resume after unplug");
        run(cool);pauseAt(6);
        check(save.swapped&&!held[PICK]&&!held[LIFT],"swap releases old mapping");
        check(!strcmp(faceLabel(PICK),"A")&&!strcmp(faceLabel(LIFT),"B"),"swap moves both printed labels");
        tap(LIFT);check(!save.swapped,"new confirm works immediately");
        tap(PICK);check(save.swapped,"swap back with South");
        tap(START);tap(LIFT);
        check(mode==FIELD&&g.y==4,"reversed button is pick");
        controller=0;pauseAt(6);tap(START);
        controller=1;pauseAt(3);
        check(SDL_PushEvent(&unplug),"unplug in prompt");run(1);
        check(mode==RESET&&menu==3,"unplug preserves restart prompt");
        tap(LIFT);check(mode==PAUSE,"cancel restart");tap(START);
        pauseAt(3);tap(PICK);check(g.loot==3&&g.y==2,"restart keeps finds");
        controller=0;
        button(RIGHT,1);run(1);SDL_Event loss={.type=SDL_EVENT_WINDOW_FOCUS_LOST};
        SDL_PushEvent(&loss);run(10);check(mode==PAUSE&&g.x==20,"focus loss");
        tap(START);run(30);check(g.x==20,"no stuck input");
        go(24,9);check(g.loot==7,"fossil");
        lift();visit(1);tap(RIGHT);run(cool);tap(LEFT);exitGame();
        printf("PASS dig, hold, brake, climb, map, pause, guide, mute, PCM queue, swap, focus, restart, travel, exit. Slot %u\n",serial);
    }else if(!strcmp(arg,"draw")){
        check(serial&&g.x==20&&g.y==2,"dirty move saved on draw failure");
        puts("PASS fatal presentation checkpoint and restart.");
    }else if(!strcmp(arg,"resume")){
        check(serial&&!recovered&&save.site==1&&save.room[0].loot==7&&g.x==19,"resumed position");
        tap(DOWN);exitGame();printf("PASS clean restart at exact position. Slot %u\n",serial);
    }else if(!strcmp(arg,"reordered")){
        check(serial&&save.site==1&&g.x==19&&g.y==4,"copied profile follows checkpoint order");
        printf("PASS copy with reversed timestamps kept newest checkpoint.\n");
    }else if(!strcmp(arg,"unreadable")){
        check(recovered&&serial&&g.y==3,"skip unreadable newest slot");
        uint32_t previous=serial;
        tap(RIGHT);exitGame();
        check(serial==previous+1,"one checkpoint around unreadable slot");
    }else if(!strcmp(arg,"restored")){
        check(!recovered&&save.site==1&&g.x==20&&g.y==3,"resume newer of equal checkpoints");
        printf("PASS one save with unreadable first slot, then restored access. Slot %u\n",serial);
    }else if(!strcmp(arg,"corrupt")){
        check(serial&&recovered&&save.site==1&&save.room[0].loot==7&&g.x==19&&g.y==3,"previous slot");
        tap(RIGHT);exitGame();printf("PASS older slot restored and damaged slot preserved. Slot %u\n",serial);
    }else if(!strcmp(arg,"both")){
        check(!serial&&recovered&&!save.site&&!g.loot,"both bad");
        tap(PICK);check(g.loot==1,"play after corruption");pauseAt(7);
        check(running&&writeError&&mode==SAVE_FAIL,"no silent quit");
        tap(DOWN);tap(PICK);check(!running&&writeError,"explicit unsaved exit");
        printf("PASS all slots protected, explicit unsaved exit.\n");
    }else if(!strcmp(arg,"readonly")){
        check(!serial&&!writeError&&!strcmp(folder,SDL_getenv("POCKET_FALLBACK_DIR")),"fallback path");
        tap(PICK);run(cool);tap(DOWN);exitGame();printf("PASS read-only primary, isolated fallback save.\n");
    }else if(!strcmp(arg,"fallback")){
        check(serial&&!writeError&&g.loot==1&&g.y==4,"fallback reload");
        exitGame();printf("PASS read-only primary, isolated fallback load.\n");
    }else if(!strcmp(arg,"nosave")){
        check(writeError&&!serial,"read-only both");tap(PICK);check(g.loot==1,"play with warning");
        snap("save-warning");pauseAt(7);
        check(running&&mode==SAVE_FAIL,"quit failed");snap("retry");tap(PICK);
        check(running&&mode==SAVE_FAIL,"retry failed");tap(LIFT);tap(START);
        check(mode==FIELD,"back to play");
        SDL_Event quit={.type=SDL_EVENT_QUIT};SDL_PushEvent(&quit);run(1);
        check(mode==SAVE_FAIL&&running,"window close failed");
        SDL_setenv_unsafe("POCKET_SAVE_DIR",SDL_getenv("HOME"),1);
        tap(PICK);check(!running&&serial&&!writeError,"successful retry");
        printf("PASS blocked exit, retry, back, close, save on retry.\n");
    }else if(!strcmp(arg,"legacy")){
        check(!serial,"empty legacy fixture");
        Record v1={.magic=V1,.serial=1};
        unsigned char *p=(unsigned char*)&v1.data;
        for(int j=0;j<MIGRATION;j++,p+=OLD_ROOM)memcpy(p,&save.room[j],OLD_ROOM);
        p[2]=1; // The old profile was muted.
        v1.check=checksum(&v1,OLD_DATA);
        char path[4200];snprintf(path,sizeof path,"%s/dawn.sav",folder);
        check(SDL_SaveFile(path,&v1,12+OLD_DATA+2),"create v1");
    }else if(!strcmp(arg,"migrated")){
        check(save.quiet&&serial>=2&&!writeError&&save.room[100].x,"legacy converted");
        printf("PASS legacy-only import and new islands exist.\n");
    }else if(!strcmp(arg,"clues")){
        // Start from the generated room plans. A melted door leaves three
        // unused ice tiles around a rescued friend.
        save.site=8;
        check(mapHint(8).tile=='s'&&strstr(mapHint(8).text,"SUN"),"ice needs sun");
        g.tile[19][3]=' ';g.tile[18][3]=' ';g.loot=PET;
        check(contains(&g,'S')&&mapHint(8).tile=='G',"spent ice clue");
        save.site=89;
        check(mapHint(89).tile=='s',"lamps need sun");
        g.sun=1;check(mapHint(89).tile=='i'&&strstr(mapHint(89).text,"LAMP"),"carrying fire");
        g.sun=0;
        for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++)
            if(g.tile[y][x]=='i')g.tile[y][x]='s';
        check(mapHint(89).tile=='G',"last lamp clue");
        save.site=65;check(mapHint(65).tile=='r',"seek rain");
        g.cargo='r';check(mapHint(65).tile=='w',"water a bud");
        enter(79);
        check(mapHint(79).tile=='m',"Lunar Seed needs the mirror before the miner-only rain");
        travel(0,0,'m');
        for(int i=0;i<3;i++){
            check(!save.bird&&mapHint(79).tile=='r',"miner can reach rain");
            travel(0,0,'r');
            if(i==2){
                check(mapHint(79).tile=='m',"only the wing-locked bud remains");
                travel(0,0,'m');check(save.bird,"switch to wings");
            }
            check(g.cargo=='r'&&mapHint(79).tile=='w',"water a reachable bud");
            travel(0,0,'w');
        }
        check(mapHint(79).tile=='p',"all buds watered, seek the pal");
        for(int d=0;d<4;d++){
            box(0,0,48,24,INK);
            pair(12,12,arrows[d]);pointer(36,12,d,GOLD);
            for(int y=0;y<24;y++)check(!memcmp(pixels+y*pitch,pixels+y*pitch+24,24*sizeof *pixels),"warning matches gate direction");
        }
        save.site=83;check(mapHint(83).tile=='u',"seek chick");
        g.cargo='u';check(mapHint(83).tile=='n',"return to nest");
        enter(96);travel(0,0,'t');tap(LIFT);tap(PICK);
        check(g.lever&&mapArrow('4')&&!mapArrow('E'),"Wake the Sea points only to the plus chick");
        tap(LIFT);travel(0,0,'u');travel(0,0,'n');
        check(mapHint(96).tile=='t',"switch before the ring chick");
        travel(0,0,'t');tap(LIFT);
        check(!g.lever&&!mapArrow('4')&&mapArrow('E'),"Wake the Sea points to the ring chick");
        enter(78);travel(0,0,'m');tap(LIFT);
        check(mapArrow('0')&&!mapArrow('E'),"Twin Mines hides the wing-locked firefly");
        puts("PASS spent ice and lamps, gated rain, chick and firefly arrows, four arrow warnings.");
    }else if(!strcmp(arg,"choice")){
        controller=1;tap(LIFT);
        check(mode==MAP&&mapPixel(434,360)!=ROSE,"no ride prompt before gem");
        tap(LIFT);tap(PICK);gemRide(LIFT,PICK);
        tap(LIFT);pauseAt(6);tap(START);gemRide(PICK,LIFT);
        controller=0;visit(1);
        check(contains(&g,'?')&&buried(3,11),"discovery");
        tap(LIFT);tap(PICK);check(!buried(3,11),"uncover with hints");tap(LIFT);
        travel(0,0,'?');check(!contains(&g,'?'),"other shortcut closed");
        pauseAt(3);tap(PICK);check(contains(&g,'?'),"new choice on restart");
        printf("PASS mapped Back then Hold, discovery, optional map clues and shortcut consequences.\n");
    }else if(!strcmp(arg,"loop")){
        check(!serial,"loop fresh");
        run(60);tap(PICK);run(60);go(15,6);go(24,9);lift();visit(1);
        while(frames<3600){
            int d=(frames/240)%4;
            int order[]={LEFT,DOWN,RIGHT,UP};
            tap(order[d]);run(low(cool,high(0,3600-frames)));
            if(blockedTime){tap((order[d]+1)%4);run(cool);}
        }
        check(save.room[0].loot==7&&save.site==1,"opening loop");
        printf("PASS opening loop, all meadow finds, lift, first branch in %d ticks.\n",frames);
    }else check(0,"unknown test");
}
int main(int argc,char **argv){
    check(argc==2&&SDL_getenv("POCKET_SAVE_DIR")!=NULL,"isolated path");
    check(boot()&&audio,"SDL dummy audio");
    check(!strcmp(SDL_GetCurrentVideoDriver(),"dummy")&&!strcmp(SDL_GetCurrentAudioDriver(),"dummy"),"offscreen");
    verifySaves(argv[1]);finish();
}
