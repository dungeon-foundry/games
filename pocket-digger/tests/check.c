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
static void stickTest(void){
    int x=SDL_GAMEPAD_AXIS_LEFTX,y=SDL_GAMEPAD_AXIS_LEFTY;
    controller=1;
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
    axis(x,24000);SDL_Event unplug={.type=SDL_EVENT_GAMEPAD_REMOVED};
    check(SDL_PushEvent(&unplug),"unplug stick");run(1);
    check(mode==PAUSE&&!pad&&!held[RIGHT],"paused and released on unplug");
    tap(START);run(30);check(g.x==20,"no movement on resume");
    axis(x,25000);check(g.x==21,"fresh tilt after reconnect");
    tap(START);axis(x,0);axis(y,-25000);check(menu==7,"save selected");
    tap(PICK);check(!running&&!writeError,"stick exit");
    puts("PASS left stick, D-pad overlap, drift, dig, pickup, pause, restart, unplug and exit.");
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
        check(strstr(mapHint(8),"SUN")!=NULL,"ice needs sun");
        g.tile[19][3]=' ';g.tile[18][3]=' ';g.loot=PET;
        check(contains(&g,'S')&&!strcmp(mapHint(8),"FOLLOW G TO THE GEM"),"spent ice clue");
        save.site=89;
        check(strstr(mapHint(89),"SUN")!=NULL,"lamps need sun");
        g.sun=1;check(strstr(mapHint(89),"LAMP")!=NULL,"carrying fire");
        g.sun=0;
        for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++)
            if(g.tile[y][x]=='i')g.tile[y][x]='s';
        check(!strcmp(mapHint(89),"FOLLOW G TO THE GEM"),"last lamp clue");
        printf("PASS clues move past the last lamp and spent ice.\n");
    }else if(!strcmp(arg,"choice")){
        tap(PICK);lift();visit(1);
        check(contains(&g,'?')&&buried(3,11),"discovery");
        tap(LIFT);tap(PICK);check(!buried(3,11),"uncover with hints");tap(LIFT);
        travel(0,0,'?');check(!contains(&g,'?'),"other shortcut closed");
        pauseAt(3);tap(PICK);check(contains(&g,'?'),"new choice on restart");
        printf("PASS discovery, optional map clues and shortcut consequences.\n");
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
