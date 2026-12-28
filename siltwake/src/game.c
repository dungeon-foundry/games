#include "game.h"
#include <stdlib.h>
#include <string.h>

const Point cores[] = {{65,32}, {135,25}, {26,90}};
const Point bell = {125,89};

static unsigned randomBits(Game *g) {
    g->seed = g->seed * 1664525u + 1013904223u;
    return g->seed >> 16;
}

static int clamp(int x, int lo, int hi) {
    return x < lo ? lo : x > hi ? hi : x;
}

// Piecewise-linear shelf edges. All shelves, including the tank, are earth.
static int edge(int x, const Point *p) {
    while (x > p[1].x) p++;
    return p->y + (x-p->x)*(p[1].y-p->y)/(p[1].x-p->x);
}

void dive(Game *g) {
    static const Point roof[] = {{0,16},{10,8},{22,11},{30,5},{51,6},{61,12},{78,4},
        {96,8},{111,4},{126,7},{144,4},{159,12}};
    static const Point shelf[] = {{0,36},{28,36},{39,41},{54,43},{72,39},{79,44},
        {88,46},{102,42},{116,48},{132,46},{148,38},{159,39}};
    static const Point bed[] = {{0,89},{12,97},{39,99},{53,93},{68,98},{85,103},
        {105,97},{116,100},{138,98},{152,94},{159,85}};
    memset(g,0,sizeof *g);
    g->x=17*SCALE; g->y=32*SCALE; g->dx=g->facing=1;
    for (int x=0;x<W;x++) {
        int base=edge(x,shelf), top=edge(x,roof);
        for (int y=0;y<H;y++) {
            int m=AIR;
            if (y<top || y>=edge(x,bed) || x<5 || x>155) m=ROCK;
            if (y>=base && y<base+9+(x/5)%4 && (x<73 || x>83)) m=ROCK;
            if (x>=29 && x<=51 && y>=9+abs(x-41)*2/3 && y<base)
                m=x<33 || x>=49 || y>=base-3 ? ROCK : SAND;
            int shore=abs(y-26)/3;
            if (x>86-shore && x<156 && y>=14 && y<base)
                m=x<=93+shore || x>=155-shore ? ROCK : WATER;
            // A low arch, a broken central ridge and a second suspended dune.
            if (x<53 && y>=65-x/6 && y<73-x/7) m=ROCK;
            if (x>39 && x<54 && y>=62 && y<79-(x-40)/2) m=ROCK;
            if (x>56 && x<76 && y>=62+abs(x-66) && y<100) m=ROCK;
            if (x>84 && x<120 && y>=73-abs(x-102)/3 && y<83-abs(x-102)/3-x%3) m=ROCK;
            if (x>=89 && x<=115 && y>=54+abs(x-102) && y<73-abs(x-102)/3) m=SAND;
            if (x<2 || x>=W-2 || y<2 || y>=H-2) m=RIM;
            g->cell[y][x]=m;
        }
    }
}

static void spray(Game *g,int x,int y,int kind) {
    Mote *p=&g->motes[g->next];
    g->next=(g->next+1)%MOTES;
    *p=(Mote){x*SCALE,y*SCALE,(int)(randomBits(g)%321)-160,
        -(int)(randomBits(g)%260),12+(int)(randomBits(g)%14),kind};
}

// Two cells of immutable rim let neighbor checks stay branch-free at the edges.
// Sand sinks through water by exchange. Never let a grain enter the suit.
static int grain(Game *g,int x,int y,int d) {
    int m=g->cell[y+1][x+d];
    if (m>=SAND || (abs(x+d-px(g))<=2 && abs(y+1-py(g))<=3)) return 0;
    g->cell[y+1][x+d]=SAND;
    g->cell[y][x]=m;
    return 1;
}

void settle(Game *g) {
    for (int y=H-3;y>=2;y--) {
        int dir=randomBits(g)&1 ? 1 : -1;
        for (int i=2;i<W-2;i++) {
            int x=dir>0 ? i : W-1-i;
            int m=g->cell[y][x];
            if (m==SAND) {
                if (!grain(g,x,y,0) && !grain(g,x,y,dir)) grain(g,x,y,-dir);
            } else if (m==WATER) {
                uint8_t *below=&g->cell[y+1][x];
                int d=0;
                if (*below!=AIR) {
                    if (below[dir]==AIR && g->cell[y][x+dir]<SAND) d=dir;
                    else if (below[-dir]==AIR && g->cell[y][x-dir]<SAND) d=-dir;
                    else continue;
                }
                below[d]=WATER;
                g->cell[y][x]=AIR;
                if (g->cell[y+2][x+d]!=AIR && !(randomBits(g)%12)) spray(g,x+d,y,WATER);
            }
        }
        // Spread a continuous row towards its free ends. Feed from above
        // through a full row, so even a one-cell side outlet can drain a lake.
        for (int x=2;x<W-2;) {
            if (g->cell[y][x]!=WATER) { x++; continue; }
            int a=x, feed=-1;
            while (g->cell[y][x]==WATER) {
                if (g->cell[y-1][x]==WATER) feed=x;
                x++;
            }
            int b=x-1;
            for (int pass=0;pass<2;pass++) {
                int d=pass ? -dir : dir;
                int end=d>0 ? b : a;
                if (g->cell[y][end+d]!=AIR) continue;
                if (feed>=0) g->cell[y-1][feed]=AIR;
                else {
                    if (g->cell[y+1][end+d]!=AIR) continue;
                    g->cell[y][end]=AIR;
                }
                g->cell[y][end+d]=WATER;
                break;
            }
            x++;
        }
    }
}

int clear(const Game *g,int x,int y) {
    if (x<4 || y<5 || x>W-5 || y>H-6) return 0;
    for (int j=y-3;j<=y+3;j++)
        for (int i=x-2;i<=x+2;i++) if (g->cell[j][i]>=SAND) return 0;
    return 1;
}

Point target(const Game *g) {
    int n=g->dx && g->dy ? 15 : 21;
    for (int i=1;i<=n;i++) {
        int x=px(g)+g->dx*i,y=py(g)+g->dy*i;
        // Include the suit's leading edge so a thin lip cannot block a tunnel.
        int blocked=g->cell[y][x]>=SAND;
        if (!g->dy) for (int j=-3;j<=3;j++) blocked |= g->cell[y+j][x]>=SAND;
        if (!g->dx) for (int j=-2;j<=2;j++) blocked |= g->cell[y][x+j]>=SAND;
        if (blocked) {
            n=i+(g->dx && g->dy ? 2 : 3);
            break;
        }
    }
    return (Point){clamp(px(g)+n*g->dx,2,W-3),clamp(py(g)+n*g->dy,2,H-3)};
}

static void blast(Game *g) {
    g->hit=target(g);
    g->cooldown=14;
    for (int j=-RADIUS;j<=RADIUS;j++) for (int i=-RADIUS;i<=RADIUS;i++) {
        int x=g->hit.x+i,y=g->hit.y+j;
        if (x<2 || y<2 || x>=W-2 || y>=H-2 || i*i+j*j>RADIUS*RADIUS) continue;
        int m=g->cell[y][x];
        if (m==ROCK || m==SAND) g->cell[y][x]=AIR;
        if (!(randomBits(g)%(m==AIR ? 42 : 6))) spray(g,x,y,m);
    }
}

static void move(Game *g,int horizontal,int vertical,int boost) {
    int x=px(g),y=py(g),wet=g->cell[y][x]==WATER;
    int max=wet ? 116 : 155;
    g->vx=horizontal ? clamp(g->vx+horizontal*43,-max,max) : g->vx/2;
    if (g->jet>0) g->jet--;
    if (boost && !g->jet) g->jet=27;
    if (g->jet>12 && boost) {
        g->vy=-207;
        spray(g,x,y+3,wet ? WATER : AIR);
        g->motes[(g->next+MOTES-1)%MOTES].vy=196;
    } else if (wet) {
        g->vy=clamp(g->vy+(vertical ? vertical*28 : -12),-132,148);
    } else g->vy=clamp(g->vy+18,-207,246);

    // Every component advances less than one cell per tick. Step up small
    // crater lips only if the entire upward and sideways path is clear.
    int nx=(g->x+g->vx)/SCALE;
    if (!clear(g,nx,y) && !clear(g,x,y+1)) {
        for (int h=1;h<=2 && clear(g,x,y-h);h++) {
            if (clear(g,nx,y-h)) { g->y-=h*SCALE; break; }
        }
    }
    if (clear(g,nx,py(g))) g->x+=g->vx;
    else g->vx=0;
    if (clear(g,px(g),(g->y+g->vy)/SCALE)) g->y+=g->vy;
    else g->vy=0;
    g->grounded=!clear(g,px(g),py(g)+1);
    g->wet=g->cell[py(g)][px(g)]==WATER;
    if (wet!=g->wet) for (int i=0;i<10;i++) spray(g,x,y,WATER);
}

static int near(const Game *g,Point p) {
    int x=px(g)-p.x,y=py(g)-p.y;
    return x*x+y*y<=36;
}

void step(Game *g,int held,int pressed) {
    int keys=held|pressed, dirs=keys&15;
    if (!dirs) g->neutral=1;
    if (g->mode!=PLAY) {
        if (g->mode==WON) {
            if (pressed&START) g->mode=EXIT;
            else if (g->winDelay) g->winDelay--;
            else if (pressed&FIRE) dive(g);
        } else if (pressed&(START|JET)) {
            g->mode=g->mode==RETRY ? PAUSED : PLAY;
            g->choice=0;
        } else if (g->neutral && dirs) {
            g->neutral=0;
            if (dirs&(UP|DOWN)) g->choice=(g->choice+(dirs&UP ? 2 : 1))%3;
        } else if (pressed&FIRE) {
            if (g->mode==RETRY) dive(g);
            else g->mode=(int[]){PLAY,RETRY,EXIT}[g->choice];
        }
        // Capture holds after dive() resets the world, including Start resumes.
        if (g->mode==PLAY) g->blocked=held&(FIRE|JET);
        return;
    }
    if (pressed&START) {
        g->mode=PAUSED; g->choice=g->neutral=0;
        return;
    }
    // A fresh edge also proves release when both events arrived in one tick.
    g->blocked&=held&~pressed;
    keys&=~g->blocked;
    g->tick++;
    int dx=!!(keys&RIGHT)-!!(keys&LEFT),dy=!!(keys&DOWN)-!!(keys&UP);
    if (dx) g->facing=dx;
    if (dx || dy) { g->dx=dx; g->dy=dy; }
    for (int i=0;i<MOTES;i++) {
        Mote *p=&g->motes[i];
        if (!p->life) continue;
        p->life--; p->x+=p->vx; p->y+=p->vy; p->vy+=17;
    }
    if (g->cooldown) g->cooldown--;
    if ((keys&FIRE) && !g->cooldown) blast(g);
    settle(g);
    move(g,keys&BRACE ? 0 : dx,keys&BRACE ? 0 : dy,keys&JET);
    for (int i=0;i<3;i++) if (!(g->found&(1<<i)) && near(g,cores[i])) {
        g->found|=1<<i;
        for (int j=0;j<28;j++) spray(g,px(g),py(g),AIR);
    }
    if (g->found==7 && near(g,bell)) { g->mode=WON; g->winDelay=35; }
}
