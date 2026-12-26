// Take each branch first in a separate fresh campaign, at the lowest
// possible pick level. Restart each final dig once and revisit a branch
// after hatching. All navigation, including restarts, uses button events.
#define main route_main
#include "play.c"
#undef main
int main(int argc,char **argv){
    int order=argc>1?atoi(argv[1]):0;
    check(SDL_getenv("POCKET_SAVE_DIR")!=NULL,"isolated");
    fast=all=1;check(boot()&&!serial,"fresh game");
    check(!strcmp(SDL_GetCurrentVideoDriver(),"dummy")&&!strcmp(SDL_GetCurrentAudioDriver(),"dummy"),"offscreen");
    check(!available(1)&&!available(49),"locks on fresh game");
    clearSite(0);lift();
    for(int row=0;row<4;row++){
        check(rank()==row&&!available(1+12*(row+1)),"no skipped tier");
        for(int i=0;i<2;i++){
            int b=3*row+1+(order+i)%3;
            controller=(row+i)%2;
            for(int j=0;j<5;j++){
                int n=siteAt(b,j);
                check(available(n),"branch selection");
                if(j<4)check(!available(siteAt(b,j+1)),"lock before previous gem");
                visit(n);
                if(j==3){
                    tap(START);for(int k=0;k<3;k++)tap(DOWN);tap(PICK);tap(PICK);
                    check(mode==FIELD,"dig restart");
                }
                clearSite(n);check(g.loot==7,"all finds");lift();
            }
            check(rank()==row+i,"two branch rule");
        }
    }
    check(save.hatched&&save.bird&&available(49),"egg");
    visit(49);clearSite(49);lift();visit(1+4*order);check(g.loot==7,"revisit");
    tap(START);for(int i=0;i<4;i++)tap(DOWN);tap(PICK);
    check(mode==FIELD&&!save.bird,"miner restored");
    tap(START);tap(UP);tap(PICK);
    check(!running&&!writeError,"exit");
    printf("PASS branch order %d, 42 full digs, tier locks, 8 restarts, two-branch hatch, flyer and return as miner, %d steps\n",order,stepCount);
    finish();return 0;
}
