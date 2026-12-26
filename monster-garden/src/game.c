#include "game.h"

const char *zones[]={"SUNPATCH","DEWDROP","HONEY HILL","FIRELIGHT","MOON LAKE","SNOW PEAR","WILDROSE","STARFALL"};
const char *bosses[]={"KING ROOT","SNAP PEA","QUEEN COB","HOT PEPPER","LUNA BULB","ICE TURNIP","THORN BEET","SUN SQUASH"};
const char *plots[]={"STEPS","BRIDGE","LOFT","SPIRAL","HOLLOW","TOWERS","FORK","CROWN"};
const char *routes[]={"WEST","EAST","SKY","LOW","LINE"};
const char *goals[]={"DOUBLE POP","AIR BANKS","BANK HITS","TRIPLE POP","GOLD BLOOMS","SKY BANKS","LONG BANKS","AIR HITS"};
static const int needs[]={1,3,8,1,3,4,4,6};
static unsigned dice(Game *g){return (g->rng=g->rng*1664525u+1013904223u)>>8;}
static float clamp(float x,float a,float b){return x<a?a:x>b?b:x;}
int power(Game *g,int k){return g->save.seed==(unsigned)k||g->save.old==(unsigned)k;}
int living(Game *g){
    int n=0;
    for(int i=0;i<g->n;i++) n+=g->veg[i].hp>0;
    return n;
}
int waveCount(int stage){return stage<2?3:stage<8?4:6;}
int podWave(Game *g){return g->stage>=8&&g->wave==3;}
int medal(Game *g,int s){return (g->save.medals[s/32]>>(s%32))&1;}
int goalType(Game *g){return (g->stage+3*(g->stage/8))%8;}
int goalNeed(Game *g){return needs[goalType(g)];}
int weather(Game *g){
    if((g->stage==8&&!g->wave)||g->stage<2 || (g->stage<5&&!g->wave))return 0;
    return 1+((g->stage/3+g->wave)%4);
}
int hazardX(Game *g){
    int t=(g->pace+g->stage*23)%360;
    return 14+abs(t-180)*292/180;
}
static void spray(Game *g,float x,float y,int k,int count){
    for(int i=0;i<164 && count;i++)if(!g->dust[i].life){
        float u=(int)(dice(g)%61)-30, v=dice(g)%55;
        g->dust[i]=(Speck){x,y,u/16,-v/18,15+(int)(dice(g)%26),k};
        count--;
    }
}
static void choose(Game *g,int dir){
    for(int i=0;i<g->n;i++){
        g->target=(g->target+g->n+dir)%g->n;
        if(g->veg[g->target].hp)break;
    }
}
// Heights are at most a full jump apart. Every site has a route from the turf.
static void beds(Game *g){
    static const Bed plans[8][6]={
        {{185,155,83},{33,134,74},{116,87,72},{234,72,60},{72,178,61}},
        {{118,155,80},{17,116,77},{224,116,77},{124,69,72},{29,178,54},{238,178,54}},
        {{26,161,67},{116,127,81},{231,92,68},{42,70,89},{220,170,63}},
        {{127,165,73},{221,135,74},{171,79,64},{62,68,71},{20,123,76}},
        {{21,147,74},{229,147,69},{120,177,76},{47,79,68},{202,79,68},{133,112,54}},
        {{24,167,68},{228,167,68},{28,115,60},{232,115,60},{119,83,82},{125,144,70}},
        {{34,143,69},{207,130,88},{112,170,72},{75,80,68},{171,68,70}},
        {{31,152,80},{210,152,80},{118,112,83},{30,71,60},{230,71,60}}
    };
    int z=g->stage/8,s=g->stage%8;
    g->nbed=0;
    for(int j=0;j<6&&plans[s][j].w;j++){
        Bed b=plans[s][j];
        if(z&1)b.x=W-b.x-b.w;
        if(z&2)b.y+=j%2?-6:5;
        if(z&4){b.x+=b.x<120?10:-10;b.w-=6;}
        g->bed[g->nbed++]=b;
    }
}
static void wave(Game *g){
    g->tick=g->pace=g->cleared=g->buffer=g->held=g->queued=g->echo=g->cd=0;
    g->orb=g->wave%g->nbed;
    g->ward=power(g,SHELL);
    memset(g->bloom,0,sizeof g->bloom);
    g->inv=72;
    memset(g->arrow,0,sizeof g->arrow);memset(g->danger,0,sizeof g->danger);
    g->target=0;
    int z=g->stage/8,s=g->stage%8,w=g->wave;
    g->flies=w==4?(1<<g->nbed)-1:0;
    int boss=s==7 && w==waveCount(g->stage)-1;
    g->n=5+(s%3)+(w>3?3:w)+(z>1)+(z>4);
    if(!g->stage)g->n=1+3*w;
    if(g->stage==1)g->n=4+2*w;
    if(boss){g->n=3+z/3;g->hearts=5;}
    int types=g->stage>=7?7:g->stage+1;
    // Vary the mix of splitters and escorts. Leave two slots per pod.
    int pods=podWave(g)?2+(s+z)%4:0;
    if(pods){
        g->n=10-pods;
        if(g->hearts<4)g->hearts=4;
    }
    if(g->flies)g->n=g->nbed;
    for(int i=0;i<g->n;i++){
        int lane=(i+w*2+z)%g->nbed;
        Bed b=g->bed[lane];
        int type=(i*5+s+z+w*3+i/3)%types;
        if(i==0 && g->stage<7)type=g->stage;
        if(!g->stage)type=0;
        if(boss && i==0){
            int health=14+z;
            g->veg[i]=(Veg){160,75,75,.7f+z*.05f,55,265,24,health,GIANTVEG+z,0,140-z*4,0,0,health,z?1+z%4:0};
            continue;
        }
        int side=i/g->nbed;
        float mid=b.x+b.w*.5f,lo=b.x+8,hi=b.x+b.w-8;
        if(!side&&i+g->nbed<g->n)hi=mid-9;
        if(side){lo=mid+9;if(side>1){lo=i%2?175:28;hi=i%2?290:145;b.y=FLOOR;}}
        float x=(lo+hi)*.5;
        if(i<pods)type=POD;
        if(g->flies)type=(s+z+i%2)%7;
        int hp=type==POD?3:1+(type==BEET||type==SQUASH||(z>1&&i%4==1)||(z>4&&i%3==0));
        float speed=(.28f+.04f*z+.06f*(i%4))*(i%2?-1:1);
        int period=340-12*z-6*w+(i%3)*17;
        g->veg[i]=(Veg){x,b.y-10,b.y-10,speed,lo,hi,10,hp,type,(i*73+w*37)% (period-58),period,0,0,hp,0};
        if(z && i<(z==1?1:z+1))g->veg[i].guard=1+(i+s+w+z)%4;
        // First line up twins with a shared wall, then split the pair
        // between a side wall and a vertical bank in the next wave.
        if(z>=2&&(side||i+g->nbed<g->n)){
            if(w==1)g->veg[i].guard=1+(lane+s)%2;
            if(w==2)g->veg[i].guard=1+(lane+2*side+s)%4;
        }
    }
    g->save.stage=g->stage;g->save.wave=g->wave;g->save.goal=g->goal;g->dirty=1;
}
static void clearWave(Game *g);
void resume(Game *g,Progress save){
    int prev=g->prev,err=g->error,pad=g->pad;
    *g=(Game){.save=save,.x=65,.y=FLOOR,.hearts=5,.ground=1,.rng=32,
             .stage=save.stage,.wave=save.wave,.goal=save.goal,.muted=save.muted,
             .relax=save.relax,.prev=prev,.error=err,.pad=pad};
    g->route=g->stage?4:0;
    beds(g);wave(g);
    if(save.complete==1)g->mode=FINISH;
    if(save.complete==2)clearWave(g);
}
void begin(Game *g){*g=(Game){0};resume(g,(Progress){0});}
static void nextPlot(Game *g,int s){
    Progress p=g->save;p.stage=s;p.wave=p.goal=p.complete=0;
    resume(g,p);
}
static void offerSeeds(Game *g){
    // Two plots per seed. Leave both equipped seeds out of the next pair.
    // Ice starts with the first beets. Across two gardens all 28 duos are possible.
    static const int pairs[][2]={
        {FORK,SHELL},{GIANT,BLAST},{ECHO,FROST},{SHELL,FORK},
        {SPRING,GIANT},{BLAST,FROST},{SHELL,ECHO},{GIANT,HONEY},
        {FROST,FORK},{SPRING,BLAST},{HONEY,ECHO},{FROST,GIANT},
        {FORK,SPRING},{BLAST,SHELL},{GIANT,HONEY},{ECHO,SPRING}
    };
    const int *pair=pairs[g->stage%(sizeof pairs/sizeof pairs[0])];
    // Map jumps and older saves can bring either card back early.
    if(power(g,pair[0])||power(g,pair[1])){
        const int basic[]={FORK,SHELL,GIANT,BLAST};
        for(int i=0,n=0;n<2;i++)if(!power(g,basic[i]))g->offers[n++]=basic[i];
    }else memcpy(g->offers,pair,sizeof g->offers);
}
static void clearWave(Game *g){
    if(g->wave+1<waveCount(g->stage)){
        g->wave++;
        if(g->hearts<5)g->hearts++;
        wave(g);return;
    }
    if(g->goal>=goalNeed(g))g->save.medals[g->stage/32]|=1u<<(g->stage%32);
    g->fx|=WIN;g->menu=0;g->dirty=1;
    if(g->stage==STAGES-1){g->save.goal=g->goal;g->mode=FINISH;g->save.complete=1;return;}
    if(g->save.unlocked<=(unsigned)g->stage)g->save.unlocked=g->stage+1;
    g->mode=REST;g->save.complete=2;g->save.goal=g->goal;
    g->clock=g->ready=0;
    offerSeeds(g);
}
static void walk(Veg *v){
    if(v->stun){v->stun--;return;}
    v->x+=v->speed;
    if(v->x<=v->lo||v->x>=v->hi){v->speed=-v->speed;v->x=clamp(v->x,v->lo,v->hi);}
    v->age++;
    int t=v->age;
    if(v->type==CARROT)v->y=v->base-26*fmaxf(0,sinf((t%96)*.065449847f));
    if(v->type==ONION)v->y=v->base-10+9*sinf(t*.05f);
    if(v->type==PEA&&v->r==8)v->y=v->base+14*sinf(t*.07f);
    if(v->y<39)v->y=39;
    if(v->type>=GIANTVEG)v->y=v->base+22*sinf(t*.025f);
}
static Point mirror(float x,float y,int route){
    if(route==0)x=2*LEFT-x;
    if(route==1)x=2*RIGHT-x;
    if(route==2)y=2*TOP-y;
    if(route==3)y=2*FLOOR-y;
    return (Point){x,y};
}
Shot aim(Game *g){
    Shot a={.x=g->x,.y=g->y-13,.life=220,.limit=power(g,SPRING)?5:2,.air=!g->ground};
    Veg v=g->veg[g->target];
    Point p=mirror(v.x,v.y,g->route);
    // Forecast the selected target on its actual patrol, including turns and hops.
    for(int i=1;i<=145;i++){
        walk(&v);p=mirror(v.x,v.y,g->route);
        if(hypotf(p.x-a.x,p.y-a.y)<=i*5)break;
    }
    float ang=atan2f(p.y-a.y,p.x-a.x);
    a.vx=5*cosf(ang);a.vy=5*sinf(ang);
    return a;
}
static int reflect(float *p,float *v,int lo,int hi){
    if(*p>=lo && *p<=hi)return 0;
    *p=2*(*p<lo?lo:hi)-*p;
    *v=-*v;return 1;
}
int advance(Shot *a){
    a->x+=a->vx;a->y+=a->vy;
    if(!a->banks)a->wall=a->x<LEFT?1:a->x>RIGHT?2:a->y<TOP?3:a->y>FLOOR?4:0;
    int hit=reflect(&a->x,&a->vx,LEFT,RIGHT);
    hit|=reflect(&a->y,&a->vy,TOP,FLOOR);
    a->banks+=hit;
    if(a->banks>a->limit)a->life=0;
    else a->life--;
    return hit;
}
static void reward(Game *g,int condition){
    if(condition&&g->goal<goalNeed(g)&&++g->goal==goalNeed(g)){
        g->toast=110;g->fx|=WIN;
    }
}
// One short visual per equipped seed, even when a shot hits a whole bed.
static void bloom(Game *g,int seed,int x,int y){
    g->bloom[seed].x=x;g->bloom[seed].y=y;g->bloom[seed].life=24;
}
static void hit(Game *g,Veg *v,int dmg){
    if(v->guard&&v->type>=GIANTVEG&&v->hp>v->max/2&&v->hp-dmg<=v->max/2)
        v->guard=1+(v->guard+1)%4;
    v->flash=8;v->hp=v->hp>dmg?v->hp-dmg:0;
    if(!v->hp){
        g->kills++;spray(g,v->x,v->y,0,26);g->fx|=POP;
        if(v->type==POD && g->n+2<=N){
            for(int d=-1;d<=1;d+=2){
                float x=clamp(v->x+18*d,19,301);
                float y=clamp(v->y+20*d,56,180);
                int mix=(g->stage+g->stage/8)%4;
                int type=mix==0?CARROT:mix==1?ONION:PEA;
                int guard=d<0||mix==3?0:1+(v->guard+mix)%4;
                g->veg[g->n++]=(Veg){x,y,y,d*1.04f,18,302,8,1,type,0,315,0,0,1,guard};
            }
        }
    }
    else{spray(g,v->x,v->y,2,7);g->fx|=PICK;}
    if(power(g,FROST)&&v->type<GIANTVEG){
        v->stun=95;
        if(!v->hp)bloom(g,FROST,v->x,v->y); // Living plants wear the snowflake.
    }
}
int canHit(Game *g,const Veg *v,const Shot *a){
    return !v->guard||g->relax||a->wall==v->guard;
}
static void fly(Game *g,Shot *a){
    if(advance(a)){
        spray(g,a->x,a->y,2,5);
        if(a->life){
            g->fx|=BOING;g->banks++;
            if(power(g,SPRING))bloom(g,SPRING,a->x,a->y);
        }
    }
    if(!a->life)return;
    int before=g->n;
    for(int i=0;i<before;i++){
        Veg *v=g->veg+i;
        if(!v->hp || (a->mask&(1<<i)) || hypotf(v->x-a->x,v->y-a->y)>v->r+(power(g,GIANT)?10:3))continue;
        if(!canHit(g,v,a))continue;
        a->mask|=1<<i;
        a->hits++;
        if(a->hits>=g->combo||g->comboTime<10){g->combo=a->hits;g->comboTime=48;}
        if(a->hits==2&&power(g,HONEY)&&g->hearts<5){
            g->hearts++;bloom(g,HONEY,g->x,g->y);
        }
        int conditions[]={a->hits==2,a->air&&a->banks,a->banks>0,a->hits==3,0,
                          a->banks&&a->vy>0,a->banks&&a->life<160,a->air};
        reward(g,conditions[goalType(g)]);
        hit(g,v,1+(a->banks>0)*(1+power(g,SPRING)));
        if(power(g,BLAST)){
            bloom(g,BLAST,v->x,v->y);
            for(int j=0;j<before;j++){
                Veg *o=g->veg+j;
                if(i!=j&&o->hp&&canHit(g,o,a)&&hypotf(v->x-o->x,v->y-o->y)<42)hit(g,o,1);
            }
        }
    }
}
static void fire(Game *g,int echo){
    Shot a=aim(g);
    int fork=power(g,FORK)&&!echo;
    if(fork)bloom(g,FORK,g->x,g->y);
    if(echo)bloom(g,ECHO,g->x,g->y);
    if(power(g,GIANT))bloom(g,GIANT,g->x,g->y);
    for(int j=-fork;j<=fork;j++){
        // Fork + Echo in slow motion can fill the pool. Reuse the oldest
        // trail so a fresh release always launches its aimed seed.
        Shot *b=g->arrow;
        for(int i=1;i<24&&b->life;i++)if(g->arrow[i].life<b->life)b=&g->arrow[i];
        *b=a;
        if(j){b->vx=.98*a.vx-j*.2*a.vy;b->vy=.98*a.vy+j*.2*a.vx;}
    }
    g->fx|=TWANG;g->shots++;
    if(!echo){g->cd=26;if(power(g,ECHO))g->echo=15;}
}
static void move(Game *g,int key,int edge){
    if(g->ground)g->grace=6;else if(g->grace)g->grace--;
    if(edge&B)g->buffer=7;
    if(g->buffer && g->grace){
        g->buffer=g->grace=0;g->ground=0;g->vy=-5.45;
        g->jumps++;g->fx|=JUMP;spray(g,g->x,g->y,1,5);
    }
    if(g->buffer)g->buffer--;
    if((key&D)&&(edge&B)&&g->y<FLOOR && !g->held){g->drop=9;g->vy=1;}
    if(g->drop)g->drop--;
    int d=g->held?0:!!(key&R)-!!(key&L);
    g->vx+=clamp(d*2.15-g->vx,-.55,.55);
    g->x=clamp(g->x+g->vx,11,308);
    if(!(key&B)&&g->vy< -3)g->vy=-3;
    g->vy=fminf(4.5,g->vy+.18);
    float y=g->y+g->vy;
    if(y<49){y=49;g->vy=0;}
    g->ground=0;
    for(int i=-1;i<g->nbed;i++){
        Bed b=i<0?(Bed){0,FLOOR,W}:g->bed[i];
        if((i<0||!g->drop)&&g->x>b.x-4&&g->x<b.x+b.w+4&&g->y<=b.y&&y>=b.y){
            y=b.y;g->vy=0;g->ground=1;
        }
    }
    g->y=y;
    for(int i=0;i<g->nbed;i++)if(g->flies&(1<<i)){
        Bed b=g->bed[i];
        if(hypotf(g->x-b.x-b.w/2,g->y-b.y+4)<19){
            g->flies&=~(1<<i);
            memset(g->danger,0,sizeof g->danger);
            spray(g,g->x,g->y-12,2,18);g->fx|=PICK;
        }
    }
    if(goalType(g)==4&&g->orb>=0){
        Bed b=g->bed[g->orb];
        if(hypotf(g->x-b.x-b.w/2,g->y-b.y+3)<16){
            reward(g,1);g->orb=-1;spray(g,g->x,g->y-12,2,18);g->fx|=PICK;
        }
    }
}
static void hurt(Game *g){
    if(g->inv||g->cleared)return;
    if(g->ward){g->ward=0;g->fx|=BOING;g->inv=100;bloom(g,SHELL,g->x,g->y);return;}
    g->damage++;g->inv=g->relax?165:103;
    if(!g->relax||g->hearts>1)g->hearts--;
    g->fx|=HURT;spray(g,g->x,g->y-10,1,16);
    if(!g->hearts){g->mode=DOWN;g->menu=0;}
}
static void danger(Game *g,float x,float y,float a,float speed,int kind){
    for(int i=0;i<64;i++)if(!g->danger[i].life){
        g->danger[i]=(Speck){x,y,cosf(a)*speed,sinf(a)*speed,330,kind};break;
    }
}
static void attack(Game *g,Veg *v){
    float dir=atan2f(g->y-10-v->y,g->x-v->x);
    int z=g->stage/8;
    float speed=1.05f+.085f*z;
    int type=v->type;
    if(type<GIANTVEG){
        int n=(type==CHILI||type==PEA);
        for(int i=-n;i<=n;i++)danger(g,v->x,v->y,dir+i*(type==PEA?.38f:.18f),speed,0);
        if(type==SQUASH)danger(g,v->x,FLOOR-5,g->x<v->x?3.14159f:0,1.5,1);
        return;
    }
    int phase=v->hp*2<=v->max;
    switch(z){
        case 0:for(int i=-1;i<=1;i++)danger(g,v->x,v->y,dir+i*.33,1.35,0);break;
        case 1:for(int i=0;i<6;i++)danger(g,v->x,v->y,i*.55+.21,1.2,2);break;
        case 2:for(int i=0;i<9;i++)danger(g,18+i*35,TOP,1.57,1.1+.23*(i%3),0);break;
        case 3:for(int i=-2;i<=2;i++)danger(g,v->x,v->y,dir+.16*i,1.9-.18*abs(i),1);break;
        case 4:for(int i=0;i<10;i++)danger(g,v->x,v->y,i*.628+v->age*.04,1.4,2);break;
        case 5:for(int i=0;i<5;i++)danger(g,i%2?7:312,42+i*37,i%2?0:3.14159f,1.4,0);break;
        case 6:for(int i=0;i<8;i++)danger(g,v->x,v->y,i*.45,1.45,3);break;
        case 7:for(int i=0;i<8;i++)danger(g,v->x,v->y,dir+i*.7854,1.65,2);break;
    }
    if(phase)for(int i=0;i<2;i++)danger(g,v->x,v->y,dir+.06*i,1+.42*i,1);
}
static void hazards(Game *g){
    int t=++g->pace,h=weather(g);
    if(h==3&&t%180==100)g->rainX=g->x;
    if(h==3&&t%180==155)for(int i=-1;i<=1;i++)danger(g,g->rainX+16*i,TOP,1.57,2,1);
    if(h==4&&t%200==120)for(int j=0;j<2;j++)danger(g,7,130+74*j,0,1.75,1);
    if(h==1||h==2){
        int y=h==1?202:135+24*sinf(t*.025);
        if(hypotf(g->x-hazardX(g),g->y-9-y)<14)hurt(g);
    }
    for(int i=0;i<64;i++){
        Speck *s=g->danger+i;
        if(!s->life)continue;
        s->x+=s->vx;s->y+=s->vy;s->life--;
        if(s->kind>=2 && (s->x<LEFT || s->x>RIGHT || s->y>FLOOR || s->y<TOP)){
            reflect(&s->x,&s->vx,LEFT,RIGHT);reflect(&s->y,&s->vy,TOP,FLOOR);s->kind=0;
        }
        if(s->x<1||s->x>319||s->y>214||s->y<20)s->life=0;
        if(hypotf(s->x-g->x,s->y-g->y+11)<9){hurt(g);s->life=0;}
    }
    for(int i=0;i<g->n;i++){
        Veg *v=g->veg+i;
        if(!v->hp)continue;
        walk(v);
        if(v->stun||((!g->stage||g->stage==8)&&!g->wave))continue;
        if(v->age%v->period==v->period-40)g->fx|=ALERT;
        if(v->age%v->period==0)attack(g,v);
    }
}
static void retry(Game *g){
    int route=g->route;
    resume(g,g->save);
    g->route=route;
}
void pauseGame(Game *g){
    g->mode=PAUSE;
    g->held=g->queued=g->echo=g->buffer=g->menu=0;
}
static void seedMenu(Game *g,int key,int previous){
    g->clock=(g->clock+1)%120;
    if(!key){g->ready=1;return;}
    // Let the horizontal half of a diagonal arrive second. One move per tilt.
    int direction=key&~(U|D);
    if(!g->ready||!direction)return;
    g->ready=0;
    if(!previous&&key==A){
        g->save.old=g->save.seed;g->save.seed=g->offers[g->menu];
        nextPlot(g,g->stage+1);g->pickup=54;g->fx|=PICK;
    }else if(!previous&&key==BACK)g->quit=1;
    else if(direction==L||direction==R){
        int side=direction==R;
        if(g->menu!=side)g->fx|=PICK;
        g->menu=side;
    }
}
static void menu(Game *g,int edge){
    int choice=!!(edge&(R|D))-!!(edge&(L|U));
    if(choice)g->fx|=PICK;
    if(g->mode==PAUSE){
        g->menu=(g->menu+choice+6)%6;
        if(edge&(START|BACK|B))g->mode=PLAY;
        else if(edge&A)switch(g->menu){
            case 0:g->mode=PLAY;break;
            case 1:g->relax^=1;g->save.relax=g->relax;g->dirty=1;break;
            case 2:g->muted^=1;g->save.muted=g->muted;g->dirty=1;break;
            case 3:retry(g);break;
            case 4:g->mode=MAP;g->menu=g->stage;g->via=PAUSE;break;
            case 5:g->quit=1;break;
        }
    }else if(g->mode==DOWN){
        if(edge&(A|START|B))retry(g);
        if(edge&BACK)g->quit=1;
    }else if(g->mode==MAP){
        if(edge&(U|D))choice*=8;
        g->menu=clamp(g->menu+choice,0,g->save.unlocked);
        if(edge&A)nextPlot(g,g->menu);
        else if(edge&(B|BACK|START)){g->mode=g->via;g->menu=0;}
    }else if(g->mode==FINISH){
        if(edge&A){g->mode=MAP;g->menu=0;g->via=FINISH;}
        if(edge&(START|BACK))g->quit=1;
    }
}
void step(Game *g,int key){
    int previous=g->prev,edge=key&~previous;g->prev=key;g->fx=0;
    if(g->exitPrompt){
        if(edge&B)g->exitPrompt=EXIT_NONE;
        else if(edge&BACK)g->exitPrompt=g->exitPrompt==EXIT_FAILED?EXIT_CONFIRM:EXIT_NONE;
        else if(edge&A){
            g->quit=g->exitPrompt==EXIT_CONFIRM?2:1;
            g->exitPrompt=EXIT_NONE;
        }
        return;
    }
    if(edge&MUTE){g->muted^=1;g->save.muted=g->muted;g->dirty=1;}
    if(g->mode==REST){seedMenu(g,key,previous);return;}
    if((edge&RESET)&&(g->mode==PLAY||g->mode==DOWN||g->mode==PAUSE)){retry(g);return;}
    if(g->mode!=PLAY){menu(g,edge);return;}
    if(edge&(START|BACK)){pauseGame(g);return;}
    g->clock++;g->tick++;
    if(g->pickup)g->pickup=(edge&(L|R|U|D|A|B))?0:g->pickup-1;
    for(int k=FORK;k<=ECHO;k++)if(g->bloom[k].life)g->bloom[k].life--;
    if(g->cd)g->cd--;
    if(g->comboTime)g->comboTime--;
    if(g->inv)g->inv--;
    if(g->toast)g->toast--;
    if(!g->cleared&&!living(g))move(g,key,edge);
    else if(!g->cleared){
        if(edge&U)choose(g,1);
        if((edge&D)&&!(key&B))choose(g,-1);
        if(g->echo&&!--g->echo)fire(g,1);
        if((edge&A)||((key&A)&&g->held)){
            g->held++;
            if(edge&L)g->route=(g->route+4)%5;
            if(edge&R)g->route=(g->route+1)%5;
        }else{
            if(g->held)g->queued=1;
            g->held=0;
        }
        if(g->queued&&!g->cd){fire(g,0);g->queued=0;}
        move(g,key,edge);
        // Focusing slows both arrows and patrols so their paths still match.
        if((!g->held||g->tick%3==0)&&(!g->relax||g->tick%4)){
            if(g->stage||g->wave||g->shots)hazards(g);
            for(int i=0;i<24;i++)if(g->arrow[i].life)fly(g,&g->arrow[i]);
        }
        if(!g->veg[g->target].hp)choose(g,1);
        if(!living(g)){
            g->held=g->queued=g->echo=0;
            memset(g->arrow,0,sizeof g->arrow);
            memset(g->danger,0,sizeof g->danger);
        }
    }
    for(int i=0;i<g->n;i++)if(g->veg[i].flash)g->veg[i].flash--;
    for(int i=0;i<164;i++){
        Speck *s=g->dust+i;if(!s->life)continue;
        s->life--;s->x+=s->vx;s->y+=s->vy;s->vy+=.106;
    }
    if(g->mode==PLAY&&!living(g)&&(g->cleared||!g->flies||g->relax)&&++g->cleared>42)clearWave(g);
}
