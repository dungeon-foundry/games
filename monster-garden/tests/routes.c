#include "../src/game.h"
#include "play.h"
#include <assert.h>

// Cold-start every wave, including the rescues. Only a retry changes the rhythm.
static int playWave(int stage,int wave,int seed,int old){
    Game g={0};
    resume(&g,(Progress){.stage=stage,.wave=wave,.unlocked=stage,.seed=seed,.old=old});
    int retries=0;
    while(!g.cleared){
        int playing=g.mode==PLAY;
        int key=controlsForFrame(&g,2+retries);
        // From the Crown checkpoint, jump across each tier and shoot level.
        // On the last plot add an upward diagonal on the middle of each run.
        if(stage%8==7&&wave==waveCount(stage)-1&&!retries){
            int t=g.tick%104;
            key=A|(g.tick/104%2?L:R)|(t%46<24?B:0);
            if(stage==STAGES-1&&t>20&&t<55)key|=U;
        }
        step(&g,key);
        if(playing&&g.mode==DOWN)retries++;
        if(retries>12||g.tick>5700){
            fprintf(stderr,"stalled plot %d wave %d with %d+%d, tick %d tries %d\n",
                    stage+1,wave+1,seed,old,g.tick,retries+1);
            abort();
        }
    }
    assert(!g.relax&&!g.flies&&!living(&g));
    return retries;
}
static void openingPlot(void){
    Game g;begin(&g);
    int frames=0;
    while(g.mode==PLAY){
        step(&g,controlsForFrame(&g,0));
        frames++;
        if(frames==1)assert(g.kills==1&&g.shots==1);
        if(g.wave==1&&g.cleared==1)assert(g.combo==2&&g.jumps==1&&g.goal==1);
        assert(frames<3600);
    }
    assert(g.mode==REST&&g.kills==5&&medal(&g,0));
    printf("PASS first tick, jumping double, overhead pair, two cards at %.2fs incl transitions\n",frames/60.);
}
int main(void){
    openingPlot();
    int waves=0,bosses=0,retries=0,worst=0;
    for(int s=0;s<STAGES;s++){
        for(int w=0;w<waveCount(s);w++){
            int tries=playWave(s,w,0,0);
            waves++;retries+=tries;
            if(tries>worst)worst=tries;
        }
        if(s%8!=7)continue;
        for(int seed=1;seed<=ECHO;seed++)for(int old=0;old<seed;old++){
            int tries=playWave(s,waveCount(s)-1,seed,old);
            bosses++;retries+=tries;
            if(tries>worst)worst=tries;
        }
    }
    assert(waves==366&&bosses==288);
    printf("PASS %d waves without powers, 8 bosses x (8 single powers + 28 pairs), %d total retries, worst %d\n",waves,retries,worst);
    Game g;begin(&g);
    int bugs=0,frames=0;
    while(g.mode!=FINISH){
        int flies=g.flies;
        step(&g,controlsForFrame(&g,goldRun[g.stage]));
        bugs+=__builtin_popcount(flies&~g.flies);
        assert(g.mode!=DOWN&&frames<400000);frames++;
    }
    assert(bugs==301);
    for(int i=0;i<STAGES;i++)assert(medal(&g,i));
    printf("PASS all 64 medals and %d rescues, no retries in %d ticks\n",bugs,frames);
}
