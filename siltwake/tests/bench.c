// Separate processes keep peak RSS independent of SDL, test fixtures and other runs.
#include "game.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <time.h>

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

int main(int argc,char **argv) {
    enum { N=1200, P95=N*95/100-1 };
    static double sim[N],draws[N],frames[N];
    unsigned state=1;
    double used=0;
    assert(argc==2);
    int scenario=atoi(argv[1]);
    assert(scenario>=0 && scenario<=2);
    const char *label=scenario==0 ? "route" : scenario==1 ? "flood" : "turbulence";
    dive(&game);
    draw(&game,pixels,"BAYX",-1);
    for (int k=0;k<N;) {
        dive(&game);
        // Keep synthetic full-grid turbulence separate from playable routes.
        if (scenario==2) {
            game.engines=7; // Isolate the synthetic material load from springs.
            for (int y=2;y<H-2;y++) for (int x=2;x<W-2;x++) {
                if (abs(x-px(&game))<=2 && abs(y-py(&game))<=3) continue;
                state=state*1664525u+1013904223u;
                game.cell[y][x]=(int[]){SAND,WATER,WATER,AIR}[state>>30];
            }
        }
        int water=(count(WATER)-count(LAVA)),sand=count(SAND);
        double startCPU=cpu();
        for (int i=0;i<(scenario==2 ? 8 : 400);i++,k++) {
            int t=k%400;
            int keys=scenario ? (t<160 ? RIGHT|JET : DOWN) : (t<100 ? LEFT : t<170 ? DOWN : RIGHT);
            uint64_t start=clock_gettime_nsec_np(CLOCK_MONOTONIC_RAW);
            step(&game,keys|FIRE,0);
            uint64_t mid=clock_gettime_nsec_np(CLOCK_MONOTONIC_RAW);
            draw(&game,pixels,"BAYX",-1);
            uint64_t end=clock_gettime_nsec_np(CLOCK_MONOTONIC_RAW);
            sim[k]=(mid-start)/1e6;
            draws[k]=(end-mid)/1e6;
            frames[k]=(end-start)/1e6;
            assert(clear(&game,px(&game),py(&game)));
        }
        used+=cpu()-startCPU;
        assert((count(WATER)-count(LAVA))==water && count(SAND)<=sand);
    }
    qsort(sim,N,sizeof *sim,order);
    qsort(draws,N,sizeof *draws,order);
    qsort(frames,N,sizeof *frames,order);
    struct rusage r;
    assert(!getrusage(RUSAGE_SELF,&r));
    printf("%dx%d Game %zu bytes, %s %d ticks, CPU %.4f ms/tick, peak RSS %ld bytes, "
           "simulation/draw p95 %.4f/%.4f ms, frame median/p95/max %.4f/%.4f/%.4f ms\n",
           W,H,sizeof game,label,N,used/N,r.ru_maxrss,sim[P95],draws[P95],frames[N/2],frames[P95],frames[N-1]);
}
