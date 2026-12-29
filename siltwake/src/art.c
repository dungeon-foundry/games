#include "game.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

typedef uint32_t Color;
static Color (*screen)[320], cave[240][320];
enum { INK=0x080d21, CREAM=0xfff7ce, GOLD=0xffc257, MINT=0x77fce0, PINK=0xff5390 };

static void dot(int x,int y,Color c) {
    if ((unsigned)x<320 && (unsigned)y<240) screen[y][x]=c|0xff000000;
}
static void box(int x,int y,int w,int h,Color c) {
    for (int j=0;j<h;j++) for (int i=0;i<w;i++) dot(x+i,y+j,c);
}
static void disk(int x,int y,int r,Color c) {
    for (int j=-r;j<=r;j++) for (int i=-r;i<=r;i++)
        if (i*i+j*j<=r*r+r/2) dot(x+i,y+j,c);
}
static Color mix(Color a,Color b,int weight) {
    unsigned mask=0xff00ff, other=0x00ff00;
    return ((((a&mask)*(256-weight)+(b&mask)*weight)>>8)&mask) |
           ((((a&other)*(256-weight)+(b&other)*weight)>>8)&other);
}
static void halo(int x,int y,int r,Color c) {
    for (int j=-r;j<=r;j++) for (int i=-r;i<=r;i++) {
        int f=r*r-i*i-j*j;
        if (f>0 && (unsigned)(x+i)<320 && (unsigned)(y+j)<240)
            dot(x+i,y+j,mix(screen[y+j][x+i],c,f*f*124/(r*r*r*r)));
    }
}
static unsigned hash(unsigned x,unsigned y) {
    unsigned a=x*471337u+y*65497u;
    a=(a^(a>>13))*0x5bd1e995u;
    return a^(a>>15);
}
static int wave(int t,int size) {
    return abs((t& (size*2-1))-size);
}
static void star(int x,int y,int r,Color c) {
    box(x-r,y,r*2+1,1,c); box(x,y-r,1,2*r+1,c);
}

// Paint the distant wall once. Digging reveals the same submerged ruins.
static void background(int zone) {
    screen=cave;
    for (int y=0;y<240;y++) for (int x=0;x<320;x++) {
        int depth=(y+wave(x,32)/2)/8;
        int ray=(x+y/3)%87;
        Color c=mix(0x25445c,0x101329,depth*6);
        if (ray<13 || (ray>17 && ray<21)) c=mix(c,0x42919c,21);
        dot(x,y,c);
    }
    for (int layer=0;layer<2;layer++) {
        Color c=layer ? 0x101931 : 0x182940;
        for (int x=0;x<320;x++) {
            int t=x+layer*31;
            int roof=25+wave(t,32)+wave(t+4,8)*2;
            int tooth=wave(t+6,16)*2;
            int base=222-wave(t,64)-tooth;
            box(x,0,1,roof-layer*17,c);
            box(x,base+layer*29,1,110,c);
        }
        for (int k=0;k<8;k++) {
            int x=52*k+layer*24,y=75+hash(k,layer)%78+layer*38;
            box(x,y,10,110,c); box(x-3,y,16,5,c);
            box(x-1,y+7,12,2,c);
            for (int j=0;j<4;j++) {
                box(x+2+j*2,y+11,1,76,0x111c34);
                box(x-1,y+20+j*20,12,2,c);
            }
            for (int j=0;j<33;j++) {
                int h=wave(j,16);
                box(x+10+j,y+8,1,3+h*h/18,c);
            }
            for (int i=0;i<42;i++) dot(x+10+i,y+8+7*wave(i,16)/16,c);
        }
    }
    for (int k=0;k<18;k++) {
        int x=hash(k,18)%320,h=20+hash(k,9)%70;
        for (int i=20;i<h;i++) {
            int u=x+wave(i+x,8)/3;
            dot(u,i,0x10182c);
            if (!(i%5)) box(u-2,i,3,2,0x143348);
        }
        dot(x+1,h,0x50cdb9);
    }
    if (zone==1) {
        for (int i=-1;i<5;i++) {
            int x=i*84+18;
            box(x,0,9,240,0x0d1828);
            for (int y=18;y<240;y+=78) {
                box(x,y,84,6,0x0d1828);
                for (int j=0;j<30;j++) box(x+8+j,y+32-j,4,5,0x0d1828);
                box(x+44,y,1,18,0x0d1828);
                halo(x+44,y+18,11,GOLD); box(x+42,y+16,5,5,0xc28341);
            }
        }
    }
    if (zone==2) for (int i=0;i<5;i++) {
        int x=22+73*i,y=88+hash(i,8)%72;
        disk(x,y,27,0x294556); disk(x,y,23,0x121e32);
        for (int j=-3;j<=3;j++) {
            box(x+j*6,y-2,4,4,0x294556);
            box(x-2,y+j*6,4,4,0x294556);
        }
    }
    Color tint=(Color[]){0x293178,0x69382a,0x175548,0x9b282e,0x110c2c}[zone];
    for (int y=0;y<240;y++) for (int x=0;x<320;x++)
        dot(x,y,mix(screen[y][x],tint,zone==3 ? 50+y/3 : zone==4 ? 170 : 48));
    for (int i=0;i<450;i++)
        dot(hash(i,18)%320,hash(93,i)%240,i%5 ? 0x2a4660 : 0x477387);
}

static void terrain(const Game *g,Point cam) {
    static const Color stone[]={0x201e39,0x2c2646,0x342f50,0x27233f,0x3d3657,0x26243e};
    static const Color dune[]={0xd77132,0xf59938,0xffbc47,0xef9336,0xc45c31,0xec8736};
    int t=g->tick/4;
    int left=px(g)-84,top=py(g)-53;
    for (int j=top;j<=py(g)+66;j++) for (int i=left;i<=px(g)+84;i++) {
        int x=2*i+cam.x,y=2*j+cam.y;
        if (i<2 || j<2 || i>=W-2 || j>=H-2) {
            // Continue the strata past the unbreakable rim.
            int seam=j+80+wave(i+8,32)/3+wave(i,8)/3;
            Color c=stone[hash((i+96+seam/3)/6,seam/4)%6];
            box(x,y,2,2,mix(c,INK,seam%5==1 ? 92 : 150));
            if (i>=0 && j>=0 && i<W && j<H && g->cell[j][i]==RIM)
                box(x,y,2,2,INK);
            continue;
        }
        int m=g->cell[j][i];
        if (m==AIR) continue;
        unsigned noise=hash(i,j);
        int above=g->cell[j-1][i],below=g->cell[j+1][i];
        if (m==METAL) {
            box(x,y,2,2,(i+j)%5 ? 0x91503e : 0x643049);
            if (above!=METAL || g->cell[j][i-1]!=METAL) box(x,y,2,1,GOLD);
            if (below!=METAL || g->cell[j][i+1]!=METAL) box(x+1,y+1,1,1,INK);
            if (!(i%5) && !(j%4)) dot(x,y,CREAM);
        } else if (m==LAVA) {
            int hot=wave(i*3+t,8);
            box(x,y,2,2,above!=LAVA ? 0xffc336 : hot<4 ? 0xfe5021 : 0xd42136);
            if (above!=LAVA) {
                box(x,y,2,1,CREAM);
                if (noise%4==0) dot(x,y-((t+i)%11),GOLD);
            }
        } else if (m==ROCK) {
            int seam=j+wave(i+8,32)/3+wave(i,8)/3;
            int chunk=hash((i+seam/3)/6,seam/4)%6;
            Color c=stone[chunk];
            // Copper in the high east, blue slate below the broken floor.
            if (i>480) c=mix(c,0x844347,i<640 ? (i-480)/2 : 80);
            if (j>330) c=mix(c,0x124966,j<530 ? (j-330)/2 : 100);
            if (region(j)==1) c=mix(c,0xad6647,57);
            if (region(j)==2) c=mix(c,0x348781,72);
            if (region(j)==3) c=mix(c,0xb43739,81);
            if (seam%5==1) c=mix(c,0x776284,48);
            if (g->cell[j][i-1]<SAND) c=0x665079;
            if (g->cell[j][i+1]<SAND || below<SAND) c=0x16132d;
            if (above<SAND) c=above==WATER ? 0x367db4 : 0x947193;
            else if (g->cell[j-2][i]<SAND) c=0x6a587b;
            box(x,y,2,2,c);
            if (below==AIR && noise%5==0) {
                box(x,y+2,1,2+noise%5,0x16132d);
            }
            if (above<SAND) {
                box(x,y,2,1,above==WATER ? 0x6bdbed : 0xd4a9aa);
                if (wave(i+j/2,16)<7 && above==AIR) {
                    box(x,y,2,2,0x338688); box(x,y-1,2,1,0x70dbb5);
                    if (noise%4==0) box(x,y-3,1,3,0x58b39b);
                }
            } else if (noise%13==0) box(x,y,2,1,0x605179);
            else if (noise%31==0) dot(x,y,0xc68a8f);
        } else if (m==SAND) {
            int stripe=(j+wave(i,8)/3)%6;
            box(x,y,2,2,above!=SAND ? 0xffe682 : dune[stripe]);
            dot(x+(noise&1),y+((noise>>1)&1),noise%3 ? 0xb65a28 : 0xffda73);
        } else {
            int depth=24+j/4;
            int ray=wave(i*2+j*2/3+t/2,16);
            Color c=mix(0x13c5f1,0x143393,depth);
            if (ray<3 || wave(i*2+j*2/5-t,32)<4) c=mix(c,0x85ffff,32);
            if (above==AIR) c=0x8cfff9;
            if (above==WATER && g->cell[j-2][i]==AIR) c=0x24e6fb;
            box(x,y,2,2,c);
            if (above==AIR) box(x,y,2,1,CREAM);
            else if ((j*2+wave(i*2+t,16)/3+wave(i*2-t,8)/2)%15==0)
                box(x,y,2,1,mix(c,MINT,84));
            if (hash(i,(j+t/2)%H)%106==0) dot(x,y,0xa6fdff);
            if (above==WATER && hash(i,(j+t/2)%H)%195==0) {
                disk(x,y,2,0x66e8f7); disk(x,y,1,c); dot(x-1,y-1,CREAM);
            }
        }
    }
    // Crystal fans grow only on surviving, exposed ledges.
    for (int j=top;j<=py(g)+66;j++) for (int i=left;i<=px(g)+84;i++) {
        if (i<2 || j<2 || i>=W-2 || j>=H-2) continue;
        if (g->cell[j][i]!=ROCK || g->cell[j-1][i]!=AIR || hash(i,j)%11) continue;
        int x=i*2+cam.x,y=j*2+cam.y-1;
        for (int d=-1;d<=1;d++) {
            int h=4+hash(i+d,j)%7;
            for (int k=0;k<h;k++) {
                int a=x+d*(2+k/3);
                box(a-1,y-k,k<h-2 ? 3 : 2,1,0x365985);
                dot(a-1,y-k,k<h-3 ? 0x52a7be : 0x94ffe0);
            }
        }
    }
}

static void core(int x,int y,int lit) {
    disk(x,y,6,INK);
    for (int i=-4;i<=4;i++) {
        int w=4-abs(i);
        box(x-w,y+i,2*w+1,1,lit ? PINK : 0x625373);
        if (lit && w>=2) box(x-w+2,y+i,2*w-3,1,CREAM);
    }
    box(x-2,y-5,5,1,GOLD); box(x-2,y+5,5,1,GOLD);
}
static void ship(int x,int y,int anchor,int open) {
    // Bolt the chain to the back wall under the hanging reservoir.
    box(x-6,anchor-3,13,6,INK);
    box(x-5,anchor-2,11,4,0x985139);
    dot(x-4,anchor-1,GOLD); dot(x+4,anchor-1,GOLD);
    for (int j=anchor;j<y-11;j+=4) {
        box(x-1,j,3,3,0x563e48); dot(x,j+1,INK);
        box(x,j+2,1,3,0xbf8556);
    }
    box(x-4,y-12,9,4,INK);
    disk(x,y,11,INK); box(x-11,y,23,11,INK);
    disk(x,y,9,0xc56a3e); box(x-9,y,19,10,0x985139);
    box(x-7,y-6,2,15,GOLD); box(x+6,y-6,2,15,0x6e3c36);
    box(x-11,y+7,23,3,GOLD); box(x-12,y+10,25,2,INK);
    box(x-5,y-9,11,2,GOLD);
    disk(x,y,6,INK); disk(x,y,5,0xffc258);
    disk(x,y,4,open ? MINT : 0x234364);
    if (!open) { box(x-2,y-2,2,2,0x70bed6); box(x-3,y+1,7,1,0xd38754); }
    else { box(x-4,y,9,8,MINT); star(x,y,3,CREAM); }
    for (int i=-8;i<=8;i+=4) dot(x+i,y+8,0x894435);
}

static void diver(const Game *g,Point cam) {
    static const char *sprite[]={
        "......###......",
        "....##ggg##.##.",
        "...#ywwwyy##ww#",
        "..#ygggggyy#ww#",
        "..#ygb#####gy#.",
        ".##gb#ccccb#y#.",
        ".#yyg#cwttt#y#.",
        ".#byg#ctttt#y#.",
        "..#gb#ttttb#g#.",
        ".##ggb#####gb#.",
        "#g##bggggggb#..",
        "#y##rrrrrrrr#..",
        "#b#btggggtb#...",
        "#g#ytbbggby#...",
        ".##gbtyygyb#...",
        "..##bggggb##...",
        "....######....."};
    static const char map[]="#gywbctr";
    static const Color colors[]={INK,0xdf8736,0xffce56,CREAM,0x884331,0x60ece8,0x113154,0xf84651};
    int x=g->x/128+1+cam.x,y=g->y/128+1+cam.y,d=g->facing;
    Point aim=target(g);
    int tx=aim.x*2+1+cam.x,ty=aim.y*2+1+cam.y;
    halo(x,y-4,23,0xffaa37);
    if (g->gear&PACK) box(x-d*8-2,y-2,5,9,MINT);
    for (int i=0;i<=32;i++) {
        int u=x+(tx-x)*i/32,v=y-3+(ty-y+3)*i/32;
        for (int j=-i/5;j<=i/5;j++) {
            int a=u-j*g->dy,b=v+j*g->dx;
            if ((unsigned)a<320 && (unsigned)b<240) dot(a,b,mix(screen[b][a],GOLD,55-i));
        }
    }
    for (int i=-1;i<=1;i+=2) {
        int lift=g->grounded && g->vx && ((g->tick/5)&1)==(i>0);
        box(x+i*3-2,y+4-lift,5,4,INK); box(x+i*3-1,y+5-lift,3,2,0xb76136);
    }
    for (int j=0;j<17;j++) for (int i=0;i<15;i++) {
        const char *p=strchr(map,sprite[j][i]);
        if (p) dot(x+(i-7)*d,y+j-11,colors[p-map]);
    }
    if (g->gear&SUIT) box(x-5,y+1,11,2,MINT);
    for (int i=4;i<=9;i++) {
        int a=x+i*g->dx,b=y+1+i*g->dy;
        disk(a,b,2,INK); disk(a,b,1,i==9 ? MINT : g->gear&DRILL ? GOLD : 0x83a1af);
    }
    // At the rim the clamped impact can be inside the helmet.
    if (abs(tx-x)<12 && abs(ty-y)<12) return;
    for (int i=0;i<4;i++) {
        int a=(int[]){1,0,-1,0}[i],b=(int[]){0,1,0,-1}[i];
        int r=5+((g->tick/24)&1);
        disk(tx+a*r,ty+b*r,2,INK);
        for (int j=0;j<3;j++) box(tx+a*(r+1-j),ty+b*(r+1-j),1+!a,1+!b,CREAM);
    }
    disk(tx,ty,2,INK); star(tx,ty,1,GOLD);
}

static void text(int x,int y,const char *s,Color color) {
    static const unsigned char glyphs[][5]={
        {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,65,62},
        {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
        {65,65,127,65,65},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
        {127,2,12,2,127},{127,2,12,16,127},{62,65,65,65,62},{127,9,9,9,6},
        {62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
        {63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},
        {3,4,120,4,3},{97,81,73,69,67},
        {62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},
        {24,20,18,127,16},{39,69,69,69,57},{62,73,73,73,50},{1,113,9,5,3},
        {54,73,73,73,54},{38,73,73,73,62},{8,8,8,8,8}};
    for (;*s;s++,x+=6) {
        int k=*s>='A' && *s<='Z' ? *s-'A' :
              *s>='0' && *s<='9' ? 26+*s-'0' : *s=='-' ? 36 : -1;
        if (k<0) continue;
        for (int i=0;i<5;i++) for (int j=0;j<7;j++)
            if (glyphs[k][i]&(1<<j)) dot(x+i,y+j,color);
    }
}

static void prompt(int x,int y,int pos,const char *buttons,const char *word) {
    for (int i=0;i<4;i++) {
        int a=x+(int[]){0,5,-5,0}[i],b=y+(int[]){5,0,0,-5}[i];
        disk(a,b,2,0x475373);
    }
    int a=x+(pos==1 ? 5 : pos==2 ? -5 : 0), b=y+(pos==0 ? 4 : pos==3 ? -4 : 0);
    disk(a,b,5,pos==1 ? GOLD : MINT);
    text(a-2,b-3,(char[]){buttons[pos],0},INK);
    text(x+14,y-3,word,CREAM);
}

static void center(int x,int y,const char *s,Color color) {
    text(x-3*(int)strlen(s),y,s,color);
}

static void gem(int x,int y) {
    for (int j=-4;j<=4;j++) {
        int w=4-abs(j);
        box(x-w-1,y+j,w*2+3,1,INK);
        box(x-w,y+j,w*2+1,1,0x59dee4);
        box(x,y+j,w+1,1,0x4775ca);
    }
    star(x-1,y-1,1,CREAM);
}

static void friend(int x,int y,int t) {
    box(x-4,y,9,8,INK); box(x-3,y,7,6,MINT);
    disk(x,y-3,6,INK); disk(x,y-3,5,0xef7771);
    box(x-4,y-4,9,5,CREAM);
    if (t%53) { box(x-2,y-3,1,2,INK); box(x+2,y-3,1,2,INK); }
    box(x-5,y,8,2,PINK); box(x+4,y-1-wave(t,4),2,5,CREAM);
    dot(x,y-9,GOLD);
}

static void tower(int x,int y,int h,int w,int lit,int t) {
    Color light=lit ? GOLD : 0x264664;
    box(x-w,y-h,2*w+1,h,INK);
    box(x-w+2,y-h,2*w-3,h,0x84454a);
    box(x-w+2,y-h,w,h,0xb06a4f);
    disk(x,y-h,w,INK); disk(x,y-h,w-2,0x208087);
    for (int j=1;j<w-2;j++) {
        dot(x-j/2-2,y-h-j,MINT);
        dot(x+j/2+2,y-h-j,0x115067);
    }
    box(x-w-2,y-h,2*w+5,4,INK); box(x-w-1,y-h,2*w+3,2,GOLD);
    box(x,y-h-w-6,1,8,GOLD);
    for (int i=1;i<10;i++) box(x+i,y-h-w-6+wave(i+t,4)/2,1,5-i/3,PINK);
    for (int j=y-h+6;j<y-5;j+=10) {
        for (int i=x-w+5;i<=x+w-5;i+=7) {
            box(i-2,j-1,5,7,INK); box(i-1,j,3,5,light);
            if (lit) { box(i-1,j,2,3,CREAM); halo(i,j+1,6,GOLD); }
        }
    }
    box(x-w-2,y-3,2*w+5,3,INK); box(x-w-1,y-3,2*w+3,1,GOLD);
}

static void town(const Game *g,Point cam) {
    int x=home.x*2+cam.x,y=128+cam.y,t=g->tick/7;
    if (x<-40 || x>485 || y<-10 || y>305) return;
    int n=__builtin_popcount(g->rescued);
    for (int i=0;i<4;i++) tower(x-118+23*i,y,23+wave(i*5,8),10,n>i,t);
    if (n) {
        box(x-48,y-9,34,2,GOLD);
        for (int i=-48;i<-13;i+=6) box(x+i,y-11,2,12,0x975750);
    }
    if (n>=2) {
        box(x-32,y-29,9,26,0x743c4a);
        box(x-34,y-30,13,3,GOLD);
        for (int i=0;i<4;i++) disk(x-28+wave(i+t,4),y-32-(t+i*6)%24,3,0x91aec1);
    }
    tower(x,y,25,15,n>=3,t);
    for (int i=-16;i<=16;i+=4) box(x+i,y-19,4,6,(i&4) ? PINK : CREAM);
    box(x-5,y-12,11,12,INK); gem(x,y-8);
    for (int i=0;i<n;i++) friend(x-100+24*i+wave(t+i*4,8),y-8,t+i);
    if (n>=4) ship(x-64,y-36,y-58,1);
}

static void machine(const Game *g,int i,Point cam) {
    int x=engine[i].x*2+cam.x,y=engine[i].y*2+cam.y,t=g->tick/6;
    if (x<-85 || x>405 || y<0 || y>400) return;
    int lit=g->engines&(1<<i);
    Color c=lit ? MINT : PINK;
    for (int d=-1;d<=1;d+=2) {
        int a=x+d*48,l=g->level[i][d>0];
        for (int j=y-128;j<y;j+=16) {
            box(a-4,j,10,5,INK); box(a-3,j,8,3,0xc77943);
            dot(a-2,j+1,CREAM); dot(a+2,j+1,GOLD);
        }
        // Turquoise down arrows mark both renewable spring heads.
        int b=x+d*24;
        box(b-9,y-138,19,6,INK); box(b-7,y-137,15,4,lit ? GOLD : MINT);
        if (!lit) for (int k=-5;k<=5;k++) box(b+k,y-119-abs(k)+wave(t,4),1,3,CREAM);
        box(a-4,y-34,9,35,INK);
        for (int k=0;k<LEVEL;k++) box(a-2,y-4-k*4,5,3,lit || k<l ? MINT : 0x4e3e5a);
        if (i==1) {
            int u=x+d*66,v=y-42,on=g->valves&(d<0 ? 1 : 2);
            box(u-7,v+5,15,4,INK);
            for (int j=0;j<=10;j++) box(u-1+(on ? 1 : -1)*j/2,v+5-j,3,2,GOLD);
            disk(u+(on ? 5 : -5),v-5,5,INK); disk(u+(on ? 5 : -5),v-5,4,on ? MINT : PINK);
            if (!on) for (int k=0;k<4;k++) box(u-d*9-d*k*3,v,2,1,GOLD);
        }
        if (i==2) {
            for (int j=0;j<3;j++) {
                int b=x+d*(10+j*10);
                box(b-3,y-66,7,3,INK); box(b-2,y-65,5,2,g->cooled ? MINT : GOLD);
            }
        }
    }
    int level=(g->level[i][0]+g->level[i][1])/2;
    if (!i) {
        int h=lit ? 24 : level*3;
        box(x-2,y-6-h,5,h+9,INK); box(x-1,y-6-h,3,h+8,GOLD);
        box(x-28,y-7-h,57,7,INK); box(x-26,y-6-h,53,4,GOLD);
        for (int j=-24;j<=24;j+=6) box(x+j,y-6-h,2,3,0x975750);
    }
    int r=i==2 ? 17 : 13;
    for (int j=0;j<8;j++) {
        int k=(j+(lit ? t : 0))%8;
        int a=x+(int[]){0,9,13,9,0,-9,-13,-9}[k],b=y+(int[]){-13,-9,0,9,13,9,0,-9}[k];
        box(a-3,b-3,7,7,INK);box(a-2,b-2,5,5,k==t%8 ? CREAM : GOLD);
    }
    disk(x,y,r,INK);disk(x,y,r-2,0xb76840); disk(x,y,r-4,INK);
    halo(x,y,21,c); core(x,y,1);
    if (lit) star(x,y,4,MINT);
    else for (int k=-5;k<=5;k++) box(x+k,y-22-abs(k)+wave(t,4),1,2,c);
}

static void animals(const Game *g,Point cam) {
    int t=g->tick/5;
    for (int i=0;i<BEASTS;i++) {
        if (g->slain&(1<<i)) continue;
        Point p=beast(g,i);
        int x=cam.x+p.x*2,y=cam.y+p.y*2,r=i>=3 ? 15 : 8;
        if (x<-70 || x>390 || y<-32 || y>272) continue;
        int d=((g->tick/3+23*i)%80)<40 ? -1 : 1;
        Color scale=i>=3 ? 0x9454b0 : 0xd54d61;
        for (int j=9;j>=0;j--) {
            int a=x-d*j*r/3,b=y+(wave(t+j,8)-4)*j/5,h=r-j*r/11;
            disk(a,b,h+1,INK); disk(a,b,h,scale);
            disk(a,b+h/3,h/2,0x5b326b);
            disk(a,b-h,2,j%2 ? PINK : GOLD);
        }
        disk(x+d*r/2,y-4,5,INK);disk(x+d*r/2,y-4,4,GOLD);
        disk(x+d*r/2+d,y-4,2,INK);
        box(x-r/2,y+2,r+2,5,INK);
        for (int j=-r/2;j<r/2;j+=4) box(x+j,y+2,2,3,CREAM);
    }
}

static void palace(const Game *g,Point cam) {
    int x=reactor.x*2+cam.x,y=(reactor.y-g->ascent)*2+cam.y,t=g->tick/5;
    if (x<-128 || x>448 || y<-36 || y>333) return;
    int lit=g->engines==7;
    for (int i=-4;i<=4;i++) {
        if (!i) continue;
        int u=x+i*23,h=33+wave(i*5,8)*4;
        tower(u,y+15,h,11,g->engines&(1<<(abs(i)%3)),t+i);
        if (g->ascent) for (int k=0;k<26;k++) {
            int w=(26-k)/5;
            if ((k+t+i)%4) box(u-w,y+26+k+wave(t+i,8),2*w+1,1,k<10 ? CREAM : MINT);
        }
    }
    tower(x,y-8,43,16,lit,t);
    for (int j=0;j<15;j++) {
        int w=111-j*3;
        box(x-w,y+12+j,2*w+1,1,j%5 ? 0x643445 : GOLD);
    }
    disk(x,y,19,INK); disk(x,y,17,GOLD); disk(x,y,15,0x2d4568);
    for (int i=0;i<3;i++) core(x-14+i*14,y+16,g->engines&(1<<i));
    halo(x,y,26,lit ? MINT : PINK);
    ship(x,y,y-15,lit);
}

static void dawn(const Game *g) {
    int top=g->mode==WON ? 240 : (g->ascent-495)*4;
    for (int j=0;j<top && j<240;j++) box(0,j,320,1,mix(0x489cbd,0xffb273,j));
    disk(233,64,28,0xffefac);
    for (int i=0;i<14;i++) {
        int x=(i*89+g->tick/6)%370-25,y=26+(i*43)%109;
        for (int j=-2;j<3;j++) disk(x+j*8,y,10-abs(j)*3,0xffdeb0);
    }
    for (int j=155;j<top && j<240;j++) {
        box(0,j,320,1,mix(0x32bccc,0x10416e,(j-155)*3));
        for (int k=0;k<5;k++) box(hash(k,j)%320,j,4+wave(j,8),1,MINT);
    }
}
static void panel(const Game *g,const char *labels) {
    if (g->mode==WON) {
        box(62,16,196,32,INK); center(160,22,"THE SUNKEN CITY",GOLD);
        center(160,35,"RISES AGAIN",MINT);
        box(68,182,184,42,INK);
        int n=__builtin_popcount(g->rescued);
        for (int i=0;i<n;i++) friend(160+(i*2-n+1)*11,192,g->tick/6+i);
        if (!g->winDelay) { prompt(91,211,1,labels,"PLAY AGAIN"); text(184,208,"START EXIT",CREAM); }
        return;
    }
    for (int y=0;y<240;y++) for (int x=0;x<320;x++)
        dot(x,y,mix(screen[y][x],INK,140));
    box(52,35,216,170,INK); box(54,37,212,166,GOLD); box(55,38,210,164,0x17203d);
    for (int x=59;x<=261;x+=202) for (int y=42;y<=198;y+=156) disk(x,y,1,GOLD);
    if (g->mode==FAILED || g->mode==DISCARD || g->mode==RETRY) {
        int reset=g->mode==RETRY,failed=g->mode==FAILED;
        center(160,64,reset ? "START A NEW DIVE" : failed ? "SAVE FAILED" : "EXIT WITHOUT SAVING",PINK);
        center(160,85,reset ? "ERASE CITY AND GEAR" : failed ? "CHECK SPACE AND SAVE FILES" : "LOSE UNSAVED CHANGES",CREAM);
        prompt(104,113,1,labels,reset ? "ERASE AND PLAY" : failed ? "RETRY SAVE" : "EXIT ANYWAY");
        prompt(104,138,0,labels,"CANCEL");
        if (failed) prompt(104,165,2,labels,"LEAVE UNSAVED");
        return;
    }
    int shop=g->mode==SHOP, shortMenu=!shop && g->pausedFrom==RISING;
    char title[36];
    snprintf(title,sizeof title,"WORKSHOP    %d GEMS",gems(g));
    center(160,48,shop ? title : "THE SUNKEN CITY",GOLD);
    const char *items[]={"PRESSURE SUIT","DRILL","JETPACK","PUMP","SONAR"};
    const char *hints[]={"DIVE BELOW THE RUINS","WIDER FASTER BLASTS","FLY WITHOUT REST",
                         "HOLD TO FILL THEN POUR","MAP CAVES AND GEMS"};
    int x=px(g)-home.x,y=py(g)-home.y;
    const char *options[]={"RESUME",shortMenu ? "SAVE AND EXIT" :
        g->trip.x && x*x+y*y<=324 ? "RETURN TO DIVE" : "GO HOME","NEW DIVE","SAVE AND EXIT"};
    for (int i=0;i<(shop ? 5 : shortMenu ? 2 : 4);i++) {
        int y=66+i*17;
        if (g->choice==i) {
            box(77,y-4,164,15,0x395470);
            for (int j=0;j<5;j++) box(83+j,y-1+j,1,9-2*j,GOLD);
        }
        text(96,y,shop ? items[i] : options[i],g->choice==i ? GOLD : CREAM);
        if (shop) {
            if (g->gear&(1<<i)) text(201,y,"OWN",MINT);
            else { text(205,y,"1",CREAM); gem(219,y+3); }
        }
    }
    if (!shop) for (int i=0;i<3;i++) core(142+i*18,139,g->engines&(1<<i));
    center(160,154,shop ? (!gems(g) && !(g->gear&(1<<g->choice)) ? "DIG BLUE GEMS" : hints[g->choice]) :
           g->saveError ? "SAVE FAILED" : "FILL TANKS TO LIFT THE CITY",MINT);
    prompt(94,182,1,labels,shop ? "BUY" : "PICK"); prompt(177,182,0,labels,"BACK");
}

static void chart(const Game *g) {
    box(4,23,66,47,INK);
    box(5,24,64,45,0x405372);
    box(6,25,62,43,0x17203d);
    for (int j=0;j<41;j++) for (int i=0;i<60;i++) {
        int x=i*16+8,y=j*16+8,m=g->cell[y][x];
        if (g->gear&SONAR) dot(7+i,26+j,m==WATER ? 0x368fc0 : m==LAVA ? GOLD :
                                 m>=SAND ? 0x101327 : 0x456473);
        else if (j==24 && !(i%3)) dot(7+i,26+j,0x715365);
    }
    if (g->gear&SONAR) for (int i=0;i<VEINS;i++) if (!(g->mined&(1<<i))) {
        int x=7+vein[i].x/16,y=26+vein[i].y/16;
        if (i>=VEINS-2) star(x,y,1,0x208ab0);
        dot(x,y,MINT);
    }
    for (int i=0;i<PEOPLE;i++) if (!(g->rescued&(1<<i)))
        box(7+people[i].x/16,26+people[i].y/16,2,2,CREAM);
    box(10,28,5,4,MINT); star(12,28,1,MINT);
    for (int i=0;i<3;i++) {
        int x=7+engine[i].x/16,y=26+engine[i].y/16;
        star(x,y,2,g->engines&(1<<i) ? MINT : PINK); dot(x,y,CREAM);
    }
    int x=7+reactor.x/16,y=26+reactor.y/16;
    disk(x,y,2,g->engines==7 ? MINT : 0x847b91);
    box(x-3,y+2,7,1,g->engines==7 ? CREAM : 0x847b91);
    int u=7+px(g)*60/W,v=26+py(g)*41/H;
    for (int i=-1;i<=1;i+=2) for (int j=-1;j<=1;j+=2) {
        int a=u+i*5,b=v+j*3;
        if (a<7 || a>66 || b<26 || b>66) continue;
        dot(a,b,0x86a2c2); dot(a-i,b,0x86a2c2); dot(a,b-j,0x86a2c2);
    }
    box(u-1,v-1,3,3,GOLD); dot(u,v,CREAM);
}

static const char *hint(const Game *g) {
    if (action(g)==SHOPPING) return "SHOP - BUY GEAR";
    if (action(g)==VALVE_L || action(g)==VALVE_R) return "OPEN SLUICE";
    if (action(g)==REACTOR) return g->engines==7 ? "RAISE CITY" : "FILL THREE ENGINES";
    if (!(g->gear&SUIT) && py(g)>DEPTH-20) return "PAUSE - HOME - BUY SUIT";
    if (!g->loot && abs(px(g)-chest.x)<32 && abs(py(g)-chest.y)<36) return "DRAIN TO OPEN CHEST";
    if (g->timer) return (const char*[]){"","GEM - PAUSE TO GO HOME","FRIEND HOME - ONE GEM",
        "ENGINE AWAKE","HOT - COOL WITH WATER","BITE - BLAST OR BURY","TREASURE - THREE GEMS",
        "MINE BLUE GEMS","GEAR READY","COOLED - DIG THE CRUST","BEAST DOWN","SLUICE OPEN"}[g->notice];
    for (int i=0;i<3;i++) {
        int dy=engine[i].y-py(g);
        if ((g->engines&(1<<i)) || abs(px(g)-engine[i].x)>65 || dy< -24 || dy>95) continue;
        if (i==1 && g->valves!=3) return "OPEN BOTH SIDE LEVERS";
        if (i==2) return g->cooled ? "DIG THROUGH COOLED ROCK" : "SPILL WATER ON LAVA";
        return i==1 ? "FLOOD BOTH HALVES" : "BREAK LAKE FLOOR - FLOAT LIFT";
    }
    if (g->engines==7) return "GREEN BELL - RAISE CITY";
    if (py(g)<126 && !g->mined) return "BLAST BLUE GEMS";
    if (g->gear&PUMP) return g->tank ? "HOLD TO POUR" : "HOLD IN WATER TO FILL";
    return "FLOOD PINK ENGINES";
}

static void hud(const Game *g,const char *buttons,int fps) {
    box(0,0,320,20,INK); box(0,19,320,1,0x425475);
    for (int i=0;i<3;i++) core(12+15*i,10,g->engines&(1<<i));
    char value[24];
    gem(60,10); snprintf(value,sizeof value,"%d",gems(g)); text(68,7,value,CREAM);
    prompt(94,10,1,buttons,"BLAST");
    prompt(146,10,0,buttons,"JET");
    prompt(188,10,3,buttons,"AIM");
    prompt(234,10,2,buttons,"USE");
    text(274,7,"FPS",MINT);
    if (fps<0) text(297,7," --",CREAM);
    else { snprintf(value,sizeof value,"%3d",fps); text(297,7,value,CREAM); }
    chart(g);
    const char *name=(const char*[]){"CRYSTAL CAVERNS","SUNKEN MINES","BURIED RUINS","MAGMA DEPTHS","THE ABYSS"}[region(py(g))];
    int w=strlen(name)*6;
    box(311-w,24,w+6,13,INK); text(314-w,27,name,MINT);
    if (g->gear&PUMP) {
        box(270,40,47,7,INK); box(272,42,43*g->tank/CAPACITY,3,0x45dbff);
    }
    int blocked=g->timer && g->notice==RETURN_BLOCKED;
    const char *s=blocked ? "RETURN BLOCKED - POINT CLEARED" : hint(g);
    if (g->saveError) {
        box(231,52,85,13,INK);
        text(240,55,"SAVE FAILED",PINK);
    }
    int use=!blocked && action(g)!=NONE && (action(g)!=SIPHON || !strncmp(s,"HOLD",4));
    w=strlen(s)*6+(use ? 24 : 0);
    box(154-w/2,216,w+12,21,INK);
    if (use) prompt(171-w/2,226,2,buttons,s);
    else center(160,223,s,CREAM);
}

void draw(const Game *g,Color pixels[240][320],const char *buttons,int fps) {
    static int last=-1;
    int zone=region(py(g));
    if (zone!=last) { background(zone); last=zone; }
    screen=pixels;
    memcpy(screen,cave,sizeof cave);
    Point cam=camera(g);
    int rising=g->mode==RISING || g->ascent || g->mode==WON;
    if (g->ascent>513) dawn(g);
    terrain(g,cam);
    if (zone==4 && !rising) for (int j=0;j<240;j++) for (int i=0;i<320;i++) {
        int r=(i-160)*(i-160)+(j-120)*(j-120);
        int a=r/(g->gear&SONAR ? 110 : 45);
        dot(i,j,mix(screen[j][i],0x04061b,a>219 ? 219 : a));
    }
    if (g->mode==WON) dawn(g);
    if (!rising) {
        town(g,cam);
        for (int i=0;i<3;i++) machine(g,i,cam);
        for (int i=0;i<VEINS;i++) if (!(g->mined&(1<<i))) {
            int x=vein[i].x*2+cam.x,y=vein[i].y*2+cam.y;
            if (x<-12 || x>332 || y<8 || y>252) continue;
            if (i>=VEINS-2 && !(g->gear&SONAR) && (abs(x-160)>40 || abs(y-120)>32)) continue;
            halo(x,y,12,MINT); gem(x,y); star(x+4,y-4,wave(g->tick/7+i,2),CREAM);
        }
        for (int i=0;i<PEOPLE;i++) if (!(g->rescued&(1<<i))) {
            int x=people[i].x*2+cam.x,y=people[i].y*2+cam.y;
            halo(x,y,13,MINT); friend(x,y,g->tick/6);
            star(x,y-15-wave(g->tick/8,4),3,MINT);
        }
        if (!g->loot) {
            int x=chest.x*2+cam.x,y=chest.y*2+cam.y;
            box(x-9,y-6,19,13,INK); box(x-7,y-4,15,9,0xc35d32);
            box(x-8,y-1,17,2,GOLD); gem(x,y);
        }
        animals(g,cam);
    }
    palace(g,cam);
    if (g->cooldown>4) {
        int x=g->hit.x*2+1+cam.x,y=g->hit.y*2+1+cam.y,r=(15-g->cooldown)*2;
        halo(x,y,24,GOLD);
        for (int j=-r;j<=r;j++) for (int i=-r;i<=r;i++) {
            int a=i*i+j*j;
            if (a<=r*r && a>=(r-2)*(r-2)) dot(x+i,y+j,r<13 ? CREAM : 0xff9a41);
        }
    }
    for (int i=0;i<MOTES;i++) {
        const Mote *p=&g->motes[i];
        if (!p->life) continue;
        int x=p->x/128+cam.x,y=p->y/128+cam.y;
        Color c=(Color[]){CREAM,MINT,GOLD,0xb08cac,INK,0xffeee0}[p->kind];
        if (p->kind==LAVA) disk(x,y,2,c);
        else if (p->life>14) box(x,y,2,2,c);
        else dot(x,y,c);
    }
    if (!rising) { diver(g,cam); hud(g,buttons,fps); }
    if (g->mode!=PLAY && g->mode!=RISING) panel(g,buttons);
}
