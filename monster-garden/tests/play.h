// Fixed button sequences. No plant, projectile or power data enters a move.
static int opening(int wave,int tick){
    if(wave==0)return A;
    if(wave==1)return A|B;
    return A|(tick<16?U:tick<49?R:U);
}
static int sequence(int stage,int wave,int tick,int variant){
    if(!stage)return opening(wave,tick);
    int length=112+variant%5*4;
    int pass=tick/length,t=tick%length;
    int dir=(pass+wave+stage+variant)%2?L:R;
    int beat=(tick+31*wave+19*stage+7*variant)%(45+variant%7*2);
    int jump=beat<24?B:0;
    int phase=(pass+stage+variant)%5;
    if(phase==0&&t<12)jump=D|B;
    if(phase==1&&beat>=32&&beat<42)return A|dir|D;
    if(phase==2&&beat<26)return A|dir|U|jump;
    if(phase==3&&beat<10)return A|U|jump;
    if(phase==4&&beat>=32&&beat<43)return A|D;
    return A|dir|jump;
}
static int controlsForFrame(const Game *g,int variant){
    if(g->mode==REST){
        if(!g->ready)return 0;
        return g->menu==g->stage%2?A:R;
    }
    if(g->mode==DOWN)return g->prev?0:A;
    if(g->mode!=PLAY||g->cleared||(!g->tick&&(g->prev&A)))return 0;
    return sequence(g->stage,g->wave,g->tick,variant);
}
// One recorded rhythm per plot for a continuous gold-flower run.
static const int goldRun[STAGES]={
     0,16,10,14,16,15, 5, 4,
    18, 6,17,21,23,17, 8,36,
    22, 3,22,12,22,20,19,22,
     3, 6,11,19, 2,15,10, 1,
    21,22,16,11,22,10, 2, 7,
    17,12,15, 9,21,17, 0,21,
     7,17,15, 9,22,19,22, 0,
     1,36,15, 1,16,17, 0,21,
};
