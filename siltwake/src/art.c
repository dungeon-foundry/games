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
static void background(void) {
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
        if (m==ROCK) {
            int seam=j+wave(i+8,32)/3+wave(i,8)/3;
            int chunk=hash((i+seam/3)/6,seam/4)%6;
            Color c=stone[chunk];
            // Copper in the high east, blue slate below the broken floor.
            if (i>480) c=mix(c,0x844347,i<640 ? (i-480)/2 : 80);
            if (j>330) c=mix(c,0x124966,j<530 ? (j-330)/2 : 100);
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
    for (int i=4;i<=9;i++) {
        int a=x+i*g->dx,b=y+1+i*g->dy;
        disk(a,b,2,INK); disk(a,b,1,i==9 ? MINT : 0x83a1af);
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
    int a=x+(pos==1 ? 5 : 0), b=y+(pos==0 ? 4 : pos==3 ? -4 : 0);
    disk(a,b,5,pos==1 ? GOLD : MINT);
    text(a-2,b-3,(char[]){buttons[pos],0},INK);
    text(x+14,y-3,word,CREAM);
}

static void panel(const Game *g,const char *labels) {
    for (int y=0;y<240;y++) for (int x=0;x<320;x++)
        dot(x,y,mix(screen[y][x],INK,140));
    box(88,62,144,116,INK); box(90,64,140,112,GOLD); box(91,65,138,110,0x17203d);
    for (int x=95;x<=225;x+=130) for (int y=69;y<=171;y+=102) disk(x,y,1,GOLD);
    text(137,75,"SILTWAKE",GOLD);
    if (g->mode==WON) {
        text(125,94,"LIGHTS HOME",MINT);
        for (int i=-1;i<=1;i++) core(160+i*20,115,1);
        if (!g->winDelay) prompt(134,145,1,labels,"AGAIN");
    } else if (g->mode==RETRY) {
        text(115,100,"START NEW DIVE",CREAM);
        prompt(135,123,1,labels,"RETRY");
        prompt(135,148,0,labels,"BACK");
    } else {
        for (int i=0;i<3;i++) {
            int y=97+i*18;
            if (g->choice==i) box(111,y-4,98,15,0x395470);
            for (int j=0;j<5;j++) {
                if (!i) box(122+j,y-1+j,1,9-2*j,MINT);
                if (i==1) { dot(122+j,y,GOLD); dot(122+j,y+6,GOLD); }
                if (i==2) { dot(122+j,y+1+j,PINK); dot(122+j,y+5-j,PINK); }
            }
            if (i==1) { box(121,y+1,1,5,GOLD);box(127,y+1,1,5,GOLD);box(124,y-2,1,5,GOLD); }
            text(139,y,(const char*[]){"RESUME","RETRY","EXIT"}[i],g->choice==i ? GOLD : CREAM);
        }
        prompt(109,158,1,labels,"PICK"); prompt(171,158,0,labels,"BACK");
    }
}

static void chart(const Game *g) {
    box(4,23,66,47,INK);
    box(5,24,64,45,0x405372);
    box(6,25,62,43,0x17203d);
    // Mark the current 160 x 110 view on the same scale as the objectives.
    enum { width=60, height=41 };
    int u=7+px(g)*width/W,v=26+py(g)*height/H;
    for (int i=-1;i<=1;i+=2) for (int j=-1;j<=1;j+=2) {
        int a=u+i*80*width/W,b=v+j*55*height/H;
        if (a<7 || a>66 || b<26 || b>66) continue;
        for (int k=0;k<2;k++) {
            dot(a-i*k,b,0x6683a3);
            dot(a,b-j*k,0x6683a3);
        }
    }
    for (int i=0;i<3;i++) if (!(g->found&(1<<i))) {
        int x=7+cores[i].x*width/W,y=26+cores[i].y*height/H;
        star(x,y,2,PINK); dot(x,y,CREAM);
    }
    int x=7+bell.x*width/W,y=26+bell.y*height/H;
    disk(x,y,2,g->found==7 ? MINT : 0x847b91);
    box(x-3,y+2,7,1,g->found==7 ? CREAM : 0x847b91);
    box(u-1,v-1,3,3,GOLD); dot(u,v,CREAM);
}

void draw(const Game *g,Color pixels[240][320],const char *buttons,int fps) {
    static int ready;
    if (!ready) { background(); ready=1; }
    screen=pixels;
    memcpy(screen,cave,sizeof cave);
    Point cam=camera(g);
    terrain(g,cam);
    int bx=bell.x*2+1+cam.x,by=bell.y*2+1+cam.y;
    int anchor=524*2+1+cam.y;
    if (bx>-24 && bx<344 && by>-4 && anchor<243) {
        if (g->found==7) halo(bx,by,24,MINT);
        ship(bx,by,anchor,g->found==7);
    }
    for (int i=0;i<3;i++) if (!(g->found&(1<<i))) {
        int x=cores[i].x*2+1+cam.x,y=cores[i].y*2+1+cam.y+wave(g->tick/9+i,4)-2;
        if (x<-18 || x>=338 || y<2 || y>=258) continue;
        halo(x,y,18,PINK);core(x,y,1);
        star(x+6,y-6,1+wave(g->tick/6+i,2),CREAM);
    }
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
        Color c=(Color[]){CREAM,MINT,GOLD,0xb08cac}[p->kind];
        if (p->life>14) box(x,y,2,2,c);
        else dot(x,y,c);
    }
    diver(g,cam);
    box(0,0,320,20,INK); box(0,19,320,1,0x425475);
    for (int i=0;i<3;i++) core(13+16*i,10,g->found&(1<<i));
    for (int j=-3;j<=3;j++) dot(58-abs(j),10+j,GOLD);
    disk(70,9,5,GOLD); box(65,9,11,5,GOLD); box(64,14,13,1,CREAM);
    disk(70,10,3,g->found==7 ? MINT : INK);
    prompt(94,10,1,buttons,"BLAST");
    for (int i=0;i<3;i++) box(148+i*3,7,2,5+(i%2)*3,g->jet>0 && g->jet<=12 ? 0x455679 : MINT);
    prompt(168,10,0,buttons,"JET");
    star(213,10,4,CREAM); disk(213,10,2,INK);dot(213,10,GOLD);
    prompt(229,10,3,buttons,"AIM");
    text(274,7,"FPS",MINT);
    char digits[4]=" --";
    if (fps>=0) {
        digits[2]='0'+fps%10;
        if (fps>=10) digits[1]='0'+fps/10%10;
        if (fps>=100) digits[0]='0'+fps/100%10;
    }
    text(297,7,digits,CREAM);
    chart(g);
    if (g->mode!=PLAY) panel(g,buttons);
}
