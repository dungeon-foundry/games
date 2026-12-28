// Use the packaged SDL2 adapter and actual controller events, without a display.
#include <assert.h>
#include <stdio.h>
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

static void route(void) {
    dive(&game);
    int water=count(WATER);
    swam=0;
    drive(100,LEFT|FIRE);
    drive(70,DOWN|FIRE);
    assert(game.found==1);
    drive(219,RIGHT|FIRE);
    drive(406,DOWN|FIRE);
    assert(game.found==5);
    drive(1240,RIGHT|FIRE|JET);
    drive(880,DOWN|FIRE);
    assert(game.found==7 && swam>10 && game.mode==PLAY);
    drive(22,RIGHT|FIRE);
    for (int i=0;i<350 && game.mode==PLAY;i++) drive(1,DOWN|FIRE);
    printf("%s victory tick %u, %d wet ticks\n",stick ? "Stick" : "D-pad",game.tick,swam);
    assert(game.mode==WON && game.winDelay==35 && count(WATER)==water);
    if (!stick) {
        // Start (also the web Exit button) works on the very first victory tick.
        drive(1,START);
        assert(game.mode==EXIT);
        drive(1,0);
        return;
    }
    drive(40,FIRE);
    assert(game.mode==WON);
    capture("won");
    drive(1,0); drive(1,FIRE);
    assert(game.mode==PLAY && !game.found && game.tick==0);
    drive(45,FIRE);
    assert(!game.cooldown && !game.jet);
    drive(1,0); drive(1,FIRE);
    assert(game.cooldown);
    drive(1,0);
}

static void chord(void) {
    drive(1,0);
    assert(!SDL_JoystickSetVirtualButton(js,11,1));
    SDL_JoystickUpdate();
    drive(1,START);
    assert(game.mode==EXIT);
    assert(!SDL_JoystickSetVirtualButton(js,11,0));
    drive(1,0);
}

static void heldActions(void) {
    dive(&game);
    drive(1,START);
    drive(45,FIRE); // Resume with A, then keep holding.
    assert(game.mode==PLAY && !game.cooldown);
    drive(1,FIRE|JET);
    assert(!game.cooldown && game.jet);
    drive(0,JET); // Release and press again within the same tick.
    drive(1,FIRE|JET);
    assert(game.cooldown);

    // Keep both actions held across pause, Start resume and both cooldowns.
    drive(1,START|FIRE|JET);
    assert(game.mode==PAUSED);
    drive(1,FIRE|JET);
    drive(1,START|FIRE|JET);
    drive(60,FIRE|JET);
    assert(game.mode==PLAY && !game.cooldown && !game.jet);
    drive(1,JET); drive(1,FIRE|JET);
    assert(game.cooldown && !game.jet);
    drive(1,FIRE); drive(1,FIRE|JET);
    assert(game.jet);

    dive(&game);
    drive(1,START);
    drive(45,JET); // B backs out of Pause without boosting.
    assert(game.mode==PLAY && !game.jet && py(&game)==60);
    drive(1,FIRE|JET);
    assert(game.cooldown && !game.jet);
    drive(1,0); drive(1,JET);
    assert(game.jet);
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
    capture("pause");
    drive(8,FIRE);
    assert(game.mode==RETRY && game.tick==frozen);
    drive(1,JET); drive(1,0);
    assert(game.mode==PAUSED && !game.choice);
    drive(1,DOWN); drive(1,FIRE); drive(1,0); drive(1,FIRE);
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
    drive(1,START); drive(1,0); drive(1,DOWN); drive(1,FIRE);
    assert(game.mode==RETRY);
    chord();
}

static int sandHeight(void) {
    int sum=0;
    for (int y=0;y<H;y++) for (int x=0;x<W;x++)
        if (game.cell[y][x]==SAND) sum+=y;
    return sum;
}

static void physics(void) {
    dive(&game);
    int initial=count(ROCK), water=count(WATER);
    drive(8,FIRE);
    assert(initial-count(ROCK)>70);

    int sand=count(SAND), level=sandHeight();
    drive(45,0);
    assert(sandHeight()>level);
    assert(count(SAND)==sand && count(WATER)==water);
    drive(50,RIGHT|FIRE);
    assert(px(&game)>120 && py(&game)>75);
    // Drain the first lake, leave its floor offscreen, then revisit the cut.
    dive(&game);
    assert(game.cell[81][194]==ROCK);
    drive(160,RIGHT|FIRE|JET);
    drive(220,DOWN|FIRE);
    assert(py(&game)>138 && game.cell[81][194]!=ROCK);
    drive(180,0);
    drive(230,UP|JET);
    assert(py(&game)<90 && game.cell[81][194]!=ROCK && count(WATER)==water);
    // Water and sand far beyond the viewport continue to fall and exchange.
    dive(&game);
    for (int y=H-62;y<H-2;y++) {
        memset(&game.cell[y][W-40],ROCK,32);
        memset(&game.cell[y][W-39],y<H-57 ? SAND : y<H-37 ? WATER : AIR,30);
    }
    sand=count(SAND); water=count(WATER);
    drive(100,0);
    assert(game.cell[H-3][W-25]==SAND && game.cell[H-12][W-25]==WATER);
    assert(count(SAND)==sand && count(WATER)==water);
    // A flat seam with no alternative route. Drill a vertical shaft, then
    // climb back out with repeated boosts, even without ground contact.
    dive(&game);
    for (int y=2;y<H-2;y++) memset(&game.cell[y][2],y>=64 ? ROCK : AIR,W-4);
    drive(2*H,DOWN|FIRE);
    assert(py(&game)==H-6);
    drive(2*H,UP|JET);
    assert(py(&game)<20);

    // Pool in a closed test tank. A single shot breaks its floor.
    dive(&game);
    for (int y=2;y<H-2;y++) {
        memset(&game.cell[y][2],y==68 ? ROCK : AIR,W-4);
        if (y>=58 && y<68) memset(&game.cell[y][2],WATER,W-4);
        if (y>=12 && y<22) memset(&game.cell[y][55],SAND,32);
    }
    water=count(WATER); sand=count(SAND);
    drive(1,DOWN|FIRE);
    drive(2*H,0);
    assert(water==count(WATER) && sand==count(SAND));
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
    // Enclose the suit with moving sand. Firing and jetting must free it.
    for (int j=2;j<H-2;j++) for (int i=2;i<W-2;i++)
        if (abs(px(&game)-i)>2 || abs(py(&game)-j)>3) game.cell[j][i]=SAND;
    drive(180,UP|FIRE|JET);
    assert(py(&game)<12);
}

// Walk across the untouched dock from either side. Only a lit bell wins.
static void dock(void) {
    for (int dir=-1;dir<=1;dir+=2) for (int lit=0;lit<=1;lit++) {
        dive(&game);
        game.x=(bell.x-dir*18)*SCALE;
        game.y=598*SCALE;
        game.found=lit ? 7 : 6;
        for (int i=0;i<60 && game.mode==PLAY;i++) drive(1,dir>0 ? RIGHT : LEFT);
        assert(game.grounded && py(&game)==598);
        assert(lit ? game.mode==WON : game.mode==PLAY && (px(&game)-bell.x)*dir>0);
        drive(1,0);
    }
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
        // Before the next shot, the grain has rolled off and landed on the shelf.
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
    if (scenario==1) assert(px(&game)==194 && py(&game)>145 && game.wet);
    if (!scenario) assert(game.found==1);
    if (scenario<0) capture("gameplay");
    else printf("%s paced software loop: %d intervals, %.3f s, %.2f FPS, last HUD sample %d\n",
                scenario ? "flood" : "route",n-1,elapsed/1e9,(n-1)*1e9/elapsed,meter.fps);
    drive(1,0);
}

int main(void) {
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
    timing();
    edges();
    // A tap within a single frame must still fire. Losing focus pauses.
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
        route();
        heldActions();
        controls();
    }
    stick=0;
    dock();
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
