#include "game.h"
#include <stdlib.h>
#include <string.h>

const Point home={85,60}, reactor={858,591}, chest={49,191};
const Point engine[]={{246,214},{480,340},{720,476}};
const Point valve[]={{447,319},{513,319}};
const Point people[]={{135,54},{282,203},{445,280},{757,463}};
const Point vein[]={
    {120,60},{145,70},{94,105},{38,106},{197,73},{337,80},{622,88},{836,108},
    {114,159},{213,211},{313,274},{465,290},{513,249},{691,424},{597,488},{352,608},
    {72,322},{771,375}
};
const Point lair[]={{357,212},{575,350},{630,449},{397,555},{796,577}};

int region(int y) {
    return y<132 ? 0 : y<260 ? 1 : y<DEPTH ? 2 : y<520 ? 3 : 4;
}

static void fill(Game *g,int x,int y,int w,int h,int m) {
    for (int j=y;j<y+h;j++) memset(&g->cell[j][x],m,w);
}

// Dig through the reservoir floors. The brass walls keep the catchment
// intact even after a deep cut. Only the two levers open the sluices.
static void chamber(Game *g,int i) {
    int x=engine[i].x,y=engine[i].y;
    fill(g,x-39,y-75,79,80,AIR);
    fill(g,x-24,y-66,49,69,METAL);
    fill(g,x-22,y-66,45,66,AIR);
    fill(g,x-22,y-66,45,16,WATER);
    fill(g,x-22,y-50,45,10,ROCK);
    if (i==1) {
        fill(g,x,y-66,1,66,METAL);
        fill(g,x-22,y-32,45,2,METAL);
        for (int a=0;a<2;a++) fill(g,valve[a].x-6,valve[a].y+4,13,3,ROCK);
    }
    if (i==2) fill(g,x-22,y-31,45,1,LAVA);
    // A landing and a captive on the outside of each machine.
    fill(g,x+25,y-7,15,4,ROCK);
}

static void expedition(Game *g) {
    fill(g,36,32,76,32,AIR);
    fill(g,76,64,16,2,METAL);
    for (int i=0;i<3;i++) chamber(g,i);
    // Steam vents and hanging molten shelves.
    for (int i=0;i<5;i++) {
        int x=53+i*139,y=i==4 ? 477 : 421+17*(i%3); // Below the third lair.
        if (i==4) fill(g,x-3,y-9,3,13,ROCK); // Dig through to release the adjacent basin.
        fill(g,x,y-9,64,9,AIR);
        fill(g,x,y,64,4,LAVA);
        fill(g,x,y+4,64,6,ROCK);
    }
    for (int i=0;i<BEASTS;i++) {
        int x=lair[i].x,y=lair[i].y;
        fill(g,x-36,y-14,73,28,AIR);
        fill(g,x-36,y+14,73,5,ROCK);
        if (i!=2) {
            fill(g,x-15,y-33,31,18,ROCK);
            fill(g,x-12,y-33,25,14,SAND);
        }
    }
    fill(g,reactor.x-44,reactor.y-24,89,35,AIR);
    for (int i=0;i<VEINS;i++) {
        Point v=vein[i];
        // Sealed geodes show up as hollows on the sonar chart.
        if (i>=VEINS-2) {
            fill(g,v.x-21,v.y-16,43,33,ROCK);
            fill(g,v.x-15,v.y-11,31,23,AIR);
        }
        fill(g,v.x-3,v.y-3,7,7,ROCK);
    }
    for (int i=0;i<PEOPLE;i++) {
        Point p=people[i];
        fill(g,p.x-4,p.y-4,9,8,AIR);
        fill(g,p.x-4,p.y+4,9,3,ROCK);
    }
}
static unsigned randomBits(Game *g) {
    g->seed = g->seed * 1664525u + 1013904223u;
    return g->seed >> 16;
}

static int clamp(int x, int lo, int hi) {
    return x < lo ? lo : x > hi ? hi : x;
}

// Join vertical cross-sections to form a ledge, arch or spire.
typedef struct { int x, top, bottom; } Slice;
static void ridge(Game *g,const Slice *p) {
    for (;p[1].x>p->x;p++) {
        int span=p[1].x-p->x;
        for (int i=0;i<=span;i++) {
            int top=p->top+i*(p[1].top-p->top)/span;
            int bottom=p->bottom+i*(p[1].bottom-p->bottom)/span;
            for (int y=top;y<=bottom;y++) g->cell[y][p->x+i]=ROCK;
        }
    }
}
#define RIDGE(...) ridge(g,(const Slice[]){__VA_ARGS__,{0,0,0}})

// Tapered cisterns have thin floors. A side cut skims the surface,
// a low cut drains the whole column onto the ledges below.
static void basin(Game *g,int left,int right,int top,int floor,int material) {
    for (int y=top;y<floor+7;y++) {
        int a=left+(y-top)/4, b=right-(y-top)/(3+left%5);
        for (int x=a;x<=b;x++) {
            if (material==SAND && y<top+abs(x-(left+right)/2)*2/3) continue;
            int wall=x<a+6 || x>b-6 || y>=floor;
            g->cell[y][x]=wall ? ROCK : material;
        }
    }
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

void dive(Game *g) {
    memset(g,0,sizeof *g);
    g->x=102*SCALE; g->y=60*SCALE; g->dx=g->facing=1;

    RIDGE({0,0,36},{28,0,9},{56,0,20},{64,0,35},{73,0,12},{108,0,21},
          {139,0,10},{178,0,18},{210,0,6},{244,0,41},{257,0,13},{294,0,9},
          {308,0,27},{329,0,18},{341,0,38},{367,0,9},{420,0,17},{451,0,7},{479,0,33});
    RIDGE({479,0,33},{516,0,13},{552,0,58},{565,0,18},{633,0,8},{675,0,15},
          {714,0,52},{727,0,22},{784,0,14},{820,0,28},{877,0,8},{924,0,21},{959,0,64});

    // Launch shelf. Cut the foot of the dune to bury the bridge below.
    RIDGE({0,71,91},{26,53,78},{40,61,68},{62,58,66});
    RIDGE({81,65,77},{94,64,73},{111,64,73},{130,69,76},{151,65,74});
    basin(g,112,147,35,64,SAND);
    basin(g,161,226,32,78,WATER);
    RIDGE({190,80,85},{198,57,84},{202,77,83});
    RIDGE({235,72,80},{268,49,66},{281,58,80},{287,64,72});
    basin(g,274,325,41,68,SAND);
    RIDGE({319,79,91},{355,53,64},{366,78,88});
    basin(g,369,466,33,83,WATER);
    RIDGE({422,81,92},{436,55,90},{447,83,91});

    // West vault. A split aqueduct feeds a deep sump through two narrow throats.
    RIDGE({12,119,135},{38,99,114},{64,101,119},{79,116,158},{88,120,166});
    RIDGE({77,111,118},{115,99,108},{164,121,129},{181,113,118});
    basin(g,7,82,161,196,WATER);
    RIDGE({27,193,201},{32,174,197},{39,188,198},{43,195,200});
    RIDGE({99,198,217},{116,133,202},{133,181,198},{154,174,193});
    basin(g,135,187,144,177,SAND);
    RIDGE({0,235,255},{41,218,229},{64,236,262},{76,227,249});
    basin(g,37,96,247,271,SAND);

    // Middle falls spill from the upper lake onto steps and into the hourglass.
    RIDGE({201,103,114},{229,117,129},{262,96,116},{274,114,142});
    RIDGE({178,146,153},{213,130,142},{234,137,157});
    basin(g,228,306,155,192,WATER);
    RIDGE({246,155,163},{254,147,168},{272,149,157},{278,156,160});
    RIDGE({155,234,264},{191,205,214},{212,213,225},{221,226,252});
    basin(g,172,211,183,208,SAND);
    RIDGE({241,222,247},{267,211,221},{301,223,248},{308,232,248});
    basin(g,251,299,204,222,SAND);
    RIDGE({105,264,271},{133,238,266},{145,248,255});
    RIDGE({156,268,283},{200,247,256},{214,268,278});
    RIDGE({249,262,273},{270,247,261},{289,257,280});

    // East organ pipes, hanging sand and a flooded crossing.
    RIDGE({293,119,131},{315,94,185},{324,104,161},{345,118,127});
    RIDGE({340,193,211},{355,144,206},{371,178,218},{398,172,193});
    basin(g,366,415,130,168,SAND);
    RIDGE({403,110,117},{430,100,122},{441,121,151},{459,109,138},{479,101,123});
    basin(g,411,473,181,222,WATER);
    RIDGE({319,284,305},{336,231,275},{347,251,267},{368,236,259});
    RIDGE({375,227,241},{396,212,227},{424,238,248},{453,246,253});
    basin(g,361,406,263,304,WATER);

    // The old floor breaks into arches above the long descent.
    RIDGE({0,263,361},{30,312,334},{81,300,322},{97,317,358},{109,314,346});
    RIDGE({136,301,341},{167,287,310},{210,306,325},{218,308,359});
    RIDGE({247,312,346},{272,289,314},{308,319,333},{363,302,325},{394,312,357});
    RIDGE({415,290,313},{451,286,303},{494,254,286},{523,282,312});

    // Crown lake. Three needles divide the upper pool, with two spillways
    // converging on the tilted bowl below.
    basin(g,498,568,84,133,SAND);
    RIDGE({482,135,151},{539,128,168},{566,147,190},{597,151,167});
    basin(g,579,685,43,99,WATER);
    RIDGE({609,98,118},{623,70,113},{641,102,146},{650,98,110});
    RIDGE({682,108,130},{709,87,120},{738,113,154},{765,102,118});
    basin(g,747,918,44,114,WATER);
    for (int i=0;i<3;i++) {
        int x=779+52*i;
        RIDGE({x,111,125},{x+12,76-i*9,132+i*9},{x+24,110,123});
    }
    RIDGE({630,182,203},{681,149,162},{698,167,196},{723,151,174});
    basin(g,739,797,166,202,SAND);
    RIDGE({790,185,201},{829,168,180},{878,196,219},{912,167,191},{959,154,172});
    basin(g,774,903,222,266,WATER);
    RIDGE({891,255,272},{927,204,290},{959,235,278});

    // A chain of slanting fins flanks the central shaft.
    for (int i=0;i<4;i++) {
        int x=490+32*(i%2), y=203+86*i;
        RIDGE({x,y,y+21},{x+54,y-31,y+4},{x+99,y-43,y-22},{x+109,y-37,y-9});
        RIDGE({x+129,y-12,y+5},{x+148,y-16,y+22},{x+207,y+10,y+39},{x+224,y+7,y+24});
        basin(g,x+138,x+201,y-47,y-5,i%2 ? WATER : SAND);
    }
    RIDGE({744,307,331},{796,298,323},{818,327,374},{848,310,337},{879,316,348});
    basin(g,873,951,303,362,SAND);
    RIDGE({823,391,409},{856,359,375},{884,390,412},{921,369,402},{959,374,443});

    // West descent. Staggered funnels drop sand into a deep, forked lake.
    basin(g,15,85,354,410,WATER);
    RIDGE({0,413,455},{52,406,428},{103,426,454},{128,406,427});
    basin(g,110,172,349,395,SAND);
    RIDGE({170,388,421},{196,376,392},{232,395,414},{257,356,399});
    basin(g,257,371,359,412,WATER);
    RIDGE({282,409,434},{314,391,442},{344,412,426},{363,434,472});
    RIDGE({399,380,417},{435,329,400},{453,366,468},{472,395,427});
    RIDGE({0,482,527},{46,460,495},{87,481,517},{133,464,478});
    basin(g,77,136,446,481,SAND);
    RIDGE({161,470,488},{206,436,451},{225,449,491},{248,437,462},{273,463,485});
    basin(g,49,274,513,611,WATER);
    RIDGE({81,602,621},{99,557,628},{117,591,617},{132,540,627},{145,606,622});
    RIDGE({187,610,621},{202,543,624},{216,568,627},{233,529,621},{246,606,615});

    // Broken viaduct. Each suspended arch carries a different load.
    for (int i=0;i<3;i++) {
        int x=288+i*132,y=494+24*(i%2);
        RIDGE({x,y+11,y+91},{x+19,y-9,y+52},{x+48,y-18,y+4},
              {x+82,y-13,y+15},{x+106,y+5,y+69},{x+115,y+8,y+46});
        basin(g,x+18,x+98,y-46,y-10,i==1 ? SAND : WATER);
    }
    basin(g,335,423,570,613,SAND);
    basin(g,506,616,582,628,WATER);

    // Bell dock. A split staircase descends past a hanging reservoir.
    RIDGE({704,446,488},{747,403,441},{779,423,452},{801,415,444});
    basin(g,801,934,430,503,WATER);
    RIDGE({845,498,516},{871,457,532},{884,496,510},{904,489,509});
    for (int i=0;i<4;i++) {
        int x=647+i*39,y=504+i*26;
        RIDGE({x,y,y+14},{x+25,y-3,y+22},{x+42,y+5,y+37});
    }
    RIDGE({906,561,574},{924,526,606},{959,537,580});
    RIDGE({0,545,659},{39,614,659},{87,636,659},{177,622,659},{233,643,659},
          {301,608,659},{388,637,659},{466,584,659},{493,622,659},{553,646,659},
          {621,613,659},{680,627,659},{729,606,659},{784,642,659},{829,602,659},
          {888,602,659},{927,624,659},{959,585,659});

    expedition(g);
    for (int y=0;y<H;y++) {
        g->left[y]=2;
        g->right[y]=W-3;
    }
    for (int y=0;y<H;y++) for (int x=0;x<W;x++)
        if (x<2 || x>=W-2 || y<2 || y>=H-2) g->cell[y][x]=RIM;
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
        int left=g->left[y],right=g->right[y];
        if (left>right) continue;
        g->left[y]=W;
        g->right[y]=0;
        int first=W,last=0;
        for (int x=dir>0 ? left : right;x>=left && x<=right;x+=dir) {
            int m=g->cell[y][x];
            if (m==LAVA) {
                // Consume only the touching drop. The crust can be drilled.
                int a=x,b=y;
                if (g->cell[y-1][x]==WATER) b--;
                else if (g->cell[y][x-1]==WATER) a--;
                else if (g->cell[y][x+1]==WATER) a++;
                else if (g->cell[y+1][x]==WATER) b++;
                else continue;
                g->cell[b][a]=AIR;
                g->cell[y][x]=ROCK;
                for (int j=0;j<3;j++) spray(g,x,y,LAVA);
                if (y==engine[2].y-31 && abs(x-engine[2].x)<=22 && !g->cooled) {
                    g->cooled=1; g->saveNow=CHECKPOINT;
                    g->notice=COOLED; g->timer=135;
                }
            } else if (m==SAND) {
                if (!grain(g,x,y,0) && !grain(g,x,y,dir) && !grain(g,x,y,-dir)) continue;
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
            } else continue;
            if (x<first) first=x;
            if (x>last) last=x;
        }
        // Spread a continuous row towards its free ends. Feed from above
        // through a full row, so even a one-cell side outlet can drain a lake.
        // A falling cell can split a run. Include both halves, even if
        // the feed or outlet is far beyond the active span.
        int x=left-1;
        while (g->cell[y][x-1]==WATER) x--;
        for (;x<=right+1;) {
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
                if (a<first) first=a;
                if (b>last) last=b;
                break;
            }
            x++;
        }
        // Include the row supplying water and the diagonal landing sites.
        // Rows below us will consume their new spans on the next tick.
        if (first<=last) wake(g,first-1,last+1,y-1,y+1);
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

// Do not cut through a sealed tank from the outside. A shot beside a
// machine must still be able to clear the ground on the diver's side.
static int shielded(const Game *g,int x,int y) {
    int dx=x-px(g),dy=y-py(g);
    int n=abs(dx)>abs(dy) ? abs(dx) : abs(dy);
    for (int i=1;i<n;i++) if (g->cell[py(g)+dy*i/n][px(g)+dx*i/n]==METAL) return 1;
    return 0;
}

static void blast(Game *g) {
    g->hit=target(g);
    int r=g->gear&DRILL ? 14 : RADIUS;
    g->cooldown=g->gear&DRILL ? 8 : 14;
    wake(g,g->hit.x-r,g->hit.x+r,g->hit.y-r,g->hit.y+r);
    for (int j=-r;j<=r;j++) for (int i=-r;i<=r;i++) {
        int x=g->hit.x+i,y=g->hit.y+j;
        if (x<2 || y<2 || x>=W-2 || y>=H-2 || i*i+j*j>r*r) continue;
        int m=g->cell[y][x];
        if (m==ROCK || m==SAND) {
            if (shielded(g,x,y)) continue;
            g->cell[y][x]=AIR;
        }
        if (m<=ROCK && !(randomBits(g)%(m==AIR ? 42 : 6))) spray(g,x,y,m);
    }
}

static void move(Game *g,int horizontal,int vertical,int boost) {
    int x=px(g),y=py(g),wet=g->cell[y][x]==WATER;
    int max=wet ? 116 : 155;
    g->vx=horizontal ? clamp(g->vx+horizontal*43,-max,max) : g->vx/2;
    if (g->jet>0) g->jet--;
    if (boost && (!g->jet || (g->gear&PACK))) g->jet=27;
    if (g->jet>12 && boost) {
        g->vy=g->gear&PACK ? -250 : -207;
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
    // Sand resting against the suit may now be free to fall.
    if (px(g)!=x || py(g)!=y) wake(g,x-2,x+2,y-3,y+3);
    g->grounded=!clear(g,px(g),py(g)+1);
    g->wet=g->cell[py(g)][px(g)]==WATER;
    if (wet!=g->wet) for (int i=0;i<10;i++) spray(g,x,y,WATER);
}

static int closeTo(const Game *g,Point p,int r) {
    int x=px(g)-p.x,y=py(g)-p.y;
    return x*x+y*y<=r*r;
}

static void tell(Game *g,int message) {
    g->notice=message;
    g->timer=125;
}

static void reward(Game *g,Point p,int message) {
    for (int j=0;j<25;j++) spray(g,p.x,p.y,AIR);
    tell(g,message);
    g->saveNow=CHECKPOINT;
}

int gems(const Game *g) {
    return __builtin_popcount(g->mined)+__builtin_popcount(g->rescued)
           +3*g->loot-__builtin_popcount(g->gear);
}

int action(const Game *g) {
    if (closeTo(g,home,12)) return SHOPPING;
    for (int i=0;i<2;i++)
        if (!(g->valves&(1<<i)) && closeTo(g,valve[i],10)) return VALVE_L+i;
    if (closeTo(g,reactor,13)) return REACTOR;
    return g->gear&PUMP ? SIPHON : NONE;
}

// Checkpoint and recall share a safe landing search. In a sand-filled
// shaft the player can always recall to the starter platform.
int relocate(Game *g,Point p) {
    int found=0;
    int radius=p.x==home.x && p.y==home.y ? 7 : 22;
    for (int r=0;r<=radius && !found;r++) {
        for (int j=-r;j<=r && !found;j++) for (int i=-r;i<=r;i++) {
            int x=p.x+i,y=p.y+j;
            if ((abs(i)!=r && abs(j)!=r) || !clear(g,x,y) || (y>=DEPTH && !(g->gear&SUIT))) continue;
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
    g->vx=g->vy=g->jet=g->cooldown=g->pumping=0;
    g->grace=150;
    g->wet=g->cell[p.y][p.x]==WATER;
    g->grounded=!clear(g,p.x,p.y+1);
    return found;
}

// Intake around the suit, discharge just short of the crosshair. Trace the
// nozzle through open cells so it cannot inject water behind an intact wall.
static void pump(Game *g) {
    int x=px(g),y=py(g),in=g->pumping==1;
    if (!in) {
        for (int k=0;k<16;k++) {
            if (g->cell[y+g->dy][x+g->dx]>=SAND) break;
            x+=g->dx; y+=g->dy;
        }
    }
    int n=0;
    for (int j=-4;j<=4 && n<10;j++) for (int i=-4;i<=4 && n<10;i++) {
        int a=x+i,b=y+j;
        if (a<2 || a>=W-2 || b<2 || b>=H-2) continue;
        if (in ? g->tank==CAPACITY : !g->tank) continue;
        if (g->cell[b][a]!=(in ? WATER : AIR)) continue;
        if (i || j) {
            int blocked=0;
            for (int k=1;k<5;k++) blocked|=g->cell[y+j*k/5][x+i*k/5]>=SAND;
            if (blocked) continue;
        }
        g->cell[b][a]=in ? AIR : WATER;
        g->tank+=in ? 1 : -1;
        spray(g,a,b,WATER);
        n++;
    }
    if (n) wake(g,x-4,x+4,y-4,y+4);
}

void measure(Game *g) {
    for (int i=0;i<3;i++) {
        Point p=engine[i];
        for (int side=0;side<2;side++) {
            int n=0;
            for (int j=1;j<=16;j++) for (int k=1;k<=22;k++)
                n+=g->cell[p.y-j][p.x+(side ? k : -k)]==WATER;
            g->level[i][side]=n/22;
        }
    }
}

static void hydraulics(Game *g) {
    measure(g);
    for (int i=0;i<3;i++) {
        if (g->engines&(1<<i)) continue;
        Point p=engine[i];
        int *level=g->level[i];
        if (level[0]>=LEVEL && level[1]>=LEVEL && (i!=1 || g->valves==3) && (i!=2 || g->cooled)) {
            g->engines|=1<<i;
            g->checkpoint=i+1;
            reward(g,p,CHARGED);
            continue;
        }
        // Renewable springs are inside the tank walls. Feed both halves
        // independently, even after the whole shelf has been excavated.
        for (int a=-1;a<=1;a+=2) {
            if (i==1 && level[a>0]>=LEVEL) continue;
            int x=p.x+a*12,y=p.y-66;
            for (int k=-3;k<=3;k++) if (g->cell[y][x+k]==AIR) {
                g->cell[y][x+k]=WATER;
                wake(g,x+k,x+k,y,y);
            }
        }
    }
}

Point beast(const Game *g,int i) {
    Point p=lair[i];
    int t=(g->tick/3+23*i)%80;
    p.x+=abs(t-40)-20;
    p.y+=abs(t%16-8)/2-2;
    return p;
}

static void encounters(Game *g) {
    int danger=0;
    for (int i=0;i<BEASTS;i++) {
        if (g->slain&(1<<i)) continue;
        Point p=beast(g,i);
        int buried=0;
        for (int j=-4;j<=4;j++) for (int k=-6;k<=6;k++)
            buried+=g->cell[p.y+j][p.x+k]==SAND;
        if (buried>=8 || (g->cooldown && abs(g->hit.x-p.x)<13 && abs(g->hit.y-p.y)<10)) {
            g->slain|=1<<i;
            reward(g,p,FELL);
        } else if (closeTo(g,p,i>=3 ? 13 : 8)) danger=BITE;
    }
    int x=px(g),y=py(g);
    for (int j=-4;j<=4;j++) for (int k=-3;k<=3;k++)
        if (g->cell[y+j][x+k]==LAVA) danger=HEAT;
    if (!g->grace && danger) {
        Point p=home;
        if (g->checkpoint) {
            p=engine[g->checkpoint-1];
            p.x+=32; p.y-=12;
        }
        relocate(g,p);
        tell(g,danger);
        return;
    }
    for (int i=0;i<VEINS;i++) if (!(g->mined&(1<<i)) && g->cell[vein[i].y][vein[i].x]!=ROCK) {
        g->mined|=1<<i;
        reward(g,vein[i],MINED);
    }
    for (int i=0;i<PEOPLE;i++) if (!(g->rescued&(1<<i)) && closeTo(g,people[i],7)) {
        g->rescued|=1<<i;
        reward(g,people[i],RESCUED);
        if (__builtin_popcount(g->rescued)==1) {
            fill(g,62,64,14,2,METAL);
            wake(g,62,75,64,65);
        }
    }
    if (!g->loot && closeTo(g,chest,8) && g->cell[chest.y][chest.x]==AIR) {
        g->loot=1;
        reward(g,chest,LOOT);
    }
}

static void rise(Game *g);

static void interact(Game *g,int held,int pressed) {
    if (!(held&USE)) g->pumping=0;
    if (pressed&USE) {
        int a=action(g);
        if (a==SHOPPING) {
            g->mode=SHOP; g->choice=g->neutral=0;
        } else if (a==VALVE_L || a==VALVE_R) {
            int i=a-VALVE_L;
            Point p=engine[1];
            g->valves|=1<<i;
            fill(g,p.x+(i ? 1 : -22),p.y-32,22,2,AIR);
            wake(g,p.x-22,p.x+22,p.y-32,p.y-31);
            reward(g,valve[i],REPAIRED);
        } else if (a==REACTOR && g->engines==7) {
            g->mode=RISING;
            rise(g);
            g->saveNow=CHECKPOINT;
        } else if (a==SIPHON) g->pumping=g->tank ? 2 : 1;
    }
    if (g->pumping) pump(g);
}

static void rise(Game *g) {
    int y=reactor.y-g->ascent;
    // The palace cuts a widening arch through the actual water and strata.
    for (int i=-56;i<=56;i++) {
        int top=y-32+abs(i)/3;
        for (int j=top<2 ? 2 : top;j<=y+13;j++) {
            int x=reactor.x+i,m=g->cell[j][x];
            if (m==AIR) continue;
            if (!(randomBits(g)%6)) spray(g,x,j,m==WATER ? WATER : ROCK);
            g->cell[j][x]=AIR;
        }
    }
    wake(g,reactor.x-56,reactor.x+56,y-32,y+13);
    settle(g);
    relocate(g,(Point){reactor.x,y});
    if (y<=30) {
        g->mode=WON; g->winDelay=45; g->saveNow=CHECKPOINT;
    } else g->ascent++;
}

static void menu(Game *g,int held,int pressed) {
    int dirs=(held|pressed)&15;
    if (g->mode==WON) {
        if (pressed&START) g->mode=EXIT;
        else if (g->winDelay) g->winDelay--;
        else if (pressed&FIRE) { g->resetFrom=WON; g->mode=RETRY; }
    } else if (g->mode==RETRY) {
        if (pressed&(START|JET)) g->mode=g->resetFrom;
        else if (pressed&FIRE) { dive(g); g->saveNow=NEW_GAME; }
    } else if (g->mode==FAILED || g->mode==DISCARD) {
        if (pressed&(START|JET)) g->mode=g->exitFrom;
        else if (g->mode==FAILED && (pressed&FIRE)) g->mode=EXIT;
        else if (g->mode==FAILED && (pressed&USE)) g->mode=DISCARD;
        else if (g->mode==DISCARD && (pressed&FIRE)) g->mode=EXIT;
    } else if (pressed&(START|JET)) {
        g->mode=g->mode==SHOP ? PLAY : g->pausedFrom;
    } else if (g->neutral && dirs) {
        g->neutral=0;
        int n=g->mode==SHOP ? 5 : g->pausedFrom==RISING ? 2 : 4;
        if (dirs&(UP|DOWN)) g->choice=(g->choice+(dirs&UP ? n-1 : 1))%n;
    } else if (pressed&FIRE) {
        if (g->mode==SHOP) {
            int item=1<<g->choice;
            if (!(g->gear&item) && gems(g)>0) {
                g->gear|=item;
                reward(g,home,BOUGHT);
            } else if (!(g->gear&item)) tell(g,EMPTY);
        } else if (!g->choice) g->mode=g->pausedFrom;
        else if (g->choice==3 || g->pausedFrom==RISING) g->mode=EXIT;
        else if (g->choice==1) {
            int atHome=closeTo(g,home,18);
            if (g->trip.x && atHome) {
                if (!relocate(g,g->trip)) tell(g,RETURN_BLOCKED);
                g->trip=(Point){0};
            } else {
                if (!atHome && (!g->trip.x || py(g)>=g->trip.y)) g->trip=(Point){px(g),py(g)};
                relocate(g,home);
            }
            g->saveNow=CHECKPOINT;
            g->mode=PLAY;
        } else {
            g->mode=RETRY; g->resetFrom=PAUSED; g->choice=0;
        }
    }
    if (g->mode==PLAY || g->mode==RISING) { g->blocked=held; g->pumping=0; }
}

void step(Game *g,int held,int pressed) {
    int keys=held|pressed;
    if (!(keys&15)) g->neutral=1;
    if (g->mode!=PLAY && g->mode!=RISING) {
        menu(g,held,pressed);
        return;
    }
    if (pressed&START) {
        g->pausedFrom=g->mode;
        g->mode=PAUSED; g->choice=g->neutral=0;
        g->saveNow=CHECKPOINT;
        return;
    }
    g->blocked&=held&~pressed;
    keys&=~g->blocked;
    g->tick++;
    if (g->timer) g->timer--;
    if (g->grace) g->grace--;
    for (int i=0;i<MOTES;i++) {
        Mote *p=&g->motes[i];
        if (!p->life) continue;
        p->life--; p->x+=p->vx; p->y+=p->vy;
        p->vy+=p->kind==LAVA ? -10 : 17;
    }
    if (g->mode==RISING) { rise(g); return; }
    int dx=!!(keys&RIGHT)-!!(keys&LEFT),dy=!!(keys&DOWN)-!!(keys&UP);
    if (dx) g->facing=dx;
    if (dx || dy) { g->dx=dx; g->dy=dy; }
    interact(g,keys,pressed);
    if (g->mode!=PLAY) return;
    if (g->cooldown) g->cooldown--;
    if ((keys&FIRE) && !g->cooldown) blast(g);
    settle(g);
    hydraulics(g);
    move(g,keys&BRACE ? 0 : dx,keys&BRACE ? 0 : dy,keys&JET);
    if (!(g->gear&SUIT) && py(g)>=DEPTH) {
        g->y=(DEPTH-1)*SCALE;
        g->vy=0;
    }
    encounters(g);
}
