#include "game.h"
uint32_t pixels[H][W];
#define INK 0x192139
#define CREAM 0xfff5cc
#define GOLD 0xffcf52
#define AQUA 0x67f2cb
#define PINK 0xff6577
void dot(int x,int y,uint32_t c){if((unsigned)x<W&&(unsigned)y<H)pixels[y][x]=c|0xff000000;}
void rect(int x,int y,int w,int h,uint32_t c){
    int r=x+w,b=y+h;
    if(x<0)x=0;
    if(y<0)y=0;
    if(r>W)r=W;
    if(b>H)b=H;
    for(int j=y;j<b;j++)for(int i=x;i<r;i++)pixels[j][i]=0xff000000|c;
}
void paint(uint32_t c){rect(0,0,W,H,c);}
void line(int x,int y,int u,int v,uint32_t c){
    int dx=abs(u-x),sx=x<u?1:-1,dy=-abs(v-y),sy=y<v?1:-1,e=dx+dy;
    for(;;){
        dot(x,y,c);if(x==u&&y==v)break;
        int e2=2*e;
        if(e2>=dy){e+=dy;x+=sx;}if(e2<=dx){e+=dx;y+=sy;}
    }
}
void oval(int x,int y,int w,int h,uint32_t c){
    if(h<=0){rect(x-w,y,w*2+1,1,c);return;}
    for(int j=-h;j<=h;j++){
        int r=(int)((w+.45)*sqrtf(1-j*j/((h+.35)*(h+.35))));
        rect(x-r,y+j,r*2+1,1,c);
    }
}
static const char *letters="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!?.:/-+<>*'=";
static const unsigned char glyph[][7]={
{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{15,16,16,16,16,16,15},
{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
{15,16,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
{7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
{17,27,21,21,17,17,17},{17,25,25,21,19,19,17},{14,17,17,17,17,17,14},
{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
{17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
{14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
{14,17,17,15,1,1,14},{4,4,4,4,4,0,4},{14,17,1,2,4,0,4},
{0,0,0,0,0,6,6},{0,6,6,0,6,6,0},{1,1,2,4,8,16,16},
{0,0,0,31,0,0,0},{0,4,4,31,4,4,0},{1,2,4,8,4,2,1},{16,8,4,2,4,8,16},
{4,21,14,31,14,21,4},{4,4,8,0,0,0,0},{0,0,31,0,31,0,0}};
void label(int x,int y,const char *s,int scale,uint32_t c){
    for(;*s;s++,x+=scale*6){
        const char *p=strchr(letters,*s);if(!p)continue;
        for(int j=0;j<7;j++)for(int i=0;i<5;i++)
            if(glyph[p-letters][j]&(16>>i))rect(x+i*scale,y+j*scale,scale,scale,c);
    }
}
void center(int x,int y,const char *s,int scale,uint32_t c){label(x-((int)strlen(s)*6-1)*scale/2,y,s,scale,c);}
static void panel(int x,int y,int w,int h,int c){
    rect(x+3,y,w-6,h,INK);rect(x,y+3,w,h-6,INK);
    rect(x+2,y+2,w-4,h-4,c);rect(x+3,y+1,w-6,h-2,c);
}
static void star(int x,int y,int r,int c){
    line(x-r,y,x+r,y,c);line(x,y-r,x,y+r,c);
    if(r>2)rect(x-1,y-1,3,3,c);
}
static void leaf(int x,int y,int d,int n,int c,int highlight){
    for(int j=0;j<n;j++){
        int r=j<n/2?j/2+1:(n-j+1)/2;
        rect(x+d*j-r,y-j,r*2,2,c);
    }
    line(x,y,x+d*(n-2),y-n+2,highlight);
}
static void flower(int x,int y,int r,int c){
    for(int i=0;i<6;i++)oval(x+cosf(i*1.047)*r,y+sinf(i*1.047)*r,r*.68,r*.68,c);
    oval(x,y,r*.68,r*.68,0xe88945);oval(x,y-1,r/2,r/2,GOLD);
}
static void bed(Bed b){
    int x=b.x,y=b.y,w=b.w;
    rect(x,y,w,11,INK);rect(x+3,y+10,w-6,4,INK);
    rect(x+2,y+2,w-4,8,0x6c3840);rect(x+4,y+9,w-8,3,0x673641);
    for(int i=3;i<w-6;i+=7){
        rect(x+i,y+4,6,5+i%3,0xa35140);rect(x+i,y+6,3,2,0xdf8553);
    }
    rect(x+1,y+1,w-2,4,0x31824d);
    for(int i=3;i<w-4;i+=5){
        int h=(i*17)%4;
        rect(x+i-1,y+2,5,3+h,0x255548);rect(x+i-1,y+1,4,3+h,0x55b34d);
        rect(x+i-1,y+1,4,2,0xb6e950);
        if(i%3==0)line(x+i,y,x+i-2,y-h-1,0x5ca442);
    }
    rect(x+1,y,w-2,1,0xe5ff86);
    if(w>41){flower(x+7,y-3,2,CREAM);leaf(x+w-8,y-1,1,5,0x37804b,0x81d450);}
}
static void hero(Game *g,Shot a){
    int x=g->x,y=g->y,d=a.vx>0?1:-1;
    int stride=g->ground?(fabsf(g->vx)>.6?((g->clock/5)%2)*3:0):3;
    oval(x,y-1,8,1,INK);
    for(int k=-1;k<=1;k+=2)rect(x+k*(3+stride)-2,y-5,5,5,INK);
    y-=(stride==3);
    oval(x,y-7,7,6,INK);oval(x,y-7,5,4,0x209c99);
    rect(x-3,y-9,6,3,0x58dfc5);
    for(int i=0;i<14;i++)rect(x-i*d,y-11+roundf(1.7*sinf(i*.4+g->clock*.2)),2,3,0xf4513e);
    oval(x,y-15,9,7,INK);
    for(int i=-1;i<=1;i+=2)rect(x+2*d+i*3-1,y-16,2,4,CREAM);
    oval(x,y-21,12,3,INK);oval(x,y-23,7,5,INK);
    oval(x,y-23,6,4,0xf89336);oval(x,y-21,10,2,GOLD);
    rect(x-7,y-23,14,2,0xaf4934);rect(x-3,y-26,5,1,CREAM);
    leaf(x-4*d,y-23,-d,6,0x1e6345,0xa4eb4c);
    int ox=x+9*d;
    for(int i=-1;i<=1;i+=2){
        line(ox-d*2,y-12+i*8,ox+d*4,y-12,INK);
        line(ox-d*2,y-12+i*7,ox+d*3,y-12,GOLD);
        line(ox-d*2,y-12+i*8,ox-d*(g->held?6:2),y-12,CREAM);
    }
    rect(ox-2,y-13,4,4,INK);rect(ox-1,y-12,2,2,CREAM);
}
static int blend(int a,int b,int t){
    int c=0;
    for(int k=0;k<24;k+=8)c|=((((a>>k)&255)*(16-t)+((b>>k)&255)*t)/16)<<k;
    return c;
}
static void scene(Game *g){
    int z=g->stage/8,t=g->clock;
    const int sky1[]={0x6ac9e0,0x378fb7,0xf28964,0x97497a,0x22245e,0x6096d2,0xdf6999,0x342077};
    const int sky2[]={0xffebad,0xbbf6d5,0xffed96,0xffad59,0x6094c6,0xe3f6eb,0xffdba8,0xefa8d6};
    const int hill[]={0x459889,0x1e7887,0xb4694c,0x96436b,0x245683,0x5292b8,0xa03568,0x4c408c};
    const int blooms[]={0xff9461,0x7affdc,0xffd632,0xfc6f43,0xe3d3ff,0xffffff,0xff5979,0xf78aff};
    int night=z==4||z==7;
    // Layered horizon in a small set of indexed colours.
    for(int i=0;i<16;i++)rect(0,20+i*10,320,11,blend(sky1[z],sky2[z],i));
    int sx=61+(g->stage%8)*23;
    oval(sx,59,25,25,blend(sky1[z],sky2[z],10));
    oval(sx,59,21,21,night?0xcff8ff:0xffe890);
    oval(sx,59,18,18,night?0xeaffff:0xfff9cd);
    if(night)oval(sx+7,53,16,16,blend(sky1[z],sky2[z],4));
    for(int i=0;i<6;i++){
        int x=(i*163+t/10+76)%402-40,y=38+i*13;
        int c=blend(sky2[z],CREAM,night?2:11);
        for(int j=-2;j<=2;j++)oval(x+j*12,y-4+abs(j)*3,14,12-abs(j)*3,c);
        rect(x-36,y+4,72,5,c);rect(x+41,y+6,10,3,c);
    }
    int mist=blend(sky2[z],hill[z],7);
    for(int i=0;i<10;i++){
        int x=i*38-14,y=159-abs(i%6-3)*9;
        oval(x,y+15,42,49,mist);oval(x+11,y+29,42,48,blend(mist,hill[z],6));
    }
    if(z%3==0){
        for(int i=0;i<11;i++){
            int x=i*34-8,y=157+i*41%29;
            rect(x,y,16,60,blend(hill[z],0xd98152,9));rect(x+1,y,12,60,blend(0xffcc88,sky2[z],7));
            rect(x+2,y-2,12,3,CREAM);rect(x+5,y+9,3,3,0xbd8166);
        }
    }else if(z%3==1){
        rect(0,163,320,50,blend(hill[z],sky2[z],6));
        for(int i=0;i<45;i++)rect((i*73+t/6)%347-16,166+i*31%35,3+i%15,1,blend(sky2[z],CREAM,3));
    }else{
        for(int i=0;i<10;i++){
            int x=i*35-5,y=143+i*53%47;
            for(int j=0;j<20;j++)rect(x-j,y+j*3,2*j+1,4,blend(mist,hill[z],12));
        }
    }
    for(int i=0;i<44;i++)oval(i*8,203+(i*19)%12,14,16,hill[z]);
    for(int i=0;i<18;i++){
        int x=i*19,y=189+i*47%23;
        leaf(x,y+15,1,11,blend(hill[z],INK,5),hill[z]);
        if(i%2)flower(x,y,3,blooms[z]);
    }
    for(int d=-1;d<=1;d+=2){
        int x=d==1?4:315;
        rect(x-2,21,5,197,0x245258);rect(x-1,21,2,195,0x70ba65);
        for(int i=0;i<15;i++)leaf(x,45+i*13,d,7+i%4,0x276758,0x6ab561);
        flower(x+5*d,49,9,blooms[z]);flower(x+3*d,173,7,0xfff9de);
        for(int j=0;j<3;j++){
            int X=x+d*(j*11+4);
            line(X,20,X,38-j*5,0x276758);
            leaf(X,40-j*5,d,7,0x276758,0x68af64);
        }
    }
    for(int i=0;i<(night?37:16);i++){
        int x=(i*37+t/7)%320,y=37+(i*71+t/(z==5?3:65))%160;
        star(x,y,(t/16+i)%3,0xffffda);
    }
}
static void veggie(Veg v,int clock){
    static const int colors[]={0xf34c59,0xff8030,0x8ecd3b,0x9951c6,0xff333d,0xc0adff,0xf6af34,0x55c579,
        0xef446a,0x7dc84c,0xfbb42c,0xe73545,0xaa81ec,0x91ecff,0xe7438a,0xff9034};
    int x=v.x,y=v.y,k=v.type,r=v.r,big=r>14;
    int warn=v.age%v.period>v.period-40;
    int c=v.flash?CREAM:v.stun?0x78edff:colors[k];
    int h=r+(k==CARROT||k==CHILI?2:0)-(warn?2:0);
    int w=r+(warn?1:0)-(k==CARROT||k==CHILI?2:0);
    int bob=roundf(sinf(clock*.13f+v.age*.015f));
    if(!big&&r>8)oval(x,v.base+9,8,1,0x384044);
    y+=bob+(warn?2:0);
    if(big){
        if(k==GIANTVEG+2){w-=5;h+=3;}
        if(k==GIANTVEG+3){w-=7;h+=4;}
        if(k==GIANTVEG+7){w+=4;h-=3;}
        if(k==GIANTVEG+1){w+=2;h-=4;}
        for(int d=-1;d<=1;d+=2){
            int hand=y+(int)(sinf(clock*.08f)*5)-(warn?11:0);
            oval(x+d*27,hand,7,9,INK);oval(x+d*27,hand,5,7,c);
            leaf(x+d*24,hand,d,9,0x206341,0x96da46);
        }
    }
    leaf(x,y-h+4,-1,big?15:9,INK,0x64b541);leaf(x,y-h+4,1,big?14:8,INK,0x82c441);
    oval(x,y-h,3,5,INK);oval(x,y-h,2,4,0x92d83f);
    if(k==CARROT||k==CHILI||k==GIANTVEG+3){
        for(int i=0;i<h;i++){
            int a=w-i*w/(h+1);
            rect(x-a,y+2+i,2*a+1,2,INK);if(a>1)rect(x-a+2,y+2+i,2*a-3,1,c);
        }
        h-=2;
    }
    oval(x,y,w,h,INK);oval(x,y,w-2,h-2,blend(c,0x661943,6));
    oval(x-1,y-2,w-3,h-3,c);
    if(k==RADISH||k==GIANTVEG||k==GIANTVEG+5){
        rect(x-w/2,y+h/2,w,3,0xffc7ad);
        rect(x-w/4,y+h-3,w/2,2,CREAM);
    }
    if(k==SQUASH||k==GIANTVEG+7||k==ONION||k==GIANTVEG+4){
        for(int d=-1;d<=1;d+=2)for(int j=1-h;j<h;j++)
            dot(x+d*(w/4+(h-abs(j))/3),y+j,blend(c,INK,4));
    }
    if(k==GIANTVEG+2)for(int i=-2;i<=2;i++)for(int j=-2;j<=2;j++)
        rect(x+i*6,y+j*6,5,4,0xffdd52);
    if(k==POD){
        for(int j=-1;j<=1;j++){
            oval(x+6*j,y-6,4,4,INK);oval(x+6*j,y-6,3,3,0xa0e955);
            dot(x+6*j-1,y-7,CREAM);
        }
    }
    if(k==PEA||k==GIANTVEG+1){
        leaf(x,y+6,-1,w-1,0x287345,0x70b936);leaf(x,y+6,1,w-1,0x287345,0x70b936);
    }
    if(k==BEET||k==GIANTVEG+6){
        rect(x-w+1,y-h/2,2*w-2,3,INK);rect(x-w+2,y-h/2,2*w-4,2,0xeab6ff);
    }
    rect(x-w/2,y-h+4,4,2,blend(c,CREAM,10));
    if(k==GIANTVEG+5){
        for(int i=-1;i<=1;i+=2){star(x+14*i,y-9,3,CREAM);star(x+10*i,y+9,3,CREAM);}
    }
    int f=big?2:1;
    for(int d=-1;d<=1;d+=2){
        oval(x+d*4*f,y,2*f,2*f,CREAM);rect(x+d*3*f-f,y-f,2*f,3*f,INK);
        for(int j=0;j<3;j++)rect(x+d*(2+j*2)*f-f,y-(2+j)*f,3*f,2*f,INK);
    }
    if(warn)oval(x,y+4*f,2*f,2*f,INK);
    else{rect(x-2*f,y+3*f,5*f,f,INK);dot(x-2*f,y+4*f,INK);dot(x+2*f,y+4*f,INK);}
    if(big){
        int a=y-h;
        rect(x-9,a-6,19,8,INK);rect(x-7,a-5,15,6,GOLD);
        for(int i=-1;i<=1;i++){rect(x+7*i-2,a-10,5,7,INK);rect(x+7*i-1,a-9,3,7,GOLD);}
        rect(x-1,a-4,3,3,PINK);
    }else if(v.hp>1){rect(x-5,y+7,11,3,INK);rect(x-4,y+8,9,1,GOLD);}
    if(warn){
        int px=x+w+2,py=y-h;
        oval(px,py,5,6,INK);oval(px,py,4,5,0xea254f);center(px,py-3,"!",1,CREAM);
    }
}
static void badge(Veg v,int match){
    int x=v.x,y=v.y+v.r;
    int dx=v.guard==1?-1:v.guard==2,dy=v.guard==3?-1:v.guard==4;
    int c=match?AQUA:GOLD;
    panel(x-6,y-6,13,13,INK);
    line(x-4*dx,y-4*dy,x+4*dx,y+4*dy,c);
    for(int i=0;i<4;i++){
        int u=x+(3-i)*dx,v=y+(3-i)*dy;
        line(u-i*dy,v-i*dx,u+i*dy,v+i*dx,c);
    }
}
static void firefly(Bed b,int t){
    int x=b.x+b.w/2,y=b.y-36+(int)(2*sinf(t*.09f));
    if(y<31)y=31;
    for(int d=-1;d<=1;d+=2){
        oval(x+d*5,y-3,5,4,INK);oval(x+d*5,y-3,4,3,CREAM);
    }
    oval(x,y,6,7,INK);oval(x,y,4,5,AQUA);
    rect(x-2,y-2,1,2,INK);rect(x+1,y-2,1,2,INK);
    rect(x-3,y+1,7,1,INK);
    star(x,y+3,1,CREAM);
}
static void thorn(int x,int y,int r){
    for(int i=-r;i<=r;i++){
        int d=r-abs(i);
        rect(x-i,y-d,1,2*d+1,INK);
        if(d>1)rect(x-i,y-d+2,1,2*d-3,0xf42856);
    }
    rect(x-1,y-1,2,2,CREAM);
}
static void hazards(Game *g){
    int h=weather(g),t=g->pace;
    if(h==1||h==2){
        int x=hazardX(g),y=h==1?202:135+24*sinf(t*.025);
        if(h==2){oval(x-6,y-5,6,3,CREAM);oval(x+6,y-5,6,3,CREAM);}
        for(int d=-1;d<=1;d+=2){thorn(x+d*5,y,5);thorn(x,y+d*5,5);}
        thorn(x,y,8);
    }
    if(h==3&&t%180>=100&&t%180<155){
        int x=g->rainX;
        for(int j=-1;j<=1;j++){
            for(int i=32;i<210;i+=7)rect(x+j*16,i,2,4,i%2?PINK:INK);
            thorn(x+16*j,32,6);
        }
    }
    if(h==4&&t%200>=70&&t%200<120){
        for(int j=0;j<2;j++)for(int i=6;i<315;i+=9)rect(i,130+j*74,5,2,i%2?PINK:INK);
    }
    for(int i=0;i<64;i++)if(g->danger[i].life)thorn(g->danger[i].x,g->danger[i].y,g->danger[i].kind?6:5);
}
static void path(Game *g,Shot a){
    Veg *v=g->veg+g->target;
    for(int i=0;i<175;i++){
        int hit=advance(&a);
        if(!a.life)break;
        if(hit){
            star(a.x,a.y,6,INK);star(a.x,a.y,5,GOLD);
            if(!g->held&&a.banks>1)break;
        }else if((i+g->clock/6)%2){
            int r=(g->held||(!g->stage&&!g->wave))?2:1;
            rect(a.x-1,a.y-1,r+2,r+2,INK);rect(a.x,a.y,r,r,a.banks?GOLD:CREAM);
        }
        if(!g->held && canHit(g,v,&a) && hypotf(a.x-v->x,a.y-v->y)<v->r+6)break;
    }
}
static const char lockedHelp[]="SAVING OFF   RESTORE FILE ACCESS AND REOPEN";
static void hud(Game *g){
    rect(0,0,320,23,INK);rect(0,220,320,20,INK);
    int z=g->stage/8;
    char s[96];
    if(g->veg[0].type>=GIANTVEG&&g->veg[0].hp){
        label(5,3,bosses[z],1,CREAM);
        rect(74,4,30,5,0x505675);rect(74,4,g->veg[0].hp*30/g->veg[0].max,5,PINK);
    }else{
        snprintf(s,sizeof s,"%d-%d %s",z+1,g->stage%8+1,zones[z]);label(5,3,s,1,CREAM);
    }
    snprintf(s,sizeof s,"%s %d/%d",goals[goalType(g)],g->goal,goalNeed(g));label(5,13,s,1,g->goal>=goalNeed(g)?AQUA:GOLD);
    if(g->flies&&!g->relax)snprintf(s,sizeof s,"BUGS %d",__builtin_popcount(g->flies));
    else snprintf(s,sizeof s,"WAVE %d/%d",g->wave+1,waveCount(g->stage));
    label(112,3,s,1,g->flies?AQUA:CREAM);
    snprintf(s,sizeof s,"%s%s%s",seeds[g->save.seed],g->save.old?"+":"",g->save.old?seeds[g->save.old]:"");
    label(112,13,s,1,AQUA);
    for(int i=0;i<5;i++){
        int x=253+14*i,c=i<g->hearts?PINK:0x505675;
        for(int j=0;j<6;j++)rect(x-5+j,11+j,11-2*j,1,c);
        oval(x-2,9,3,3,c);oval(x+3,9,3,3,c);if(i<g->hearts)rect(x-3,7,2,2,CREAM);
    }
    if(g->muted)label(221,3,"MUTE",1,GOLD);
    if(g->relax)label(214,13,"EASY",1,AQUA);
    if(!g->stage&&!g->wave&&!g->shots&&!g->held&&!g->jumps&&g->x==65){
        panel(61,30,198,36,0x293654);
        center(160,35,"MONSTER GARDEN",2,GOLD);
        center(160,54,g->pad?"B JUMP    START GUIDE":"X JUMP    ENTER GUIDE",1,CREAM);
        flower(63,47,6,PINK);flower(257,47,6,AQUA);
    }
    if(g->comboTime&&g->combo>=2){
        snprintf(s,sizeof s,"%d HIT!",g->combo);label(170,3,s,1,GOLD);
    }
    if(g->cd)rect(0,219,W*g->cd/26,2,g->queued?AQUA:GOLD);
    int guard=g->relax?0:g->veg[g->target].guard;
    const char *help;
    if(g->error==SAVE_LOCKED)help=lockedHelp;
    else if(g->error)help="SAVE FAILED   RETRYING   PAUSE TO QUIT";
    else if(g->recovered&&g->tick<250)help=g->recovered==1?"BACKUP RESTORED":"DAMAGED SAVES   FRESH GARDEN";
    else if(g->cleared)help=g->toast?"GOLD FLOWER!   TRICK COMPLETE":"IN BLOOM!";
    else if(g->flies&&!g->relax&&(!living(g)||(!g->held&&g->tick<130)))
        help="JUMP TO THE WINGED BUGS TO CLEAR THORNS!";
    else if(guard){
        int turn=(guard-1+5-g->route)%5;
        if(turn)snprintf(s,sizeof s,"NEED %s   HOLD %s TAP %s X%d   NOW %s",routes[guard-1],g->pad?"A":"Z",turn<=2?"RIGHT":"LEFT",turn<=2?turn:5-turn,routes[g->route]);
        else snprintf(s,sizeof s,"%s MATCH!   %s   UP/DOWN TARGET",routes[g->route],g->held?"RELEASE":g->pad?"TAP A":"TAP Z");
        help=s;
    }else if(g->held){
        snprintf(s,sizeof s,"< %s >   UP/DOWN TARGET   RELEASE TO FIRE",routes[g->route]);help=s;
    }else if(!g->stage&&!g->wave&&!g->shots)help="TAP Z / A    BANK A SEED OFF THE WALL!";
    else if(g->toast)help="GOLD FLOWER!   TRICK COMPLETE";
    else if(podWave(g)&&g->tick<150)help="PODS SPLIT IN TWO   BANK THROUGH A PAIR!";
    else if(g->pad)help="D-PAD MOVE   B JUMP   HOLD A AIM   START MENU";
    else if(!g->stage&&g->wave==1&&g->tick<215)help="ARROWS MOVE   X JUMP   ENTER GUIDE + PAUSE";
    else if(g->tick%720<240)help="HOLD Z + LEFT/RIGHT   CHANGE BANK ANGLE";
    else if(g->tick%720<480)help="UP/DOWN TARGET   TAP Z FIRE   X JUMP";
    else help="ENTER PAUSE   R RETRY   M SOUND";
    center(160,227,help,1,g->toast?GOLD:CREAM);
}
static void menu(Game *g){
    char s[96];
    for(int j=23;j<220;j++)for(int i=0;i<320;i++)pixels[j][i]=0xff000000|blend(pixels[j][i],INK,10);
    panel(16,26,288,190,0x293654);
    if(g->exitPrompt==EXIT_CONFIRM){
        center(160,50,"QUIT WITHOUT SAVING?",2,PINK);
        center(160,86,"NEW PROGRESS WILL BE LOST",1,CREAM);
        if(g->error==SAVE_LOCKED)center(160,107,"RESTORE FILE ACCESS THEN REOPEN",1,AQUA);
        center(160,141,"X / B   CANCEL",1,GOLD);
        center(160,173,"Z / A   DISCARD AND QUIT",1,PINK);
    }else if(g->exitPrompt==EXIT_FAILED){
        center(160,50,"SAVE FAILED",2,PINK);
        center(160,85,"LATEST PROGRESS IS NOT SAVED",1,CREAM);
        center(160,115,"Z / A   RETRY SAVE + QUIT",1,GOLD);
        center(160,140,"X / B   CANCEL",1,CREAM);
        center(160,176,"ESC / SELECT   DISCARD OPTIONS",1,PINK);
    }else if(g->mode==REST){
        center(160,39,"PICK A SEED",2,GOLD);
        snprintf(s,sizeof s,"%s   %s",plots[g->stage%8],g->goal>=goalNeed(g)?"GOLD FLOWER!":"CLEARED!");
        center(160,64,s,1,CREAM);
        for(int i=0;i<3;i++){
            int k=g->offers[i],x=73+i*87;
            panel(x-40,81,80,61,g->menu==i?GOLD:0x384867);
            oval(x,102,12,13,INK);flower(x,101,6,((int[]){PINK,AQUA,0xb998fa})[i]);
            center(x,122,seeds[k],1,g->menu==i?INK:CREAM);
        }
        center(160,150,effects[g->offers[g->menu]],1,AQUA);
        snprintf(s,sizeof s,"NEXT   %s + %s",seeds[g->offers[g->menu]],seeds[g->save.seed]);center(160,167,s,1,CREAM);
        center(160,193,"LEFT/RIGHT CHOOSE    Z / A PLANT",1,GOLD);
    }else if(g->mode==PAUSE){
        center(160,37,"PAUSED",2,GOLD);
        const char *opts[]={"RESUME",g->relax?"RELAXED ON":"RELAXED OFF",g->muted?"SOUND OFF":"SOUND ON","RETRY WAVE","GARDEN MAP","SAVE + QUIT"};
        for(int i=0;i<6;i++){
            if(g->menu==i)panel(30,65+i*18,92,17,GOLD);
            center(76,70+i*18,opts[i],1,g->menu==i?INK:CREAM);
        }
        const char *lines[]={"ARROWS / PAD  MOVE","X / B  JUMP","DOWN + JUMP  DROP","UP/DOWN  TARGET","Z / A  HOLD TO AIM","LEFT/RIGHT  BANK","RELEASE  FIRE","ENTER / START  PAUSE"};
        for(int j=0;j<8;j++)label(136,66+j*13,lines[j],1,j%2?CREAM:AQUA);
        center(160,181,"MATCH SHIELD ARROWS WITH YOUR FIRST BOUNCE",1,GOLD);
        center(160,198,g->menu==1?"RELAXED   SAFE HEART   SKIP SHIELDS + BUGS":"UP/DOWN   Z / A SELECT   X / B BACK",1,CREAM);
    }else if(g->mode==MAP){
        center(160,37,"GARDEN MAP",2,GOLD);
        for(int i=0;i<STAGES;i++){
            int x=65+i%8*27,y=67+i/8*14;
            if(i==g->menu)panel(x-12,y-6,25,14,GOLD);
            if(medal(g,i))flower(x,y,3,PINK);
            else if(i<=(int)g->save.unlocked)oval(x,y,3,3,i==g->menu?INK:AQUA);
            else rect(x-1,y-1,3,3,0x536583);
        }
        int k=g->menu;
        snprintf(s,sizeof s,"%d-%d   %s   %s",k/8+1,k%8+1,zones[k/8],plots[k%8]);center(160,179,s,1,CREAM);
        center(160,198,"Z / A RESTART PLOT    X / B BACK",1,GOLD);
    }else if(g->mode==DOWN){
        center(160,66,"TRY AGAIN",2,GOLD);flower(160,111,14,PINK);
        center(160,150,"Z / A   RETRY THIS WAVE",1,CREAM);
        center(160,174,g->pad?"RELAXED MODE IN PAUSE   SELECT EXIT":"RELAXED MODE IN PAUSE   ESC EXIT",1,AQUA);
    }else{
        center(160,46,"ALL IN BLOOM!",2,GOLD);
        for(int i=0;i<8;i++)flower(52+i*31,104+sin(i*1.6)*11,9,i%2?AQUA:PINK);
        int n=0;for(int i=0;i<64;i++)n+=medal(g,i);
        snprintf(s,sizeof s,"64 GARDENS   %d GOLD FLOWERS",n);center(160,148,s,1,CREAM);
        center(160,181,"Z / A GARDEN MAP    START / ESC QUIT",1,GOLD);
    }
    rect(0,220,320,20,INK);
    const char *footer=g->mode==REST?"TAKE A BREATHER   ESC / SELECT SAVE + QUIT":"M O N S T E R   G A R D E N";
    if(g->error)footer=g->error==SAVE_LOCKED?lockedHelp:"SAVE FAILED";
    center(160,227,footer,1,g->error?PINK:AQUA);
}
void draw(Game *g){
    scene(g);
    for(int i=0;i<g->nbed;i++)bed(g->bed[i]);
    bed((Bed){-2,FLOOR,324});
    if(goalType(g)==4&&g->orb>=0){
        Bed b=g->bed[g->orb];oval(b.x+b.w/2,b.y-16,9,9,INK);flower(b.x+b.w/2,b.y-16,5,GOLD);
    }
    Shot a=aim(g);
    if(living(g))path(g,a);
    for(int i=g->n-1;i>=0;i--)if(g->veg[i].hp)veggie(g->veg[i],g->clock);
    for(int i=0;i<g->nbed;i++)if(g->flies&(1<<i))firefly(g->bed[i],g->clock+i*9);
    if(!g->relax)for(int i=g->n-1;i>=0;i--){
        Veg v=g->veg[i];
        if(v.hp&&v.guard)badge(v,g->route==v.guard-1);
    }
    if(living(g)){
        Veg v=g->veg[g->target];
        int x=v.x,y=v.y-v.r-11-(g->clock/12)%2;
        if(y<27)y=v.y+v.r+7;
        for(int i=0;i<5;i++)rect(x-4+i,y+i,9-2*i,2,INK);
        for(int i=0;i<3;i++)rect(x-2+i,y+1+i,5-2*i,1,GOLD);
    }
    if(g->ward)oval(g->x,g->y-14,12,14,0x84e7ee);
    hero(g,a);
    if(g->inv&&g->inv<100&&g->clock%10<6&&g->damage)star(g->x+9,g->y-20,4,CREAM);
    for(int i=0;i<24;i++)if(g->arrow[i].life){
        Shot s=g->arrow[i];
        line(s.x,s.y,s.x-3*s.vx,s.y-3*s.vy,INK);star(s.x,s.y,power(g,GIANT)?9:5,INK);
        line(s.x,s.y-1,s.x-3*s.vx,s.y-1-3*s.vy,GOLD);star(s.x,s.y,power(g,GIANT)?8:4,CREAM);
    }
    for(int i=0;i<164;i++)if(g->dust[i].life){
        Speck p=g->dust[i];
        oval(p.x,p.y,p.life>9?2:1,1,p.kind==2?GOLD:i%3?(i%2?PINK:0xffa7a5):CREAM);
    }
    if(living(g))hazards(g);
    hud(g);
    if(g->mode!=PLAY)menu(g);
}
