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
        assert(m<=ORE);
        assert((m==RIM)==(i<2 || j<2 || i>=W-2 || j>=H-2));
        n+=m==material;
    }
    return n;
}

static int materialBalance(void) {
    return count(WATER)+game.tank-count(LAVA)-count(ORE);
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
    snprintf(path,sizeof path,"build/siltwake/%s.bmp",name);
    draw(&game,pixels,"BAYX");
    assert(!SDL_UpdateTexture(texture,NULL,pixels,sizeof pixels[0]));
    assert(!SDL_RenderTexture(renderer,texture,NULL,NULL));
    static uint32_t frame[480][640];
    assert(!SDL_RenderReadPixels(renderer,NULL,SDL_PIXELFORMAT_ARGB8888,frame,sizeof frame[0]));
    for (int j=0;j<480;j++) for (int i=0;i<640;i++)
        assert((frame[j][i]&0xffffff)==(pixels[j/2][i/2]&0xffffff));
    SDL_Surface *shot=SDL_CreateRGBSurfaceWithFormatFrom(frame,640,480,32,sizeof frame[0],SDL_PIXELFORMAT_ARGB8888);
    assert(shot && !SDL_SaveBMP(shot,path));
    SDL_FreeSurface(shot);
}

static void travel(void) {
    drive(1,START); drive(1,0); drive(1,DOWN); drive(1,FIRE); drive(1,0);
}

static int firstGoldX(void) {
    int x=336;
    while (x<504 && game.cell[59][x]!=ORE) x++;
    assert(x<504);
    return x;
}

// Flood-fill possible suit centers, without mining through any obstacles.
static void survey(void) {
    static unsigned char seen[H][W];
    static Point queue[H*W];
    static Game previous;
    uint64_t layouts[128];
    for (unsigned seed=0;seed<128;seed++) {
        dive(&game,seed);
        assert(clear(&game,102,60) && !clear(&game,102,61) && clear(&game,home.x,home.y));
        assert(count(WATER)>8000 && count(SAND)>1500 && count(LAVA)>0);
        int different=0;
        uint64_t layout=14695981039346656037ULL;
        for (int y=0;y<H;y++) for (int x=0;x<W;x++) {
            int rock=game.cell[y][x]==ROCK;
            different+=rock!=(previous.cell[y][x]==ROCK);
            layout=(layout^rock)*1099511628211ULL;
        }
        for (unsigned i=0;i<seed;i++) assert(layouts[i]!=layout);
        layouts[seed]=layout;
        if (seed) assert(different>W*H/6);
        previous=game;
        settle(&game);
        assert(!memcmp(game.cell,previous.cell,sizeof game.cell));
        memset(seen,0,sizeof seen);
        queue[0]=home;
        int n=1;
        seen[home.y][home.x]=1;
        for (int k=0;k<n;k++) for (int d=0;d<4;d++) {
            int x=queue[k].x+(int[]){1,-1,0,0}[d],y=queue[k].y+(int[]){0,0,1,-1}[d];
            if (seen[y][x]) continue;
            seen[y][x]=clear(&game,x,y) ? 1 : 2;
            if (seen[y][x]==1) queue[n++]=(Point){x,y};
        }
        assert(seen[60][102]==1 && seen[55][game.logs[0].x]==1);
        int a=firstGoldX();
        assert(game.cell[73][a]==LAVA && seen[65][a-12]==1);
        for (int row=0;row<8;row++) for (int col=0;col<8;col++) {
            int reached=0;
            for (int y=27;y<=48;y++) for (int x=61;x<=107;x++)
                reached+=seen[row*120+y][col*168+x]==1;
            assert(reached>100);
        }
    }
    puts("PASS 128 distinct layouts, stable deposits and suit paths to all 64 chambers");
}

// Pump from the first lake onto the nearby lava, then keep digging and
// pouring through successive layers. A changing grid must survive reload.
static void soak(void) {
    static Game saved;
    for (unsigned i=1;i<=24;i++) {
        unsigned seed=i*2654435761u;
        dive(&game,seed);
        int balance=materialBalance();
        relocate(&game,(Point){209,64});
        for (int t=0;t<12;t++) step(&game,USE|BRACE,t ? 0 : USE);
        assert(game.tank>50);
        relocate(&game,(Point){firstGoldX()-12,60});
        game.grace=0;
        for (int t=0;t<10;t++) step(&game,USE|BRACE|DOWN,t ? 0 : USE);
        assert(game.vents[0].life && py(&game)<60);
        if (i==1) capture("geysers");
        for (int t=0;t<2400;t++) {
            int keys=(t%600<400 ? DOWN : RIGHT|JET)|FIRE;
            step(&game,keys|(t%100<25 ? USE : 0),t%100 ? 0 : USE);
            assert(game.mode==PLAY && game.world==seed && clear(&game,px(&game),py(&game)));
        }
        assert(materialBalance()==balance);
        saved=game;
        assert(saveGame(&game) && loadGame(&game) && game.world==seed);
        assert(!memcmp(game.cell,saved.cell,sizeof game.cell));
        assert(!memcmp(game.logs,saved.logs,sizeof game.logs));
    }
    puts("PASS 24 pumped vents, 57600 mining and flood ticks, material balance and reload");
}

static void route(void) {
    dive(&game,42);
    int balance=materialBalance(),rock=count(ROCK);
    swam=0;
    drive(160,RIGHT|FIRE|JET);
    drive(240,DOWN|FIRE);
    assert(game.mode==PLAY && swam && py(&game)>120 && count(ROCK)<rock);
    assert(materialBalance()==balance);
    drive(280,UP|JET|FIRE);
    assert(py(&game)<20);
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
    dive(&game,42);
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

    dive(&game,42);
    drive(1,START);
    drive(45,JET); // B backs out of Pause without boosting.
    assert(game.mode==PLAY && game.vy>=0 && py(&game)==60);
    drive(1,FIRE|JET);
    assert(game.cooldown && game.vy>=0);
    drive(1,0); drive(1,JET);
    assert(game.vy<0);
    drive(1,0);
    dive(&game,42);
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
    dive(&game,42);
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
    assert(game.mode==NEW_WORLD && game.tick==frozen);
    drive(1,JET); drive(1,0);
    assert(game.mode==PAUSED && !game.choice);
    drive(1,DOWN); drive(1,0); drive(1,DOWN); drive(1,FIRE); drive(1,0); drive(1,FIRE);
    assert(game.mode==PAUSED && game.world==42); // Cancel is the default.
    drive(1,DOWN); drive(1,0); drive(1,DOWN); drive(1,FIRE); drive(1,0);
    drive(1,RIGHT); capture("confirm"); drive(1,FIRE);
    assert(!game.tick && game.mode==PLAY);
    assert(game.world!=42);
    dive(&paused,game.world);
    paused.blocked=FIRE;
    assert(!memcmp(&game,&paused,sizeof game));
    drive(45,FIRE);
    assert(!game.cooldown);
    drive(1,0); drive(1,FIRE);
    assert(game.cooldown);
    drive(1,START); drive(1,0); drive(1,UP); drive(1,FIRE);
    assert(game.mode==EXIT);
    dive(&game,42);
    chord();
    dive(&game,42);
    drive(1,START);
    assert(game.mode==PAUSED);
    chord();
    dive(&game,42);
    drive(1,START); drive(1,0); drive(1,DOWN); drive(1,0); drive(1,DOWN); drive(1,FIRE);
    assert(game.mode==NEW_WORLD);
    chord();
}

static void mining(void) {
    for (int dy=-1;dy<=1;dy++) for (int dx=-1;dx<=1;dx++) {
        if (!dx && !dy) continue;
        dive(&game,42);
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
}

static void physics(void) {
    int sand,water;
    // Water and sand far beyond the viewport continue to fall and exchange.
    dive(&game,42);
    for (int y=H-62;y<H-2;y++) {
        memset(&game.cell[y][W-40],ROCK,32);
        memset(&game.cell[y][W-39],y<H-57 ? SAND : y<H-37 ? WATER : AIR,30);
    }
    sand=count(SAND); water=materialBalance();
    drive(100,0);
    assert(game.cell[H-3][W-25]==SAND && game.cell[H-12][W-25]==WATER);
    assert(count(SAND)==sand && materialBalance()==water);
    // A flat seam with no alternative route. Drill a vertical shaft, then
    // climb back out with continuous thrust, even without ground contact.
    dive(&game,42);
    for (int y=2;y<H-2;y++) memset(&game.cell[y][2],y>=64 ? ROCK : AIR,W-4);
    drive(2*H,DOWN|FIRE);
    assert(py(&game)==H-6);
    drive(2*H,UP|JET);
    assert(py(&game)<20);

    // Pool in a closed test tank. A single swing breaks its floor.
    dive(&game,42);
    for (int y=2;y<H-2;y++) {
        memset(&game.cell[y][2],y==68 ? ROCK : AIR,W-4);
        if (y>=58 && y<68) memset(&game.cell[y][2],WATER,W-4);
        if (y>=12 && y<22) memset(&game.cell[y][55],SAND,32);
    }
    water=materialBalance(); sand=count(SAND);
    drive(1,DOWN|FIRE);
    drive(2*H,0);
    assert(water==materialBalance() && sand==count(SAND));
    // The outlet now carries sand with the water into the lower pool.
    int downstream=0;
    for (int x=2;x<W-2;x++) downstream+=game.cell[H-3][x]==SAND;
    assert(game.cell[67][60]==SAND && downstream && game.cell[H-6][102]==WATER);
    assert(game.cell[62][102]==AIR);
    drive(1,DOWN|FIRE);
    capture("pool");
    dive(&game,42);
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

static void returnTrip(void) {
    // The starting point is inside the return radius. A later dive on foot
    // should replace a shallow destination, even at equal depth.
    dive(&game,42);
    drive(1,FIRE); travel();
    assert(px(&game)==home.x && !game.trip.x);
    drive(80,RIGHT|FIRE); travel();
    assert(game.trip.x && game.trip.y<390);
    for (int i=0;i<2;i++) {
        int previous=game.trip.x;
        for (int j=400;j<410;j++) memset(&game.cell[j][695+i*30],AIR,11);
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
    dive(&game,42);
    drive(105,RIGHT|JET|FIRE); drive(640,DOWN|FIRE);
    Point deep={px(&game),py(&game)};
    assert(deep.y>390);
    travel();
    drive(80,RIGHT|FIRE);
    assert(px(&game)>home.x+18);
    travel();
    assert(px(&game)==home.x && game.trip.x==deep.x && game.trip.y==deep.y);
    assert(saveGame(&game) && loadGame(&game));
    travel();
    assert(!game.trip.x && px(&game)==deep.x && py(&game)==deep.y);
}

static void interactions(void) {
    dive(&game,42);
    relocate(&game,(Point){209,64});
    assert(game.wet && waterInReach(&game));
    int water=count(WATER);
    drive(12,USE|BRACE);
    assert(game.tank>50 && game.tank+count(WATER)==water);
    drive(1,0);
    relocate(&game,home);
    drive(30,USE|RIGHT|BRACE);
    assert(!game.tank && count(WATER)==water);
    drive(1,0);

    // Heat returns the suit without rebuilding the cave.
    dive(&game,42);
    drive(1,DOWN|FIRE);
    game.cell[py(&game)+4][px(&game)]=LAVA;
    memset(&game.cell[py(&game)+5][px(&game)-1],ROCK,3);
    drive(1,0);
    assert(game.notice==HEAT && px(&game)==home.x && game.grace);
    assert(game.cell[64][103]==AIR && game.world==42 && game.mode==PLAY);
    assert(loadGame(&game) && game.cell[64][103]==AIR && game.world==42);

    // A single touching drop makes a solid, drillable crust and steam.
    dive(&game,42);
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

static void box(int x,int y,int w,int h,int m) {
    for (int j=0;j<h;j++) memset(&game.cell[y+j][x],m,w);
}

// A level, supported bed cannot slide on its own. Open a one-cell lip.
static void erosion(void) {
    dive(&game,42);
    box(130,30,80,74,ROCK);
    box(136,40,25,25,WATER);
    box(136,65,25,1,SAND);
    box(162,40,42,60,AIR);
    int sand=count(SAND),water=count(WATER);
    for (int i=0;i<80;i++) {
        settle(&game);
        for (int x=136;x<=160;x++) assert(game.cell[65][x]==SAND);
    }
    game.cell[64][161]=AIR;
    game.left[64]=160; game.right[64]=162;
    settle(&game);
    assert(game.cell[65][160]==WATER && game.cell[64][164]==SAND);
    for (int i=0;i<800;i++) settle(&game);
    assert(count(SAND)==sand && count(WATER)==water);
    int bank=0;
    for (int x=162;x<=203;x++) bank+=game.cell[99][x]==SAND;
    assert(bank && game.cell[65][160]!=SAND);
    for (int y=2;y<H-2;y++) assert(game.left[y]>game.right[y]);
}

// The new contact must react on the next tick, without a reload or full scan.
static void contactWake(void) {
    const Point sides[]={{0,-1},{0,1},{-1,0},{1,0}};
    for (int i=0;i<4;i++) {
        dive(&game,42);
        box(156,62,8,7,ROCK);
        int x=160+sides[i].x,y=65+sides[i].y;
        game.cell[y][x]=LAVA;
        game.cell[65][160]=AIR;
        if (!i) {
            // #W#L# over #WW.#. Water spreads under the lava from the left.
            game.cell[64][158]=game.cell[65][158]=game.cell[65][159]=WATER;
        } else game.cell[64][160]=WATER;
        settle(&game);
        assert(game.cell[65][160]==WATER && game.cell[y][x]==LAVA);
        settle(&game);
        assert(game.cell[y][x]==ROCK && game.vents[0].life);
        settle(&game);
        for (int j=2;j<H-2;j++) assert(game.left[j]>game.right[j]);
    }
}

static void risingDeck(void) {
    for (int d=1;d>=-1;d--) for (int down=0;down<=1;down++) {
        dive(&game,42);
        Point *log=&game.logs[0];
        int x=log->x;
        box(x-14,35,29,46,ROCK);
        box(x-13,36,27,22,AIR);
        box(x-13,58,27,22,WATER);
        relocate(&game,(Point){x+d*(HALF_LOG+2),54});
        if (d<0) game.x+=SCALE-1;
        game.y+=SCALE/2;
        game.vy=200;
        step(&game,(d>0 ? LEFT : d<0 ? RIGHT : 0)|(down ? DOWN : 0),0);
        assert(log->y==58 && px(&game)==x+d*(HALF_LOG+1));
        if (down) assert(py(&game)>54 && !game.grounded);
        else assert(py(&game)==54 && game.grounded && !game.vy);
    }
    // A rider under a low ceiling must be allowed to slip below the deck.
    dive(&game,42);
    int x=game.logs[0].x;
    relocate(&game,(Point){x,55});
    box(x-10,51,21,1,ROCK);
    box(x-10,58,21,1,WATER);
    step(&game,0,0);
    assert(game.logs[0].y==58 && py(&game)==55 && clear(&game,x,55));
}

static void deckApex(void) {
    for (int vy=-9;vy>=-27;vy-=18) {
        dive(&game,42);
        Point *log=&game.logs[0];
        relocate(&game,(Point){log->x,54});
        box(log->x-10,58,21,1,WATER);
        game.y+=252;
        game.vy=vy;
        step(&game,0,0);
        assert(log->y==58);
        if (vy==-9) assert(game.y==54*SCALE && game.grounded && !game.vy);
        else assert(game.vy==-9 && !game.grounded);
    }
}

static void separateVents(int right,int blocked) {
    dive(&game,42);
    box(140,32,60,50,AIR);
    box(153,32,1,50,ROCK);
    game.cell[75][150]=LAVA;
    game.cell[74][150]=WATER;
    box(154,75,right,1,LAVA);
    box(154,74,right,1,WATER);
    if (blocked) {
        box(140,79,blocked,1,ROCK);
        box(140,80,blocked,1,LAVA);
        box(140,81,blocked,1,WATER);
    }
    relocate(&game,(Point){150,68});
    step(&game,0,0);
    assert(game.cell[75][150]==ROCK);
    for (int i=0;i<right;i++) assert(game.cell[75][154+i]==ROCK);
    for (int i=0;i<blocked;i++) assert(game.cell[80][140+i]==ROCK);
    assert(game.vy<0 && steamAt(&game,156,68,3));
    Vent saved[VENTS];
    memcpy(saved,game.vents,sizeof saved);
    assert(saveGame(&game) && loadGame(&game));
    assert(!memcmp(saved,game.vents,sizeof saved));
    // A newer burst farther away must not cut off either shaft.
    box(180,75,VENTS,1,LAVA);
    box(180,74,VENTS,1,WATER);
    step(&game,0,0);
    assert(game.vy<0);
    assert(steamAt(&game,150,68,3) && steamAt(&game,156,68,3));
    relocate(&game,(Point){156,68});
    step(&game,0,0);
    assert(game.vy<0);
}

// Fill every slot across the wall first. A deeper source can lift the diver
// even though every other reaction is closer, including a covered one.
static void saturatedLift(void) {
    dive(&game,42);
    box(140,32,40,70,AIR);
    box(153,32,1,70,ROCK);
    box(154,75,VENTS,1,LAVA);
    box(154,74,VENTS,1,WATER);
    game.cell[79][146]=ROCK;
    game.cell[80][146]=LAVA;
    game.cell[81][146]=WATER;
    game.cell[100][150]=LAVA;
    game.cell[99][150]=WATER;
    relocate(&game,(Point){150,68});
    step(&game,0,0);
    assert(game.vy<0 && game.cell[80][146]==ROCK && game.cell[100][150]==ROCK);
    for (int i=0;i<VENTS;i++) assert(game.vents[i].life && plume(&game,&game.vents[i]));
}

static void pumpCorners(void) {
    dive(&game,42);
    game.cell[56][106]=WATER;
    game.cell[55][106]=game.cell[57][106]=game.cell[56][105]=game.cell[56][107]=ROCK;
    step(&game,USE,USE);
    assert(!game.tank && !waterInReach(&game) && game.cell[56][106]==WATER);
    game.cell[56][105]=AIR;
    step(&game,USE,0);
    assert(game.tank==1);

    // The diagonal nozzle must stop before a sealed chamber.
    dive(&game,42);
    box(106,32,24,32,ROCK);
    box(102,32,4,25,ROCK);
    box(102,57,4,4,AIR);
    box(106,32,24,25,AIR);
    game.tank=10;
    step(&game,UP|RIGHT|USE|BRACE,USE);
    assert(!game.tank);
    for (int y=32;y<=56;y++) for (int x=106;x<130;x++) assert(game.cell[y][x]==AIR);

    // The spray around a straight nozzle also traces diagonal paths.
    dive(&game,42);
    game.cell[39][98]=game.cell[41][98]=game.cell[40][97]=game.cell[40][99]=ROCK;
    game.tank=1;
    step(&game,UP|USE|BRACE,USE);
    assert(!game.tank && game.cell[40][98]==AIR);
}

static void steamPixels(void) {
    static uint32_t dry[240][320];
    for (int d=-1;d<=1;d+=2) {
        dive(&game,42);
        box(137,35,27,45,AIR);
        box(150+d,35,1,45,ROCK);
        box(137,52,27,1,ROCK);
        game.cell[75][150]=LAVA;
        game.cell[74][150]=WATER;
        settle(&game);
        int visible=0;
        for (int t=0;t<36;t++) {
            Point cam=camera(&game);
            draw(&game,pixels,"BAYX");
            // Compare against the same frame without the plume or its initial spray.
            Vent vent=game.vents[0];
            Mote spray[MOTES];
            memcpy(spray,game.motes,sizeof spray);
            memset(game.motes,0,sizeof game.motes);
            game.vents[0].life=0;
            draw(&game,dry,"BAYX");
            game.vents[0]=vent;
            memcpy(game.motes,spray,sizeof spray);
            for (int j=46*2;j<77*2;j++) for (int i=140*2;i<161*2;i++) {
                int a=cam.x+i,b=cam.y+j;
                if (pixels[b][a]==dry[b][a]) continue;
                assert((i/2-150)*d<=0 && j/2>52 && j/2<75);
                visible++;
            }
            step(&game,0,0);
        }
        assert(visible);
    }
}

static void meltResume(void) {
    static Game resumed;
    for (int d=1;d>=-1;d-=2) {
        dive(&game,42);
        box(140,58,21,5,ROCK);
        game.cell[59][150]=LAVA;
        game.cell[60][150]=AIR;
        for (int i=1;i<=5;i++) game.cell[60][150+d*i]=ORE;
        settle(&game);
        assert(game.cell[60][150]==LAVA);
        assert(saveGame(&game) && loadGame(&resumed));
        for (int t=1;t<=6;t++) {
            settle(&game);
            settle(&resumed);
            assert(!memcmp(game.cell,resumed.cell,sizeof game.cell) && game.seed==resumed.seed);
            for (int i=1;i<=5;i++) assert(game.cell[60][150+d*i]==(i<=t ? LAVA : ORE));
        }
    }
}

static void meltCool(void) {
    for (int d=-1;d<=1;d+=2) {
        dive(&game,42);
        box(147,58,7,6,ROCK);
        game.cell[60][150-d]=WATER;
        game.cell[60][150]=ORE;
        game.cell[60][150+d]=LAVA;
        game.cell[61][150]=game.cell[61][150+d]=AIR;
        settle(&game);
        assert(game.cell[60][150]==ROCK && game.cell[60][150-d]==AIR);
        assert(game.cell[61][150+d]==LAVA && game.vents[0].life);
    }
}

static void sealedCorners(void) {
    const int materials[]={ORE,SAND,WATER,LAVA};
    for (int d=-1;d<=1;d+=2) for (int i=0;i<4;i++) {
        dive(&game,42);
        box(147,58,7,6,ROCK);
        game.cell[60][150]=materials[i];
        game.cell[61][150+d]=AIR;
        settle(&game);
        assert(game.cell[60][150]==materials[i] && game.cell[61][150+d]==AIR);
        game.cell[60][150+d]=AIR;
        game.left[60]=149; game.right[60]=151;
        settle(&game);
        assert(game.cell[61][150+d]==materials[i]);
    }
}

static void steamWall(void) {
    for (int d=-1;d<=1;d+=2) {
        dive(&game,42);
        box(140,32,21,50,AIR);
        box(150+d,32,1,50,ROCK);
        game.vents[0]=(Vent){150,75,STEAM};
        int x=150+d*4;
        relocate(&game,(Point){x,60});
        assert(px(&game)==x);
        game.grace=0;
        step(&game,0,0);
        assert(game.vy>0); // No lift across the divider.
        box(x-3,65,7,1,ROCK);
        game.cell[64][x+d*2]=LAVA;
        step(&game,0,0);
        assert(game.notice==HEAT && atHome(&game));
        box(150+d,57,1,7,AIR);
        relocate(&game,(Point){x,60});
        game.grace=0;
        step(&game,0,0);
        assert(game.vy<0 && px(&game)==x); // An opening admits the plume.
    }
}

static void rafting(void) {
    dive(&game,42);
    Point *log=&game.logs[0];
    int x=log->x;
    assert(log->y==59 && game.cell[59][x]==WATER);
    relocate(&game,(Point){x,50});
    drive(25,0);
    assert(py(&game)==55 && game.grounded);
    capture("log");
    drive(24,DOWN);
    assert(py(&game)>59);
    drive(20,JET);
    assert(py(&game)<55);
    drive(1,0);

    // Enclose a water column, then raise and lower its surface.
    dive(&game,42);
    box(x-14,21,29,60,ROCK);
    box(x-13,22,27,37,AIR);
    box(x-13,59,27,21,WATER);
    relocate(&game,(Point){x,55});
    box(x-13,46,27,13,WATER);
    drive(13,0);
    assert(log->y==46 && py(&game)==42 && game.grounded);
    assert(saveGame(&game) && loadGame(&game) && log->y==46 && py(&game)==42);
    box(x-13,46,27,21,AIR);
    drive(21,0);
    assert(log->y==67 && py(&game)==63 && game.grounded);
    box(x-13,25,27,42,WATER);
    drive(50,0);
    assert(log->y==25 && clear(&game,x,py(&game)));
    drive(32,DOWN);
    assert(py(&game)>log->y);
    drive(1,0);
}

static void foundry(void) {
    dive(&game,42);
    int a=firstGoldX();
    assert(game.cell[73][a]==LAVA);
    int lava=count(LAVA),gold=count(ORE);
    relocate(&game,(Point){a-12,65});
    capture("gold");
    drive(1,RIGHT|BRACE|FIRE);
    drive(3,JET);
    assert(saveGame(&game) && loadGame(&game));
    drive(24,JET);
    int melted=gold-count(ORE);
    assert(melted>0 && count(LAVA)==lava+melted);
    drive(200,0);
    assert(count(LAVA)+count(ORE)==lava+gold && game.mode==PLAY);

    // A straight cut from atop the gold can also reach the support.
    dive(&game,42);
    relocate(&game,(Point){a+2,55});
    drive(1,DOWN|FIRE); drive(20,JET);
    assert(count(ORE)<gold && count(LAVA)+count(ORE)==lava+gold);
    drive(1,0);

    // A single grain lands, melts, then flows out through an open side.
    dive(&game,42);
    box(160,28,60,72,ROCK);
    box(161,29,58,70,AIR);
    game.cell[60][179]=ORE;
    game.cell[70][179]=LAVA;
    box(178,71,3,1,ROCK);
    lava=count(LAVA);
    drive(120,0);
    assert(count(LAVA)==lava+1 && game.cell[70][179]==LAVA);
    int spilled=0;
    for (int i=161;i<219;i++) spilled+=game.cell[98][i]==LAVA;
    assert(spilled==1);
    // A sealed vertical seam melts all the way up without needing an outlet.
    dive(&game,42);
    box(150,39,3,23,ROCK);
    box(151,40,1,20,ORE);
    game.cell[60][151]=LAVA;
    lava=count(LAVA);
    drive(35,0);
    assert(game.cell[40][151]==LAVA && count(LAVA)==lava+20);

    // Flow cannot outrun a side contact, even with open space underneath.
    dive(&game,42);
    box(145,42,10,10,AIR);
    game.cell[44][150]=LAVA; game.cell[44][151]=WATER;
    drive(1,0);
    assert(game.cell[44][150]==ROCK && game.cell[44][151]==AIR);

    // A water drop forms a solid vent, even after reloading mid-plume.
    dive(&game,42);
    memset(game.logs,0,sizeof game.logs);
    box(155,20,90,75,AIR);
    game.cell[75][195]=LAVA; game.cell[74][195]=WATER;
    relocate(&game,(Point){195,68});
    drive(1,0);
    assert(game.vy<0 && game.cell[75][195]==ROCK && game.vents[0].life==STEAM);
    assert(saveGame(&game) && loadGame(&game) && game.vents[0].life==STEAM);
    drive(17,0); capture("steam");
    assert(py(&game)<55 && game.vy<0);
    drive(STEAM+60,0);
    assert(!game.vents[0].life && py(&game)==71);
    drive(1,DOWN|FIRE);
    assert(game.cell[75][195]==AIR);
    drive(1,0);
}

static void saves(void) {
    static Game saved;
    dive(&game,42);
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
        snprintf(paths[i],sizeof paths[i],"%s/siltwake-v3-%d.sav",getenv("XDG_DATA_HOME"),i);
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
    snprintf(tmp,sizeof tmp,"%s/siltwake-v3-write.tmp",getenv("XDG_DATA_HOME"));
    assert(!mkdir(tmp,0700));
    char blocker[1100];
    snprintf(blocker,sizeof blocker,"%s/keep",tmp);
    f=fopen(blocker,"wb"); assert(f && !fclose(f));
    for (int i=0;i<2;i++) {
        game.mode=PLAY;
        drive(1,START); drive(1,0); drive(1,UP);
        int choice=game.choice;
        unsigned tick=game.tick;
        assert(game.mode==PAUSED && choice==3);
        drive(1,FIRE); drive(1,0); drive(1,FIRE); // retry while blocked
        assert(game.mode==FAILED);
        if (i) drive(1,USE);
        drive(1,JET); drive(5,0);
        assert(game.mode==PAUSED && game.choice==choice && game.tick==tick);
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
    assert(game.mode==NEW_WORLD && !saveGame(&game));
    drive(1,0); drive(1,RIGHT); drive(1,FIRE);
    assert(!game.saveError && loadGame(&game) && !game.tank);
    drive(1,0);
}

static int command(int tick,int busy) {
    if (busy) return (tick<160 ? RIGHT|JET : DOWN)|FIRE;
    return tick<100 ? LEFT|FIRE : tick<170 ? DOWN|FIRE : RIGHT|FIRE;
}

// Compare every tick against an otherwise identical full-width scan.
static void spans(int scenario) {
    static Game full;
    dive(&game,42);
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
    dive(&game,42);
    for (int y=2;y<H-2;y++) memset(&game.cell[y][2],AIR,W-4);
    for (int v=-1;v<=1;v++) for (int u=-1;u<=1;u++) {
        if (!u && !v) continue;
        int x=u<0 ? 4 : u ? W-5 : W/2, y=v<0 ? 5 : v ? H-6 : H/2;
        assert(clear(&game,x,y) && !clear(&game,x+u,y+v));
        game.dx=u; game.dy=v;
        for (int sub=0;sub<SCALE;sub+=127) {
            game.x=x*SCALE+sub; game.y=y*SCALE+sub;
            draw(&game,pixels,"BAYX");
            assert(pixels[26+y/16][7+x/16]==0xfffff7ce);
            // Red belt and gold suit stay on the same pixels.
            assert(pixels[120][160]==0xfff84651 && pixels[119][158]==0xffdf8736);
            int varied=0, i=160+u*100,j=120+v*60;
            for (int k=1;k<30;k++) varied|=pixels[j][i]!=pixels[j+k][i];
            assert(varied);
        }
    }
    capture("rim");
}

static void paced(int scenario) {
    dive(&game,42);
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
    if (scenario==1) assert(py(&game)>145);
    if (scenario<0) capture("gameplay");
    else printf("%s paced software loop: %d intervals, %.3f s, %.2f ms per frame\n",
                scenario ? "flood" : "route",n-1,elapsed/1e9,elapsed/1e6/(n-1));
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
    survey();
    soak();
    edges();
    // A tap within a single frame must still swing. Losing focus pauses.
    dive(&game,42);
    SDL_Event e={0};
    e.key.scancode=SDL_SCANCODE_SPACE;
    e.type=SDL_EVENT_KEY_DOWN; e.key.down=1; assert(SDL_PushEvent(&e));
    e.type=SDL_EVENT_KEY_UP; e.key.down=0; assert(SDL_PushEvent(&e));
    tick();
    assert(game.cooldown && !held());
    e.type=SDL_EVENT_WINDOW_FOCUS_LOST;
    assert(SDL_PushEvent(&e));
    tick();
    assert(game.mode==PAUSED);
    physics();
    for (stick=0;stick<=1;stick++) {
        mining();
        route();
        heldActions();
        controls();
    }
    stick=0;
    returnTrip();
    interactions();
    erosion();
    contactWake();
    risingDeck();
    deckApex();
    separateVents(1,0);
    separateVents(16,0);
    separateVents(1,15);
    saturatedLift();
    pumpCorners();
    steamWall();
    steamPixels();
    meltResume();
    meltCool();
    sealedCorners();
    rafting();
    foundry();
    saves();
    for (int i=-1;i<=1;i++) spans(i);
    for (int i=-1;i<=1;i++) paced(i);
    SDL_CloseGamepad(pad);
    SDL_JoystickClose(js);
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(surface);
    SDL_Quit();
    puts("PASS erosion, logs, gold, lava, steam, recovery, controller routes, menus and exit");
}
