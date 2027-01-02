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
#include "volume.h"

static SDL_Joystick *js;
static int stick, swam;

static int canBuild(const Game *g,int *target) {
    Piece p;
    return resolveBuild(g,&p,target);
}

static int count(int material) {
    int n=0;
    for (int j=0;j<H;j++) for (int i=0;i<W;i++) {
        int m=game.cell[j][i];
        assert(m<=EARTH || m==BUILT);
        assert((m==RIM)==(i<2 || j<2 || i>=W-2 || j>=H-2));
        n+=m==material;
    }
    return n;
}

static int materialBalance(void) {
    return heldLiquid(&game)+count(WATER)+count(ICE)-(int)game.released-game.riverDelta
        -count(LAVA)-count(ORE)-count(SAND)-(int)game.minedSand-game.sprayDelta;
}

static void tick(void) {
    webTick();
    Point cam=camera(&game);
    assert(game.mode==BUILD || (abs(cam.x+game.x/128+1-160)<=14 && abs(cam.y+game.y/128+1-120)<=20));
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
    assert(!SDL_JoystickSetVirtualButton(js,5,!!(command&SHOOT)));
    assert(!SDL_JoystickSetVirtualButton(js,6,!!(command&CYCLE)));
    assert(!SDL_JoystickSetVirtualButton(js,7,!!(command&PREV)));
    assert(!SDL_JoystickSetVirtualButton(js,9,!!(command&BUILD_KEY)));
    assert(!SDL_JoystickSetVirtualButton(js,8,!!(command&BRACE)));
    assert(!SDL_JoystickSetVirtualButton(js,10,!!(command&START)));
    SDL_JoystickUpdate();
    for (int i=0;i<n;i++) tick();
}

static void pickMaterial(int aim) {
    drive(WHEEL,CYCLE);
    drive(1,CYCLE|aim);
    drive(1,CYCLE);
    drive(2,0);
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

// Exercise the original cave routes from the shelf beside the brass pad.
static void caveShelf(unsigned seed) {
    dive(&game,seed);
    assert(relocate(&game,(Point){game.home.x+17,game.home.y}));
}

// Synthetic Build layouts start with all device slots free and no
// background surface emissions affecting their material accounting.
static void workshop(unsigned seed) {
    caveShelf(seed);
    // Keep the synthetic reservoirs closed when dropping the device list.
    for (int y=0;y<H;y++) for (int x=0;x<W;x++)
        if (game.cell[y][x]==BUILT) game.cell[y][x]=ROCK;
    game.count=0;
    game.off[WATER_HEAD]=game.off[VOLCANO]=1;
}

// Position the diver at the upper spillway for its original routes.
static void upperGallery(unsigned seed) {
    workshop(seed);
    assert(relocate(&game,(Point){102,60}));
}

static void galleryRoute(unsigned seed) {
    int y=H-62,x=DX;
    if (game.cell[y][x]!=FRAGILE) x=(COLS-3)*DX;
    int cut=x+82;
    for (int i=x;i<x+2*DX;i++) assert(game.cell[y][i]==FRAGILE);
    assert(relocate(&game,(Point){cut,y-4}));
    for (int i=0;i<20;i++) step(&game,DOWN,0);
    assert(py(&game)==y-4);
    if (!seed) capture("gallery-sealed");
    step(&game,DOWN|FIRE,0);
    assert(game.hit.x);
    for (int i=1;i<60;i++) step(&game,i<50 ? DOWN|FIRE : DOWN,0);
    assert(py(&game)>y+24);
    if (!seed) capture("gallery-open");
    for (int i=0;i<60;i++) step(&game,UP|JET|FIRE,0);
    assert(py(&game)<y);

    // Inside the vault the gold partition blocks both walking and boost.
    assert(relocate(&game,(Point){x+212,y+35}));
    for (int dig=0;dig<=1;dig++) {
        for (int t=0;t<45;t++)
            step(&game,RIGHT|(dig ? FIRE : 0)|(py(&game)>y+35 ? JET : 0),0);
        assert(dig ? px(&game)>x+228 : px(&game)<x+220);
    }
}

// Check the full perimeter after settling, including single-cell leaks.
static void sealed(int x,int y,int w,int h) {
    for (int j=0;j<h;j++) for (int i=0;i<w;i++) {
        int m=game.cell[y+j][x+i];
        assert(m!=LAVA);
        if (!i || !j || i==w-1 || j==h-1) assert(m==ROCK || m==ORE || m==CRACK);
    }
}

static void surveyWorks(void) {
    int buried=0;
    assert(game.count==51);
    for (int y=97;y<H-34;y++) {
        assert(clear(&game,W/2,y));
        for (int i=-2;i<=2;i++) assert(game.cell[y][W/2+i]==AIR);
    }
    for (int i=2;i<game.count;i++) {
        Piece p=game.pieces[i];
        int w=halfWidth(p),h=extent(p.kind);
        for (int k=0;k<i;k++) {
            Piece q=game.pieces[k];
            assert(abs(p.x-q.x)>w+halfWidth(q) || abs(p.y-q.y)>h+extent(q.kind));
        }
        for (int j=-h;j<=h;j++) for (int a=-w;a<=w;a++) {
            int solid=p.kind==WOOD || p.kind==GATE || ((p.kind==BUCKET || p.kind==SPLITTER) && abs(j)<=1);
            int stream=(p.kind==SOURCE && !p.state && a==HALF && j>=2) ||
                (p.kind==DRAIN && p.y==162 && a==-HALF && j<=-3);
            assert(game.cell[p.y+j][p.x+a]==(solid ? BUILT : stream ? WATER : AIR));
        }
        if (p.kind==SOURCE || p.kind==LAVA_SOURCE) assert(p.state==(i!=49));
        if (p.kind==ROTOR) assert(!p.light && !p.turn);
        if (p.kind!=LAMP || abs(p.x-W/2)<DX/4) continue;
        int oil=p.y/DY==8,x=p.x-(oil ? 24 : 1),y=p.y/DY*DY+51;
        assert(game.cell[y+3][x]==ORE);
        assert(game.cell[y+42][x]==(oil ? OIL : WATER));
        sealed(x-51,y,103,63);
        buried|=1<<oil;
    }
    assert(buried==3);
}

static void survey(void) {
    static Game previous;
    uint64_t layouts[128];
    int falls[COLS]={0},lava[ROWS]={0},gold=0;
    for (unsigned seed=0;seed<128;seed++) {
        dive(&game,seed);
        Point home=game.home;
        int sx=home.x+17,sy=home.y;
        assert(game.grounded && !game.wet && game.cell[py(&game)+4][px(&game)]==BUILT);
        assert(relocate(&game,(Point){sx,sy}));
        assert(abs(sx-W/2)<DX/2 && abs(sy-H/2)<DY/2 && atHome(&game));
        assert(game.grounded && !game.wet && clear(&game,sx,sy) && !clear(&game,sx,sy+1));
        assert(clear(&game,home.x,home.y) && game.cell[home.y+4][home.x]==METAL);
        assert(game.springs[HOME_SPRING].x==sx+13 && game.springs[HOME_SPRING].y==sy-28);
        // After the opening trio, each log starts on a lake, never its sand bed.
        for (int i=3;i<LOGS;i++) {
            Point p=game.logs[i];
            if (p.x) assert(game.cell[p.y][p.x]==WATER);
        }
        assert(count(WATER)>8000 && count(SAND)>1500 && count(LAVA)>0);
        assert(count(ICE)>3000 && count(CRACK)>=28);
        int different=0,hot[ROWS]={0},waterSide=0,lavaSide=0;
        uint64_t layout=14695981039346656037ULL;
        for (int y=0;y<H;y++) for (int x=0;x<W;x++) {
            int m=game.cell[y][x];
            if (m==LAVA) hot[y/DY]=1;
            if (m==WATER) waterSide+=x<W/2 ? 1 : -1;
            if (m==LAVA) lavaSide+=x>=W/2 ? 1 : -1;
            if (m==ORE) gold++;
            int rock=m==ROCK;
            different+=rock!=(previous.cell[y][x]==ROCK);
            layout=(layout^rock)*1099511628211ULL;
        }
        for (unsigned i=0;i<seed;i++) assert(layouts[i]!=layout);
        assert(waterSide>0 && lavaSide>0);
        layouts[seed]=layout;
        if (seed) assert(different>W*H/6);
        previous=game;
        caveShelf(seed);
        assert(!memcmp(&game,&previous,sizeof game));
        for (int i=0;i<ROWS;i++) lava[i]+=hot[i];
        settle(&game);
        for (int y=0;y<H;y++) for (int x=0;x<W;x++) {
            int m=game.cell[y][x],old=previous.cell[y][x];
            if (m!=old) assert((m==WATER && old==AIR) || (old==WATER && m==AIR) || (old==LAVA && m==AIR) || (old==AIR && m==LAVA));
        }
        surveyWorks();
        int tall=0;
        for (int i=0;i<game.flowCount;i++) {
            Flow f=game.flows[i];
            if (f.dy>=50) falls[f.x/DX]++;
            if (f.dy<=2*DY) continue;
            int d=f.x%DX<DX/2 ? 1 : -1,x=f.x+36*d,y=f.y+f.dy/2+2;
            // The moving fall's midpoint rounds either way. Locate the shelf.
            if (game.cell[y+6][x]!=ORE) y++;
            assert(game.cell[y-3][f.x+14*d]==ORE && game.cell[y+6][x]==ORE);
            assert(clear(&game,x,y));
            sealed(x-24,y-16,49,33);
            tall++;
        }
        assert(tall==3 && game.cell[73][firstGoldX()]==LAVA);
        galleryRoute(seed);
    }
    for (int i=0;i<COLS;i++) assert(falls[i]>0);
    for (int j=0;j<ROWS;j++) assert(lava[j]>0);
    // Seeds 0..127 contained 87,561 grains before the extra veins.
    assert(gold>155000 && gold<195000);
    printf("PASS 128 repeatable layouts, %d gold, all fall columns and lava rows, sealed lakes, gallery mined in both directions\n",gold);
}

// Spray over lava, then keep mining and spraying across successive layers.
static void soak(void) {
    static Game saved;
    for (unsigned i=1;i<=24;i++) {
        unsigned seed=i*2654435761u;
        dive(&game,seed);
        int balance=materialBalance();
        relocate(&game,(Point){firstGoldX()-12,60});
        for (int t=0;t<18;t++) step(&game,SHOOT|BRACE|DOWN,t ? 0 : SHOOT);
        assert(game.vents[0].life && py(&game)<60);
        if (i==1) capture("geysers");
        // Start half the mining runs in the far eastern Magma Depths.
        if (i%2==0) assert(relocate(&game,(Point){W-DX/2,boundaries[3]-DY+36}));
        for (int t=0;t<2400;t++) {
            int keys=(t%600<400 ? DOWN : RIGHT|JET)|FIRE;
            if (!(t%200)) cycleMaterial(&game);
            step(&game,keys|(t%100<50 ? SHOOT : 0),0);
            assert(game.mode==PLAY && game.world==seed && clear(&game,px(&game),py(&game)));
        }
        assert(materialBalance()==balance);
        saved=game;
        assert(saveGame(&game) && loadGame(&game) && game.world==seed);
        assert(!memcmp(game.cell,saved.cell,sizeof game.cell));
        assert(!memcmp(game.logs,saved.logs,sizeof game.logs));
        assert(px(&game)==px(&saved) && py(&game)==py(&saved));
    }
    puts("PASS 24 steam vents, 57600 mining and flood ticks, material balance and reload");
}

static void route(void) {
    upperGallery(42);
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
    caveShelf(42);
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

    caveShelf(42);
    drive(1,START);
    drive(45,JET); // B backs out of Pause without boosting.
    assert(game.mode==PLAY && game.vy>=0 && py(&game)==game.home.y);
    drive(1,FIRE|JET);
    assert(game.cooldown && game.vy>=0);
    drive(1,0); drive(1,JET);
    assert(game.vy<0);
    drive(1,0);
    dive(&game,42);
    int x=px(&game);
    drive(1,START|LEFT);
    drive(1,LEFT);
    drive(1,START|LEFT);
    drive(10,LEFT);
    assert(px(&game)==x && game.dx==1);
    drive(1,0); drive(2,LEFT);
    assert(px(&game)<x && game.dx==-1);
    drive(1,0);
}

static void controls(void) {
    dive(&game,42);
    int x=game.x;
    assert(!SDL_JoystickSetVirtualAxis(js,0,8500));
    SDL_JoystickUpdate(); tick();
    assert(!held());
    drive(1,BRACE|UP|RIGHT);
    assert(game.dx==1 && game.dy==-1 && game.x==x);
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
        caveShelf(42);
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
    upperGallery(42);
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
    caveShelf(42);
    Point home=game.home;
    drive(1,FIRE); travel();
    assert(px(&game)==home.x && !game.trip.x);
    drive(80,RIGHT|FIRE); travel();
    assert(game.trip.x && game.trip.y<home.y+100);
    for (int i=0;i<2;i++) {
        int previous=game.trip.x;
        for (int j=900;j<910;j++) memset(&game.cell[j][695+i*30],AIR,11);
        relocate(&game,(Point){700+i*30,904});
        int x=px(&game);
        assert(x!=previous && py(&game)==904);
        travel();
        assert(game.trip.x==x && game.trip.y==904);
    }

    // Bury every landing in the search radius. Neither the blocked point
    // nor its depth should survive a failed return and reload.
    int x=game.trip.x, y=game.trip.y;
    for (int j=-25;j<=25;j++) memset(&game.cell[y+j][x-25],SAND,51);
    assert(saveGame(&game) && loadGame(&game) && game.trip.x==x);
    travel();
    assert(px(&game)==home.x && !game.trip.x && game.returnBlocked);
    assert(loadGame(&game) && !game.trip.x);
    // Stay on the dry ledge. Buoyancy in the crater moves the diver
    // on the first live tick after returning.
    drive(48,RIGHT);
    Point fresh={px(&game),py(&game)};
    assert(fresh.y<y);
    for (int i=0;i<2;i++) {
        travel();
        assert(game.trip.x==fresh.x && game.trip.y==fresh.y);
        travel();
        assert(!game.trip.x && px(&game)==fresh.x && py(&game)==fresh.y);
    }

    // A shallow errand must keep the deeper destination.
    caveShelf(42);
    drive(105,RIGHT|JET|FIRE); drive(640,DOWN|FIRE); drive(90,0);
    Point deep={px(&game),py(&game)};
    assert(deep.y>home.y+100);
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
    upperGallery(42);
    relocate(&game,(Point){209,64});
    assert(game.wet);
    // A single touching drop makes a mineable grain and steam.
    upperGallery(42);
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
    upperGallery(42);
    box(2,2,W-4,H-4,ROCK);
    box(75,25,100,50,AIR);
    memset(game.logs,0,sizeof game.logs);
    box(2,H-42,24,40,AIR);
    game.rivers[0]=(River){{18,H-40},{18,H-3},0};
    game.rivers[1]=(River){{12,H-40},{2,H-22},0};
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
    // Both open heads emit independently even with no return. A disabled
    // head stays silent while the other river drains through either exit.
    for (int outlet=BOTTOM;outlet<=SIDE;outlet++) {
        joined(BOTTOM);
        for (int t=0;t<16;t++) step(&game,0,0);
        assert(game.riverDelta==32 && !game.rivers[outlet].drained);
        game.off[RIVER_HEAD+outlet]=1;
        for (int t=0;t<8;t++) {
            Point p=game.rivers[outlet].drain;
            game.cell[p.y][p.x]=WATER;
            step(&game,0,0);
        }
        assert(game.riverDelta==32 && game.rivers[outlet].drained==8);
        for (int i=0;i<RIVERS;i++) {
            Point s=game.rivers[i].source;
            assert(nearby(WATER,s.x,s.y,1,25)==(i==outlet ? 16 : 24));
        }
    }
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
        printf("PASS 12000 ticks, bottom %u, side %u, continued after reload\n",a,b);
    }
}

static void bridgePass(int x,int y,int aim,int ticks) {
    assert(relocate(&game,(Point){x,y}));
    for (int i=0;i<ticks;i++) drive(1,BRACE|aim|SHOOT|(py(&game)>y ? JET : 0));
    drive(20,0);
}

// Only move the diver between work sites. Build across a shaft and mine
// through the bank to carry the side spring into the bottom river.
static void crossing(void) {
    dive(&game,217);
    drive(1,CYCLE); drive(99,0);
    bridgePass(155,314,LEFT,36);
    bridgePass(146,314,RIGHT,36);
    bridgePass(152,325,UP,45);
    assert(relocate(&game,(Point){123,308}));
    drive(140,RIGHT|FIRE);
    bridgePass(153,304,DOWN,20);
    bridgePass(149,304,DOWN,20);
    for (int x=136;x<190;x+=7) if (clear(&game,x,308)) {
        assert(relocate(&game,(Point){x,308}));
        drive(1,BRACE|RIGHT|FIRE); drive(10,0);
    }
    drive(4800,0);
    // Spill the original bottom feed into a different cavern.
    assert(relocate(&game,(Point){292,310}));
    drive(48,RIGHT|FIRE);
    drive(18000,0);
    assert(nearby(WATER,193,360,1,100)==100);
    unsigned bottom=game.rivers[BOTTOM].drained,side=game.rivers[SIDE].drained;
    int delta=game.riverDelta;
    drive(3000,0);
    assert(game.riverDelta==delta+3000);
    assert(game.rivers[BOTTOM].drained==bottom+3000 && game.rivers[SIDE].drained==side);
    assert(nearby(WATER,73,14,1,25)==25 && nearby(WATER,193,360,1,100)==100);
    puts("PASS generated crossing, 3000 bottom removals from the side spring, second source still flowing");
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

// Use only the virtual pad, starting on the upper shelf.
static void sandDam(void) {
    for (unsigned seed=0;seed<12;seed++) {
        upperGallery(seed*7);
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
// Exclude the surface channel settling into its separate visible drain.
static void rivers(void) {
    for (unsigned seed=0;seed<12;seed++) {
        dive(&game,seed*2654435761u);
        int x=game.home.x+17;
        int water=count(WATER)-nearby(WATER,x-80,2,80,116);
        for (int t=0;t<3500;t++) step(&game,0,0);
        int level=count(WATER);
        assert(level-nearby(WATER,x-80,2,80,116)==water+game.riverDelta+(int)game.released);
        int lava=nearby(LAVA,x,2,94,92);
        unsigned start[RIVERS];
        for (int i=0;i<RIVERS;i++) start[i]=game.rivers[i].drained;
        int n=seed ? 3000 : 120000;
        for (int t=0;t<n;t++) {
            step(&game,0,0);
            if (!(t%1000)) assert(abs(game.riverDelta)<300);
        }
        assert(count(WATER)==level && abs(nearby(LAVA,x,2,94,92)-lava)<=1);
        assert(nearby(WATER,x-70,GROUND,45,6)==270);
        assert(nearby(WATER,x-35,110,31,6)==186 && nearby(LAVA,x+17,77,18,6)==108);
        assert(game.rivers[0].drain.y==H-3 && game.rivers[1].drain.x==2);
        for (int i=0;i<RIVERS;i++) assert(game.rivers[i].drained-start[i]==(unsigned)n);
        int tall=0;
        for (int i=0;i<game.flowCount;i++) tall+=game.flows[i].dy>2*DY;
        assert(tall==3);
        if (!seed) printf("Steady water %d, %d ticks, %u bottom, %u side\n",level,n,
                          game.rivers[0].drained-start[0],game.rivers[1].drained-start[1]);
    }

    upperGallery(42);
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

    dive(&game,0);
    drive(600,0);
    River *side=&game.rivers[1];
    int y=side->drain.y;
    // Dam the lower gallery. The intact river on the right keeps running.
    box(138,y-65,4,66,ROCK); // Raise the low far bank above the test head.
    box(36,y-65,5,71,ROCK);
    for (int j=y-65;j<y+6;j++) { game.left[j]=2; game.right[j]=100; }
    drive(4900,0);
    assert(game.riverDelta>4800 && game.cell[y-20][43]==WATER);
    assert(game.rivers[0].drained>2100);
    assert(saveGame(&game) && loadGame(&game));
    assert(relocate(&game,(Point){29,y-16}));
    drive(1,BRACE|RIGHT|FIRE);
    int reach=0;
    for (int t=0;t<60;t++) {
        for (int k=0;k<game.jetCount;k++) if (-game.jets[k].dx>reach) reach=-game.jets[k].dx;
        drive(1,0);
    }
    assert(reach==29); // The arc reaches the far bank.
    assert(relocate(&game,(Point){33,y+1}));
    drive(1,BRACE|RIGHT|FIRE); // Widen the cut to release the backed-up volume.
    drive(4500,0);
    assert(side->drained>5400 && game.riverDelta< -900);
    assert(relocate(&game,(Point){14,y-2}));
    drive(30,0);
    assert(px(&game)<=10);
    capture("whirlpool");
    drive(48,RIGHT|JET);
    assert(px(&game)>20 && py(&game)<y-12);

    // Seal the entire mouth, not just one ledge that can overflow.
    box(2,y-8,1,17,ROCK);
    int limit=game.riverDelta;
    drive(21200,0);
    assert(game.riverDelta==limit+21200);
    int full=count(WATER);
    unsigned drained=game.rivers[0].drained;
    drive(3000,0);
    assert(count(WATER)==full+3000 && game.rivers[0].drained==drained+3000);
    pit=game.rivers[0].drain;
    box(pit.x-8,pit.y,17,1,ROCK);
    drive(1000,0);
    assert(game.riverDelta==limit+26200);
    box(pit.x-8,pit.y,17,1,AIR);
    box(2,y-8,1,17,AIR);
    assert(saveGame(&game) && loadGame(&game));
    drive(3500,0);
    for (int i=0;i<RIVERS;i++) assert(game.rivers[i].drained>3500);
    puts("PASS 12 river pairs, carry, escape, dam, breach, diversion, reload and blocked outlets without recycling");
}

// Only virtual pad input from the upper gallery. Stop at the plug, release
// the direction, tap once and watch each stage without moving the diver.
static void chain(void) {
    static Game saved;
    for (unsigned seed=0;seed<32;seed++) {
        upperGallery(seed*2654435761u);
        int balance=materialBalance();
        drive(seed ? 120+seed : 3600,0);
        drive(50,RIGHT); drive(2,0);
        assert(px(&game)==123 && py(&game)==60);
        assert(nearby(OIL,130,54,17,9)==153 && nearby(GAS,132,80,5,6)==30);
        assert(nearby(WATER,132,66,15,12)==180 && !count(FLAME) && !count(RUBBLE));
        if (!seed) capture("chain");
        int spill=0,fire=0,blast=0,fall=0;
        for (int t=1;t<=300;t++) {
            drive(1,t==1 ? FIRE : 0);
            if (!spill && nearby(OIL,126,70,4,17)) spill=t;
            if (!fire && nearby(HOT_OIL,132,86,5,3)) {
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
        assert(fall && count(RUBBLE)==30 && !nearby(GAS,132,80,5,6));
        assert(nearby(RUBBLE,110,94,50,30)>15 && nearby(WATER,110,94,50,30)>100);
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
        assert(game.cell[210][300+d]==(test==2 ? FLAME : HOT_OIL) && game.vents[0].life);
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
    game.cell[209][286]=game.cell[210][300]=GAS;
    game.cell[210][301]=LAVA;
    step(&game,0,0);
    assert(saveGame(&game) && loadGame(&full));
    for (int t=0;t<10;t++) {
        step(&game,0,0);
        step(&full,0,0);
        assert(!memcmp(game.cell,full.cell,sizeof game.cell));
    }
    assert(game.cell[209][286]==AIR && nearby(GAS,280,195,30,14)==1);

    // All five contacts lose their flame this tick. Four bursts run now,
    // the fifth must survive a save without access to the original heat.
    dive(&game,42);
    box(2,2,130,30,ROCK);
    for (int x=2;x<=130;x+=32) {
        game.cell[2][x]=GAS;
        game.cell[3][x]=FLAME;
    }
    game.tick=2; // tick 3 + 3*x + 5*3 is a multiple of 24
    game.cell[2][4]=METAL;
    step(&game,0,0);
    assert(game.cell[2][1]==RIM && game.cell[2][4]==METAL && game.cell[2][17]==ROCK);
    assert(game.cell[2][16]==AIR && game.cell[2][130]==PRIMED && game.cell[3][130]==AIR);
    assert(saveGame(&game) && loadGame(&full) && !memcmp(game.cell,full.cell,sizeof game.cell));
    for (int i=0;i<BLASTS;i++) assert(!full.blasts[i].life);
    step(&game,0,0);
    step(&full,0,0);
    assert(game.cell[2][130]==FLAME && !memcmp(game.cell,full.cell,sizeof game.cell));
    // Before this change the fifth oil contact was queued for a burst.
    // Even an old pending drop now burns without damaging its neighbors.
    dive(&game,42);
    box(2,2,130,30,ROCK);
    game.cell[2][98]=HOT_OIL;
    assert(saveGame(&game) && loadGame(&game));
    drive(27*60,0);
    assert(game.cell[2][98]==AIR && nearby(ROCK,2,2,130,30)==130*30-1);

    // Queued drops can share a row with sealed springs, gas and ordinary oil.
    dive(&game,42);
    game.material=GAS;
    game.cell[32][2]=PRIMED;
    game.cell[32][113]=OIL;
    game.cell[32][114]=game.cell[32][116]=HOT_OIL;
    box(W-303,32,301,1,HOT_OIL);
    assert(game.cell[32][115]==CRACK);
    assert(saveGame(&game) && loadGame(&full) && full.material==GAS);
    assert(!memcmp(game.cell,full.cell,sizeof game.cell));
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
    for (int i=0;i<20;i++) step(&game,BRACE|DOWN|SHOOT,0);
    assert(nearby(OIL,280,190,40,40)==400);

    // A flame lights adjacent oil immediately. The fire travels one cell every four ticks.
    for (int d=-1;d<=1;d+=2) {
        dive(&game,42);
        box(270,180,60,64,ROCK);
        game.cell[210][300]=FLAME;
        for (int i=1;i<=12;i++) game.cell[210][300+d*i]=OIL;
        game.cell[210][300+d*14]=GAS;
        for (int i=1;i<=12;i++) {
            drive(i==1 ? 1 : i==2 ? 3 : 4,0);
            assert(game.cell[210][300+d*i]==HOT_OIL && game.cell[210][300+d*14]==GAS);
            if (i<12) assert(game.cell[210][300+d*(i+1)]==OIL);
        }
        drive(27*60,0);
        assert(!count(HOT_OIL) && !count(FLAME));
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
    puts("PASS flotation, trapped gas, oil retention, fire fronts, burst limit, mined supports and debris");
}

// Use generated terrain and the ordinary controls for the three upper gallery encounters.
static void discoveries(void) {
    for (unsigned seed=0;seed<12;seed++) {
        upperGallery(seed);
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
            for (int i=0;i<90;i++) step(&game,0,0);
            assert(!s->left && !game.mills[2].light);
            assert(saveGame(&game) && loadGame(&game));
            assert(s->x==115 && s->y==32 && !s->left);
            // Let the last falls settle, then power the dry wheel with sprayed Water.
            for (int i=0;i<3200;i++) step(&game,0,0);
            assert(relocate(&game,(Point){115,41}));
            drive(45,BRACE|UP|SHOOT);
            assert(game.mills[2].light && !game.released && !s->left);
        }

        upperGallery(seed);
        balance=materialBalance();
        Point log=game.logs[1];
        assert(relocate(&game,(Point){log.x-10,log.y-3}));
        int active=0,transferred=0;
        for (int i=0;i<3600;i++) {
            step(&game,i ? 0 : LEFT|FIRE|BRACE,0);
            active+=game.jetCount>0;
            for (int j=0;j<game.jetCount;j++) transferred+=game.jets[j].volume;
            if (!i) assert(game.jetCount && game.jets[0].dx>=32);
            if (i==159) assert(active>=30 && game.logs[1].x>=log.x+8);
            if (!seed && i==28) capture("breach");
        }
        // A randomized crack beside the basin can drip while we watch.
        unsigned drips=0;
        for (int i=0;i<SPRINGS;i++) if (game.springs[i].left>=SEALED)
            drips+=SEALED+DRIPS-game.springs[i].left;
        assert(active>=45 && transferred>=160 && !game.jetCount && game.released==drips && materialBalance()==balance);

        upperGallery(seed);
        balance=materialBalance();
        int x=2*DX;
        while (x<3*DX && game.cell[35][x]!=ICE) x++;
        assert(x<3*DX && relocate(&game,(Point){x+11,66}));
        int ice=count(ICE),water=count(WATER);
        selectMaterial(&game,UP|RIGHT);
        for (int i=0;i<25;i++) step(&game,BRACE|UP|SHOOT,0);
        assert(count(ICE)<ice && count(WATER)+count(OBSIDIAN)-game.riverDelta>water && game.vents[0].life);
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
                assert(game.minedIce>mined && game.cell[y][a+8]!=ICE);
                lake=1;
                break;
            }
        }
        assert(lake);

        // Revisit the same hanging ice with Fire selected on the wheel.
        upperGallery(seed);
        assert(relocate(&game,(Point){x+11,66}));
        pickMaterial(UP);
        drive(24,BRACE|UP|SHOOT); drive(60,0);
        assert(count(ICE)<ice && !game.minedIce && materialBalance()==balance);
    }
    puts("PASS 12 generated springs, spillways, log pushes and ice cascades");
}

// Follow the upper passage with the virtual pad, including the descent
// outside the lake. No injected fluids or terrain edits.
static void openingRoute(void) {
    upperGallery(42);
    drive(23,RIGHT); drive(21,JET); drive(1,UP|FIRE); drive(60,0);
    assert(game.springs[0].left<FALL && game.released>=180);
    int log=game.logs[1].x;
    for (int i=0;i<234;i++) drive(1,RIGHT|FIRE|(py(&game)>46 ? JET : 0));
    drive(60,DOWN); drive(1,LEFT|BRACE|FIRE); drive(45,0);
    assert(game.logs[1].x>log);
    drive(40,JET);
    for (int i=0;i<178;i++) drive(1,RIGHT|FIRE|(py(&game)>46 ? JET : 0));
    drive(38,DOWN); drive(38,RIGHT);
    pickMaterial(UP|RIGHT);
    assert(game.material==LAVA && !game.minedIce && !count(OBSIDIAN));
    int ice=count(ICE);
    drive(24,BRACE|UP|SHOOT); drive(60,0);
    assert(count(ICE)<ice && count(OBSIDIAN) && game.vents[0].life);
    puts("PASS spring, log and thaw in the upper gallery using controller input");
}

static void finiteLake(void) {
    // Cooling a lake surface spends one real drop.
    workshop(27);
    int water=count(WATER);
    game.cell[58][200]=LAVA;
    step(&game,0,0);
    assert(!game.released && count(WATER)-game.riverDelta==water-1);

    for (int mine=0;mine<=1;mine++) {
        // Keep the generated lake and its floor above an empty catch basin.
        dive(&game,2044);
        memset(game.rivers,0,sizeof game.rivers);
        memset(game.springs,0,sizeof game.springs);
        box(2,2,W-4,283,ROCK);
        box(2,285,538,85,ROCK);
        box(640,285,W-642,85,ROCK);
        box(2,370,W-4,H-372,ROCK);
        box(470,370,240,170,AIR);
        assert(count(WATER)==1806);
        assert(relocate(&game,(Point){600,mine ? 350 : 360}));
        if (mine) {
            step(&game,UP|FIRE,0);
        } else {
            for (int t=1;t<=32;t++) {
                game.material=t<19 ? GAS : FLAME;
                step(&game,t<=4 || t==19 ? UP|SHOOT : 0,0);
            }
            Blast b=game.blasts[BLASTS-1];
            assert(b.life==BLAST_TICKS && b.x==597 && b.y==347);
        }
        int flames=count(FLAME);
        for (int i=0;i<2400;i++) step(&game,0,0);
        assert(nearby(WATER,470,370,240,170)>1000);
        assert(!game.released && count(WATER)-game.sprayDelta==1806);
        assert(game.sprayDelta<=0 && -game.sprayDelta<=flames);
    }
    puts("PASS all 1806 lake drops accounted for after blast and pickaxe breaches");
}

// Mirror one narrow outlet. A dry shaft catches the discharge. A wall
// between the opening and the log must stop both water and impulse.
static void pressure(void) {
    // The upper lip starts three cells beyond the lower ledge.
    // Recreate the stepped lip of the lake displaced by the upland.
    isolatedTank();
    box(2,2,W-4,H-4,ROCK);
    box(887,30,95,34,AIR);
    for (int j=0;j<22;j++) box(887+j/4,64+j,95-j/2-j/4,1,j<17 ? WATER : SAND);
    box(986,30,16,70,AIR);
    box(983,71,4,28,AIR);
    box(982,72,4,13,AIR);
    box(981,74,4,9,AIR);
    game.cell[78][980]=AIR;
    box(890,99,150,180,AIR);
    int water=count(WATER);
    assert(relocate(&game,(Point){984,76}));
    step(&game,LEFT|BRACE|FIRE,0);
    assert(game.jetCount && game.jets[0].y==79 && game.jets[0].dx>20);

    for (int i=0;i<600;i++) step(&game,0,0);
    assert(game.jetCount && !game.released && count(WATER)-game.riverDelta==water);
    assert(saveGame(&game) && loadGame(&game));
    water=count(WATER);
    for (int i=0;i<600;i++) step(&game,0,0);
    assert(!game.jetCount && !game.released && count(WATER)-game.riverDelta==water);

    // A broad waterfall hits an open floor and spreads without a jet.
    isolatedTank();
    box(2,2,W-4,H-4,ROCK);
    box(80,20,180,51,AIR);
    box(197,40,7,22,WATER);
    for (int i=0;i<60;i++) {
        step(&game,0,0);
        assert(!game.jetCount);
    }

    assert(count(WATER)==7*22);

    enum { SHALLOW, DEEP, WALL, STOP, SLOPE, FLOODED, RECESS, RAISED, TWO, DROP, BEND, FROZEN, FLOOR, ARC, SCREEN };
    for (int d=-1;d<=1;d+=2) for (int trial=SHALLOW;trial<=SCREEN;trial++) {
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
        int log=edge+d*(trial==ARC ? 37 : trial==SCREEN ? 10 : 20);
        game.logs[0]=(Point){log,trial==ARC ? 82 : trial==SCREEN ? 67 : y};
        if (trial==SCREEN) box(log-10,67,21,1,AIR); // Two rock rows over the jet.
        if (trial==BEND || trial==FROZEN) game.cell[76][edge+20*d]=ROCK;
        if (trial==FLOOR) box(d>0 ? 224 : 120,76,57,1,ROCK);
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
        int water=count(WATER);
        if (trial==FROZEN) {
            // A Frost pellet crosses the airborne streak before its landing.
            game.shots[0]=(Shot){edge+16*d,y+1,0,1,0,0,ICE};
            game.shotCount=1;
        }
        step(&game,0,0);
        if (trial==FROZEN) {
            assert(game.jetCount && game.jets[0].dx==16*d);
            assert(game.cell[y+3][edge+16*d]==ICE && count(ICE)==1 && count(WATER)==water-1);
            assert(game.cell[76][edge+20*d]==ROCK);
            continue;
        }
        if (trial==DROP) assert(game.cell[70][edge+7*d]==WATER);
        int reach=trial==DROP ? 5 : trial==WALL ? 7 : 2*(y-surface);
        if (trial==BEND) reach=19;
        if (trial==FLOOR) reach=18;
        assert(game.jetCount && game.jets[0].y==y && game.jets[0].dx==reach*d);
        Jet jet=game.jets[0];
        assert(game.cell[y+jet.drop[reach]][edge+reach*d]==WATER);
        if (trial==DEEP) {
            assert(!jet.drop[6] && jet.drop[reach/2]>0 && jet.drop[reach]>3*jet.drop[reach/2]);
            for (int k=1;k<=reach;k++) assert(jet.drop[k]>=jet.drop[k-1] && jet.drop[k]-jet.drop[k-1]<=2);
        }
        if (trial==ARC) assert(jet.drop[28]==14 && jet.drop[29]==16);
        int pushed=trial==DEEP || (trial>=SLOPE && trial!=DROP && trial!=SCREEN);
        assert(game.logs[0].x==log+(pushed ? d : 0));
        if (trial==TWO) {
            // Either edge can be scanned first.
            for (int i=0;i<10 && game.jetCount<2;i++) step(&game,0,0);
            assert(game.jetCount==2 && game.jets[1].y==64);
        }
        if (trial==DEEP) {
            static Game resumed;
            int active=1;
            for (int i=1;i<1000;i++) {
                if (i==180) assert(saveGame(&game) && loadGame(&resumed));
                step(&game,0,0);
                active+=game.jetCount>0;
                if (i==59) {
                    assert(active==60 && abs(game.jets[0].dx)<reach);
                    assert(nearby(WATER,d>0 ? 221 : 120,70,60,120)>=180);
                }
                if (i==180) {
                    step(&resumed,0,0);
                    assert(game.jetCount && resumed.jetCount && game.jets[0].dx==resumed.jets[0].dx);
                    assert(!memcmp(game.cell,resumed.cell,sizeof game.cell));
                }
            }
            assert(active>=300 && active<=460 && !game.jetCount);
            printf("41x22 outlet %+d, %d active ticks, %.2f seconds\n",d,active,active/60.);
        }
        assert(count(WATER)==water);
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
    workshop(42);
    box(258,30,85,96,ROCK);
    box(259,31,83,94,LAVA);
    assert(relocate(&game,(Point){300,80}));
    int lava=count(LAVA);
    game.material=ROCK;
    drive(600,DOWN);
    assert(py(&game)==121 && game.wet && game.grounded && game.mode==PLAY);
    assert(game.material==ROCK && !game.trip.x && count(LAVA)==lava);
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

static void tapKey(SDL_Scancode code) {
    sendKey(code,1);
    sendKey(code,0);
}

static uint32_t comparison[240][320];

static void axes(int x,int y) {
    assert(!SDL_JoystickSetVirtualAxis(js,0,x));
    assert(!SDL_JoystickSetVirtualAxis(js,1,y));
    SDL_JoystickUpdate();
    tick();
}

static void sendAxis(int axisId,int value) {
    SDL_Event e={.type=SDL_EVENT_GAMEPAD_AXIS_MOTION};
    e.gaxis.which=SDL_GetGamepadID(pad);
    e.gaxis.axis=axisId;
    e.gaxis.value=value;
    assert(SDL_PushEvent(&e));
}

static void wheelSamples(void) {
    // Up to Right in a single controller poll. The intermediate pair
    // of axis values must never become a diagonal selection.
    for (int order=0;order<2;order++) {
        dive(&game,42);
        game.material=FLAME;
        drive(WHEEL,CYCLE);
        axes(0,-26000);
        for (int i=0;i<2;i++) {
            if (i==order) sendAxis(SDL_GAMEPAD_AXIS_LEFTX,26000);
            else sendAxis(SDL_GAMEPAD_AXIS_LEFTY,0);
        }
        tick();
        assert(game.direction==RIGHT);
        sendAxis(SDL_GAMEPAD_AXIS_LEFTX,0);
        drive(1,CYCLE);
        drive(1,0);
        assert(game.material==WATER);
    }
    drive(WHEEL,CYCLE);
    axes(0,-26000);
    axes(26000,0);
    drive(1,0);
    assert(game.material==WATER);

    drive(WHEEL,CYCLE);
    axes(-22000,-22000);
    axes(0,0);
    axes(0,-26000);
    drive(1,0);
    assert(game.material==FLAME);
    drive(WHEEL,CYCLE);
    tapKey(SDL_SCANCODE_LEFT);
    drive(1,0);
    assert(game.material==ICE);
    drive(WHEEL,CYCLE);
    drive(0,CYCLE|DOWN);
    drive(0,CYCLE);
    drive(1,0);
    assert(game.material==OIL);
}

static void wheelRelease(void) {
    dive(&game,42);
    drive(WHEEL,CYCLE);
    axes(23000,-24000);
    axes(-11000,-21000);
    assert(game.direction==(UP|RIGHT) && !axis[0]);
    axes(0,0);
    drive(1,0);
    assert(game.material==LAVA);

    drive(WHEEL,CYCLE);
    axes(23000,-24000);
    axes(-21000,-22000);
    axes(0,0);
    drive(1,0);
    assert(game.material==GAS);

    drive(WHEEL,CYCLE);
    axes(14000,-13000);
    assert(!game.direction);
    axes(23000,-24000);
    assert(game.direction==(UP|RIGHT));
    draw(&game,pixels,"BAYX");
    axes(9000,-20800);
    axes(0,-12000);
    for (int i=0;i<8;i++) axes(11000,-11000);
    drive(20,CYCLE);
    draw(&game,comparison,"BAYX");
    assert(!memcmp(comparison,pixels,sizeof pixels));
    drive(1,0);
    assert(game.material==LAVA);

    drive(WHEEL,CYCLE);
    axes(-22000,21000);
    for (int i=0;i<5;i++) axes(-28000,0);
    assert(game.direction==LEFT);
    axes(0,0);
    axes(0,-26000);
    drive(2,CYCLE|SHOOT);
    drive(2,SHOOT);
    assert(game.material==FLAME && !game.shooting && !game.shotCount);
    drive(1,0);
    drive(1,SHOOT);
    assert(game.shooting==FLAME);
    drive(1,0);

    dive(&game,42);
    drive(WHEEL,CYCLE);
    drive(1,CYCLE|UP|LEFT);
    drive(1,CYCLE|UP);
    drive(5,CYCLE);
    drive(1,0);
    assert(game.material==GAS);
    drive(WHEEL,CYCLE);
    axes(-14000,12000);
    drive(1,0);
    assert(game.material==GAS);
}

static void materials(void) {
    wheelSamples();
    wheelRelease();
    const int aim[]={UP,UP|RIGHT,RIGHT,DOWN|RIGHT,DOWN,DOWN|LEFT,LEFT,UP|LEFT};
    const int tool[]={FLAME,LAVA,WATER,ROCK,OIL,SAND,ICE,GAS};
    dive(&game,42);
    int x=px(&game),y=py(&game);
    assert(game.material==WATER);
    for (stick=0;stick<=1;stick++) {
        for (int i=0;i<8;i++) {
            drive(WHEEL-2,CYCLE);
            assert(game.wheel<WHEEL);
            drive(2,CYCLE);
            unsigned frozen=game.tick;
            drive(40,CYCLE|aim[i]|SHOOT|FIRE|JET);
            assert(game.wheel==WHEEL && game.tick==frozen && !game.shooting);
            if (!i && !stick) capture("wheel");
            drive(1,aim[i]|SHOOT|FIRE|JET);
            assert(!game.wheel && !game.shotCount && !game.cooldown);
            drive(1,0);
            assert(game.material==tool[i] && px(&game)==x && py(&game)==y);
            assert(saveGame(&game) && loadGame(&game) && game.material==tool[i]);
            drive(1,SHOOT);
            assert(game.shooting==tool[i] && game.shots[0].material==tool[i]);
            drive(1,0);
            drive(1,CYCLE); drive(1,0);
            assert(game.material==tool[(i+1)%8]);
            dive(&game,42);
        }
    }
    stick=0;
    drive(90,CYCLE);
    drive(1,CYCLE|SHOOT); drive(2,SHOOT); drive(1,0);
    assert(game.material==WATER && !game.shotCount && !game.shooting);
    drive(20,CYCLE); drive(1,CYCLE|LEFT); drive(1,CYCLE|START);
    assert(game.mode==PAUSED && !game.wheel);
    drive(1,0); drive(1,START); drive(1,0);
    assert(game.material==WATER);
    drive(20,CYCLE); drive(1,CYCLE|DOWN);
    SDL_Event lost={.type=SDL_EVENT_WINDOW_FOCUS_LOST};
    assert(SDL_PushEvent(&lost)); tick(); drive(1,0);
    assert(game.mode==PAUSED && game.material==WATER && !game.wheel);
    drive(1,START); drive(1,0);
    drive(1,CYCLE); drive(1,0);
    assert(game.material==ROCK && game.flash);
    capture("earth");
    drive(1,START); drive(1,0);
    capture("materials");
    drive(1,JET); drive(1,0);
    assert(saveGame(&game) && loadGame(&game) && game.material==ROCK);
    for (int i=1;i<8;i++) { drive(1,CYCLE); drive(1,0); }
    assert(game.material==WATER);
    sendKey(SDL_SCANCODE_Y,1); tick();
    sendKey(SDL_SCANCODE_V,1); sendKey(SDL_SCANCODE_Y,0); tick();
    assert(game.shooting && game.material==WATER);
    sendKey(SDL_SCANCODE_V,0); tick();
    assert(!held() && !game.shooting);
    tapKey(SDL_SCANCODE_X);
    tick();
    assert(game.material==ROCK);
    for (int selectFirst=0;selectFirst<=1;selectFirst++) {
        dive(&game,42);
        if (selectFirst) { tapKey(SDL_SCANCODE_X); tapKey(SDL_SCANCODE_Y); }
        else { tapKey(SDL_SCANCODE_Y); tapKey(SDL_SCANCODE_X); }
        tick();
        assert(game.material==ROCK && game.shotCount==3);
        for (int i=0;i<3;i++) assert(game.shots[i].material==(selectFirst ? ROCK : WATER));
        tick();
        assert(!game.shooting && !held());
    }
    const SDL_Scancode dirs[]={SDL_SCANCODE_LEFT,SDL_SCANCODE_RIGHT,SDL_SCANCODE_UP,SDL_SCANCODE_DOWN};
    for (int i=0;i<8;i++) {
        sendKey(SDL_SCANCODE_X,1); drive(WHEEL,0);
        for (int d=0;d<4;d++) if (aim[i]&(1<<d)) sendKey(dirs[d],1);
        tick();
        sendKey(SDL_SCANCODE_X,0);
        for (int d=0;d<4;d++) sendKey(dirs[d],0);
        tapKey(SDL_SCANCODE_Y); tick();
        assert(game.material==tool[i] && game.shooting==tool[i]);
    }
    for (int centered=0;centered<=1;centered++) {
        dive(&game,42);
        sendKey(SDL_SCANCODE_X,1); drive(WHEEL,0);
        sendKey(SDL_SCANCODE_DOWN,1); tick();
        if (centered) sendKey(SDL_SCANCODE_DOWN,0);
        sendKey(SDL_SCANCODE_X,0);
        if (!centered) sendKey(SDL_SCANCODE_DOWN,0);
        tick();
        assert(game.material==OIL && !held());
    }
    // v11 stored the selected tool separately from deposited gold.
    game.cell[50][102]=ORE;
    int gold=count(ORE);
    game.material=ORE;
    assert(saveGame(&game) && loadGame(&game) && game.material==WATER);
    assert(game.cell[50][102]==ORE && count(ORE)==gold);
    puts("PASS eight tools, D-pad and stick wheel, pause, blur, tap order, Y/V spray and reload");
}

static void checkFPS(Uint64 now,unsigned expected) {
    draw(&game,pixels,"BAYX");
    present(now);
    draw(&game,comparison,"BAYX");
    if (game.mode==PLAY) {
        assert(memcmp(pixels,comparison,sizeof pixels));
        drawFPS(expected);
    }
    assert(!memcmp(pixels,comparison,sizeof pixels));
}

static void frameRates(void) {
    upperGallery(42);
    game.blasts[0]=(Blast){26,5,48,BLAST_TICKS-8};
    // Keep simulation frozen while presenting at 60 and then 30 Hz.
    for (int i=0;i<30;i++) checkFPS(i*1000000000ULL/60,0);
    for (int i=0;i<15;i++) checkFPS(500000000+i*1000000000ULL/30,60);
    checkFPS(1000000000,30);
    checkFPS(4000000000ULL,0);
    for (int i=1;i<=10;i++) checkFPS(4000000000ULL+i*50000000,i==10 ? 20 : 0);
    game.mode=PAUSED;
    checkFPS(4510000000ULL,0);
    game.mode=PLAY;
    checkFPS(4520000000ULL,0);
    puts("PASS presented FPS at 60, 30 and 20 Hz, suspension, pause and blast overlap");
}

static void gasBlasts(void) {
    // A bubble must ignite before it rises, even between oil spread ticks.
    for (int phase=0;phase<4;phase++) {
        isolatedTank();
        box(290,190,20,20,AIR);
        game.tick=phase;
        game.cell[200][300]=HOT_OIL;
        game.cell[199][300]=GAS;
        step(&game,0,0);
        assert(game.cell[199][300]==FLAME && game.cell[198][300]==AIR);
    }

    // Keep the ignition point fixed. An isolated pocket inside the crater
    // must not increase the radius, even if the wall between them breaks.
    for (int w=1;w<=21;w+=4) {
        isolatedTank();
        box(245,145,111,111,ROCK);
        box(300,201-w,w,w,GAS);
        box(288,196,10,5,GAS);
        game.cell[201][300]=FLAME;
        int before=nearby(ROCK,245,145,111,111);
        step(&game,0,0);
        int r=0;
        while (game.cell[200][301+r]!=ROCK) r++;
        int lost=before-nearby(ROCK,245,145,111,111);
        printf("Gas %d cells, radius %d, rock removed %d\n",w*w,r,lost);
        assert(r==((int[]){14,23,31,39,47,48})[w/4]);
        Blast b=game.blasts[BLASTS-1];
        assert(b.x==300 && b.y==200 && b.radius==r && b.life==BLAST_TICKS);
        for (int d=-1;d<=1;d+=2) {
            assert(game.cell[200][300+d*r]==AIR && game.cell[200][300+d*(r+1)]==ROCK);
            assert(game.cell[200+d*r][300]==AIR && game.cell[200+d*(r+1)][300]==ROCK);
        }
        assert(nearby(GAS,245,145,111,111)==50 && nearby(FLAME,300,201-w,w,w)==w*w);
    }

    // A full queue at the corner cannot cross either rim or consume
    // the whole cavern in one tick.
    isolatedTank();
    box(2,2,100,100,GAS);
    game.cell[2][2]=FLAME;
    step(&game,0,0);
    assert(nearby(FLAME,2,2,100,100)==4097);
    assert(count(RIM)==W*H-(W-4)*(H-4));

    // Eight distant ignitions must not evict the two bursts at the left edge.
    upperGallery(42);
    game.cell[50][22]=game.cell[50][30]=PRIMED;
    for (int i=0;i<BLASTS;i++) game.cell[100][600+4*i]=PRIMED;
    step(&game,0,0);
    for (int i=0;i<BLAST_TICKS;i++) {
        int visible=0;
        for (int j=0;j<BLASTS;j++)
            if (game.blasts[j].y==50 && game.blasts[j].life==BLAST_TICKS-i) visible++;
        assert(visible==2);
        draw(&game,pixels,"BAYX");
        step(&game,0,0);
    }
    drive(2,0); // The four-burst limit defers the last two ignitions by two ticks.
    assert(!nearby(PRIMED,600,100,4*BLASTS,1));
    for (int i=0;i<BLASTS;i++) assert(!game.blasts[i].life);

    // The ninth ignition moves into view after the two full batches to its right.
    for (int x=241;x>=201;x-=40) {
        upperGallery(42);
        for (int i=0;i<BLASTS;i++) game.cell[30][x+4*i]=PRIMED;
        game.cell[50][182]=PRIMED;
        step(&game,0,0);
        step(&game,RIGHT,0);
        step(&game,RIGHT,0);
        Blast b=game.blasts[BLASTS-1];
        assert(b.x==182 && b.y==50 && b.life==BLAST_TICKS);
    }

    // A small blast 57 scene pixels above the frame still drops chips into view.
    upperGallery(42);
    game.y=200*SCALE+128;
    draw(&game,comparison,"BAYX");
    game.blasts[0]=(Blast){94,112,14,BLAST_TICKS-34};
    draw(&game,pixels,"BAYX");
    assert(memcmp(comparison,pixels,sizeof pixels));
}

static void burnOil(int ticks) {
    drive(0,0);
    for (int t=0;t<ticks;t++) {
        tick();
        for (int i=0;i<BLASTS;i++) assert(!game.blasts[i].life);
    }
}

static void sprayFire(void) {
    // This drop used to expire on 1050, before the next spread on 1052.
    isolatedTank();
    box(270,180,60,64,ROCK);
    box(300,210,20,1,OIL);
    box(300,211,20,1,WATER);
    game.cell[210][300]=HOT_OIL;
    game.tick=1049;
    burnOil(3);
    assert(game.cell[210][301]==HOT_OIL);
    burnOil(90);
    assert(nearby(HOT_OIL,300,210,20,1)>=18);
    burnOil(27*60);
    assert(nearby(AIR,300,210,20,1)==20 && nearby(WATER,300,211,20,1)==20);

    // Build the slick with the pad and ignite it with a single tap.
    isolatedTank();
    box(245,150,110,110,ROCK);
    box(250,175,100,54,AIR);
    box(250,218,100,11,WATER);
    box(297,204,7,5,METAL);
    assert(relocate(&game,(Point){300,200}));
    int rock=nearby(ROCK,245,150,110,110);
    pickMaterial(DOWN);
    drive(40,BRACE|DOWN|RIGHT|SHOOT); drive(90,0);
    assert(nearby(OIL,250,217,100,1)==100);
    pickMaterial(UP);
    assert(game.material==FLAME && !game.shotCount);
    drive(1,BRACE|DOWN|RIGHT|SHOOT);
    burnOil(59);
    assert(nearby(HOT_OIL,250,215,100,3)>10 && nearby(OIL,250,215,100,3)>40);
    capture("slick");
    assert(saveGame(&game) && loadGame(&game) && game.material==FLAME);
    burnOil(14*60);
    int halfway=nearby(HOT_OIL,250,215,100,3);
    assert(halfway>30 && halfway<80);
    burnOil(12*60);
    int remaining=nearby(HOT_OIL,250,215,100,3);
    assert(remaining>0 && remaining<halfway);
    burnOil(6*60);
    assert(!nearby(OIL,250,175,100,54) && !nearby(HOT_OIL,250,175,100,54) && !nearby(FLAME,250,175,100,54));
    assert(nearby(WATER,250,218,100,11)==1100 && nearby(ROCK,245,150,110,110)==rock);

    // Repeat the same diagonal tap on three separate floating drops.
    pickMaterial(DOWN);
    drive(1,BRACE|DOWN|RIGHT|SHOOT); drive(20,0);
    assert(nearby(OIL,250,217,100,1)==3);
    pickMaterial(UP);
    drive(1,BRACE|DOWN|RIGHT|SHOOT); burnOil(30);
    assert(!nearby(OIL,250,217,100,1) && nearby(HOT_OIL,250,217,100,1));

    // Build a large pocket under the upper ceiling and switch from Gas to Fire.
    upperGallery(1);
    pickMaterial(UP|LEFT);
    drive(180,BRACE|UP|SHOOT); drive(30,0);
    assert(nearby(GAS,40,2,130,62)>400);
    rock=nearby(ROCK,40,2,130,93);
    drive(1,CYCLE); drive(1,0);
    assert(game.material==FLAME);
    drive(1,BRACE|UP|SHOOT); drive(24,0);
    assert(game.mode==PLAY && nearby(GAS,40,2,130,62)<100);
    assert(rock-nearby(ROCK,40,2,130,93)>1000);
    capture("gas-blast");
    drive(1,START); drive(60,0); drive(1,START);
    draw(&game,comparison,"BAYX");
    assert(!memcmp(comparison,pixels,sizeof pixels));
    memset(game.blasts,0,sizeof game.blasts);
    draw(&game,comparison,"BAYX");
    assert(memcmp(comparison,pixels,sizeof pixels));
    puts("PASS floating oil, sustained fire, burnout, reload and sprayed gas blast");
}

static void sprayChamber(void) {
    isolatedTank();
    box(260,150,80,54,AIR);
    box(260,204,80,1,METAL);
    assert(relocate(&game,(Point){300,200}));
}

// Hidden ice stops a diagonal like rock. The flame still lands beside the fuel.
static void cornerIgnition(int x,int fuel) {
    for (int ice=0;ice<=1;ice++) {
        sprayChamber();
        if (x==303) {
            box(302,195,3,1,ROCK);
            game.cell[196][305]=ROCK;
        } else {
            box(304,195,3,3,ROCK);
            game.cell[196][304]=AIR;
        }
        int tip=ice ? ICE : ROCK;
        game.cell[196][x]=fuel;
        game.cell[195][305]=tip;
        pickMaterial(UP);
        drive(1,BRACE|RIGHT|UP|SHOOT); drive(2,0);
        assert(game.cell[196][304]==FLAME && game.cell[195][305]==tip);
        drive(1,0);
        assert(game.cell[196][x]==(fuel==GAS ? FLAME : HOT_OIL));
    }
}

static void reloadFrost(void) {
    int next=game.nextFrost;
    Site saved[FROST];
    memcpy(saved,game.frost,sizeof saved);
    assert(saveGame(&game) && loadGame(&game));
    assert(next==game.nextFrost && !memcmp(saved,game.frost,sizeof saved));
}

static void cracked(int x,int y,int w,int h) {
    box(x,y,w,h,ICE);
    for (int j=y;j<y+h;j++) for (int i=x;i<x+w;i++)
        game.frost[game.nextFrost++]=(Site){i,j,CRACK_TICKS};
}

static void spill(int rider,int y) {
    isolatedTank();
    box(250,160,100,80,AIR);
    assert(relocate(&game,(Point){rider,196}));
    game.tick=2;
    box(280,y,34,1,WATER);
    box(280,y+1,34,1,ROCK);
    game.cell[y][279]=ROCK;
    game.cell[y-1][280]=WATER;
    box(314,y,1,10,WATER);
}

static void logSpill(int x) {
    spill(x,201);
    game.logs[0]=(Point){x-8,200};
    box(x-16,200,17,1,WATER);
}

static void deckEdges(void) {
    // A log already above the feet cannot lift the same rider a second time.
    sprayChamber();
    assert(relocate(&game,(Point){298,196}));
    box(279,198,38,5,ROCK);
    box(280,198,36,4,WATER);
    game.logs[0]=(Point){290,199};
    cracked(300,200,5,1);
    game.tick=2;
    drive(1,0);
    assert(game.logs[0].y==198 && game.cell[199][300]==ICE);
    assert(py(&game)==195 && game.grounded);

    // Step off rising ice onto a rising, level or descending log.
    for (int dy=-1;dy<=1;dy++) for (int down=0;down<=1;down++) {
        sprayChamber();
        assert(relocate(&game,(Point){298,196}));
        box(279,199,38,4,ROCK);
        box(280,199,36,3,WATER);
        if (dy>0) box(280,199,18,1,AIR);
        game.logs[0]=(Point){288,dy<0 ? 200 : 199};
        cracked(300,200,5,1);
        game.tick=2;
        game.y+=SCALE/2;
        game.vy=180;
        drive(1,LEFT|(down ? DOWN : 0));
        int deck=199+(dy>0);
        assert(game.logs[0].y==deck && game.cell[199][300]==ICE);
        assert(px(&game)==297 && game.grounded==!down);
        if (down) assert(py(&game)==196 && game.vy>0);
        else assert(game.y==(deck-4)*SCALE && !game.vy);
    }

    // Both decks move, but the suit gets only one ride.
    for (int x=298;x<=299;x++) for (int solo=0;solo<=1;solo++) {
        logSpill(x);
        if (!solo) cracked(300,200,5,1);
        drive(1,0);
        assert(px(&game)==x+1 && game.logs[0].x==x-7);
        if (!solo) assert(game.cell[200][305]==ICE);
    }
    // Step off the moving ice onto the log, or deliberately dive through it.
    for (int down=0;down<=1;down++) {
        logSpill(298);
        cracked(300,200,5,1);
        game.y+=SCALE/2;
        game.vy=180;
        drive(1,LEFT|(down ? DOWN : 0));
        assert(px(&game)==298 && py(&game)==196+down && game.grounded==!down);
        assert(game.logs[0].x==291 && game.cell[200][305]==ICE);
    }
    // The raised edge moves with the rider. The wall does not.
    for (int wall=0;wall<=1;wall++) {
        spill(300,201);
        cracked(300,200,5,1);
        cracked(303,199,1,1);
        if (wall) game.cell[195][303]=ROCK;
        drive(1,0);
        assert(px(&game)==301-wall && game.cell[199][304-wall]==ICE);
    }
    for (int h=4;h<=6;h++) {
        spill(282,201);
        cracked(300,201-h,5,h);
        drive(1,0);
        assert((game.cell[200][305]==ICE)==(h<5));
    }

    // Leave no alternate landing. Recall must thaw just the suit footprint.
    sprayChamber();
    game.home=(Point){330,200};
    box(319,186,23,30,ROCK);
    box(325,198,11,6,WATER);
    cracked(325,196,11,2);
    travel();
    assert(px(&game)==330 && py(&game)==200);
    reloadFrost();
    assert(nearby(ICE,325,196,11,8)==17 && nearby(WATER,325,196,11,8)==71);
    for (int i=0;i<FROST;i++) {
        Site v=game.frost[i];
        assert(!v.x || game.cell[v.y][v.x]==ICE);
    }
}

static void caveEdges(void) {
    deckEdges();
    // The bubble can push through the trapped layer across a sleeping block.
    isolatedTank();
    box(250,160,100,80,AIR);
    box(318,198,10,1,METAL);
    game.cell[199][318]=METAL;
    box(319,199,3,1,GAS);
    game.cell[200][319]=GAS;
    game.cell[199][322]=ROCK;
    box(260,188,1,12,WATER);
    box(328,203,12,1,METAL);
    assert(relocate(&game,(Point){333,199}));
    drive(5,0);
    drive(1,BRACE|LEFT|FIRE);
    assert(game.cell[200][319]==AIR && game.cell[199][322]==GAS);

    // Two strips can move alongside one another, but carry a shared rider
    // only once. A stream under a solid floor cannot move the deck or wheel.
    const struct { int drop, sealed, rider, second; } cases[]={
        {1,0,282,300}, {0,1,300,306}, {0,0,300,306}, {0,0,303,306}, {0,0,305,306}, {0,0,305,307}
    };
    for (unsigned c=0;c<sizeof cases/sizeof *cases;c++) for (int reverse=0;reverse<=1;reverse++) {
        int drop=cases[c].drop,sealed=cases[c].sealed,rider=cases[c].rider;
        spill(rider,sealed ? 203 : 201);
        if (!drop) {
            game.springs[0]=(Spring){298,180,0};
            if (sealed) {
                box(290,202,24,1,ROCK);
                box(289,201,26,1,ROCK);
                box(290,201,24,1,WATER);
                game.cell[200][305]=game.cell[200][311]=WATER;
            }
            if (rider==300) {
                game.cell[192][298]=SAND;
                game.cell[192][297]=ROCK;
            }
        }
        for (int i=0;i<2;i++) {
            int strip=i^reverse;
            cracked(strip ? cases[c].second : 300,drop ? 190+2*strip : 200,5,1);
        }
        int water=nearby(WATER,250,160,100,80);
        drive(1,0);
        assert(nearby(ICE,250,160,100,80)==10 && nearby(WATER,250,160,100,80)==water);
        if (drop) {
            assert(nearby(ICE,300,191,5,1)==5 && nearby(ICE,300,193,5,1)==5);
        } else {
            int dx=!sealed;
            assert(px(&game)==rider+dx && game.mills[RIVERS].turn==dx);
            assert(nearby(ICE,300+dx,200,5,1)==5);
            assert(nearby(ICE,cases[c].second+dx,200,5,1)==5);
            if (rider==300) {
                assert(game.cell[192][298]==SAND);
                drive(1,0);
                assert(game.cell[192+dx][298]==SAND);
            }
        }
    }

    // Only odd slots are on the exposed surface.
    sprayChamber();
    for (int i=0;i<10;i++) {
        int x=310+i/2,y=201-i%2;
        game.frost[i]=(Site){x,y,0};
        game.cell[y][x]=ICE;
    }
    static uint32_t intact[240][320];
    draw(&game,intact,"BAYX");
    for (int i=0;i<10;i++) game.frost[i].age=9;
    draw(&game,pixels,"BAYX");
    assert(memcmp(intact,pixels,sizeof pixels));

    // Spray through a full turn of the tracker, then continue after reload.
    isolatedTank();
    box(260,150,240,80,ROCK);
    box(265,155,230,49,AIR);
    box(265,204,230,20,WATER);
    assert(relocate(&game,(Point){280,200}));
    int first=game.nextFrost;
    pickMaterial(LEFT);
    for (int x=280;x<440;x+=10) {
        assert(relocate(&game,(Point){x,196}));
        drive(1,BRACE|DOWN|SHOOT); drive(15,0);
    }
    int frozen=nearby(ICE,265,155,230,69),next=game.nextFrost;
    assert(frozen>FROST && next==(first+frozen)%FROST);
    reloadFrost();
    assert(relocate(&game,(Point){450,196}));
    drive(1,BRACE|DOWN|SHOOT); drive(15,0);
    int more=nearby(ICE,265,155,230,69)-frozen;
    assert(more>0 && game.nextFrost==(next+more)%FROST);
    puts("PASS trapped Gas, adjacent slabs, sand wake, exposed fractures and Frost wrap across reload");
}

static void blastIce(void) {
    sprayChamber();
    box(299,191,3,2,METAL);
    game.cell[192][300]=GAS;
    box(284,192,7,1,ICE);
    // Freeze five drops through the floor slot.
    box(299,204,3,1,AIR);
    box(297,205,7,2,METAL);
    box(298,205,5,1,WATER);
    pickMaterial(LEFT);
    drive(1,BRACE|DOWN|SHOOT); drive(10,0);
    assert(nearby(ICE,298,205,5,1)==5);

    // The natural shelf and a cracked raft straddle opposite crater edges.
    box(310,193,8,2,METAL);
    box(311,193,6,1,WATER);
    cracked(311,192,6,1);
    pickMaterial(UP);
    drive(1,BRACE|UP|SHOOT); drive(5,0);
    Blast b=game.blasts[BLASTS-1];
    assert(b.x==300 && b.y==192 && b.radius==14 && b.life);
    assert(game.cell[191][300]==METAL);
    assert(nearby(ICE,284,192,2,1)==2 && nearby(ICE,315,192,2,1)==2);
    assert(nearby(ICE,260,150,80,60)==4 && nearby(WATER,260,150,80,60)==20);
    capture("blast-ice");
    reloadFrost();
    for (int i=0;i<FROST;i++) {
        Site s=game.frost[i];
        assert(!s.x || game.cell[s.y][s.x]==ICE);
    }
    assert(nearby(WATER,260,150,80,60)==20);
}

static void centerStart(void) {
    for (unsigned i=0;i<16;i++) {
        unsigned seed=i*2654435761u;
        caveShelf(seed);
        Point home=game.home;
        int x=px(&game),y=py(&game);
        drive(125,0);
        assert(px(&game)==x && py(&game)==y && game.grounded && !game.wet);
        if (!i) capture("landing");
        drive(50,LEFT); drive(4,0);
        assert(px(&game)<home.x && game.cell[y+4][px(&game)]==ICE);
        assert(saveGame(&game) && loadGame(&game));
        assert(game.home.x==home.x && game.home.y==home.y && px(&game)<home.x && py(&game)==y);
        drive(50,RIGHT);
        assert(px(&game)>=x-3);
        drive(20,RIGHT|JET);
        assert(py(&game)<y-12 && px(&game)>x+5);
        drive(25,RIGHT|JET|FIRE);
        assert(px(&game)>x+20);
        travel();
        assert(px(&game)==home.x && py(&game)==home.y && game.grounded && game.trip.x);
        drive(29,RIGHT); drive(3,0);
        drive(1,DOWN|FIRE); drive(22,0);
        assert(py(&game)>y+4);
    }
    puts("PASS 16 dry central starts, walk to ice, reload, boost, recall and dig through the shelf");
}

static void runoff(int width) {
    box(250,250,120,80,AIR);
    box(275,275,50,1,GAS);
    game.cell[276][300]=FLAME;
    box(276,280,48,4,ICE);
    box(276,286,width,4,ICE);
}

static void wheelEdges(void) {
    // Short falls and spills reach all four quadrants without crossing
    // either axis. Move each by one row to miss the sweep.
    for (int d=-1;d<=1;d+=2) for (int v=-1;v<=1;v+=2)
    for (int fall=0;fall<=1;fall++) for (int mode=0;mode<5;mode++) {
        isolatedTank();
        box(250,160,100,80,AIR);
        assert(relocate(&game,(Point){258,196}));
        game.springs[0]=(Spring){298,180,0};
        int x=303+d*8,y=196+v*(8+(mode==1));
        if (fall) box(x,y-(v<0 ? 8 : 1),1,8,WATER);
        else {
            box(d<0 ? x-12 : x,y,13,1,WATER);
            box(d<0 ? x-12 : x,y+1,13,1,ROCK);
            // Water under the feed leaves the upper spoke unobstructed.
            box(d<0 ? x : x-11,y+1,12,11,ROCK);
            box(d<0 ? x+1 : x-10,y+1,10,10,WATER);
            game.cell[y+1][x]=WATER;
            game.cell[y][x-d]=ROCK;
            game.cell[y-1][x]=WATER;
            box(x+d*13,y,1,10,WATER);
        }
        if (mode==2) game.cell[196+6*v][303+6*d]=ROCK;
        // The diagonal spoke crosses between these two cells.
        if (mode>=3) game.cell[196+5*v][303+6*d]=ROCK;
        if (mode==3) game.cell[196+6*v][303+5*d]=ROCK;
        drive(1,0);
        int turn=mode && mode!=4 ? 0 : fall ? -d : d*v;
        Mill m=game.mills[RIVERS];
        assert(game.flowCount && m.turn==(64+turn)%64 && !!m.light==!!turn);
    }

    // Remote blast runoff fills the visible list before the local spill.
    for (int full=0;full<=1;full++) for (int log=0;log<=1;log++) {
        if (log) logSpill(299);
        else {
            spill(303,201);
            cracked(300,200,5,1);
            cracked(306,200,5,1);
            game.cell[200][288]=HOT_OIL;
            game.cell[200][290]=GAS;
            box(289,199,3,1,ROCK);
        }
        game.springs[0]=(Spring){298,180,0};
        if (full) runoff(48);
        drive(1,0);
        assert((game.flowCount==FLOWS)==full && game.mills[RIVERS].turn==1);
        assert(px(&game)==(log ? 300 : 304));
        if (log) assert(game.logs[0].x==292);
        else {
            assert(game.cell[200][305]==ICE && game.cell[200][311]==ICE);
            assert(game.cell[200][289]==HOT_OIL && game.cell[200][290]==GAS);
            drive(1,0);
            assert(game.cell[200][290]!=GAS);
        }
    }
}

// These currents are away from the diver, logs and ice. They must still
// move loose material once, in the same post-settle order as visible water.
static void spillCarry(void) {
    for (int full=0;full<=1;full++) {
        spill(258,201);
        if (full) runoff(48);
        game.cell[200][287]=OIL;
        box(290,203,12,1,ROCK);
        game.cell[202][293]=SAND;
        game.cell[202][298]=RUBBLE;
        game.cell[202][294]=game.cell[202][299]=WATER;
        int n=nearby(WATER,250,160,100,80);
        drive(1,0);
        assert(game.cell[200][288]==OIL);
        assert(game.cell[202][294]==SAND && game.cell[202][299]==RUBBLE);
        assert(nearby(WATER,250,160,100,80)==n);

        // A long fall lifts a grain out of a shallow bed every twelfth tick.
        isolatedTank();
        box(250,160,100,80,AIR);
        assert(relocate(&game,(Point){258,196}));
        if (full) runoff(48);
        box(300,186,1,14,WATER);
        box(296,202,9,2,ROCK);
        game.cell[202][300]=SAND;
        game.cell[201][300]=WATER;
        game.cell[201][299]=game.cell[201][301]=ROCK;
        game.tick=11;
        drive(1,0);
        assert(game.cell[202][300]==WATER && game.cell[200][303]==SAND);
        assert(nearby(WATER,250,160,100,80)==15);
    }
}

static int plants(int x,int y,int width,int burning) {
    int n=0;
    for (int i=0;i<VINES;i++) {
        Site v=game.vines[i];
        n+=v.x>=x && v.x<x+width && v.y==y && (v.age>=EMBER)==burning;
    }
    return n;
}

static void fillWalls(int first,int x,int y) {
    for (int i=first;i<VINES;i++) {
        int a=x-2*((i-first)/7),b=y+(i-first)%7;
        game.cell[b][a-1]=ROCK;
        game.cell[b][a]=AIR;
        game.vines[i]=(Site){a,b,0};
    }
}

static void stableVines(void) {
    Site saved[VINES];
    memcpy(saved,game.vines,sizeof saved);
    assert(saveGame(&game) && loadGame(&game));
    for (int t=0;t<120;t++) {
        drive(1,0);
        assert(!memcmp(saved,game.vines,sizeof saved));
    }
}

static void openBank(void) {
    isolatedTank();
    box(150,90,301,120,ROCK);
    box(151,91,299,113,AIR);
    assert(relocate(&game,(Point){300,200}));
}

static void bankTrip(void) {
    // A full bank and two wall leaves. More shallows enter the scan
    // horizontally and above, while the original plants are still visible.
    openBank();
    box(151,203,299,1,WATER);
    box(310,120,42,2,ROCK);
    box(311,120,40,1,WATER);
    game.cell[183][280]=game.cell[141][320]=ROCK;
    game.vines[0]=(Site){281,183,0};
    game.vines[1]=(Site){319,141,0};
    game.vines[2]=(Site){340,202,0}; // Briefly 100 cells away on the left trip.
    for (int i=3;i<VINES;i++) game.vines[i]=(Site){280+i,202,0};
    // An old spray enters the scan on the rightward leg.
    game.watered=(Point){360,203};
    assert(saveGame(&game) && loadGame(&game) && game.watered.x==360);
    Site saved[VINES];
    memcpy(saved,game.vines,sizeof saved);
    for (int d=-1;d<=1;d+=2) {
        drive(98,d<0 ? LEFT : RIGHT);
        drive(40,0);
        assert(!memcmp(saved,game.vines,sizeof saved));
        Point cam=camera(&game);
        Site leaf=saved[d<0];
        int x=2*leaf.x+cam.x,y=2*leaf.y+cam.y;
        assert(d<0 ? x>=315 && x<320 : x>=0 && x<5);
        draw(&game,pixels,"BAYX");
        assert((pixels[y][x]&0xffffff)==0x81d747);
        drive(98,d<0 ? RIGHT : LEFT);
        drive(40,0);
    }
    drive(58,JET);
    drive(5,0);
    Point cam=camera(&game);
    int top=2*199+cam.y; // Flower at x=312 extends past the bottom edge.
    assert(top>=234 && top<240);
    draw(&game,pixels,"BAYX");
    assert((pixels[top][2*312+cam.x]&0xffffff)==0xffff8c);
    assert(!memcmp(saved,game.vines,sizeof saved));
    drive(100,0);
    assert(py(&game)==200 && !memcmp(saved,game.vines,sizeof saved));
    stableVines();
    drive(228,RIGHT);
    drive(40,0);
    assert(!plants(282,202,38,0) && plants(400,202,48,0));
    drive(228,LEFT);
    drive(40,0);
    assert(plants(252,202,97,0)); // The bank can repopulate on return.
}

static void crowdedGrowth(void) {
    // A dry extension used to evict the leaf as the diver walked left.
    openBank();
    box(289,203,32,1,WATER);
    for (int i=0;i<VINES-1;i++) game.vines[i]=(Site){289+i,202+(i>=32),0};
    game.cell[192][299]=ROCK;
    game.vines[VINES-1]=(Site){300,192,0};
    game.watered=(Point){320,203};
    stableVines();
    drive(65,LEFT);
    assert(plants(300,192,1,0) && plants(321,203,7,0)==7);

    // One or all dry sites just beyond the right edge can support a new
    // unsprayed root. Even the last slot must go to the root before spread.
    enum { STILL, WALK, NEIGHBOR, RELOAD, ALL };
    for (int scene=STILL;scene<=ALL;scene++) {
        int neighbor=scene==NEIGHBOR || scene==RELOAD;
        openBank();
        if (scene!=ALL) fillWalls(0,290,179);
        fillWalls(scene==ALL ? 0 : VINES-1,395,179);
        Site walls[VINES-1];
        memcpy(walls,game.vines,sizeof walls);
        game.cell[203][315]=WATER;
        if (neighbor) game.cell[203][319]=WATER;
        drive(100,0);
        assert(plants(315,202,1,0));
        if (scene==ALL) assert(plants(305,203,21,0));
        for (int i=0;i<VINES;i++)
            if (game.vines[i].x==315 && game.vines[i].y==202) game.vines[i].age=EMBER;
        drive(1,0);
        assert(plants(315,202,1,1));
        drive(BURNED-EMBER,0);
        assert(!plants(315,202,1,0));
        if (scene==RELOAD) assert(saveGame(&game) && loadGame(&game));
        game.cell[203][315]=WATER;
        // The released slot can grow a different root without evicting leaves.
        for (int t=0;t<240;t++) {
            drive(1,scene==WALK && t<40 ? LEFT : 0);
            if (scene!=ALL) assert(!memcmp(walls,game.vines,sizeof walls));
            assert(!plants(315,202,1,0));
        }
        if (neighbor) assert(plants(319,202,1,0));
    }
}

static void crowdedBanks(void) {
    // Two level sprays 64 cells apart compete with mature leaves,
    // 726 shallow pools, or tips just outside the active climb range.
    enum { WALLS, POOLS, CEILING, FUSE };
    for (int scene=WALLS;scene<=FUSE;scene++) {
        caveShelf(42);
        int x=px(&game),y=py(&game);
        Site fuse[FUSE_LEAVES];
        memcpy(fuse,game.vines,sizeof fuse);
        if (scene==FUSE) {
            // The test wall traps the home drip above the two banks.
            game.springs[HOME_SPRING].left=SEALED;
            box(x-49,y-20,99,26,ROCK);
            box(x-48,y-19,97,23,AIR);
        } else {
            memset(game.vines,0,sizeof game.vines);
            box(x-50,y-50,101,101,ROCK);
            box(x-48,y-48,97,52,AIR);
        }
        if (scene==POOLS) {
            for (int j=-48;j<=48;j++) if (abs(j)>4) {
                box(x-48,y+j,97,1,(j+48)%4<2 ? AIR : ROCK);
                if ((j+48)%4==2) for (int i=-48;i<=48;i+=3) game.cell[y+j][x+i]=WATER;
            }
        } else if (scene==CEILING) {
            box(x-21,y-48,42,2,ROCK);
            box(x-20,y-49,40,1,AIR);
            box(x-20,y-48,40,1,WATER);
        } else if (scene==WALLS) fillWalls(0,x-8,y-14);
        drive(200,0);
        if (scene!=FUSE) for (int i=0;i<VINES;i++) {
            assert(game.vines[i].x);
            if (scene==CEILING) assert(game.vines[i].age==GROWTH);
        }
        assert(saveGame(&game) && loadGame(&game));
        drive(6,BRACE|RIGHT|SHOOT);
        drive(150,0);
        assert(plants(x+24,y+2,13,0)>=8);
        drive(6,BRACE|LEFT|SHOOT);
        drive(150,0);
        assert(plants(x-42,y+2,23,0)>=8 && plants(x+20,y+2,23,0)>=8);
        if (scene==FUSE) {
            assert(!memcmp(fuse,game.vines,sizeof fuse));
            assert(plants(x-48,y+2,97,0)==VINES-FUSE_LEAVES);
        }
        stableVines();
        // The crowded pools can reuse the slots, never the burned sites.
        if (scene==POOLS) {
            int roots[VINES],n=0;
            for (int i=0;i<VINES;i++) {
                Site *v=&game.vines[i];
                if (v->y!=y+2 || v->x<x-42 || v->x>=x-19) continue;
                roots[n++]=v->x;
                v->age=EMBER;
            }
            drive(BURNED-EMBER,0);
            assert(!plants(x-42,y+2,23,0));
            drive(240,0);
            for (int i=0;i<n;i++) assert(!plants(roots[i],y+2,1,0));
            assert(plants(x+20,y+2,23,0)>=8);
        }
    }

    // Heat behind the wall or unavailable slots block the first attempt.
    // The same tip must resume after the fire dies or space opens.
    for (int full=0;full<=1;full++) {
        sprayChamber();
        box(321,188,1,16,ROCK);
        game.cell[203][320]=WATER;
        memset(game.vines,0,sizeof game.vines);
        game.vines[0]=(Site){320,202,GROWTH};
        if (full) {
            fillWalls(1,297,195);
        } else {
            game.cell[201][323]=FLAME;
            game.vines[1]=(Site){322,201,0};
        }
        game.tick=3;
        drive(6,0);
        assert(game.vines[0].age==GROWTH);
        if (full) memset(game.vines+1,0,(VINES-1)*sizeof(Site));
        drive(100,0);
        assert(plants(320,196,1,0));
    }
}

// A fresh wet root takes the last extension. After reload, clearing
// the upper pool should let the surviving root finish its original climb.
static void interruptedClimb(void) {
    for (int depth=1;depth<=GROWTH;depth+=3) {
        sprayChamber();
        int n=VINES-depth-1;
        box(321,188,1,16,ROCK);
        game.cell[203][320]=WATER;
        box(276,186,n,1,ROCK);
        box(276,185,n,1,WATER);
        game.cell[185][275]=game.cell[185][276+n]=METAL;
        for (int i=0;i<n;i++) game.vines[i]=(Site){276+i,184,0};
        for (int j=0;j<=depth;j++)
            game.vines[n+j]=(Site){320,202-j,j==depth ? GROWTH-j : 0};
        game.cell[204][272]=ROCK;
        game.cell[203][272]=WATER;
        box(220,150,40,54,AIR);
        box(220,204,40,1,METAL);
        drive(100,0);
        assert(plants(320,202-depth,1,0)); // Still visible.
        drive(108,LEFT);
        drive(40,0);
        assert(plants(272,202,1,0) && plants(320,202,1,0) && !plants(320,202-depth,1,0));
        stableVines();
        drive(108,RIGHT);
        box(276,185,n,2,AIR);
        drive(150,0);
        for (int j=0;j<=GROWTH;j++) assert(plants(320,202-j,1,0));
        assert(!plants(320,201-GROWTH,1,0));
    }
}

static void bankFire(void) {
    // Open stems pass fire in either direction at the same tick, even
    // when the receiving flower precedes the source in the save.
    for (int barrier=0;barrier<=1;barrier++) for (int up=0;up<=1;up++)
    for (int order=0;order<2;order++) {
        sprayChamber();
        box(290,204,40,1,ROCK);
        game.cell[203][312]=WATER;
        if (barrier) game.cell[202][311]=ROCK;
        drive(120,0);
        assert(plants(311,203,1,0) && plants(312,202,1,0));
        if (order) for (int i=0;i<VINES/2;i++) {
            Site tmp=game.vines[i];
            game.vines[i]=game.vines[VINES-1-i];
            game.vines[VINES-1-i]=tmp;
        }
        for (int i=0;i<VINES;i++) {
            Site *v=&game.vines[i];
            if (v->x==312-up && v->y==202+up) v->age=EMBER;
        }
        int delay=BURNED-EMBER;
        for (int t=1;t<=30;t++) {
            drive(1,0);
            assert(plants(311+up,203-up,1,1)==(!barrier && t>=delay && t<2*delay));
            if (t==30) assert(game.cell[203][312]==AIR);
        }
    }
}

static void floodedBank(void) {
    // A vine can climb sideways over a burned bank before it floods.
    sprayChamber();
    box(290,204,40,1,ROCK);
    game.cell[202][313]=game.cell[202][310]=ROCK;
    game.vines[0]=(Site){312,203,EMBER};
    drive(40,0);
    game.cell[203][311]=WATER;
    drive(120,0);
    assert(plants(312,202,1,0) && !flowerHeight(&game,312,202));
    game.cell[203][312]=WATER;
    drive(120,0);
    assert(plants(312,202,1,0) && !flowerHeight(&game,312,202));
    assert(saveGame(&game) && loadGame(&game));
    assert(plants(312,202,1,0) && !flowerHeight(&game,312,202));
    assert(flowerHeight(&game,311,202)>0);

    for (int dry=0;dry<=1;dry++) {
        sprayChamber();
        box(290,204,40,1,ROCK);
        game.cell[202][313]=ROCK;
        game.cell[203][311]=WATER;
        drive(100,0);
        assert(plants(312,203,1,0));
        game.cell[203][312]=WATER;
        drive(80,0);
        assert(plants(312,203,1,0) && plants(312,202,1,0));
        game.cell[201][312]=FLAME;
        drive(1,0);
        assert(plants(312,202,1,1));
        if (dry) game.cell[203][312]=AIR;
        drive(2,0);
        assert(saveGame(&game) && loadGame(&game));
        drive(100,0);
        assert(game.cell[203][312]==AIR && !plants(312,203,1,0));
        assert(saveGame(&game) && loadGame(&game));
        game.cell[203][311]=WATER;
        drive(120,0);
        assert(!plants(312,203,1,0));
        game.cell[203][312]=WATER;
        drive(120,0);
        assert(!plants(312,202,1,0));
    }
    // A wall leaf at the same height over a dry bank never owned it.
    sprayChamber();
    box(290,204,40,1,ROCK);
    game.cell[202][313]=ROCK;
    game.vines[0]=(Site){312,202,EMBER};
    drive(40,0);
    game.cell[203][311]=WATER;
    drive(120,0);
    assert(plants(312,203,1,0));
}

static void burnedClimb(void) {
    openBank();
    memset(game.vines,0,sizeof game.vines);
    box(321,180,1,24,ROCK);
    game.cell[203][320]=WATER;
    drive(150,0);
    assert(plants(320,196,1,0));
    pickMaterial(UP);
    drive(1,BRACE|RIGHT|SHOOT);
    drive(140,0);
    assert(!plants(320,196,1,0));
    // Walk beyond the growth window, exhaust every slot, save both
    // generations, then return to the watered wall.
    box(151,203,60,1,WATER);
    drive(228,LEFT);
    drive(100,0);
    for (int i=0;i<VINES;i++) assert(game.vines[i].x && game.vines[i].x<=220);
    assert(saveGame(&game) && saveGame(&game) && loadGame(&game));
    drive(228,RIGHT);
    game.cell[203][320]=WATER;
    game.cell[203][280]=WATER;
    drive(180,0);
    assert(plants(280,202,1,0));
    for (int y=192;y<=202;y++) assert(!plants(320,y,1,0));
    newWorld(&game);
    assert(!game.burned[196][320/8]);
}

static void banks(void) {
    bankTrip();
    crowdedGrowth();
    crowdedBanks();
    interruptedClimb();
    bankFire();
    floodedBank();
    burnedClimb();
    // One drop on a bare floor. The strip stops at a metal pad and a wall.
    sprayChamber();
    box(260,204,80,1,ROCK);
    box(260,205,80,15,AIR);
    box(260,220,80,1,ROCK);
    game.cell[204][304]=METAL;
    box(316,201,1,3,ROCK);
    drive(120,0);
    assert(!plants(280,203,50,0));
    game.cell[203][309]=WATER;
    int balance=materialBalance(),rock=count(ROCK);
    drive(26,0);
    assert(plants(310,203,1,0) && !plants(315,203,1,0));
    drive(130,0);
    assert(plants(305,203,4,0)==4 && plants(310,203,6,0)==6);
    assert(!plants(290,203,15,0) && !plants(316,203,14,0));
    assert(game.cell[203][309]==WATER && count(ROCK)==rock && materialBalance()==balance);

    // A burned strip stays bare when rewatered, even after the oil clears.
    game.cell[203][309]=AIR;
    game.cell[219][275]=WATER;
    game.cell[203][310]=FLAME;
    drive(150,0);
    assert(!plants(310,203,6,0) && !plants(310,203,6,1));
    game.cell[219][275]=AIR;
    game.cell[203][309]=WATER;
    game.cell[203][311]=HOT_OIL;
    drive(100,0);
    assert(!plants(310,203,1,0) && !plants(310,203,1,1) && game.cell[203][310]==AIR);
    game.cell[203][311]=AIR;
    drive(160,0);
    assert(!plants(310,203,6,0) && materialBalance()==balance);

    // Cut the support with the pick. The same water greens the lower shelf.
    assert(relocate(&game,(Point){309,200}));
    drive(1,BRACE|DOWN|FIRE);
    drive(150,0);
    assert(!plants(309,202,1,0) && !plants(309,203,1,0));
    assert(nearby(WATER,260,203,80,17)==1 && plants(300,219,20,0)>=4);
    assert(materialBalance()==balance);

    // Play the starting shelf using only the pad. Both new and resumed
    // terrain must take a short level spray without needing a seed plant.
    for (int resume=0;resume<=1;resume++) {
        caveShelf(42);
        int x=px(&game)+16,y=py(&game)+2;
        if (resume) {
            memset(game.vines,0,sizeof game.vines);
            assert(saveGame(&game) && loadGame(&game));
        }
        balance=materialBalance();
        drive(120,0);
        assert(!plants(x,y,8,0));
        drive(6,BRACE|RIGHT|SHOOT);
        drive(70,0);
        assert(plants(x,y,8,0)>=7);
        assert(materialBalance()==balance);
        if (!resume) capture("flowers");
        pickMaterial(UP);
        drive(1,BRACE|RIGHT|SHOOT);
        drive(14,0);
        assert(plants(x,y,8,1) && plants(x+4,y,4,0));
        drive(1,START);
        Site saved[VINES];
        memcpy(saved,game.vines,sizeof saved);
        unsigned tick=game.tick;
        drive(40,0);
        assert(game.mode==PAUSED && game.tick==tick && !memcmp(saved,game.vines,sizeof saved));
        assert(loadGame(&game) && !memcmp(saved,game.vines,sizeof saved));
        balance=materialBalance();
        int crossed=0,bare=0;
        for (int t=0;t<100;t++) {
            drive(1,0);
            crossed|=plants(x+6,y,2,1)>0;
            bare|=!plants(x,y,8,0);
        }
        assert(crossed && bare);
        for (int t=0;t<240;t++) {
            drive(1,0);
            assert(!plants(x,y,8,1) && !nearby(FLAME,x,y,8,1));
        }
        assert(!plants(x,y,8,0) && materialBalance()==balance);
        pickMaterial(RIGHT);
        drive(6,BRACE|RIGHT|SHOOT);
        drive(120,0);
        assert(nearby(WATER,x,y+1,8,1) && !plants(x,y,8,0));
    }
    puts("PASS full wall and pool saves, retry, wet steps, barriers, digging, diversion, paused embers and permanent burns");
}

static void caveLife(void) {
    banks();
    blastIce();
    wheelEdges();
    spillCarry();
    // The upper lane lands beside the corner on tick 22. Its flame
    // burns out on tick 23, before the next vine pass.
    for (int tick=19;tick<=20;tick++) for (int adjacent=0;adjacent<=1;adjacent++) {
        sprayChamber();
        box(290,202,40,1,ROCK);
        box(313,192,1,6,ROCK);
        assert(relocate(&game,(Point){306,198}));
        pickMaterial(UP);
        for (int i=0;i<3;i++) game.vines[i]=(Site){312,197-i,0};
        if (adjacent) game.vines[0]=(Site){0};
        game.tick=tick-1;
        drive(1,BRACE|RIGHT|SHOOT); drive(3,0);
        assert(game.cell[197][312]==FLAME);
        if (!adjacent) assert(game.vines[0].age==EMBER);
        drive(18,0);
        assert(!game.vines[2].x);
    }

    // The upper flame expires on its first reaction tick. Slot order
    // must not break the trail, but a gap or a soaked leaf must stop it.
    for (int reverse=0;reverse<=1;reverse++) for (int mode=0;mode<3;mode++) {
        sprayChamber();
        box(290,202,40,1,ROCK);
        box(312,192,1,10,ROCK);
        assert(relocate(&game,(Point){306,198}));
        pickMaterial(UP);
        int y=199+(mode==1);
        game.vines[reverse]=(Site){311,y,0};
        game.vines[1-reverse]=(Site){311,198,0};
        if (mode==2) {
            game.cell[199][311]=WATER;
            game.cell[199][310]=game.cell[200][311]=ROCK;
        }
        game.tick=35;
        drive(1,BRACE|RIGHT|SHOOT); drive(8,0);
        assert(game.cell[198][311]==FLAME);
        drive(6,0);
        assert((game.cell[y][311]==FLAME)==(mode==0));
    }

    // Follow the lit fuse around the lip. A missing leaf breaks the chain.
    for (int gap=0;gap<=1;gap++) {
        // Seed 38 used to put a second spring in the vine's ceiling.
        caveShelf(38);
        drive(240,0);
        int x=px(&game),y=py(&game);
        // Fill every spare slot with nearby mature leaves before watering.
        fillWalls(FUSE_LEAVES,x-5,y-5);
        drive(6,BRACE|RIGHT|SHOOT);
        drive(100,0);
        assert(plants(x+16,y+2,8,0)>=6);
        if (gap) game.vines[6]=(Site){0};
        pickMaterial(UP);
        drive(1,BRACE|UP|SHOOT);
        drive(32,0);
        assert(nearby(GAS,x-7,y-38,4,4)==16 && game.vines[0].x!=x);
        if (!gap) capture("vine");
        assert(saveGame(&game) && loadGame(&game));
        drive(57,0);
        assert(nearby(GAS,x-7,y-38,4,4)==(gap ? 16 : 0));
    }

    sprayChamber();
    box(312,175,2,29,ROCK);
    box(290,199,2,5,ROCK);
    drive(35,BRACE|RIGHT|SHOOT);
    drive(65,0);
    int leaves=0;
    for (int i=0;i<VINES;i++)
        leaves+=game.vines[i].x==311 && game.vines[i].y<200;
    assert(leaves>=6);

    // A second fall can oppose the first. Swap the tops to reverse scan order.
    const struct { int x,width,other,turn; } falls[]={
        {297,1,0,1}, {309,1,0,-1}, {291,1,0,1}, {315,1,0,-1},
        {290,1,0,0}, {316,1,0,0}, {300,1,0,0}, {306,1,0,0},
        {297,3,309,1}, {307,3,297,-1}, {297,1,309,0}
    };
    for (unsigned i=0;i<sizeof falls/sizeof *falls;i++) {
        int other=falls[i].other,turn=falls[i].turn;
        for (int order=0;order<=!!other;order++) {
            sprayChamber();
            game.springs[0]=(Spring){298,180,0};
            box(falls[i].x,191+order,falls[i].width,8,WATER);
            if (other) box(other,192-order,1,8,WATER);
            drive(1,0);
            Mill m=game.mills[RIVERS];
            assert((m.light>0)==(turn!=0) && m.turn==(64+turn)%64);
        }
    }

    // At the bottom the twelfth row touches the rim, the thirteenth misses.
    for (int y=208;y<=209;y++) {
        spill(282,y);
        game.springs[0]=(Spring){298,180,0};
        drive(1,0);
        assert(game.mills[RIVERS].turn==(y==208));
    }

    // Blast runoff leaves room for either one opposing fall or none.
    for (int width=47;width<=48;width++) {
        isolatedTank();
        box(2,2,W-4,H-4,ROCK);
        box(250,90,120,240,AIR);
        box(270,200,23,1,ROCK);
        assert(relocate(&game,(Point){282,196}));
        game.springs[0]=(Spring){298,180,0};
        box(297,100,3,100,WATER);
        box(309,101,1,99,WATER);
        runoff(width);
        for (int t=1;t<=40;t++) {
            drive(1,0);
            assert(game.flowCount==FLOWS);
            assert(game.mills[RIVERS].turn==t);
        }
        assert(game.mills[RIVERS].light==GLOW);
    }

    // From spawn, pick open the spring, then freeze it above the paddles.
    caveShelf(42);
    int x0=px(&game),y0=py(&game);
    drive(23,RIGHT); drive(21,JET); drive(1,UP|FIRE); drive(60,0);
    Mill *wheel=&game.mills[HOME_MILL];
    Mill lit=*wheel;
    assert(lit.light==GLOW);
    capture("mill");
    assert(saveGame(&game) && loadGame(&game));
    assert(wheel->light==lit.light && wheel->turn==lit.turn);
    drive(1,0);
    assert(wheel->turn!=lit.turn);
    pickMaterial(LEFT);
    drive(23,JET);
    drive(25,BRACE|UP|SHOOT); drive(22,BRACE|UP|LEFT|SHOOT); drive(160,0);
    assert(!wheel->light && nearby(ICE,x0+8,y0-28,12,16));
    capture("mill-stopped");

    // A submerged wheel in standing water gets no free power.
    caveShelf(42);
    box(x0+8,y0-24,19,21,ROCK);
    box(x0+9,y0-23,17,19,WATER);
    drive(90,0);
    assert(!wheel->light && !wheel->turn);

    // Cut the frozen bank loose with Fire. No drift in the still lake.
    caveShelf(42);
    int bank=game.frost[0].x,surface=game.frost[0].y;
    drive(50,LEFT); drive(4,0);
    pickMaterial(UP);
    drive(1,BRACE|DOWN|SHOOT); drive(8,0);
    assert(game.frost[4].age>0 && game.frost[4].age<CRACK_TICKS);
    assert(nearby(ICE,bank,surface,10,1)==7 && game.cell[surface][bank+7]==WATER);
    capture("broken-bank");
    drive(60,0);
    assert(game.frost[4].age==CRACK_TICKS && game.frost[4].x==bank+4);

    // Float on a moving river in a generated world. Freeze a strip, then
    // melt the right edge and reload while the slab is cracking.
    dive(&game,42);
    drive(600,0);
    int balance=materialBalance();
    assert(relocate(&game,(Point){52,36}));
    pickMaterial(LEFT);
    drive(6,JET); drive(10,LEFT|DOWN|SHOOT); drive(42,0);
    int ice=nearby(ICE,5,30,79,16),x=px(&game);
    assert(ice>=10 && game.grounded);
    pickMaterial(UP);
    drive(1,BRACE|RIGHT|DOWN|SHOOT); drive(7,0);
    int left=nearby(ICE,5,30,79,16);
    assert(left && left<ice && materialBalance()==balance);
    capture("cracking");
    reloadFrost();
    balance=materialBalance();
    drive(80,0);
    assert(game.grounded && px(&game)<x-8 && game.cell[py(&game)+4][px(&game)]==ICE);
    assert(nearby(ICE,5,30,79,16)==left && materialBalance()==balance);
    capture("floe");
    puts("PASS wet vines, corner ignition, wheel power, Frost breakup, drifting rider and reload");
}

static void evaporation(void) {
    // On its last tick the flame sees the shared drop before the free one.
    isolatedTank();
    box(290,190,20,20,ROCK);
    game.cell[200][300]=FLAME;
    game.cell[200][301]=game.cell[201][300]=WATER;
    game.cell[200][302]=LAVA;
    game.tick=19;
    drive(1,0);
    assert(game.cell[200][302]==OBSIDIAN && game.sprayDelta==-1);
    assert(!nearby(WATER,290,190,20,20) && !nearby(FLAME,290,190,20,20));

    // One flame surrounded by water must spend exactly one drop.
    isolatedTank();
    box(280,180,41,41,ROCK);
    box(290,190,21,21,WATER);
    game.cell[200][300]=FLAME;
    int balance=materialBalance();
    drive(120,0);
    assert(nearby(WATER,290,190,21,21)==439 && game.sprayDelta==-1);
    assert(materialBalance()==balance && !game.vents[0].life);

    sprayChamber();
    box(280,204,41,12,ROCK);
    box(281,204,39,11,WATER);
    box(298,204,2,1,METAL);
    box(325,204,10,12,ROCK);
    box(326,204,8,11,WATER);
    balance=materialBalance();
    pickMaterial(UP);
    assert(game.material==FLAME);
    drive(2,BRACE|DOWN|SHOOT);
    assert(!game.obstructed && game.sprayDelta==-1);
    int visible=0;
    for (int i=0;i<MOTES;i++) visible+=game.motes[i].life && game.motes[i].kind==PUFF;
    assert(visible && !game.vents[0].life);
    drive(88,BRACE|DOWN|SHOOT);
    drive(30,0);
    int left=nearby(WATER,281,204,39,11);
    assert(left>=427-3*90 && left<350 && left==427+game.sprayDelta);
    assert(materialBalance()==balance && nearby(WATER,326,204,8,11)==88);
    assert(saveGame(&game) && loadGame(&game));
    drive(120,0);
    assert(nearby(WATER,281,204,39,11)==left);
    printf("PASS Fire spray 427 to %d drops, separate pool intact, stable after reload\n",left);
}

static void fireThaw(void) {
    // At suit clearance the three lanes still coincide. Hit the ice before
    // there's room to deposit a flame, then let the drops run down the face.
    sprayChamber();
    box(303,170,15,34,ICE);
    pickMaterial(UP);
    assert(game.material==FLAME);
    drive(2,BRACE|RIGHT|SHOOT);
    assert(!game.obstructed && game.cell[200][303]==WATER);
    assert(nearby(ICE,303,170,15,34)==15*34-4 && nearby(WATER,260,150,80,54)==4);
    drive(60,BRACE|RIGHT|SHOOT); drive(20,0);
    assert(nearby(WATER,260,150,80,54)>4 && nearby(WATER,260,203,80,1));

    // Freeze a finite pool through a slot, switch back on the wheel and
    // widen the thaw with the fan even after the first drops have pooled.
    sprayChamber();
    box(260,204,80,40,ROCK);
    box(299,204,3,7,AIR);
    box(280,211,41,27,AIR);
    box(280,230,41,8,WATER);
    pickMaterial(LEFT);
    drive(30,BRACE|DOWN|SHOOT); drive(20,0);
    int ice=nearby(ICE,280,211,41,27);
    assert(ice && ice+nearby(WATER,280,211,41,27)==41*8);
    pickMaterial(UP);
    drive(1,BRACE|DOWN|SHOOT); drive(16,0);
    int left=nearby(ICE,280,211,41,27);
    assert(left && left<ice && left+nearby(WATER,280,211,41,27)==41*8);
    assert(saveGame(&game) && loadGame(&game) && game.material==FLAME);
    assert(nearby(ICE,280,211,41,27)==left);
    drive(60,BRACE|DOWN|SHOOT); drive(20,0);
    ice=nearby(ICE,280,211,41,27);
    assert(ice<left && game.sprayDelta<0 && ice+nearby(WATER,280,211,41,27)-game.sprayDelta==41*8);

    // Clearing the drop exposes ice to later volleys through the opening.
    sprayChamber();
    box(310,150,1,54,ROCK);
    game.cell[201][309]=ROCK;
    game.cell[200][310]=WATER;
    box(311,150,1,54,ICE);
    pickMaterial(UP);
    drive(30,BRACE|RIGHT|SHOOT); drive(20,0);
    assert(game.sprayDelta<0 && nearby(ICE,311,150,1,54)<54);

    // At a concave corner the two faces are exposed. A wet or solid
    // corner must shield the tip even though water is passable to the suit.
    for (int d=1;d<8;d+=2) for (int i=0;i<4;i++) {
        sprayChamber();
        int aim=compass[d],dx=aim&RIGHT ? 1 : -1,dy=aim&DOWN ? 1 : -1;
        int x=300+4*dx,y=200+4*dy;
        int face=(int[]){ICE,AIR,WATER,METAL}[i];
        int blocked=face==WATER || face==METAL;
        if (face==WATER) box(x-1,y-dy+1,3,1,METAL);
        game.cell[y][x-dx]=blocked ? ROCK : face;
        game.cell[y-dy][x]=face;
        game.cell[y][x]=ICE;
        pickMaterial(UP);
        drive(2,BRACE|aim|SHOOT);
        assert(game.obstructed==(face==METAL) && game.cell[y][x]==(blocked ? ICE : WATER));
        if (face==WATER) assert(game.cell[y-dy][x]==AIR);
        if (face==ICE) assert(game.cell[y][x-dx]==WATER && game.cell[y-dy][x]==WATER);
        drive(1,0);
    }

    // One close volley thaws the floor. The next boils just one drop.
    sprayChamber();
    box(280,204,40,8,ICE);
    pickMaterial(UP);
    drive(2,BRACE|DOWN|SHOOT);
    assert(!game.obstructed && game.cell[204][300]==WATER);
    drive(1,BRACE|DOWN|SHOOT);
    assert(!game.obstructed && nearby(WATER,280,204,40,8)==3);
    drive(1,0);

    // A spent shot leaves no flame to ignite neighboring gas.
    sprayChamber();
    box(303,198,3,1,ROCK);
    box(304,201,3,1,ROCK);
    game.cell[200][305]=WATER;
    game.cell[199][304]=GAS;
    pickMaterial(UP);
    drive(3,BRACE|RIGHT|SHOOT);
    assert(game.cell[200][304]==AIR && game.cell[200][305]==AIR);
    drive(1,0);
    assert(game.cell[199][304]==GAS);

    cornerIgnition(303,GAS);
    cornerIgnition(305,GAS);
    cornerIgnition(305,OIL);

    for (int burning=0;burning<=1;burning++) {
        isolatedTank();
        box(280,180,40,40,ROCK);
        game.cell[200][300]=burning ? HOT_OIL : FLAME;
        game.cell[200][301]=game.cell[200][298]=game.cell[199][299]=ICE;
        game.cell[201][300]=WATER;
        drive(1,0);
        assert(game.cell[200][301]==WATER && game.cell[201][300]==WATER);
        assert(game.cell[200][300]==(burning ? HOT_OIL : AIR));
        assert(game.cell[200][298]==ICE && game.cell[199][299]==ICE);
    }
    puts("PASS Fire wheel, close and angled hits, sustained Frost thaw, reload, flames and burning oil");
}

static void fan(void) {
    sprayChamber();
    box(260,192,80,1,METAL);
    drive(1,BRACE|UP|SHOOT);
    drive(3,0);
    assert(nearby(WATER,299,193,3,1)==3);

    // At a one-cell recess, both shoulders and the center must get a drop
    // on the impact tick, before gravity moves any water.
    for (int i=0;i<8;i+=2) {
        int aim=compass[i];
        int dx=!!(aim&RIGHT)-!!(aim&LEFT),dy=!!(aim&DOWN)-!!(aim&UP);
        int x=300+7*dx,y=200+7*dy;
        sprayChamber();
        box(299,204,3,5,AIR); // Leave footing on both sides of the downward shot.
        game.cell[y+dy][x+dx]=METAL;
        for (int side=-1;side<=1;side+=2) game.cell[y+side*dx][x+side*dy]=METAL;
        drive(1,BRACE|aim|SHOOT);
        drive(3,0);
        assert(game.cell[y][x]==WATER);
        for (int side=-1;side<=1;side+=2)
            assert(game.cell[y-dy+side*dx][x-dx+side*dy]==WATER);
    }

    // Falling oil must not catch the next volley on its way to the ceiling.
    sprayChamber();
    box(260,175,80,1,METAL);
    game.material=OIL;
    for (int i=0;i<33;i++) {
        drive(1,i<21 ? BRACE|UP|SHOOT : 0);
        if (i>=12) assert(nearby(OIL,260,176,80,1)==3);
    }

    // A diagonal staircase has two exposed faces at each corner.
    for (int d=-1;d<=1;d+=2) {
        sprayChamber();
        for (int x=260;x<340;x++) for (int y=150;y<204;y++)
            if (d*(x-300)+200-y>32) game.cell[y][x]=METAL;
        drive(21,BRACE|SHOOT|UP|(d<0 ? LEFT : RIGHT));
        drive(16,0);
        assert(game.sprayDelta==63 && nearby(WATER,260,150,80,54)==63);
    }

    // Let each volley fall clear of the ceiling. Count actual deposits
    // before they reach the floor and flow sideways.
    for (int distance=24;distance<=32;distance+=8) {
        sprayChamber();
        int y=200-distance;
        box(260,y-1,80,1,METAL);
        drive(5,BRACE|UP|SHOOT);
        drive(distance/2-5,0);
        if (distance<RANGE) drive(1,0);
        assert(game.cell[y][300]==WATER && nearby(WATER,260,y,80,1)==3);
        drive(4,0);
        int width=distance==24 ? 11 : 15;
        assert(game.sprayDelta==15 && !game.shotCount);
        for (int x=300-width/2;x<=300+width/2;x++)
            assert(nearby(WATER,x,y,1,5));
        assert(!nearby(WATER,260,150,80,y-150));
    }

    // The outer shots must hit the near face even after the fan opens.
    isolatedTank();
    box(260,150,80,90,AIR);
    box(298,204,5,1,METAL);
    box(325,150,1,90,METAL);
    assert(relocate(&game,(Point){300,200}));
    // Water falls one row each tick. Count only new impacts, so runoff
    // cannot fill holes in the measured spray pattern.
    int hit[11]={0};
    for (int i=0;i<21+RANGE/2;i++) {
        int falling[11];
        for (int j=0;j<11;j++) falling[j]=game.cell[194+j][324]==WATER;
        drive(1,i<21 ? BRACE|RIGHT|SHOOT : 0);
        for (int j=0;j<11;j++) if (!falling[j] && game.cell[195+j][324]==WATER) hit[j]=1;
    }
    for (int i=0;i<11;i++) assert(hit[i]);
    game.material=ROCK;
    drive(15,BRACE|RIGHT|SHOOT);
    drive(16,0);
    for (int y=195;y<=205;y++) assert(nearby(EARTH,323,y,2,1));
    assert(!nearby(EARTH,326,150,14,90));
    puts("PASS centered spray, continuous ceiling coverage and Earth wall");
}

static void projectiles(void) {
    for (int m=0;m<3;m++) {
        int kind=(int[]){WATER,LAVA,ROCK}[m];
        for (int d=0;d<8;d++) {
            int keys=(int[]){RIGHT,RIGHT|UP,UP,LEFT|UP,LEFT,LEFT|DOWN,DOWN,RIGHT|DOWN}[d];
            isolatedTank();
            box(240,130,120,125,AIR);
            assert(relocate(&game,(Point){300,190}));
            game.material=kind;
            drive(1,BRACE|SHOOT|keys);
            drive(6,0);
            assert(game.shotCount==3 && !game.sprayDelta);
            Shot center=game.shots[1];
            assert(center.x==300+14*(!!(keys&RIGHT)-!!(keys&LEFT)));
            assert(center.y==190+14*(!!(keys&DOWN)-!!(keys&UP)));
            drive(9,0);
            assert(!game.shotCount);
            if (kind==ROCK) assert(!nearby(EARTH,250,140,100,100));
            else assert(nearby(kind,250,140,100,100)==3);
        }

        isolatedTank();
        box(250,160,100,72,AIR);
        box(250,204,kind==ROCK ? 54 : 100,1,ROCK);
        box(322,160,1,44,METAL);
        assert(relocate(&game,(Point){300,200}));
        game.material=kind;
        drive(9,SHOOT|BRACE|RIGHT);
        capture(m==0 ? "spray-water" : m==1 ? "spray-lava" : "spray-earth");
        int deposit=kind==ROCK ? EARTH : kind;
        assert(game.shotCount && !nearby(deposit,304,190,18,14));
        drive(160,SHOOT|BRACE|RIGHT);
        drive(16,0);
        assert(nearby(METAL,322,160,1,44)==44 && !nearby(deposit,323,160,27,44));
        if (kind==ROCK) {
            for (int x=304;x<322;x++) assert(nearby(EARTH,x,195,1,9));
            drive(1,FIRE|RIGHT|BRACE); drive(1,0);
            assert(game.cell[200][305]==AIR);
        }
    }

    // Hold the trigger well beyond the old limit. The deposits are real
    // liquid, while the number of grains in flight stays bounded.
    for (int i=0;i<2;i++) {
        int kind=i ? LAVA : WATER;
        isolatedTank();
        box(245,145,160,160,ROCK);
        box(246,146,158,158,AIR);
        box(290,204,21,1,ROCK);
        assert(relocate(&game,(Point){300,200}));
        game.material=kind;
        drive(1200,BRACE|RIGHT|SHOOT);
        assert(game.shotCount && game.shotCount<=SHOTS);
        drive(16,0);
        int deposits=nearby(kind,246,146,158,158);
        assert(deposits>=2400 && abs(game.sprayDelta)==deposits);
    }

    // A diagonal can attach to a corner, without replacing the anchor.
    isolatedTank();
    box(270,150,60,80,AIR);
    game.cell[178][312]=METAL;
    assert(relocate(&game,(Point){300,190}));
    game.material=ROCK;
    drive(1,BRACE|RIGHT|UP|SHOOT); drive(16,0);
    assert(game.cell[178][312]==METAL && game.cell[179][312]==EARTH);

    // The ceiling is outside the barrel but too close for safe Earth.
    isolatedTank();
    box(270,170,60,60,AIR);
    box(270,185,60,1,ROCK);
    box(270,194,60,1,ROCK);
    assert(relocate(&game,(Point){300,190}));
    game.material=ROCK;
    drive(6,BRACE|UP|SHOOT);
    assert(game.obstructed && !nearby(EARTH,295,186,10,8));
    capture("blocked-earth");
    drive(1,0);

    // The barrel and both corners are checked before a projectile can escape.
    isolatedTank();
    box(270,170,60,60,AIR);
    box(303,190,1,15,ROCK);
    box(290,189,13,1,ROCK);
    assert(relocate(&game,(Point){300,193}));
    drive(1,RIGHT|UP|BRACE|SHOOT); drive(1,0);
    assert(!game.shotCount && game.obstructed);
    drive(1,0);
    puts("PASS eight directions, range, air, bridge, mining, corners and 1200 ticks per liquid");
}

static void sprayTools(void) {
    for (int i=0;i<3;i++) {
        int kind=(int[]){SAND,OIL,LAVA}[i],pool=kind==LAVA ? OIL : LAVA;
        isolatedTank();
        box(260,160,80,70,ROCK);
        box(265,165,70,39,AIR);
        box(314,201,1,3,ROCK);
        box(315,201,19,3,pool);
        assert(relocate(&game,(Point){300,200}));
        game.material=kind;
        int before=nearby(ROCK,310,204,30,10);
        drive(32,BRACE|RIGHT|SHOOT);
        if (kind==SAND) assert(nearby(LAVA,310,170,25,34)>57);
        else {
            assert(nearby(HOT_OIL,310,180,30,30)>0);
            assert(nearby(ROCK,310,204,30,10)==before);
            if (kind==OIL) capture("oil-fire");
        }
        drive(1,0);
    }
    isolatedTank();
    box(260,155,80,70,ROCK);
    box(265,160,70,44,AIR);
    box(265,174,70,2,ROCK);
    assert(relocate(&game,(Point){300,200}));
    game.material=GAS;
    drive(24,BRACE|UP|SHOOT); drive(50,0);
    int gas=nearby(GAS,265,176,70,8);
    assert(gas>24 && !nearby(GAS,265,160,70,14));
    capture("gas");
    assert(relocate(&game,(Point){300,182}));
    drive(1,BRACE|UP|FIRE); drive(80,0);
    assert(nearby(GAS,265,160,70,14)>0);
    puts("PASS sprayed sand melt, oil/lava both orders, gas ceiling and release");
}

static void cavities(void) {
    for (int i=0;i<4;i++) {
        int w=i ? 23 : 5,h=i ? 12 : 22,a=300-w/2;
        int lower=i>=2 ? 7 : 0,m=i%2 ? WATER : AIR;
        isolatedTank();
        box(250,160,100,100,ROCK);
        box(260,165,80,35,AIR);
        box(a,200,w-lower,h,m);
        if (lower) box(a+w-lower,201,lower,h,m);
        game.material=ROCK;
        bridgePass(300,193,DOWN,75);
        int packed=nearby(EARTH,a,200,w-lower,h)+nearby(EARTH,a+w-lower,201,lower,h);
        printf("hole %dx%d step width %d wet %d voids %d\n",w,h,lower,m==WATER,w*h-packed);
        assert(packed==w*h);
        if (!lower) capture(i ? "packed-wide" : "packed-deep");
        drive(35,DOWN|FIRE); drive(1,0);
        assert(nearby(EARTH,a,200,w,h)<w*h && py(&game)>200);
    }
    // A log protects the lower step but leaves the left floor clear.
    for (int lower=7;lower<=17;lower+=10) {
        isolatedTank();
        box(250,160,100,100,ROCK);
        box(260,165,80,35,AIR);
        box(289,200,23-lower,12,AIR);
        box(312-lower,201,lower,12,AIR);
        int y=lower==7 ? 211 : 212;
        game.logs[0]=(Point){303,y};
        game.material=ROCK;
        bridgePass(292,193,DOWN,75);
        assert(nearby(EARTH,289,211,6,1)==6);
        assert(game.logs[0].x==303 && game.logs[0].y==y);
        assert(nearby(AIR,303-HALF_LOG,y,2*HALF_LOG+1,1)==2*HALF_LOG+1);
    }
    for (int d=-1;d<=1;d+=2) {
        isolatedTank();
        box(250,155,100,100,ROCK);
        box(289,165,23,80,AIR);
        game.material=ROCK;
        assert(relocate(&game,(Point){300,190}));
        drive(1,BRACE|DOWN|(d<0 ? LEFT : RIGHT)|SHOOT); drive(12,0);
        assert(nearby(EARTH,300+11*d,196,1,14)>0);
        assert(!nearby(EARTH,289,215,23,30));
    }
}

static void frost(void) {
    isolatedTank();
    box(265,150,80,95,ROCK);
    box(270,180,49,24,AIR);
    box(319,159,3,80,AIR);
    box(240,232,140,12,AIR);
    game.springs[0]=(Spring){320,159,FALL};
    game.material=ICE;
    assert(relocate(&game,(Point){300,200}));
    drive(80,0);
    assert(nearby(WATER,319,210,3,20)==60);
    drive(1,BRACE|RIGHT|SHOOT);
    drive(44,0);
    capture("frost");
    printf("ice %d remaining fall %d\n",nearby(ICE,310,165,24,39),nearby(WATER,319,210,3,20));
    assert(nearby(ICE,310,165,24,39) && !nearby(WATER,319,210,3,20));
    assert(relocate(&game,(Point){312,199}));
    drive(1,BRACE|RIGHT|FIRE); drive(50,0);
    assert(game.minedIce && nearby(WATER,319,210,3,20));
    puts("PASS Frost stopped falling water and mining released it");
}

static void earthDam(void) {
    for (unsigned seed=0;seed<12;seed++) {
        upperGallery(seed*7);
        drive(1,CYCLE|LEFT|JET); drive(39,LEFT|JET);
        drive(42,LEFT); drive(14,JET);
        assert(game.material==ROCK && nearby(WATER,2,57,11,41)>=41);
        drive(10,BRACE|DOWN|SHOOT);
        if (!seed) capture("building");
        drive(36,BRACE|DOWN|SHOOT);
        drive(280,0);
        assert(!nearby(WATER,2,57,11,41) && nearby(WATER,56,30,24,9)>150);
        if (!seed) capture("earth-dam");
        drive(22,DOWN|FIRE); drive(320,0);
        assert(nearby(WATER,2,57,11,41)>=41 && nearby(WATER,56,30,24,9)<20);
        if (!seed) capture("earth-breach");
    }
    puts("PASS 12 controller-only Earth dams, flooded pools and reopened falls");
}

static void buriedHome(void) {
    dive(&game,42);
    Point home=game.home;
    box(home.x-10,home.y-11,21,15,ORE);
    // The first relocation candidates sit just outside the landing.
    game.cell[home.y-4][home.x-4]=OBSIDIAN;
    game.cell[home.y-4][home.x-3]=SAND;
    game.cell[home.y][home.x]=WATER;
    game.cell[home.y][home.x+1]=LAVA;
    int gold=count(ORE),water=count(WATER),lava=count(LAVA);
    assert(!relocate(&game,home) && atHome(&game) && clear(&game,px(&game),py(&game)));
    assert(game.cell[home.y-4][home.x-4]==OBSIDIAN && game.cell[home.y-4][home.x-3]==SAND);
    assert(count(ORE)==gold && count(WATER)==water && count(LAVA)==lava);
    capture("buried-home");
    assert(saveGame(&game) && loadGame(&game) && atHome(&game));
    assert(game.cell[home.y-4][home.x-4]==OBSIDIAN && game.cell[home.y-4][home.x-3]==SAND);
    assert(count(ORE)==gold && count(WATER)==water && count(LAVA)==lava);
}

static void steamPixels(void) {
    static uint32_t dry[240][320];
    for (int d=-1;d<=1;d+=2) {
        upperGallery(42);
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
// the same dry pile hit by a single drop falling from above.
static void meltPile(int grain,int dry) {
    upperGallery(42);
    box(2,2,W-4,H-4,ROCK);
    box(80,25,240,39,AIR);
    box(106,64,98,46,dry ? AIR : LAVA);
    for (int j=0;j<41;j++) box(155-j,69+j,2*j+1,1,grain);
    assert(count(grain)==1681 && count(LAVA)==(dry ? 0 : 2827));
    if (dry) {
        settle(&game); // Let the undisturbed pile sleep.
        assert(relocate(&game,(Point){139,60}));
        game.cell[60][155]=LAVA;
        game.active[60]=UINT32_MAX;
        game.left[60]=game.right[60]=155;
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

    // Spray directly over a pool. Displaced liquid must never vanish.
    isolatedTank();
    box(2,2,W-4,H-4,ROCK);
    box(100,20,110,45,AIR);
    box(100,64,18,1,ROCK);
    box(120,65,80,30,pool);
    assert(relocate(&game,(Point){111,60}));
    game.material=drop;
    int drawn=0;
    for (int i=0;i<200;i++) {
        step(&game,i<30 ? SHOOT : 0,0);
        if (!drawn && game.vents[0].life) {
            draw(&game,pixels,"BAYX");
            drawn=1;
        }
    }
    assert(drawn);
    int added=abs(game.sprayDelta);
    assert(added>30 && !count(drop) && count(OBSIDIAN)==added && count(pool)==2400-added);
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
        game.active[60]=UINT32_MAX;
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
    workshop(42);
    int a=firstGoldX();
    relocate(&game,(Point){a-28,48});
    drive(19,DOWN|RIGHT|BRACE|SHOOT);
    assert(game.material==WATER && game.vents[0].life);
    capture("pour");
    drive(1,0);
    workshop(42);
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
    workshop(42);
    relocate(&game,(Point){a+2,55});
    drive(1,DOWN|FIRE); drive(20,JET);
    assert(count(ORE)<gold && count(LAVA)+count(ORE)==lava+gold);
    drive(1,0);

    // A single grain lands, melts, then flows out through an open side.
    workshop(42);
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
    workshop(42);
    box(150,39,3,23,ROCK);
    box(151,40,1,20,ORE);
    game.cell[60][151]=LAVA;
    lava=count(LAVA);
    drive(35,0);
    assert(game.cell[40][151]==LAVA && count(LAVA)==lava+20);

    // Flow cannot outrun a side contact, even with open space underneath.
    workshop(42);
    box(145,42,10,10,AIR);
    game.cell[44][150]=LAVA; game.cell[44][151]=WATER;
    drive(1,0);
    assert(game.cell[45][150]==OBSIDIAN && game.cell[44][151]==AIR);

    // The vent lasts even after reloading mid-plume.
    workshop(42);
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
    game.material=ROCK;
    chord();
    saved=game;
    assert(loadGame(&game));
    assert(!memcmp(game.cell,saved.cell,sizeof game.cell) && game.material==ROCK);
    assert(px(&game)==px(&saved) && py(&game)==py(&saved) && game.seed==saved.seed);
    // Find the slot just replaced and truncate it. Restore the older grid.
    game.material=LAVA;
    assert(saveGame(&game) && loadGame(&game) && game.material==LAVA);
    char paths[2][1024];
    unsigned seq[2];
    for (int i=0;i<2;i++) {
        snprintf(paths[i],sizeof paths[i],"%s/siltwake-v13-%d.sav",getenv("XDG_DATA_HOME"),i);
        FILE *f=fopen(paths[i],"rb");
        assert(f && !fseek(f,4,SEEK_SET) && fread(&seq[i],4,1,f)==1);
        assert(!fseek(f,0,SEEK_END) && ftell(f)<135000);
        printf("slot %d: %ld bytes\n",i,ftell(f));
        assert(!fclose(f));
    }
    char *latest=paths[seq[0]<seq[1]];
    FILE *f=fopen(latest,"wb");
    assert(f && fputs("broken",f)>=0 && !fclose(f));
    assert(loadGame(&game) && game.material==ROCK && !memcmp(game.cell,saved.cell,sizeof game.cell));
    assert(!memcmp(game.vines,saved.vines,sizeof game.vines));
    // An unreadable sibling must block writes even with one good slot.
    assert(!remove(latest) && !mkdir(latest,0700));
    assert(loadGame(&game) && game.saveError && !saveGame(&game));
    assert(!remove(latest) && loadGame(&game) && !game.saveError);
    assert(saveGame(&game));
    // The safe landing search cannot respawn inside shifted material.
    memset(&game.cell[py(&game)][px(&game)-2],SAND,5);
    assert(saveGame(&game) && loadGame(&game) && clear(&game,px(&game),py(&game)));
    char tmp[1024];
    snprintf(tmp,sizeof tmp,"%s/siltwake-v13-write.tmp",getenv("XDG_DATA_HOME"));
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
    assert(!game.saveError && loadGame(&game) && game.material==WATER);
    drive(1,0);
}

static int command(int tick,int busy) {
    if (busy) return (tick<160 ? RIGHT|JET : DOWN)|FIRE;
    return tick<100 ? LEFT|FIRE : tick<170 ? DOWN|FIRE : RIGHT|FIRE;
}

// Compare every tick against an otherwise identical full-width scan.
static void spans(int scenario) {
    static Game full;
    upperGallery(42);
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
            // Red belt and gold suit stay on the same pixels.
            assert(pixels[120][160]==0xfff84651 && pixels[119][158]==0xffdf8736);
            int varied=0, i=160+u*100,j=120+v*60;
            for (int k=1;k<30;k++) varied|=pixels[j][i]!=pixels[j+k][i];
            assert(varied);
        }
    }
    capture("rim");

    // Fire into all four rims and the bottom corners from a narrow shaft.
    const struct { int x,y,aim; } shots[]={
        {12,H/2,LEFT},{W-13,H/2,RIGHT},{W/2,11,UP},
        {W/2,H-12,DOWN},{7,H-12,DOWN},{W-8,H-12,DOWN}
    };
    for (size_t i=0;i<sizeof shots/sizeof *shots;i++) {
        isolatedTank();
        int x=shots[i].x,y=shots[i].y,aim=shots[i].aim;
        box(2,2,W-4,H-4,ROCK);
        if (aim==LEFT || aim==RIGHT) box(x-10,y-5,21,11,AIR);
        else box(x-5,y-9,11,19,AIR);
        assert(relocate(&game,(Point){x,y}));
        game.material=ROCK;
        drive(12,BRACE|aim|SHOOT);
        draw(&game,pixels,"BAYX");
        if (aim==DOWN) assert(nearby(EARTH,x-5,H-3,11,1)==11);
        else if (aim==UP) assert(game.cell[2][x]==EARTH);
        else assert(nearby(EARTH,aim==LEFT ? 2 : W-3,y-5,1,11)>0);
        assert(count(RIM)==W*H-(W-4)*(H-4));
        drive(1,0);
    }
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
    caveShelf(42);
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

static void tapBuild(int key) {
    drive(1,key);
    drive(1,0);
}

typedef struct { int immersed,dry,surfaced,sheet,rewet; } Crossing;

static void rideTick(Piece *stern,Crossing *c) {
    drive(1,0);
    int x=px(&game),y=py(&game),contact=0;
    for (int i=-2;i<=2;i++) contact|=game.cell[y+4][x+i]==BUILT;
    assert(game.grounded && contact && abs(x-stern->x)<=HALF+2);
    if (y>120 && game.wet) c->immersed=1;
    if (!c->immersed) return;
    if (!c->surfaced) {
        c->dry=game.wet || stern->motion.fall ? 0 : c->dry+1;
        if (c->dry<30) return;
        c->surfaced=1;
    }
    assert(y>120 && y<150);
    // The falling stream is intermittent. Only allow spray at a sheet
    // seen within the last six ticks and within a plank of the rider.
    if (c->sheet) c->sheet--;
    for (int i=0;i<game.motionCount;i++) {
        Flow f=game.flows[i];
        if (f.dy>40 && abs(f.x-x)<=HALF && f.y<y && f.y+f.dy>=y-GRID) c->sheet=6;
    }
    if (game.wet) {
        c->rewet++;
        assert(c->sheet && c->rewet<=24);
    }
}

static void embark(void) {
    int x=px(&game);
    drive(1,FIRE);
    Crossing c={0};
    for (int i=0;i<120;i++) rideTick(&game.pieces[43],&c);
    assert(game.pieces[42].state && game.grounded && px(&game)<x-25);
}

static void ship(void) {
    dive(&game,42);
    int x=px(&game),y=py(&game);
    capture("launch");
    embark();
    capture("underway");
    Crossing c={0};
    int fall=0,descent=0,splash=0;
    for (int t=0;t<850;t++) {
        rideTick(&game.pieces[43],&c);
        Piece p=game.pieces[43];
        if (!fall && p.motion.pitch<=-6 && px(&game)<x-100) {
            capture("bow");
            fall=1;
        }
        if (!descent && p.y>=104) {
            assert(fall && p.motion.fall>0);
            capture("descent");
            descent=1;
        }
        if (!splash && p.motion.fall<0) {
            for (int k=0;k<12;k++) rideTick(&game.pieces[43],&c);
            int foam=0;
            for (int i=0;i<MOTES;i++) foam+=game.motes[i].kind==WATER && game.motes[i].life>25;
            assert(foam>=50);
            capture("impact");
            splash=1;
        }
    }
    assert(descent && splash && c.surfaced);
    for (int t=0;game.wet && t<6;t++) rideTick(&game.pieces[43],&c);
    assert(!game.wet);
    capture("resurfaced");
    // Fly over the lake, climb the diagonal passage and follow the
    // high tunnel to the east. No digging or relocation.
    int gate=game.pieces[42].x;
    for (int t=0;t<350;t++) {
        int a=px(&game)-gate;
        int height=a< -115 ? 121 : a< -62 ? 100+(-62-a)*21/53 : 102;
        drive(1,RIGHT|(py(&game)>height+3 ? JET : 0));
        if (t==135) capture("crystal-tunnel");
    }
    assert(px(&game)>gate+24 && py(&game)>=96 && py(&game)<110);
    dive(&game,42);
    embark();
    drive(12,JET);
    assert(py(&game)<y-8 && !game.grounded);
    drive(1,0);

    dive(&game,42);
    drive(16,RIGHT);
    assert(px(&game)>x+5 && py(&game)>y && !game.grounded);
    drive(1,0);
    dive(&game,42);
    drive(1,FIRE);
    drive(75,0);
    travel();
    assert(atHome(&game) && game.grounded && game.trip.x);
    Point trip=game.trip;
    drive(1300,0);
    assert(game.pieces[43].y>y+40);
    assert(saveGame(&game) && loadGame(&game));
    travel();
    assert(!game.trip.x && px(&game)==trip.x && clear(&game,px(&game),py(&game)));
    drive(60,0);
    assert(game.wet || game.grounded || py(&game)>trip.y);

    dive(&game,42);
    travel();
    assert(atHome(&game) && game.trip.x==x);
    tapBuild(BUILD_KEY);
    for (int i=48;i>=43;i--) {
        Piece p=game.pieces[i];
        assert(p.kind==WOOD);
        game.cursor=(Point){p.x,p.y};
        tapBuild(JET);
    }
    assert(game.count==45);
    tapBuild(BUILD_KEY);
    assert(loadGame(&game) && game.trip.x==x);
    travel();
    assert(!game.trip.x && px(&game)==x && clear(&game,x,py(&game)));
    puts("PASS pad launch, walk off, boost and recall after departure and dismantling");
}

static void cursorTo(int x,int y) {
    for (int i=0;i<400 && (game.cursor.x!=x || game.cursor.y!=y);i++) {
        int dx=x-game.cursor.x,dy=y-game.cursor.y;
        tapBuild((dx<0 ? LEFT : dx>0 ? RIGHT : 0)|(dy<0 ? UP : dy>0 ? DOWN : 0));
    }
    assert(game.cursor.x==x && game.cursor.y==y);
}

// The central plank covers no home-grid point. At maximum pitch
// a neighbor also shares its grid square. Navigate using only the hat
// and buttons, including after leaving the empty socket.
static void tiltedBuild(void) {
    for (int pitch=8;pitch<=16;pitch+=8) for (int seam=0;seam<=1;seam++) {
        workshop(42);
        int x=game.home.x+17+4*GRID,y=game.home.y-1;
        box(x-22,y-20,44,40,AIR);
        tapBuild(BUILD_KEY);
        Piece mid={.x=x+4,.y=y+4,.kind=WOOD,.motion={.pitch=pitch}};
        for (int i=-seam;i<=seam;i++) {
            Point q=plankCell(mid,i*GRID,0);
            Piece p=mid;
            p.x=q.x; p.y=q.y; p.motion.u=i*GRID;
            assert(restorePiece(&game,p));
        }
        cursorTo(x,y);
        tapBuild(BRACE);
        assert(game.tool==WOOD);
        if (!seam) game.cell[y-3][x-3]=EARTH;
        if (seam) tapBuild(RIGHT|DOWN);
        Piece preview;
        int k;
        assert(!resolveBuild(&game,&preview,&k) && k==seam);
        tapBuild(JET);
        assert(game.count==2*seam);
        if (!seam) {
            assert(game.cell[y-3][x-3]==EARTH);
            continue;
        }
        tapBuild(LEFT|UP);
        assert(!resolveBuild(&game,&preview,&k) && k==0);
        tapBuild(RIGHT|DOWN);
        assert(resolveBuild(&game,&preview,&k) && k<0);
        assert(preview.x==mid.x && preview.y==mid.y && preview.motion.pitch==pitch);
        tapBuild(FIRE);
        assert(game.count==3 && !memcmp(&preview,&game.pieces[2],sizeof preview));
        tapBuild(BUILD_KEY);
        assert(loadGame(&game) && game.count==3);
    }
    puts("PASS virtual pad, tilted corners, seam selection, removal, repair and reload");
}

static void woodGrid(void) {
    workshop(42);
    int x=game.home.x+17+4*GRID,y=game.home.y-1;
    box(x-22,y-24,80,54,AIR);
    tapBuild(BUILD_KEY);
    assert(restorePiece(&game,(Piece){.x=x,.y=y-13,.kind=WOOD,.motion={.pitch=8}}));
    cursorTo(x,y);
    tapBuild(BRACE);
    tapBuild(DOWN);
    assert(game.cursor.y==y+3);
    tapBuild(PREV);
    assert(game.tool==STONE && game.cursor.y==y);
    tapBuild(RIGHT);
    tapBuild(FIRE);
    tapBuild(DOWN);
    tapBuild(FIRE);
    assert(game.count==3 && nearby(BUILT,x+GRID-HALF,y-HALF,GRID,2*GRID)==2*GRID*GRID);
    cursorTo(x,y);
    tapBuild(BRACE);
    tapBuild(LEFT|UP);
    assert(game.cursor.x==x-3 && game.cursor.y==y-3);
    tapBuild(BRACE);
    assert(game.tool==GATE && game.cursor.x==x && game.cursor.y==y);
    tapBuild(PREV);
    tapBuild(DOWN);
    // Travel sideways out of fine steps and back without changing tools.
    for (int i=0;i<10;i++) tapBuild(RIGHT);
    assert(game.cursor.x>x+2*GRID && game.cursor.y==y);
    cursorTo(x,y);
    drive(400,LEFT|UP);
    drive(1,0);
    tapBuild(PREV);
    assert(game.tool==STONE && game.cursor.x==HALF+2 && game.cursor.y==HALF+2);
    puts("PASS Wood to Stone seam, diagonal tool switch, travel and flush rim");
}

static void place(int kind,int dx,int y) {
    cursorTo(game.home.x+17+dx,y);
    for (int i=0;i<BUILD_TOOLS && game.tool!=kind;i++) tapBuild(BRACE);
    assert(game.tool==kind);
    assert(canBuild(&game,NULL));
    tapBuild(FIRE);
}

// Use only the virtual pad to rebuild the six planks, launch, leave
// the moving deck and land with one boot on either side of a seam.
static void boarding(void) {
    dive(&game,42);
    int x=game.pieces[42].x;
    tapBuild(BUILD_KEY);
    tapBuild(BRACE);
    assert(game.tool==WOOD);
    for (int i=0;i<6;i++) {
        cursorTo(x-(i==5 ? 6 : 2+i)*GRID,41-(i==5 ? GRID : 0));
        tapBuild(JET);
        assert(game.count==50);
        tapBuild(FIRE);
        assert(game.count==51);
    }
    tapBuild(BUILD_KEY);
    drive(1,FIRE);
    drive(28,0);
    Piece *stern=&game.pieces[44];
    assert(stern->kind==WOOD && stern->x<x-2*GRID && game.grounded);
    int start=stern->x;
    drive(9,LEFT|JET);
    assert(!game.grounded && py(&game)<stern->y-12);
    drive(27,LEFT);
    assert(!game.grounded);
    for (int i=0;i<12 && !game.grounded;i++) drive(1,0);
    int offset=px(&game)-stern->x;
    assert(game.grounded && (offset==-4 || offset==-5) && stern->x<start-10);
    assert(game.pieces[45].kind==WOOD && game.pieces[45].x==stern->x-GRID);
    start=stern->x;
    Crossing c={0};
    for (int i=0;i<100;i++) {
        rideTick(stern,&c);
        assert(game.grounded && px(&game)==stern->x+offset && py(&game)==stern->y-8);
    }
    assert(stern->x<=start-33);
    for (int t=0;t<4000;t++) {
        rideTick(stern,&c);
        if (t==849) assert(c.surfaced);
    }
    assert(abs(stern->motion.pitch)<=2 && py(&game)>120 && py(&game)<150);
    assert(game.grounded && !game.wet && px(&game)>x-100 && px(&game)<x);
    capture("open-lake");
    drive(12,JET);
    assert(!game.grounded && game.vy<0);
    puts("PASS pad-built moving deck, airborne boarding across seam, lake crossing and boost");
}

// Gameplay card, from the starting shelf with only the virtual pad.
static void surfaceCard(void) {
    caveShelf(42);
    int x=px(&game);
    while (py(&game)>60 && game.tick<1100) drive(1,UP|JET|FIRE);
    assert(py(&game)<=60);
    drive(6,0);
    capture("daylight");
    tapBuild(BUILD_KEY);
    place(DIRT,0,77);
    place(DIRT,0,86);
    place(DIRT,-9,77);
    place(DIRT,9,77);
    place(DIRT,-9,86);
    place(DIRT,9,86);
    place(STONE,-18,86);
    place(STONE,-18,77);
    for (int i=68;i>=41;i-=9) place(STONE,-18,i);
    place(LAMP,-18,32);
    place(STONE,-27,41);
    place(SOURCE,-36,41);
    cursorTo(x-36,59);
    tapBuild(PREV);
    capture("wheel-preview");
    place(ROTOR,-36,59);
    place(STONE,9,68);
    place(STONE,9,59);
    place(LAVA_SOURCE,18,59);
    capture("surface-build");
    tapBuild(BUILD_KEY);
    drive(90,0);
    capture("surface-card");
    drive(7,JET);
    capture("surface-flight");
    drive(15,0);
    capture("surface-alt");
    printf("surface card x%d y%d tick%u\n",px(&game)-x,py(&game),game.tick);
}

static void buildAtHome(int kind) {
    workshop(42);
    tapBuild(BUILD_KEY);
    assert(game.mode==BUILD && !game.tick && canBuild(&game,NULL));
    if (kind==ROTOR || kind==SPLITTER) tapBuild(RIGHT);
    for (int i=0;i<kind;i++) tapBuild(BRACE);
    assert(game.tool==kind);
    tapBuild(FIRE);
    assert(game.count==1 && game.pieces[0].kind==kind);
}

// Capture the same physical ledge after startup and under sustained flow.
static void levelFall(void) {
    isolatedTank();
    box(2,2,W-4,H-4,ROCK);
    memset(game.springs,0,sizeof game.springs);
    memset(game.logs,0,sizeof game.logs);
    box(356,99,149,311,AIR);
    box(380,160,101,250,ROCK);
    game.springs[1]=(Spring){430,120,FALL};
    assert(relocate(&game,(Point){445,110}));
    for (int i=1;i<=2400;i++) {
        drive(1,0);
        if (i==300 || i==1200 || i==2400) {
            char name[32];
            snprintf(name,sizeof name,"level-%d",i);
            // Inspect both lips in the same frame without disturbing the run.
            static Game view;
            view=game;
            assert(relocate(&game,(Point){430,127}));
            capture(name);
            game=view;
            int l=nearby(WATER,356,160,24,250),r=nearby(WATER,481,160,24,250);
            printf("level at %d ticks, exits %d/%d\n",i,l,r);
            assert(nearby(WATER,356,99,149,311)==(int)game.released);
        }
    }
}

static void uplandRoutes(void) {
    for (int seed=0;seed<12;seed++) {
        stick=seed%2;
        caveShelf(seed);
        int x=px(&game),y=py(&game);
        for (int i=0;i<1150 && py(&game)>60;i++) drive(1,UP|JET|FIRE);
        assert(py(&game)<=60 && abs(px(&game)-x)<=3);
        int up=game.tick;
        drive(1,0);
        assert(nearby(WATER,x-25,92,14,10) && nearby(LAVA,x+42,42,7,9));
        for (int i=0;i<900 && py(&game)<y-6;i++) drive(1,DOWN|FIRE);
        printf("seed %d climb %d descent %d offset %d/%d\n",seed,up,game.tick-up,px(&game)-x,py(&game)-y);
        assert(abs(py(&game)-y)<=12 && abs(px(&game)-x)<12);
        drive(1,0);
    }
    stick=0;
}

// The fixed grid origin can be buried from the surface. The return action
// belongs to the actual landing, including after a checkpoint.
static void coveredHome(void) {
    for (int test=0;test<2;test++) {
        int kind=test ? DIRT : STONE;
        workshop(42);
        Point home=game.home;
        int x=home.x-1,y=home.y-1;
        box(x-6,44,13,1,ROCK);
        assert(relocate(&game,(Point){x,40}));
        tapBuild(BUILD_KEY);
        for (int j=-2;j<=2;j++) for (int i=-2;i<=2;i++)
            place(kind,i*GRID-18,y+j*GRID);
        tapBuild(BUILD_KEY);
        travel();
        drive(60,0);
        int a=px(&game),b=py(&game);
        assert((a-home.x)*(a-home.x)+(b-home.y)*(b-home.y)>18*18);
        assert(atHome(&game) && clear(&game,a,b) && game.trip.x==x && game.trip.y==40);
        assert(saveGame(&game) && loadGame(&game) && atHome(&game));
        assert(game.home.x==home.x && game.home.y==home.y);
        assert(nearby(kind==STONE ? BUILT : EARTH,x-22,y-22,45,45)==2025);
        if (kind==STONE) {
            drive(1,START); drive(1,0); drive(1,DOWN);
            capture("covered-home");
            drive(1,JET); drive(1,0);
        }
        travel();
        assert(px(&game)==x && py(&game)==40 && !game.trip.x && !game.returnBlocked);
        travel();
        assert(atHome(&game) && game.trip.y==40);
        box(x-26,14,53,53,EARTH);
        assert(saveGame(&game) && loadGame(&game) && atHome(&game));
        travel();
        assert(atHome(&game) && game.returnBlocked && !game.trip.x);
        assert(clear(&game,px(&game),py(&game)) && nearby(EARTH,x-26,14,53,53)==53*53);
        assert(nearby(kind==STONE ? BUILT : EARTH,x-22,y-22,45,45)==2025);
        assert(loadGame(&game) && atHome(&game) && !game.trip.x);
    }
    puts("PASS remote 5x5 Stone and Dirt, 2025 cells intact, supported landing, reload and surface return, blocked dive");
}

static void shaftRecall(void) {
    for (int width=1;width<=7;width++) {
        workshop(42);
        Point h=game.home,sky={h.x+17,40};
        assert(relocate(&game,sky));
        tapBuild(BUILD_KEY);
        for (int j=0;j<3;j++) for (int i=0;i<width;i++) {
            int column=i%2 ? (i+1)/2 : -i/2;
            place(DIRT,-18+column*GRID,h.y+8+j*GRID);
            tapBuild(JET);
        }
        tapBuild(BUILD_KEY);
        travel();
        int x=px(&game),y=py(&game);
        assert(game.grounded && atHome(&game) && clear(&game,x,y));
        drive(240,0);
        assert(px(&game)==x && py(&game)==y && atHome(&game));
        assert(saveGame(&game) && loadGame(&game) && atHome(&game));
        assert(game.trip.x==sky.x && game.trip.y==sky.y);
        if (width==1) capture("shaft-landing");
        travel();
        assert(px(&game)==sky.x && py(&game)==sky.y && !game.trip.x);
        // A checkpoint directly over the hole must still restore in midair.
        assert(relocate(&game,h) && !game.grounded);
        assert(saveGame(&game) && loadGame(&game));
        assert(px(&game)==h.x && py(&game)==h.y && !game.grounded);
    }
    puts("PASS 9 to 63-cell shafts, 240 settled ticks, reload, exact sky return and midair checkpoint");
}

static void gateOverlap(void) {
    for (int axis=0;axis<2;axis++) for (int d=-1;d<=1;d+=2) {
        int dx=axis ? d : 0,dy=axis ? 0 : d;
        int edge=axis ? 2 : 3;
        for (int distance=5;distance<=edge+HALF+1;distance++) {
            workshop(42);
            int x=px(&game),y=py(&game);
            box(x-14,y-14,29,29,AIR);
            assert(restorePiece(&game,(Piece){x+dx*distance,y+dy*distance,GATE,1,0,.light=0}));
            int a=x+dx*(edge+1),b=y+dy*(edge+1);
            game.cell[b][a]=EARTH;
            int aim=dx ? (dx<0 ? LEFT : RIGHT) : (dy<0 ? UP : DOWN);
            drive(1,BRACE|aim|FIRE);
            assert(game.cell[b][a]==AIR && game.count==1 && game.pieces[0].state);
            assert(!!(game.blocked&FIRE)==(distance>edge+HALF));
            drive(1,0);
        }
    }
    puts("PASS open gate at boots, head and sides, normal mining through overlap and scoped clearing outside");
}

static void switchMining(void) {
    for (int k=0;k<2;k++) {
        workshop(42);
        int x=px(&game),y=py(&game);
        box(x-16,y-10,33,16,AIR);
        box(x-16,y+6,33,6,ROCK);
        if (!k) {
            tapBuild(BUILD_KEY);
            place(LAMP,0,y-1);
            tapBuild(BUILD_KEY);
        } else assert(restorePiece(&game,(Piece){x,y,GATE,1,0,.light=0}));
        drive(1,BRACE|DOWN|FIRE);
        assert(game.cell[y+6][x]==AIR && game.count==1 && game.pieces[0].state==k);
        drive(1,0);
    }
    for (int k=0;k<3;k++) {
        workshop(42);
        int x=px(&game),y=py(&game);
        box(x-8,y-10,25,14,AIR);
        box(x-8,y+4,25,6,ROCK);
        box(x+5,y+4,9,1,AIR);
        assert(restorePiece(&game,(Piece){x+9,y,GATE,1,0,.light=0}));
        int m=(int[]){SAND,EARTH,OBSIDIAN}[k];
        // Confine loose grains at the far edge despite random lateral drift.
        box(x+14,y-4,1,9,ROCK);
        box(x+5,y-4,9,9,m);
        game.cell[y-5][x+5]=EARTH;
        drive(25,BRACE|RIGHT|FIRE);
        assert(game.count==1 && game.pieces[0].state && game.cell[y-5][x+5]==EARTH);
        assert(game.cell[y][x+5]==AIR && game.cell[y][x+13]==m);
        drive(1,0);
        box(x+5,y-4,9,9,AIR);
        game.logs[0]=(Point){x+9,y};
        drive(1,BRACE|RIGHT|FIRE);
        assert(game.pieces[0].state);
        game.logs[0]=(Point){0};
        drive(12,BRACE|RIGHT|FIRE);
        assert(game.pieces[0].state);
        drive(1,0);
        drive(1,BRACE|RIGHT|FIRE);
        assert(!game.pieces[0].state && clear(&game,px(&game),py(&game)));
        drive(1,0);
    }
    puts("PASS downward mining inside lamp and open gate, scoped sand, Earth and obsidian removal, hold, log and fresh close");
}

static void editing(void) {
    workshop(42);
    int sx=px(&game),sy=py(&game);
    tapBuild(BUILD_KEY); tapBuild(PREV);
    tapBuild(LEFT); tapBuild(LEFT|DOWN);
    int x=game.cursor.x,y=game.cursor.y;
    assert(x==sx-9 && y==sy+8 && canBuild(&game,NULL));
    capture("home-placement");
    tapBuild(FIRE);
    assert(nearby(EARTH,x-4,y-4,9,9)==81);
    // A mapped south tap entirely between two frames.
    SDL_Event e={.type=SDL_EVENT_GAMEPAD_BUTTON_DOWN};
    e.gbutton.which=SDL_GetGamepadID(pad);
    e.gbutton.button=SDL_GAMEPAD_BUTTON_SOUTH;
    e.gbutton.down=1; assert(SDL_PushEvent(&e));
    e.type=SDL_EVENT_GAMEPAD_BUTTON_UP;
    e.gbutton.down=0; assert(SDL_PushEvent(&e));
    tick();
    assert(!held() && nearby(AIR,x-4,y-4,9,9)==81);
    tapBuild(JET);
    tapBuild(FIRE);
    game.cell[y][x]=WATER;
    game.cell[y][x-1]=SAND;
    game.cell[y][x+1]=ROCK;
    game.cell[y][x-5]=EARTH;
    drive(1,JET|LEFT);
    assert(game.cursor.x==x && nearby(AIR,x-4,y-4,9,9)==79);
    drive(23,JET|LEFT);
    assert(game.cursor.x<x && game.cell[y][x-5]==EARTH && game.cell[y][x]==WATER);
    drive(1,0);
    drive(350,UP|LEFT);
    assert(game.cursor.x==6 && game.cursor.y==6);
    drive(1,0);
    tapBuild(BRACE); tapBuild(FIRE);
    assert(game.count==1 && game.cell[2][2]==BUILT);
    tapBuild(JET);
    for (int i=0;i<ROTOR;i++) tapBuild(BRACE);
    assert(!canBuild(&game,NULL));
    drive(520,RIGHT|DOWN); drive(1,0);
    assert(game.cursor.x==W-7 && game.cursor.y==H-7 && !canBuild(&game,NULL));
    assert(!game.tick && px(&game)==sx && py(&game)==sy);
    tapBuild(BRACE); tapBuild(FIRE);
    assert(game.count==1 && game.pieces[0].kind==SOURCE);
    capture("far-rim");
    tapBuild(BUILD_KEY);
    assert(saveGame(&game) && loadGame(&game) && game.count==1 && px(&game)==sx);
    for (int j=-1;j<=1;j++) for (int i=-1;i<=1;i++) {
        buildAtHome(ROTOR);
        Point p=game.cursor;
        cursorTo(p.x+i*GRID,p.y+j*GRID);
        int target;
        assert(!canBuild(&game,&target) && target==0);
        tapBuild(FIRE);
        assert(game.count==1);
        tapBuild(JET);
        assert(!game.count);
        cursorTo(p.x,p.y);
        tapBuild(FIRE);
        tapBuild(BUILD_KEY);
        assert(relocate(&game,(Point){p.x+i*GRID,p.y+j*GRID}));
        tapBuild(BRACE|FIRE|(i>0 ? LEFT : RIGHT));
        assert(!game.count);
    }
    puts("PASS home down-left, both B paths, mixed ground, held travel, map corners and nine wheel targets");
}

static void waterWorks(void) {
    buildAtHome(SPLITTER);
    int x=game.cursor.x,y=game.cursor.y;
    place(SOURCE,2*GRID,y-GRID);
    place(BUCKET,GRID,y+GRID);
    place(BUCKET,GRID,y+2*GRID);
    place(DRAIN,GRID,y+3*GRID);
    tapBuild(BUILD_KEY);
    drive(65,0);
    capture("buckets");
    for (int i=1;i<=3;i++) {
        drive(23,FIRE);
        drive(1,0);
        assert(game.pieces[0].state==i%3);
        capture(i==1 ? "left" : i==2 ? "right" : "both");
        assert(saveGame(&game) && loadGame(&game));
        tapBuild(BUILD_KEY);
        cursorTo(x,y);
        tapBuild(FIRE);
        assert(game.pieces[0].state==i%3);
        tapBuild(BUILD_KEY);
    }
    for (int k=0;k<4;k++) {
        int kind=(int[]){SOURCE,LAVA_SOURCE,DRAIN,LAMP}[k];
        buildAtHome(kind);
        tapBuild(BUILD_KEY);
        drive(22,BRACE|RIGHT|FIRE);
        drive(1,0);
        assert(game.count==1 && game.pieces[0].state==1);
        assert(saveGame(&game) && loadGame(&game));
        Piece p=game.pieces[0];
        if (kind==DRAIN) game.cell[p.y][p.x]=WATER;
        int n=game.sprayDelta;
        drive(2,0);
        assert(game.sprayDelta==n);
        tapBuild(BRACE|RIGHT|FIRE);
        assert(!game.pieces[0].state);
        if (kind==SOURCE || kind==LAVA_SOURCE) assert(kind==SOURCE ? game.sprayDelta>n : game.sprayDelta<n);
        if (kind==DRAIN) assert(game.sprayDelta==n-1);
        tapBuild(BUILD_KEY);
        tapBuild(JET);
        assert(!game.count);
    }
    puts("PASS pad-built source, splitter, stacked buckets, drain and three distinct switch states");
}

static void matchedEarth(void) {
    for (int k=0;k<6;k++) {
        workshop(42);
        int x=px(&game),y=(int[]){60,210,460,735,960,1310}[k];
        box(x-32,y-24,64,50,ROCK);
        box(x-31,y-23,60,27,AIR);
        assert(relocate(&game,(Point){x,y}));
        tapBuild(BUILD_KEY);
        tapBuild(PREV); tapBuild(FIRE);
        assert(nearby(EARTH,x+4,y-10,15,20)==81);
        tapBuild(BUILD_KEY);
        pickMaterial(RIGHT|DOWN);
        assert(game.material==ROCK); drive(16,LEFT|BRACE|SHOOT);
        drive(20,0);
        assert(nearby(EARTH,x-31,y-23,60,48)>81);
        char name[32];
        snprintf(name,sizeof name,"ground-%d",y);
        capture(name);
        for (int j=y-23;j<=y+24;j++) for (int i=x-31;i<=x+28;i++)
            if (game.cell[j][i]==EARTH) game.cell[j][i]=ROCK;
        draw(&game,comparison,"BAYX");
        assert(!memcmp(pixels,comparison,sizeof comparison));
    }
    puts("PASS six full frames, Build Dirt and spray deposits identical to rock");
}

static void mineBuilt(int reload) {
    if (reload) {
        assert(saveGame(&game) && loadGame(&game));
        assert(game.count==1);
    }
    assert(game.mode==PLAY);
    Piece p=game.pieces[0];
    drive(1,FIRE|RIGHT|BRACE);
    assert(game.cooldown==SWING && game.hit.x);
    if (interactive(p.kind)) {
        drive(32,FIRE|RIGHT|BRACE);
        assert(game.count==1 && game.pieces[0].state!=p.state);
        drive(1,0);
        assert(saveGame(&game) && loadGame(&game) && game.pieces[0].state!=p.state);
        tapBuild(BUILD_KEY);
        tapBuild(FIRE);
        assert(game.count==1 && game.pieces[0].state!=p.state);
        tapBuild(JET);
        tapBuild(BUILD_KEY);
    }
    drive(1,0);
    assert(!game.count);
    for (int y=0;y<H;y++) assert(!memchr(game.cell[y],BUILT,W));
    assert(saveGame(&game) && loadGame(&game) && !game.count);
}

static void machinery(void) {
    workshop(42);
    int x=px(&game)+GRID,y=py(&game)-1;
    memset(game.springs,0,sizeof game.springs);
    memset(game.vines,0,sizeof game.vines);
    box(x-HALF-1,y-14,GRID+2,61,ROCK);
    box(x-HALF,y-14,GRID,61,AIR);
    box(x-HALF-1,y-HALF,1,GRID,AIR);
    tapKey(SDL_SCANCODE_G); tick();
    tapKey(SDL_SCANCODE_L); tick();
    assert(game.mode==BUILD && game.tool==DIRT);
    tapKey(SDL_SCANCODE_L); tick();
    assert(game.tool==BUCKET);
    tapBuild(PREV); tapBuild(PREV);
    assert(game.tool==LAVA_SOURCE);
    place(STONE,GRID,y);
    place(SOURCE,GRID,y-GRID);
    place(ROTOR,GRID,y+3*GRID);
    place(DRAIN,GRID,y+5*GRID);
    assert(game.count==4 && !game.tick);
    tapBuild(BUILD_KEY);
    drive(35,0);
    assert(game.cell[y-HALF-1][x]==WATER && !game.pieces[2].light);
    tapBuild(BUILD_KEY);
    tapBuild(JET);
    place(GATE,GRID,y);
    tapBuild(FIRE);
    tapKey(SDL_SCANCODE_SPACE); tick();
    assert(!game.pieces[3].state);
    tapKey(SDL_SCANCODE_G); tick();
    tapKey(SDL_SCANCODE_SPACE); tick();
    assert(game.pieces[3].state);
    drive(80,0);
    assert(game.pieces[2].light && game.cell[y][x+HALF]==WATER);
    assert(game.cell[y+5*GRID+HALF][x+HALF]==AIR);
    capture("powered");
    assert(saveGame(&game) && loadGame(&game) && game.pieces[2].light);
    tapBuild(BUILD_KEY);
    tapBuild(FIRE);
    assert(game.pieces[3].state);
    capture("open-gate");
    tapBuild(BUILD_KEY);
    drive(40,FIRE);
    assert(!game.pieces[3].state && game.cell[y+GRID][x+HALF]==AIR);
    drive(1,0);
    buildAtHome(LAMP);
    tapBuild(BUILD_KEY);
    draw(&game,pixels,"BAYX");
    capture("lamp");
    game.pieces[0].state=1;
    draw(&game,comparison,"BAYX");
    assert(pixels[116][207]!=comparison[116][207]);
    game.pieces[0].state=0;
    mineBuilt(1);
    puts("PASS stone seal, play-only gate, current, drain, powered wheel reload, lamp and keyboard");
}

static void buildLimits(void) {
    buildAtHome(GATE);
    tapBuild(FIRE);
    Point pos=game.cursor;
    assert(!game.pieces[0].state);
    tapBuild(BUILD_KEY);
    drive(1,FIRE); drive(12,0);
    assert(relocate(&game,pos));
    drive(1,FIRE);
    assert(game.pieces[0].state && clear(&game,pos.x,pos.y));
    drive(1,0);

    workshop(42);
    tapBuild(BUILD_KEY);
    int x=game.cursor.x,y=game.cursor.y;
    game.cell[y][x]=AIR;
    game.springs[0]=(Spring){x,y,FALL};
    assert(canBuild(&game,NULL));
    game.cell[y][x-4]=FRAGILE;
    assert(canBuild(&game,NULL));
    game.cell[py(&game)][px(&game)+4]=FRAGILE;
    assert(canBuild(&game,NULL));
    game.cell[py(&game)][px(&game)+4]=ROCK;
    assert(canBuild(&game,NULL));
    tapBuild(FIRE);
    assert(game.cell[py(&game)][px(&game)+4]==ROCK);
    game.cell[py(&game)][px(&game)+4]=AIR;
    tapBuild(UP|LEFT);
    for (int i=1;i<PIECES;i++) {
        int a=30+(i%96)*GRID,b=30+(i/96)*GRID;
        for (int j=-HALF;j<=HALF;j++) memset(game.cell[b+j]+a-HALF,AIR,GRID);
        assert(restorePiece(&game,(Piece){.x=a,.y=b,.kind=STONE}));
    }
    assert(!canBuild(&game,NULL));
    capture("full-build");
    Piece last=game.pieces[PIECES-1];
    tapBuild(FIRE);
    assert(game.count==PIECES && !memcmp(&last,&game.pieces[PIECES-1],sizeof last));
    tapBuild(PREV);
    assert(game.tool==DIRT && canBuild(&game,NULL));
    tapBuild(FIRE);
    assert(game.count==PIECES && game.cell[game.cursor.y][game.cursor.x]==EARTH);
    assert(saveGame(&game) && loadGame(&game) && game.count==PIECES);
    tapBuild(BUILD_KEY);
    tapBuild(JET);
    assert(game.count==PIECES-1 && canBuild(&game,NULL));
    tapBuild(FIRE);
    assert(game.count==PIECES);
    workshop(42);
    y=H-62;
    x=(game.cell[y][DX]==FRAGILE ? DX : (COLS-3)*DX)+61+2*107;
    assert(relocate(&game,(Point){x,y-4}));
    tapBuild(BUILD_KEY);
    game.cursor=(Point){x,y+35};
    assert(game.cell[y+35][x]==AIR && canBuild(&game,NULL));
    tapBuild(FIRE);
    assert(game.count==1 && game.cell[y+35][x]==BUILT && game.cell[y][x]==FRAGILE);
    game.cursor=(Point){x,y+HALF};
    tapBuild(FIRE);
    assert(game.cell[y][x]==BUILT);
    puts("PASS occupied gate, fixed mouths, remote gallery edits, full devices, Dirt at capacity and reload");
}

// The last partial tile owns the outer block, even with another block
// touching its inner edge. The two centers must never share a B target.
static void rimWood(void) {
    for (int d=0;d<4;d++) {
        int dx=(int[]){-1,1,0,0}[d],dy=(int[]){0,0,-1,1}[d];
        int dir=(int[]){LEFT,RIGHT,UP,DOWN}[d];
        int x=dx<0 ? 6 : dx>0 ? W-7 : 1000;
        int y=dy<0 ? 6 : dy>0 ? H-7 : 762;
        workshop(42);
        game.home=(Point){dx<0 ? 978 : dx>0 ? 985 : 983,dy<0 ? 762 : dy>0 ? 769 : 763};
        for (int j=y-30;j<=y+30;j++) for (int i=x-30;i<=x+30;i++)
            if (i>=2 && i<W-2 && j>=2 && j<H-2) game.cell[j][i]=AIR;
        if (dir==DOWN) {
            assert(relocate(&game,(Point){x-GRID,1425}));
            tapBuild(BUILD_KEY); tapBuild(BRACE); tapBuild(FIRE);
            assert(game.count==1 && game.pieces[0].y==1425);
            tapBuild(BUILD_KEY);
            drive(12,0);
            assert(game.pieces[0].y==1433);
        } else assert(restorePiece(&game,(Piece){.x=x,.y=y,.kind=WOOD}));
        int a=x-dx*GRID,b=y-dy*GRID;
        assert(restorePiece(&game,(Piece){.x=a,.y=b,.kind=WOOD}));
        assert(relocate(&game,(Point){x-(dy ? GRID : 0),y-(dx ? GRID : 0)}));
        game.facing=dx ? dx : 1;
        assert(saveGame(&game) && loadGame(&game));
        tapBuild(BUILD_KEY);
        if (dx) tapBuild(DOWN);
        int target;
        // A wheel preview overlaps the first block but B owns the second.
        game.tool=ROTOR;
        assert(!canBuild(&game,&target) && target==1);
        game.tool=STONE;
        assert(!canBuild(&game,&target) && target==1);
        tapBuild(dir);
        assert(!canBuild(&game,&target) && target==0);
        if (dir==DOWN) capture("rim-wood");
        tapBuild(FIRE|JET);
        assert(game.count==2);
        tapBuild(JET);
        assert(game.count==1 && game.pieces[0].x==a && game.pieces[0].y==b);
        assert(canBuild(&game,&target) && target==-1);
        tapBuild(FIRE); tapBuild(JET);
        assert(game.count==1 && game.cell[y][x]==AIR && game.cell[b][a]==BUILT);
        assert(loadGame(&game) && game.count==2);
        drive(1,FIRE|BRACE|(dx ? DOWN : RIGHT));
        assert(game.cooldown==SWING && game.count==1 && game.cell[y][x]==AIR);
        assert(game.pieces[0].x==a && abs(game.pieces[0].y-b)<=1);
        drive(1,0);
    }
    puts("PASS all four rims, moved wood at 1433, adjacent targets, B, reload, normal A and blocked placement");
}

static void replaceBank(void) {
    static Game before;
    const int mix[]={WATER,ROCK,ICE,EARTH,SAND,LAVA,ORE,OBSIDIAN,RUBBLE,
                     OIL,HOT_OIL,GAS,PRIMED,FLAME,AIR};
    for (int kind=0;kind<BUILD_TOOLS;kind++) for (int trial=0;trial<4;trial++) {
        workshop(42);
        tapBuild(BUILD_KEY);
        tapBuild(LEFT|DOWN);
        if (kind==ROTOR) tapBuild(DOWN);
        int x=game.cursor.x,y=game.cursor.y;
        assert(x==px(&game) && y-extent(kind)==py(&game)+4);
        for (int i=0;i<kind;i++) tapBuild(BRACE);
        assert(game.tool==kind);
        // Five full mixes plus the first six cells. The partial mix
        // has equal counts of water/ice and grains/lava.
        const int delta[]={0,0,-GRID*GRID,5};
        for (int j=0;j<GRID;j++) for (int i=0;i<GRID;i++) {
            int m=trial==0 ? ROCK : trial==1 ? EARTH : trial==2 ? WATER :
                mix[(j*GRID+i)%(sizeof mix/sizeof *mix)];
            game.cell[y-HALF+j][x-HALF+i]=m;
        }
        // An ordinary slope already begins before the top of the tile.
        if (trial==3) game.cell[y-HALF-1][x+3]=ROCK;
        Piece preview;
        resolveBuild(&game,&preview,NULL);
        int w=halfWidth(preview),h=extent(kind);
        if (kind==ROTOR || kind==SPLITTER) {
            for (int j=-h;j<=h;j++) for (int i=-w;i<=w;i++)
                if (abs(i)>HALF || abs(j)>HALF) game.cell[y+j][x+i]=ROCK;
        }
        before=game;
        assert(canBuild(&game,NULL));
        tapBuild(FIRE|JET);
        assert(!game.count && !memcmp(game.cell,before.cell,sizeof game.cell));
        tapBuild(FIRE);
        int material=kind==DIRT ? EARTH :
            kind==STONE || kind==WOOD || kind==GATE || kind==BOMB ? BUILT : AIR;
        for (int j=-h;j<=h;j++) memset(before.cell[y+j]+x-w,material,2*w+1);
        if (kind==SPLITTER || kind==BUCKET)
            for (int j=-1;j<=1;j++) memset(before.cell[y+j]+x-w,BUILT,2*w+1);
        assert(!memcmp(game.cell,before.cell,sizeof game.cell));
        assert(game.sprayDelta==delta[trial] && !game.minedIce && !game.minedSand && !game.tick);
        assert(game.count==(kind!=DIRT));
        if (kind!=DIRT) assert(game.pieces[0].kind==kind && game.pieces[0].x==x && game.pieces[0].y==y);
        if (trial!=3) continue;
        drive(1,BUILD_KEY);
        assert(!game.saveError && loadGame(&game));
        assert(!memcmp(game.cell,before.cell,sizeof game.cell));
        drive(1,0);
        if (kind!=DIRT) {
            drive(1,DOWN|FIRE);
            assert(game.count==interactive(kind) && game.hit.x && game.cooldown==SWING);
            drive(1,0);
        } else {
            // Same start, same swing, comparing the entire cut to natural rock.
            before=game;
            for (int j=-HALF;j<=HALF;j++) memset(before.cell[y+j]+x-HALF,ROCK,GRID);
            step(&before,DOWN|FIRE,DOWN|FIRE);
            drive(1,DOWN|FIRE);
            assert(game.hit.x && game.cooldown==before.cooldown);
            int left=nearby(EARTH,x-HALF,y-HALF,GRID,GRID);
            assert(left && left<GRID*GRID);
            for (int j=-HALF;j<=HALF;j++) for (int i=-HALF;i<=HALF;i++)
                assert((game.cell[y+j][x+i]==EARTH)==(before.cell[y+j][x+i]==ROCK));
            drive(1,0);
        }
    }

    workshop(42);
    tapBuild(BUILD_KEY);
    drive(1,LEFT|DOWN|FIRE);
    drive(2,FIRE);
    drive(1,0);
    assert(!game.count); // Never place on the same tick as a cursor move.
    int x=game.cursor.x,y=game.cursor.y;
    for (int j=0;j<12;j++) for (int i=-8;i<=21;i++)
        game.cell[y-HALF+j][x+i]=i<3+j ? EARTH : WATER;
    assert(canBuild(&game,NULL));
    capture("bank-stone");
    tapBuild(FIRE);
    assert(game.count==1 && !canBuild(&game,NULL));
    capture("bank-placed");
    tapBuild(RIGHT);
    tapBuild(LEFT|JET);
    assert(game.count==1);
    tapBuild(LEFT);
    tapBuild(JET);
    tapBuild(PREV);
    assert(canBuild(&game,NULL));
    capture("bank-dirt");
    game.frost[0]=(Site){x,y,5};
    game.cell[y][x]=ICE;
    game.vents[0]=(Vent){x,y,STEAM};
    game.motes[0]=(Mote){.x=x*SCALE,.y=y*SCALE,.life=10};
    game.shots[0]=(Shot){.x=x,.y=y,.material=WATER};
    game.shots[1]=(Shot){.x=x+GRID,.y=y,.material=WATER};
    game.shotCount=2;
    game.loads[0]=(Load){x,y,0,35,1};
    game.loadCount=1;
    game.jets[0]=(Jet){.x=x-GRID,.y=y,.dx=GRID*2};
    game.jetCount=1;
    game.flows[0]=(Flow){x,y-GRID,0,GRID*2};
    game.motionCount=game.flowCount=1;
    tapBuild(FIRE);
    assert(!game.frost[0].x && !game.vents[0].life && !game.motes[0].life);
    assert(game.shotCount==1 && game.shots[0].x==x+GRID);
    assert(!game.loadCount && !game.jetCount && !game.motionCount && !game.flowCount);
    assert(!restorePiece(&game,(Piece){.x=x,.y=y,.kind=DIRT}));
    tapBuild(JET);
    assert(!nearby(EARTH,x-HALF,y-HALF,GRID,GRID));
    tapBuild(FIRE);
    capture("bank-filled");
    puts("PASS all twelve below feet on rock, Earth, water and mixed terrain, exact bounds, balance, effects, reload and mining");
}

static void construction(void) {
    replaceBank();
    rimWood();
    buildLimits();
    machinery();
    for (int reload=0;reload<=1;reload++) {
        for (int k=0;k<KINDS;k++) {
            buildAtHome(k);
            tapBuild(BUILD_KEY);
            mineBuilt(reload);
        }
        buildAtHome(GATE);
        tapBuild(BUILD_KEY);
        drive(1,FIRE); drive(12,0);
        assert(game.pieces[0].state);
        mineBuilt(reload);

        // A falling block meets a pool, then burns in its new position.
        buildAtHome(WOOD);
        Piece p=game.pieces[0];
        for (int j=0;j<=GRID;j++) for (int i=-HALF-1;i<=HALF+1;i++)
            game.cell[p.y+HALF+1+j][p.x+i]=ROCK;
        for (int j=0;j<GRID;j++) for (int i=-HALF;i<=HALF;i++)
            game.cell[p.y+HALF+1+j][p.x+i]=j<2 ? AIR : WATER;
        tapBuild(BUILD_KEY);
        drive(12,0);
        assert(game.pieces[0].y==p.y+2);
        pickMaterial(UP);
        drive(6,SHOOT);
        drive(3,0);
        assert(game.pieces[0].state);
        capture("burning-wood");
        mineBuilt(reload);
    }
    for (int k=0;k<3;k++) {
        buildAtHome(k ? BOMB : WOOD);
        tapBuild(BUILD_KEY);
        pickMaterial(UP);
        drive(6,SHOOT);
        drive(3,0);
        assert(game.pieces[0].state);
        if (k==2) { mineBuilt(1); continue; }
        drive(game.pieces[0].state,0);
        assert(!game.count);
        assert(!!game.blasts[BLASTS-1].life==k);
        if (k) capture("built-blast");
    }
    buildAtHome(STONE);
    tapBuild(UP|LEFT);
    tapBuild(FIRE);
    assert(game.count==2);
    tapBuild(BUILD_KEY);
    drive(1,FIRE);
    assert(game.count==1 && game.pieces[0].y<py(&game)-GRID);
    drive(1,0);
    tapBuild(BUILD_KEY);
    tapBuild(UP|LEFT);
    tapBuild(JET);
    assert(!game.count);
    tapBuild(DOWN);
    tapBuild(FIRE);
    assert(!game.count && !canBuild(&game,NULL));
    capture("blocked-build");
    tapBuild(RIGHT);
    tapBuild(PREV);
    assert(game.tool==DIRT);
    tapBuild(PREV);
    assert(game.tool==BUCKET);
    tapBuild(PREV); tapBuild(PREV);
    assert(game.tool==LAVA_SOURCE);
    capture("grid");
    int remaining=game.cooldown;
    drive(1,FIRE|BUILD_KEY|JET|SHOOT);
    drive(5,FIRE|JET|SHOOT);
    assert(game.mode==PLAY && !game.count && game.cooldown<=remaining && !game.shotCount && game.grounded);
    drive(1,0);
    buildAtHome(LAMP);
    tapBuild(START);
    assert(game.mode==PAUSED && !game.tick && loadGame(&game) && game.count==1);
    mineBuilt(0);
    puts("PASS Select, L/R, placement, protection, pause, removal, A on all eleven devices before/after reload, open gate, floating burning wood and lit fuse");
}

// Start with a generated cave and the real diver. A short shelf isolates
// the moving front from unrelated rivers without disabling the solver.
static void cueShelf(int depth) {
    workshop(42);
    int x=px(&game);
    box(x-42,depth-28,86,66,ROCK);
    box(x-41,depth-27,84,64,AIR);
    box(x-40,depth+4,44,4,ROCK);
    assert(relocate(&game,(Point){x,depth}));
    drive(1,0);
}

// Sample the top of the rim four pixels either side of the pivot.
// A one-pixel step here is visible even at native resolution.
static void checkRim(int index,int slope) {
    Point cam=camera(&game);
    Piece p=game.pieces[index];
    int x=cam.x+2*p.x+1,y=cam.y+2*p.y+1-6;
    // A falling droplet can cover a sample. Leave the captures intact.
    Mote save[MOTES];
    memcpy(save,game.motes,sizeof save);
    memset(game.motes,0,sizeof save);
    draw(&game,pixels,"BAYX");
    memcpy(game.motes,save,sizeof save);
    assert((pixels[y-slope][x-4]&0xffffff)==0xfff7ce);
    assert((pixels[y+slope][x+4]&0xffffff)==0xffc257);
}

static void stackedBuckets(void) {
    cueShelf(920);
    int x=px(&game)+21,y=py(&game);
    for (int i=0;i<2;i++) assert(restorePiece(&game,(Piece){x,y+i*GRID,BUCKET,0,0,.light=0}));
    box(x-5,y-26,1,50,ROCK);
    box(x+5,y-26,1,50,ROCK);
    box(x-4,y-26,GRID,25,WATER);
    for (int j=y-27;j<=y+27;j++) { game.left[j]=2; game.right[j]=W-3; }
    for (int i=0;i<16;i++) {
        drive(1,0);
        // Nine drops each tick. The lower bucket starts eight ticks later.
        for (int k=0;k<2;k++) {
            int t=i-8*k;
            if (t<0 || t>=8) continue;
            static const int fill[]={9,18,27,18,9,0,9,18};
            static const int slope[]={-1,1,3,3,3,1,-2,1};
            assert(game.pieces[k].state==fill[t]);
            assert(game.pieces[k].turn==(t>=2 && t<=4));
            checkRim(k,slope[t]);
        }
        char name[32];
        snprintf(name,sizeof name,"stack-%02d",i);
        capture(name);
    }
}

static void crossingJet(void) {
    for (int hit=0;hit<=1;hit++) {
        cueShelf(920);
        int x=px(&game),y=py(&game),edge=x-17,row=y-14;
        box(edge-22,row-18,26,20,ROCK);
        box(edge-21,row-16,22,17,WATER);
        box(edge+1,row,3,1,AIR);
        box(edge+4,row,48,35,AIR);
        box(x-8,y+4,12,4,ROCK);
        // Column 25 descends through y-1, y and y+1. Mine both
        // neighbors in either case, and the intermediate cell only once.
        game.cell[y-2][x+8]=game.cell[y+2][x+8]=ROCK;
        if (hit) game.cell[y][x+8]=ROCK;
        for (int j=row-18;j<=row+20;j++) { game.left[j]=2; game.right[j]=W-3; }
        if (hit) capture("jet-before");
        drive(1,BRACE|RIGHT|FIRE);
        assert(game.jetCount==1);
        Jet j=game.jets[0];
        assert(j.x==edge && j.dx==32 && j.y+j.drop[24]==y-1 && j.y+j.drop[25]==y+1);
        Glint a=game.fx.glint;
        if (hit) {
            assert(a.life && !a.wait && a.tip.x==edge+j.dx && a.tip.y==row+j.drop[j.dx]);
            assert(game.cell[a.tip.y][a.tip.x]==WATER);
            capture("jet-cross");
            drive(1,0);
            assert(game.fx.glint.tip.y==a.tip.y+1);
            capture("jet-fall");
        } else {
            assert(a.wait && !a.life);
            capture("jet-miss");
        }
    }
}

static void rimControls(void) {
    for (int i=0;i<RIVERS;i++) {
        dive(&game,42);
        int generated=game.count;
        Point p=game.rivers[i].drain;
        game.off[RIM_DRAIN+i]=i;
        tapBuild(BUILD_KEY);
        int target;
        // A wheel or long tray can clip the pit without owning minus.
        game.tool=i ? SPLITTER : ROTOR;
        game.cursor=(Point){p.x+(i ? 21 : 0),p.y-(i ? 0 : 21)};
        assert(!canBuild(&game,&target) && target==-1);
        tapBuild(FIRE);
        assert(game.count==generated);
        game.tool=STONE;
        assert(canBuild(&game,NULL));
        for (int j=0;j<3;j++) tapBuild(i ? LEFT : DOWN);
        assert(!canBuild(&game,&target) && target==game.count+RIM_DRAIN+i);
        capture(i ? "side-minus" : "bottom-minus");
        Point cam=camera(&game);
        assert((pixels[cam.y+2*p.y-9][cam.x+2*p.x+11]&0xffffff)==0xff5390);
        tapBuild(FIRE);
        assert(game.count==generated && game.rivers[i].drain.x);
        // An older slot can already have a piece over the pit.
        assert(restorePiece(&game,(Piece){.x=game.cursor.x,.y=game.cursor.y,.kind=LAMP}));
        Point cursor=game.cursor;
        assert(saveGame(&game) && loadGame(&game));
        tapBuild(BUILD_KEY);
        game.cursor=cursor;
        assert(!canBuild(&game,&target) && target==generated);
        tapBuild(JET);
        assert(game.count==generated && game.rivers[i].drain.x && !canBuild(&game,NULL));
        tapBuild(JET);
        assert(!game.rivers[i].drain.x && canBuild(&game,NULL));
        tapBuild(FIRE);
        assert(game.count==generated+1 && game.pieces[generated].kind==STONE);
    }
    puts("PASS rim drain preview, clipped footprints, legacy overlap, removal order and replacement");
}

static void liquidCues(void) {
    rimControls();
    // The vent is directly ahead. The bucket only grazes the swing.
    dive(&game,42);
    int generated=game.count;
    Piece vent=swingPiece(&game,game.count+VOLCANO);
    assert(relocate(&game,(Point){vent.x-9,vent.y}));
    box(vent.x-3,vent.y+6,GRID,3,AIR);
    assert(restorePiece(&game,(Piece){.x=vent.x+1,.y=vent.y+7,.kind=BUCKET}));
    drive(1,BRACE|RIGHT|FIRE);
    assert(game.off[VOLCANO] && game.count==generated+1);
    drive(1,0);
    // At the same center, prefer the built lamp.
    dive(&game,42);
    assert(restorePiece(&game,(Piece){.x=vent.x,.y=vent.y,.kind=LAMP}));
    assert(relocate(&game,(Point){vent.x-9,vent.y}));
    drive(1,BRACE|RIGHT|FIRE);
    assert(!game.off[VOLCANO] && game.pieces[generated].state);
    drive(1,0);

    // The snapped gate sits one cell east of the vent. Its open frame
    // still owns the cursor and the second press from the same ledge.
    dive(&game,42);
    box(vent.x-12,vent.y+4,7,1,ROCK);
    assert(relocate(&game,(Point){vent.x-9,vent.y}));
    tapBuild(BUILD_KEY);
    tapBuild(BRACE); tapBuild(BRACE);
    assert(game.tool==GATE && game.cursor.x==vent.x+1 && abs(game.cursor.y-vent.y)<=HALF);
    tapBuild(FIRE);
    tapBuild(BUILD_KEY);
    assert(game.count==generated+1 && game.pieces[generated].kind==GATE);
    for (int open=0;open<=1;open++) {
        drive(1,BRACE|RIGHT);
        Point hit;
        assert(!game.cooldown && swingTarget(&game,&hit)==generated);
        capture(open ? "vent-gate-open" : "vent-gate-closed");
        drive(1,BRACE|RIGHT|FIRE);
        assert(game.pieces[generated].state==!open && !game.off[VOLCANO]);
        drive(SWING,0);
    }

    for (int k=WATER_HEAD;k<=VOLCANO;k++) {
        dive(&game,42);
        Piece p=swingPiece(&game,game.count+k);
        int d=k==VOLCANO ? -1 : 1,aim=d<0 ? RIGHT : LEFT;
        assert(relocate(&game,(Point){p.x+10*d,p.y}));
        drive(1,BRACE|aim);
        Point hit;
        assert(swingTarget(&game,&hit)==game.count+k);
        capture(k ? "vent-on" : "head-on");
        drive(14,BRACE|aim|FIRE);
        assert(game.off[k] && game.hit.x==p.x);
        drive(1,0);
        capture(k ? "vent-off" : "head-off");
        assert(saveGame(&game) && loadGame(&game) && game.off[k]);
        assert(relocate(&game,(Point){p.x+10*d,p.y}));
        drive(1,BRACE|aim|FIRE);
        assert(!game.off[k]);
        drive(1,0);
    }
    cueShelf(920);
    int x=px(&game)+22,y=py(&game);
    assert(restorePiece(&game,(Piece){x,y-12,SPLITTER,BOTH,0,.light=WIDE_TRAY}));
    assert(restorePiece(&game,(Piece){x-GRID,y,BUCKET,0,0,.light=0}));
    assert(restorePiece(&game,(Piece){x+GRID,y,BUCKET,0,0,.light=0}));
    for (int t=0;t<27;t++) {
        game.cell[y-14][x-1]=LAVA;
        game.cell[y-14][x+1]=OIL;
        drive(1,0);
    }
    assert(game.fx.cue[0].leftMaterial==LAVA && game.fx.cue[0].rightMaterial==OIL);
    assert(game.pieces[1].state==19 && game.pieces[2].state==19);
    capture("liquid-fill");
    drive(10,0);
    assert(game.fx.cue[1].leftMaterial==LAVA && game.fx.cue[2].rightMaterial==OIL);
    capture("liquid-pour");

    // Alternate sides of one tipped bucket, then leave just the center.
    cueShelf(920);
    x=px(&game)+22; y=py(&game);
    assert(restorePiece(&game,(Piece){x,y,BUCKET,3,1,.light=0}));
    memcpy(game.contents[0].cell,(uint8_t[]){LAVA,OIL,WATER},3);
    for (int i=0;i<3;i++) {
        int side=(int[]){-1,1,0}[i];
        box(x-HALF,y+2,GRID,1,ROCK);
        game.cell[y+2][x+side*HALF]=AIR;
        drive(1,0);
        Cue c=game.fx.cue[0];
        assert(c.leftMaterial==(i==0 ? LAVA : AIR) && c.rightMaterial==(i==1 ? OIL : AIR));
        assert(c.centerMaterial==(i==2 ? WATER : AIR));
        draw(&game,pixels,"BAYX");
        Point cam=camera(&game);
        for (int d=-1;d<=1;d++) {
            unsigned color=pixels[cam.y+2*y+12][cam.x+2*x+1+3*d]&0xffffff;
            assert((color==0xfff7ce)==(d==side));
        }
    }
}

static void visualCues(void) {
    liquidCues();
    crossingJet();
    stackedBuckets();
    puts("PASS intermediate pressure crossing, sparse near miss and stacked nine-drop rim and rebound");

    Point hit;
    buildAtHome(GATE);
    tapBuild(BUILD_KEY);
    drive(1,BRACE|LEFT);
    assert(swingTarget(&game,&hit)<0);
    capture("pick-away");
    drive(1,BRACE|RIGHT);
    assert(swingTarget(&game,&hit)==0);
    capture("pick-gate");
    drive(1,BRACE|RIGHT|FIRE);
    assert(game.pieces[0].state);
    drive(3,0);
    capture("gate-lifting");
    drive(6,0);
    capture("gate-open");
    drive(1,BRACE|RIGHT|FIRE);
    assert(!game.pieces[0].state);
    drive(4,0);
    capture("gate-locking");
    assert(saveGame(&game) && loadGame(&game));
    assert(!game.fx.cue[0].motion);
    capture("gate-shut");

    workshop(42);
    tapBuild(BUILD_KEY);
    tapBuild(RIGHT);
    for (int i=0;i<SPLITTER;i++) tapBuild(BRACE);
    capture("snap-arrive");
    drive(SNAP_TICKS,0);
    capture("snap-ready");
    tapBuild(FIRE);
    assert(game.fx.stamp && !game.tick);
    capture("snap-place");
    drive(SNAP_TICKS,0);
    tapBuild(FIRE);
    assert(!game.fx.stamp && game.count==1);
    tapBuild(LEFT);
    capture("snap-owner");
    tapBuild(JET);
    assert(!game.count);
    tapBuild(FIRE);
    assert(!game.fx.stamp && !game.count);
    capture("snap-blocked");
    tapBuild(BUILD_KEY);

    for (int wide=0;wide<=1;wide++) {
        cueShelf(1310);
        int x=px(&game)+9+wide*GRID,y=py(&game);
        assert(restorePiece(&game,(Piece){x,y,SPLITTER,0,0,.light=wide}));
        drive(1,BRACE|RIGHT);
        for (int i=0;i<3;i++) {
            assert(swingTarget(&game,&hit)==0 && game.pieces[0].state==i);
            char name[32];
            snprintf(name,sizeof name,"tray-%d-%d",wide,i);
            capture(name);
            drive(1,FIRE);
            drive(SWING,0);
        }
        assert(!game.pieces[0].state);
    }

    // A solid wall hides a nearby switch. An exposed, noninteractive
    // tile in front of it takes the blow instead.
    cueShelf(920);
    int ax=px(&game),ay=py(&game);
    assert(restorePiece(&game,(Piece){ax+14,ay+4,LAMP,0,0,.light=0}));
    box(ax+4,ay-6,1,13,ROCK);
    drive(1,BRACE|RIGHT);
    assert(swingTarget(&game,&hit)<0);
    box(ax+4,ay-6,1,13,AIR);
    assert(restorePiece(&game,(Piece){ax+8,ay-5,STONE,0,0,.light=0}));
    assert(swingTarget(&game,&hit)==1);
    drive(1,FIRE);
    assert(game.count==1 && !game.pieces[0].state);

    // Mining a plug lets the stream fall, turn around a step and stop.
    cueShelf(920);
    int sx=px(&game)+8,sy=py(&game);
    box(sx-2,sy-13,5,11,ROCK);
    box(sx,sy-12,1,9,WATER);
    box(sx-1,sy+8,2,1,ROCK);
    box(sx-1,sy+7,1,1,ROCK);
    capture("cut-sealed");
    drive(1,BRACE|RIGHT|FIRE);
    for (int i=0;i<24;i++) {
        Glint a=game.fx.glint;
        assert(a.life && game.cell[a.tip.y][a.tip.x]==WATER);
        assert(a.tip.y==sy-3+i);
        assert(a.tip.x==sx+(i>=11));
        if (i==6 || i==10 || i==14 || i==23) {
            char name[32];
            snprintf(name,sizeof name,"cut-%02d",i);
            capture(name);
        }
        drive(1,0);
    }
    drive(48,0);
    assert(!game.fx.glint.life);
    capture("cut-still");

    // The first drop released by the switch must take the fallback
    // outlet, then continue downstream. A steady feed must not rearm it.
    cueShelf(920);
    int x=px(&game)+10,y=py(&game);
    assert(restorePiece(&game,(Piece){x,y,SOURCE,1,0,.light=0}));
    assert(restorePiece(&game,(Piece){x+4,y+12,SPLITTER,0,0,.light=WIDE_TRAY}));
    game.cell[y+14][x+4-GRID]=ROCK;
    drive(1,BRACE|RIGHT|FIRE);
    for (int i=1;i<=28;i++) {
        Glint a=game.fx.glint;
        assert(a.life && a.tip.x==x+4+(i>10 ? GRID : 0));
        assert(a.tip.y==y+i+(i>10 ? 4 : 0));
        assert(game.cell[a.tip.y][a.tip.x]==WATER);
        if (i==3 || i==9 || i==11 || i==16 || i==28) {
            char name[32];
            snprintf(name,sizeof name,"front-%02d",i);
            capture(name);
        }
        drive(1,0);
    }
    // A second, dry cut can wait while the first front keeps moving.
    Glint front=game.fx.glint;
    game.cell[y][px(&game)-8]=ROCK;
    drive(1,BRACE|LEFT|FIRE);
    assert(game.fx.glint.wait && game.fx.glint.life==front.life-1);
    assert(game.fx.glint.tip.x==front.tip.x && game.fx.glint.tip.y==front.tip.y+1);
    drive(60,0);
    assert(!game.fx.glint.life && !game.fx.glint.wait);
    capture("front-done");

    cueShelf(920);
    x=px(&game)+21; y=py(&game);
    assert(restorePiece(&game,(Piece){x-4,y-15,SOURCE,0,0,.light=0}));
    assert(restorePiece(&game,(Piece){x,y,BUCKET,0,0,.light=0}));
    for (int i=0;i<70 && !game.pieces[1].turn;i++) {
        drive(1,0);
        int n=game.pieces[1].state;
        if (n==9 || n==18 || n==25) checkRim(1,n==9 ? -1 : n==18 ? 1 : -2);
        if (n==15 || n==21 || n==25 || n==27) {
            char name[32];
            snprintf(name,sizeof name,"fill-%02d",n);
            capture(name);
        }
    }
    assert(game.pieces[1].state==CAPACITY);
    box(x-HALF,y+2,GRID,1,ROCK);
    drive(5,0);
    assert(!game.fx.cue[1].motion && game.pieces[1].state==CAPACITY);
    capture("pour-blocked");
    box(x-HALF,y+2,GRID,1,AIR);
    drive(1,0);
    assert(game.pieces[1].state==18 && game.fx.cue[1].motion);
    capture("pour-start");
    drive(2,0);
    assert(!game.pieces[1].turn && !game.pieces[1].state);
    capture("pour-empty");
    drive(1,0);
    checkRim(1,-2);
    capture("pour-rebound");
    drive(14,0);
    assert(!game.fx.cue[1].motion && game.pieces[1].state);
    capture("pour-refill");

    cueShelf(1310);
    x=px(&game)+25; y=py(&game);
    box(x-13,y+8,27,6,ROCK);
    box(x-13,y,3,9,ROCK);
    box(x+11,y,3,9,ROCK);
    box(x-10,y+6,21,2,LAVA);
    box(x-10,y-4,21,1,WATER);
    // Wake the new contact area before following the cooling grains.
    for (int j=y-5;j<=y+9;j++) { game.left[j]=2; game.right[j]=W-3; }
    drive(2,0);
    capture("lava-lit");
    drive(9,0);
    assert(game.fx.hot && game.fx.crust[0].age);
    capture("lava-crust");
    drive(20,0);
    capture("lava-dim");
    drive(COOL_TICKS,0);
    assert(!game.fx.hot);
    for (int i=0;i<CRUSTS;i++) assert(!game.fx.crust[i].age);
    capture("lava-cold");

    for (int i=0;i<5;i++) {
        cueShelf(i==0 ? 59 : 920);
        x=px(&game); y=py(&game);
        int m=(int[]){ROCK,ICE,SAND,OBSIDIAN,EARTH}[i];
        box(x+5,y-6,9,10,m);
        box(x+4,y+4,12,2,ROCK);
        char name[32];
        for (int t=0;t<=12;t++) {
            if (t==0 || t==3 || t==8 || t==12) {
                snprintf(name,sizeof name,"chip-%d-%02d",i,t);
                capture(name);
            }
            drive(1,t ? 0 : BRACE|RIGHT|FIRE);
            if (!t) {
                int chips=0;
                for (int k=0;k<MOTES;k++) chips+=game.motes[k].chip && game.motes[k].kind==m;
                assert(chips);
            }
        }
    }
    puts("PASS contextual pick, gate, snap, both tray widths, actual fallback front, blocked and released bucket, cooling and mining frames");
}

int main(void) {
    setvbuf(stdout,NULL,_IOLBF,0);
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
    ship();
    tiltedBuild();
    woodGrid();
    boarding();
    surfaceCard();
    coveredHome();
    shaftRecall();
    gateOverlap();
    switchMining();
    editing();
    waterWorks();
    matchedEarth();
    levelFall();
    uplandRoutes();
    chain();
    frameRates();
    ignition();
    gasBlasts();
    sprayFire();
    evaporation();
    fireThaw();
    centerStart();
    caveLife();
    caveEdges();
    ingredients();
    survey();
    rivers();
    diversion();
    crossing();
    mouths();
    driftingDeck();
    sandDam();
    discoveries();
    openingRoute();
    finiteLake();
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
    materials();
    fan();
    projectiles();
    sprayTools();
    cavities();
    frost();
    earthDam();
    buriedHome();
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
    puts("PASS active spans match five full-width scans over 400 ticks each");
    for (int i=-1;i<=1;i++) paced(i);
    construction();
    visualCues();
    SDL_CloseGamepad(pad);
    SDL_JoystickClose(js);
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(surface);
    SDL_Quit();
    puts("PASS erosion, logs, gold, lava, steam, recovery, controller routes, menus and exit");
}
