// Use the packaged SDL2 adapter and actual controller events, without a display.
#include <assert.h>
#include <stdio.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <string.h>
#define main portMain
#include "../src/main.c"
#undef main

static SDL_Joystick *js;
static int stick, swam;

static int count(int material) {
    int n=0;
    for (int j=0;j<H;j++) for (int i=0;i<W;i++) {
        int m=game.cell[j][i];
        assert(m<=RIM);
        assert((m==RIM)==(i<2 || j<2 || i>=W-2 || j>=H-2));
        n+=m==material;
    }
    return n;
}

static void tick(void) {
    webTick();
    Point cam=camera(&game);
    assert(cam.x+game.x/128+1==160 && cam.y+game.y/128+1==120);
    assert(clear(&game,px(&game),py(&game)));
    swam+=game.wet;
}

static void drive(int n,int command) {
    int dx=!!(command&RIGHT)-!!(command&LEFT);
    int dy=!!(command&DOWN)-!!(command&UP);
    int hat=(dx<0 ? SDL_HAT_LEFT : dx ? SDL_HAT_RIGHT : 0) |
            (dy<0 ? SDL_HAT_UP : dy ? SDL_HAT_DOWN : 0);
    assert(!SDL_JoystickSetVirtualHat(js,0,stick ? 0 : hat));
    assert(!SDL_JoystickSetVirtualAxis(js,0,stick*dx*30000));
    assert(!SDL_JoystickSetVirtualAxis(js,1,stick*dy*30000));
    assert(!SDL_JoystickSetVirtualButton(js,3,!!(command&FIRE)));
    assert(!SDL_JoystickSetVirtualButton(js,4,!!(command&JET)));
    assert(!SDL_JoystickSetVirtualButton(js,5,!!(command&USE)));
    assert(!SDL_JoystickSetVirtualButton(js,6,!!(command&BRACE)));
    assert(!SDL_JoystickSetVirtualButton(js,10,!!(command&START)));
    SDL_JoystickUpdate();
    for (int i=0;i<n;i++) tick();
}

static void capture(const char *name) {
    char path[80];
    snprintf(path,sizeof path,"build/%s.argb",name);
    draw(&game,pixels,"BAYX",meter.active ? meter.fps : -1);
    assert(!SDL_UpdateTexture(texture,NULL,pixels,sizeof pixels[0]));
    assert(!SDL_RenderTexture(renderer,texture,NULL,NULL));
    static uint32_t frame[480][640];
    assert(!SDL_RenderReadPixels(renderer,NULL,SDL_PIXELFORMAT_ARGB8888,frame,sizeof frame[0]));
    for (int j=0;j<480;j++) for (int i=0;i<640;i++)
        assert((frame[j][i]&0xffffff)==(pixels[j/2][i/2]&0xffffff));
    FILE *f=fopen(path,"wb");
    assert(f && fwrite(pixels,sizeof pixels,1,f)==1 && !fclose(f));
}

static void travel(void) {
    drive(1,START); drive(1,0); drive(1,DOWN); drive(1,FIRE); drive(1,0);
}

// No warps, seeded items or direct state edits from a fresh shelf to dawn.
static void route(void) {
    dive(&game);
    swam=0;
    drive(280,RIGHT|FIRE); drive(220,DOWN|FIRE);
    assert(game.rescued==1 && game.cell[64][68]==METAL);
    assert(game.engines==1 && game.level[0][0]>=LEVEL);
    capture("lift");
    drive(92,UP|JET|FIRE); drive(60,RIGHT|FIRE); drive(120,DOWN|FIRE);
    drive(100,UP|JET|FIRE); drive(390,RIGHT|FIRE); drive(205,DOWN|FIRE);
    assert(game.rescued==7 && action(&game)==VALVE_L);
    drive(1,USE); drive(75,UP|JET|FIRE); drive(36,RIGHT|FIRE); drive(140,DOWN|FIRE);
    assert(game.valves==1 && game.level[1][0]>=LEVEL && !game.level[1][1] && game.engines==1);
    capture("sluice");
    drive(100,UP|JET|FIRE); drive(75,RIGHT|FIRE); drive(56,DOWN|FIRE);
    assert(action(&game)==VALVE_R);
    drive(1,USE); drive(75,UP|JET|FIRE);
    assert(game.valves==3 && game.engines==1);
    drive(36,LEFT|FIRE); drive(150,DOWN|FIRE);
    assert(game.engines==3);
    drive(100,UP|JET|FIRE); drive(396,RIGHT|FIRE);
    assert(py(&game)>390 && !game.cooled && !game.level[2][0]);
    drive(70,DOWN|FIRE); capture("cool");
    assert(game.cooled && game.engines==3);
    drive(80,DOWN|FIRE);
    assert(game.engines==7 && game.checkpoint==3);
    drive(100,UP|JET|FIRE); drive(50,RIGHT|FIRE); drive(130,DOWN|FIRE);
    drive(170,RIGHT|FIRE);
    assert(game.rescued==15 && game.slain);
    assert(action(&game)==REACTOR && game.mode==PLAY);
    capture("reactor");
    int rock=count(ROCK);
    drive(1,USE); drive(250,0);
    assert(game.mode==RISING && game.ascent==251);
    capture("rise");
    drive(1,START); drive(10,0);
    assert(game.mode==PAUSED && game.ascent==251);
    assert(loadGame(&game) && game.mode==RISING && game.ascent==251);
    drive(360,FIRE);
    printf("%s victory tick %u, %d wet ticks\n",stick ? "Stick" : "D-pad",game.tick,swam);
    assert(game.mode==WON && !game.winDelay && count(ROCK)<rock-1500 && swam>100);
    capture("won");
    assert(loadGame(&game) && game.mode==WON && game.rescued==15);
    drive(1,0); drive(1,FIRE);
    assert(game.mode==RETRY);
    drive(1,JET); assert(game.mode==WON);
    drive(1,FIRE); drive(1,0); drive(1,FIRE);
    assert(game.mode==PLAY && !game.engines && game.tick==0);
    drive(45,FIRE);
    assert(!game.cooldown && game.vy>=0);
    drive(1,0);
}

static void chord(void) {
    drive(1,0);
    assert(!SDL_JoystickSetVirtualButton(js,11,1));
    SDL_JoystickUpdate();
    drive(1,START);
    assert(game.mode==EXIT);
    assert(!SDL_JoystickSetVirtualButton(js,11,0));
    drive(0,0); input(); pressed=0;
}

static void heldActions(void) {
    dive(&game);
    drive(1,START);
    drive(45,FIRE); // Resume with A, then keep holding.
    assert(game.mode==PLAY && !game.cooldown);
    drive(1,FIRE|JET);
    assert(!game.cooldown && game.vy<0);
    drive(0,JET); // Release and press again within the same tick.
    drive(1,FIRE|JET);
    assert(game.cooldown);

    // Keep both actions held across pause, Start resume and recovery.
    drive(1,START|FIRE|JET);
    assert(game.mode==PAUSED);
    drive(1,FIRE|JET);
    drive(1,START|FIRE|JET);
    drive(60,FIRE|JET);
    assert(game.mode==PLAY && !game.cooldown && game.vy>=0);
    drive(1,JET); drive(1,FIRE|JET);
    assert(game.cooldown && game.vy>=0);
    drive(1,FIRE); drive(1,FIRE|JET);
    assert(game.vy<0);

    dive(&game);
    drive(1,START);
    drive(45,JET); // B backs out of Pause without boosting.
    assert(game.mode==PLAY && game.vy>=0 && py(&game)==60);
    drive(1,FIRE|JET);
    assert(game.cooldown && game.vy>=0);
    drive(1,0); drive(1,JET);
    assert(game.vy<0);
    drive(1,0);
    dive(&game);
    drive(1,START|LEFT);
    drive(1,LEFT);
    drive(1,START|LEFT);
    drive(10,LEFT);
    assert(px(&game)==102 && game.dx==1);
    drive(1,0); drive(2,LEFT);
    assert(px(&game)<102 && game.dx==-1);
    drive(1,0);
}

static void controls(void) {
    dive(&game);
    assert(!SDL_JoystickSetVirtualAxis(js,0,8500));
    SDL_JoystickUpdate(); tick();
    assert(!held());
    drive(1,BRACE|UP|RIGHT);
    assert(game.dx==1 && game.dy==-1 && game.x==102*SCALE);
    drive(1,DOWN|START);
    assert(game.mode==PAUSED);
    unsigned frozen=game.tick;
    static Game paused;
    paused=game;
    drive(5,DOWN|RIGHT);
    assert(!memcmp(&game,&paused,sizeof game));
    drive(1,0); drive(1,DOWN);
    drive(1,DOWN|LEFT);
    assert(game.choice==1);
    drive(1,0); drive(1,DOWN);
    capture("pause");
    drive(8,FIRE);
    assert(game.mode==RETRY && game.tick==frozen);
    drive(1,JET); drive(1,0);
    assert(game.mode==PAUSED && !game.choice);
    drive(1,DOWN); drive(1,0); drive(1,DOWN); drive(1,FIRE); drive(1,0); drive(1,FIRE);
    assert(!game.tick && game.mode==PLAY);
    dive(&paused);
    paused.blocked=FIRE;
    assert(!memcmp(&game,&paused,sizeof game));
    drive(45,FIRE);
    assert(!game.cooldown);
    drive(1,0); drive(1,FIRE);
    assert(game.cooldown);
    drive(1,START); drive(1,0); drive(1,UP); drive(1,FIRE);
    assert(game.mode==EXIT);
    dive(&game);
    chord();
    dive(&game);
    drive(1,START);
    assert(game.mode==PAUSED);
    chord();
    dive(&game);
    drive(1,START); drive(1,0); drive(1,DOWN); drive(1,0); drive(1,DOWN); drive(1,FIRE);
    assert(game.mode==RETRY);
    chord();
}

static int sandHeight(void) {
    int sum=0;
    for (int y=0;y<H;y++) for (int x=0;x<W;x++)
        if (game.cell[y][x]==SAND) sum+=y;
    return sum;
}

static void mining(void) {
    for (int dy=-1;dy<=1;dy++) for (int dx=-1;dx<=1;dx++) {
        if (!dx && !dy) continue;
        dive(&game);
        int x=px(&game),y=py(&game);
        for (int j=-16;j<=16;j++) for (int i=-16;i<=16;i++)
            if (abs(i)>2 || abs(j)>3) game.cell[y+j][x+i]=ROCK;
        int dir=(dx<0 ? LEFT : dx ? RIGHT : 0)|(dy<0 ? UP : dy ? DOWN : 0);
        drive(1,dir|BRACE|FIRE);
        assert(game.hit.x && game.cooldown==SWING && px(&game)==x);
        assert(clear(&game,x+dx*4,y+dy*4));
        assert(game.cell[y-dy*5][x-dx*5]==ROCK && game.cell[y+dy*12][x+dx*12]==ROCK);
        drive(SWING-1,BRACE|FIRE);
        assert(game.cooldown==1 && game.dx==dx && game.dy==dy);
        drive(1,BRACE|FIRE);
        assert(game.cooldown==SWING && px(&game)==x);
    }
    dive(&game);
    Point p=beast(&game,0);
    relocate(&game,(Point){p.x-12,p.y});
    drive(1,LEFT|BRACE|FIRE);
    drive(SWING-1,RIGHT|BRACE|FIRE);
    assert(!game.slain);
    drive(1,RIGHT|BRACE|FIRE);
    assert(game.slain&1);
}

static void physics(void) {
    dive(&game);
    int initial=count(ROCK), water=(count(WATER)-count(LAVA));
    drive(1,FIRE);
    assert(!game.mined && game.cell[60][120]==ROCK);
    drive(30,RIGHT|FIRE);
    assert(count(ROCK)<initial && (game.mined&1));

    int sand=count(SAND), level=sandHeight();
    drive(45,0);
    assert(sandHeight()>level);
    assert(count(SAND)==sand && (count(WATER)-count(LAVA))==water);
    drive(80,RIGHT|FIRE);
    assert(px(&game)>130);
    // Drain the first lake, leave its floor offscreen, then revisit the cut.
    dive(&game);
    assert(game.cell[81][194]==ROCK);
    drive(160,RIGHT|FIRE|JET);
    drive(220,DOWN|FIRE);
    assert(py(&game)>138 && game.cell[81][194]!=ROCK);
    drive(180,0);
    drive(230,UP|JET);
    assert(py(&game)<90 && game.cell[81][194]!=ROCK && (count(WATER)-count(LAVA))==water);
    // Water and sand far beyond the viewport continue to fall and exchange.
    dive(&game);
    for (int y=H-62;y<H-2;y++) {
        memset(&game.cell[y][W-40],ROCK,32);
        memset(&game.cell[y][W-39],y<H-57 ? SAND : y<H-37 ? WATER : AIR,30);
    }
    sand=count(SAND); water=(count(WATER)-count(LAVA));
    drive(100,0);
    assert(game.cell[H-3][W-25]==SAND && game.cell[H-12][W-25]==WATER);
    assert(count(SAND)==sand && (count(WATER)-count(LAVA))==water);
    // A flat seam with no alternative route. Drill a vertical shaft, then
    // climb back out with continuous thrust, even without ground contact.
    dive(&game);
    for (int y=2;y<H-2;y++) memset(&game.cell[y][2],y>=64 ? ROCK : AIR,W-4);
    drive(2*H,DOWN|FIRE);
    assert(py(&game)==H-6);
    drive(2*H,UP|JET);
    assert(py(&game)<20);

    // Pool in a closed test tank. A single swing breaks its floor.
    dive(&game);
    for (int y=2;y<H-2;y++) {
        memset(&game.cell[y][2],y==68 ? ROCK : AIR,W-4);
        if (y>=58 && y<68) memset(&game.cell[y][2],WATER,W-4);
        if (y>=12 && y<22) memset(&game.cell[y][55],SAND,32);
    }
    game.engines=7; // Synthetic tank has no springs.
    water=(count(WATER)-count(LAVA)); sand=count(SAND);
    drive(1,DOWN|FIRE);
    drive(2*H,0);
    assert(water==(count(WATER)-count(LAVA)) && sand==count(SAND));
    assert(game.cell[67][60]==SAND && game.cell[H-3][102]==WATER);
    assert(game.cell[62][102]==AIR);
    drive(1,DOWN|FIRE);
    capture("pool");
    dive(&game);
    for (int y=2;y<H-2;y++) memset(&game.cell[y][2],WATER,W-4);
    drive(90,0);
    assert(py(&game)<22);
    drive(110,DOWN);
    assert(py(&game)>32);
    // Enclose the suit with moving sand. Mining and jetting must free it.
    for (int j=2;j<H-2;j++) for (int i=2;i<W-2;i++)
        if (abs(px(&game)-i)>2 || abs(py(&game)-j)>3) game.cell[j][i]=SAND;
    drive(180,UP|FIRE|JET);
    assert(py(&game)<12);
}

static void reservoirs(void) {
    dive(&game);
    for (int j=477;j<481;j++) for (int x=609;x<673;x++)
        assert(game.cell[j][x]==LAVA);
    int balance=count(WATER)-count(LAVA);
    for (int i=0;i<3;i++) {
        Point p=engine[i];
        for (int d=-1;d<=1;d+=2) {
            // Includes the original leak at (452,288). Drill at both
            // water height and floor height from outside each tank.
            for (int shot=0;shot<2;shot++) {
                int j=shot ? 44 : i==2 ? 60 : 52;
                relocate(&game,(Point){p.x+d*28,p.y-j});
                assert(px(&game)==p.x+d*28 && py(&game)==p.y-j);
                drive(20,BRACE|FIRE|(d<0 ? RIGHT : LEFT));
            }
            for (int j=-66;j<3;j++) for (int k=23;k<=24;k++)
                assert(game.cell[p.y+j][p.x+d*k]==METAL);
            assert(game.cell[p.y-44][p.x+d*21]==ROCK);
        }
        for (int j=0;j<3;j++) for (int k=-24;k<=24;k++)
            assert(game.cell[p.y+j][p.x+k]==METAL);
    }
    travel();
    drive(600,0);
    assert(!game.engines && count(WATER)-count(LAVA)==balance);
    for (int x=609;x<673;x++)
        assert(game.cell[477][x]==LAVA && game.cell[476][x]==AIR);
}

static void returnTrip(void) {
    // The starting point is inside the return radius. A later dive on foot
    // should replace a shallow destination, even at equal depth.
    dive(&game);
    drive(1,FIRE); travel();
    assert(px(&game)==home.x && !game.trip.x);
    drive(80,RIGHT|FIRE); travel();
    assert(game.trip.x && game.trip.y<390);
    for (int i=0;i<2;i++) {
        int previous=game.trip.x;
        relocate(&game,(Point){700+i*30,404});
        int x=px(&game);
        assert(x!=previous && py(&game)==404);
        travel();
        assert(game.trip.x==x && game.trip.y==404);
    }

    // Bury every landing in the search radius. Neither the blocked point
    // nor its depth should survive a failed return and reload.
    int x=game.trip.x, y=game.trip.y;
    for (int j=-25;j<=25;j++) memset(&game.cell[y+j][x-25],SAND,51);
    assert(saveGame(&game) && loadGame(&game) && game.trip.x==x);
    travel();
    assert(px(&game)==home.x && !game.trip.x && game.timer && game.notice==RETURN_BLOCKED);
    assert(loadGame(&game) && !game.trip.x);
    drive(80,RIGHT|FIRE);
    Point fresh={px(&game),py(&game)};
    assert(fresh.y<y);
    for (int i=0;i<2;i++) {
        travel();
        assert(game.trip.x==fresh.x && game.trip.y==fresh.y);
        travel();
        assert(!game.trip.x && px(&game)==fresh.x && py(&game)==fresh.y);
    }

    // A shallow errand must keep the deeper destination.
    dive(&game);
    drive(105,RIGHT|JET|FIRE); drive(640,DOWN|FIRE);
    Point deep={px(&game),py(&game)};
    assert(deep.y>390);
    travel();
    drive(80,RIGHT|FIRE);
    assert(px(&game)>home.x+18 && gems(&game)>0);
    travel();
    assert(px(&game)==home.x && game.trip.x==deep.x && game.trip.y==deep.y);
    assert(saveGame(&game) && loadGame(&game));
    travel();
    assert(!game.trip.x && px(&game)==deep.x && py(&game)==deep.y);
}

static void campaign(void) {
    dive(&game);
    drive(800,DOWN|FIRE);
    assert(py(&game)>389 && game.notice!=HEAT);
    dive(&game);
    relocate(&game,(Point){53,416});
    game.grace=0;
    drive(20,DOWN);
    assert(game.notice==HEAT && px(&game)==home.x);
    dive(&game);
    drive(300,0);
    assert(!game.engines && !game.mined && !game.cooled && !game.slain);
    relocate(&game,reactor);
    drive(1,USE);
    assert(game.mode==PLAY && action(&game)==REACTOR);
    dive(&game);
    drive(105,RIGHT|JET|FIRE); drive(640,DOWN|FIRE);
    assert(!gems(&game) && py(&game)>390);
    int depth=py(&game);
    assert(saveGame(&game) && loadGame(&game) && py(&game)==depth);
    drive(50,DOWN|FIRE);
    assert(py(&game)>depth+30);
    travel();
    drive(1,USE); drive(1,0);
    assert(game.mode==PLAY && action(&game)==SIPHON);
    dive(&game);
    capture("sonar");
    Point pocket=vein[VEINS-1];
    assert((pixels[26+pocket.y/16][7+pocket.x/16]&0xffffff)==0x77fce0);
    relocate(&game,(Point){182,31});
    assert(!game.wet && waterInReach(&game));
    game.tank=5;
    drive(6,UP|USE|BRACE);
    assert(game.pumping==2 && !game.tank && waterInReach(&game));
    drive(1,0);
    int water=count(WATER)-count(LAVA);
    drive(12,USE|BRACE);
    assert(game.tank>50 && game.tank+count(WATER)-count(LAVA)==water);
    int pumped=game.tank;
    drive(1,0);
    relocate(&game,(Point){54,43});
    drive(30,USE|RIGHT|BRACE);
    assert(!game.tank && count(WATER)-count(LAVA)==water && pumped>0);
    // A flooded chest stays sealed until an actual cut drains it.
    dive(&game);
    relocate(&game,chest);
    drive(1,DOWN);
    assert(!game.loot && game.wet);
    drive(26,DOWN|FIRE);
    drive(140,0);
    assert(game.cell[chest.y][chest.x]==AIR);
    relocate(&game,chest);
    drive(1,0);
    assert(game.loot && gems(&game)>=3);

    // Release the hanging sand onto the third-region swimmer.
    dive(&game);
    Point p=lair[1];
    relocate(&game,(Point){p.x,p.y-7});
    drive(18,UP|FIRE|JET); drive(80,0);
    assert(game.slain&2);
    dive(&game);
    relocate(&game,beast(&game,4));
    game.grace=0; drive(1,0);
    assert(game.notice==BITE && px(&game)==home.x && game.grace);

    // Remove every drop in the mine, destroy its entire floor and refill
    // using the springs alone. A solid load of sand must not count as water.
    dive(&game);
    p=engine[0];
    for (int j=-66;j<0;j++) memset(&game.cell[p.y+j][p.x-22],j>=-16 ? SAND : AIR,45);
    drive(60,0);
    assert(!game.engines && !game.level[0][0]);
    relocate(&game,(Point){p.x,p.y-23});
    drive(80,DOWN|FIRE); drive(90,LEFT|FIRE); drive(160,RIGHT|FIRE); drive(200,0);
    assert(game.engines==1);

    // A single touching drop makes a solid, drillable crust and steam.
    dive(&game);
    game.cell[50][102]=LAVA; game.cell[49][102]=WATER;
    settle(&game);
    assert(game.cell[50][102]==ROCK && game.cell[49][102]!=WATER);
    int steam=0;
    for (int j=0;j<MOTES;j++) steam+=game.motes[j].kind==LAVA && game.motes[j].life;
    assert(steam);
    drive(1,UP|FIRE);
    assert(game.cell[50][102]!=ROCK);
    drive(1,0);
}

static void saves(void) {
    static Game saved;
    dive(&game);
    drive(160,RIGHT|FIRE|JET); drive(180,DOWN|FIRE);
    game.tank=45;
    chord();
    saved=game;
    assert(loadGame(&game));
    assert(!memcmp(game.cell,saved.cell,sizeof game.cell) && game.tank==45);
    assert(px(&game)==px(&saved) && py(&game)==py(&saved) && game.seed==saved.seed);
    // Find the slot just replaced and truncate it. Restore the older grid.
    game.tank=20;
    assert(saveGame(&game));
    char paths[2][1024];
    unsigned seq[2];
    for (int i=0;i<2;i++) {
        snprintf(paths[i],sizeof paths[i],"%s/siltwake-v2-%d.sav",getenv("XDG_DATA_HOME"),i);
        FILE *f=fopen(paths[i],"rb");
        assert(f && !fseek(f,4,SEEK_SET) && fread(&seq[i],4,1,f)==1);
        assert(!fseek(f,0,SEEK_END) && ftell(f)<60000);
        printf("slot %d: %ld bytes\n",i,ftell(f));
        assert(!fclose(f));
    }
    FILE *f=fopen(paths[seq[0]<seq[1]],"wb");
    assert(f && fputs("broken",f)>=0 && !fclose(f));
    assert(loadGame(&game) && game.tank==45 && !memcmp(game.cell,saved.cell,sizeof game.cell));
    assert(saveGame(&game));
    // The safe landing search cannot respawn inside shifted material.
    memset(&game.cell[py(&game)][px(&game)-2],SAND,5);
    assert(saveGame(&game) && loadGame(&game) && clear(&game,px(&game),py(&game)));
    char tmp[1024];
    snprintf(tmp,sizeof tmp,"%s/siltwake-v2-write.tmp",getenv("XDG_DATA_HOME"));
    assert(!mkdir(tmp,0700));
    char blocker[1100];
    snprintf(blocker,sizeof blocker,"%s/keep",tmp);
    f=fopen(blocker,"wb"); assert(f && !fclose(f));
    for (int i=0;i<2;i++) {
        game.mode=i ? RISING : PLAY;
        drive(1,START); drive(1,0); drive(1,UP);
        int choice=game.choice;
        unsigned tick=game.tick;
        assert(game.mode==PAUSED && choice==(i ? 1 : 3));
        drive(1,FIRE); drive(1,0); drive(1,FIRE); // retry while blocked
        assert(game.mode==FAILED);
        if (i) drive(1,USE);
        drive(1,JET); drive(5,0);
        assert(game.mode==PAUSED && game.choice==choice && game.tick==tick);
        assert(game.pausedFrom==(i ? RISING : PLAY));
    }
    game.mode=PLAY;
    for (int i=0;i<2;i++) {
        assert(!SDL_JoystickSetVirtualButton(js,11,1));
        SDL_JoystickUpdate();
        drive(1,START);
        assert(game.mode==FAILED && game.saveError);
        assert(!SDL_JoystickSetVirtualButton(js,11,0));
        drive(1,0);
    }
    drive(1,USE); assert(game.mode==DISCARD);
    drive(1,JET); assert(game.mode==PLAY);
    assert(!remove(blocker) && !remove(tmp));
    chord(); assert(loadGame(&game) && !game.saveError);

    // Checksum damage in both slots must survive ordinary autosaves.
    for (int i=0;i<2;i++) {
        f=fopen(paths[i],"r+b");
        assert(f && !fseek(f,-1,SEEK_END));
        int b=fgetc(f);
        assert(b!=EOF && !fseek(f,-1,SEEK_END) && fputc(b^1,f)!=EOF && !fclose(f));
    }
    assert(!loadGame(&game) && game.saveError && !saveGame(&game));
    drive(1,START); drive(1,0); drive(1,DOWN); drive(1,0); drive(1,DOWN); drive(1,FIRE);
    assert(game.mode==RETRY && !saveGame(&game));
    drive(1,0); drive(1,FIRE);
    assert(!game.saveError && loadGame(&game) && !game.mined && !game.tank);
    drive(1,0);
}

static int command(int tick,int busy) {
    if (busy) return (tick<160 ? RIGHT|JET : DOWN)|FIRE;
    return tick<100 ? LEFT|FIRE : tick<170 ? DOWN|FIRE : RIGHT|FIRE;
}

// Compare every tick against an otherwise identical full-width scan.
static void spans(int scenario) {
    static Game full;
    dive(&game);
    if (scenario<0) {
        // One outlet must wake even the far end of a sleeping lake.
        for (int y=2;y<H-2;y++) memset(&game.cell[y][2],y==68 ? ROCK :
                                      y>=58 && y<68 ? WATER : AIR,W-4);
        settle(&game);
        for (int y=2;y<H-2;y++) assert(game.left[y]>game.right[y]);
    } else {
        // A grain rests on the helmet until the diver moves out from under it.
        game.cell[56][102]=SAND;
    }
    full=game;
    for (int i=0;i<400;i++) {
        int keys=scenario<0 ? (i<80 ? DOWN|FIRE : RIGHT|FIRE|JET) : command(i,scenario);
        for (int y=2;y<H-2;y++) {
            full.left[y]=2;
            full.right[y]=W-3;
        }
        step(&game,keys,0);
        step(&full,keys,0);
        assert(!memcmp(game.cell,full.cell,sizeof game.cell));
        assert(game.seed==full.seed && game.x==full.x && game.y==full.y);
        // Before the next swing, the grain has rolled off and landed on the shelf.
        if (scenario>=0 && i==12) assert(game.cell[63][scenario ? 101 : 103]==SAND && px(&game)!=102);
    }
}

static void edges(void) {
    dive(&game);
    for (int y=2;y<H-2;y++) memset(&game.cell[y][2],AIR,W-4);
    for (int v=-1;v<=1;v++) for (int u=-1;u<=1;u++) {
        if (!u && !v) continue;
        int x=u<0 ? 4 : u ? W-5 : W/2, y=v<0 ? 5 : v ? H-6 : H/2;
        assert(clear(&game,x,y) && !clear(&game,x+u,y+v));
        game.dx=u; game.dy=v;
        for (int sub=0;sub<SCALE;sub+=127) {
            game.x=x*SCALE+sub; game.y=y*SCALE+sub;
            draw(&game,pixels,"BAYX",-1);
            assert(pixels[26+y*41/H][7+x*60/W]==0xfffff7ce);
            // Red belt and gold suit stay on the same pixels.
            assert(pixels[120][160]==0xfff84651 && pixels[119][158]==0xffdf8736);
            int varied=0, i=160+u*100,j=120+v*80;
            for (int k=1;k<30;k++) varied|=pixels[j][i]!=pixels[j+k][i];
            assert(varied);
        }
    }
    capture("rim");
}

static void timing(void) {
    presented(0);
    assert(meter.fps==-1);
    for (int i=1;i<60;i++) presented(i*1000000000ULL/60);
    assert(meter.fps==-1);
    presented(1000000000);
    assert(meter.fps==60);
    presented(1001000000); presented(1600000000); presented(1999999999);
    assert(meter.fps==60);
    presented(2600000000ULL); // Four completions in 1.6 s round to three.
    assert(meter.fps==3);
    presented(5100000000ULL);
    assert(meter.fps==0);
    dive(&game);
    drive(1,START);
    assert(!meter.active);
    drive(1,0); drive(1,START); drive(1,0);
    assert(!meter.active);
    presented(8000000000ULL);
    assert(meter.fps==-1 && !meter.frames);
}

// Exercise the production presentation path on the dummy software renderer.
static void paced(int scenario) {
    dive(&game);
    meter=(Meter){0};
    Uint64 next=SDL_GetTicksNS(),start=0;
    int n=scenario<0 ? 88 : scenario ? 400 : 180;
    for (int i=0;i<n;i++) {
        drive(0,scenario<0 ? (i>=80 ? FIRE : 0) : command(i,scenario));
        frame();
        if (!i) start=SDL_GetTicksNS();
        if (scenario==1 && i==319) capture("flood");
        next+=1000000000/60;
        Uint64 now=SDL_GetTicksNS();
        if (i<n-1 && next>now) SDL_DelayNS(next-now);
    }
    Uint64 elapsed=SDL_GetTicksNS()-start;
    assert(meter.active && meter.fps>=0);
    if (scenario==1) assert(px(&game)==198 && py(&game)>145 && game.wet);
    if (!scenario) assert(game.mined);
    if (scenario<0) capture("gameplay");
    else printf("%s paced software loop: %d intervals, %.3f s, %.2f FPS, last HUD sample %d\n",
                scenario ? "flood" : "route",n-1,elapsed/1e9,(n-1)*1e9/elapsed,meter.fps);
    drive(1,0);
}

int main(void) {
    const char *dir=getenv("XDG_DATA_HOME");
    if (!dir || !strstr(dir,"/build/siltwake/saves.") || !getenv("SDL_VIDEODRIVER") ||
        !getenv("SDL_AUDIODRIVER")) return 1;
    assert(!strcmp(getenv("SDL_VIDEODRIVER"),"dummy") && !strcmp(getenv("SDL_AUDIODRIVER"),"dummy"));
    assert(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMEPAD));
    SDL_Surface *surface=SDL_CreateSurface(640,480,SDL_PIXELFORMAT_ARGB8888);
    assert(surface);
    renderer=SDL_CreateSoftwareRenderer(surface);
    assert(renderer);
    texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,320,240);
    assert(texture && !SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST));
    int id=SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_UNKNOWN,4,16,1);
    js=SDL_JoystickOpen(id);
    assert(js);
    char map[1024];
    SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(js),map,33);
    strcat(map,strchr(getenv("PAD_MAP"),','));
    *strstr(map,"platform:Linux,")=0;
    assert(SDL_GameControllerAddMapping(map)>=0);
    pad=SDL_OpenGamepad(id);
    assert(pad);
    SDL_FlushEvents(SDL_FIRSTEVENT,SDL_LASTEVENT);
    assert(!loadGame(&game) && !game.saveError);
    timing();
    edges();
    // A tap within a single frame must still swing. Losing focus pauses.
    dive(&game);
    SDL_Event e={0};
    e.key.scancode=SDL_SCANCODE_SPACE;
    e.type=SDL_EVENT_KEY_DOWN; e.key.down=1; assert(SDL_PushEvent(&e));
    e.type=SDL_EVENT_KEY_UP; e.key.down=0; assert(SDL_PushEvent(&e));
    tick();
    assert(game.cooldown && !held());
    e.type=SDL_EVENT_WINDOW_FOCUS_LOST;
    assert(SDL_PushEvent(&e));
    tick();
    assert(game.mode==PAUSED && !meter.active);
    physics();
    for (stick=0;stick<=1;stick++) {
        mining();
        route();
        heldActions();
        controls();
    }
    stick=0;
    reservoirs();
    returnTrip();
    campaign();
    saves();
    for (int i=-1;i<=1;i++) spans(i);
    for (int i=-1;i<=1;i++) paced(i);
    SDL_CloseGamepad(pad);
    SDL_JoystickClose(js);
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(surface);
    SDL_Quit();
    puts("PASS terrain, flood, recovery, controller routes, menus, replay and exit");
}
