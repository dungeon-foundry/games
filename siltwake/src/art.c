#include "game.h"
#include <stdlib.h>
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

static int terrain(const Game *g,Point cam) {
    int gold=0;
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
            int hot=wave(i+t+wave(j*3-i+t/2,8),8);
            box(x,y,2,2,above!=LAVA ? 0xffc336 : hot<4 ? 0xfe5021 : 0xd42136);
            if (hot<2 || (noise+t)%31==0) box(x,y,2,1,0xff9a26);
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
        } else if (m==ORE) {
            gold=1;
            int facet=(i+j*2)%5;
            box(x,y,2,2,facet<2 ? 0xf6a30c : 0xffdb14);
            if (above!=ORE || facet==2) box(x,y,2,1,0xfffa99);
            if (below!=ORE || !facet) box(x,y+1,2,1,0xaf570e);
            if ((noise+t/2)%37==0) star(x,y,3,CREAM);
        } else if (m==SAND) {
            int stripe=(j+wave(i,8)/3)%6;
            box(x,y,2,2,above!=SAND ? 0xffe682 : dune[stripe]);
            dot(x+(noise&1),y+((noise>>1)&1),noise%3 ? 0xb65a28 : 0xffda73);
        } else {
            int depth=24+j/5;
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
    return gold;
}

// Clip the whole puff, including its rim, to cells reached by steam.
static void puff(const Game *g,Point cam,int x,int y,int r,Color c) {
    for (int j=-r;j<=r;j++) for (int i=-r;i<=r;i++)
        if (i*i+j*j<=r*r+r/2 && steamAt(g,(x+i-cam.x)/2,(y+j-cam.y)/2,0))
            dot(x+i,y+j,c);
}

static void floats(const Game *g,Point cam) {
    for (int i=0;i<LOGS;i++) {
        Point p=g->logs[i];
        if (!p.x) continue;
        int x=p.x*2+cam.x,y=p.y*2+cam.y;
        if (x<-24 || x>344 || y<12 || y>248) continue;
        int w=HALF_LOG*2;
        box(x-w,y-1,w*2,9,INK);
        box(x-w,y,w*2,7,0x964633);
        box(x-w,y,w*2,2,0xf5ab51);
        box(x-w+1,y+5,w*2-2,2,0x672e33);
        box(x-11,y+3,10,1,0x542639); box(x+3,y+2,9,1,0xe68c47);
        box(x-5,y-4,4,5,0x713538); box(x-6,y-4,4,2,0xffcf70);
        disk(x+w-1,y+3,5,INK); disk(x+w-1,y+3,4,0xffda85);
        disk(x+w-1,y+3,2,0xbb5c35); dot(x+w-1,y+3,GOLD);
        if (g->cell[p.y][p.x]==WATER)
            for (int d=-1;d<=1;d+=2) box(x+d*w-4,y+6,7,1,0xb6fff9);
    }
    for (int i=0;i<VENTS;i++) {
        const Vent *v=&g->vents[i];
        if (!v->life) continue;
        int x=2*v->x+cam.x,y=2*v->y+cam.y,h=2*plume(g,v);
        if (!h || x<-18 || x>338 || y<20 || y>240+h) continue;
        for (int k=0;k<8;k++) {
            int u=(g->tick*2+9*k)%72;
            if (u>=h) continue;
            int a=x+wave(g->tick/2+k*5,8)-4,b=y-u;
            int r=2+u/15;
            puff(g,cam,a,b,r,0x85c7d6); puff(g,cam,a-1,b-1,r-1,0xe9fffa);
            if (u>12) puff(g,cam,a+4,b+2,1,CREAM);
        }
    }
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
    halo(x,y-4,23,0xffaa37);
    box(x-d*8-2,y-2,5,9,MINT);
    for (int i=-1;i<=1;i+=2) {
        int lift=g->grounded && g->vx && ((g->tick/5)&1)==(i>0);
        box(x+i*3-2,y+4-lift,5,4,INK); box(x+i*3-1,y+5-lift,3,2,0xb76136);
    }
    for (int j=0;j<17;j++) for (int i=0;i<15;i++) {
        const char *p=strchr(map,sprite[j][i]);
        if (p) dot(x+(i-7)*d,y+j-11,colors[p-map]);
    }

    static const Point arc[SWING+1]={
        {15,-4},{13,-9},{7,-14},{9,-13},{14,-8},{16,0},{14,8},{15,6},{16,3},{16,0}
    };
    Point a=arc[g->cooldown];
    int u=a.x*g->dx-d*a.y*g->dy,v=a.x*g->dy+d*a.y*g->dx;
    int scale=g->dx && g->dy ? 23 : 16;
    int length=g->cooldown ? REACH*2-2 : 16;
    for (int outline=1;outline>=0;outline--) {
        for (int i=7;i<=length;i++)
            disk(x+i*u/scale,y+i*v/scale,1+outline,outline ? INK : i<9 ? GOLD : 0xba6341);
        for (int i=-9;i<=9;i++) {
            int h=length-i*i/18;
            disk(x+(u*h-v*i)/scale,y+(v*h+u*i)/scale,2-abs(i)/4+outline,
                 outline ? INK : abs(i)<3 ? GOLD : i<0 ? CREAM : MINT);
        }
    }
    if (g->hit.x && g->cooldown>SWING-4) {
        int i=g->hit.x*2+1+cam.x,j=g->hit.y*2+1+cam.y;
        halo(i,j,14,GOLD);
        star(i,j,g->cooldown-SWING+6,CREAM);
    }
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

static void panel(const Game *g,const char *labels) {
    for (int y=0;y<240;y++) for (int x=0;x<320;x++)
        dot(x,y,mix(screen[y][x],INK,140));
    box(52,35,216,170,INK); box(54,37,212,166,GOLD); box(55,38,210,164,0x17203d);
    for (int x=59;x<=261;x+=202) for (int y=42;y<=198;y+=156) disk(x,y,1,GOLD);
    if (g->mode==NEW_WORLD) {
        center(160,55,"NEW WORLD",GOLD);
        center(160,78,"REPLACE THIS CAVE",CREAM);
        center(160,92,"ALL CHANGES WILL BE LOST",PINK);
        for (int i=0;i<2;i++) {
            int x=112+96*i;
            if (g->choice==i) box(x-41,113,82,19,0x395470);
            center(x,119,i ? "REPLACE" : "CANCEL",g->choice==i ? GOLD : CREAM);
        }
        center(160,148,"LEFT OR RIGHT TO CHOOSE",MINT);
        prompt(94,182,1,labels,"SELECT"); prompt(177,182,0,labels,"BACK");
        return;
    }
    if (g->mode==FAILED || g->mode==DISCARD) {
        int failed=g->mode==FAILED;
        center(160,64,failed ? "SAVE FAILED" : "EXIT WITHOUT SAVING",PINK);
        center(160,85,failed ? "CHECK SPACE AND SAVE FILES" : "LOSE UNSAVED CHANGES",CREAM);
        prompt(104,113,1,labels,failed ? "RETRY SAVE" : "EXIT ANYWAY");
        prompt(104,138,0,labels,"CANCEL");
        if (failed) prompt(104,165,2,labels,"LEAVE UNSAVED");
        return;
    }
    center(160,48,"SILTWAKE",GOLD);
    const char *options[]={"RESUME",g->trip.x && atHome(g) ? "RETURN TO DIVE" : "GO HOME",
                           "NEW WORLD","SAVE AND EXIT"};
    for (int i=0;i<4;i++) {
        int y=66+i*17;
        if (g->choice==i) {
            box(77,y-4,164,15,0x395470);
            for (int j=0;j<5;j++) box(83+j,y-1+j,1,9-2*j,GOLD);
        }
        text(96,y,options[i],g->choice==i ? GOLD : CREAM);
    }
    center(160,143,g->saveError ? "SAVE FAILED" : "GOLD IS YOU - MINT IS HOME",g->saveError ? PINK : MINT);
    center(160,156,"HOLD PUMP TO FILL OR POUR",CREAM);
    prompt(94,182,1,labels,"SELECT"); prompt(177,182,0,labels,"BACK");
}

static void chart(const Game *g) {
    enum { STEP=16, COLS=W/STEP, ROWS=H/STEP };
    box(4,23,COLS+6,ROWS+6,INK);
    box(5,24,COLS+4,ROWS+4,0x405372);
    box(6,25,COLS+2,ROWS+2,0x17203d);
    for (int j=0;j<ROWS;j++) for (int i=0;i<COLS;i++) {
        int x=i*STEP+8,y=j*STEP+8,m=g->cell[y][x];
        if (g->cell[y-5][x]==LAVA || g->cell[y+5][x]==LAVA) m=LAVA;
        dot(7+i,26+j,m==WATER ? 0x36bdf5 : m==LAVA ? 0xff5539 :
                     m==ORE ? 0xffed57 : m==SAND ? 0xe59a50 : m==AIR ? 0x54758b : 0x101327);
    }
    int x=7+home.x/STEP,y=26+home.y/STEP;
    box(x-2,y,5,3,MINT); star(x,y,1,MINT);
    int u=7+px(g)/STEP,v=26+py(g)/STEP;
    for (int i=-1;i<=1;i+=2) for (int j=-1;j<=1;j+=2) {
        int a=u+i*5,b=v+j*3;
        if (a<7 || a>=7+COLS || b<26 || b>=26+ROWS) continue;
        dot(a,b,0x99b9d8); dot(a-i,b,0x99b9d8); dot(a,b-j,0x99b9d8);
    }
    box(u-1,v-1,3,3,GOLD); dot(u,v,CREAM);
}

static void hud(const Game *g,const char *buttons,int gold) {
    box(0,0,320,20,INK); box(0,19,320,1,0x425475);
    prompt(17,10,1,buttons,"PICKAXE");
    prompt(97,10,0,buttons,"BOOST");
    prompt(165,10,3,buttons,"AIM");
    prompt(220,10,2,buttons,"PUMP");
    box(266,7,46,6,0x364666);
    box(267,8,44*g->tank/CAPACITY,4,0x45dbff);
    chart(g);
    const char *name=(const char*[]){"CRYSTAL CAVERNS","SUNKEN MINES","BURIED RUINS","MAGMA DEPTHS","THE ABYSS"}[region(py(g))];
    int w=strlen(name)*6;
    box(311-w,24,w+6,13,INK); text(314-w,27,name,MINT);
    const char *s=NULL;
    if (g->saveError) s="SAVE FAILED";
    else if (g->timer) s=g->notice==HEAT ? "HOT - COOL LAVA WITH WATER" : "RETURN BLOCKED - POINT CLEARED";
    else if (g->pumping==1 && g->tank) s="RELEASE PUMP THEN HOLD TO POUR";
    else if (g->pumping==2 && !g->tank) s="RELEASE PUMP TO REFILL";
    else if (gold) s=g->tank ? "WATER MAKES STEAM - RIDE IT UP" : "LOOSE GOLD MELTS INTO MORE LAVA";
    else if (!g->tank && waterInReach(g)) s="HOLD PUMP TO FILL";
    if (s) {
        w=strlen(s)*6;
        box(154-w/2,219,w+12,15,INK);
        center(160,223,s,g->saveError ? PINK : CREAM);
    }
}

void draw(const Game *g,Color pixels[240][320],const char *buttons) {
    static int last=-1;
    int zone=region(py(g));
    if (zone!=last) { background(zone); last=zone; }
    screen=pixels;
    memcpy(screen,cave,sizeof cave);
    Point cam=camera(g);
    int gold=terrain(g,cam);
    if (zone==4) for (int j=0;j<240;j++) for (int i=0;i<320;i++) {
        int r=(i-160)*(i-160)+(j-120)*(j-120);
        int a=r/110;
        dot(i,j,mix(screen[j][i],0x04061b,a>219 ? 219 : a));
    }
    floats(g,cam);
    for (int i=0;i<MOTES;i++) {
        const Mote *p=&g->motes[i];
        if (!p->life) continue;
        int x=p->x/128+cam.x,y=p->y/128+cam.y;
        Color c=(Color[]){CREAM,MINT,GOLD,0xb08cac,INK,0xffeee0,INK,0xffff76}[p->kind];
        if (p->kind==LAVA) puff(g,cam,x,y,2,c);
        else if (p->life>14) box(x,y,2,2,c);
        else dot(x,y,c);
    }
    diver(g,cam); hud(g,buttons,gold);
    if (g->mode!=PLAY) panel(g,buttons);
}
