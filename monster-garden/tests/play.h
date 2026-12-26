// Inputs only. Each strategy sees the same sequence of seed choices.
enum {STILL, DODGE, LOW, STAND_BANK, RESCUE_ONLY, BANK, PLAYTHROUGH};
static int navigate(Game *g,int retries){
    int dir=((g->tick/108+g->stage+g->wave+retries)%2)?L:R;
    if(g->x<26)dir=R;
    if(g->x>293)dir=L;
    int jump=(g->tick+g->wave*21+retries*43)%96<32;
    if(g->ground){
        if(weather(g)==1&&abs(hazardX(g)-(int)g->x)<45)jump=1;
        for(int i=0;i<64;i++){
            Speck a=g->danger[i];
            if(a.life&&fabsf(a.x-g->x)<39&&fabsf(a.y-g->y+10)<15)jump=1;
        }
    }
    return dir|(jump?B:0);
}
// Chase the closest light. For high jumps, head for an intermediate shelf.
static int collect(Game *g){
    static int pick;
    if(!g->tick)pick=-1;
    float best=1e6;
    int x=0,y=0,next=-1;
    for(int i=0;i<g->nbed;i++)if(g->flies&(1<<i)){
        Bed b=g->bed[i];
        float cost=fabsf(b.x+b.w/2-g->x)+fabsf(b.y-g->y);
        if(i==pick)cost=0;
        if(cost<best){best=cost;next=i;x=b.x+b.w/2;y=b.y;}
    }
    static int via;
    if(next!=pick)via=0;
    pick=next;
    if(g->ground||!g->tick)via=0;
    if(g->ground&&g->y-y>93){
        float score=1e6;
        for(int i=0;i<g->nbed;i++){
            Bed b=g->bed[i];
            if(b.y>=g->y||g->y-b.y>79)continue;
            int u=b.x+b.w/2;
            float cost=abs(u-x)+fabsf(u-g->x)+b.y;
            if(cost<score){score=cost;via=u;}
        }
    }
    float dx=(via?via:x)-g->x-2*g->vx;
    int k=dx>6?R:dx< -6?L:0;
    if(g->ground&&!(g->prev&B)){
        if(g->y-y>8){
            int run=0;
            for(int i=0;i<g->nbed;i++){
                Bed b=g->bed[i];
                if(g->y==b.y&&g->x>b.x&&g->x<b.x+b.w)run=1;
            }
            if(!run||fabsf(dx)<58)k|=B;
        }
        if(g->y+14<y)k|=D|B;
    }else if(!g->ground&&g->vy<0)k|=B;
    return k;
}
static int bankRoute(Game *g){
    Veg v=g->veg[g->target];
    float d[]={ (g->x-LEFT)*(v.x-LEFT),(RIGHT-g->x)*(RIGHT-v.x),
                (g->y-13-TOP)*(v.y-TOP),(FLOOR-g->y+13)*(FLOOR-v.y)};
    int best=0;
    for(int i=1;i<4;i++)if(d[i]<d[best])best=i;
    return best;
}
static int bot(Game *g,int retries,int strategy){
    if(g->prev&&g->mode!=PLAY)return 0;
    if(g->mode==REST)return !g->ready?0:g->menu==g->stage%2?A:R;
    if(g->mode==DOWN)return A;
    if(g->mode!=PLAY||g->cleared)return 0;
    int k=strategy==STILL||strategy==STAND_BANK||strategy==RESCUE_ONLY?0:navigate(g,retries);
    // Keep every fight stationary, even on rescue waves.
    if(strategy==RESCUE_ONLY&&g->flies&&!living(g))return collect(g);
    if(strategy>=BANK&&g->flies){
        k=collect(g);
        if(!living(g)||(k&D))return k;
    }
    if(g->queued||(!g->held&&(g->prev&A)))return k;
    int target=strategy==LOW?3:strategy>=STAND_BANK?bankRoute(g):g->route;
    if(strategy>=STAND_BANK&&g->veg[g->target].guard)target=g->veg[g->target].guard-1;
    if(!g->stage&&!g->wave){k=0;target=0;}
    if(strategy==PLAYTHROUGH){
        // Tap at reload. When switching, use separate presses to read each preview.
        if(!g->held&&g->cd>6)return k;
        // Switch to the next enemy if it is about to fire.
        if(!g->held&&g->cd==6&&living(g)>1){
            int i=g->target;
            do{i=(i+1)%g->n;}while(!g->veg[i].hp);
            Veg v=g->veg[i];
            if(v.age%v.period>v.period-40)return k|U;
        }
        int turn=(target+5-g->route)%5;
        if(turn){
            int dir=turn<=2?R:L;
            return A|(k&B)|(g->held%6==2?dir:0);
        }
        if(!g->held||g->held<4)return A|(k&B);
        return k;
    }
    if(!g->held&&g->cd>5)return k;
    int turn=(target+5-g->route)%5;
    if(turn&&g->held<5){
        int dir=turn<=2?R:L;
        return A|(k&B)|(dir&~g->prev);
    }
    if(!g->held&&g->cd>2)return k;
    return (k&B)|(!g->held||g->cd>2?A:0);
}
