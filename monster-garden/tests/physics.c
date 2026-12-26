// Isolated geometry checks. These fixtures never enter the playtest or its totals.
#include "../src/game.c"
#include <assert.h>

static int landings(Game *g){
    unsigned seen=0,start;
    do{
        start=seen;
        for(int j=-1;j<g->nbed;j++){
            if(j>=0&&!(seen&(1u<<j)))continue;
            Bed b=j<0?(Bed){11,FLOOR,297}:g->bed[j];
            for(int x=b.x;x<b.x+b.w;x+=3)for(int d=-1;d<=1;d++)for(int duration=8;duration<=40;duration+=8)for(int drift=10;drift<=80;drift+=10){
                Game p=*g;
                p.x=x;p.y=b.y;p.vx=0;
                for(int t=0;t<80;t++){
                    int k=(t<duration?B:0)|(t>=drift?0:d==-1?L:d==1?R:0);
                    move(&p,k,t==0?B:0);
                    if(p.ground)break;
                }
                for(int i=0;i<g->nbed;i++){
                    Bed a=g->bed[i];
                    if(p.ground&&p.y==a.y&&p.x>=a.x&&p.x<a.x+a.w)seen|=1u<<i;
                }
            }
        }
    }while(seen!=start);
    if(seen!=(1u<<g->nbed)-1)fprintf(stderr,"unreached plot %d mask %x\n",g->stage+1,seen);
    return seen==(1u<<g->nbed)-1;
}
static int canStun(int stage){
    Game g={0};
    for(int w=0;w<waveCount(stage);w++){
        resume(&g,(Progress){.stage=stage,.wave=w,.seed=FROST});
        for(int i=0;i<g.n;i++)if(g.veg[i].type<GIANTVEG&&g.veg[i].hp>1)return 1;
    }
    return 0;
}
static void seeds(void){
    Game g={0};
    int duos[ECHO+1][ECHO+1]={{0}},previous[2]={0};
    for(int s=0;s<STAGES-1;s++){
        Progress p={.stage=s,.wave=waveCount(s)-1,.unlocked=s+1,.complete=2};
        resume(&g,p);
        int left=g.offers[0],right=g.offers[1],iceAvailable=canStun(s+1);
        if(!s)assert(left==FORK&&right==SHELL);
        if(s<2)assert(left!=FROST&&right!=FROST&&left!=HONEY&&right!=HONEY);
        for(int a=0;a<=ECHO;a++)for(int b=0;b<=ECHO;b++){
            p.seed=a;p.old=b;resume(&g,p);
            assert(g.mode==REST&&g.offers[0]!=g.offers[1]);
            for(int i=0;i<2;i++){
                int k=g.offers[i];
                assert(k>=FORK&&k<=ECHO&&!power(&g,k));
                if(k==FROST)assert(iceAvailable);
            }
        }
        for(int i=0;i<2;i++)for(int j=0;j<2;j++){
            p.seed=previous[i];p.old=0;resume(&g,p);
            assert(g.offers[0]==left&&g.offers[1]==right);
            step(&g,0);step(&g,j?R:L);step(&g,0);
            int seed=g.offers[j];
            step(&g,A);
            assert(g.mode==PLAY&&g.stage==s+1&&g.save.seed==(unsigned)seed&&g.save.old==p.seed);
            assert(g.pickup&&!g.shots&&g.ward==power(&g,SHELL));
            step(&g,A);step(&g,0);
            assert(!g.firing&&!g.shots);
            if(s+1<STAGES-1){
                g.wave=waveCount(g.stage)-1;clearWave(&g);
                for(int k=0;k<2;k++)duos[seed][g.offers[k]]=1;
            }
        }
        previous[0]=left;previous[1]=right;
    }
    for(int i=FORK;i<=ECHO;i++)for(int j=i+1;j<=ECHO;j++)assert(duos[i][j]||duos[j][i]);
    puts("PASS all 63 seed stops with every saved pair, both cards, carryover and all 28 duos");
}
static void collisions(void){
    // On tick two the rear plant still overlaps a wide arrow or a boss-sized hitbox.
    for(int big=0;big<=1;big++){
        Game t={.n=2,.save.seed=big?GIANT:0,.veg={
            {.x=99,.y=100,.hp=2,.r=big?10:24,.type=big?RADISH:GIANTVEG},
            {.x=160,.y=100,.hp=1,.r=10}}};
        Shot shot={.x=100,.y=100,.vx=8,.life=ARROW_TICKS};
        fly(&t,&shot);fly(&t,&shot);
        assert(!shot.hits&&t.veg[0].hp==2);
        while(shot.life)fly(&t,&shot);
        assert(shot.mask==2&&shot.hits==1&&!t.veg[1].hp);
        // A direct hit in front can still splash a neighbor behind the bow.
        t.save.old=BLAST;t.veg[1].x=123;t.veg[1].hp=1;
        shot=(Shot){.x=100,.y=100,.vx=8,.life=ARROW_TICKS};
        while(shot.life)fly(&t,&shot);
        assert(shot.mask==2&&shot.hits==1&&t.veg[0].hp==1);
    }
    Game g={.n=4,.hearts=3,.save.seed=HONEY,.veg={
        {.x=64,.y=100,.hp=5,.r=10},{.x=110,.y=100,.hp=1,.r=10},
        {.x=130,.y=114,.hp=1,.r=10},{.x=23,.y=100,.hp=1,.r=10}}};
    Shot a={.x=32,.y=100,.vx=8,.life=ARROW_TICKS};
    while(a.life)fly(&g,&a);
    assert(a.mask==3&&a.hits==2&&a.x>RIGHT&&a.vx==8);
    assert(g.veg[0].hp==4&&!g.veg[1].hp&&g.veg[2].hp&&g.veg[3].hp&&g.hearts==4);
    g.save.seed=GIANT;
    a=(Shot){.x=100,.y=100,.vx=8,.life=ARROW_TICKS};
    while(a.life)fly(&g,&a);
    assert(a.mask==4&&!g.veg[2].hp);
    g.save.seed=BLAST;g.save.old=FROST;
    g.veg[1]=(Veg){.x=82,.y=125,.r=10,.hp=2};
    a=(Shot){.x=32,.y=100,.vx=8,.life=ARROW_TICKS};
    while(a.life)fly(&g,&a);
    assert(g.veg[0].stun&&g.veg[1].hp==1&&g.veg[1].stun);
    g.veg[0].type=GIANTVEG;g.veg[0].stun=0;
    hit(&g,g.veg);assert(!g.veg[0].stun);
    puts("PASS piercing, behind and off-line misses, one hit per plant, Heal, Big, Boom and Ice");
}
static void directions(void){
    for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++){
        if(!x&&!y)continue;
        int k=(x<0?L:x?R:0)|(y<0?U:y?D:0);
        Game g;begin(&g);
        g.x=160;g.y=122;g.ground=0;
        step(&g,k|A|B);
        Shot a=g.arrow[0];
        assert(g.shots==1&&a.life&&a.air&&fabsf(hypotf(a.vx,a.vy)-8)<.001f);
        assert(a.vx*y==a.vy*x&&a.vx*x+a.vy*y>0);
        float dx=a.vx,dy=a.vy;
        while(a.life){
            float oldX=a.x,oldY=a.y;
            fly(&g,&a);
            assert(a.vx==dx&&a.vy==dy);
            assert(fabsf(hypotf(a.x-oldX,a.y-oldY)-8)<.001f);
        }
        assert(a.x<LEFT||a.x>RIGHT||a.y<TOP||a.y>FLOOR);
    }
    Game g;begin(&g);
    step(&g,L);step(&g,U);step(&g,0);step(&g,A);
    assert(g.facing==-1&&g.arrow[0].vx==-8&&!g.arrow[0].vy&&living(&g));
    puts("PASS eight directions at 8 px/tick, all boundaries, neutral follows last horizontal input");
}
static void inputs(void){
    Game g={0};
    resume(&g,(Progress){.stage=8,.unlocked=8});
    step(&g,L|A|B);
    assert(g.shots==1&&g.jumps==1&&g.vx<0&&g.vy<0&&g.arrow[0].vx==-8);
    step(&g,0);step(&g,A);step(&g,0);assert(!g.queued);
    for(int i=0;i<6;i++)step(&g,0);
    step(&g,A|R|U);step(&g,L);
    assert(g.queued&&g.shots==1);
    for(int i=0;i<4;i++)step(&g,L);
    assert(!g.queued&&g.shots==2&&g.arrow[0].vx>0&&g.arrow[0].vy<0);
    for(int i=0;i<9;i++)step(&g,0);
    step(&g,A);step(&g,0);assert(g.queued);
    step(&g,START);step(&g,0);step(&g,START);
    for(int i=0;i<30;i++)step(&g,0);
    assert(g.shots==2&&!g.queued);
    step(&g,A|RESET);step(&g,A);assert(!g.shots&&g.hearts==5);
    clearWave(&g);step(&g,A);assert(!g.shots);
    begin(&g);
    for(int i=0;i<43;i++)step(&g,i<20?A:Y);
    assert(g.wave==1&&g.firing&&g.shots==1);
    step(&g,Y|B);assert(g.shots==2&&g.jumps==1);
    step(&g,START|Y);step(&g,Y);step(&g,START|Y);
    for(int t=0;t<20;t++)step(&g,Y);
    assert(g.mode==PLAY&&!g.firing&&g.shots==2);
    for(int rapid=0;rapid<2;rapid++){
        begin(&g);g.save.seed=rapid?RAPID:0;
        int wait=rapid?8:15;
        for(int t=0;t<120;t++){
            step(&g,(t%2?A:Y)|L);
            assert(g.shots==1+t/wait&&g.tick==t+1&&g.veg[0].age==t+1);
        }
    }
    begin(&g);g.save.seed=FORK;g.save.old=ECHO;
    step(&g,A|L|U);
    for(int i=0;i<7;i++)step(&g,R);
    assert(g.shots==2&&g.bloom[FORK].life&&g.bloom[ECHO].life);
    assert(g.arrow[3].vx<0&&g.arrow[3].vx==g.arrow[1].vx&&g.arrow[3].vy==g.arrow[1].vy);
    step(&g,RESET);step(&g,L|A);assert(g.echo);
    step(&g,START);assert(!g.echo&&!g.firing&&!g.buffer);
    puts("PASS instant moving jump shot, five-tick tap queue, pause/retry, uninterrupted wave hold, 15/8-tick repeats and original Echo direction");
}
static float jumpHeight(int hold){
    Game g;begin(&g);float apex=g.y;
    for(int t=0;t<60;t++){
        step(&g,t<hold?B:0);
        if(g.y<apex)apex=g.y;
        if(g.ground)break;
    }
    assert(g.jumps==1&&g.ground);
    return FLOOR-apex;
}
static void movement(void){
    Game g;begin(&g);
    step(&g,R);assert(fabsf(g.vx-.95f)<.001f);
    step(&g,R);step(&g,R);assert(g.vx==2.7f);
    for(int i=0;i<3;i++)step(&g,0);
    assert(!g.vx);
    float shortHop=jumpHeight(1),full=jumpHeight(24);
    assert(shortHop>41&&shortHop<43&&full>80&&full<81);
    for(int wait=8;wait<=9;wait++){
        begin(&g);g.y=g.bed[0].y;g.x=g.bed[0].x-3.5f;
        for(int i=0;i<wait;i++)step(&g,L);
        step(&g,B);assert(g.jumps==(wait==8));
        begin(&g);g.x=20;g.y=FLOOR-6*wait;g.vy=6;g.ground=0;
        for(int i=0;i<wait;i++)step(&g,B);
        assert(g.ground&&!g.jumps);
        step(&g,B);assert(g.jumps==(wait==8));
    }
    for(int secondary=0;secondary<2;secondary++){
        int jump=secondary?X:B;
        begin(&g);step(&g,D|jump);
        assert(!g.ground&&g.jumps==1&&g.vy<0&&!g.drop);
        begin(&g);g.ground=0;g.y=FLOOR-3;g.vy=5;
        step(&g,D|R|jump);assert(g.ground&&g.buffer&&!g.jumps);
        step(&g,0);assert(!g.ground&&g.jumps==1&&g.vy<0&&!g.drop);
        begin(&g);g.y=g.bed[1].y;
        step(&g,D|jump);
        assert(!g.ground&&!g.jumps&&!g.grace&&g.y>g.bed[1].y);
        for(int i=0;i<30;i++)step(&g,0);
        assert(g.ground&&g.y==FLOOR);
    }
    printf("PASS run and stop in 3 ticks, jumps %.2f / %.2f px, eight-tick coyote and buffer, down+jump on turf, before landing and on a bed\n",shortHop,full);
}
static void volleys(void){
    for(int type=RADISH;type<=GIANTVEG+7;type++)for(int phase=0;phase<2;phase++){
        Game windup={.stage=1,.n=1,.veg={{.x=140,.y=110,.base=110,.lo=20,.hi=300,
            .age=200-WARN-1,.period=200,.type=type,.hp=phase?2:3,.max=5}}};
        Veg *v=windup.veg;
        hazards(&windup);
        assert((windup.fx&ALERT)&&v->phase==phase);
        Speck preview[MAX_VOLLEY];
        int n=volley(v,preview);
        for(int t=0;t<WARN;t++){
            assert(!windup.danger[0].life);
            if(!phase&&type>=GIANTVEG&&t==WARN-1)hit(&windup,v);
            hazards(&windup);
        }
        assert(n>0&&n<=MAX_VOLLEY&&!windup.danger[n].life);
        for(int j=0;j<n;j++){
            Speck a=windup.danger[j],p=preview[j];
            assert(a.life&&p.vx==a.vx&&p.vy==a.vy&&hypotf(a.vx,a.vy)<=1.31f);
            assert(p.x==a.x&&(p.y==a.y||a.y==v->y));
            Game g={.stage=1,.x=-100,.y=-100};
            danger(&g,a);
            while(g.danger[0].life){
                hazards(&g);
                assert(g.danger[0].vx==a.vx&&g.danger[0].vy==a.vy);
            }
            Speck s=g.danger[0];
            assert(s.x<LEFT||s.x>RIGHT||s.y<TOP||s.y>FLOOR);
        }
    }
    Game g={0};resume(&g,(Progress){.stage=8,.wave=4,.seed=SHELL});
    g.inv=0;hurt(&g);assert(g.hearts==5&&!g.ward);
    g.relax=1;g.hearts=1;g.inv=0;hurt(&g);assert(g.hearts==1&&g.mode==PLAY);
    g.relax=0;g.inv=0;hurt(&g);assert(g.mode==DOWN);
    step(&g,A);assert(g.hearts==5&&g.ward&&g.mode==PLAY);
    for(int i=0;i<g.n;i++)g.veg[i].hp=0;
    step(&g,0);assert(g.flies&&!g.cleared);
    g.relax=1;step(&g,0);assert(g.cleared);
    puts("PASS 48-tick warnings, straight enemy volleys, both boss phases, Block, last heart, retry and optional rescue");
}
int main(void){
    collisions();directions();inputs();movement();volleys();seeds();
    int beds=0,waves=0,plants=0;
    for(int s=0;s<STAGES;s++){
        Game g={0};
        resume(&g,(Progress){.stage=s,.unlocked=s});
        assert(landings(&g));beds+=g.nbed;
        for(int w=0;w<waveCount(s);w++){
            g.wave=w;wave(&g);waves++;
            for(int i=0;i<g.n;i++){
                Veg v=g.veg[i];plants++;
                assert(v.lo<=v.x&&v.x<=v.hi&&v.y>=TOP&&v.y<=FLOOR);
            }
        }
    }
    assert(beds==344&&waves==366);
    printf("PASS %d beds reachable in %d plots, %d waves, %d starting plants\n",beds,STAGES,waves,plants);
}
