// Use the packaged SDL2 adapter and actual controller events, without a display.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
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
    input();
    if (game.mode!=EXIT) step(&game,held(),pressed);
    pressed=0;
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
    draw(&game,pixels,"BAYX");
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
    drive(39,RIGHT|FIRE);
    drive(21,RIGHT|FIRE|JET);
    drive(29,RIGHT);
    assert(game.found==1);
    drive(15,RIGHT|FIRE);
    drive(18,RIGHT|FIRE|JET);
    drive(42,RIGHT|FIRE);
    capture("flood");
    drive(40,RIGHT|FIRE);
    drive(12,RIGHT|JET);
    assert(game.found==3 && swam>10);
    drive(210,LEFT|FIRE);
    drive(37,DOWN|FIRE);
    assert(game.found==7 && game.mode==PLAY);
    drive(184,RIGHT|FIRE);
    for (int i=0;i<24 && game.mode==PLAY;i++) drive(1,RIGHT|JET);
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
    assert(game.mode==PLAY && !game.jet && py(&game)==32);
    drive(1,FIRE|JET);
    assert(game.cooldown && !game.jet);
    drive(1,0); drive(1,JET);
    assert(game.jet);
    drive(1,0);
}

static void controls(void) {
    dive(&game);
    assert(!SDL_JoystickSetVirtualAxis(js,0,8500));
    SDL_JoystickUpdate(); tick();
    assert(!held());
    drive(1,BRACE|UP|RIGHT);
    assert(game.dx==1 && game.dy==-1 && game.x==17*SCALE);
    drive(1,DOWN|START);
    assert(game.mode==PAUSED);
    unsigned frozen=game.tick;
    drive(5,DOWN|RIGHT);
    assert(!game.choice && game.tick==frozen);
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
    capture("gameplay");
    int sand=count(SAND), level=sandHeight();
    drive(45,0);
    assert(sandHeight()>level);
    assert(count(SAND)==sand && count(WATER)==water);
    drive(50,RIGHT|FIRE);
    assert(px(&game)>35 && py(&game)>40);
    // A different opening can recover the lower core first.
    dive(&game);
    drive(60,0);
    drive(60,DOWN|FIRE);
    drive(20,RIGHT|FIRE);
    assert(game.found==4);
    // A flat seam with no alternative route. Drill a vertical shaft, then
    // climb back out with repeated boosts, even without ground contact.
    dive(&game);
    for (int y=2;y<H-2;y++) memset(&game.cell[y][2],y>=36 ? ROCK : AIR,W-4);
    drive(130,DOWN|FIRE);
    assert(py(&game)==H-6);
    drive(180,UP|JET);
    assert(py(&game)<20);

    // Pool in a closed test tank. A single shot breaks its floor.
    dive(&game);
    for (int y=2;y<H-2;y++) {
        memset(&game.cell[y][2],y==40 ? ROCK : AIR,W-4);
        if (y>=30 && y<40) memset(&game.cell[y][2],WATER,W-4);
        if (y>=12 && y<22) memset(&game.cell[y][55],SAND,32);
    }
    water=count(WATER); sand=count(SAND);
    drive(1,DOWN|FIRE);
    drive(200,0);
    assert(water==count(WATER) && sand==count(SAND));
    assert(game.cell[39][60]==SAND && game.cell[H-3][17]==WATER);
    assert(game.cell[34][17]==AIR);
    drive(1,DOWN|FIRE);
    capture("pool");
    dive(&game);
    for (int y=2;y<H-2;y++) memset(&game.cell[y][2],WATER,W-4);
    drive(30,0);
    assert(py(&game)<22);
    drive(50,DOWN);
    assert(py(&game)>32);
    // Enclose the suit with moving sand. Firing and jetting must free it.
    for (int j=2;j<H-2;j++) for (int i=2;i<W-2;i++)
        if (abs(px(&game)-i)>2 || abs(py(&game)-j)>3) game.cell[j][i]=SAND;
    drive(130,UP|FIRE|JET);
    assert(py(&game)<12);
}

static int order(const void *a,const void *b) {
    double x=*(const double*)a,y=*(const double*)b;
    return (x>y)-(x<y);
}

static void stress(void) {
    enum { N=1200 };
    double times[N];
    unsigned state=1;
    for (int k=0;k<N;k++) {
        // Refresh turbulent material every eight ticks instead of benchmarking
        // a lake which spends most of its time fully settled.
        if (!(k%8)) {
            dive(&game);
            for (int y=2;y<H-2;y++) for (int x=2;x<W-2;x++) {
                if (abs(x-px(&game))<=2 && abs(y-py(&game))<=3) continue;
                state=state*1664525u+1013904223u;
                game.cell[y][x]=(int[]){SAND,WATER,WATER,AIR}[state>>30];
            }
        }
        int water=count(WATER),sand=count(SAND);
        uint64_t start=clock_gettime_nsec_np(CLOCK_MONOTONIC_RAW);
        step(&game,FIRE|JET|RIGHT,0);
        draw(&game,pixels,"BAYX");
        times[k]=(clock_gettime_nsec_np(CLOCK_MONOTONIC_RAW)-start)/1e6;
        assert(count(WATER)==water && count(SAND)<=sand);
        assert(clear(&game,px(&game),py(&game)));
    }
    qsort(times,N,sizeof *times,order);
    printf("%d active simulation + draw ticks, median %.3f ms, p95 %.3f ms, max %.3f ms\n",
           N,times[N/2],times[N*95/100],times[N-1]);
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
    assert(game.mode==PAUSED);
    physics();
    for (stick=0;stick<=1;stick++) {
        route();
        heldActions();
        controls();
    }
    stress();
    SDL_CloseGamepad(pad);
    SDL_JoystickClose(js);
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(surface);
    SDL_Quit();
    puts("PASS terrain, flood, recovery, controller routes, menus, replay and exit");
}
