// Isolated geometry checks. These fixtures never enter the playtest or its totals.
#include "../src/game.c"
#include <assert.h>

static void collisions(void){
    Shot s={LEFT+2,TOP+2,-3,-4,40,0,0,0,2,0,0};
    assert(advance(&s)==1&&s.banks==1&&s.x==LEFT+1&&s.y==TOP+2&&s.vx==3&&s.vy==4);
    s.x=RIGHT;s.y=FLOOR;
    assert(advance(&s)&&s.banks==2&&s.vx==-3&&s.vy==-4);
    s.x=LEFT;assert(advance(&s)&&!s.life);
    Game f={.n=3,.veg={{.x=64,.y=100,.hp=5,.r=10},{.x=110,.y=100,.hp=1,.r=10},{.x=130,.y=114,.hp=1,.r=10}}};
    s=(Shot){32,100,5,0,210,0,0,0,2,0,0};
    while(s.life)fly(&f,&s);
    assert(s.hits==2&&s.mask==3&&f.veg[0].hp==4&&f.veg[1].hp==0&&f.veg[2].hp==1);
    f.save.seed=GIANT;s=(Shot){100,100,5,0,12,0,0,0,2,0,0};
    while(s.life)fly(&f,&s);
    assert(s.hits==1&&f.veg[2].hp==0);
    puts("PASS corners, reflection overshoot, expiry, graze, one hit per target, piercing, Giant");
}
static int landings(Game *g){
    unsigned seen=0,start;
    do{
        start=seen;
        for(int j=-1;j<g->nbed;j++){
            if(j>=0&&!(seen&(1u<<j)))continue;
            Bed b=j<0?(Bed){11,FLOOR,297}:g->bed[j];
            for(int x=b.x-2;x<b.x+b.w+4;x+=3)for(int d=-1;d<=1;d++)for(int duration=8;duration<=40;duration+=8)for(int drift=10;drift<=80;drift+=10){
                Game p=*g;
                p.x=x;p.y=b.y;p.vx=d*2.15f;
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
static void inputs(void){
    Game g={0};
    resume(&g,(Progress){.stage=8,.unlocked=8});
    step(&g,A|R);step(&g,0);
    assert(g.shots==1&&g.route==0);
    step(&g,A);step(&g,0);
    assert(g.queued&&g.shots==1);
    for(int i=0;i<24;i++)step(&g,0);
    assert(!g.queued&&g.shots==2);
    step(&g,A);step(&g,0);assert(g.queued);
    step(&g,START);step(&g,0);step(&g,START);
    for(int i=0;i<30;i++)step(&g,0);
    assert(g.shots==2&&g.route==0);
    step(&g,RESET);assert(g.route==0&&g.shots==0);
    g.queued=g.echo=g.held=1;
    clearWave(&g);step(&g,0);
    assert(g.wave==1&&g.route==0&&!g.queued&&!g.echo&&!g.shots);
    g.prev=A;clearWave(&g);step(&g,A);step(&g,0);
    assert(!g.shots);
    g.wave=4;wave(&g);
    for(int i=0;i<g.n;i++)g.veg[i].hp=0;
    step(&g,0);assert(g.flies&&!g.cleared);
    g.relax=1;step(&g,0);assert(g.cleared);
    g.relax=0;
    for(int i=0;i<42;i++)step(&g,0);
    assert(g.wave==5);
    g.save.seed=FORK;g.save.old=ECHO;
    for(int i=0;i<24;i++)g.arrow[i].life=50+i;
    Shot aimed=aim(&g);
    fire(&g,0);
    assert(g.arrow[1].vx==aimed.vx&&g.arrow[1].vy==aimed.vy&&g.echo==15);
    assert(g.bloom[FORK].life&&!g.bloom[ECHO].life);
    fire(&g,1);
    int life=g.bloom[ECHO].life;
    assert(life);
    pauseGame(&g);step(&g,0);assert(g.bloom[ECHO].life==life);
    step(&g,START);step(&g,0);assert(g.bloom[ECHO].life==life-1);
    step(&g,RESET);assert(!g.bloom[FORK].life&&!g.bloom[ECHO].life);
    puts("PASS one queued release, no stale shot after pause, retry or wave, bank retained");
}
// A frozen plant has to survive the first hit. A shield forces bank damage.
static int canFreeze(int stage,int kept){
    Game g={0};
    for(int w=0;w<waveCount(stage);w++){
        resume(&g,(Progress){.stage=stage,.wave=w,.seed=FROST,.old=kept});
        for(int i=0;i<g.n;i++){
            Veg v=g.veg[i];
            if(v.type<GIANTVEG&&v.hp>(v.guard?2+(kept==SPRING):1))return 1;
        }
    }
    return 0;
}
static void seeds(void){
    Game g={0};
    int duos[ECHO+1][ECHO+1]={{0}},previous[2]={0};
    for(int s=0;s<STAGES-1;s++){
        Progress p={.stage=s,.wave=waveCount(s)-1,.unlocked=s+1,.complete=2};
        resume(&g,p);
        int left=g.offers[0],right=g.offers[1];
        if(!s)assert(left==FORK&&right==SHELL);
        if(s<2)assert(left!=FROST&&right!=FROST&&left!=HONEY&&right!=HONEY);
        for(int a=0;a<=ECHO;a++)for(int b=0;b<=ECHO;b++){
            p.seed=a;p.old=b;resume(&g,p);
            assert(g.mode==REST&&g.offers[0]!=g.offers[1]);
            for(int i=0;i<2;i++){
                int k=g.offers[i];
                assert(k>=FORK&&k<=ECHO&&!power(&g,k));
                if(k==FROST)assert(canFreeze(s+1,a));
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
            assert(!g.held&&!g.shots);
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
static void guards(void){
    for(int power=0;power<=ECHO;power++){
        Game g={0};
        resume(&g,(Progress){.stage=24,.unlocked=24,.seed=power});
        g.n=2;
        g.veg[0]=(Veg){.x=60,.y=100,.hp=1,.r=10};
        g.veg[1]=(Veg){.x=80,.y=100,.hp=2,.r=10,.guard=1};
        Shot a={.x=30,.y=100,.vx=5,.life=20,.limit=2,.wall=2,.banks=1};
        while(a.life)fly(&g,&a);
        assert(a.mask==1&&g.veg[1].hp==2);
        a=(Shot){.x=30,.y=100,.vx=-5,.life=30,.limit=2};
        while(a.life)fly(&g,&a);
        assert(a.wall==1&&a.mask==2&&!g.veg[1].hp);
        g.veg[1].hp=1;g.relax=1;
        a=(Shot){.x=60,.y=100,.vx=5,.life=10,.limit=2};
        while(a.life)fly(&g,&a);
        assert(!g.veg[1].hp);
    }
    puts("PASS wrong bank and splash blocked, matching bank pierces, Relaxed bypass, all powers");
}
int main(void){
    collisions();inputs();guards();seeds();
    int count=0,stages=0,waves=0,targets=0;
    for(int s=0;s<STAGES;s++){
        Game g={0};
        resume(&g,(Progress){.stage=s,.unlocked=s});
        stages+=landings(&g);
        for(int w=0;w<waveCount(s);w++){
            g.wave=w;wave(&g);waves++;
            for(int i=0;i<g.n;i++){
                Veg v=g.veg[i];targets++;
                assert(v.lo<=v.x&&v.x<=v.hi&&v.y>=TOP&&v.y<=FLOOR);
                for(int trial=0;trial<3;trial++)for(int r=0;r<5;r++){
                    Game f=g;f.x=(int[]){11,160,308}[trial];f.route=r;f.target=i;
                    // Verify all paths in Relaxed and every marked intercept under the shield rule.
                    f.relax=v.guard&&v.guard!=r+1;
                    Shot a=aim(&f);
                    while(a.life&&!(a.mask&(1<<i))){
                        walk(&f.veg[i]);fly(&f,&a);
                    }
                    if(!(a.mask&(1<<i))){
                        fprintf(stderr,"miss plot %d wave %d veg %d route %d launch %d\n",s+1,w+1,i,r,trial);
                        fprintf(stderr,"veg type %d x %.1f y %.1f xEnd %.1f yEnd %.1f hp %d hits %d\n",v.type,v.x,v.y,f.veg[i].x,f.veg[i].y,f.veg[i].hp,a.hits);
                        return 1;
                    }
                    count++;
                }
            }
        }
    }
    printf("%d/64 layouts with jump paths to every bed. %d waves, %d initial targets, %d patrol intercepts across 5 routes and 3 launch sites.\n",stages,waves,targets,count);
    assert(stages==64&&waves==366);
}
