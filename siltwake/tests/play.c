// Use the packaged SDL2 adapter and actual controller events, without a display.
#include <assert.h>
#include <stdio.h>
#include <sys/stat.h>
#include <time.h>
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
        assert(m<=PRIMED);
        assert((m==RIM)==(i<2 || j<2 || i>=W-2 || j>=H-2));
        n+=m==material;
    }
    return n;
}

static int materialBalance(void) {
    return count(WATER)+count(ICE)+(int)game.minedIce-(int)game.released-game.riverDelta
        -count(LAVA)-count(ORE)-count(SAND)-(int)game.minedSand
        +(game.fluid==LAVA ? -game.tank : game.tank);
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
    assert(!SDL_JoystickSetVirtualButton(js,5,!!(command&INTAKE)));
    assert(!SDL_JoystickSetVirtualButton(js,6,!!(command&POUR)));
    assert(!SDL_JoystickSetVirtualButton(js,8,!!(command&BRACE)));
    assert(!SDL_JoystickSetVirtualButton(js,10,!!(command&START)));
    SDL_JoystickUpdate();
    for (int i=0;i<n;i++) tick();
}

static void captureLayout(const char *name,const char *labels) {
    char path[80];
    snprintf(path,sizeof path,"build/siltwake/%s.bmp",name);
    draw(&game,pixels,labels);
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

static void capture(const char *name) { captureLayout(name,"BAYX"); }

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
        assert(count(ICE)>3000 && count(CRACK)>=28);
        int different=0, pools[ROWS][COLS]={0};
        uint64_t layout=14695981039346656037ULL;
        for (int y=0;y<H;y++) for (int x=0;x<W;x++) {
            int m=game.cell[y][x];
            // The home and diver markers cover the pools in the starting chamber.
            if ((x>=DX || y>=DY) && (m==LAVA || (m==WATER && game.cell[y][x+1]==WATER) || m==GAS || m==OIL))
                pools[y/DY][x/DX]|=1<<m;
            int rock=m==ROCK;
            different+=rock!=(previous.cell[y][x]==ROCK);
            layout=(layout^rock)*1099511628211ULL;
        }
        for (unsigned i=0;i<seed;i++) assert(layouts[i]!=layout);
        layouts[seed]=layout;
        if (seed) assert(different>W*H/6);
        previous=game;
        settle(&game);
        for (int y=0;y<H;y++) for (int x=0;x<W;x++) {
            int m=game.cell[y][x],old=previous.cell[y][x];
            if (m!=old) assert((m==WATER && old==AIR) || (old==WATER && m==AIR));
        }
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
        assert(seen[41][50]==1);
        int hidden=0;
        for (int y=DY;y<H;y++) for (int x=y>=6*DY ? DX : 2;x<2*DX;x++) {
            if (game.cell[y][x]!=ORE || game.cell[y][x-1]==ORE) continue;
            assert(seen[y-5][x+4]==1);
            hidden++;
        }
        assert(hidden==3);
        int a=firstGoldX();
        assert(game.cell[73][a]==LAVA && seen[65][a-12]==1);
        draw(&game,pixels,"BAYX");
        for (int row=0;row<ROWS;row++) for (int col=0;col<COLS;col++) {
            int reached=0;
            for (int y=27;y<=48;y++) for (int x=61;x<=107;x++)
                reached+=seen[row*DY+y][col*DX+x]==1;
            assert(reached>100);
            // Each generated pool should appear in its own room.
            enum { ROOM_W=DX/24, ROOM_H=DY/24 };
            int marked=0;
            for (int y=0;y<ROOM_H;y++) for (int x=0;x<ROOM_W;x++) {
                uint32_t color=pixels[7+row*ROOM_H+y][7+col*ROOM_W+x];
                if (color==0xffff5539) marked|=1<<LAVA;
                if (color==0xff36bdf5) marked|=1<<WATER;
                if (color==0xffff89c5) marked|=1<<OIL;
                if (color==0xffd4ff79) marked|=1<<GAS;
            }
            // The first lava room also contains a small ice-bound reservoir.
            int expected=pools[row][col];
            if (expected & (1<<LAVA)) expected&=~(1<<WATER);
            assert((marked&expected)==expected);
        }
    }
    puts("PASS 128 distinct layouts, stable deposits and suit paths to all 144 chambers");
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
        for (int t=0;t<12;t++) step(&game,INTAKE|BRACE,t ? 0 : INTAKE);
        assert(game.tank>50);
        relocate(&game,(Point){firstGoldX()-12,60});
        for (int t=0;t<10;t++) step(&game,POUR|BRACE|DOWN,t ? 0 : POUR);
        assert(game.vents[0].life && py(&game)<60);
        if (i==1) capture("geysers");
        // Start half the mining runs in the far eastern Magma Depths.
        if (i%2==0) assert(relocate(&game,(Point){W-DX/2,boundaries[3]-DY+36}));
        for (int t=0;t<2400;t++) {
            int keys=(t%600<400 ? DOWN : RIGHT|JET)|FIRE;
            step(&game,keys|(t%100<25 ? (t%200<100 ? POUR : INTAKE) : 0),0);
            assert(game.mode==PLAY && game.world==seed && clear(&game,px(&game),py(&game)));
        }
        assert(materialBalance()==balance);
        saved=game;
        assert(saveGame(&game) && loadGame(&game) && game.world==seed);
        assert(!memcmp(game.cell,saved.cell,sizeof game.cell));
        assert(!memcmp(game.logs,saved.logs,sizeof game.logs));
        assert(!memcmp(game.lakes,saved.lakes,sizeof game.lakes));
        assert(px(&game)==px(&saved) && py(&game)==py(&saved));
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
    captureLayout("keyboard","ZCYX");
    captureLayout("xbox","ABXY");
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

// Keep fabricated tanks closed to both outside supply and drainage.
static void isolatedTank(void) {
    dive(&game,42);
    memset(game.rivers,0,sizeof game.rivers);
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
    isolatedTank();
    for (int y=2;y<H-2;y++) memset(&game.cell[y][2],y>=64 ? ROCK : AIR,W-4);
    drive(2*H,DOWN|FIRE);
    assert(py(&game)==H-6);
    drive(2*H,UP|JET);
    assert(py(&game)<20);

    // Pool in a closed test tank. A single swing breaks its floor.
    isolatedTank();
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
    isolatedTank();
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
    assert(px(&game)==home.x && !game.trip.x && game.returnBlocked);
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
    assert(game.wet);
    int water=count(WATER)-game.riverDelta+game.lakes[1].left;
    drive(12,INTAKE|BRACE);
    assert(game.tank>50 && game.tank+count(WATER)-game.riverDelta+game.lakes[1].left==water);
    drive(1,0);
    relocate(&game,home);
    drive(90,POUR|UP|BRACE);
    assert(!game.tank && count(WATER)-game.riverDelta+game.lakes[1].left==water);
    drive(1,0);

    // Refilling an intake in the middle of a lake is not an outlet.
    dive(&game,0);
    assert(relocate(&game,(Point){209,55}));
    drive(200,0);
    drive(12,BRACE|DOWN|INTAKE);
    drive(40,0);
    assert(game.tank && px(&game)==209);

    // A single touching drop makes a mineable grain and steam.
    dive(&game,42);
    game.cell[50][102]=LAVA; game.cell[49][102]=WATER;
    settle(&game);
    assert(game.cell[51][102]==OBSIDIAN && game.cell[49][102]!=WATER && count(OBSIDIAN)==1);
    int steam=0;
    for (int j=0;j<MOTES;j++) steam+=game.motes[j].kind==PUFF && game.motes[j].life;
    assert(steam);
    drive(1,UP|FIRE);
    assert(!count(OBSIDIAN));
    drive(1,0);
}

static void box(int x,int y,int w,int h,int m) {
    for (int j=0;j<h;j++) memset(&game.cell[y+j][x],m,w);
}

static int nearby(int m,int x,int y,int w,int h) {
    int n=0;
    for (int j=y;j<y+h;j++) for (int i=x;i<x+w;i++) n+=game.cell[j][i]==m;
    return n;
}

// The same two streams can share either exit or split over a shelf.
enum { BOTTOM, SIDE, SPLIT };
static void joined(int layout) {
    dive(&game,42);
    box(2,2,W-4,H-4,ROCK);
    box(75,25,100,50,AIR);
    memset(game.logs,0,sizeof game.logs);
    box(2,H-42,24,40,AIR);
    game.rivers[0]=(River){{18,H-40,STOCK},{18,H-3},0};
    game.rivers[1]=(River){{12,H-40,STOCK},{2,H-22},0};
    if (layout==SIDE) {
        box(2,H-21,24,1,ROCK);
        box(2,H-29,24,1,ROCK);
        game.rivers[0].source.y=H-27;
    } else if (layout==SPLIT) {
        box(2,H-21,11,1,ROCK);
        game.rivers[1].source.x=8;
    }
}

static void diversion(void) {
    static Game resumed;
    // Four drops every other tick must sustain both springs even from empty.
    for (int outlet=BOTTOM;outlet<=SIDE;outlet++) for (int ahead=-1;ahead<=1;ahead++) {
        joined(BOTTOM);
        for (int i=0;i<RIVERS;i++) game.rivers[i].source.left=i==ahead ? 4 : 0;
        if (outlet==BOTTOM) for (int k=0;k<8;k++) for (int x=10;x<=22;x+=4)
            game.cell[H-3-2*k][x]=WATER;
        for (int t=0;t<16;t++) {
            if (outlet==SIDE && !(t%2)) for (int y=H-30;y<=H-18;y+=4)
                game.cell[y][2]=WATER;
            step(&game,0,0);
        }
        assert(game.rivers[outlet].drained==32 && !game.riverDelta);
        for (int i=0;i<RIVERS;i++) {
            Spring s=game.rivers[i].source;
            assert(nearby(WATER,s.x,s.y,1,17)==16 && s.left==(ahead<0 ? 0 : 2));
        }
    }
    puts("PASS intermittent bottom and side drainage, 32 removals, 16 emissions per spring");
    for (int layout=BOTTOM;layout<=SPLIT;layout++) {
        joined(layout);
        for (int t=0;t<12000;t++) step(&game,0,0);
        unsigned a=game.rivers[0].drained,b=game.rivers[1].drained;
        assert(a+b>23900);
        if (layout==BOTTOM) assert(!b);
        if (layout==SIDE) assert(!a);
        if (layout==SPLIT) assert(a>16000 && b>4000);
        assert(saveGame(&game) && loadGame(&resumed));
        for (int t=0;t<300;t++) {
            step(&game,0,0);
            step(&resumed,0,0);
        }
        assert(!memcmp(game.cell,resumed.cell,sizeof game.cell) && game.seed==resumed.seed);
        for (int i=0;i<RIVERS;i++) {
            assert(game.rivers[i].source.left>STOCK-100);
            assert(game.rivers[i].source.left==resumed.rivers[i].source.left);
        }
        printf("PASS 12000 ticks, bottom %u, side %u, continued after reload\n",a,b);
    }
}

static void mouths(void) {
    enum { OPEN, DRY, SEALED, WALL };
    for (int i=0;i<RIVERS;i++) for (int state=OPEN;state<=WALL;state++) {
        dive(&game,42);
        Point p=game.rivers[i].drain;
        box(p.x-(i ? 0 : 10),p.y-12,i ? 20 : 30,i ? 24 : 13,AIR);
        assert(relocate(&game,(Point){p.x+12,p.y-6}));
        if (state!=DRY) game.cell[p.y-(i ? 9 : 1)][p.x]=WATER;
        if (state==SEALED) box(p.x-(i ? 0 : 8),p.y-(i ? 8 : 0),i ? 1 : 17,i ? 17 : 1,ROCK);
        if (state==WALL) box(p.x+5,p.y-12,1,13,ROCK);
        step(&game,0,0);
        assert((game.vx<0)==(state==OPEN));
        draw(&game,pixels,"BAYX");
        int dark=0,swirl=0;
        for (int y=100;y<160;y++) for (int x=100;x<160;x++) {
            dark+=(pixels[y][x]&0xffffff)==0x020315;
            swirl+=(pixels[y][x]&0xffffff)==0x418ee9;
        }
        assert(dark && !!swirl==(state==OPEN));
    }
    puts("PASS open, dry, sealed and screened drains, suction and swirl");
}

static void driftingDeck(void) {
    for (int trial=0;trial<4;trial++) {
        dive(&game,42);
        drive(600,0);
        game.logs[2]=(Point){52,40};
        assert(relocate(&game,(Point){52,36}));
        if (trial==0) game.logs[3]=game.logs[2];
        if (trial==1) box(46,32,1,8,ROCK);
        drive(45,trial==2 ? JET : trial==3 ? DOWN|RIGHT : 0);
        assert(game.logs[2].x==37);
        if (trial==0) assert(px(&game)==37 && py(&game)==36 && game.grounded);
        if (trial==1) assert(px(&game)==49);
        if (trial==2) assert(px(&game)==52 && py(&game)<20);
        if (trial==3) assert(px(&game)>60 && py(&game)>40);
        drive(1,0);
    }
}

// Use only the virtual pad, starting on the home shelf.
static void sandDam(void) {
    for (unsigned seed=0;seed<12;seed++) {
        dive(&game,seed);
        drive(40,LEFT|JET);
        drive(42,LEFT);
        drive(10,JET);
        drive(10,LEFT);
        assert(nearby(WATER,2,57,11,41)>=41 && nearby(WATER,56,30,24,9)<20);
        drive(1,BRACE|LEFT|FIRE);
        drive(24,RIGHT);
        drive(355,0);
        assert(nearby(SAND,17,32,35,14)>200 && nearby(WATER,56,30,24,9)>180);
        assert(!nearby(WATER,2,57,11,41));
        if (!seed) capture("sand-dam");
        drive(35,DOWN);
        drive(24,LEFT|FIRE);
        drive(16,DOWN|LEFT|FIRE);
        drive(64,LEFT|FIRE);
        drive(330,0);
        assert(nearby(WATER,56,30,24,9)<125 && nearby(WATER,2,57,11,41)>=41);
        if (!seed) capture("sand-breach");
    }
    puts("PASS 12 fresh worlds, pad-only collapse, flood, dry fall and breach");
}

// Count real removals, not the initial column painted into each shaft.
// After startup, more than the entire upstream stock must pass each mouth.
static void rivers(void) {
    for (unsigned seed=0;seed<12;seed++) {
        dive(&game,seed*2654435761u);
        int water=count(WATER);
        for (int t=0;t<3500;t++) step(&game,0,0);
        int level=count(WATER);
        assert(abs(level-water)<300);
        unsigned start[RIVERS];
        for (int i=0;i<RIVERS;i++) start[i]=game.rivers[i].drained;
        int n=seed ? 3000 : 120000;
        for (int t=0;t<n;t++) {
            step(&game,0,0);
            if (!(t%1000)) assert(abs(game.riverDelta)<300);
        }
        assert(count(WATER)==level);
        assert(game.rivers[0].drain.y==H-3 && game.rivers[1].drain.x==2);
        for (int i=0;i<RIVERS;i++) assert(game.rivers[i].drained-start[i]==(unsigned)n);
        int tall=0;
        for (int i=0;i<game.flowCount;i++) tall+=game.flows[i].dy>2*DY;
        assert(tall==3);
        if (!seed) printf("Steady water %d, %d ticks, %u bottom, %u side\n",level,n,
                          game.rivers[0].drained-start[0],game.rivers[1].drained-start[1]);
    }

    dive(&game,42);
    drive(36,JET);
    drive(47,LEFT);
    assert(px(&game)<80);
    drive(517,0);
    assert(game.logs[2].x<30);
    capture("headwater");
    assert(relocate(&game,(Point){57,42}));
    drive(55,0);
    assert(px(&game)<48);
    drive(45,RIGHT);
    assert(px(&game)>58);
    drive(30,JET);
    assert(py(&game)<20);
    game.logs[2]=(Point){52,40};
    game.cell[39][49]=OIL;
    game.cell[45][55]=RUBBLE;
    game.cell[45][44]=SAND;
    drive(45,0);
    assert(game.logs[2].x<42 && nearby(OIL,25,38,16,3));
    assert(nearby(RUBBLE,33,44,13,2) && nearby(SAND,21,44,13,2));
    capture("drift");

    // Press a floating log into the pool and wear away its sandy bed.
    game.logs[2]=(Point){73,40};
    game.cell[46][73]=SAND;
    drive(3,0);
    assert(game.logs[2].y>40);
    drive(60,0);
    assert(game.cell[46][73]!=SAND);
    Point pit=game.rivers[0].drain;
    assert(relocate(&game,(Point){pit.x+7,H-7}));
    drive(50,0);
    assert(abs(px(&game)-pit.x)<=1 && py(&game)==H-6);
    capture("bottom");
    drive(22,JET);
    drive(8,JET|RIGHT);
    drive(20,JET);
    assert(py(&game)<H-35);

    dive(&game,42);
    drive(600,0);
    assert(game.cell[85][8]==WATER && relocate(&game,(Point){48,42}));
    drive(50,DOWN|FIRE);
    drive(800,0);
    assert(!nearby(WATER,2,70,10,40));
    assert(nearby(WATER,70,85,30,40)>=40);
    capture("diversion");
    assert(saveGame(&game) && loadGame(&game));
    drive(600,0);
    assert(!nearby(WATER,2,70,10,40) && game.rivers[1].drained>500);

    dive(&game,42);
    drive(600,0);
    River *side=&game.rivers[1];
    int y=side->drain.y;
    // Dam the lower gallery. The intact river on the right keeps running.
    box(36,y-65,5,71,ROCK);
    for (int j=y-65;j<y+6;j++) { game.left[j]=2; game.right[j]=100; }
    drive(1550,0);
    assert(side->source.left<STOCK-1400 && game.cell[y-20][43]==WATER);
    assert(game.rivers[0].source.left>STOCK-100);
    int left=side->source.left;
    assert(saveGame(&game) && loadGame(&game) && side->source.left==left);
    assert(relocate(&game,(Point){29,y-1}));
    drive(1,BRACE|RIGHT|FIRE);
    int reach=0;
    for (int t=0;t<60;t++) {
        for (int k=0;k<game.jetCount;k++) if (-game.jets[k].dx>reach) reach=-game.jets[k].dx;
        drive(1,0);
    }
    assert(reach>=32);
    assert(relocate(&game,(Point){33,y+1}));
    drive(1,BRACE|RIGHT|FIRE); // Widen the cut to release the backed-up volume.
    drive(4500,0);
    assert(side->drained>5400 && side->source.left>left+900);
    assert(relocate(&game,(Point){14,y-2}));
    drive(30,0);
    assert(px(&game)<=10);
    capture("whirlpool");
    drive(48,RIGHT|JET);
    assert(px(&game)>20 && py(&game)<y-12);

    // Seal the entire mouth, not just one ledge that can overflow.
    box(2,y-8,1,17,ROCK);
    drive(STOCK+2000,0);
    assert(!side->source.left);
    int full=count(WATER);
    drive(3000,0);
    assert(count(WATER)==full && game.rivers[0].source.left>STOCK-100);
    pit=game.rivers[0].drain;
    int limit=game.riverDelta+game.rivers[0].source.left;
    box(pit.x-8,pit.y,17,1,ROCK);
    drive(STOCK+2000,0);
    assert(!side->source.left && !game.rivers[0].source.left);
    assert(game.riverDelta==limit);
    box(pit.x-8,pit.y,17,1,AIR);
    box(2,y-8,1,17,AIR);
    assert(saveGame(&game) && loadGame(&game));
    drive(3500,0);
    for (int i=0;i<RIVERS;i++) assert(game.rivers[i].drained>3500 && game.rivers[i].source.left);
    puts("PASS 12 river pairs, carry, escape, dam, breach, diversion, reload and blocked intake limit");
}

// Only virtual pad input from a fresh world. Stop at the plug, release
// the direction, tap once and watch each stage without moving the diver.
static void chain(void) {
    static Game saved;
    for (unsigned seed=0;seed<32;seed++) {
        dive(&game,seed*2654435761u);
        int balance=materialBalance();
        drive(seed ? 120+seed : 3600,0);
        drive(50,RIGHT); drive(2,0);
        assert(px(&game)==123 && py(&game)==60);
        assert(nearby(OIL,130,54,17,9)==153 && nearby(GAS,132,80,5,6)==30);
        assert(nearby(WATER,132,66,15,12)==180 && !count(FLAME) && !count(RUBBLE));
        if (!seed) capture("chain");
        int spill=0,fire=0,blast=0,fall=0;
        for (int t=1;t<=180;t++) {
            drive(1,t==1 ? FIRE : 0);
            if (!spill && nearby(OIL,126,70,4,17)) spill=t;
            if (!fire && nearby(FLAME,132,86,5,3)) {
                fire=t;
                assert(spill && spill<t && game.cell[85][132]==GAS);
                if (!seed) {
                    drive(1,START);
                    saved=game;
                    drive(12,0);
                    assert(game.mode==PAUSED && game.tick==saved.tick && !memcmp(game.cell,saved.cell,sizeof game.cell));
                    assert(loadGame(&game) && game.tick==saved.tick && !memcmp(game.cell,saved.cell,sizeof game.cell));
                    balance+=saved.released+saved.riverDelta; // Accounting restarts on load.
                }
            }
            if (!blast && !nearby(GAS,132,80,5,6)) {
                blast=t;
                assert(fire && fire<t && game.cell[80][137]!=ROCK && nearby(FLAME,132,80,5,6)>20);
                assert(!nearby(WATER,132,80,15,10));
            }
            if (!fall && nearby(RUBBLE,132,87,15,10)) {
                fall=t;
                assert(blast && blast<t && nearby(WATER,132,80,15,10)>0);
                if (!seed) capture("burst");
            }
        }
        assert(fall && count(RUBBLE)==30 && !count(FLAME));
        assert(nearby(RUBBLE,117,94,32,18)>15 && nearby(WATER,117,94,32,18)>150);
        assert(materialBalance()==balance && clear(&game,px(&game),py(&game)));
        if (!seed) capture("rubble");
    }
    puts("PASS 32 idle worlds, one pad swing, spill, ignition, pause/reload, blast, rubble and flood");
}

static void ignition(void) {
    // Mirror a sealed row, a floating slick and a gas bubble free to rise.
    for (int d=-1;d<=1;d+=2) for (int test=0;test<3;test++) {
        dive(&game,42);
        box(280,190,40,40,ROCK);
        game.cell[210][300]=LAVA;
        game.cell[210][300+d]=test==2 ? GAS : OIL;
        if (test==1) box(d<0 ? 299 : 300,211,2,1,WATER);
        else game.cell[210][300-d]=WATER;
        if (test==2) game.cell[209][300+d]=AIR;
        step(&game,0,0);
        assert(game.cell[210][300+d]==FLAME && game.vents[0].life);
    }

    for (int d=-1;d<=1;d+=2) {
        // Cooling opens the only diagonal route, even when gas scans first.
        dive(&game,42);
        box(280,190,40,40,ROCK);
        game.cell[210][300-d]=GAS;
        game.cell[210][300]=WATER;
        game.cell[210][300+d]=LAVA;
        game.cell[209][300]=AIR;
        step(&game,0,0);
        assert(game.cell[209][300]==GAS);

        // Existing lava consumes the water before the freshly melted sand.
        dive(&game,42);
        box(280,190,40,40,ROCK);
        game.cell[210][300-d]=game.cell[210][300+2*d]=LAVA;
        game.cell[210][300]=SAND;
        game.cell[210][300+d]=WATER;
        game.cell[209][300]=GAS;
        step(&game,0,0);
        assert(game.cell[210][300]==LAVA && game.cell[210][300+2*d]==OBSIDIAN);
        step(&game,0,0);
        assert(game.cell[209][300]==FLAME);
    }

    // The second bubble starts outside the blast. Its diagonal exit opens
    // on a later row. Compare active spans with the full scan on reload.
    static Game full;
    dive(&game,42);
    box(280,190,40,40,ROCK);
    game.cell[209][292]=game.cell[210][300]=GAS;
    game.cell[210][301]=LAVA;
    step(&game,0,0);
    assert(saveGame(&game) && loadGame(&full));
    for (int t=0;t<10;t++) {
        step(&game,0,0);
        step(&full,0,0);
        assert(!memcmp(game.cell,full.cell,sizeof game.cell));
    }
    assert(game.cell[209][292]==AIR && nearby(GAS,290,200,20,9)==1);

    // All five contacts lose their flame this tick. Four bursts run now,
    // the fifth must survive a save without access to the original heat.
    dive(&game,42);
    box(2,2,130,30,ROCK);
    for (int x=2;x<=98;x+=24) {
        game.cell[2][x]=GAS;
        game.cell[3][x]=FLAME;
    }
    game.tick=2; // tick 3 + 3*x + 5*3 is a multiple of 24
    game.cell[2][4]=METAL;
    step(&game,0,0);
    assert(game.cell[2][1]==RIM && game.cell[2][4]==METAL && game.cell[2][11]==ROCK);
    assert(game.cell[2][10]==AIR && game.cell[2][98]==PRIMED && game.cell[3][98]==AIR);
    assert(saveGame(&game) && loadGame(&full) && !memcmp(game.cell,full.cell,sizeof game.cell));
    step(&game,0,0);
    step(&full,0,0);
    assert(game.cell[2][98]==FLAME && !memcmp(game.cell,full.cell,sizeof game.cell));
    puts("PASS mirrored ignition, blast wake and deferred burst across reload");
}

static void ingredients(void) {
    dive(&game,42);
    box(270,180,60,64,ROCK);
    box(280,190,40,40,AIR);
    box(280,210,40,10,WATER);
    box(280,220,40,10,OIL);
    box(295,202,10,3,GAS);
    for (int i=0;i<80;i++) step(&game,0,0);
    assert(nearby(OIL,280,210,40,10)==400 && nearby(WATER,280,220,40,10)==400);
    assert(nearby(GAS,280,190,40,3)==30);
    assert(relocate(&game,(Point){300,205}));
    step(&game,BRACE|DOWN|INTAKE,0);
    assert(!game.tank && game.pumpBlocked);

    // Heat travels one layer per tick in either direction, never through rock.
    for (int d=-1;d<=1;d+=2) {
        dive(&game,42);
        box(270,180,60,64,ROCK);
        game.cell[210][300]=LAVA;
        for (int i=1;i<=12;i++) game.cell[210][300+d*i]=OIL;
        game.cell[210][300+d*14]=GAS;
        for (int i=1;i<=12;i++) {
            step(&game,0,0);
            assert(game.cell[210][300+d*i]==FLAME && game.cell[210][300+d*14]==GAS);
            if (i<12) assert(game.cell[210][300+d*(i+1)]==OIL);
        }
        for (int i=0;i<30;i++) step(&game,0,0);
        assert(!count(FLAME));
    }

    // A side cut misses the ceiling itself. The whole seam loses its
    // support, sinks through the pool and can be mined again on the bed.
    dive(&game,42);
    box(270,180,60,64,ROCK);
    box(280,190,40,40,AIR);
    box(280,223,40,7,WATER);
    box(285,210,30,1,FRAGILE);
    box(299,211,2,10,ROCK);
    assert(relocate(&game,(Point){307,217}));
    step(&game,0,0);
    assert(count(RUBBLE)==0);
    step(&game,LEFT|BRACE|FIRE,0);
    assert(count(RUBBLE)==30);
    assert(relocate(&game,(Point){300,201}));
    for (int i=0;i<150;i++) step(&game,JET,0);
    assert(nearby(RUBBLE,280,229,40,1)==30 && nearby(WATER,280,220,40,10)==280);
    assert(relocate(&game,(Point){300,224}));
    step(&game,DOWN|FIRE,0);
    assert(count(RUBBLE)<30 && clear(&game,px(&game),py(&game)));
    puts("PASS flotation, trapped gas, pump exclusion, fire fronts, burst limit, mined supports and debris");
}

// Use generated terrain and the ordinary controls for the three opening encounters.
static void discoveries(void) {
    for (unsigned seed=0;seed<12;seed++) {
        dive(&game,seed);
        Spring *s=&game.springs[0];
        assert(s->x==115 && s->y==32 && game.cell[s->y][s->x]==CRACK);
        int balance=materialBalance();
        for (int i=0;i<120;i++) step(&game,0,0);
        assert(game.released>=1 && s->left==SEALED+DRIPS-1);
        if (!seed) {
            capture("spring");
            for (int i=0;i<3600;i++) step(&game,0,0);
            assert(s->left==SEALED && game.released==DRIPS);
        }
        assert(relocate(&game,(Point){115,41}));
        step(&game,UP|FIRE,0);
        for (int i=0;i<25;i++) step(&game,0,0);
        assert(s->left==FALL-78 && materialBalance()==balance);
        for (int j=33;j<56;j++) assert(game.cell[j][115]==WATER);
        if (!seed) {
            capture("waterfall");
            int left=s->left;
            step(&game,START,START);
            for (int i=0;i<60;i++) step(&game,FIRE|UP,0);
            assert(game.mode==PAUSED && s->left==left);
            assert(saveGame(&game) && loadGame(&game) && s->left==left);
            for (int i=26;i<1200;i++) step(&game,0,0);
            assert(s->left==3600 && game.released+3600==(unsigned)left);
            assert(saveGame(&game) && loadGame(&game) && s->left==3600);
            for (int i=0;i<1200;i++) {
                step(&game,0,0);
                assert(s->left==3600-3*(i+1));
            }
            assert(game.released==3600);
        }

        dive(&game,seed);
        balance=materialBalance();
        Point log=game.logs[1];
        assert(relocate(&game,(Point){log.x-10,log.y-3}));
        int active=0,stock=game.lakes[1].left;
        for (int i=0;i<3600;i++) {
            step(&game,i ? 0 : LEFT|FIRE|BRACE,0);
            active+=game.jetCount>0;
            if (!i) assert(game.jetCount && game.jets[0].dx>=32);
            if (i==159) assert(active>=30 && game.logs[1].x>=log.x+8);
            if (!seed && i==6) capture("breach");
        }
        assert(active>=3500 && materialBalance()==balance);
        assert(game.lakes[1].left<stock && game.lakes[1].left>0);

        dive(&game,seed);
        balance=materialBalance();
        int x=2*DX;
        while (x<3*DX && game.cell[35][x]!=ICE) x++;
        assert(x<3*DX && relocate(&game,(Point){x+11,66}));
        int ice=count(ICE),water=count(WATER);
        for (int i=0;i<22;i++) step(&game,BRACE|DOWN|INTAKE,0);
        assert(game.fluid==LAVA && game.tank>100);
        for (int i=0;i<10;i++) step(&game,BRACE|UP|POUR,0);
        assert(count(ICE)<ice && count(WATER)>water && game.vents[0].life);
        if (!seed) capture("thaw");
        for (int i=0;i<80;i++) step(&game,0,0);
        int sunk=0;
        for (int j=74;j<83;j++) for (int a=x;a<x+24;a++) sunk+=game.cell[j][a]==OBSIDIAN;
        assert(sunk && count(OBSIDIAN)>ice-count(ICE) && materialBalance()==balance);
        assert(relocate(&game,(Point){x+5,61}));
        step(&game,UP|FIRE,0);
        assert(game.minedIce && materialBalance()==balance);

        // Visit a frozen lake away from the opening and cut its surface.
        int lake=0;
        for (int j=DY+58;j<H && !lake;j+=DY) for (int y=j;y<=j+10 && !lake;y++) {
            for (int a=20;a<W-20;a++) {
                if (game.cell[y][a]!=ICE || game.cell[y-1][a]!=AIR || game.cell[y][a+16]!=ICE) continue;
                assert(relocate(&game,(Point){a+8,y-4}));
                if (!seed) capture("glacier");
                unsigned mined=game.minedIce;
                step(&game,DOWN|FIRE,0);
                assert(game.minedIce>mined && game.cell[y][a+8]==AIR);
                lake=1;
                break;
            }
        }
        assert(lake);
    }
    puts("PASS 12 generated springs, spillways, log pushes and pumped ice cascades");
}

// Follow the upper passage with the virtual pad, including the descent
// outside the lake. No relocations, injected fluids or terrain edits.
static void openingRoute(void) {
    dive(&game,42);
    drive(23,RIGHT); drive(21,JET); drive(1,UP|FIRE); drive(60,0);
    assert(game.springs[0].left<FALL && game.released>=180);
    int log=game.logs[1].x;
    for (int i=0;i<234;i++) drive(1,RIGHT|FIRE|(py(&game)>46 ? JET : 0));
    drive(60,DOWN); drive(1,LEFT|BRACE|FIRE); drive(45,0);
    assert(game.logs[1].x>log);
    drive(40,JET);
    for (int i=0;i<178;i++) drive(1,RIGHT|FIRE|(py(&game)>46 ? JET : 0));
    drive(38,DOWN); drive(38,RIGHT);
    drive(22,BRACE|DOWN|INTAKE);
    assert(game.fluid==LAVA && game.tank && !game.minedIce && !count(OBSIDIAN));
    int ice=count(ICE);
    drive(10,BRACE|UP|POUR); drive(60,0);
    assert(count(ICE)<ice && count(OBSIDIAN) && game.vents[0].life);
    puts("PASS spring, log and thaw from spawn using controller input");
}

static void lakeReserves(void) {
    // The west bank crosses into column zero. Only the matching span can pay.
    dive(&game,27);
    Lake *lake=&game.lakes[1];
    assert(lake->a==164 && lake->b==254 && lake->y==59);
    game.lakes[0]=(Lake){30,80,59,100};
    int stock=lake->left;
    game.cell[60][166]=AIR;
    step(&game,0,0);
    assert(game.cell[60][166]==WATER && game.cell[59][165]==WATER);
    assert(lake->left==stock-1 && game.lakes[0].left==100 && game.released==1);

    // Cooling also consumes a surface cell without leaving the lake disconnected.
    game.cell[58][200]=LAVA;
    game.left[58]=game.right[58]=200;
    int balance=materialBalance();
    step(&game,0,0);
    assert(lake->left==stock-2 && game.released==2 && materialBalance()==balance);

    // Skim the entire original waterline, reload, then cut the bank normally.
    dive(&game,0);
    const int taps[]={178,187,196,205,214,223,232,240};
    stock=lake->left;
    int total=count(WATER)+stock;
    for (size_t i=0;i<sizeof taps/sizeof taps[0];i++) {
        assert(relocate(&game,(Point){taps[i],33}));
        step(&game,DOWN|BRACE|INTAKE,INTAKE);
    }
    assert(game.tank==72 && lake->left==stock-game.tank);
    assert(count(WATER)-game.riverDelta+lake->left+game.tank==total);
    stock=lake->left;
    total+=game.riverDelta;
    assert(saveGame(&game) && loadGame(&game) && lake->left==stock && game.tank==72);
    Point log=game.logs[1];
    assert(relocate(&game,(Point){log.x-10,log.y-3}));
    for (int i=0;i<10000;i++) {
        step(&game,i ? 0 : LEFT|FIRE|BRACE,0);
        if (i==599) assert(game.jetCount && lake->left>0 && lake->left<stock);
    }
    assert(!lake->left && game.released==(unsigned)stock && count(WATER)-game.riverDelta+game.tank==total);
    assert(saveGame(&game) && loadGame(&game) && !lake->left);
    puts("PASS cross-chamber bank, cooling, surface intake, reserve depletion and reload");
}

// Mirror one narrow outlet. A dry shaft catches the discharge. A wall
// between the opening and the log must stop both water and impulse.
static void pressure(void) {
    // The upper lip starts three cells beyond the lower ledge.
    dive(&game,78);
    assert(relocate(&game,(Point){984,76}));
    step(&game,LEFT|BRACE|FIRE,0);
    assert(game.jetCount && game.jets[0].y==79 && game.jets[0].dx>20);

    Lake *lake=&game.lakes[5];
    int stock=lake->left;
    for (int i=0;i<600;i++) step(&game,0,0);
    assert(lake->left>0 && lake->left<stock);
    stock=lake->left;
    assert(saveGame(&game) && loadGame(&game) && lake->left==stock);
    for (int i=0;i<600;i++) step(&game,0,0);
    assert(lake->left<stock);

    // A broad waterfall hits an open floor and spreads without a jet.
    isolatedTank();
    box(2,2,W-4,H-4,ROCK);
    box(80,20,180,51,AIR);
    box(197,40,7,22,WATER);
    // Empty air and an isolated drop crossing an old waterline cannot tap it.
    game.lakes[1]=(Lake){214,238,49,100};
    game.cell[48][220]=WATER;
    for (int i=0;i<60;i++) {
        step(&game,0,0);
        assert(!game.jetCount);
    }

    assert(game.lakes[1].left==100 && count(WATER)==7*22+1);

    enum { SHALLOW, DEEP, WALL, STOP, SLOPE, FLOODED, RECESS, RAISED, TWO, DROP };
    for (int d=-1;d<=1;d+=2) for (int trial=SHALLOW;trial<=DROP;trial++) {
        isolatedTank();
        box(2,2,W-4,H-4,ROCK);
        box(80,40,40,30,AIR);
        int depth=trial==SHALLOW ? 6 : 22,edge=200+20*d;
        int surface=71-depth;
        int y=trial==RAISED ? 69 : 70;
        box(180,30,41,surface-30,AIR);
        box(180,surface,41,depth,WATER);
        box(d>0 ? 221 : 120,y,60,1,AIR);
        box(d>0 ? 224 : 120,71,57,trial==DEEP ? 200 : 80,AIR);
        if (trial>=FLOODED && trial<=RAISED) {
            // The same deep pool feeds a low tunnel or a five-cell recess.
            // Moving the only outlet up one row must shorten the jet.
            int height=trial==FLOODED ? 1 : 5;
            box(d>0 ? 221 : 175,71-height,5,height,WATER);
            box(d>0 ? 224 : 174,71,3,1,ROCK);
            edge+=5*d;
        }
        memset(game.logs,0,sizeof game.logs);
        int log=edge+20*d;
        game.logs[0]=(Point){log,y};
        if (trial==WALL) game.cell[70][edge+8*d]=ROCK;
        if (trial==STOP) game.cell[70][log+(HALF_LOG+1)*d]=ROCK;
        if (trial==SLOPE) {
            box(d>0 ? 221 : 120,30,60,40,AIR);
            game.cell[61][edge+5*d]=ROCK;
        }
        if (trial==TWO || trial==DROP) game.tick=1;
        if (trial==TWO) box(d>0 ? 221 : 120,64,60,1,AIR);
        if (trial==DROP) {
            game.cell[69][edge+6*d]=WATER;
            game.cell[70][edge+6*d]=ROCK;
            game.cell[69][edge+7*d]=AIR;
        }
        // Replace the generated terrain and sources with one measured reservoir.
        memset(game.lakes,0,sizeof game.lakes);
        int stock=trial==DEEP ? 9*41*(depth-HEAD) : 0;
        if (stock) game.lakes[1]=(Lake){180,220,surface,stock};
        int water=count(WATER);
        step(&game,0,0);
        if (trial==DROP) assert(game.cell[70][edge+7*d]==WATER);
        int reach=trial==DROP ? 5 : trial==WALL ? 7 : trial==STOP ? 20+HALF_LOG : 2*(y-surface);
        assert(game.jetCount && game.jets[0].y==y && game.jets[0].dx==reach*d);
        assert(game.cell[y][edge+reach*d]==WATER);
        int pushed=trial==DEEP || (trial>=SLOPE && trial!=DROP);
        assert(game.logs[0].x==log+(pushed ? d : 0));
        if (trial==TWO) {
            // Either edge can be scanned first.
            for (int i=0;i<10 && game.jetCount<2;i++) step(&game,0,0);
            assert(game.jetCount==2 && game.jets[1].y==64);
        }
        if (trial==DEEP) {
            static Game resumed;
            int active=1;
            for (int i=1;i<8000;i++) {
                if (i==3600) assert(saveGame(&game) && loadGame(&resumed));
                step(&game,0,0);
                active+=game.jetCount>0;
                if (i==59) {
                    assert(active==60 && game.jets[0].dx==reach*d);
                    assert(nearby(WATER,d>0 ? 221 : 120,70,60,61)==60);
                }
                if (i==3600) {
                    step(&resumed,0,0);
                    assert(game.jetCount && resumed.jetCount && game.jets[0].dx==resumed.jets[0].dx);
                    assert(game.lakes[1].left==resumed.lakes[1].left);
                    assert(!memcmp(game.cell,resumed.cell,sizeof game.cell));
                }
            }
            assert(active>=7200 && active<=7600 && !game.jetCount && !game.lakes[1].left);
            printf("41x22 outlet %+d, %d active ticks, %.2f seconds\n",d,active,active/60.);
        }
        assert(count(WATER)==water+stock);
    }
}

// A level, supported bed cannot slide on its own. Open a one-cell lip.
static void erosion(void) {
    isolatedTank();
    box(2,2,W-4,H-4,ROCK);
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
    assert(bank && nearby(SAND,136,65,25,1)<25); // The next grain can replace the first.
    for (int y=2;y<H-2;y++) assert(game.left[y]>game.right[y]);
}

// The new contact must react on the next tick, without a reload or full scan.
static void contactWake(void) {
    const Point sides[]={{0,-1},{0,1},{-1,0},{1,0}};
    for (int i=0;i<4;i++) {
        isolatedTank();
        box(2,2,W-4,H-4,ROCK);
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
        assert(count(OBSIDIAN)==1 && game.vents[0].life);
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
    assert(game.cell[76][150]==OBSIDIAN);
    for (int i=0;i<right;i++) assert(game.cell[76][154+i]==OBSIDIAN);
    for (int i=0;i<blocked;i++) assert(game.cell[81][140+i]==OBSIDIAN);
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
    assert(game.vy<0 && game.cell[81][146]==OBSIDIAN && game.cell[101][150]==OBSIDIAN);
    for (int i=0;i<VENTS;i++) assert(game.vents[i].life && plume(&game,&game.vents[i]));
}

static void invincible(void) {
    dive(&game,42);
    box(258,30,85,96,ROCK);
    box(259,31,83,94,LAVA);
    assert(relocate(&game,(Point){300,80}));
    int lava=count(LAVA);
    game.tank=45; game.fluid=WATER;
    drive(600,DOWN);
    assert(py(&game)==121 && game.wet && game.grounded && game.mode==PLAY);
    assert(game.tank==45 && !game.trip.x && count(LAVA)==lava);
    assert(saveGame(&game) && loadGame(&game) && py(&game)==121 && game.wet);
    drive(50,UP|RIGHT);
    assert(py(&game)<100 && px(&game)>310);
    drive(1,0);

    // A lava boost leaves visible droplets even without a steam vent.
    drive(6,JET);
    assert(!steamAt(&game,px(&game),py(&game),3));
    capture("lava-boost");
    int droplets=0;
    for (int j=128;j<152;j++) for (int i=148;i<=172;i++) droplets+=pixels[j][i]==0xffff6329;
    assert(droplets);
    drive(1,0);

    // Sealed liquids overlap the suit. Don't consume either or entomb the
    // player. Mining a way out and leaving wakes the deferred contact.
    dive(&game,42);
    box(278,42,45,46,ROCK);
    box(298,57,5,7,LAVA);
    game.cell[63][300]=WATER;
    assert(relocate(&game,(Point){300,60}));
    drive(180,0);
    assert(px(&game)==300 && py(&game)==60 && game.cell[63][300]==WATER);
    assert(game.cell[62][300]==LAVA && !game.vents[0].life);
    drive(34,UP|JET|FIRE);
    assert(py(&game)<45 && game.vents[0].life);
    drive(1,0);
}

static void goldEscape(void) {
    for (int d=-1;d<=1;d++) {
        dive(&game,42);
        int b=H-6;
        box(260,b-40,81,44,AIR);
        assert(relocate(&game,(Point){300,b}));
        game.cell[b-4][300]=game.cell[b+3][297]=game.cell[b+3][303]=ORE;
        int gold=count(ORE);
        drive(12,JET|RIGHT);
        assert(px(&game)==300 && py(&game)==b);
        drive(1,0);
        drive(30,FIRE|(d<0 ? LEFT : d ? RIGHT : UP|JET));
        assert(d ? (px(&game)-300)*d>8 : b-py(&game)>15);
        assert(count(ORE)==gold && !game.trip.x);
        drive(1,0);
    }
}

static void sendKey(SDL_Scancode code,int down) {
    SDL_Event e={0};
    e.key.scancode=code; e.key.down=down;
    e.type=down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    assert(SDL_PushEvent(&e));
}

static void pumpKeys(void) {
    for (int reverse=0;reverse<2;reverse++) {
        int first=reverse ? SDL_SCANCODE_X : SDL_SCANCODE_Y;
        int second=reverse ? SDL_SCANCODE_Y : SDL_SCANCODE_X;
        dive(&game,42);
        game.tank=45; game.fluid=WATER;
        sendKey(first,1); tick();
        if (!reverse) {
            sendKey(SDL_SCANCODE_V,1); sendKey(SDL_SCANCODE_V,0); tick();
            assert(held()==INTAKE);
        }
        int amount=game.tank;
        sendKey(second,1); sendKey(first,0); tick(); tick();
        assert(game.pumping==(INTAKE|POUR) && !game.pulse && game.tank==amount);
        sendKey(second,0); tick();
        assert(!held() && !game.pumping);
        sendKey(first,1); sendKey(second,1); sendKey(first,0); tick(); tick();
        assert(game.pumping==(INTAKE|POUR) && game.tank==amount);
        sendKey(second,0); tick();
        int a=reverse ? POUR : INTAKE,b=reverse ? INTAKE : POUR;
        // A complete tap followed by a hold is not a chord.
        sendKey(first,1); sendKey(first,0); sendKey(second,1); tick(); tick();
        assert(game.pumping==b);
        sendKey(second,0); tick();
        drive(1,a);
        amount=game.tank;
        drive(0,a|b); drive(2,b);
        assert(game.pumping==(INTAKE|POUR) && game.tank==amount);
        drive(1,0);
        sendKey(SDL_SCANCODE_X,1); tick(); sendKey(SDL_SCANCODE_X,0); tick();
        assert(game.tank<amount);
    }
}

// Inspect the scene itself after the first transfer tick, with no second
// cell available. The gauge and diver are outside this sample.
static int streamPixels(int m) {
    draw(&game,pixels,"BAYX");
    int n=0;
    for (int j=116;j<=124;j++) for (int i=179;i<190;i++)
        n+=pixels[j][i]==0xfffff7ce || pixels[j][i]==(m==WATER ? 0xff24dfff : 0xffff6329) ||
           pixels[j][i]==(m==WATER ? 0xff77fce0 : 0xffffc257);
    return n;
}

static void lastCell(int m) {
    for (int in=0;in<=1;in++) for (int hold=0;hold<=1;hold++) {
        dive(&game,42);
        if (in) {
            game.cell[60][124]=m;
            box(123,61,3,1,ROCK);
        } else {
            game.tank=1; game.fluid=m;
        }
        int action=in ? INTAKE : POUR;
        drive(1,action);
        assert(game.stream==m && game.target.x==(in ? 124 : 118));
        for (int i=2;i<=6;i++) {
            drive(1,hold ? action : 0);
            assert(!game.stream && game.tank==in && streamPixels(m)>20);
        }
        char name[48];
        snprintf(name,sizeof name,"last-%d-%s-%d",m,in ? "in" : "out",hold);
        capture(name);
        if (hold) drive(1,BRACE|LEFT|action);
        else drive(12,0);
        assert(!game.pulse && !streamPixels(m));
        drive(1,0);
    }
}

static void closePump(int m) {
    for (int down=0;down<2;down++) {
        dive(&game,42);
        int x=down ? 102 : 108,y=down ? 63 : 60;
        game.cell[y][x]=m;
        if (!down) box(x-1,y+1,3,1,ROCK);
        int action=INTAKE|BRACE|(down ? DOWN : RIGHT);
        drive(1,action);
        assert(game.stream==m && game.tank==1 && game.target.x==x && game.target.y==y);
        char name[48];
        snprintf(name,sizeof name,"close-%d-%d",m,down);
        capture(name);
        if (down) {
            // Compare against the same scene without the pickup. No part
            // of the effect belongs below the last cell, even inside rock.
            static uint32_t dry[240][320];
            int pulse=game.pulse;
            game.pumping=game.pulse=0;
            game.dy=-1; // keep the idle pickaxe out of the floor sample
            draw(&game,dry,"BAYX");
            game.dy=1;
            game.pumping=INTAKE; game.pulse=pulse;
            for (int j=127;j<160;j++)
                assert(!memcmp(pixels[j]+140,dry[j]+140,40*sizeof(uint32_t)));
        }
        drive(5,down ? 0 : action);
        assert(!game.stream && game.pulse>0 && game.pulseFluid==m && game.tank==1);
        capture(strcat(name,"-late"));
        drive(1,POUR|BRACE|LEFT);
        assert(!game.tank && game.stream==m && game.pulse<0);
        drive(5,POUR);
        assert(!game.stream && game.pulse<0 && game.pulseFluid==m);
        drive(1,INTAKE|BRACE|UP);
        assert(!game.pulse && !game.stream);
        drive(1,0);
    }
}

static void thinWalls(int m) {
    static uint32_t dry[240][320];
    dive(&game,42);
    box(105,44,40,32,AIR);
    box(105,61,35,1,ROCK);
    box(119,45,1,30,ROCK);
    game.tank=1; game.fluid=m;
    drive(1,POUR);
    assert(!game.tank && game.cell[60][118]==m);
    for (int i=0;i<6;i++) {
        assert(streamPixels(m)>20);
        if (!i) capture(m==WATER ? "thin-water" : "thin-lava");
        // Compare both the far side of the shelf and the far side of
        // the end wall with the same scene without the transfer effect.
        int pulse=game.pulse;
        game.pumping=game.pulse=0; game.dx=-1;
        draw(&game,dry,"BAYX");
        game.pulse=pulse; game.dx=1;
        Point c=camera(&game);
        for (int y=98;y<145;y++) for (int x=168;x<214;x++)
            if (y>=2*62+c.y || x>=2*120+c.x) assert(pixels[y][x]==dry[y][x]);
        drive(1,0);
    }
}

static void residual(void) {
    for (int rise=0;rise<=1;rise++) for (int hold=0;hold<=1;hold++) {
        dive(&game,42);
        box(80,40,58,50,AIR);
        box(111,rise ? 40 : 61,1,20,ROCK);
        game.tank=1; game.fluid=WATER;
        if (!rise) game.vy=220;
        drive(1,POUR);
        assert(game.stream==WATER);
        int action=(rise ? JET : 0)|(hold ? POUR : 0);
        drive(1,action);
        assert(game.pulse && !game.stream && game.pumpBlocked==hold);
        assert(game.origin.y==60 && game.trail.y==60);
        // The fading jet stays on the launch row. Even the thick edges
        // must leave the overhang alone.
        if (!hold) {
            static uint32_t dry[240][320];
            draw(&game,pixels,"BAYX");
            int pulse=game.pulse;
            game.pulse=0; game.dy=1; game.dx=0;
            draw(&game,dry,"BAYX");
            game.pulse=pulse; game.dy=0; game.dx=1;
            Point c=camera(&game);
            int x=222+c.x,y=2*(rise ? 59 : 61)+c.y;
            for (int j=y;j<=y+1;j++) assert(!memcmp(pixels[j]+x,dry[j]+x,2*sizeof(uint32_t)));
        }
        drive(4,action);
        char name[48];
        snprintf(name,sizeof name,"overhang-%s-%s",rise ? "up" : "down",hold ? "held" : "released");
        capture(name);
        assert(game.pulse && !game.tank);
        drive(1,0);
    }
    dive(&game,42);
    game.cell[60][108]=WATER;
    box(107,61,3,1,ROCK);
    drive(1,INTAKE);
    assert(game.pulse && game.tank==1);
    drive(1,FIRE);
    assert(game.cooldown==SWING && game.hit.x && !game.pulse);
    capture("mine-after-intake");
    Point c=camera(&game);
    assert(pixels[game.hit.y*2+1+c.y][game.hit.x*2+1+c.x]==0xfffff7ce);
    drive(1,0);

    dive(&game,42);
    // At step 10 the (20,2) ray clears the rock. A ray rebuilt from
    // the (11,1) pickup instead rounds down onto the rock.
    game.cell[60][118]=ROCK;
    game.cell[61][119]=WATER;
    box(118,62,3,1,ROCK);
    drive(2,INTAKE);
    assert(game.tank==1 && !game.stream && !game.pumpBlocked);
    assert(game.trail.x==119 && game.trail.y==61 && streamPixels(WATER)>20);
    capture("offset-intake");
    drive(1,0);

    static uint32_t released[240][320];
    for (int hold=0;hold<=1;hold++) {
        dive(&game,42);
        game.tank=1; game.fluid=LAVA;
        box(113,61,4,1,ROCK);
        game.cell[60][115]=WATER;
        drive(1,POUR);
        drive(1,hold ? POUR : 0);
        assert(!game.tank && game.cell[60][114]==OBSIDIAN && game.cell[60][115]==AIR);
        assert(game.pulse<0 && game.trail.x==113 && game.pumpBlocked==hold);
        capture(hold ? "cooled-held" : "cooled-released");
        assert((pixels[8][188]==0xffff5390)==hold);
        if (!hold) memcpy(released,pixels,sizeof released);
        else for (int y=112;y<=128;y++)
            assert(!memcmp(pixels[y]+172,released[y]+172,20*sizeof(uint32_t)));
        drive(1,0);
    }

    dive(&game,42);
    game.cell[60][107]=WATER;
    box(106,61,3,1,ROCK);
    drive(1,INTAKE);
    drive(1,JET);
    assert(py(&game)==59 && game.tank==1 && game.pulse>0 && game.trail.x==107);
    capture("boost-pickup");
    assert(pixels[122][160]==0xff77fce0 && pixels[14][212]==0xfffff7ce);
    drive(1,0);

    dive(&game,42);
    game.tank=1; game.fluid=WATER;
    box(107,61,3,1,ROCK);
    sendKey(SDL_SCANCODE_X,1); sendKey(SDL_SCANCODE_X,0);
    sendKey(SDL_SCANCODE_SPACE,1); sendKey(SDL_SCANCODE_SPACE,0);
    tick(); tick();
    assert(game.cooldown==SWING-1 && game.hit.x && !game.tank && game.pulse<0);
    capture("mine-after-tap");
    c=camera(&game);
    assert(pixels[game.hit.y*2+1+c.y][game.hit.x*2+1+c.x]==0xfffff7ce);
    drive(1,0);
}

static void buriedHome(void) {
    dive(&game,42);
    box(home.x-10,home.y-11,21,15,ORE);
    // The first relocation candidates sit just outside the landing.
    game.cell[56][81]=OBSIDIAN;
    game.cell[56][82]=SAND;
    game.cell[home.y][home.x]=WATER;
    game.cell[home.y][home.x+1]=LAVA;
    int gold=count(ORE),water=count(WATER),lava=count(LAVA);
    assert(!relocate(&game,home) && atHome(&game) && clear(&game,px(&game),py(&game)));
    assert(game.cell[56][81]==OBSIDIAN && game.cell[56][82]==SAND);
    assert(count(ORE)==gold && count(WATER)==water && count(LAVA)==lava);
    capture("buried-home");
    assert(saveGame(&game) && loadGame(&game) && atHome(&game));
    assert(game.cell[56][81]==OBSIDIAN && game.cell[56][82]==SAND);
    assert(count(ORE)==gold && count(WATER)==water && count(LAVA)==lava);
}

static void pumping(int m) {
    isolatedTank();
    box(265,34,72,81,ROCK);
    box(266,35,70,50,AIR);
    box(266,76,70,38,m);
    box(290,64,8,1,ROCK);
    assert(relocate(&game,(Point){295,60}));
    int total=count(m);
    drive(3,INTAKE|DOWN|BRACE);
    assert(!game.tank && !game.stream); // solid shelf
    drive(4,INTAKE|POUR|BRACE|DOWN|RIGHT);
    drive(4,INTAKE|BRACE|DOWN|RIGHT);
    assert(!game.tank && !game.stream);
    drive(1,0);
    drive(5,INTAKE|BRACE|DOWN|RIGHT);
    assert(game.tank && game.stream==m && game.target.y>=76 && game.fluid==m);
    capture(m==WATER ? "intake" : "lava-in");
    drive(3,INTAKE|BRACE);
    capture(m==WATER ? "intake2" : "lava-in2");
    assert(count(m)+game.tank==total);
    assert(saveGame(&game));
    int amount=game.tank;
    drive(1,0);
    assert(loadGame(&game) && game.fluid==m && game.tank==amount);
    drive(1,START|INTAKE);
    drive(1,INTAKE); drive(1,START|INTAKE); drive(10,INTAKE);
    assert(game.tank==amount && !game.stream);
    drive(1,0);
    drive(180,INTAKE|BRACE|DOWN|RIGHT);
    assert(game.tank==CAPACITY && !game.stream && game.fluid==m);
    assert(count(m)+game.tank==total);
    drive(1,0);
    drive(4,POUR|UP|RIGHT|BRACE);
    assert(game.tank<CAPACITY && game.stream==m && game.target.y<60);
    capture(m==WATER ? "output" : "lava-out");
    drive(3,POUR|BRACE);
    assert(game.stream==m);
    capture(m==WATER ? "output2" : "lava-out2");
    amount=game.tank;
    drive(1,0);
    int other=m==WATER ? LAVA : WATER;
    box(273,52,10,12,other); box(272,52,1,13,ROCK); box(283,52,1,13,ROCK);
    box(273,64,10,1,ROCK);
    drive(3,INTAKE|BRACE|LEFT);
    assert(game.tank==amount && game.fluid==m && !game.stream);
    box(283,52,1,13,AIR);
    drive(2,INTAKE|BRACE|LEFT);
    assert(game.tank==amount && !game.stream);
    capture("blocked");
    drive(1,0);
    drive(180,POUR|BRACE|RIGHT);
    assert(!game.tank && !game.stream && !game.fluid && count(m)==total);
    drive(1,0);
    drive(1,INTAKE|BRACE|LEFT);
    assert(game.tank && game.fluid==other);
    drive(1,0);
}

// Check the deposited cells themselves before the next tick's gravity.
static void forwardJet(int m,int d) {
    enum { STILL, WALK, DROP, AFTER_DOWN, RISING, DIVING, VERTICAL, WALL };
    int side=d<0 ? LEFT : RIGHT;
    for (int test=STILL;test<=WALL;test++) {
        dive(&game,42);
        box(220,20,161,121,ROCK);
        box(221,21,159,119,AIR);
        if (test==STILL || test==WALK || test==AFTER_DOWN) box(221,84,159,1,ROCK);
        if (test==WALL) box(300+d*10,21,1,119,ROCK);
        assert(relocate(&game,(Point){300,80}));
        game.tank=CAPACITY; game.fluid=m;
        drive(1,BRACE|side);
        if (test==WALK) drive(12,side);
        if (test==AFTER_DOWN || test==DROP) drive(12,DOWN);
        if (test==DROP) assert(game.vy>0 && py(&game)>80);
        if (test==WALK) assert((px(&game)-300)*d>0);
        int vertical=test==RISING ? -1 : test==DIVING || test==VERTICAL;
        int dir=test==WALK || test==RISING || test==DIVING ? side : 0;
        if (vertical) dir|=vertical<0 ? UP : DOWN;
        drive(1,dir|POUR);
        int x=px(&game),y=py(&game),added=0;
        for (int j=21;j<140;j++) for (int i=221;i<380;i++) if (game.cell[j][i]==m) {
            added++;
            if (test!=VERTICAL) assert((i-x)*d>=12);
            if (vertical) assert((j-y)*vertical>=12);
            else assert(abs(j-y)<=4);
        }
        assert(added+game.tank==CAPACITY);
        if (test==WALL) assert(!added && !game.stream);
        else {
            assert(added && game.stream==m && game.cell[game.target.y][game.target.x]==m);
            drive(5,POUR|(test==WALK ? side : 0));
            assert(game.dx==d && !game.dy && (game.target.x-px(&game))*d>=30);
            assert(game.cell[game.target.y][game.target.x]==m);
            if (test==AFTER_DOWN || test==DROP) {
                char name[48];
                snprintf(name,sizeof name,"%s-%s-%s",m==LAVA ? "lava" : "water",
                         d<0 ? "left" : "right",test==DROP ? "drop" : "level");
                capture(name);
            }
        }
        drive(1,0);
    }
}

static void gauges(void) {
    dive(&game,42);
    capture("empty");
    assert(pixels[3][246]==0xff080d21 && pixels[17][316]==0xff080d21);
    assert(pixels[7][253]==0xfffff7ce && pixels[10][253]==0xff080d21);
    for (int i=0;i<10;i++) assert(pixels[10][262+i*5]==0xff293853);
    for (int m=WATER;m<=LAVA;m+=LAVA-WATER) {
        game.fluid=m;
        for (int level=0;level<3;level++) {
            game.tank=(int[]){1,CAPACITY/2,CAPACITY}[level];
            char name[48];
            snprintf(name,sizeof name,"%s-%s",m==LAVA ? "lava" : "water",
                     level==0 ? "low" : level==1 ? "half" : "full");
            capture(name);
            int filled=level==0 ? 1 : level==1 ? 20 : 40;
            uint32_t color=m==WATER ? 0xff24dfff : 0xffff6329;
            for (int i=0;i<40;i++)
                assert(pixels[10][262+i+i/4]==(i<filled ? color : 0xff293853));
            assert((pixels[6][315]==0xfffff7ce)==(level==2));
            // The flame's left tongue extends beyond the drop's outline.
            assert((pixels[7][249]!=0xff080d21)==(m==LAVA));
        }
    }
    game.mode=PAUSED;
    game.trip=(Point){200,200};
    relocate(&game,home);
    game.choice=1;
    capture("full-pause");
    assert(pixels[10][310]==0xffff6329);
}

static void pumpCorners(void) {
    dive(&game,42);
    box(106,32,1,32,ROCK);
    box(102,56,4,1,ROCK);
    box(107,33,12,23,WATER);
    game.cell[56][106]=WATER;
    step(&game,UP|RIGHT|INTAKE|BRACE,INTAKE);
    assert(!game.tank && !game.stream);
    game.tank=10; game.fluid=LAVA;
    step(&game,UP|RIGHT|POUR|BRACE,POUR);
    assert(game.tank==10 && !game.stream && !game.vents[0].life);
    assert(key(SDL_SCANCODE_Y)==INTAKE);
    assert(key(SDL_SCANCODE_X)==POUR && key(SDL_SCANCODE_R)==BRACE);
}

static void steamPixels(void) {
    static uint32_t dry[240][320];
    for (int d=-1;d<=1;d+=2) {
        dive(&game,42);
        box(124,35,40,75,AIR);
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

// A brim-full basin with the summit five cells below the surface, then
// the same dry pile hit by a single pumped drop falling from above.
static void meltPile(int grain,int dry) {
    dive(&game,42);
    box(2,2,W-4,H-4,ROCK);
    box(80,25,240,39,AIR);
    box(106,64,98,46,dry ? AIR : LAVA);
    for (int j=0;j<41;j++) box(155-j,69+j,2*j+1,1,grain);
    assert(count(grain)==1681 && count(LAVA)==(dry ? 0 : 2827));
    if (dry) {
        settle(&game); // Let the undisturbed pile sleep.
        assert(relocate(&game,(Point){139,60}));
        game.tank=1; game.fluid=LAVA;
        step(&game,POUR,POUR);
        assert(!game.tank && game.cell[60][155]==LAVA);
        for (int t=0;t<8;t++) settle(&game);
        assert(game.cell[68][155]==LAVA && count(grain)==1681);
    } else capture(grain==ORE ? "submerged-gold" : "submerged-sand");
    assert(relocate(&game,(Point){300,60})); // entirely offscreen
    for (int t=1;t<=120;t++) {
        settle(&game);
        if (t==1) assert(game.cell[69][155]==LAVA);
        if (t==20) assert(saveGame(&game) && loadGame(&game));
        if (t==1 || t==20 || t==41 || t==120) {
            int remaining=count(grain);
            assert(remaining+count(LAVA)==(dry ? 1682 : 4508));
            if (!dry && t<=41) assert(remaining==(41-t)*(41-t));
            if (t==120) assert(!remaining);
        }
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
        assert(game.cell[61][150]==OBSIDIAN && game.cell[60][150-d]==AIR);
        assert(game.cell[61][150+d]==LAVA && game.vents[0].life);
    }
}

// A broad pour must keep exposing fresh liquid, including across a reload.
static void obsidian(int pool) {
    int drop=pool==LAVA ? WATER : LAVA;
    isolatedTank();
    box(2,2,W-4,H-4,ROCK);
    box(84,20,130,41,AIR);
    box(120,61,80,4,drop);
    box(120,65,80,30,pool);
    assert(relocate(&game,(Point){111,57}));
    step(&game,0,0);
    assert(count(OBSIDIAN)==80 && count(drop)==240 && count(pool)==2320);
    for (int i=1;i<16;i++) step(&game,0,0);
    int grains=count(OBSIDIAN);
    assert(grains>240 && count(drop)+grains==320 && count(pool)+grains==2400);
    capture(pool==WATER ? "obsidian-water" : "obsidian-lava");
    static Game resumed;
    assert(saveGame(&game) && loadGame(&resumed));
    for (int i=0;i<180;i++) {
        assert(!memcmp(game.cell,resumed.cell,sizeof game.cell));
        step(&game,0,0);
        step(&resumed,0,0);
    }
    assert(count(OBSIDIAN)==320 && !count(drop) && count(pool)==2080);
    for (int y=2;y<H-2;y++) assert(game.left[y]>game.right[y]);
    for (int x=120;x<200;x++) {
        assert(game.cell[94][x]==OBSIDIAN);
        for (int y=61;y<94;y++) if (game.cell[y][x]==OBSIDIAN) assert(game.cell[y+1][x]==OBSIDIAN);
    }
    capture(pool==WATER ? "obsidian-water-bed" : "obsidian-lava-bed");

    // Pump directly over a pool. Displaced liquid must never vanish.
    isolatedTank();
    box(2,2,W-4,H-4,ROCK);
    box(100,20,110,45,AIR);
    box(100,64,18,1,ROCK);
    box(120,65,80,30,pool);
    assert(relocate(&game,(Point){111,60}));
    game.tank=CAPACITY; game.fluid=drop;
    for (int i=0;i<200;i++) step(&game,i<30 ? POUR : 0,0);
    assert(!game.tank && !count(drop) && count(OBSIDIAN)==CAPACITY && count(pool)==2400-CAPACITY);
}

static void undermine(void) {
    // A pickaxe removes a supporting ledge. The grain can fall again,
    // stop on the helmet, then fall clear when the diver leaves.
    dive(&game,42);
    box(140,32,40,52,ROCK);
    box(141,33,38,47,AIR);
    box(145,60,11,1,ROCK);
    game.cell[59][150]=OBSIDIAN;
    assert(relocate(&game,(Point){150,71}));
    settle(&game);
    step(&game,UP|FIRE,0);
    assert(game.cell[60][150]==OBSIDIAN);
    for (int i=0;i<10;i++) settle(&game);
    assert(game.cell[67][150]==OBSIDIAN && clear(&game,150,71));
    assert(relocate(&game,(Point){170,70}));
    for (int i=0;i<20;i++) settle(&game);
    assert(game.cell[79][150]==OBSIDIAN);
}

static void sealedCorners(void) {
    const int materials[]={ORE,SAND,WATER,LAVA,OBSIDIAN,OIL,RUBBLE};
    for (int d=-1;d<=1;d+=2) for (size_t i=0;i<sizeof materials/sizeof materials[0];i++) {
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
        step(&game,0,0);
        assert(game.vy>0); // No lift across the divider.
        box(x-3,65,7,1,ROCK);
        game.cell[64][x+d*2]=LAVA;
        step(&game,0,0);
        assert(px(&game)==x && !atHome(&game));
        box(150+d,57,1,7,AIR);
        relocate(&game,(Point){x,60});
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
    relocate(&game,(Point){209,55});
    drive(18,DOWN|BRACE|INTAKE);
    assert(game.fluid==WATER);
    relocate(&game,(Point){a-28,48});
    drive(7,DOWN|RIGHT|BRACE|POUR);
    assert(game.stream==WATER && game.vents[0].life);
    capture("pour");
    drive(1,0);
    dive(&game,42);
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
    assert(game.cell[45][150]==OBSIDIAN && game.cell[44][151]==AIR);

    // The vent lasts even after reloading mid-plume.
    dive(&game,42);
    memset(game.logs,0,sizeof game.logs);
    box(155,20,90,75,AIR);
    box(194,76,3,1,ROCK);
    game.cell[75][195]=LAVA; game.cell[74][195]=WATER;
    relocate(&game,(Point){195,68});
    drive(1,0);
    assert(game.vy<0 && game.cell[75][195]==OBSIDIAN && game.vents[0].life==STEAM);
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
    game.tank=45; game.fluid=WATER;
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
        snprintf(paths[i],sizeof paths[i],"%s/siltwake-v10-%d.sav",getenv("XDG_DATA_HOME"),i);
        FILE *f=fopen(paths[i],"rb");
        assert(f && !fseek(f,4,SEEK_SET) && fread(&seq[i],4,1,f)==1);
        assert(!fseek(f,0,SEEK_END) && ftell(f)<135000);
        printf("slot %d: %ld bytes\n",i,ftell(f));
        assert(!fclose(f));
    }
    char *latest=paths[seq[0]<seq[1]];
    FILE *f=fopen(latest,"wb");
    assert(f && fputs("broken",f)>=0 && !fclose(f));
    assert(loadGame(&game) && game.tank==45 && !memcmp(game.cell,saved.cell,sizeof game.cell));
    // An unreadable sibling must block writes even with one good slot.
    assert(!remove(latest) && !mkdir(latest,0700));
    assert(loadGame(&game) && game.saveError && !saveGame(&game));
    assert(!remove(latest) && loadGame(&game) && !game.saveError);
    assert(saveGame(&game));
    // The safe landing search cannot respawn inside shifted material.
    memset(&game.cell[py(&game)][px(&game)-2],SAND,5);
    assert(saveGame(&game) && loadGame(&game) && clear(&game,px(&game),py(&game)));
    char tmp[1024];
    snprintf(tmp,sizeof tmp,"%s/siltwake-v10-write.tmp",getenv("XDG_DATA_HOME"));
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
        if (i) { drive(1,0); drive(1,RIGHT); drive(1,FIRE); assert(game.mode==DISCARD); }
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
    capture("failure");
    drive(1,RIGHT); drive(1,FIRE); assert(game.mode==DISCARD);
    capture("discard");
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
    } else if (scenario==3) {
        for (int i=0;i<50;i++) step(&game,RIGHT,0);
    } else if (scenario==2) {
        Point log=game.logs[1];
        assert(relocate(&game,(Point){log.x-10,log.y-3}));
    } else {
        // A grain rests on the helmet until the diver moves out from under it.
        game.cell[56][102]=SAND;
    }
    full=game;
    for (int i=0;i<400;i++) {
        int keys=scenario<0 ? (i<80 ? DOWN|FIRE : RIGHT|FIRE|JET) : command(i,scenario);
        if (scenario==2) keys=i ? 0 : LEFT|FIRE|BRACE;
        if (scenario==3) keys=i ? 0 : FIRE;
        for (int y=2;y<H-2;y++) {
            full.left[y]=2;
            full.right[y]=W-3;
        }
        step(&game,keys,0);
        step(&full,keys,0);
        assert(!memcmp(game.cell,full.cell,sizeof game.cell));
        assert(game.seed==full.seed && game.x==full.x && game.y==full.y);
        // Before the next swing, the grain has rolled off and landed on the shelf.
        if (scenario==2) assert(!memcmp(game.logs,full.logs,sizeof game.logs));
        if ((scenario==0 || scenario==1) && i==12) assert(game.cell[63][scenario ? 101 : 103]==SAND && px(&game)!=102);
    }
}

static void edges(void) {
    isolatedTank();
    for (int y=2;y<H-2;y++) memset(&game.cell[y][2],AIR,W-4);
    for (int v=-1;v<=1;v++) for (int u=-1;u<=1;u++) {
        if (!u && !v) continue;
        int x=u<0 ? 4 : u ? W-5 : W/2, y=v<0 ? 5 : v ? H-6 : H/2;
        assert(clear(&game,x,y) && !clear(&game,x+u,y+v));
        game.dx=u; game.dy=v;
        for (int sub=0;sub<SCALE;sub+=127) {
            game.x=x*SCALE+sub; game.y=y*SCALE+sub;
            draw(&game,pixels,"BAYX");
            int mx=7+x/24,my=7+y/24;
            assert(pixels[my][mx]==0xfffff7ce);
            assert(pixels[my+(v>0 ? -2 : 2)][mx+(u>0 ? -3 : 3)]==0xff99b9d8);
            // Red belt and gold suit stay on the same pixels.
            assert(pixels[120][160]==0xfff84651 && pixels[119][158]==0xffdf8736);
            int varied=0, i=160+u*100,j=120+v*60;
            for (int k=1;k<30;k++) varied|=pixels[j][i]!=pixels[j+k][i];
            assert(varied);
        }
    }
    capture("rim");

    // Thin deposits on the last row of a chart tile and a mixed pool.
    game.cell[71][244]=ORE;
    game.cell[71][284]=SAND;
    game.cell[60][300]=WATER;
    game.cell[69][300]=LAVA;
    draw(&game,pixels,"BAYX");
    assert(pixels[9][17]==0xffffed57 && pixels[9][18]==0xffb7a692);
    assert(pixels[9][19]==0xffff5539);
}

// Sweep the same empty shaft in both directions. Fixed scenery should never
// jump at a boundary or depend on the previous frame. Keep the suit bright.
static void depths(void) {
    static uint32_t previous[240][320];
    unsigned hashes[101];
    int maxDelta=0;
    uint64_t drawTime=0;
    dive(&game,42);
    box(600,2,200,H-4,AIR);
    memset(game.logs,0,sizeof game.logs);
    game.x=700*SCALE;
    for (int z=0;z<4;z++) for (int d=1;d>=-1;d-=2) {
        for (int n=-50;n<=50;n++) {
            int offset=d*n;
            game.y=(boundaries[z]+offset)*SCALE;
            uint64_t start=clock_gettime_nsec_np(CLOCK_MONOTONIC_RAW);
            draw(&game,pixels,"BAYX");
            drawTime+=clock_gettime_nsec_np(CLOCK_MONOTONIC_RAW)-start;
            unsigned h=0;
            for (int j=0;j<240;j++) for (int i=0;i<320;i++) {
                if (i<95 && j<90) continue; // chart marker
                h=h*31+pixels[j][i];
                if (n==-50) continue;
                for (int k=0;k<24;k+=8) {
                    int diff=abs((int)((pixels[j][i]>>k)&255)-(int)((previous[j][i]>>k)&255));
                    if (diff>maxDelta) maxDelta=diff;
                }
            }
            if (d==1) hashes[offset+50]=h;
            else assert(hashes[offset+50]==h);
            assert(pixels[120][160]==0xfff84651);
            memcpy(previous,pixels,sizeof previous);
            if (offset==-48 || offset==48 || abs(offset)<=1) {
                char name[64];
                snprintf(name,sizeof name,"depth-%d-%s-%d",boundaries[z],d>0 ? "down" : "up",offset);
                capture(name);
            }
        }
        assert(hashes[2]!=hashes[98]);
    }
    printf("Depth sweeps: 808 frames, max channel step %d, mean draw %.3f ms\n",maxDelta,drawTime/808e6);
    assert(maxDelta<=8);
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
    assert(!strcmp(padLabels(SDL_GetGamepadType(pad)),"BAYX"));
    assert(!strcmp(padLabels(SDL_GAMEPAD_TYPE_XBOX360),"ABXY"));
    assert(!strcmp(padLabels(SDL_GAMEPAD_TYPE_XBOXONE),"ABXY"));
    SDL_FlushEvents(SDL_FIRSTEVENT,SDL_LASTEVENT);
    assert(!loadGame(&game) && !game.saveError);
    chain();
    ignition();
    ingredients();
    survey();
    rivers();
    diversion();
    mouths();
    driftingDeck();
    sandDam();
    discoveries();
    openingRoute();
    lakeReserves();
    pressure();
    soak();
    edges();
    depths();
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
    invincible();
    goldEscape();
    pumpKeys();
    thinWalls(WATER); thinWalls(LAVA);
    residual();
    buriedHome();
    lastCell(WATER); lastCell(LAVA);
    closePump(WATER); closePump(LAVA);
    pumping(WATER); pumping(LAVA);
    for (int d=-1;d<=1;d+=2) { forwardJet(WATER,d); forwardJet(LAVA,d); }
    gauges();
    pumpCorners();
    steamWall();
    steamPixels();
    for (int dry=0;dry<=1;dry++) {
        meltPile(SAND,dry);
        meltPile(ORE,dry);
    }
    meltResume();
    meltCool();
    obsidian(WATER); obsidian(LAVA);
    undermine();
    sealedCorners();
    rafting();
    foundry();
    saves();
    for (int i=-1;i<=3;i++) spans(i);
    for (int i=-1;i<=1;i++) paced(i);
    SDL_CloseGamepad(pad);
    SDL_JoystickClose(js);
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(surface);
    SDL_Quit();
    puts("PASS erosion, logs, gold, lava, steam, recovery, controller routes, menus and exit");
}
