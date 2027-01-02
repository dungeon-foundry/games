#include "game.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef uint32_t Color;
static Color (*screen)[320], cave[5][240][320];
enum { INK=0x080d21, CREAM=0xfff7ce, GOLD=0xffc257, MINT=0x77fce0, PINK=0xff5390 };

static void dot(int x,int y,Color c) {
    if ((unsigned)x>=320 || (unsigned)y>=240) return;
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

// Ease to the cave at both ends of a band. The opening stays anchored
// to the world while mountains and clouds move with parallax.
static int daylight(int distance,int width) {
    if (distance<=0) return 0;
    if (distance>=width) return 256;
    int t=distance*256/width;
    return t*t*(768-2*t)/65536;
}

static void sky(const Game *g,Point cam) {
    int a=2*WEST+cam.x,b=2*EAST+cam.x,base=2*GROUND+cam.y;
    int bottom=base+88;
    if (b<=0 || a>=320 || bottom<=0) return;
    if (a<0) a=0;
    if (b>320) b=320;
    int horizon=94+(base-120)/3;
    int sun=76+(2*(g->home.x+17)+cam.x-160)/8;
    for (int j=0;j<bottom && j<240;j++) {
        int f=j-horizon+100;
        Color c=mix(0x398bdc,0xa2f4fc,f<0 ? 0 : f>100 ? 250 : f/4*10);
        box(a,j,b-a,1,c);
    }
    int y=horizon-56;
    disk(sun,y,23,0x93e7f9); disk(sun,y,19,0xffe98d); disk(sun,y,16,0xfffbd1);
    for (int i=0;i<6;i++) {
        int x=(i*89+cam.x/7+640)%500-70;
        int v=horizon-31-(int)(hash(i,8)%51);
        for (int j=0;j<5;j++) {
            int r=5+hash(i,j)%8;
            disk(x+10*j,v-r/2,r,0xfff9db);
        }
        box(x-6,v,57,4,0xd4faff);
        box(x-14,v+4,39,2,0xd4faff);
    }
    for (int i=0;i<3;i++) {
        int x=sun+36+10*i,v=horizon-58+i*4-i*i*3;
        for (int k=-4;k<=4;k++) dot(x+k,v-abs(k)/2,0x375692);
    }
    for (int x=a;x<b;x++) {
        int u=x-cam.x/5;
        int peak=horizon-32+wave(u,64)/2+wave(u+5,16)/2+wave(u,4)/2;
        int hills=horizon+6+wave(x-cam.x/3,32)/2+wave(u,8)/2;
        int woods=horizon+26+wave(x-cam.x/2,32)/3;
        Color face=wave(u+12,64)>wave(u,64) ? 0x7dbad9 : 0x6199c4;
        for (int j=peak<0 ? 0 : peak;j<bottom && j<240;j++) {
            Color c=j>=woods ? 0x23667a : j>=hills ? 0x4097a4 :
                j<horizon-18+wave(u,8) ? 0xd9fbff : face;
            dot(x,j,c);
        }
    }
    for (int x=a;x<b;x++) if (!((x-cam.x/2)%9)) {
        int h=9+hash(x-cam.x/2,4)%19;
        int foot=horizon+31+wave(x-cam.x/2,32)/3;
        for (int j=0;j<h;j++) {
            int w=j/5+j%6/3;
            box(x-w,foot-h+j,2*w+1,1,0x23667a);
        }
    }
    // Stay lit between pulses, even with an empty basin.
    Piece vent=swingPiece(g,g->count+VOLCANO);
    if (vent.x && !vent.state && (g->cell[vent.y][vent.x]==AIR || g->cell[vent.y][vent.x]==LAVA)) {
        int x=2*vent.x+cam.x,v=2*vent.y+cam.y;
        for (int k=0;k<8;k++) {
            int age=(g->tick/3+7*k)%56;
            int u=x-age/4+wave(age,8)-4,r=4+age/6;
            disk(u,v-age,r,age>30 ? 0xb59bb0 : 0x755979);
            disk(u-2,v-age-2,r-2,age>30 ? 0xdfbcc0 : 0xa57988);
        }
        for (int k=0;k<15;k++) {
            int t=(g->tick+13*k)%38;
            box(x+(k-7)*t/10,v-t*(38-t)/14,2,3,k%2 ? GOLD : 0xff5023);
        }
    }
    // Blend the whole backdrop, including exposed sky below an overhang.
    // Use the real banks, not the clipped screen edges, for the side fade.
    for (int j=0;j<240;j++) {
        if (j>=bottom) {
            memcpy(screen[j],cave[0][j],sizeof *screen);
            continue;
        }
        if (a) memcpy(screen[j],cave[0][j],a*sizeof(Color));
        if (b<320) memcpy(screen[j]+b,cave[0][j]+b,(320-b)*sizeof(Color));
        int bank=wave(j-cam.y,32)/4;
        for (int x=a;x<b;x++) {
            int u=x-cam.x;
            int side=u-2*WEST;
            if (2*EAST-1-u<side) side=2*EAST-1-u;
            int light=daylight(side-bank,48);
            int depth=bottom-j-wave(u,32)/3;
            if (depth<96) light=light*daylight(depth,96)/256;
            if (light<256) dot(x,j,mix(cave[0][j][x],screen[j][x],light));
        }
    }
}

static void terrain(const Game *g,Point cam) {
    static const Color stone[]={0x201e39,0x2c2646,0x342f50,0x27233f,0x3d3657,0x26243e};
    static const Color dune[]={0x94857a,0xb7a692,0xcabda6,0xb4a38d,0x877970,0xab9a87};
    int t=g->tick/4;
    int left=(160-cam.x)/2-84,top=(120-cam.y)/2-61;
    for (int j=top;j<=top+127;j++) {
        int zone,weight=blend(j*SCALE,&zone);
        for (int i=left;i<=left+168;i++) {
            int x=2*i+cam.x,y=2*j+cam.y;
            if (i<2 || j<2 || i>=W-2 || j>=H-2) {
                if (j<2 && i>=WEST && i<EAST) {
                    if (j==1 && g->mode==BUILD) box(x,y,2,1,CREAM);
                    continue;
                }
                // Continue the strata past the unbreakable rim.
                int seam=j+80+wave(i+8,32)/3+wave(i,8)/3;
                Color c=stone[hash((i+96+seam/3)/6,seam/4)%6];
                box(x,y,2,2,mix(c,INK,seam%5==1 ? 92 : 150));
                if (i>=0 && j>=0 && i<W && j<H && g->cell[j][i]==RIM)
                    box(x,y,2,2,INK);
                continue;
            }
            int m=g->cell[j][i];
            if (m==AIR || m==BUILT) continue;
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
                if (above==LAVA && below==LAVA && g->cell[j][i-1]==AIR) {
                    box(x-3,y,4,2,0xff491a);
                    box(x-1,y,2,2,wave(j-t,8)<3 ? CREAM : 0xffac20);
                }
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
            } else if (m==FLAME || m==HOT_OIL) {
                int h=above==AIR ? 2+wave(i*3+t,m==HOT_OIL ? 8 : 4) : 0;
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
            } else if (m==ROCK || m==EARTH || m==CRACK) {
                int seam=j+wave(i+8,32)/3+wave(i,8)/3;
                int chunk=hash((i+seam/3)/6,seam/4)%6;
                Color c=stone[chunk];
                if (j<94 && i>=WEST && i<EAST) {
                    int d=i-g->home.x-17;
                    int cone=d>=17 && d<=91;
                    c=mix(c,cone ? 0x72374d : 0x976358,cone ? 70 : 128);
                    if (seam%5==1) c=mix(c,0xd69672,44);
                    if (below==AIR || g->cell[j][i+1]==AIR) c=0x251a35;
                    if (above==WATER) c=0x317294;
                    if (above==LAVA) c=0x972d30;
                    box(x,y,2,2,c);
                    if (above==AIR && !cone) {
                        box(x,y,2,2,0x61b640); box(x,y-1,2,1,0xc0f556);
                        int h=noise%5;
                        box(x,y-1-h,1,h,0x85e44a);
                        if (!(noise%9)) {
                            box(x,y-7,1,6,0x27855a);
                            disk(x,y-7,2,noise%2 ? 0xff6a86 : 0xffcf48);
                            dot(x,y-7,CREAM);
                        }
                    } else if (above==AIR) box(x,y,2,1,0xae6564);
                    else if (!cone && g->cell[j-2][i]==AIR) box(x,y,2,2,0x337044);
                    else if (!(noise%19)) dot(x,y,cone ? 0xbc5b51 : 0xe59a6f);
                    continue;
                }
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
}

// Clip the whole puff, including its rim, to cells reached by steam.
static void puff(const Game *g,Point cam,int x,int y,int r,Color c) {
    for (int j=-r;j<=r;j++) for (int i=-r;i<=r;i++)
        if (i*i+j*j<=r*r+r/2 && steamAt(g,(x+i-cam.x)/2,(y+j-cam.y)/2,0))
            dot(x+i,y+j,c);
}

static Color materialColor(int m) {
    static const Color colors[]={
        [WATER]=0x24dfff,[LAVA]=0xff6329,[ROCK]=0x9384b5,[OIL]=0xee79c0,
        [SAND]=0xe3d8bf,[ICE]=0xa7cdff,[GAS]=0xb8ed70,[FLAME]=0xff8e26,[HOT_OIL]=0xffdb43};
    return colors[m];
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
            int w=f.dy>60 || (f.y<GROUND+10 && f.x>=WEST && f.x<EAST) ? 3+wave(phase,8)/5 : 1;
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
        if (!g->off[RIVER_HEAD+i] && abs(x-160)<176 && abs(y-120)<136) {
            halo(x,y,16,0x28dfff);
            for (int j=-2;j<=2;j++) {
                int h=4+wave(j+t/5,4);
                box(x+3*j-1,y-h,3,h,0x1870bf);
                box(x+3*j-1,y-h,2,h-1,MINT);
                dot(x+3*j,y-h,0xffffff);
            }
        }
        if (!r.drain.x) continue;
        x=2*r.drain.x+cam.x; y=2*r.drain.y+cam.y;
        if (abs(x-160)>186 || abs(y-120)>146) continue;
        disk(x,y,18,0x162664);
        disk(x,y,15,0x020315);
        int m=draining(g,i,px(g),py(g));
        if (!m) continue;
        static const int circle[]={16,15,11,6,0,-6,-11,-15,-16,-15,-11,-6,0,6,11,15};
        for (int k=0;k<3;k++) for (int j=5;j<22;j++) {
            int a=(t/3+5*k-j/2)&15;
            disk(x+circle[a]*j/16,y+circle[(a+4)&15]*j/16,j<14 ? 1 : 2,
                 j<11 ? 0x4535a3 : m!=WATER ? materialColor(m) : j<19 ? 0x418ee9 : MINT);
        }
    }
}

static void currents(const Game *g,Point cam) {
    for (int i=0;i<SPRINGS;i++) {
        const Spring *s=&g->springs[i];
        if (!s->left || abs(2*s->x+cam.x-160)>172 || abs(2*s->y+cam.y-120)>200) continue;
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
            int x=2*a+cam.x,y=2*(j.y+j.drop[k-1])+cam.y;
            int h=2+2*(j.drop[k]-j.drop[k-1]);
            if (j.volume>1 && g->cell[j.y+j.drop[k]+1][a]==AIR) h+=j.volume-1;
            int phase=(k+j.y-g->tick*j.volume)%13;
            box(x,y,2,h,phase<6 ? 0x1999ed : 0x2184cb);
            box(x,y,2,1,phase<3 ? 0xe7ffff : 0x58eaff);
            if (phase==7) dot(x,y-2,MINT);
        }
    }
}

// One falloff sample per material cell, even with a wall of lamps.
static void glow(int x,int y,int radius,int power) {
    int r2=radius*radius;
    for (int j=-radius;j<radius;j+=2) for (int i=-radius;i<radius;i+=2) {
        int fade=r2-i*i-j*j;
        if (fade<=0 || (unsigned)(x+i)>=319 || (unsigned)(y+j)>=239) continue;
        int light=fade*power*90/(GLOW*r2);
        for (int b=y+j;b<y+j+2;b++) for (int a=x+i;a<x+i+2;a++)
            dot(a,b,mix(screen[b][a],0xffb94a,light));
    }
}

static void wheelLight(Point p,Mill m,Point cam) {
    int x=2*p.x+cam.x+1,y=2*p.y+cam.y+1;
    if (!p.x || !m.light || x<-80 || x>400 || y<-80 || y>320) return;
    glow(x,y,76,m.light);
    halo(x,y,10,GOLD);
    for (int i=-1;i<=1;i++) star(x+31*i,y-32+abs(i)*9,2,CREAM);
}

static int spoke(int a) {
    static const int arc[]={0,6,12,18,24,30,36,41,45,49,53,56,59,61,63,64,
                            64,64,63,61,59,56,53,49,45,41,36,30,24,18,12,6};
    return arc[a&31]*(a&32 ? -1 : 1);
}

static void waterwheel(Point p,Mill m,Point cam) {
    enum { R=2*MILL_RADIUS };
    int x=2*p.x+cam.x+1,y=2*p.y+cam.y+1;
    if (!p.x || x<-R-3 || x>320+R+3 || y<-R-3 || y>240+R+3) return;
    for (int j=2-R;j<=R-2;j++) for (int i=2-R;i<=R-2;i++) {
        int r=i*i+j*j;
        if (r>=256 && r<484)
            dot(x+i,y+j,r<324 || r>=400 ? INK : j<0 ? 0xf6a449 : 0x9d5037);
    }
    for (int layer=0;layer<=1;layer++) for (int k=0;k<8;k++) {
        int a=(m.turn+8*k)&63,b=(a+16)&63;
        int u=spoke(a),v=spoke(b);
        for (int r=7;r<R;r++) {
            int i=x+u*r/64,j=y+v*r/64;
            if (!layer) box(i-1,j-1,4,4,INK);
            else { box(i,j,2,2,0xa45638); dot(i,j,0xf6a449); }
        }
        // Broad blades across the ends of the spokes.
        for (int d=-4;d<=4;d++) for (int r=R-2;r<=R;r++) {
            int i=x+(u*r+d*v)/64,j=y+(v*r-d*u)/64;
            if (!layer) box(i-2,j-2,6,6,INK);
            else box(i,j,2,2,r==R ? (m.light ? CREAM : GOLD) : 0xa45638);
        }
    }
    disk(x,y,10,INK); disk(x,y,8,0xc86a32); disk(x,y,6,0x552444);
    disk(x,y,4,m.light ? CREAM : 0x978396);
    dot(x-1,y-1,CREAM);
}

static void growth(const Game *g,Point cam) {
    for (int i=0;i<VINES;i++) {
        Site v=g->vines[i];
        if (!v.x) continue;
        int x=v.x*2+cam.x,y=v.y*2+cam.y;
        int d=(v.x+v.y)%2 ? 1 : -1;
        int h=flowerHeight(g,v.x,v.y);
        if (v.age>=EMBER) {
            halo(x,y,8,0xff6822);
            disk(x,y,2,0xff4521);
            box(x,y-2,2,3,GOLD);
        } else if (h) {
            int top=y-2*(h-1);
            box(x,top,2,y-top+2,0x103e36);
            box(x,top,1,y-top+1,0x9be745);
            box(x,y,2,2,0x52be51);
            if (h>=3 && v.x%3==0) {
                box(x-1,top,4,2,0xe44285);
                box(x,top-1,2,3,0xff92bd);
                box(x,top,2,1,0xffff8c);
            } else if (h>=2) {
                box(x,top+1,2,2,0x71d74f);
                dot(x,top,0xe5ff86);
            }
        } else {
            box(x-1,y-1,4,4,0x0b4136);
            box(x,y,2,2,0x81d747);
            if ((v.x+v.y)%3) continue;
            box(x+d*2-1,y-2,4,3,0x147544);
            box(x+d*2,y-2,2,2,0xb7f347);
            dot(x+d*4,y-3,0xd3ff6e);
        }
    }
    for (int i=0;i<FROST;i++) {
        Site s=g->frost[i];
        if (!s.x || g->cell[s.y][s.x]!=ICE || g->cell[s.y-1][s.x]==ICE) continue;
        int x=2*s.x+cam.x,y=2*s.y+cam.y;
        box(x,y-2,2,2,0xffffff);
        box(x,y,2,2,0xa1ebff);
        box(x,y+2,2,1,0x3569b3);
        if (s.age && !(s.x%4)) {
            box(x,y-2,1,2,INK); box(x+1,y,1,2,0x222d70); dot(x,y+2,INK);
            if (s.age<CRACK_TICKS) {
                int h=s.age/3;
                star(x,y-3,1+wave(h,4),CREAM);
                box(x+h-6,y-4-h,2,2,0xa0faff);
            }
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

static void stopped(int x,int y) {
    disk(x,y,8,INK); disk(x,y,6,PINK); disk(x,y,4,INK);
    for (int i=-4;i<=4;i++) box(x+i-1,y+i-1,3,3,CREAM);
}

static void droplets(const Game *g,Point cam) {
    for (int i=0;i<g->shotCount;i++) {
        const Shot *p=&g->shots[i];
        if (p->age<5) continue;
        int cell=g->cell[p->y][p->x];
        if (cell!=AIR && cell!=WATER && cell!=LAVA && cell!=OIL && cell!=GAS) continue;
        int x=2*p->x+1+cam.x,y=2*p->y+1+cam.y;
        Color c=materialColor(p->material);
        if (p->material==ROCK) {
            box(x-2,y-2,4,4,INK);
            box(x-1,y-1,3,3,c); dot(x-1,y-1,CREAM);
        } else if (p->material==LAVA || p->material==ICE) {
            star(x,y,2,c); dot(x,y,p->material==ICE ? CREAM : GOLD);
        } else if (p->material==SAND) {
            box(x-1,y-1,3,3,c); dot(x+2,y+1,c);
        } else if (p->material==FLAME) {
            disk(x,y,2,0xff4623); box(x-1,y-2,2,3,GOLD); dot(x,y,CREAM);
        } else if (p->material==GAS) {
            disk(x,y,2,c); disk(x,y,1,INK);
        } else {
            disk(x,y,2,INK); disk(x,y,1,c);
            dot(x-p->dx,y-p->dy,MINT);
        }
    }
}

// A thin broken front outruns the fire. The wider falloff lights the stone
// beyond the cut, even where the front itself has gaps.
static void shockwave(int x,int y,int r,int t) {
    int front=r*(2+t)/12, reach=front+r/3;
    for (int j=-reach;j<=reach;j++) for (int i=-reach;i<=reach;i++) {
        int d=i*i+j*j;
        if (d>=reach*reach || (unsigned)(x+i)>=320 || (unsigned)(y+j)>=240) continue;
        int light=(reach*reach-d)*(17-t)*10/(reach*reach);
        Color c=mix(screen[y+j][x+i],0xff6422,light);
        int rim=front*front-d;
        if (rim>=0 && rim<6*front && abs(2*i+j)>front/4 && abs(i-2*j)>front/3 && abs(i+j)>front/6)
            c=mix(c,rim<2*front ? CREAM : GOLD,(17-t)*(rim<2*front ? 15 : 7));
        dot(x+i,y+j,c);
    }
}

static void smoke(int x,int y,int r,int opacity) {
    for (int j=-r;j<=r;j++) for (int i=-r;i<=r;i++) {
        int d=i*i+j*j;
        if (d>r*r || (unsigned)(x+i)>=320 || (unsigned)(y+j)>=240) continue;
        Color ash=d>(r-2)*(r-2) ? 0x39263f : j<-r/2 ? 0x995668 : 0x59405e;
        dot(x+i,y+j,mix(screen[y+j][x+i],ash,opacity));
    }
}

static void explosion(const Blast *b,Point cam) {
    int x=2*b->x+1+cam.x,y=2*b->y+1+cam.y,r=2*b->radius,t=BLAST_TICKS-b->life;
    if (t<17) shockwave(x,y,r,t);
    unsigned seed=hash(b->x,b->y);
    int count=8+r/10;
    for (int i=0;i<count;i++) {
        unsigned h=hash(seed,i);
        double angle=(i+(h%90)/100.)*6.283185307/count+seed%17;
        double u=cos(angle),v=sin(angle);
        int age=t-(int)(h%5);
        if (age<0 || age>=36) continue;

        // Stagger the rolls. The hot face recedes first, leaving curls of ash.
        int travel=age<16 ? age*(32-age) : 256;
        int d=r*(22+(int)(h>>8)%52)*travel/25600;
        int bx=x+u*d,by=y+v*d-age*age/48;
        int size=r*(16+(int)(h>>16)%18)/100;
        int s=age<8 ? size*(age+2)/10 : size*(44-age)/36;
        if (age>=12) {
            smoke(bx,by,s,(36-age)*10);
            smoke(bx-v*s,by+u*s-s/2,s*2/3,(36-age)*9);
        }
        if (age<20) {
            int f=age<12 ? s : s*(20-age)/8;
            int roll=f*age/24;
            disk(bx,by,f,0xb42539);
            disk(bx+v*f,by-u*f,f*2/3,0xe83922);
            disk(bx-u*f/4,by-v*f/4,f*7/8,0xff6821);
            disk(bx-u*f/2,by-v*f/2,f*2/3,GOLD);
            disk(bx+v*f,by-u*f,f/2,0xff9521);
            disk(bx+v*roll,by-u*roll,roll,0xed3a22);
            disk(bx-v*f/2,by+u*f/2,f/3,age<12 ? 0xffde60 : 0xff8a1f);
            if (age<12) disk(bx-u*f*2/3,by-v*f*2/3,f*(12-age)/14,CREAM);
        }

        // Chips carry their lit edge around the arc, then fall under gravity.
        if (age>=5 && age<23+(int)(h%12)) {
            int speed=35+(h>>24)%48;
            int dx=u*r*speed/100,dy=v*r*speed/100-r/3;
            int cx=x+dx*age/12,cy=y+dy*age/12+age*age/10;
            int chip=age<20 ? 2 : 1;
            disk(cx,cy,chip,INK);
            box(cx-chip+1,cy-chip+1,chip+1,chip+1,0x82516a);
            box(cx-chip+1,cy-chip,chip,1,age<16 ? GOLD : 0xc68a8f);
        }
    }
    if (t<14) {
        int core=r*(t<4 ? 2+2*t : 14-t)/32;
        disk(x,y,core,GOLD);
        disk(x,y,core*3/4,CREAM);
        for (int i=0;i<9;i++) {
            double angle=i*.698+seed%11;
            double u=cos(angle),v=sin(angle);
            int length=core*(6+hash(i,seed)%10)/6;
            for (int j=length;j>0;j--)
                disk(x+u*j,y+v*j,(length-j)/6,j>core ? GOLD : CREAM);
        }
    }
}

// Shorten the pick to a forked spanner and mark the selected square,
// leaving the device face (and either end of a long tray) visible.
static void spanner(const Game *g,Point cam,Piece p) {
    int a=p.x,b=p.y;
    if (wideTray(p)) {
        if (px(g)<a-HALF) a-=GRID;
        else if (px(g)>a+HALF) a+=GRID;
    }
    int x=cam.x+2*a+1,y=cam.y+2*b+1;
    int side=y>126 ? 1 : -1;
    y+=side*(12+wave(g->tick/6,2));
    for (int i=0;i<5;i++) box(x-5+i,y+side*(4-i)-1,11-2*i,3,INK);
    for (int i=0;i<4;i++) box(x-3+i,y+side*(4-i),7-2*i,1,i ? GOLD : CREAM);

    // Keep the jaws above the hand, clear of the nearest gate or port.
    int d=g->facing;
    x=cam.x+g->x/128+1+7*d; y=cam.y+g->y/128-3;
    for (int layer=1;layer>=0;layer--) {
        for (int i=0;i<10;i++) disk(x+d*i/4,y+4-i,1+layer,layer ? INK : GOLD);
        for (int i=0;i<5;i++) for (int j=-1;j<=1;j+=2) {
            int w=i<2 ? i+1 : 3;
            disk(x+d*(2+i/3+w*j),y-5-i+j,1+layer,layer ? INK : i==4 ? CREAM : MINT);
        }
    }
}

static int aiming(const Game *g) {
    if (g->mode!=PLAY || g->wheel || g->shooting || g->cooldown) return -1;
    Point hit;
    int i=swingTarget(g,&hit);
    return i>=0 && interactive(swingPiece(g,i).kind) ? i : -1;
}

static void diver(const Game *g,Point cam,int target) {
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
        "..#ggb#####gb#.",
        "...#bggggggb#..",
        "...#rrrrrrrr#..",
        "..#btggggtb#...",
        "..#ytbbggby#...",
        "..#gbtyygyb#...",
        "..##bggggb##...",
        "....######....."};
    static const char map[]="#gywbctr";
    static const Color colors[]={INK,0xdf8736,0xffce56,CREAM,0x884331,0x60ece8,0x113154,0xf84651};
    int x=g->x/128+1+cam.x,y=g->y/128+1+cam.y,d=g->facing;
    halo(x,y-4,23,0xffaa37);
    for (int i=-1;i<=1;i+=2) {
        int lift=g->grounded && g->vx && ((g->tick/5)&1)==(i>0);
        box(x+i*3-2,y+4-lift,5,4,INK); box(x+i*3-1,y+5-lift,3,2,0xb76136);
    }
    for (int j=0;j<17;j++) for (int i=0;i<15;i++) {
        const char *p=strchr(map,sprite[j][i]);
        if (p) dot(x+(i-7)*d,y+j-11,colors[p-map]);
    }

    if (g->mode==BUILD) return;
    if (target>=0) {
        spanner(g,cam,swingPiece(g,target));
        return;
    }
    if (g->shooting && !g->cooldown) {
        int u=g->dx,v=g->dy;
        if (g->obstructed) stopped(x+u*14,y+v*14);
        else {
            for (int i=5;i<=9;i++) disk(x+u*i,y+v*i,3,INK);
            for (int i=5;i<=9;i++) disk(x+u*i,y+v*i,2,GOLD);
            disk(x+u*10,y+v*10,2,INK);
            disk(x+u*10,y+v*10,1,materialColor(g->shooting));
        }
        return;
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

void drawFPS(unsigned fps) {
    char number[12];
    snprintf(number,sizeof number,"%u",fps);
    box(3,3,44,13,INK);
    center(15,6,fps ? number : "--",CREAM);
    text(27,6,"FPS",MINT);
}

enum { RESUME, HOME, DIVE, WORLD, SAVE, CANCEL, REPLACE, RETRY, LEAVE,
       PICK, BOOST, CHANGE, RELEASE, AIM, MOVE };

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
    case CHANGE:
        for (int i=0;i<MATERIALS;i++) {
            int dir=compass[i];
            disk(x+9*(!!(dir&RIGHT)-!!(dir&LEFT)),y+9*(!!(dir&DOWN)-!!(dir&UP)),3,materialColor(loadout[i]));
        }
        break;
    case RELEASE:
        box(x-16,y-6,5,13,GOLD); box(x-17,y-3,6,7,0xa0bdd9);
        arrow(x,y,1,CREAM);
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
#ifdef __EMSCRIPTEN__
    if (keyboard) {
        const char *keys[]={"POINT","WASD","LEFT CLICK","RIGHT CLICK","SHIFT","HOLD F","HOLD X","B"};
        const char *actions[]={"AIM","MOVE","MINE USE","SPRAY","BOOST","DIG UP","WHEEL","BUILD"};
        center(235,49,"IN PLAY",MINT);
        for (int i=0;i<8;i++) {
            text(168,67+i*20,keys[i],GOLD);
            text(242,67+i*20,actions[i],CREAM);
        }
        if (g->saveError) center(85,217,"SAVE FAILED",PINK);
        return;
    }
#endif
    int actions[]={PICK,BOOST,RELEASE,CHANGE,AIM,MOVE};
    const char *words[]={"MINE USE","BOOST","SPRAY","TAP NEXT","AIM","MOVE"};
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
        text(211,y-(i<4 ? 9 : 3),words[i],CREAM);
        if (i<4) text(211,y+2,(const char*[]){"CONFIRM","BACK","HOLD","HOLD WHEEL"}[i],MINT);
        icon(284,y,actions[i]);
    }
    if (g->saveError) center(85,217,"SAVE FAILED",PINK);
}

static void badge(int x,int y,int m,int focus) {
    static const char *names[]={
        [WATER]="WATER",[LAVA]="LAVA",[ROCK]="EARTH",[OIL]="OIL",
        [SAND]="SAND",[ICE]="FROST",[GAS]="GAS",[FLAME]="FIRE"};
    Color c=materialColor(m);
    box(x-30,y-11,60,22,focus ? CREAM : c);
    box(x-29,y-10,58,20,focus ? 0x454161 : INK);
    text(x-8,y-3,names[m],CREAM);
    x-=19;
    if (m==ROCK) {
        box(x-6,y-4,12,10,c); box(x-6,y-5,12,2,CREAM);
    } else if (m==ICE) {
        star(x,y,6,c);
        for (int i=-4;i<=4;i++) { dot(x+i,y-i,CREAM); dot(x+i,y+i,CREAM); }
    } else if (m==SAND) {
        for (int i=0;i<6;i++) box(x-i,y-2+i,2*i+1,1,c);
        dot(x+2,y-5,c); dot(x-2,y-4,c);
    } else if (m==FLAME) {
        disk(x,y+2,5,0xff4623);
        for (int i=0;i<6;i++) box(x-1-i/2,y-7+i,2+i,2,c);
        disk(x,y+3,3,GOLD); box(x,y,2,5,CREAM);
    } else if (m==GAS) {
        disk(x-3,y+1,3,c); disk(x+3,y+2,3,c); disk(x+1,y-4,2,c);
    } else {
        disk(x,y+2,5,c);
        for (int i=0;i<5;i++) box(x-i,y-6+i,1+2*i,2,c);
        if (m==LAVA) star(x,y+2,3,GOLD);
        else if (m==OIL) box(x-4,y+2,9,3,0x552865);
        dot(x-2,y,CREAM);
    }
}

static void selection(const Game *g) {
    badge(287,14,g->material,g->flash);
    if (g->wheel==WHEEL) {
        disk(160,120,87,INK);
        for (int i=0;i<MATERIALS;i++) {
            int d=compass[i],u=!!(d&RIGHT)-!!(d&LEFT),v=!!(d&DOWN)-!!(d&UP);
            int focus=d==g->direction;
            int x=u*(v ? 62 : 83),y=v*(u ? 49 : 74);
            disk(160+x/2,120+y/2,focus ? 5 : 2,focus ? CREAM : materialColor(loadout[i]));
            badge(160+x,120+y,loadout[i],focus);
        }
        return;
    }
    if (g->mode!=PLAY) return;
    if (g->saveError) {
        box(121,219,78,15,INK);
        center(160,223,"SAVE FAILED",PINK);
    } else if (g->returnBlocked) {
        box(136,203,48,30,INK);
        icon(150,218,DIVE); stopped(173,218);
    }
}

// The strip, ghost and world use the same silhouettes at native resolution.
// Two combs part to reveal the passage. Their alternating teeth meet
// before the brass center latch drops into place.
static void gate(int x,int y,int open,int motion) {
    int t=open ? GATE_TICKS-motion : motion;
    int lift=(t*7+4)/GATE_TICKS;
    for (int d=-1;d<=1;d+=2) {
        box(x+7*d-2,y-9,4,18,INK);
        box(x+7*d-1,y-8,2,16,0xb46038);
    }
    for (int d=-1;d<=1;d+=2) {
        for (int i=-1;i<=1;i++) {
            int a=x+4*i-2,b=y+(d<0 ? -7 : lift+(i ? 2 : -2));
            int h=7-lift+(i ? 2 : -2)*-d;
            if (h<=0) continue;
            box(a,b,4,h,INK);
            box(a+1,b,2,h-1,0x6994ba);
            box(a+1,b,1,h-1,0xc0f4fc);
        }
        int b=y+(d<0 ? -5-lift*3/7 : 4+lift*3/7);
        box(x-9,b-1,18,3,INK);
        box(x-8,b,16,1,GOLD);
        box(x-7,b,2,1,CREAM); box(x+5,b,2,1,CREAM);
    }
    if (!lift) {
        disk(x,y,3,INK); disk(x,y,2,GOLD); dot(x-1,y-1,CREAM);
    } else if (lift==7) {
        for (int d=-1;d<=1;d+=2) for (int i=0;i<3;i++)
            box(x-2+i,y+d*(3+i),5-2*i,1,MINT);
    }
}

static void bucket(int x,int y,Piece p,Cue cue,const uint8_t *drops) {
    // The lip swings around fixed rivets. Keep the free surface flatter
    // than the rim, then rock past level after the last real discharge.
    int tilt=0;
    if (p.turn) tilt=6;
    // A full-width feed leaves just two frames before the next tip.
    else if (cue.motion==POUR_TICKS) tilt=2;
    else if (cue.motion==POUR_TICKS-1) tilt=-4;
    else if (cue.right && p.state>=GRID) tilt=p.state>=24 ? -4 : p.state>=2*GRID ? 3 : -2;
    else if (cue.motion>=POUR_TICKS-3) tilt=-2;
    int level=(p.state*11+CAPACITY-1)/CAPACITY;
    for (int i=-7;i<=7;i++) {
        int v=y+i*tilt/8,base=v+6-abs(i)/3;
        box(x+i,v-7,1,base-v+9,INK);
        if (abs(i)<6) {
            box(x+i,v-4,1,base-v+3,0x794044);
            int top=y+5-level+i*tilt/16;
            if (top<v-4) top=v-4;
            if (level && top<base) {
                // Sample oldest at the bottom, newest at the lip.
                for (int j=top;j<base;j++) {
                    int k=((base-1-j)*11+i+5)*p.state/((base-top)*11);
                    Color c=materialColor(drops[k]);
                    dot(x+i,j,j==top ? mix(c,CREAM,88) : c);
                }
            }
        }
        box(x+i,base,1,1,GOLD);
        box(x+i,v-6,1,2,i<3 ? CREAM : GOLD);
    }
    for (int d=-1;d<=1;d+=2) {
        disk(x+7*d,y,2,INK); disk(x+7*d,y,1,GOLD);
    }
}

static void picture(int x,int y,Piece p) {
    switch (p.kind) {
    case DIRT:
        // A sprout and a cut through the local stone.
        box(x-11,y-3,22,14,INK);
        box(x-9,y-1,18,10,0x514967);
        box(x-9,y-1,18,2,0xb6aacd);
        box(x-7,y+3,4,3,0x302744); box(x+3,y+2,3,2,0x847693);
        box(x,y+6,3,2,0x302744); box(x-6,y+2,3,1,0x847693);
        box(x-1,y-6,2,6,0x84cd45);
        box(x-7,y-8,5,3,0xb7f347); box(x-5,y-6,4,2,0x84cd45);
        box(x+2,y-10,6,3,0xb7f347); box(x+1,y-8,5,3,0x84cd45);
        break;
    case STONE:
        box(x-11,y-11,22,22,INK);
        for (int j=-1;j<=1;j++) {
            int b=y+6*j-3;
            box(x-9,b,18,5,0x7487ae);
            box(x-9,b,18,1,0xd3e5ff);
            box(x+(j ? -3 : 3),b,1,5,INK);
        }
        break;
    case WOOD:
        box(x-9,y-9,18,18,0x552f28);
        for (int j=0;j<3;j++) {
            int v=y-8+6*j;
            box(x-8,v,16,5,j==1 ? 0xb36a3c : 0xcb8249);
            box(x-8,v,16,1,0xe29d5e);
            box(x-7+3*j,v+2,6,1,0xa35c33);
            box(x+1-j,v+3,5,1,0xd78c50);
        }
        break;
    case ROTOR:
        disk(x,y,9,INK); disk(x,y,8,0xb96532); disk(x,y,6,INK);
        for (int k=0;k<8;k++) {
            int a=p.turn+8*k;
            for (int r=3;r<=9;r++) {
                int u=x+spoke(a)*r/64,v=y+spoke(a+16)*r/64;
                if (r==9) box(u-1,v-1,3,3,p.light ? CREAM : GOLD);
                else box(u,v,2,2,0xe68c47);
            }
        }
        disk(x,y,3,INK);disk(x,y,2,p.light ? CREAM : MINT);
        break;
    case LAVA_SOURCE:
        // Twin furnace horns and a white-hot zigzag instead of a round drop.
        box(x-10,y-7,19,9,INK);
        for (int i=-1;i<=1;i+=2) {
            box(x+i*6-2,y-10,5,7,INK);
            box(x+i*6-1,y-9,3,5,0xbd6c4a);
        }
        box(x-8,y-5,15,4,0xff5421);
        for (int i=-6;i<=4;i+=5) box(x+i,y-5,2,3,GOLD);
        for (int i=0;i<10;i++) {
            int u=x+6-wave(i,4);
            box(u-3,y+i,7,2,INK); box(u-2,y+i,5,1,0xff5124); box(u,y+i,2,1,CREAM);
        }
        star(x-5,y+5,3,GOLD);
        break;
    case SOURCE:
        box(x-10,y-10,17,8,INK); box(x-9,y-9,15,5,0x6da6cc);
        box(x-9,y-9,14,2,CREAM);
        box(x+1,y-6,10,5,INK); box(x+2,y-5,8,3,GOLD);
        for (int i=0;i<5;i++) box(x+6-i,y+i,1+2*i,2,0x44eeff);
        disk(x+6,y+6,4,0x36baff); disk(x+5,y+5,1,CREAM);
        break;
    case DRAIN:
        disk(x,y,10,INK); disk(x,y,9,0x69c7e4); disk(x,y,7,INK);
        for (int i=-2;i<=2;i++) box(x+i*3-1,y-6+abs(i),2,13-2*abs(i),0x466794);
        box(x-1,y-9,3,10,CREAM);
        for (int i=0;i<6;i++) box(x-i,y+5-i,1+2*i,1,CREAM);
        break;
    case LAMP:
        disk(x,y-2,8,INK);disk(x,y-2,7,GOLD);disk(x,y-2,4,CREAM);
        box(x-5,y+4,11,7,INK);box(x-4,y+5,9,2,0x9caec2);box(x-3,y+8,7,2,CREAM);
        for (int d=-1;d<=1;d+=2) star(x+d*9,y-7,1,CREAM);
        break;
    case BOMB:
        box(x-11,y-7,22,18,INK);
        for (int i=-1;i<=1;i++) {
            box(x+6*i-2,y-5,5,14,0xe33956);box(x+6*i-2,y-5,2,14,0xff8252);
        }
        box(x-9,y,18,5,0x51203a);
        box(x-1,y-9,2,4,GOLD);box(x,y-9,6,2,GOLD);star(x+6,y-8,2,CREAM);
        disk(x,y+2,5,INK);star(x,y+2,3,CREAM);
        break;
    }
}

// The v13 tray has ports at ±4 cells, new ones at ±9. Open mouths
// point down. A plug spans the closed port even in monochrome.
static void splitter(int x,int y,Piece p,Cue cue) {
    int wide=wideTray(p),w=wide ? 3*GRID : GRID;
    int port=wide ? 2*GRID : 2*HALF;
    box(x-w,y-5,2*w,11,INK);
    box(x-w+1,y-4,2*w-2,2,GOLD);
    box(x-w+1,y-2,2*w-2,6,0x34446b);
    box(x-w+1,y+4,2*w-2,1,0xc96a39);
    for (int d=-1;d<=1;d+=2) {
        int a=x+d*(wide ? port : port-3);
        int pulse=d<0 ? cue.motion : cue.right;
        Color c=pulse ? materialColor(d<0 ? cue.leftMaterial : cue.rightMaterial) : MINT;
        if (p.state==(d<0 ? TO_RIGHT : TO_LEFT)) {
            box(a-3,y-3,7,9,INK);
            box(a-2,y-2,5,6,0x916882);
            box(a-1,y-1,3,1,0xd7b0af);
            box(a-3,y+4,7,1,GOLD);
            continue;
        }
        box(a-3,y+2,7,7,INK);
        box(a-2,y+2,5,4,mix(c,INK,96));
        box(d<0 ? a : x,y,abs(a-x)+1,2,c);
        if (wide) for (int i=0;i<4;i++) box(a-d*(8-i),y-3+i,2,8-2*i,CREAM);
        box(a-1,y-1,3,6,CREAM);
        for (int i=0;i<4;i++) box(a-3+i,y+4+i,7-2*i,1,c);
        if (pulse) {
            int u=wide ? x+d*(5+(8-pulse)*12/7) : a;
            box(u-1,y-1,3,3,0xffffff);
            box(a-1,y+7,3,2,c);
        }
    }
    disk(x,y-2,wide ? 5 : 3,INK); disk(x,y-2,wide ? 3 : 2,0x45ddff);
    box(x-1,y-3,2,2,CREAM);
}

// Keep the outlines, brick seams and highlights when fitting the original
// 22-pixel icons to 18 pixels. Preview and world use the same samples.
static void tilePicture(int x,int y,Piece p,int preview,Cue cue,const uint8_t *drops) {
    static const int compact[]={0,1,2,3,5,6,7,8,10,11,13,14,15,16,18,19,20,21};
    _Static_assert(sizeof compact/sizeof compact[0]==2*GRID,"icon samples must match the Build grid");
    enum { ICON=22 };
    static Color tile[ICON][320];
    Color (*frame)[320]=screen;
    screen=tile;
    int wide=wideTray(p),radius=wide ? 3*GRID : GRID;
    int direct=p.kind==WOOD || p.kind==SPLITTER || p.kind==GATE || p.kind==BUCKET;
    for (int j=0;j<ICON;j++) memset(tile[j],0,(wide ? 2*radius : ICON)*sizeof(Color));
    if (p.kind==SPLITTER) splitter(radius,GRID,p,cue);
    else if (p.kind==GATE) gate(radius,GRID,p.state,cue.motion);
    else if (p.kind==BUCKET) bucket(radius,GRID,p,cue,drops);
    else if (p.kind==WOOD) picture(GRID,GRID,p);
    else picture(ICON/2,ICON/2,p);
    screen=frame;
    // Each material cell carries its four original pixels together.
    for (int j=0;j<GRID;j++) for (int i=0;i<radius;i++) {
        Point q=plankCell(p,i-radius/2,j-HALF);
        int a=x+2*(q.x-p.x)-1,b=y+2*(q.y-p.y)-1;
        for (int v=0;v<2;v++) for (int u=0;u<2;u++) {
            int sx=2*i+u,sy=2*j+v;
            Color c=direct ? tile[sy][sx] : tile[compact[sy]][compact[sx]];
            if (c && (unsigned)(a+u)<320 && (unsigned)(b+v)<240)
                dot(a+u,b+v,preview ? mix(frame[b+v][a+u],c,165) : c);
        }
    }
}

static void pauseBars(int x,int y) {
    disk(x,y,7,INK);
    for (int i=-1;i<=1;i+=2) box(x+i*3-1,y-4,3,9,CREAM);
}

// Crystals grow from exposed cave walls. Removing their support
// removes the light too. They occupy no cells or device slots.
static void crystals(const Game *g,Point cam) {
    int left=(0-cam.x)/2-15,top=(0-cam.y)/2-18;
    for (int i=left<2 ? 2 : left;i<left+190 && i<W-2;i++) {
        if (i%23!=hash(i/23,14)%17) continue;
        for (int j=top<110 ? 110 : top;j<top+156 && j<H-3;j++) {
            if (g->cell[j][i]!=ROCK && g->cell[j][i]!=EARTH) continue;
            int d=g->cell[j+1][i]==AIR ? 1 : -1;
            if (g->cell[j+d][i]!=AIR || g->cell[j+2*d][i]!=AIR) continue;
            int x=cam.x+2*i,y=cam.y+2*j;
            unsigned h=hash(i,j);
            Color c=h&1 ? 0x58fff4 : 0xac8aff;
            halo(x,y+d*9,26,c);
            for (int k=-1;k<=1;k++) {
                int len=6+((h>>(5+k*3))&7)+(k ? 0 : 7);
                for (int t=0;t<len;t++) {
                    int u=x+k*(5+t/4),v=y+d*t;
                    int r=(len-t)/3;
                    if (r>3) r=3;
                    box(u-r,v,2*r+1,1,mix(0x222965,c,112+t*100/len));
                    box(u-r,v,r+1,1,c);
                    if (t>len/2) dot(u-r,v,0xe1ffff);
                }
            }
            if (wave(g->tick/4+i,32)<4) star(x,y+17*d,2,CREAM);
            j+=14;
        }
    }
}

static void structures(const Game *g,Point cam) {
    // Place natural valves behind built pieces. Keep the colored bezel
    // visible between pulses and when switched off.
    for (int i=0;i<VALVES;i++) {
        Piece p=swingPiece(g,g->count+i);
        int x=cam.x+2*p.x+1,y=cam.y+2*p.y+1;
        if (!p.x || x<-10 || x>330 || y<-10 || y>250) continue;
        if (i>=RIM_DRAIN) {
            if (p.state) pauseBars(x,y);
            else for (int j=-1;j<=1;j++) box(x+4*j-1,y-5,2,11,0x69c7e4);
            continue;
        }
        Color c=i==VOLCANO ? 0xff6329 : 0x24dfff;
        disk(x,y,10,INK); disk(x,y,9,c); disk(x,y,7,INK);
        if (p.state) pauseBars(x,y);
        else {
            for (int j=0;j<5;j++) box(x-j,y-5+j,1+2*j,2,c);
            disk(x,y+2,4,c); disk(x-1,y+1,1,CREAM);
        }
    }
    for (int i=0;i<g->count;i++) {
        Piece p=g->pieces[i];
        int x=cam.x+2*p.x+1,y=cam.y+2*p.y+1;
        if (p.kind==ROTOR) {
            wheelLight((Point){p.x,p.y},(Mill){p.turn,p.light},cam);
        } else if (p.kind==LAMP && !p.state) {
            if (x>=-38 && x<358 && y>=-38 && y<278)
                glow(x,y,38,GLOW);
        }
    }
    for (int i=0;i<g->count;i++) {
        Piece p=g->pieces[i];
        int x=cam.x+2*p.x+1,y=cam.y+2*p.y+1;
        if (p.kind==ROTOR) {
            waterwheel((Point){p.x,p.y},(Mill){p.turn,p.light},cam);
            continue;
        }
        int margin=wideTray(p) ? 3*GRID : p.kind==WOOD ? 16 : 12;
        if (x< -margin || x>=320+margin || y< -margin || y>=240+margin) continue;
        Cue cue=g->fx.cue[i];
        tilePicture(x,y,p,0,cue,g->contents[i].cell);
        if (p.kind==BUCKET && cue.motion) {
            int t=POUR_TICKS-cue.motion;
            for (int d=-1;d<=1;d++) {
                int m=d<0 ? cue.leftMaterial : d>0 ? cue.rightMaterial : cue.centerMaterial;
                if (!m) continue;
                int a=x+d*(3+t/2),b=y+9+(t-4)*(t-4)/8;
                Color c=materialColor(m);
                if (t<9) box(a-d,b+2,2,3,c);
                disk(a,b,t<10 ? 1 : 0,c); dot(a,b,CREAM);
            }
        }
        if (p.state && interactive(p.kind) && p.kind!=GATE && p.kind!=SPLITTER) {
            pauseBars(x,y);
        }
        if (p.state && (p.kind==BOMB || p.kind==WOOD)) {
            for (int j=-1;j<=1;j++) {
                int h=wave(g->tick/3+j*3,8);
                disk(x+j*5,y-6,5,0xff4720);
                box(x+j*5-1,y-7-h,3,6+h,GOLD);
                star(x+j*5,y-6,2,CREAM);
            }
        }
    }
}

static void switchHint(int x,int y,int keyboard,int play) {
    box(x,y,48,15,INK); box(x+2,y+2,keyboard ? 14 : 42,11,CREAM);
#ifdef __EMSCRIPTEN__
    text(x+4,y+4,keyboard ? "B" : "SELECT",INK);
#else
    text(x+4,y+4,keyboard ? "G" : "SELECT",INK);
#endif
    x+=keyboard ? 25 : 55;
    if (play) for (int i=0;i<7;i++) box(x+i,y+1+i,1,13-2*i,MINT);
    else for (int i=0;i<4;i++) box(x+(i%2)*6,y+2+(i/2)*6,5,5,GOLD);
}

static void building(const Game *g,Point cam,const char *buttons) {
    int x=cam.x+2*g->cursor.x+1,y=cam.y+2*g->cursor.y+1;
    Piece preview;
    int k,ok=resolveBuild(g,&preview,&k);
    // Keep the grid anchored when the cursor visits a partial rim square.
    int gx=cam.x+2*(g->home.x+17-HALF),gy=cam.y+2*(g->home.y-1-HALF);
    for (int j=40;j<219;j++) for (int i=0;i<320;i++) {
        int a=(i-gx+2*W)%(2*GRID),b=(j-gy+2*H)%(2*GRID);
        if (a<2 || b<2) dot(i,j,mix(screen[j][i],a==0 || b==0 ? CREAM : INK,100));
    }
    if (k>=0) preview=swingPiece(g,k);
    if (k<0) {
        // Minus clears only the central square of a multi-square preview.
        for (int j=-HALF;j<=HALF;j++) for (int i=-HALF;i<=HALF;i++) {
            int m=g->cell[g->cursor.y+j][g->cursor.x+i];
            if (m==ROCK || m==EARTH) dot(x+2*i,y+2*j,PINK);
        }
    }
    int stamp=g->fx.stamp;
    int snap=ok && !stamp ? g->fx.snap : 0;
    int lift=snap*snap/16;
    x=cam.x+2*preview.x+1;
    y=cam.y+2*preview.y+1;
    if (k<0 && preview.kind==ROTOR) waterwheel(g->cursor,(Mill){snap,0},(Point){cam.x,cam.y-lift});
    else if (k<0 && !stamp) tilePicture(x,y-lift,preview,1,(Cue){0},NULL);
    int w=2*halfWidth(preview)+1,h=2*extent(preview.kind)+1;
    if (k>=g->count) w=h=17; // Rim pit spans the full opening.
    for (int i=-1;i<=1;i+=2) for (int j=-1;j<=1;j+=2) {
        int gap=(SNAP_TICKS-stamp)/2;
        Point q=plankCell(preview,HALF*i,HALF*j);
        int a=x+(w+lift)*i,b=y+(h+lift)*j;
        if (preview.motion.pitch) {
            a=x+2*(q.x-preview.x)+(1+lift)*i;
            b=y+2*(q.y-preview.y)+(1+lift)*j;
        }
        if (stamp) star(a+i*(gap+2),b+j*(gap+2),stamp/3,GOLD);
        int u=a-1-(i>0 ? 6 : 0),v=b-1-(j>0 ? 6 : 0);
        box(u-1,b-2,11,5,INK); box(a-2,v-1,5,11,INK);
        box(u,b-1,9,3,stamp ? GOLD : CREAM);
        box(a-1,v,3,9,stamp ? GOLD : CREAM);
    }
    if (!ok && k<0) stopped(x,y);
    else if (k>=0) {
        disk(x+10,y-10,6,INK); box(x+6,y-11,9,3,PINK);
    } else {
        disk(x+10,y-10,7,INK);
        box(x+6,y-11,9,3,MINT); box(x+9,y-14,3,9,MINT);
    }
    box(0,0,320,40,INK);
    int keyboard=buttons[0]=='Z',xbox=buttons[0]=='A';
    for (int i=0;i<BUILD_TOOLS;i++) {
        int a=39+i*22,chosen=i==g->tool;
        box(a-11,3,21,30,chosen ? CREAM : 0x415879);
        box(a-10,5,19,26,chosen ? 0x825134 : 0x17203d);
        tilePicture(a,18,(Piece){.kind=i},0,(Cue){0},NULL);
        if (chosen) for (int j=0;j<6;j++) box(a-j,39-j,2*j+1,1,GOLD);
    }
#ifdef __EMSCRIPTEN__
    if (keyboard) {
        center(12,9,"Q",CREAM); center(308,9,"E",CREAM);
        arrow(12,25,-1,GOLD); arrow(308,25,1,GOLD);
        box(0,219,320,21,INK);
        switchHint(10,222,1,1);
        static const char *names[]={"STONE","WOOD","FLOODGATE","WATERWHEEL","WATER SOURCE","DRAIN",
            "LAMP","EXPLOSIVE","LAVA SOURCE","SPLITTER","TIPPING BUCKET","DIRT"};
        int full=g->count==PIECES && g->tool!=DIRT;
        center(98,226,full ? "FULL" : names[g->tool],full ? PINK : GOLD);
        text(158,226,"LEFT PLACE",MINT);
        text(235,226,"RIGHT REMOVE",PINK);
        return;
    }
#endif
    center(12,9,keyboard ? "L" : xbox ? "LB" : "L1",CREAM);
    center(308,9,keyboard ? "R" : xbox ? "RB" : "R1",CREAM);
    arrow(12,25,-1,GOLD); arrow(308,25,1,GOLD);
    box(0,219,320,21,INK);
    switchHint(10,222,keyboard,1);
    if (g->count==PIECES && g->tool!=DIRT) {
        for (int i=0;i<9;i++) box(90+i%3*6,222+i/3*6,5,5,PINK);
        stopped(118,230);
    }
    for (int i=0;i<2;i++) {
        int a=173+78*i;
        if (!keyboard) {
            disk(a-18,225,2,CREAM); disk(a-23,230,2,CREAM);
            disk(a-18,235,i ? 4 : 2,i ? GOLD : CREAM);
            disk(a-13,230,i ? 2 : 4,i ? CREAM : GOLD);
        }
        disk(a,229,8,CREAM);
        text(a-2,226,(char[]){buttons[1-i],0},INK);
        if (i) box(a+14,228,13,3,PINK);
        else if (!ok) stopped(a+21,229);
        else { box(a+15,228,13,3,MINT); box(a+20,223,3,13,MINT); }
    }
}

// Nearest lava in each wet row, then the strongest row within six cells.
// Bound the work even for a screen full of separate droplets.
static void lavaLight(const Game *g,Point cam) {
    enum { R=6, NX=162, NY=122 };
    int left=-cam.x/2-1,top=-cam.y/2-1;
    int first=left-R<2 ? 2 : left-R,last=left+NX+R>W-2 ? W-2 : left+NX+R;
    uint8_t heat[NY][NX];
    int lit=0;
    for (int j=-R;j<NY+R;j++) {
        int y=top+j;
        if (y<2 || y>=H-2) continue;
        const uint8_t *row=g->cell[y];
        if (!memchr(row+first,LAVA,last-first)) continue;
        if (!lit) { memset(heat,0,sizeof heat); lit=1; }
        uint8_t strength[NX]={0};
        for (int d=-1;d<=1;d+=2) {
            int r=R;
            for (int x=d>0 ? first : last-1;x>=first && x<last;x+=d) {
                if (row[x]==LAVA) r=0;
                else if (r<R) r++;
                int i=x-left,f=R*R-r*r;
                if ((unsigned)i<NX && f>strength[i]) strength[i]=f;
            }
        }
        for (int v=1-R;v<R;v++) {
            if ((unsigned)(j+v)>=NY) continue;
            for (int i=0;i<NX;i++) {
                int f=strength[i]-v*v;
                if (f>heat[j+v][i]) heat[j+v][i]=f;
            }
        }
    }
    if (lit) for (int j=0;j<NY;j++) for (int i=0;i<NX;i++) {
        int h=heat[j][i],a=left+i,b=top+j;
        if (!h || (unsigned)a>=W || (unsigned)b>=H) continue;
        int m=g->cell[b][a];
        if (m!=ROCK && m!=EARTH && m!=FRAGILE && m!=RUBBLE) continue;
        int light=h*h*(124+wave(g->tick/4+a/3,8)*3)/(R*R*R*R);
        for (int y=2*b+cam.y;y<2*b+cam.y+2;y++) for (int x=2*a+cam.x;x<2*a+cam.x+2;x++)
            if ((unsigned)x<320 && (unsigned)y<240) dot(x,y,mix(screen[y][x],0xff6326,light));
    }
}

static void cooling(const Game *g,Point cam) {
    for (int i=0;i<CRUSTS;i++) {
        Site s=g->fx.crust[i];
        if (!s.age || g->cell[s.y][s.x]!=OBSIDIAN) continue;
        int x=2*s.x+cam.x,y=2*s.y+cam.y;
        Color seam=mix(0xbe3529,GOLD,s.age*s.age/9);
        for (int k=0;k<2;k++) {
            int u=x+k,v=y+((s.x+k)&1);
            if ((unsigned)u<320 && (unsigned)v<240)
                dot(u,v,mix(screen[v][u],seam,5*s.age));
        }
    }
}

static void leadingEdge(const Game *g,Point cam) {
    const Glint *a=&g->fx.glint;
    if (!a->life) return;
    int m=g->cell[a->tip.y][a->tip.x];
    if (!liquid(m)) return;
    Color c=m==WATER ? 0x116bb3 : materialColor(m);
    int x=2*a->tip.x+cam.x+1,y=2*a->tip.y+cam.y+1;
    int r=a->still ? 3-a->still : a->life<6 ? 1+a->life/2 : 3+wave(a->life/2,4)/2;
    halo(x,y,r+3,m==WATER ? 0x55ffff : c);
    for (int i=-r;i<=r;i++) {
        int w=abs(i)<2 ? 1 : 0;
        box(x+i,y-w,1,1+2*w,c);
        box(x-w,y+i,1+2*w,1,c);
    }
    star(x,y,r-1,0xffffff);
    if (r>2) box(x-1,y-1,3,3,CREAM);
}

static void fragment(const Mote *p,int x,int y,Color c) {
    int d=p->vx<0 ? -1 : 1;
    int age=abs(p->chip)-p->life;
    if (p->life<5) { dot(x,y,c); return; }
    if (p->chip<0) {
        for (int i=-2;i<=2;i++) box(x+i,y+i*d/2,1,2,i<0 ? GOLD : 0xaf5635);
    } else if (p->kind==SAND || p->kind==EARTH) {
        box(x,y,2,2,c); dot(x+d*3,y+1,c); dot(x-d,y-2,0xf2ce99);
    } else if (p->kind==ICE || p->kind==CRACK) {
        for (int i=-2;i<=2;i++) box(x+i*d,y+i,2,1,i<0 ? 0x62c6ff : CREAM);
        dot(x+d,y-1,0xffffff);
    } else {
        box(x-1,y-1,3,3,INK); box(x-1,y-1,2,2,c);
        box(x-1,y-1,2,1,p->kind==OBSIDIAN ? 0xd9b7ff : 0xffcdaa);
        if (age<5) {
            for (int i=0;i<3;i++) dot(x+d*(i+age+2),y-i-age,GOLD);
            dot(x+d*(age+4),y-age-2,CREAM);
        }
    }
}

void draw(const Game *g,Color pixels[240][320],const char *buttons) {
    static int ready;
    if (!ready) {
        for (int i=0;i<5;i++) background(i);
        ready=1;
    }
    screen=pixels;
    Point cam=camera(g);
    int depth=g->mode==BUILD ? (119-cam.y)*128 : g->y;
    int zone,weight=blend(depth,&zone);
    if (!weight) memcpy(screen,cave[zone],sizeof cave[zone]);
    else for (int j=0;j<240;j++) for (int i=0;i<320;i++)
        dot(i,j,mix(cave[zone][j][i],cave[zone+1][j][i],weight));
    sky(g,cam);
    for (int i=0;i<MILLS;i++) waterwheel(millCenter(g,i),g->mills[i],cam);
    crystals(g,cam);
    terrain(g,cam);
    int darkness=zone==4 ? 256 : zone==3 ? weight : 0;
    if (darkness) for (int j=0;j<240;j++) for (int i=0;i<320;i++) {
        int a=((i-160)*(i-160)+(j-120)*(j-120))/110;
        dot(i,j,mix(screen[j][i],0x04061b,(a>219 ? 219 : a)*darkness/256));
    }
    lavaLight(g,cam);
    for (int i=0;i<MILLS;i++) wheelLight(millCenter(g,i),g->mills[i],cam);
    torrents(g,cam);
    growth(g,cam);
    currents(g,cam);
    floats(g,cam);
    cooling(g,cam);
    leadingEdge(g,cam);
    structures(g,cam);
    for (int i=0;i<MOTES;i++) {
        const Mote *p=&g->motes[i];
        if (!p->life) continue;
        int x=p->x/128+cam.x,y=p->y/128+cam.y;
        static const Color colors[]={CREAM,MINT,0xd8cbb1,0xb08cac,INK,0xff6329,INK,0xffff76,
            0x555962,0xcfffff,MINT,0xff89c5,0xd4ff79,GOLD,0xffb67d,0xffb67d,0xd4ff79,0xff89c5,0x9384b5,0xffeee0};
        _Static_assert(sizeof colors/sizeof *colors==PUFF+1,"missing particle color");
        Color c=colors[p->kind];
        if (p->kind==WATER && p->life>25) {
            // The long-lived impact drops break into smaller beads.
            int r=p->life>40 ? 3 : 2;
            disk(x,y,r,0x47d6fb);
            disk(x,y-1,r-1,0xeaffff);
            dot(x+1,y+4,MINT);
        } else if (p->chip) fragment(p,x,y,c);
        else if (p->kind==PUFF) puff(g,cam,x,y,2,c);
        else if (p->kind==FLAME) {
            unsigned h=hash(p->vx,p->vy);
            if (h%3) continue;
            int lead=(int)(h>>16)%12*(24-p->life)/16;
            x+=p->vx*lead/128; y+=p->vy*lead/128;
            int length=p->life>6 ? 8+(h>>8)%16 : p->life;
            for (int j=length;j>0;j--)
                dot(x-p->vx*j/640,y-p->vy*j/640,j>length/2 ? 0xff4222 : GOLD);
            if (p->life>6) disk(x,y,1,CREAM);
            else dot(x,y,GOLD);
        }
        else if (p->life>14) box(x,y,2,2,c);
        else dot(x,y,c);
    }
    for (int i=0;i<BLASTS;i++) if (blastDistance(g->blasts[i],cam)!=INT_MAX) explosion(&g->blasts[i],cam);
    int target=aiming(g);
    droplets(g,cam); diver(g,cam,target);
    if (!buttons) buttons="BAYX";
    if (g->mode==BUILD) {
        building(g,cam,buttons);
        return;
    }
#ifdef __EMSCRIPTEN__
    if (g->mode==PLAY && g->mouseAim && !g->wheel && target<0) {
        int r=g->dx && g->dy ? 18 : 25;
        int x=cam.x+g->x/128+1+r*g->dx,y=cam.y+g->y/128+1+r*g->dy;
        disk(x,y,4,INK); disk(x,y,3,MINT); disk(x,y,1,INK);
    }
#endif
    if (g->mode!=PLAY) panel(g,buttons);
    if ((g->mode==PLAY && !g->wheel && g->tick<480) || g->mode==PAUSED)
        switchHint(54,3,buttons[0]=='Z',0);
    selection(g);
}
