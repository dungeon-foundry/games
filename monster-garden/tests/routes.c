#include "../src/game.h"
#include "play.h"
#include <assert.h>

static void bossMatrix(void){
    int deaths=0;
    for(int s=7;s<STAGES;s+=8)for(int seed=1;seed<=ECHO;seed++)for(int old=0;old<seed;old++){
        Game g={0};
        resume(&g,(Progress){.stage=s,.wave=waveCount(s)-1,.seed=seed,.old=old,.unlocked=s});
        assert(g.veg[0].type==GIANTVEG+s/8);
        int tries=0;
        while(!g.cleared){
            int wasPlaying=g.mode==PLAY;
            step(&g,bot(&g,tries,BANK));
            if(wasPlaying&&g.mode==DOWN)tries++;
            assert(tries<6&&g.tick<3600);
        }
        deaths+=tries;
    }
    printf("PASS 8 bosses x (8 single powers + 28 pairs), %d retries\n",deaths);
}
int main(void){
    bossMatrix();
    const char *names[]={"still","dodge","low","stationary-bank","rescue-only","banks","play"};
    for(int strategy=STILL;strategy<=PLAYTHROUGH;strategy++){
        Game g;begin(&g);
        int held=0,input=0,wins=0,downs=0,medals=0,dam=0,failed=0,bosses=0,seeds=0,all=0,bugs=0;
        for(int t=0;t<500000&&g.mode!=FINISH;t++){
            int live=g.mode==PLAY&&!g.cleared,before=g.damage;
            if(live)seeds|=1<<g.save.seed;
            int flies=g.flies,key=bot(&g,downs,strategy);
            if(live&&(strategy==STAND_BANK||(strategy==RESCUE_ONLY&&living(&g))))
                assert(!(key&B)&&(!(key&(L|R))||(key&A)));
            step(&g,key);
            if(!live)continue;
            bugs+=__builtin_popcount(flies&~g.flies);
            all++;
            if(g.prev)input++;
            dam+=g.damage-before;
            if(g.cleared){
                wins+=g.tick;held+=input;input=0;
                bosses+=g.veg[0].type>=GIANTVEG;
                failed=0;
            }
            if(g.mode==DOWN){input=0;downs++;failed++;}
            if(strategy==STAND_BANK&&g.flies&&!living(&g))break;
            if(failed>=3||g.tick>3600)break;
        }
        if(strategy>=BANK)assert(g.mode==FINISH&&bosses==8&&seeds==511);
        for(int i=0;i<STAGES;i++)medals+=medal(&g,i);
        printf("%s %d-%d finish %d input %.2fs clears %.2fs total %.2fs deaths %d medals %d damage %d bosses %d bugs %d seeds %x\n",
            names[strategy],g.stage+1,g.wave+1,g.mode==FINISH,held/60.,wins/60.,all/60.,downs,medals,dam,bosses,bugs,seeds);
    }
}
