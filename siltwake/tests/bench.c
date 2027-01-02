// Separate processes keep peak RSS independent of SDL, test fixtures and other runs.
#include "game.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <time.h>
#include "volume.h"

static Game game;
static uint32_t pixels[240][320];

static int order(const void *a,const void *b) {
    double x=*(const double*)a,y=*(const double*)b;
    return (x>y)-(x<y);
}

static double cpu(void) {
    struct rusage r;
    assert(!getrusage(RUSAGE_SELF,&r));
    return 1000.*(r.ru_utime.tv_sec+r.ru_stime.tv_sec)+(r.ru_utime.tv_usec+r.ru_stime.tv_usec)/1000.;
}

static int count(int material) {
    int total=0;
    for (int y=0;y<H;y++) for (int x=0;x<W;x++) total+=game.cell[y][x]==material;
    return total;
}

static int balance(void) {
    return heldLiquid(&game)+count(WATER)+count(ICE)-(int)game.released-game.riverDelta
        -count(LAVA)-count(ORE)-count(SAND)-(int)game.minedSand-game.sprayDelta;
}

int main(int argc,char **argv) {
    enum { N=1200, P95=N*95/100-1 };
    static double sim[N],draws[N],frames[N];
    unsigned state=1;
    double used=0;
    assert(argc==2);
    int scenario=atoi(argv[1]);
    assert(scenario>=0 && scenario<=19);
    const char *label[]={"route","flood","turbulence","quiet","breach","thaw","chain","gas stress","river","wet shelves",
                         "upland","2304 rotors","576 working stacks","four active feeds",
                         "launch","2304 joined planks","2304 loose planks","2304 blocked planks","2304 tilted planks",
                         "2304 submerged, blocked turn and retry"};
    const int ticks[]={400,400,8,400,N,40,120,40,N,N,N,N,N,N,N,400,400,400,400,40};
    int active=0;
    dive(&game,42);
    draw(&game,pixels,"BAYX");
    for (int k=0;k<N;) {
        dive(&game,42);
        if (scenario<14) assert(relocate(&game,(Point){game.home.x+17,game.home.y}));
        if (scenario==11 || scenario==12) {
            // Replace the generated works, including solid gate and tray cells.
            for (int y=0;y<H;y++) for (int x=0;x<W;x++)
                if (game.cell[y][x]==BUILT) game.cell[y][x]=ROCK;
            game.count=0;
        }
        // Keep synthetic full-grid turbulence separate from playable routes.
        if (scenario==2) {
            game.count=0; // Replacing every cell removes the works too.
            for (int y=2;y<H-2;y++) for (int x=2;x<W-2;x++) {
                if (abs(x-px(&game))<=2 && abs(y-py(&game))<=3) continue;
                state=state*1664525u+1013904223u;
                game.cell[y][x]=(int[]){SAND,WATER,WATER,AIR}[state>>30];
            }
        }
        // Start the breach and chain in the upper gallery before the first
        // scan. Nearby splashes consume random draws during that scan.
        if (scenario==4 || scenario==6) assert(relocate(&game,(Point){102,60}));
        // Measure the live encounters separately from generation and the first scan.
        if (scenario>=3) step(&game,0,0);
        if (scenario>=15) {
            // Exercise the full world budget, including the former sleep zone.
            int pitch=scenario==15 ? GRID : GRID+3;
            memset(&game,0,sizeof game);
            game.material=WATER;
            memset(game.off,1,sizeof game.off);
            memset(game.cell,RIM,sizeof game.cell);
            for (int y=0;y<H;y++) game.left[y]=W;
            for (int y=2;y<H-2;y++) memset(&game.cell[y][2],AIR,W-4);
            for (int i=0;i<PIECES;i++) {
                int x=50+i%72*pitch,y=50+i/72*pitch;
                Piece p={.x=x,.y=y,.kind=WOOD};
                if (scenario>=18) {
                    int angle=scenario==19 ? MAX_PITCH : 7;
                    int u=(i%72-36)*GRID,v=(i/72-16)*GRID;
                    Point q=rotateCell(u,v,angle);
                    p=(Piece){.x=q.x+720,.y=q.y+365,.kind=WOOD,.motion={.u=u,.v=v,.pitch=angle}};
                }
                assert(restorePiece(&game,p));
                if (scenario==17) game.cell[y+HALF+1][x]=ROCK;
            }
            if (scenario==19) {
                // Saturate the faces. A long swing cannot vent its inner
                // drops, but straight ascent can use the trailing face.
                for (int y=2;y<800;y++) for (int x=300;x<1200;x++)
                    if (game.cell[y][x]==AIR) game.cell[y][x]=WATER;
            }
            assert(relocate(&game,(Point){scenario==19 ? 200 : 410,42}));
        } else if (scenario==13) {
            int feeds=0;
            for (int j=0;j<game.count;j++) {
                Piece *p=&game.pieces[j];
                if ((p->kind==SOURCE || p->kind==LAVA_SOURCE) && p->state) {
                    p->state=0;
                    feeds++;
                }
                if (p->kind==SPLITTER && p->state==TO_LEFT) p->state=TO_RIGHT;
            }
            assert(feeds==4);
        } else if (scenario==10) {
            assert(relocate(&game,(Point){game.home.x+17,60}));
        } else if (scenario==11) {
            for (int i=0;i<PIECES;i++) {
                int x=16+i%72*ROTOR_SIZE,y=16+i/72*ROTOR_SIZE;
                assert(restorePiece(&game,(Piece){x,y,ROTOR,0,0,.light=0}));
            }
        } else if (scenario==12) {
            // Three-square stacks with a bucket under the left port. Keep the diver and natural sources outside.
            for (int i=0;i<PIECES/4;i++) {
                int x=100+i%48*3*GRID,y=160+i/48*44;
                game.mode=BUILD;
                for (int k=0;k<4;k++) {
                    game.cursor=(Point){k<2 ? x : x-GRID,y+k*GRID};
                    game.tool=(int[]){SOURCE,SPLITTER,BUCKET,DRAIN}[k];
                    step(&game,FIRE,FIRE);
                }
            }
            game.mode=PLAY;
            assert(game.count==PIECES);
        } else if (scenario==9) {
            // Stacked shallow pools compete for every site in the scan window.
            for (int dy=-48;dy<=48;dy++) for (int dx=-50;dx<=50;dx++) {
                if (abs(dy)<5) continue;
                int row=(dy+48)%4;
                game.cell[py(&game)+dy][px(&game)+dx]=row==3 ? ROCK : row==2 && !(dx%5) ? WATER : AIR;
            }
        } else if (scenario==8) {
            for (int i=0;i<3500;i++) step(&game,0,0);
            Point p=game.rivers[1].drain;
            assert(relocate(&game,(Point){p.x+25,p.y-4}));
        } else if (scenario==6) {
            for (int i=0;i<50;i++) step(&game,RIGHT,0);
        } else if (scenario==7) {
            // Dense simultaneous contacts, one grid of pockets per viewport.
            for (int j=0;j<8;j++) for (int i=0;i<10;i++) {
                int x=150+i*18,y=200+j*18;
                for (int b=y-9;b<y+9;b++) for (int a=x-9;a<x+9;a++)
                    game.cell[b][a]=abs(a-x)<5 && abs(b-y)<5 ? GAS : ROCK;
                game.cell[y][x]=LAVA;
                game.left[y]=140; game.right[y]=321;
            }
            assert(relocate(&game,(Point){150,200}));
        } else if (scenario==4) {
            Point log=game.logs[1];
            assert(relocate(&game,(Point){log.x-10,log.y-3}));
        } else if (scenario==5) {
            int x=2*DX;
            while (x<3*DX && game.cell[35][x]!=ICE) x++;
            assert(x<3*DX && relocate(&game,(Point){x+11,66}));
            selectMaterial(&game,UP|RIGHT);
        }
        int startY=game.pieces[0].y;
        int initial=balance(),gas=scenario==7 ? count(GAS) : 0;
        unsigned drained=game.rivers[1].drained;
        double startCPU=cpu();
        for (int i=0;i<ticks[scenario];i++,k++) {
            int t=k%400;
            int keys;
            if (scenario==0) keys=FIRE|(t<100 ? LEFT : t<170 ? DOWN : RIGHT);
            else if (scenario<=2) keys=FIRE|(t<160 ? RIGHT|JET : DOWN);
            else if (scenario==3) keys=0;
            else if (scenario==4) keys=i ? 0 : LEFT|FIRE|BRACE;
            else if (scenario==5) keys=BRACE|UP|SHOOT;
            else keys=(scenario==6 || scenario==14) && !i ? FIRE : 0;
            if (scenario==19) game.tick|=1; // Sample only ticks with a turn attempt.
            uint64_t start=clock_gettime_nsec_np(CLOCK_MONOTONIC_RAW);
            step(&game,keys,0);
            uint64_t mid=clock_gettime_nsec_np(CLOCK_MONOTONIC_RAW);
            draw(&game,pixels,"BAYX");
            uint64_t end=clock_gettime_nsec_np(CLOCK_MONOTONIC_RAW);
            sim[k]=(mid-start)/1e6;
            draws[k]=(end-mid)/1e6;
            frames[k]=(end-start)/1e6;
            if (scenario==4 ? game.jetCount : game.vents[0].life) active++;
            assert(clear(&game,px(&game),py(&game)));
        }
        used+=cpu()-startCPU;
        assert(balance()==initial);
        if (scenario==14) assert(px(&game)<game.pieces[42].x-100 && py(&game)>120 && !game.wet && game.grounded);
        if (scenario>=15) {
            int dy=scenario==17 ? 0 : scenario==19 ? -1 : 1;
            assert(game.pieces[0].y==startY+dy*ticks[scenario]);
            if (scenario==19) assert(game.pieces[0].motion.pitch==MAX_PITCH);
            assert(count(BUILT)==PIECES*GRID*GRID);
        }
        if (scenario==13) assert(count(OBSIDIAN)>300 && active);
        if (scenario==9) for (int j=0;j<VINES;j++) assert(game.vines[j].x);
        if (scenario==8) assert(game.rivers[1].drained-drained==N);
        if (scenario==6) assert(count(RUBBLE)==30);
        if (scenario==7) assert(gas-count(GAS)==80*80);
    }
    if (scenario==4 || scenario==5) {
        printf("%d frames with %s, ",active,scenario==4 ? "jets" : "steam");
        assert(active>N/2);
    }
    qsort(sim,N,sizeof *sim,order);
    qsort(draws,N,sizeof *draws,order);
    qsort(frames,N,sizeof *frames,order);
    struct rusage r;
    assert(!getrusage(RUSAGE_SELF,&r));
    printf("%dx%d Game %zu bytes, %s %d ticks, CPU %.4f ms/tick, peak RSS %ld bytes, "
           "simulation/draw p95 %.4f/%.4f ms, frame median/p95/max %.4f/%.4f/%.4f ms\n",
           W,H,sizeof game,label[scenario],N,used/N,r.ru_maxrss,sim[P95],draws[P95],frames[N/2],frames[P95],frames[N-1]);
}
