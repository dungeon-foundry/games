#include "game.h"
#include <stdlib.h>
#include <string.h>

typedef uint32_t Color;
static Color (*screen)[320], cave[5][240][320];
static const Game *clipHose;
enum { INK=0x080d21, CREAM=0xfff7ce, GOLD=0xffc257, MINT=0x77fce0, PINK=0xff5390 };

static void dot(int x,int y,Color c) {
    if ((unsigned)x>=320 || (unsigned)y>=240) return;
    if (clipHose) {
        Point cam=camera(clipHose);
        if (!hoseVisible(clipHose,(x-cam.x)/2,(y-cam.y)/2)) return;
    }
    screen[y][x]=c|0xff000000;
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
    screen=cave[zone];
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

// Interpolate the same 96-cell band in both directions. Use fixed-point
// camera depth for scenery and world row depth for exposed stone.
static int blend(int depth,int *zone) {
    for (int i=0;i<4;i++) {
        int d=depth-(boundaries[i]-48)*SCALE;
        if (d<96*SCALE) {
            *zone=i;
            return d>0 ? d/96 : 0;
        }
    }
    *zone=4;
    return 0;
}

static Color strata(Color c,int zone) {
    static const Color tint[]={0,0xad6647,0x348781,0xb43739,0};
    static const int amount[]={0,57,72,81,0};
    return mix(c,tint[zone],amount[zone]);
}

static void terrain(const Game *g,Point cam) {
    static const Color stone[]={0x201e39,0x2c2646,0x342f50,0x27233f,0x3d3657,0x26243e};
    static const Color dune[]={0x94857a,0xb7a692,0xcabda6,0xb4a38d,0x877970,0xab9a87};
    int t=g->tick/4;
    int left=px(g)-84,top=py(g)-61;
    for (int j=top;j<=py(g)+66;j++) {
        int zone,weight=blend(j*SCALE,&zone);
        for (int i=left;i<=px(g)+84;i++) {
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
                int surface=above!=LAVA && above!=OBSIDIAN;
                box(x,y,2,2,surface ? 0xffc336 : hot<4 ? 0xfe5021 : 0xd42136);
                if (hot<2 || (noise+t)%31==0) box(x,y,2,1,0xff9a26);
                if (surface) {
                    box(x,y,2,1,CREAM);
                    if (noise%4==0) dot(x,y-((t+i)%11),GOLD);
                }
            } else if (m==OIL) {
                int sheen=wave(i+2*j+t/3,16);
                box(x,y,2,2,sheen<3 ? 0x874484 : sheen<6 ? 0x542962 : 0x281638);
                if (above!=OIL) box(x,y,2,1,0xff89c5);
                if (below==WATER) box(x,y+1,2,1,0xa36eff);
            } else if (m==GAS || m==PRIMED) {
                int curl=wave(i+wave(j+t/4,4)+t/3,8);
                box(x,y,2,2,curl<3 ? 0x88cc53 : 0x54894b);
                if (below!=GAS || noise%9==0) box(x,y+1,2,1,0xd4ff79);
                if (below==AIR && i%4==0) dot(x,y+3+curl/3,0xb4f764);
                if (above==GAS && noise%11==0) {
                    disk(x,y,1,0xd4ff79);
                    dot(x,y,0x437147);
                }
            } else if (m==FLAME) {
                int h=above==AIR ? 2+wave(i*3+t,4) : 0;
                box(x,y-h,2,h+2,0xff5523);
                box(x,y-h/2,1,h/2+2,0xffeb68);
            } else if (m==FRAGILE || m==RUBBLE) {
                int crack=(i+j%2)%5==0;
                box(x,y,2,2,crack ? 0x563339 : noise%2 ? 0xb66049 : 0xd98057);
                if (above!=m || !crack) box(x,y,2,1,0xffb67d);
                if (below!=m) dot(x+1,y+1,0x522641);
            } else if (m==ICE) {
                int facet=(i+j/2+wave(i-j,16)/2)%13;
                Color c=facet<3 ? 0x659ddd : facet<8 ? 0x94dafa : 0xbaf5ff;
                if (g->cell[j][i-1]!=ICE || above!=ICE || below!=ICE) c=0xedffff;
                else if (g->cell[j][i+1]!=ICE || !facet) c=0x4168b4;
                box(x,y,2,2,c);
                if (noise%19==0) dot(x+1,y,0xffffff);
                if ((noise+t/3)%503==0) star(x,y,3,0xffffff);
            } else if (m==ROCK || m==CRACK) {
                int seam=j+wave(i+8,32)/3+wave(i,8)/3;
                int chunk=hash((i+seam/3)/6,seam/4)%6;
                Color c=stone[chunk];
                // Copper in the high east, blue slate below the broken floor.
                if (i>480) c=mix(c,0x844347,i<640 ? (i-480)/2 : 80);
                if (j>330) c=mix(c,0x124966,j<530 ? (j-330)/2 : 100);
                c=weight ? mix(strata(c,zone),strata(c,zone+1),weight) : strata(c,zone);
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
            } else if (m==OBSIDIAN) {
                box(x,y,2,2,0x08090e);
                if (above!=OBSIDIAN) box(x,y,2,1,0x363940);
                if (noise%4==0) dot(x+1,y,0x555962);
            } else if (m==ORE) {
                int facet=(i+j*2)%5;
                box(x,y,2,2,facet<2 ? 0xf6a30c : 0xffdb14);
                if (above!=ORE || facet==2) box(x,y,2,1,0xfffa99);
                if (below!=ORE || !facet) box(x,y+1,2,1,0xaf570e);
                if ((noise+t/2)%37==0) star(x,y,3,CREAM);
            } else if (m==SAND) {
                int stripe=(j+wave(i,8)/3)%6;
                box(x,y,2,2,above!=SAND ? 0xe3d8bf : dune[stripe]);
                dot(x+(noise&1),y+((noise>>1)&1),noise%3 ? 0x80736a : 0xd8cbb1);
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

// Clip the whole puff, including its rim, to cells reached by steam.
static void puff(const Game *g,Point cam,int x,int y,int r,Color c) {
    for (int j=-r;j<=r;j++) for (int i=-r;i<=r;i++)
        if (i*i+j*j<=r*r+r/2 && steamAt(g,(x+i-cam.x)/2,(y+j-cam.y)/2,0))
            dot(x+i,y+j,c);
}

// Follow the solver's actual transfers, including new cuts and dry lips.
static void torrents(const Game *g,Point cam) {
    int t=g->tick&65535;
    for (int i=0;i<g->flowCount;i++) {
        Flow f=g->flows[i];
        int x=2*f.x+cam.x,y=2*f.y+cam.y;
        if (f.dx) {
            if (y<-4 || y>240) continue;
            int d=f.dx>0 ? 1 : -1;
            for (int j=(t/2)%9;j<abs(f.dx);j+=9) {
                if (g->cell[f.y][f.x+j*d]!=WATER) continue;
                box(x+2*j*d,y,5,1,0xbaffff);
                dot(x+2*j*d+6*d,y+1,0xffffff);
            }
            continue;
        }
        if (x<-24 || x>344 || y>264 || y+2*f.dy<0) continue;
        for (int j=0;j<f.dy;j++) {
            int v=y+2*j;
            if (v<0 || v>=240 || g->cell[f.y+j][f.x]!=WATER) continue;
            int phase=(j+f.x-t)&31;
            int w=f.dy>60 ? 3+wave(phase,8)/5 : 1;
            box(x-w,v,2*w+2,2,0x178edb);
            box(x-1,v,4,2,phase<9 ? 0xbaffff : 0x4feaff);
            int a=x+wave(phase/3,4)-2;
            if (phase%11<5) box(a,v,1,2,0xffffff);
            if (w>1) {
                int side=phase&8 ? -1 : 1;
                if (phase%8<5) box(x+side*(w-1),v,1,2,0xa0faff);
                if (phase%6==0) dot(x+side*(w+3),v,MINT);
            }
        }
        y+=2*f.dy;
        if (g->cell[f.y+f.dy][f.x]==AIR) continue;
        if (f.dy>40) {
            for (int k=0;k<6;k++) {
                int age=(t+11*k)%32;
                halo(x+(k%2 ? 1 : -1)*(age/3+2),y-age/2,5+age/6,0xc0faff);
            }
        }
        for (int j=-3;j<=3;j++) {
            int h=wave(t/3+3*j,4);
            disk(x+3*j,y-h,3,0x6bdfff);
            disk(x+3*j,y-h-1,2,0xffffff);
        }
    }
    for (int i=0;i<RIVERS;i++) {
        River r=g->rivers[i];
        if (!r.source.x) continue;
        int x=2*r.source.x+cam.x,y=2*r.source.y+cam.y;
        if (abs(x-160)<176 && abs(y-120)<136) {
            halo(x,y,16,0x28dfff);
            for (int j=-2;j<=2;j++) {
                int h=4+wave(j+t/5,4);
                box(x+3*j-1,y-h,3,h,0x1870bf);
                box(x+3*j-1,y-h,2,h-1,MINT);
                dot(x+3*j,y-h,0xffffff);
            }
        }
        x=2*r.drain.x+cam.x; y=2*r.drain.y+cam.y;
        if (abs(x-160)>186 || abs(y-120)>146) continue;
        disk(x,y,18,0x162664);
        disk(x,y,15,0x020315);
        if (!draining(g,i,px(g),py(g))) continue;
        static const int circle[]={16,15,11,6,0,-6,-11,-15,-16,-15,-11,-6,0,6,11,15};
        for (int k=0;k<3;k++) for (int j=5;j<22;j++) {
            int a=(t/3+5*k-j/2)&15;
            disk(x+circle[a]*j/16,y+circle[(a+4)&15]*j/16,j<14 ? 1 : 2,
                 j<11 ? 0x4535a3 : j<19 ? 0x418ee9 : MINT);
        }
    }
}

static void currents(const Game *g,Point cam) {
    for (int i=0;i<SPRINGS;i++) {
        const Spring *s=&g->springs[i];
        if (!s->left || abs(s->x-px(g))>86 || abs(s->y-py(g))>100) continue;
        int x=2*s->x+cam.x,y=2*s->y+cam.y;
        if (g->cell[s->y][s->x]==CRACK) {
            halo(x,y,16,0x24dfff);
            for (int k=0;k<14;k++) {
                int u=x+wave(k,4)-2;
                box(u-2,y-k,5,1,INK);
                box(u-1,y-k,2,1,k%3 ? MINT : 0xffffff);
                if (k>4) dot(x+5-k,y-k,MINT);
            }
            int age=g->tick%42;
            int h=age<22 ? 0 : (age-22)*(age-22)/10;
            int j=0;
            while (j<=h+1 && g->cell[s->y+1+j][s->x]==AIR) j++;
            if (j>h+1) {
                disk(x,y+3+2*h,age<10 ? 1 : 2,0x19baff);
                box(x-1,y+1+2*h,2,3,0xcbffff);
            }
        } else if (s->left<=FALL) {
            for (int j=1;j<80 && g->cell[s->y+j][s->x]==WATER;j++) {
                if ((j-g->tick)%13<4) box(x,y+j*2,2,2,0xdfffff);
            }
        }
    }
    for (int i=0;i<g->jetCount;i++) {
        Jet j=g->jets[i];
        int d=j.dx>0 ? 1 : -1;
        for (int k=1;k<=abs(j.dx);k++) {
            int a=j.x+d*k;
            if (g->cell[j.y][a]>=SAND) break;
            int x=2*a+cam.x,y=2*j.y+cam.y;
            box(x,y,2,2,0x1999ed);
            box(x,y,2,1,(k+j.y-g->tick*2)%11<4 ? 0xe7ffff : 0x58eaff);
        }
    }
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

static Color fluidColor(int m) { return m==LAVA ? 0xff6329 : 0x24dfff; }

static void stopped(int x,int y) {
    disk(x,y,8,INK); disk(x,y,6,PINK); disk(x,y,4,INK);
    for (int i=-4;i<=4;i++) box(x+i-1,y+i-1,3,3,CREAM);
}

static void hose(const Game *g,Point cam,int x,int y) {
    int u=g->dx,v=g->dy;
    // A fading jet stays where the transfer happened, even during boost.
    if (g->pulse) {
        if (!g->trail.x) return;
        x=2*g->origin.x+1+cam.x; y=2*g->origin.y+1+cam.y;
    }
    int nozzleX=x+2*NOZZLE*u,nozzleY=y+2*NOZZLE*v;
    if (g->pulse) {
        int a=2*g->trail.x+1+cam.x,b=2*g->trail.y+1+cam.y;
        int dx=a-nozzleX,dy=b-nozzleY,n=abs(dx)>abs(dy) ? abs(dx) : abs(dy);
        int in=g->pulse>0;
        Color c=fluidColor(g->pulseFluid),light=g->pulseFluid==LAVA ? GOLD : MINT;
        // At arm's length the barrel would cover the pickup or poke through
        // the floor. Draw a short inward arrow between the source and suit.
        if (in && abs(a-x)<=22 && abs(b-y)<=22) {
            int end=(a-x)*u+(b-y)*v;
            int tip=(end+1)*(12-(int)((g->tick-g->pulseStart)%12))/12-7;
            for (int j=-25;j<=25;j++) for (int i=-25;i<=25;i++) {
                int along=i*u+j*v,side=abs(i*v-j*u);
                if (along< -7 || along>end || side>5) continue;
                int edge=abs(along-tip-side);
                dot(x+i,y+j,edge<=1 ? CREAM : edge==2 || side>=4 ? INK : side<2 ? light : c);
            }
            return;
        }
        if (dx*u+dy*v<=0) return;
        halo(a,b,13,c);
        // Dark banks and a bright core remain visible against the source pool.
        for (int r=4;r>=1;r--) for (int i=1;i<=n;i++)
            disk(nozzleX+dx*i/n,nozzleY+dy*i/n,r,r==4 ? INK : r==1 ? light : c);
        for (int i=0;i<6;i++) {
            int t=(g->tick*2+i*11)%64;
            int k=in ? n-t : t;
            if (k<1 || k>n) continue;
            int side=(i%2 ? 1 : -1)*(5+wave(t,4));
            int h=nozzleX+dx*k/n-dy*side/n,j=nozzleY+dy*k/n+dx*side/n;
            disk(h,j,2,INK);
            if (g->pulseFluid==LAVA) star(h,j,2,GOLD);
            else disk(h,j,1,c);
            dot(h,j,CREAM);
        }
        // Moving chevrons point along the transfer, even on a still frame.
        int d=in ? -1 : 1;
        for (int k=6+(int)(in ? 15-(g->tick%16) : g->tick%16);k<=n-3;k+=16) {
            for (int r=2;r>=1;r--) for (int j=-5;j<=5;j++) {
                int i=k-d*abs(j);
                box(nozzleX+(dx*i-dy*j)/n-r,nozzleY+(dy*i+dx*j)/n-r,2*r+1,2*r+1,r==2 ? INK : CREAM);
            }
        }
        disk(a,b,4,INK); disk(a,b,3,c); star(a,b,2,CREAM);
        if (px(g)!=g->origin.x || py(g)!=g->origin.y) return;
    }
    if (g->cooldown) return; // Draw the swinging pick in place of the barrel.
    for (int r=1;r>=0;r--) for (int i=6;i<=11;i++)
        disk(x+u*i,y+v*i,r+(i>=10 ? 4 : 2),r ? INK : i>=10 ? GOLD : 0x90abc7);
    disk(nozzleX,nozzleY,2,INK);
    if (g->pulse) disk(nozzleX,nozzleY,1,fluidColor(g->pulseFluid));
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

    if (g->pumping || g->pulse) {
        clipHose=g;
        hose(g,cam,x,y);
        clipHose=NULL;
        if (g->pumpBlocked && !g->pulse && !g->cooldown) stopped(x+g->dx*21,y+g->dy*21);
        if (!g->cooldown) return;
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

static void center(int x,int y,const char *s,Color color) {
    text(x-3*(int)strlen(s),y,s,color);
}

enum { RESUME, HOME, DIVE, WORLD, SAVE, CANCEL, REPLACE, RETRY, LEAVE,
       PICK, BOOST, SUCK, RELEASE, AIM, MOVE };

static void arrow(int x,int y,int d,Color c) {
    box(x-6,y-1,13,3,c);
    for (int i=0;i<6;i++) box(x+d*(6-i),y-i,1,2*i+1,c);
}

static void icon(int x,int y,int id) {
    switch (id) {
    case RESUME:
        for (int i=0;i<15;i++) box(x-6+i,y-9+i*2/3,1,19-2*(i*2/3),MINT);
        break;
    case HOME:
        box(x-8,y-2,17,12,CREAM); box(x+5,y-9,3,7,GOLD);
        for (int i=0;i<11;i++) box(x-i,y-11+i,2*i+1,3,0xff7944);
        box(x-3,y+3,7,7,INK); dot(x+1,y+6,GOLD);
        break;
    case DIVE:
        for (int i=-12;i<=12;i++) box(x+i,y+5+wave(i,4),1,3,0x24dfff);
        box(x-2,y-11,5,11,GOLD);
        for (int i=0;i<=7;i++) box(x-i,y+5-i,2*i+1,1,CREAM);
        break;
    case WORLD: case REPLACE:
        disk(x-2,y,10,MINT); disk(x-2,y,9,0x357de4);
        box(x-9,y-5,10,5,MINT); box(x-5,y-8,5,14,MINT); box(x+2,y,5,5,MINT);
        if (id==WORLD) {
            disk(x+7,y-6,7,INK);
            box(x+1,y-7,13,3,GOLD); box(x+6,y-12,3,13,GOLD);
        } else for (int i=-8;i<=8;i++) {
            box(x+i-1,y+i-1,3,3,PINK); box(x+i-1,y-i-1,3,3,PINK);
        }
        break;
    case SAVE: case RETRY: case LEAVE:
        box(x-13,y-8,16,17,0x70b8ff); box(x-10,y-8,10,6,CREAM);
        box(x-4,y-8,3,5,INK); box(x-10,y+2,10,7,CREAM);
        if (id==RETRY) {
            disk(x+6,y,8,MINT); disk(x+6,y,5,INK);
            box(x+4,y-9,12,8,INK); arrow(x+7,y-6,1,MINT);
        } else {
            box(x+4,y-10,9,21,GOLD); box(x+4,y-8,7,17,INK);
            arrow(x+7,y,1,CREAM);
            if (id==LEAVE) for (int i=-8;i<=8;i++) box(x-6+i,y-i-1,3,3,PINK);
        }
        break;
    case CANCEL:
        box(x-4,y-5,12,4,MINT); box(x+5,y-4,4,11,MINT); box(x-4,y+5,12,3,MINT);
        arrow(x-4,y-4,-1,MINT);
        break;
    case PICK:
        for (int i=-8;i<=7;i++) box(x+i-1,y-i-1,3,3,GOLD);
        for (int i=-7;i<=7;i++) box(x+4+i-i*i/12,y-5+i+i*i/12,3,3,CREAM);
        break;
    case BOOST:
        for (int i=0;i<7;i++) box(x-i,y-11+i,2*i+1,2,CREAM);
        box(x-4,y-4,9,7,CREAM); box(x-2,y-4,5,4,0x159dda);
        for (int i=0;i<6;i++) box(x-5+i,y+4+i,11-2*i,1,i<3 ? GOLD : 0xff6633);
        break;
    case SUCK: case RELEASE:
        box(x-16,y-6,5,13,GOLD); box(x-17,y-3,6,7,0xa0bdd9);
        arrow(x,y,id==SUCK ? -1 : 1,CREAM);
        disk(x+14,y+2,4,0x24dfff);
        for (int i=0;i<4;i++) box(x+14-i,y-5+i,1+2*i,2,0x24dfff);
        dot(x+13,y+1,CREAM);
        break;
    case AIM:
        disk(x,y,9,MINT); disk(x,y,7,INK);
        for (int i=-1;i<=1;i+=2) {
            box(x+i*8-3,y-1,7,3,CREAM); box(x-1,y+i*8-3,3,7,CREAM);
        }
        disk(x,y,2,GOLD);
        break;
    case MOVE:
        arrow(x-6,y,-1,CREAM); arrow(x+6,y,1,CREAM);
        for (int i=-1;i<=1;i+=2) for (int k=0;k<6;k++) box(x-k,y+i*(12-k),1+2*k,1,CREAM);
        box(x-1,y-9,3,19,CREAM);
        break;
    }
}

static void tile(int x,int y,int id,const char *label,int selected) {
    box(x,y-17,140,35,selected ? CREAM : 0x536889);
    box(x+2,y-15,136,31,selected ? 0x654328 : INK);
    if (selected) arrow(x+9,y,1,GOLD);
    icon(x+32,y,id);
    text(x+50,y-3,label,selected ? GOLD : CREAM);
}

static void panel(const Game *g,const char *labels) {
    for (int y=0;y<240;y++) for (int x=0;x<320;x++)
        dot(x,y,mix(screen[y][x],INK,160));
    box(8,35,304,201,INK); box(10,37,300,197,GOLD); box(11,38,298,195,0x17203d);
    if (g->mode!=PAUSED) {
        int world=g->mode==NEW_WORLD,failed=g->mode==FAILED;
        center(160,50,world ? "NEW WORLD" : failed ? "SAVE FAILED" : "EXIT WITHOUT SAVING",GOLD);
        center(160,70,world ? "REPLACE THIS CAVE AND LOSE ALL PROGRESS" :
               failed ? "CHECK SPACE AND SAVE FILES" : "LOSE UNSAVED CHANGES",CREAM);
        tile(16,122,failed ? RETRY : CANCEL,failed ? "RETRY SAVE" : "CANCEL",!g->choice);
        tile(164,122,world ? REPLACE : LEAVE,
             world ? "REPLACE" : failed ? "LEAVE UNSAVED" : "EXIT ANYWAY",g->choice);
        arrow(151,168,-1,MINT); arrow(169,168,1,MINT);
        return;
    }
    int trip=g->trip.x && atHome(g);
    int choices[]={RESUME,trip ? DIVE : HOME,WORLD,SAVE};
    const char *names[]={"RESUME",trip ? "RETURN TO DIVE" : "GO HOME","NEW WORLD","SAVE AND EXIT"};
    for (int i=0;i<4;i++) tile(15,62+i*43,choices[i],names[i],i==g->choice);
    box(160,45,1,180,0x4c6084);
    int keyboard=labels[0]=='Z';
    int actions[]={PICK,BOOST,SUCK,RELEASE,AIM,MOVE};
    const char *words[]={"MINE","BOOST","SUCK","SPRAY","AIM","MOVE"};
    for (int i=0;i<6;i++) {
        int y=57+i*31;
        if (i<4) {
            int pos=(int[]){1,0,2,3}[i];
            int a=186,b=y;
            if (!keyboard) for (int j=0;j<4;j++) {
                int u=186+(int[]){0,10,-10,0}[j],v=y+(int[]){8,0,0,-8}[j];
                disk(u,v,3,0x607a99);
                if (pos==j) { a=u; b=v; }
            }
            disk(a,b,8,GOLD); text(a-2,b-3,(char[]){labels[pos],0},INK);
        } else if (i==4) {
            box(174,y-7,25,15,GOLD); center(187,y-3,keyboard ? "R" : labels[0]=='A' ? "RB" : "R1",INK);
        } else {
            box(176,y-3,21,7,GOLD); box(183,y-10,7,21,GOLD); disk(186,y,2,INK);
        }
        text(211,y-(i<2 ? 9 : 3),words[i],CREAM);
        if (i<2) text(211,y+2,i ? "BACK" : "CONFIRM",MINT);
        icon(278,y,actions[i]);
    }
    if (g->saveError) center(85,217,"SAVE FAILED",PINK);
}

static void chart(const Game *g) {
    enum { STEP=24, COLS=W/STEP, ROWS=H/STEP };
    box(4,4,COLS+6,ROWS+6,INK);
    box(5,5,COLS+4,ROWS+4,0x405372);
    box(6,6,COLS+2,ROWS+2,0x17203d);
    for (int j=0;j<ROWS;j++) for (int i=0;i<COLS;i++) {
        int x=i*STEP+STEP/2,y=j*STEP+STEP/2,m=g->cell[y][x];
        // A pool can be just two cells deep over a ridge. Sample down
        // the middle and across the bottom for narrow gold shelves.
        static const Point samples[]={{0,-5},{0,-3},{0,-1},{0,1},{0,3},{0,5},{0,7},{0,9},
                                      {-8,11},{0,11},{8,11},{-8,0},{8,0},
                                      {-10,-8},{-5,-8},{0,-8},{5,-8},{10,-8}};
        for (unsigned k=0;k<sizeof samples/sizeof samples[0];k++) {
            int sample=g->cell[y+samples[k].y][x+samples[k].x];
            if (sample==LAVA) { m=LAVA; break; }
            if ((m==AIR || m==ROCK) && (sample==ICE || sample==WATER || sample==SAND || sample==ORE ||
                                         sample==OIL || sample==GAS)) m=sample;
        }
        dot(7+i,7+j,m==ICE ? 0xd4faff : m==WATER ? 0x36bdf5 : m==LAVA ? 0xff5539 :
                     m==OIL ? 0xff89c5 : m==GAS ? 0xd4ff79 :
                     m==ORE ? 0xffed57 : m==SAND ? 0xb7a692 : m==AIR ? 0x54758b : 0x101327);
    }
    for (int i=0;i<g->flowCount;i++) {
        Flow f=g->flows[i];
        for (int j=0;j<f.dy;j+=STEP) dot(7+f.x/STEP,7+(f.y+j)/STEP,0x36bdf5);
    }
    int x=7+home.x/STEP,y=7+home.y/STEP;
    box(x-2,y-1,5,4,MINT);
    int u=7+px(g)/STEP,v=7+py(g)/STEP;
    for (int i=-1;i<=1;i+=2) for (int j=-1;j<=1;j+=2) {
        int a=u+i*3,b=v+j*2;
        if (a<7 || a>=7+COLS || b<7 || b>=7+ROWS) continue;
        dot(a,b,0x99b9d8); dot(a-i,b,0x99b9d8); dot(a,b-j,0x99b9d8);
    }
    box(u-1,v-1,3,3,GOLD); dot(u,v,CREAM);
}

static void gauge(const Game *g) {
    // One scene pixel per sprite pixel, with a three-pixel top and right margin.
    static const char *drop[]={
        ".....o.....",".....o.....","....ooo....","....ooo....",
        "...ooooo...","..ooooooo..",".oowoooooo.",".owwoooooo.",
        ".owooooooo.",".ooooooooo.","..ooooooo..","...ooooo..."};
    static const char *flame[]={
        "......o....",".....oo....","....ooo....",".o..oooo...",
        ".oo.oooo..o",".ooooooo.oo","ooooowooooo","oooowwooooo",
        "ooowwwwwooo",".oowwwwwoo.",".ooowwwooo.","...ooooo..."};
    box(246,3,71,15,INK);
    Color c=fluidColor(g->fluid);
    if (!g->tank) {
        box(251,5,5,1,CREAM); box(249,7,9,8,CREAM); box(250,8,7,6,INK);
    } else for (int j=0;j<12;j++) for (int i=0;i<11;i++) {
        char p=(g->fluid==LAVA ? flame : drop)[j][i];
        if (p!='.') dot(248+i,4+j,p=='w' ? CREAM : c);
    }
    box(260,5,53,11,CREAM); box(261,6,51,9,INK); box(313,8,2,5,CREAM);
    for (int i=0;i<10;i++) {
        int x=262+i*5,part=g->tank*10-i*CAPACITY;
        box(x,7,4,7,0x293853);
        if (part<=0) continue;
        int w=part>=CAPACITY ? 4 : 1+part*3/CAPACITY;
        box(x,7,w,7,c); box(x,7,w,1,g->fluid==LAVA ? GOLD : MINT);
    }
    box(286,4,1,3,CREAM); box(286,14,1,3,CREAM);
    if (g->tank==CAPACITY) star(313,6,2,CREAM);
    if (g->mode!=PLAY) return;
    if (g->pulse) {
        int d=g->pulse>0 ? 1 : -1;
        box(201,3,45,22,INK);
        arrow(d>0 ? 234 : 212,14,d,CREAM);
        int x=223-d*(12-(int)((g->tick-g->pulseStart)%12));
        disk(x,14,5,fluidColor(g->pulseFluid)); star(x,14,2,CREAM);
    }
    if (g->pumping && g->pumpBlocked) stopped(g->pulse ? 188 : 236,14);
    if (g->saveError) {
        box(121,219,78,15,INK);
        center(160,223,"SAVE FAILED",PINK);
    } else if (g->returnBlocked) {
        box(136,203,48,30,INK);
        icon(150,218,DIVE); stopped(173,218);
    }
}

void draw(const Game *g,Color pixels[240][320],const char *buttons) {
    static int ready;
    if (!ready) {
        for (int i=0;i<5;i++) background(i);
        ready=1;
    }
    screen=pixels;
    int zone,weight=blend(g->y,&zone);
    if (!weight) memcpy(screen,cave[zone],sizeof cave[zone]);
    else for (int j=0;j<240;j++) for (int i=0;i<320;i++)
        dot(i,j,mix(cave[zone][j][i],cave[zone+1][j][i],weight));
    Point cam=camera(g);
    terrain(g,cam);
    int darkness=zone==4 ? 256 : zone==3 ? weight : 0;
    if (darkness) for (int j=0;j<240;j++) for (int i=0;i<320;i++) {
        int a=((i-160)*(i-160)+(j-120)*(j-120))/110;
        dot(i,j,mix(screen[j][i],0x04061b,(a>219 ? 219 : a)*darkness/256));
    }
    torrents(g,cam);
    currents(g,cam);
    floats(g,cam);
    for (int i=0;i<MOTES;i++) {
        const Mote *p=&g->motes[i];
        if (!p->life) continue;
        int x=p->x/128+cam.x,y=p->y/128+cam.y;
        static const Color colors[]={CREAM,MINT,0xd8cbb1,0xb08cac,INK,0xff6329,INK,0xffff76,
            0x555962,0xcfffff,MINT,0xff89c5,0xd4ff79,GOLD,0xffb67d,0xffb67d,0xd4ff79,0xffeee0};
        Color c=colors[p->kind];
        if (p->kind==PUFF) puff(g,cam,x,y,2,c);
        else if (p->kind==FLAME) {
            box(x,y,2,2,0xff5924);
            if (p->life>7) star(x,y,1,CREAM);
        }
        else if (p->life>14) box(x,y,2,2,c);
        else dot(x,y,c);
    }
    diver(g,cam); chart(g);
    if (g->mode!=PLAY) panel(g,buttons);
    gauge(g);
}
