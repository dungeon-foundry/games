#include "game.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

const Point home={85,60};

int region(int y) {
    return y<240 ? 0 : y<360 ? 1 : y<600 ? 2 : y<840 ? 3 : 4;
}

static void fill(Game *g,int x,int y,int w,int h,int m) {
    for (int j=y;j<y+h;j++) memset(&g->cell[j][x],m,w);
}

static unsigned randomBits(Game *g) {
    g->seed = g->seed * 1664525u + 1013904223u;
    return g->seed >> 16;
}

static int clamp(int x, int lo, int hi) {
    return x < lo ? lo : x > hi ? hi : x;
}

// Include diagonal neighbors. Empty spans have left > right.
static void wake(Game *g,int left,int right,int top,int bottom) {
    left=clamp(left-1,2,W-3);
    right=clamp(right+1,2,W-3);
    for (int y=clamp(top-1,2,H-3);y<=bottom+1 && y<H-2;y++) {
        if (left<g->left[y]) g->left[y]=left;
        if (right>g->right[y]) g->right[y]=right;
    }
}

// Irregular lobes overlap to form chambers and the bends in passages.
static void hollow(Game *g,int x,int y,int rx,int ry) {
    for (int j=-ry;j<=ry;j++) {
        int r=rx;
        while (r*r*ry*ry+j*j*rx*rx>rx*rx*ry*ry) r--;
        int a=clamp(x-r,2,W-3),b=clamp(x+r,2,W-3);
        if (y+j>=2 && y+j<H-2) memset(&g->cell[y+j][a],AIR,b-a+1);
    }
}

static int range(Game *g,int lo,int hi) {
    return lo+(int)randomBits(g)%(hi-lo+1);
}

static void passage(Game *g,Point a,Point b,int width) {
    int dx=b.x-a.x,dy=b.y-a.y;
    int n=(abs(dx)+abs(dy))/5+1;
    for (int i=0;i<=n;i++) {
        int r=width+range(g,0,3);
        hollow(g,a.x+dx*i/n,a.y+dy*i/n,r,r);
    }
}

static void chamber(Game *g,Point p) {
    int zone=region(p.y);
    int w=range(g,35,69),h=range(g,22,38);
    hollow(g,p.x,p.y,w,h);
    int lobes=range(g,5,10);
    for (int i=0;i<lobes;i++) {
        int x=p.x+range(g,-w,w),y=p.y+range(g,-h/2,h/2);
        // Slender chimneys, stepped galleries, round vaults, fissures and deep sinks.
        switch (zone) {
        case 0: hollow(g,x,y,range(g,8,21),range(g,25,48)); break;
        case 1: fill(g,clamp(x-24,2,W-54),y/12*12,52,range(g,12,24),AIR); break;
        case 2: hollow(g,x,y,30,30); break;
        case 3: passage(g,p,(Point){x,y+range(g,15,62)},8); break;
        case 4: hollow(g,x,y+12,range(g,20,45),range(g,39,66)); break;
        }
    }
}

// Layer a sealed, mineable bowl over a hollow spillway. Vary both banks
// independently. The top stays open to the passage running across the room.
static void basin(Game *g,int x,int y,int w,int depth,int m) {
    int left=range(g,2,7),right=range(g,2,7),lip=range(g,3,7);
    int peak=range(g,-w/3,w/3);
    hollow(g,x,y+depth+20,w,17);
    // A buried ridge can split the load into two independently draining lobes.
    int ridge=(x+y)%3 ? 0 : depth*3/4;
    for (int j=0;j<depth+lip;j++) {
        int a=-w+j/left,b=w-j/right;
        int material=m==WATER && j>=depth-5 ? SAND : m;
        for (int i=a-1;i<=b+1;i++) {
            int floor=depth-clamp(ridge-abs(i-peak)*2,0,ridge);
            int edge=i<a+3 || i>b-3 || j>=floor;
            int dune=m==SAND && j<abs(i-peak)/2;
            g->cell[y+j][x+i]=edge ? ROCK : dune ? AIR : material;
        }
    }
    fill(g,x-w+3,y-34,2*w-5,34,AIR);
    if (m==LAVA) {
        // A thin rock shelf holds loose gold above the melt.
        int a=x+w/3;
        fill(g,a-9,y-9,19,2,ROCK);
        for (int i=-6;i<=6;i++) {
            int h=clamp(7-abs(i),1,5);
            fill(g,a+i,y-9-h,1,h,ORE);
        }
    } else if (m==WATER && w>=30) {
        for (int i=0;i<LOGS;i++) if (!g->logs[i].x) {
            g->logs[i]=(Point){x-w/3,y};
            break;
        }
    }
}

void dive(Game *g,unsigned seed) {
    memset(g,0,sizeof *g);
    g->world=g->seed=seed;
    g->x=102*SCALE; g->y=60*SCALE; g->dx=g->facing=g->grounded=1;
    memset(g->cell,ROCK,sizeof g->cell);
    enum { COLS=8, ROWS=8, DX=W/COLS, DY=H/ROWS };
    Point rooms[ROWS][COLS];
    for (int j=0;j<ROWS;j++) for (int i=0;i<COLS;i++) {
        Point p={i*DX+range(g,61,107),j*DY+range(g,27,48)};
        rooms[j][i]=p;
        chamber(g,p);
        // Each room joins an earlier neighbor. Extra links form loops.
        int link=range(g,0,4);
        if (i && (!j || link<=2)) {
            Point q=rooms[j][i-1],bend={i*DX+range(g,-32,32),j*DY+range(g,15,49)};
            passage(g,q,bend,range(g,7,17));
            passage(g,bend,p,range(g,7,17));
        }
        if (j && (!i || link>=2)) {
            Point q=rooms[j-1][i];
            int x=i*DX+(i==COLS-1 || (i>1 && range(g,0,1)) ? 16 : DX-16);
            Point top={x,q.y},bottom={x,p.y},bend={x+range(g,-8,8),p.y-range(g,33,83)};
            passage(g,q,top,10);
            passage(g,top,bend,range(g,7,16));
            passage(g,bend,bottom,range(g,7,16));
            passage(g,bottom,p,10);
        }
    }
    // Place the nearby lake first so it always has a floating log.
    int lakeWidth=range(g,33,48),lakeDepth=range(g,18,40);
    basin(g,209,59,lakeWidth,lakeDepth,WATER);
    int vent=seed%COLS;
    for (int j=0;j<ROWS;j++) for (int i=0;i<COLS;i++) {
        if (!j && i<2) continue;
        Point p=rooms[j][i];
        int zone=region(p.y),roll=range(g,0,9);
        if (!j && i==2) {
            basin(g,2*DX+range(g,70,95),73,range(g,34,44),10,LAVA);
            continue;
        }
        if (j==5 && i==vent) roll=0;
        if (roll>=8) continue;
        int m=zone==3 && roll<4 ? LAVA : roll<(zone==1 ? 6 : zone==4 ? 1 : 3) ? SAND : WATER;
        int w=range(g,23,zone==4 ? 58 : 51);
        int x=i*DX+clamp(p.x-i*DX,24+w,DX-24-w);
        int y=j*DY+range(g,58,68);
        int depth=m==LAVA ? range(g,6,11) : range(g,13,clamp(w,14,43));
        if (w>=40 && roll==7) {
            basin(g,x-w/2-2,y,w/2-2,clamp(depth,13,w/2),WATER);
            basin(g,x+w/2+2,y-6,w/2-2,depth/2+5,SAND);
        } else basin(g,x,y,w,depth,m);
    }
    // A flat landing, a permanent recall pad and a soft floor over open space.
    fill(g,64,32,89,32,AIR);
    fill(g,72,64,48,7,ROCK);
    fill(g,76,64,16,2,METAL);
    hollow(g,106,94,34,23);
    basin(g,37,55,range(g,21,30),range(g,18,31),SAND);
    for (int y=0;y<H;y++) {
        g->left[y]=2;
        g->right[y]=W-3;
        for (int x=0;x<W;x++)
            if (x<2 || x>=W-2 || y<2 || y>=H-2) g->cell[y][x]=RIM;
    }
}

void newWorld(Game *g) {
    struct timespec now;
    clock_gettime(CLOCK_REALTIME,&now);
    unsigned seed=(unsigned)now.tv_sec*1664525u+(unsigned)now.tv_nsec;
    dive(g,seed==g->world ? seed+1 : seed);
    g->saveNow=NEW_GAME;
}

static void spray(Game *g,int x,int y,int kind) {
    Mote *p=&g->motes[g->next];
    g->next=(g->next+1)%MOTES;
    *p=(Mote){x*SCALE,y*SCALE,(int)(randomBits(g)%321)-160,
        -(int)(randomBits(g)%260),12+(int)(randomBits(g)%14),kind};
}

static int suit(const Game *g,int x,int y) {
    return abs(x-px(g))<=2 && abs(y-py(g))<=3;
}

// Both loose materials sink by exchange, without displacing the diver.
static int grain(Game *g,int x,int y,int d) {
    int m=g->cell[y+1][x+d];
    if (m>=SAND || (d && g->cell[y][x+d]>=SAND) || suit(g,x+d,y+1)) return 0;
    g->cell[y+1][x+d]=g->cell[y][x];
    g->cell[y][x]=m;
    return 1;
}

// Only an actual outflow entrains sediment. Exchange with the arriving
// drop, then ordinary gravity deposits the grain as the current slows.
static void scour(Game *g,int x,int y,int toX,int toY,int drift) {
    if (g->cell[y][x]!=SAND || suit(g,toX,toY)) return;
    g->cell[y][x]=WATER;
    // A jet leaving a lip can carry a grain a few cells past the cut.
    // Stop at the first obstruction or the suit.
    int end=toX;
    for (int i=0;drift && i<3;i++) {
        if (g->cell[toY][end+drift]!=AIR || suit(g,end+drift,toY)) break;
        end+=drift;
    }
    if (end!=toX) {
        g->cell[toY][toX]=AIR;
        wake(g,end,end,toY,toY);
    }
    g->cell[toY][end]=SAND;
}

// Drawing and lift use the same height, including low rock ceilings.
int plume(const Game *g,const Vent *v) {
    int h=0;
    while (h<32 && g->cell[v->y-h-1][v->x]<SAND) h++;
    return h;
}

static int reaches(const Game *g,const Vent *v,int x,int y,int halfHeight) {
    if (!v->life || abs(v->x-x)>5 || y>v->y) return 0;
    int top=v->y-plume(g,v);
    int d=x>v->x ? 1 : -1;
    for (int j=y-halfHeight;j<=y+halfHeight && j<v->y;j++) {
        if (j<top) continue;
        int a=v->x;
        while (a!=x && g->cell[j][a+d]<SAND) a+=d;
        if (a==x) return 1;
    }
    return 0;
}

int steamAt(const Game *g,int x,int y,int halfHeight) {
    for (int i=0;i<VENTS;i++) if (reaches(g,&g->vents[i],x,y,halfHeight)) return 1;
    return 0;
}

// Keep lift at the suit first, then nearby open shafts, then covered sources.
static int ventPriority(const Game *g,const Vent *v) {
    if (!v->life) return -1;
    if (g->cell[v->y-1][v->x]>=SAND) return 0;
    if (reaches(g,v,px(g),py(g),3)) return W+H;
    return W+H-abs(v->x-px(g))-abs(v->y-py(g));
}

static void steam(Game *g,int x,int y) {
    Vent source={x,y,STEAM};
    Vent *slot=NULL;
    int lowest=ventPriority(g,&source);
    for (int i=0;i<VENTS;i++) {
        Vent *v=&g->vents[i];
        if (v->life && v->x==x && v->y==y) {
            slot=v;
            break;
        }
        int priority=ventPriority(g,v);
        if (priority<lowest || (priority==lowest && v->life<(slot ? slot->life : STEAM))) {
            lowest=priority;
            slot=v;
        }
    }
    if (slot) *slot=source;
    for (int j=0;j<3;j++) spray(g,x,y,LAVA);
}

static int outlet(const Game *g,int x,int y,int m) {
    return g->cell[y][x]==AIR && (m==WATER || !suit(g,x,y));
}

static const Point sides[]={{0,-1},{-1,0},{1,0},{0,1}};

static void cool(Game *g,int x,int y) {
    for (int k=0;k<4;k++) {
        int a=x+sides[k].x,b=y+sides[k].y;
        if (g->cell[b][a]!=WATER) continue;
        g->cell[b][a]=AIR;
        g->cell[y][x]=ROCK;
        steam(g,x,y);
        wake(g,x-1,x+1,y-1,y+1);
        return;
    }
}

// Only lava present at the start of the tick melts gold. Mark new liquid
// until the pass ends so scan direction and reload spans cannot extend a seam.
static void react(Game *g,uint8_t melted[H]) {
    enum { MELTING=ORE+1 };
    for (int y=2;y<H-2;y++) {
        int left=g->left[y],right=g->right[y];
        // Bottom-up settling can consume the wake above a moving row
        // before this pass sees the new contact. Include that row's span.
        if (y+1<H-2) {
            if (g->left[y+1]<left) left=g->left[y+1];
            if (g->right[y+1]>right) right=g->right[y+1];
        }
        if (left>right || !memchr(&g->cell[y][left],LAVA,right-left+1)) continue;
        for (int x=left;x<=right;x++) {
            if (g->cell[y][x]!=LAVA) continue;
            for (int k=0;k<4;k++) {
                int a=x+sides[k].x,b=y+sides[k].y;
                if (g->cell[b][a]!=ORE) continue;
                g->cell[b][a]=MELTING;
                melted[b]=1;
                spray(g,a,b,ORE);
                wake(g,a,a,b,b);
            }
            cool(g,x,y);
        }
    }
    // Both old and freshly melted lava must cool before gravity separates them.
    for (int y=2;y<H-2;y++) if (melted[y]) {
        for (int x=g->left[y];x<=g->right[y];x++) {
            if (g->cell[y][x]!=MELTING) continue;
            g->cell[y][x]=LAVA;
            cool(g,x,y);
        }
    }
}

void settle(Game *g) {
    uint8_t melted[H]={0};
    react(g,melted);
    for (int y=H-3;y>=2;y--) {
        int dir=randomBits(g)&1 ? 1 : -1;
        int left=g->left[y],right=g->right[y];
        if (left>right) continue;
        g->left[y]=W;
        g->right[y]=0;
        int first=W,last=0;
        for (int x=dir>0 ? left : right;x>=left && x<=right;x+=dir) {
            int m=g->cell[y][x];
            if (m==SAND || m==ORE) {
                if (!grain(g,x,y,0) && !grain(g,x,y,dir) && !grain(g,x,y,-dir)) continue;
            } else if (m==WATER || m==LAVA) {
                int d=0;
                if (!outlet(g,x,y+1,m)) {
                    if (g->cell[y][x+dir]<SAND && outlet(g,x+dir,y+1,m)) d=dir;
                    else if (g->cell[y][x-dir]<SAND && outlet(g,x-dir,y+1,m)) d=-dir;
                    else continue;
                }
                g->cell[y+1][x+d]=m;
                g->cell[y][x]=AIR;
                if (m==WATER) {
                    if (d && g->cell[y+1][x]==SAND) scour(g,x,y+1,x+d,y+1,d);
                    else if (!((x+y+g->tick)&3)) scour(g,x+dir,y,x+d,y+1,0);
                    if (g->cell[y+2][x+d]!=AIR && !(randomBits(g)%12)) spray(g,x+d,y,WATER);
                }
            } else continue;
            if (x<first) first=x;
            if (x>last) last=x;
        }
        // Spread a continuous liquid row towards its free ends. Feed from above
        // through a full row, so even a one-cell side outlet can drain a lake.
        // A falling cell can split a run. Include both halves, even if
        // the feed or outlet is far beyond the active span.
        int x=left-1;
        while (g->cell[y][x-1]==WATER || g->cell[y][x-1]==LAVA) x--;
        for (;x<=right+1;) {
            int m=g->cell[y][x];
            if (m!=WATER && m!=LAVA) { x++; continue; }
            int a=x, feed=-1;
            while (g->cell[y][x]==m) {
                if (g->cell[y-1][x]==m) feed=x;
                x++;
            }
            int b=x-1;
            for (int pass=0;pass<2;pass++) {
                int d=pass ? -dir : dir;
                int end=d>0 ? b : a;
                if (!outlet(g,end+d,y,m)) continue;
                if (feed>=0) g->cell[y-1][feed]=AIR;
                else {
                    if (g->cell[y+1][end+d]!=AIR) continue;
                    g->cell[y][end]=AIR;
                }
                g->cell[y][end+d]=m;
                if (m==WATER && feed>=0) scour(g,end,y+1,end+d,y,d);
                if (a<first) first=a;
                if (b>last) last=b;
                break;
            }
            if (g->cell[y][x]==m) x++;
        }
        // Include the row supplying water and the diagonal landing sites.
        // Rows below us will consume their new spans on the next tick.
        if (first<=last) wake(g,first-1,last+1,y-1,y+1);
        // A newly molten grain can touch more gold even in a sealed pocket.
        if (melted[y]) wake(g,left,right,y-1,y+1);
    }
}

int clear(const Game *g,int x,int y) {
    if (x<4 || y<5 || x>W-5 || y>H-6) return 0;
    for (int j=y-3;j<=y+3;j++)
        for (int i=x-2;i<=x+2;i++) if (g->cell[j][i]>=SAND) return 0;
    return 1;
}

static int shielded(const Game *g,int x,int y) {
    int dx=x-px(g),dy=y-py(g);
    int n=abs(dx)>abs(dy) ? abs(dx) : abs(dy);
    for (int i=1;i<n;i++) if (g->cell[py(g)+dy*i/n][px(g)+dx*i/n]==METAL) return 1;
    return 0;
}

static int inSwing(const Game *g,int x,int y) {
    int reach=REACH,width=6;
    int diagonal=g->dx && g->dy;
    int forward=x*g->dx+y*g->dy,side=x*g->dy-y*g->dx;
    return forward>=(diagonal ? 0 : 1) && x*x+y*y<=reach*reach &&
           side*side<=width*width*(diagonal ? 2 : 1);
}

static void swing(Game *g) {
    int a=px(g),b=py(g);
    g->cooldown=SWING;
    g->hit=(Point){0};
    for (int j=-REACH;j<=REACH;j++) for (int i=-REACH;i<=REACH;i++) {
        int x=a+i,y=b+j;
        if (x<2 || y<2 || x>=W-2 || y>=H-2) continue;
        if ((!g->dy && j>3) || !inSwing(g,i,j)) continue;
        int m=g->cell[y][x];
        if ((m!=ROCK && m!=SAND) || shielded(g,x,y)) continue;
        g->cell[y][x]=AIR;
        if (!g->hit.x || !(randomBits(g)%8)) {
            g->hit=(Point){x,y};
            spray(g,x,y,m);
        }
    }
    if (g->hit.x) wake(g,a-REACH,a+REACH,b-REACH,b+REACH);
}

// One-way decks only support feet. Dive through with Down, and never
// push a rider into a ceiling or block a swim from underneath.
static int ride(Game *g,int vertical,int boost) {
    int standing=0;
    for (int i=0;i<LOGS;i++) {
        Point *p=&g->logs[i];
        if (!p->x) continue;
        int wet=0,above=0,floor=0,roof=0;
        for (int x=p->x-HALF_LOG;x<=p->x+HALF_LOG;x++) {
            wet+=g->cell[p->y][x]==WATER;
            above+=g->cell[p->y-1][x]==WATER;
            floor|=g->cell[p->y+1][x]>=SAND;
            roof|=g->cell[p->y-1][x]>=SAND;
        }
        int dy=above>HALF_LOG && !roof ? -1 : wet<=HALF_LOG && !floor ? 1 : 0;
        // A rising deck can cross the feet before gravity advances the suit.
        int gap=p->y-(py(g)+4);
        p->y+=dy;
        if (boost || vertical>0 || g->vy<0 || abs(px(g)-p->x)>HALF_LOG+1) continue;
        if ((gap==0 || (gap>0 && gap+dy<=0)) && clear(g,px(g),p->y-4)) {
            g->y=(p->y-4)*SCALE;
            g->vy=0;
            standing=1;
        }
    }
    return standing;
}

static void move(Game *g,int horizontal,int vertical,int boost) {
    int x=px(g),y=py(g),wet=g->cell[y][x]==WATER;
    int max=wet ? 116 : 155;
    g->vx=horizontal ? clamp(g->vx+horizontal*43,-max,max) : g->vx/2;

    // Every component advances less than one cell per tick. Step up small
    // crater lips only if the entire upward and sideways path is clear.
    int nx=(g->x+g->vx)/SCALE;
    if (!clear(g,nx,py(g)) && !clear(g,x,py(g)+1)) {
        for (int h=1;h<=2 && clear(g,x,py(g)-h);h++) {
            if (clear(g,nx,py(g)-h)) { g->y-=h*SCALE; break; }
        }
    }
    if (clear(g,nx,py(g))) g->x+=g->vx;
    else g->vx=0;

    // Gravity can reverse an ascent on the very tick a deck reaches the feet.
    if (!wet) g->vy=clamp(g->vy+18,-207,246);
    int standing=ride(g,vertical,boost);
    if (boost) {
        g->vy=-250;
        spray(g,x,y+3,wet ? WATER : AIR);
        g->motes[(g->next+MOTES-1)%MOTES].vy=196;
    } else if (steamAt(g,px(g),py(g),3)) {
        g->vy=-224;
        standing=0;
    } else if (wet && !standing) {
        g->vy=clamp(g->vy+(vertical ? vertical*28 : -12),-132,148);
    }
    if (clear(g,px(g),(g->y+g->vy)/SCALE)) g->y+=g->vy;
    else g->vy=0;
    // Sand resting against the suit may now be free to fall.
    if (px(g)!=x || py(g)!=y) wake(g,x-2,x+2,y-3,y+3);
    g->grounded=standing || !clear(g,px(g),py(g)+1);
    g->wet=g->cell[py(g)][px(g)]==WATER;
    if (wet!=g->wet) for (int i=0;i<10;i++) spray(g,x,y,WATER);
}

int atHome(const Game *g) {
    int x=px(g)-home.x,y=py(g)-home.y;
    return x*x+y*y<=18*18;
}

static void tell(Game *g,int message) {
    g->notice=message;
    g->timer=125;
}

// Checkpoint and recall share a safe landing search. In a sand-filled
// shaft the player can always recall to the starter platform.
int relocate(Game *g,Point p) {
    int found=0;
    int radius=p.x==home.x && p.y==home.y ? 7 : 22;
    for (int r=0;r<=radius && !found;r++) {
        for (int j=-r;j<=r && !found;j++) for (int i=-r;i<=r;i++) {
            int x=p.x+i,y=p.y+j;
            if ((abs(i)!=r && abs(j)!=r) || !clear(g,x,y)) continue;
            if (g->cell[y+4][x]==LAVA) continue;
            p=(Point){x,y}; found=1;
            break;
        }
    }
    if (!found) {
        p=home;
        fill(g,p.x-2,p.y-3,5,7,AIR);
        wake(g,p.x-2,p.x+2,p.y-3,p.y+3);
    }
    wake(g,px(g)-2,px(g)+2,py(g)-3,py(g)+3);
    g->x=p.x*SCALE; g->y=p.y*SCALE;
    g->vx=g->vy=g->cooldown=g->pumping=0;
    g->grace=150;
    g->wet=g->cell[p.y][p.x]==WATER;
    g->grounded=!clear(g,p.x,p.y+1);
    return found;
}

// A diagonal step needs at least one open side, even at the nozzle tip.
static int pumpStep(const Game *g,int x,int y,int a,int b) {
    return g->cell[b][a]<SAND && (g->cell[y][a]<SAND || g->cell[b][x]<SAND);
}

static int pumpCell(const Game *g,int x,int y,int i,int j,int material) {
    int a=x+i,b=y+j;
    if (a<2 || a>=W-2 || b<2 || b>=H-2 || g->cell[b][a]!=material) return 0;
    for (int k=4;k>=0;k--) {
        int u=x+i*k/5,v=y+j*k/5;
        if (!pumpStep(g,a,b,u,v)) return 0;
        a=u; b=v;
    }
    return 1;
}

int waterInReach(const Game *g) {
    for (int j=-4;j<=4;j++) for (int i=-4;i<=4;i++)
        if (pumpCell(g,px(g),py(g),i,j,WATER)) return 1;
    return 0;
}

// Intake around the suit, discharge along the aim direction. Trace the
// nozzle through open cells so it cannot inject water behind an intact wall.
static void pump(Game *g) {
    int x=px(g),y=py(g),in=g->pumping==1;
    if (!in) {
        for (int k=0;k<16;k++) {
            if (!pumpStep(g,x,y,x+g->dx,y+g->dy)) break;
            x+=g->dx; y+=g->dy;
        }
    }
    int n=0,limit=clamp(in ? CAPACITY-g->tank : g->tank,0,10);
    for (int j=-4;j<=4 && n<limit;j++) for (int i=-4;i<=4 && n<limit;i++) {
        if (!pumpCell(g,x,y,i,j,in ? WATER : AIR)) continue;
        g->cell[y+j][x+i]=in ? AIR : WATER;
        g->tank+=in ? 1 : -1;
        spray(g,x+i,y+j,WATER);
        n++;
    }
    if (n) wake(g,x-4,x+4,y-4,y+4);
}

static void checkHeat(Game *g) {
    if (g->grace || steamAt(g,px(g),py(g),3)) return;
    for (int j=-4;j<=4;j++) for (int k=-3;k<=3;k++) {
        if (g->cell[py(g)+j][px(g)+k]!=LAVA) continue;
        relocate(g,home);
        tell(g,HEAT);
        g->saveNow=CHECKPOINT;
        return;
    }
}

static void menu(Game *g,int held,int pressed) {
    int dirs=(held|pressed)&15;
    if (g->mode==NEW_WORLD) {
        if (pressed&(START|JET) || ((pressed&FIRE) && !g->choice)) {
            g->mode=PAUSED; g->choice=0;
        } else if (g->neutral && dirs) {
            g->neutral=0;
            if (dirs&(LEFT|RIGHT)) g->choice=!!(dirs&RIGHT);
        } else if (pressed&FIRE) newWorld(g);
    } else if (g->mode==FAILED || g->mode==DISCARD) {
        if (pressed&(START|JET)) g->mode=g->exitFrom;
        else if (g->mode==FAILED && (pressed&FIRE)) g->mode=EXIT;
        else if (g->mode==FAILED && (pressed&USE)) g->mode=DISCARD;
        else if (g->mode==DISCARD && (pressed&FIRE)) g->mode=EXIT;
    } else if (pressed&(START|JET)) {
        g->mode=PLAY;
    } else if (g->neutral && dirs) {
        g->neutral=0;
        int n=4;
        if (dirs&(UP|DOWN)) g->choice=(g->choice+(dirs&UP ? n-1 : 1))%n;
    } else if (pressed&FIRE) {
        if (!g->choice) g->mode=PLAY;
        else if (g->choice==3) g->mode=EXIT;
        else if (g->choice==1) {
            int here=atHome(g);
            if (g->trip.x && here) {
                if (!relocate(g,g->trip)) tell(g,RETURN_BLOCKED);
                g->trip=(Point){0};
            } else {
                if (!here && (!g->trip.x || py(g)>=g->trip.y)) g->trip=(Point){px(g),py(g)};
                relocate(g,home);
            }
            g->saveNow=CHECKPOINT;
            g->mode=PLAY;
        } else {
            g->mode=NEW_WORLD; g->choice=g->neutral=0;
        }
    }
    if (g->mode==PLAY) { g->blocked=held; g->pumping=0; }
}

void step(Game *g,int held,int pressed) {
    int keys=held|pressed;
    if (!(keys&15)) g->neutral=1;
    if (g->mode!=PLAY) {
        menu(g,held,pressed);
        return;
    }
    if (pressed&START) {
        g->mode=PAUSED; g->choice=g->neutral=0;
        g->saveNow=CHECKPOINT;
        return;
    }
    g->blocked&=held&~pressed;
    keys&=~g->blocked;
    g->tick++;
    if (g->timer) g->timer--;
    if (g->grace) g->grace--;
    for (int i=0;i<VENTS;i++) if (g->vents[i].life) g->vents[i].life--;
    for (int i=0;i<MOTES;i++) {
        Mote *p=&g->motes[i];
        if (!p->life) continue;
        p->life--; p->x+=p->vx; p->y+=p->vy;
        p->vy+=p->kind==LAVA ? -10 : 17;
    }
    int dx=!!(keys&RIGHT)-!!(keys&LEFT),dy=!!(keys&DOWN)-!!(keys&UP);
    if (dx) g->facing=dx;
    if (dx || dy) { g->dx=dx; g->dy=dy; }
    if (!(keys&USE)) g->pumping=0;
    if (pressed&USE) g->pumping=g->tank ? 2 : 1;
    if (g->pumping) pump(g);
    if (g->cooldown) g->cooldown--;
    if ((keys&FIRE) && !g->cooldown) swing(g);
    settle(g);
    move(g,keys&BRACE ? 0 : dx,keys&BRACE ? 0 : dy,keys&JET);
    checkHeat(g);
}
