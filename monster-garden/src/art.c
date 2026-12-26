#include "game.h"
#include <SDL3/SDL.h>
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
#ifdef TEST
int noText;
#endif
void label(int x,int y,const char *s,int scale,uint32_t c){
#ifdef TEST
    if(noText)return;
#endif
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
static void hero(int x,int y,int d,int stride,int clock,int held){
    oval(x,y-1,8,1,INK);
    for(int k=-1;k<=1;k+=2)rect(x+k*(3+stride)-2,y-5,5,5,INK);
    y-=(stride==3);
    oval(x,y-7,7,6,INK);oval(x,y-7,5,4,0x209c99);
    rect(x-3,y-9,6,3,0x58dfc5);
    for(int i=0;i<14;i++)rect(x-i*d,y-11+roundf(1.7*sinf(i*.4+clock*.2)),2,3,0xf4513e);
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
        line(ox-d*2,y-12+i*8,ox-d*(held?6:2),y-12,CREAM);
    }
    rect(ox-2,y-13,4,4,INK);rect(ox-1,y-12,2,2,CREAM);
}
static int blend(int a,int b,int t){
    int c=0;
    for(int k=0;k<24;k+=8)c|=((((a>>k)&255)*(16-t)+((b>>k)&255)*t)/16)<<k;
    return c;
}
static void scene(Game *g){
    int z=g->stage/8,t=g->mode==REST?0:g->clock;
    const int sky1[]={0x6ac9e0,0x378fb7,0xf28964,0x97497a,0x22245e,0x6096d2,0xdf6999,0x342077};
    const int sky2[]={0xffebad,0xbbf6d5,0xffed96,0xffad59,0x6094c6,0xe3f6eb,0xffdba8,0xefa8d6};
    const int hill[]={0x459889,0x1e7887,0xb4694c,0x96436b,0x245683,0x5292b8,0xa03568,0x4c408c};
    const int blooms[]={0xff9461,0x7affdc,0xffd632,0xfc6f43,0xe3d3ff,0xffffff,0xff5979,0xf78aff};
    int night=z==4||z==7;
    // Layered horizon in a small set of indexed colours.
    if(g->mode==REST)rect(0,0,W,20,sky1[z]);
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
#include "pictures.h"
static void veggie(Veg v,int clock){
    static const int colors[]={0xf34c59,0xff8030,0x8ecd3b,0x9951c6,0xff333d,0xc0adff,0xf6af34,0x55c579,
        0xef446a,0x7dc84c,0xfbb42c,0xe73545,0xaa81ec,0x91ecff,0xe7438a,0xff9034};
    int x=v.x,y=v.y,k=v.type,r=v.r,big=r>14;
    int warn=v.age%v.period>v.period-40;
    int c=v.flash?CREAM:v.stun?0x78edff:colors[k];
    int h=r+(k==CARROT||k==CHILI?2:0)-(warn?2:0);
    int w=r+(warn?1:0)-(k==CARROT||k==CHILI?2:0);
    int bob=v.stun?0:roundf(sinf(clock*.13f+v.age*.015f));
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
    if(v.stun){
        for(int i=-1;i<=1;i+=2){
            rect(x+i*(w+1)-1,y-h+2,2,h*2-3,0x67ddff);
            rect(x-w+2,y+i*h,2*w-3,2,0xecffff);
            star(x+i*w,y+i*h,2,CREAM);
        }
        oval(x+w,y-h+2,8,8,INK);seedIcon(x+w,y-h+2,FROST,1);
    }else if(warn){
        int px=x+w+2,py=y-h;
        oval(px,py,8,8,INK);warning(px,py);
    }
}
static void badge(Veg v,int match){
    int x=v.x,y=v.y+v.r,side=x>300?-1:1;
    int dx=v.guard==1?-1:v.guard==2,dy=v.guard==3?-1:v.guard==4;
    panel(x-7-(match&&side<0?11:0),y-7,match?26:15,15,INK);
    arrow(x,y,dx,dy,match?AQUA:GOLD);
    if(match)checkMark(x+11*side,y,AQUA);
}
static void bug(int x,int y){
    for(int d=-1;d<=1;d+=2){
        oval(x+d*5,y-3,5,4,INK);oval(x+d*5,y-3,4,3,CREAM);
    }
    oval(x,y,6,7,INK);oval(x,y,4,5,AQUA);
    rect(x-2,y-2,1,2,INK);rect(x+1,y-2,1,2,INK);
    rect(x-3,y+1,7,1,INK);
    star(x,y+3,1,CREAM);
}
static void firefly(Bed b,int t){
    int y=b.y-36+(int)(2*sinf(t*.09f));
    bug(b.x+b.w/2,y<31?31:y);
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
static void burst(int x,int y,int r){
    for(int i=0;i<16;i++)star(x+r*cosf(i*.393f),y+r*sinf(i*.393f),1+(i%2),i%2?GOLD:CREAM);
}
static void projectile(Shot s,int giant){
    int vertical=fabsf(s.vy)>fabsf(s.vx);
    for(int i=-1;i<=1;i++){
        int x=s.x+i*vertical,y=s.y+i*!vertical;
        line(x,y,x-3*s.vx,y-3*s.vy,i?INK:GOLD);
    }
    if(giant){oval(s.x,s.y,8,8,INK);seedIcon(s.x,s.y,GIANT,1);return;}
    // Turn the outlined arrowhead with the shot, including after a bounce.
    for(int y=-6;y<=6;y++)for(int x=-6;x<=6;x++){
        float along=(x*s.vx+y*s.vy)/5;
        float edge=along+1.5f*fabsf(y*s.vx-x*s.vy)/5;
        if(along>=-3&&edge<=5)dot(s.x+x,s.y+y,along>=-2&&edge<=3?CREAM:INK);
    }
}
static void seedEffects(Game *g){
    for(int k=FORK;k<=ECHO;k++){
        int t=g->bloom[k].life;
        if(!t)continue;
        int x=g->bloom[k].x,y=g->bloom[k].y;
        if(k==BLAST)burst(x,y,(24-t)*42/24);
        if(k==GIANT)continue; // The giant seed is the projectile.
        if(k==FROST)x+=x>285?-14:14;
        if(k==HONEY||k==SHELL||k==ECHO||k==FORK){
            // Follow a jumping player instead of leaving a badge in their path.
            x=g->x;y=g->y-23;
            if(g->y<70)x+=g->x<W/2?31:-31;
            if(g->save.old)x+=g->save.seed==(unsigned)k?-10:10;
        }
        if(k==SPRING)x+=x<160?8:-8;
        x=fminf(309,fmaxf(10,x));y=fminf(202,fmaxf(33,y-16-(24-t)/2));
        oval(x,y,8,8,INK);seedIcon(x,y,k,1);
        if(k==HONEY)heart(x>285?x-15:x+15,y,PINK);
    }
}
static void goalIcon(int x,int y,int k){
    if(k==0||k==3){
        line(x-10,y,x+10,y,CREAM);
        for(int i=-1;i<=1;i++)if(i||k==3){
            int u=x+(k==3?7:5)*i;
            oval(u,y,3,3,PINK);oval(u,y,1,1,CREAM);
        }
    }else if(k==4)flower(x,y,3,GOLD);
    else{
        if(k==1||k==7)arrow(x-4,y,0,-1,AQUA);
        if(k==7)star(x+4,y,4,GOLD);
        else{
            int sign=k==5?-1:1;
            line(x-1,y-3*sign,x+2,y+2*sign,CREAM);line(x+2,y+2*sign,x+7,y-3*sign,CREAM);
            rect(x-2,y+3*sign,10,1,GOLD);
            if(k==6)for(int i=0;i<=2;i++)dot(x-8+2*i,y-3,GOLD);
        }
    }
}
// Draw the first bank in miniature, in the same orientation as the shield.
static void bank(int x,int y,int route){
    if(route==4){arrow(x,y,1,0,CREAM);return;}
    int d=route%2?1:-1;
    if(route<2){
        rect(x+10*d,y-7,2,15,AQUA);
        for(int i=-1;i<=1;i+=2)line(x-9*d,y+6*i,x+9*d,y,CREAM);
        star(x+9*d,y,3,GOLD);
    }else{
        rect(x-12,y+6*d,25,2,AQUA);
        for(int i=-1;i<=1;i+=2)line(x+11*i,y-5*d,x,y+5*d,CREAM);
        star(x,y+5*d,3,GOLD);
    }
}
static void controls(Game *g){
    int guard=g->relax?0:g->veg[g->target].guard,y=229;
    int pad=padHints(g);
    char s[70];
    if(g->error||(g->recovered&&g->tick<250)){
        action(17,y,g->error?DISCARD:SAVE,0);warning(36,y);
        center(178,y-3,g->error==SAVE_LOCKED?lockedHelp:g->error?"SAVE FAILED   RETRYING   PAUSE TO QUIT":
               g->recovered==1?"BACKUP RESTORED":"DAMAGED SAVES   FRESH GARDEN",1,CREAM);
    }else if(g->cleared||(g->toast&&!guard&&!g->held&&!g->flies)){
        flower(71,y,5,PINK);checkMark(91,y,AQUA);
        center(177,y-3,g->toast?"GOLD FLOWER!  TRICK COMPLETE":"IN BLOOM!",1,GOLD);
    }else if(g->flies&&!g->relax&&(!living(g)||(!g->held&&g->tick<130))){
        control(26,y,pad,B);arrow(46,y,0,-1,AQUA);bug(67,y);
        center(191,y-3,"JUMP TO BUGS TO CLEAR THORNS",1,CREAM);
        thorn(295,y,6);line(289,y+6,301,y-6,CREAM);
    }else if(guard||g->held){
        int turn=(guard-1+5-g->route)%5;
        control(14,y,pad,A);
        if(guard&&turn){
            int d=turn<=2?1:-1,n=turn<=2?turn:5-turn;
            rect(29,y,7,1,CREAM);rect(32,y-3,1,7,CREAM);
            for(int i=0;i<n;i++)arrow(45+13*i,y,d,0,GOLD);
            bank(82,y,guard-1);
            snprintf(s,sizeof s,"HOLD %s  TAP %s%s",pad?"A":"Z",d>0?"RIGHT":"LEFT",n==2?" TWICE":"");
        }else{
            if(guard)checkMark(36,y,AQUA);
            else{arrow(32,y,-1,0,AQUA);arrow(46,y,1,0,AQUA);}
            bow(64,y);bank(86,y,g->route);
            snprintf(s,sizeof s,"%s%s   %s",routes[g->route],guard?" MATCH!":"",g->held?"RELEASE":"SHOOT");
        }
        center(179,y-3,s,1,CREAM);
        arrow(270,y,0,-1,AQUA);arrow(284,y,0,1,AQUA);target(303,y);
    }else{
        arrow(12,y,-1,0,AQUA);arrow(26,y,1,0,AQUA);label(36,y-3,"RUN",1,CREAM);
        control(77,y,pad,B);arrow(94,y,0,-1,AQUA);label(103,y-3,"JUMP",1,CREAM);
        control(150,y,pad,A);bow(171,y);label(185,y-3,"SHOOT",1,CREAM);
        control(242,y,pad,START);
        rect(261,y-5,3,11,AQUA);rect(267,y-5,3,11,AQUA);label(278,y-3,"PAUSE",1,CREAM);
    }
}
static void hud(Game *g){
    rect(0,0,320,23,INK);rect(0,220,320,20,INK);
    int z=g->stage/8;
    char s[96];
    int boss=g->veg[0].type>=GIANTVEG&&g->veg[0].hp;
    if(g->comboTime&&g->combo>=2&&g->mode==PLAY){
        snprintf(s,sizeof s,"%d HIT!",g->combo);
        goalIcon(15,6,g->combo>2?3:0);label(30,3,s,1,GOLD);
    }else if(boss){
        label(5,3,bosses[z],1,CREAM);
    }else{
        snprintf(s,sizeof s,"%d-%d %s",z+1,g->stage%8+1,zones[z]);label(5,3,s,1,CREAM);
    }
    if(boss){
        rect(74,4,30,5,0x505675);rect(74,4,g->veg[0].hp*30/g->veg[0].max,5,PINK);
    }
    goalIcon(12,16,goalType(g));
    label(25,13,goals[goalType(g)],1,g->goal>=goalNeed(g)?AQUA:GOLD);
    for(int i=0;i<goalNeed(g);i++)rect(95+i*4,14,3,5,i<g->goal?GOLD:0x515e7b);
    if(g->flies&&!g->relax){
        bug(143,11);snprintf(s,sizeof s,"%d",__builtin_popcount(g->flies));label(157,7,s,1,AQUA);
    }else{
        snprintf(s,sizeof s,"%d/%d",g->wave+1,waveCount(g->stage));center(151,3,s,1,CREAM);
        int n=waveCount(g->stage);
        for(int i=0;i<n;i++)rect(152-3*n+6*i,14,4,4,i<=g->wave?AQUA:0x515e7b);
    }
    for(int i=0;i<2;i++){
        int k=i?g->save.old:g->save.seed,x=185+i*23;
        if(!k)continue;
        int t=g->bloom[k].life;
        oval(x,11,10,10,t||(!i&&g->pickup)?GOLD:0x485c81);oval(x,11,9,9,INK);
        seedIcon(x,11,k,1);
        if(t)star(x+7,5,t/8+1,CREAM);
    }
    if(g->muted)action(229,11,SOUND,0);
    if(g->relax)checkMark(241,10,AQUA);
    for(int i=0;i<5;i++)heart(253+14*i,11,i<g->hearts?PINK:0x505675);
    if(!g->stage&&!g->wave&&!g->shots&&!g->held&&!g->jumps&&g->x==65){
        panel(56,28,208,51,0x293654);
        center(160,34,"MONSTER GARDEN",2,GOLD);
        flower(59,50,6,PINK);flower(261,50,6,AQUA);
        control(79,63,padHints(g),A);bow(101,63);
        line(115,59,157,72,CREAM);line(157,72,203,58,CREAM);rect(139,73,36,2,AQUA);
        star(157,71,4,GOLD);
        int t=g->clock%90;
        oval(114+t,72-abs(t-43)/3,3,3,INK);star(114+t,72-abs(t-43)/3,2,GOLD);
        veggie((Veg){.x=226,.y=65,.base=65,.r=9,.period=300,.hp=1},g->clock);
    }
    if(g->cd)rect(0,219,W*g->cd/26,2,g->queued?AQUA:GOLD);
    if(g->mode==PLAY)controls(g);
}
// A two-second loop on each card. Only the pictures move while choosing.
static void seedPreview(int x,int y,int k,int t){
    panel(x-60,y-26,121,53,INK);
    int p=t*72/120;
    Veg v={.x=x+26,.y=y+4,.base=y+4,.r=10,.period=300,.hp=1};
    if(k!=SPRING&&k!=SHELL)bow(x-47,y);
    if(k==FORK){
        for(int i=-1;i<=1;i++){
            line(x-35,y,x-21,y+10*i,0x546381);
            line(x-21,y+10*i,x+44,y+16*i,0x546381);
            target(x+44,y+16*i);
            if(p<65)arrow(x-21+p,y+(10+p/10)*i,1,0,CREAM);
            else star(x+44,y+16*i,6,GOLD);
        }
    }else if(k==SPRING){
        rect(x-52,y-20,105,3,AQUA);rect(x-52,y+18,105,3,AQUA);
        for(int i=0;i<4;i++){
            int a=x-48+i*24,h=i%2?16:-16;
            line(a,y+h,a+24,y-h,CREAM);
            star(a,y+h,3,GOLD);
        }
        target(x+48,y-15);
        if(t<96)star(x-48+t,y+16-abs(t%48-24)*32/24,5,GOLD);
        else star(x+48,y-15,7,GOLD);
    }else if(k==FROST){
        v.type=BEET;v.hp=2;
        if(t<50){v.x+=10-t/5;arrow(x-30+t,y,1,0,CREAM);}
        else{v.stun=1;v.hp=1;}
        veggie(v,t);
        if(v.stun)seedIcon(x-9,y-1,FROST,2);
    }else if(k==BLAST){
        for(int i=-1;i<=1;i++){
            v.x=x+12+24*i;
            v.y=v.base=y+(i?9:-6);
            v.r=8;v.flash=t>72;
            if(t<50||(i&&t<84))veggie(v,t);
            else if(i)star(v.x,v.y,5,GOLD);
        }
        if(t<50)arrow(x-31+t*4/5,y-t/8,1,0,CREAM);
        else{
            if(t<88)burst(x+12,y,(t-50)*23/38);
            seedIcon(x+11,y-3,BLAST,2);
        }
    }else if(k==SHELL){
        hero(x-29,y+14,1,0,t,0);
        seedIcon(x-3,y-1,SHELL,2);
        heart(x-47,y-10,PINK);
        if(t<56)thorn(x+48-t*4/7,y,7);
        else{
            if(t<82)burst(x+16,y,(t-56)*15/26);
            checkMark(x+39,y,AQUA);
        }
    }else if(k==HONEY){
        for(int i=0;i<2;i++){
            v.x=x-16+i*25;v.r=8;
            veggie(v,t);
            if(p>=16+25*i)checkMark(v.x,y+16,AQUA);
        }
        if(p<50)arrow(x-32+p,y,1,0,CREAM);
        heart(x+42,y,p>=41?PINK:0x536583);
        if(p>=41){star(x+36,y-10,3,GOLD);star(x+48,y+8,2,GOLD);}
    }else if(k==GIANT){
        for(int i=-1;i<=1;i+=2)target(x+41,y+i*11);
        line(x-32,y,x+41,y,0x546381);
        if(t<96)seedIcon(x-30+t*7/10,y-1,GIANT,2);
        else for(int i=-1;i<=1;i+=2)star(x+41,y+i*11,6,GOLD);
    }else{
        target(x+46,y);
        line(x-34,y,x+39,y,0x546381);
        for(int i=0;i<2;i++){
            int u=t-i*30;
            if(u>=0&&u<80)arrow(x-34+u,y,1,0,i?seedColor[ECHO]:CREAM);
            if(u>=80&&u<94)star(x+46,y,6,GOLD);
        }
    }
}
static void seedCards(Game *g){
    static const char *names[]={"","THREE","BOUNCE","ICE","BOOM","BLOCK","HEAL","BIG","ECHO"};
    int t=g->clock;
    for(int i=0;i<2;i++){
        int x=83+154*i,k=g->offers[i],sel=g->menu==i;
        int y=sel?26:31,c=seedColor[k];
        panel(x-73,y+3,147,153,INK);
        panel(x-73,y,147,153,sel?GOLD:0x8799b9);
        if(sel){
            rect(x-67,y+1,135,2,CREAM);
            int top=y-24+abs(t%40-20)/6;
            rect(x-7,top,15,12,INK);
            for(int j=0;j<14;j++)rect(x-14+j,top+8+j,29-2*j,2,INK);
            rect(x-5,top+2,11,9,GOLD);rect(x-5,top+2,11,2,CREAM);
            for(int j=0;j<10;j++)rect(x-10+j,top+10+j,21-2*j,1,GOLD);
        }
        int inset=sel?6:3;
        panel(x-73+inset,y+inset,147-inset*2,153-inset*2,blend(0x202c58,c,sel?4:2));
        oval(x,y+38,28,28,blend(INK,c,7));oval(x,y+38,26,26,INK);
        seedIcon(x-1,y+37,k,3);
        for(int d=-1;d<=1;d+=2){
            star(x+d*43,y+38+d*7,4,c);star(x+d*52,y+38-d*4,2,CREAM);
        }
        center(x,y+70,names[k],2,CREAM);
        seedPreview(x,y+116,k,t);
    }
    if(g->goal>=goalNeed(g))flower(160,13,6,GOLD);
    int pad=padHints(g);
    if(g->muted)action(14,12,SOUND,0);
    panel(254,1,64,22,INK);
    control(266,12,pad,BACK);action(286,12,SAVE,0);doorway(306,12);
    rect(0,191,W,49,INK);rect(0,191,W,2,0x596f91);
    int y=216;
    arrow(pad?23:49,y,-1,0,GOLD);arrow(pad?110:84,y,1,0,GOLD);
    rect(132,y-14,1,29,0x526989);
    if(pad){
        rect(44,y-12,9,25,CREAM);rect(36,y-4,25,9,CREAM);
        for(int i=-1;i<=1;i+=2)for(int j=0;j<3;j++)rect(48+i*(9-j),y-j,1,2*j+1,INK);
        oval(84,y,13,13,0x526989);oval(84,y,11,11,INK);oval(84,y-2,8,8,CREAM);
        oval(84,y-2,6,6,0x809bbc);
        for(int i=0;i<3;i++){
            int u=i==1?154:167,v=y+(i-1)*13;
            oval(u,v,6,6,0x4d6081);center(u,v-3,i==0?"X":i==1?"Y":"B",1,CREAM);
        }
    }
    oval(185,y,13,13,GOLD);center(185,y-7,pad?"A":"Z",2,INK);
    checkMark(211,y,AQUA);
    seedIcon(239,y-1,g->offers[g->menu],2);
    if(g->save.seed){
        rect(260,y-1,11,3,CREAM);rect(264,y-5,3,11,CREAM);
        seedIcon(290,y-1,g->save.seed,2);
    }
    if(g->error){
        rect(0,185,W,12,INK);center(160,187,g->error==SAVE_LOCKED?lockedHelp:"SAVE FAILED",1,PINK);
    }
}
static void choice(int x,int y,int pad,int key,int icon,const char *s,int c){
    control(x,y,pad,key);action(x+24,y,icon,0);
    if(icon==SAVE||icon==DISCARD){doorway(x+44,y);x+=18;}
    label(x+41,y-3,s,1,c);
}
static void guide(Game *g){
    const char *names[]={"MOVE","JUMP","DROP","TARGET","HOLD / BANK","RELEASE"};
    for(int i=0;i<6;i++){
        int y=66+i*21;
        if(i==0){arrow(169,y,-1,0,AQUA);arrow(186,y,1,0,AQUA);}
        if(i==1||i==2){
            control(169,y,padHints(g),B);arrow(191,y,0,i==1?-1:1,AQUA);
            rect(184,y+(i==1?7:-7),15,2,GOLD);
        }
        if(i==3){arrow(161,y,0,-1,AQUA);arrow(177,y,0,1,AQUA);target(195,y);}
        if(i==4){control(159,y,padHints(g),A);arrow(179,y,-1,0,GOLD);arrow(192,y,1,0,GOLD);}
        if(i==5){bow(163,y);bank(189,y,g->route);}
        label(209,y-3,names[i],1,CREAM);
    }
}
static void menu(Game *g){
    char s[96];
    int pad=padHints(g);
    for(int j=23;j<220;j++)for(int i=0;i<320;i++)pixels[j][i]=0xff000000|blend(pixels[j][i],INK,10);
    panel(16,26,288,190,0x293654);
    if(g->exitPrompt){
        int discard=g->exitPrompt==EXIT_CONFIRM;
        center(160,44,discard?"QUIT WITHOUT SAVING?":"SAVE FAILED",2,PINK);
        warning(138,78);action(160,78,DISCARD,0);warning(182,78);
        center(160,97,discard?"NEW PROGRESS WILL BE LOST":"LATEST PROGRESS IS NOT SAVED",1,CREAM);
        if(g->error==SAVE_LOCKED)center(160,109,"RESTORE FILE ACCESS THEN REOPEN",1,AQUA);
        if(!discard)choice(53,125,pad,A,SAVE,"RETRY SAVE + QUIT",GOLD);
        choice(53,151,pad,B,RETURN,"CANCEL",CREAM);
        choice(53,181,pad,discard?A:BACK,DISCARD,discard?"QUIT WITHOUT SAVE":pad?"SELECT   EXIT OPTIONS":"EXIT OPTIONS",PINK);
    }else if(g->mode==PAUSE){
        center(160,35,"PAUSED",2,GOLD);
        const char *opts[]={"RESUME",g->relax?"RELAXED ON":"RELAXED OFF",g->muted?"SOUND OFF":"SOUND ON","RETRY WAVE","GARDEN MAP","SAVE QUIT"};
        for(int i=0;i<6;i++){
            int y=66+i*21;
            if(g->menu==i){panel(27,y-10,116,21,GOLD);arrow(37,y,1,0,INK);}
            action(55,y,i,i==EASY?g->relax:!g->muted);
            if(i==SAVE)doorway(74,y);
            label(i==SAVE?86:69,y-3,opts[i],1,g->menu==i?INK:CREAM);
        }
        guide(g);
        arrow(40,197,0,-1,AQUA);arrow(54,197,0,1,AQUA);
        control(91,197,pad,A);checkMark(110,197,AQUA);label(121,194,"PICK",1,CREAM);
        control(209,197,pad,B);arrow(229,197,-1,0,GOLD);label(244,194,"BACK",1,CREAM);
    }else if(g->mode==MAP){
        center(160,37,"GARDEN MAP",2,GOLD);
        for(int i=0;i<STAGES;i++){
            int x=65+i%8*27,y=67+i/8*14;
            if(i==g->menu){panel(x-12,y-6,25,14,GOLD);arrow(x-7,y,1,0,INK);}
            if(medal(g,i))flower(x,y,3,PINK);
            else if(i<=(int)g->save.unlocked)oval(x,y,3,3,i==g->menu?INK:AQUA);
            else rect(x-1,y-1,3,3,0x536583);
        }
        int k=g->menu;
        snprintf(s,sizeof s,"%d-%d   %s   %s",k/8+1,k%8+1,zones[k/8],plots[k%8]);center(160,179,s,1,CREAM);
        choice(44,199,pad,A,RETRY,"RESTART PLOT",GOLD);choice(198,199,pad,B,RETURN,"BACK",CREAM);
    }else if(g->mode==DOWN){
        center(160,50,"TRY AGAIN",2,GOLD);flower(160,100,14,PINK);
        choice(69,145,pad,A,RETRY,"RETRY WAVE",CREAM);
        choice(69,176,pad,BACK,SAVE,pad?"SELECT   SAVE + QUIT":"SAVE + QUIT",AQUA);
    }else{
        center(160,46,"ALL IN BLOOM!",2,GOLD);
        for(int i=0;i<8;i++)flower(52+i*31,104+sin(i*1.6)*11,9,i%2?AQUA:PINK);
        int n=0;for(int i=0;i<64;i++)n+=medal(g,i);
        snprintf(s,sizeof s,"64 GARDENS   %d GOLD FLOWERS",n);center(160,148,s,1,CREAM);
        choice(48,182,pad,A,PLOT,"MAP",GOLD);choice(160,182,pad,START,SAVE,pad?"START QUIT":"QUIT",CREAM);
    }
    rect(0,220,320,20,INK);
    if(g->error){warning(19,230);center(169,227,g->error==SAVE_LOCKED?lockedHelp:"SAVE FAILED",1,PINK);}
    else if(g->mode==PAUSE)center(160,227,g->menu==1?"RELAXED   SAFE HEART   SKIP SHIELDS + BUGS":"MATCH THE SHIELD ARROW TO THE FIRST BOUNCE",1,AQUA);
    else center(160,227,"M O N S T E R   G A R D E N",1,AQUA);
}
void draw(Game *g){
    scene(g);
    if(g->mode==REST&&!g->exitPrompt){seedCards(g);return;}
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
    if(g->ward){
        oval(g->x,g->y-14,14,16,0x84e7ee);oval(g->x,g->y-14,12,14,0x488dc3);
    }
    int stride=g->ground?(fabsf(g->vx)>.6?((g->clock/5)%2)*3:0):3;
    hero(g->x,g->y,a.vx>0?1:-1,stride,g->clock,g->held);
    if(g->ward){
        int x=g->x+(g->x>285?-12:12),y=g->y-5;
        oval(x,y,8,8,INK);seedIcon(x,y,SHELL,1);
    }
    if(g->inv&&g->inv<100&&g->clock%10<6&&g->damage)star(g->x+9,g->y-20,4,CREAM);
    for(int i=0;i<24;i++)if(g->arrow[i].life)projectile(g->arrow[i],power(g,GIANT));
    for(int i=0;i<164;i++)if(g->dust[i].life){
        Speck p=g->dust[i];
        oval(p.x,p.y,p.life>9?2:1,1,p.kind==2?GOLD:i%3?(i%2?PINK:0xffa7a5):CREAM);
    }
    seedEffects(g);
    if(g->pickup){
        int x=g->x,y=g->y-67+g->pickup/3;
        oval(x,y,17,17,GOLD);oval(x,y,15,15,INK);
        seedIcon(x-1,y-1,g->save.seed,2);
        star(x-21,y+6,3,CREAM);star(x+21,y-6,3,CREAM);
    }
    if(living(g))hazards(g);
    hud(g);
    if(g->mode!=PLAY)menu(g);
}
