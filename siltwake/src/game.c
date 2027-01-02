#include "game.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

const int boundaries[]={3*DY,5*DY,7*DY,10*DY};

int region(int y) {
    int z=0;
    while (z<4 && y>=boundaries[z]) z++;
    return z;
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

// Two distant falls can share a row. Leave the dry rooms between them
// asleep, while keeping the exact outer bounds for short active spans.
static uint64_t blocks(int left,int right) {
    _Static_assert(W<=32*64,"one mask must cover the row");
    return (UINT64_MAX<<(left/32)) & (UINT64_MAX>>(63-right/32));
}

static void mark(Game *g,int left,int right,int top,int bottom,uint64_t mask) {
    for (int y=clamp(top,2,H-3);y<=bottom && y<H-2;y++) {
        if (left<g->left[y]) g->left[y]=left;
        if (right>g->right[y]) g->right[y]=right;
        g->active[y]|=mask;
    }
}

static void wake(Game *g,int left,int right,int top,int bottom) {
    left=clamp(left-1,2,W-3);
    right=clamp(right+1,2,W-3);
    mark(g,left,right,top-1,bottom+1,blocks(left,right));
}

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

static void icicles(Game *g,int x,int y,int width) {
    const int height=23;
    for (int i=0;i<width;i++) {
        int tip=abs(i%10-5);
        fill(g,x+i,y,1,height-tip*2+(x+i+y)%3,ICE);
    }
}

// A thin shelf holds loose gold above the melt.
static void goldShelf(Game *g,int x,int y,int radius) {
    fill(g,x-radius-3,y,2*radius+7,2,ROCK);
    for (int i=-radius;i<=radius;i++) {
        int h=clamp(radius+1-abs(i),1,5);
        fill(g,x+i,y-h,1,h,ORE);
    }
}

// Layer a sealed, mineable bowl over a hollow spillway. Keep the starter
// lake's east wall vertical so one horizontal swing opens the spillway.
static void basin(Game *g,int x,int y,int w,int depth,int m) {
    int left=range(g,2,7),right=range(g,2,7),lip=range(g,3,7);
    int peak=range(g,-w/3,w/3);
    // Roll the basin shape even for the landing so later rooms and
    // river courses use the same random sequence as existing seeds.
    if (m==AIR) return;
    hollow(g,x,y+depth+20,w,17);
    // A buried ridge can split the load into two independently draining lobes.
    int ridge=(x+y)%3 ? 0 : depth*3/4;
    for (int j=0;j<depth+lip;j++) {
        int a=-w+j/left,b=w-(x==209 && y==59 ? 0 : j/right);
        int material=m==WATER && j>=depth-5 ? SAND : m;
        for (int i=a-1;i<=b+1;i++) {
            int floor=depth-clamp(ridge-abs(i-peak)*2,0,ridge);
            int edge=i<a+3 || i>b-3 || j>=floor;
            int dune=m==SAND && j<abs(i-peak)/2;
            g->cell[y+j][x+i]=edge ? ROCK : dune ? AIR : material;
        }
    }
    fill(g,x-w+3,y-34,2*w-5,34,AIR);
    if (m==ICE) icicles(g,x-w+3,y/DY*DY,2*w-5);
    if (m==LAVA && depth<20) goldShelf(g,x+w/3,y-9,6);
    if (m==WATER && w>=30) {
        for (int i=0;i<LOGS;i++) if (!g->logs[i].x) {
            g->logs[i]=(Point){x-w/3,y};
            break;
        }
    }
}

// Find a rock lip above a clear drop, without drilling through a pool.
static void spring(Game *g,int index,int x,int y) {
    for (int j=y;j>y-55 && j>=3;j--) {
        if (g->cell[j][x]!=ROCK) continue;
        int h=0;
        while (h<16 && g->cell[j+1+h][x]==AIR) h++;
        if (h<16) continue;
        // Leave the vine's rock supports and the air below them dry.
        if (abs(x-px(g))<=8 && j>=py(g)-48 && j<py(g)) return;
        g->cell[j][x]=CRACK;
        g->springs[index]=(Spring){x,j,SEALED+DRIPS};
        break;
    }
}

// A cracked shelf held up by a narrow rock pillar, with gas under its lip.
static void shelf(Game *g,int x,int y,int width) {
    fill(g,x,y,width,2,FRAGILE);
    fill(g,x+5,y+2,2,11,ROCK);
    fill(g,x,y+2,5,6,GAS);
}

static void spillway(Game *g) {
    // The right wall plugs a chute. Its foot bends under the gas pocket
    // so the oil has to reach lava before the pillar can break.
    fill(g,120,64,4,7,ROCK);
    fill(g,124,64,2,27,ROCK);
    fill(g,126,53,23,55,ROCK);
    fill(g,130,53,17,1,AIR);
    fill(g,130,54,17,9,OIL);
    fill(g,126,64,4,23,AIR);
    fill(g,130,85,2,2,AIR);
    fill(g,132,66,15,12,WATER);
    fill(g,132,80,15,18,AIR);
    fill(g,117,91,32,22,ROCK);
    hollow(g,133,99,15,12);
    for (int y=106;y<=111;y++) for (int x=118;x<=148;x++)
        if (g->cell[y][x]==AIR) g->cell[y][x]=WATER;
    shelf(g,132,78,15);
    fill(g,126,87,13,7,ROCK);
    fill(g,132,87,5,2,AIR);
    fill(g,132,89,5,4,LAVA);
    fill(g,149,48,10,66,AIR); // Keep the passage to the next chamber open.
}

// Reserve the rooms along both courses before placing sealed pools.
// Keep the two streams apart until the shorter one reaches the side.
typedef struct {
    int col[ROWS+1], last;
} Course;

static void courses(Game *g,Course path[RIVERS]) {
    Course *bottom=&path[0],*side=&path[1];
    // Leave the landing, first lake and foundry accessible.
    int west=g->world%7;
    if (west) west+=2;
    int east=range(g,west+1,COLS-1);
    // Keep the hanging sand and its river west of the open sky.
    if (west*DX>=WEST) west=WEST/DX-1;
    // Leave the central seam dry. A western river bends away from
    // the home column before its first long descent.
    int eastern=east>=COLS/2;
    if (!eastern && west==COLS/2-2) west--; // Room for both westbound steps.
    side->last=range(g,5,7);
    bottom->last=ROWS-1;
    for (int j=0;j<=ROWS;j++) {
        side->col[j]=west;
        bottom->col[j]=east;
        if (j==0 || j==3 || j==4 || j==8 || j==9) continue;
        if (j>=2 && west>0) west=clamp(west-range(g,1,3),0,west);
        if (j==side->last) west=-1;
        int low=j<=side->last ? side->col[j]+1 : 0;
        east=clamp(east+range(g,-1,1),eastern ? COLS/2 : low,
                   eastern ? COLS-1 : (j==1 ? COLS/2-1 : COLS/2-2));
    }
}

static int channel(const Course *c,int i,int j) {
    if (j>c->last) return 0;
    int a=c->col[j],b=c->col[j+1];
    return (i-a)*(i-b)<=0;
}

// Cut a plunge pool with one low lip. Start with water in transit all
// the way to the next basin. No path or flow direction survives generation.
static void river(Game *g,int side,const Course *c) {
    River *r=&g->rivers[side];
    int origin=c->col[0]*DX;
    int x=origin+(side ? 73 : range(g,27,57)),top=side ? 13 : DY+16;
    // Route the first eastern pool beneath the new surface cavern.
    int below=!side && origin>=6*DX && origin<8*DX;
    if (below) top=191;
    r->source=(Point){x,top};
    fill(g,x-5,top-4,11,4,ROCK);
    for (int j=side ? 0 : 1;j<=c->last;j++) {
        int y=j ? j*DY+range(g,74,91) : 46;
        if (!side && j==1 && (below || c->col[2]==7)) y=226;
        int next=c->col[j+1];
        int lip=next*DX+(j%2 ? range(g,105,130) : range(g,32,55));
        if (!j) lip=origin+9;
        if (side && j==c->last) lip=3;
        int d=lip>x ? 1 : -1;
        int back=x==origin+7 ? origin+3 : x-d*10,a=back<lip ? back : lip,w=abs(lip-back)+1;
        int radius=x==origin+7 ? 5 : 11;
        int start=top+(top==r->source.y ? 0 : 10);
        fill(g,x-radius,start,2*radius+1,y-start,AIR);
        if (side && j==1) fill(g,origin+13,start,3,44,ROCK);
        if (j && x%DX>=32 && x%DX<=DX-32) {
            // Water wears a bell-shaped chamber into the foot of the shaft.
            int width=range(g,25,38);
            hollow(g,x,y-25,width,range(g,18,26));
            hollow(g,x-d*13,y-36,15,20);
            int branch=x/DX*DX+84;
            passage(g,(Point){x,y-34},(Point){branch,j*DY+36},4);
        }
        if (y-top>2*DY) {
            // A gold seam behind the curtain ends at a thin bank.
            // Keep the little grotto sealed even across an older tunnel.
            int mid=(top+y)/2,dir=x%DX<DX/2 ? 1 : -1;
            int hub=x+36*dir;
            fill(g,hub-24,mid-16,49,33,ROCK);
            hollow(g,hub,mid,19,12);
            fill(g,hub-6,mid+7,13,3,ROCK);
            fill(g,hub-4,mid+6,9,1,ORE);
            fill(g,x+14*dir-1,mid-3,3,1,ORE);
        }
        fill(g,a,y-22,w,22,AIR);
        fill(g,a,y,w,4,ROCK);
        fill(g,back-1,y-14,3,14,ROCK);
        fill(g,lip+(d>0 ? -4 : 0),y-4,5,4,ROCK);
        fill(g,a+(d>0 ? 2 : 5),y-4,w-7,4,WATER);
        fill(g,a+2,y-6,w-4,2,WATER);
        fill(g,lip+(d>0 ? -1 : 0),y-6,2,2,WATER);
        fill(g,x,top,1,y-6-top,WATER);
        top=y-6;
        if (side && j==c->last) {
            fill(g,2,y-14,1,16,AIR);
            r->drain=(Point){2,top};
            return;
        }
        fill(g,lip+(d>0 ? 1 : -7),y-12,7,16,AIR);
        x=lip+2*d;
        if (j==2 || j==7) j+=2;
    }
    fill(g,x-10,top+10,21,H-12-top,AIR);
    fill(g,x,top,1,H-2-top,WATER);
    r->drain=(Point){x,H-3};
}

// Trace thin faults through solid banks, keeping a supporting rock
// under each grain until the player cuts into the vein.
static void veins(Game *g) {
    for (int row=0;row<ROWS;row++) {
        int left=60;
        for (int attempt=0;attempt<120 && left;attempt++) {
            int x=range(g,row ? 4 : 3*DX,W-32),y=row*DY+range(g,16,104);
            int slope=range(g,0,1) ? 1 : -1;
            for (int i=0;i<24 && left;i++,x++) {
                if (g->cell[y][x]!=ROCK || g->cell[y-1][x]==LAVA || g->cell[y][x+1]==LAVA ||
                    g->cell[y][x-1]==LAVA || g->cell[y+1][x]!=ROCK ||
                    g->cell[y+1][x+1]!=ROCK || g->cell[y+1][x-1]!=ROCK) break;
                g->cell[y][x]=ORE;
                left--;
                if (i%3==0) y+=range(g,0,1)*slope;
            }
        }
    }
}

static void frostCell(Game *g,int x,int y) {
    g->frost[g->nextFrost]=(Site){x,y,0};
    g->nextFrost=(g->nextFrost+1)%FROST;
}

// The starting fuse occupies the first twelve saved sites in this order.
static Site fuseLeaf(Point home,int i) {
    int x=home.x+17,y=home.y;
    return i<8 ? (Site){x,y-27-i,0} : (Site){x-1-(i-8),y-34,0};
}

// Keep the home grid and the surface building ledges aligned.
static void landing(Game *g,Point room) {
    int x=clamp(room.x+24,W/2-72,W/2-48);
    int y=H/2+42;
    g->home=(Point){x-17,y};
    g->x=x*SCALE; g->y=y*SCALE;
    g->dx=g->facing=g->grounded=1;

    // The brass pad survives digging. A thin shelf leads out over a hollow.
    hollow(g,x-9,y-7,49,22);
    fill(g,x-28,y+4,53,6,ROCK);
    fill(g,x-25,y+4,16,2,METAL);
    fill(g,x+24,y-6,5,16,ROCK);
    fill(g,x+12,y+4,3,11,AIR);
    fill(g,x+9,y-32,9,5,ROCK);
    fill(g,x+9,y-27,9,20,AIR);
    spring(g,HOME_SPRING,x+13,y-28);

    // A vertical passage can enter under the pool. Leave a suit-wide
    // path around its far bank, above the river level.
    fill(g,x-62,y-6,35,29,AIR);
    // Freeze the near end of a small pool beside the pad.
    fill(g,x-55,y+4,28,12,ROCK);
    fill(g,x-52,y+4,24,9,WATER);
    for (int i=x-38;i<x-28;i++) {
        g->cell[y+4][i]=ICE;
        frostCell(g,i,y+4);
    }

    // A hanging lip shelters Gas. The vine runs down its inside corner.
    fill(g,x-8,y-42,10,8,ROCK);
    fill(g,x-7,y-38,4,4,GAS);
    fill(g,x-8,y-34,10,10,AIR);
    fill(g,x-5,y-34,1,1,ROCK);
    fill(g,x+1,y-34,1,8,ROCK);
    for (int i=0;i<FUSE_LEAVES;i++) g->vines[i]=fuseLeaf(g->home,i);
}

// Two bottom rooms opposite the drain share a lower gallery. The cracked
// roof is supported at both ends all the way to the rim. Even the nearest
// clear suit centers across its 20-cell shell are beyond recall's 22 cells.
static void gallery(Game *g,int x) {
    int y=H-62;
    fill(g,x,y,2*DX,60,FRAGILE);
    fill(g,x+20,y+20,2*DX-40,40,ROCK);
    for (int i=0;i<3;i++) {
        int a=x+61+107*i;
        hollow(g,a,y+40,40,18);
        if (i==0) {
            fill(g,a-25,y+46,51,13,ROCK);
            fill(g,a-21,y+46,43,10,WATER);
            fill(g,a-21,y+46,13,1,ICE);
            icicles(g,a-10,y+21,20);
        } else if (i==1) {
            fill(g,a-13,y+32,27,6,ROCK);
            fill(g,a-10,y+31,21,1,ORE);
        } else {
            fill(g,a-24,y+44,49,15,ROCK);
            fill(g,a-20,y+44,41,12,LAVA);
        }
    }
    fill(g,x+88,y+39,55,12,AIR);
    // The last hot room shows through a narrow gold-bearing partition.
    fill(g,x+194,y+29,55,12,AIR);
    fill(g,x+220,y+29,6,12,ROCK);
    fill(g,x+221,y+32,4,1,ORE);
}

// Leave a cross passage below the banks and shafts to the sky above home.
static void upland(Game *g) {
    int x=g->home.x+17;
    for (int i=0;i<SPRINGS;i++) {
        Spring *s=&g->springs[i];
        if (s->x>=WEST && s->x<EAST && (s->y<110 || (s->y<119 && s->x>=x-39 && s->x<x))) *s=(Spring){0};
    }
    // Keep veins on the two freshly cut cliffs supported.
    for (int j=2;j<=110;j++) {
        if (g->cell[j][WEST-1]==ORE) g->cell[j][WEST-1]=ROCK;
        if (g->cell[j][EAST]==ORE) g->cell[j][EAST]=ROCK;
    }
    fill(g,WEST,2,EAST-WEST,92,AIR);
    for (int i=WEST;i<EAST;i++) {
        int d=i-x,h=GROUND;
        if (d<-70) h=54+(i/6%3);
        if (d>92) h+=abs((i+(int)(g->world%60))%96-48)/6-4;
        if (d>=-70 && d<=-26) h+=6;
        if (d>=17 && d<=34) h+=7;
        if (d>=35 && d<=91) {
            // A broken west lip leads down three ledges into the caldera pool.
            h=d<42 ? 61 : d<48 ? 52 : d<57 ? 42 : d<64 ? 36 : 36+(d-64)*40/27;
        }
        fill(g,i,h,1,94-h,ROCK);
    }
    fill(g,WEST,94,EAST-WEST,16,AIR);
    // A one-cell lip retains the riverbed while the top spills into the drain.
    fill(g,x-24,GROUND,13,34,AIR);
    fill(g,x-39,110,39,9,ROCK);
    fill(g,x-35,110,31,6,WATER);
    fill(g,x-71,53,4,4,ROCK);
    fill(g,x-70,GROUND,45,6,WATER);
    fill(g,x-70,GROUND-2,46,2,WATER);
    fill(g,x-67,54,1,GROUND-56,WATER);
    fill(g,x-23,GROUND-2,1,112-GROUND,WATER);
    fill(g,x+17,GROUND+1,18,6,LAVA);
    fill(g,x+53,37,1,5,LAVA);
    fill(g,x+48,40,9,2,LAVA);
    fill(g,x+42,50,6,2,LAVA);
    fill(g,x+35,59,7,2,LAVA);
}

// The return shaft occupies the gap between basin footprints. Its side
// passages meet the existing room entrances above the waterline.
static void shaft(Game *g,Point rooms[ROWS][COLS]) {
    int x=W/2;
    fill(g,x-10,94,21,H-124,AIR);
    for (int j=1;j<ROWS;j++) {
        int y=j*DY+36;
        // Frequent loops near home. Elsewhere only one spur is cut,
        // leaving the opposite bank to the natural cave or the pickaxe.
        int side=range(g,0,1);
        for (int i=0;i<2;i++) if (i==side || abs(j-ROWS/2)<=1)
            passage(g,rooms[j][COLS/2-1+i],(Point){x,y},7);
        hollow(g,x,y,range(g,21,32),range(g,14,24));
    }
}

// These are ordinary Build pieces, including their full removal bounds.
static void fixture(Game *g,int kind,int x,int y,int state) {
    Piece p={x,y,kind,state,0,.light=kind==SPLITTER ? WIDE_TRAY : 0};
    if (!restorePiece(g,p)) abort(); // Invalid authored footprint, even in release builds.
}

static void waymarks(Game *g) {
    int x=W/2;
    for (int j=1;j<ROWS;j++) {
        int y=j*DY+78,d=j%2 ? 1 : -1;
        fixture(g,LAMP,x+6*d,y,0);
        if (j==ROWS/2) continue; // Leave the home bank its full growth budget.
        fill(g,x-11*d,y-3,1,7,ROCK);
        for (int k=0;k<2;k++)
            g->vines[FUSE_LEAVES+2*(j-1)+k]=(Site){x-10*d,y+k,0};
    }
}

// One downward swing connects the ice pond to the paddle pit. Swim
// back around the pad or follow the lower gallery to the lamp shaft.
static void millrace(Game *g) {
    int x=px(g),y=py(g);
    hollow(g,x-9,y+39,43,23);
    fill(g,x-6,y+10,18,23,AIR);
    fill(g,x-28,y+6,24,10,ROCK);
    fill(g,x-29,y+7,24,2,WATER);
    fill(g,x-5,y+6,2,10,ROCK);
    // The last cell supports the whole lip. Cut it to drop the stream
    // left of the shaft, clear of repeated downward swings.
    fill(g,x-15,y+9,10,1,FRAGILE);
    fill(g,x-15,y+10,9,10,AIR);
    fill(g,x+3,y+6,6,1,ORE);
    fill(g,x+17,y+27,W/2-x-15,15,AIR);
    fill(g,x-59,y+18,12,25,AIR);
    fill(g,x-54,y+33,28,10,AIR);
    // A landing under the hub, flanked by deeper sumps. The gold
    // thread marks a thin floor above a shortcut to the bucket tower.
    fill(g,x-23,y+51,15,7,ROCK);
    fill(g,x-3,y+50,21,6,ROCK);
    fill(g,x,y+52,14,1,ORE);
    fill(g,x+1,y+56,15,58,AIR);
    fixture(g,ROTOR,x-20,y+36,0);
}

enum { SLUICE=1, CASCADE, FORK, FOUNDRY, TAR, GLACIER, HOPPER, DUNE, GEODE, LOCKS, FURNACE };

// In western rows 3 and 4 both courses run straight. By row 8 the
// side river has ended. In the east only the bottom river can occur,
// spanning at most two columns. Three consecutive sites always suffice.
static int site(Game *g,const Course path[RIVERS],int row,int west) {
    int first=west ? 0 : 7,n=5,start=range(g,0,n-1);
    for (int k=0;k<3;k++) {
        int col=first+(start+k)%n;
        if (!channel(path,col,row) && !channel(path+1,col,row)) return col;
    }
    abort();
}

static void cistern(Game *g,int x,int y,int w,int depth,int m) {
    fill(g,x-w-4,y,2*w+9,depth+4,ROCK);
    fill(g,x-w,y,2*w+1,depth,m);
}

static void sluice(Game *g,int x,int y) {
    fill(g,x-HALF,y-HALF,GRID,GRID,AIR);
    fixture(g,GATE,x,y,0);
}

static void works(Game *g,int scene,int col,int row) {
    int x=col*DX+range(g,78,90),y=row*DY+51;
    // Keep the dig-and-boost line above spawn clear of gate handles.
    if (scene==SLUICE) x-=18;
    int w=range(g,22,32);
    // A tall chimney gives way to a lower bell or sunken chamber.
    hollow(g,x,y-16,46,22);
    if (scene==TAR || scene==GEODE) {
        fill(g,x-51,y,103,63,ROCK);
        hollow(g,x,y+32,43,24);
        fill(g,x-16,y+3,33,1,ORE);
        fill(g,x-6,y+5,13,1,ORE);
        if (scene==TAR) {
            cistern(g,x,y+34,34,16,OIL);
            hollow(g,x-22,y+23,14,11);
            fixture(g,LAMP,x+24,y+22,0);
        } else {
            icicles(g,x-25,y+10,20);
            icicles(g,x+8,y+10,17);
            cistern(g,x,y+39,27,10,WATER);
            fill(g,x-27,y+39,19,1,ICE);
            fixture(g,LAMP,x+1,y+30,0);
        }
        return;
    }
    hollow(g,x,y+29,scene==CASCADE ? 26 : range(g,42,52),30);
    int d=range(g,0,1) ? 1 : -1;
    hollow(g,x+37*d,y+9,14,34);
    fill(g,x-32,y-17,65,56,AIR);
    if (scene==CASCADE || scene==FORK || scene==FOUNDRY || scene==FURNACE) {
        // A broken lintel ends just over the stopped nozzle.
        fill(g,x+(d<0 ? -44 : -9),y-19,45,4,ROCK);
        fill(g,x+(d<0 ? -45 : 19),y-22,27,3,ROCK);
    }
    switch (scene) {
    case SLUICE:
        cistern(g,x,y-8,w,17,WATER);
        sluice(g,x,y+13);
        hollow(g,x-25,y+36,22,16);
        fill(g,x-8,y+54,17,4,ROCK);
        fixture(g,DRAIN,x,y+49,0);
        break;
    case CASCADE:
        // Broken alternating landings frame the three pours.
        for (int k=0;k<3;k++) {
            int side=(k%2 ? -1 : 1)*d;
            fill(g,x+(side<0 ? -37 : 8),y+9+15*k,30,4,ROCK);
        }
        fill(g,x-9,y+56,19,4,ROCK);
        fixture(g,SOURCE,x-HALF,y-10,1);
        for (int k=0;k<3;k++) fixture(g,BUCKET,x,y+5+15*k,0);
        fixture(g,DRAIN,x,y+51,0);
        break;
    case FORK:
    case FOUNDRY:
        fixture(g,SOURCE,x-HALF,y-10,1);
        fixture(g,SPLITTER,x,y+4,scene==FORK ? BOTH : TO_LEFT);
        fill(g,x-17,y+52,35,5,ROCK);
        fixture(g,ROTOR,x-16,y+25,0);
        fixture(g,DRAIN,x-GRID,y+47,0);
        if (scene==FORK) {
            fixture(g,ROTOR,x+16,y+25,0);
            fixture(g,DRAIN,x+GRID,y+47,0);
        } else {
            cistern(g,x+20,y+35,15,12,LAVA);
            // The cooled bed fills with obsidian. Catch the overflow
            // above it, on the far lip, clear of the incoming stream.
            fill(g,x+1,y+24,4,11,ROCK);
            fill(g,x+36,y+24,4,11,ROCK);
            fill(g,x+26,y+26,10,9,AIR);
            fixture(g,DRAIN,x+31,y+30,0);
        }
        break;
    case GLACIER:
        cistern(g,x,y-8,w,12,WATER);
        fill(g,x-w,y+4,2*w+1,4,ICE);
        icicles(g,x-w,y+5,11);
        icicles(g,x+w-10,y+5,11);
        fixture(g,BUCKET,x,y+25,0);
        fixture(g,DRAIN,x,y+49,0);
        break;
    case HOPPER:
        cistern(g,x,y+33,w,15,LAVA);
        goldShelf(g,x,y+9,11);
        break;
    case DUNE:
        cistern(g,x,y-8,w,15,SAND);
        fill(g,x-w-4,y+7,2*w+9,4,AIR);
        fill(g,x-w-4,y+7,2*w+9,2,FRAGILE);
        fill(g,x-1,y+9,3,12,ROCK);
        cistern(g,x,y+37,w,12,WATER);
        break;
    case LOCKS:
        cistern(g,x-14,y-10,16,10,WATER);
        sluice(g,x-6,y+4);
        cistern(g,x+9,y+18,24,9,AIR);
        hollow(g,x+21,y+44,13,11);
        sluice(g,x+21,y+31);
        fixture(g,DRAIN,x+21,y+46,0);
        break;
    case FURNACE:
        for (int k=0;k<4;k++) {
            fill(g,x-43,y+10+k*10,12+k*5,6,ROCK);
            fill(g,x+24+4*k,y+10+k*10,20-4*k,8,ROCK);
        }
        fill(g,x-12,y+51,25,5,ROCK);
        fixture(g,LAVA_SOURCE,x-HALF,y-10,1);
        fixture(g,ROTOR,x+8,y+18,0);
        fixture(g,DRAIN,x,y+46,0);
        break;
    }
}

// A finite head behind the dam, two shallow weirs and a source on
// the second reach. Only terrain and ordinary devices survive generation.
static void shipyard(Game *g) {
    int x=g->home.x+17+34*GRID,y=41;
    for (int i=0;i<SPRINGS;i++) {
        Spring *s=&g->springs[i];
        if (s->x>=x-216 && s->x<x+76 && s->y<186) *s=(Spring){0};
    }
    fill(g,x-216,26,292,68,ROCK);
    fill(g,x-212,26,284,8,AIR);
    fill(g,x-212,34,217,9,AIR);
    fill(g,x-212,43,208,3,AIR);
    fill(g,x+5,34,65,9,WATER);
    fill(g,x-91,46,87,20,WATER);
    fill(g,x-95,46,4,20,ICE);
    fill(g,x-212,46,117,7,AIR);
    fill(g,x-145,53,50,21,WATER);
    fill(g,x-149,53,4,21,ICE);
    fill(g,x-212,53,63,41,AIR);
    fixture(g,GATE,x,y-3,0);
    for (int i=0;i<5;i++) fixture(g,WOOD,x-(2+i)*GRID,y,0);
    fixture(g,WOOD,x-6*GRID,y-GRID,0);
    g->x=(x-14)*SCALE;
    g->y=(y-HALF-4)*SCALE;

    // Leave the central shaft clear. An upper tunnel reaches the east bank.
    fill(g,x-216,94,260,92,ROCK);
    fill(g,x-212,94,69,55,AIR);
    fill(g,x-212,150,222,30,WATER);
    fill(g,x-212,139,227,11,AIR);
    hollow(g,x-118,128,48,20);
    hollow(g,x-52,132,39,16);
    hollow(g,x+5,138,28,10);
    passage(g,(Point){x-117,121},(Point){x-62,100},6);
    passage(g,(Point){x-62,100},(Point){x+20,104},6);
    passage(g,(Point){x+20,104},(Point){x+9,134},7);
    fill(g,x+20,96,EAST-x-20,14,AIR);

    for (int i=0;i<32;i++) {
        fill(g,x-212+i,169+i/3,1,11-i/3,ROCK);
        fill(g,x+9-i,169+i/3,1,11-i/3,ROCK);
    }
    // A lip at lake level spills into the removable drain.
    fill(g,x+10,149,5,13,AIR);
    fill(g,x+10,151,1,11,ICE);
    fill(g,x+11,158,9,9,AIR);
    fixture(g,SOURCE,x-109,16,0);
    fixture(g,DRAIN,x+15,162,0);
    fill(g,x-105,17,1,35,WATER);
    fill(g,x-150,52,55,1,WATER);
    fill(g,x-150,53,1,97,WATER);
    fill(g,x+10,150,1,1,WATER);
    fill(g,x+11,151,1,8,WATER);
}

void dive(Game *g,unsigned seed) {
    memset(g,0,sizeof *g);
    g->world=g->seed=seed;
    g->material=WATER;
    memset(g->cell,ROCK,sizeof g->cell);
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
    Course path[RIVERS];
    unsigned state=g->seed;
    courses(g,path);
    // Let long pools interrupt older paths. Their floors make natural
    // shortcuts and digging through one takes the water along.
    g->seed=state;
    // Place the upper lake first so it always has a floating log.
    int lakeWidth=range(g,33,48),lakeDepth=range(g,26,40);
    basin(g,209,59,lakeWidth,lakeDepth,WATER);
    // A dry spillway on the east bank puts a second log in the line of fire.
    int bank=209+lakeWidth+2,bed=59+lakeDepth-6;
    fill(g,bank,40,52,bed-40,AIR);
    fill(g,bank,bed,21,3,ROCK);
    // Give the spill a way into the chamber below before it backs up over the log.
    fill(g,bank+21,bed,2*DX-bank-21,DY+48-bed,AIR);
    fill(g,2*DX-16,DY+48,4,2*DY,AIR);
    g->logs[1]=(Point){bank+12,bed-1};
    int bankX=path[1].col[0]*DX;
    g->logs[2]=(Point){bankX+60,40}; // Above the first river lip.
    int start=COLS/2-1;
    // Fold two rows back to the shaft, one on each side of the landing.
    // Pick the other rooms independently of the random deposit rolls.
    unsigned deposits=g->seed;
    shaft(g,rooms);
    int scenes[ROWS][COLS]={0};
    scenes[5][start]=SLUICE;
    scenes[7][start]=CASCADE;
    scenes[3][site(g,path,3,1)]=FORK;
    scenes[7][site(g,path,7,0)]=FOUNDRY;
    scenes[8][site(g,path,8,1)]=TAR;
    scenes[2][site(g,path,2,0)]=GLACIER;
    scenes[9][site(g,path,9,0)]=HOPPER;
    scenes[4][site(g,path,4,1)]=DUNE;
    scenes[10][site(g,path,10,1)]=GEODE;
    scenes[9][site(g,path,9,1)]=LOCKS;
    scenes[10][site(g,path,10,0)]=FURNACE;
    g->seed=deposits;
    int vent=seed%COLS;
    int vault=path[0].col[ROWS-1]<COLS/2 ? COLS-3 : 1;
    for (int j=0;j<ROWS;j++) for (int i=0;i<COLS;i++) {
        if (!j && i<2) continue;
        Point p=rooms[j][i];
        int zone=region(p.y),roll=range(g,0,9);
        if (!j && i==2) {
            int x=2*DX+range(g,70,95),w=range(g,34,44);
            basin(g,x,73,w,10,LAVA);
            // A thin ice shell holds a pocket of water over the hot pool.
            int a=x-w+4;
            fill(g,a-12,32,12,41,AIR);
            fill(g,a,2,20,33,ROCK);
            icicles(g,a,35,20);
            fill(g,a+2,38,16,10,WATER);
            fill(g,a+2,48,16,1,ICE);
            fill(g,a+9,49,3,5,AIR);
            continue;
        }
        // Leave the river galleries free of sealed pools and deposits.
        if ((j && channel(&path[0],i,j)) || channel(&path[1],i,j)) continue;
        if (j*DY==boundaries[2] && i==vent) roll=0;
        int reserved=scenes[j][i] || (j==1 && (i==6 || i==7)) || (!j && i*DX>=WEST && i*DX<EAST) ||
            (j==ROWS/2 && i==start) || (j==ROWS-1 && i>=vault && i<vault+2);
        if (roll==8 && !reserved) {
            int x=p.x-16,y=j*DY+62,w=12+p.x%9;
            fill(g,x-2,y-2,w+4,33,ROCK);
            fill(g,x,y-2,w,11,OIL);
            hollow(g,x+w/2,y+26,w,10);
            fill(g,x,y+11,w,9,AIR);
            shelf(g,x,y+9,w);
        }
        if (roll>=8) continue;
        int hot=(roll==0 && (zone>=3 || (p.x+p.y)%2)) || (zone==3 && roll<2);
        int m=hot ? LAVA : roll<(zone==1 ? 6 : zone==4 ? 2 : 3) ? SAND : WATER;
        int w=range(g,23,zone==4 ? 58 : 51);
        int x=i*DX+clamp(p.x-i*DX,24+w,DX-24-w);
        int y=j*DY+range(g,58,68);
        // Western lakes need water above the five rows of sand. Keep
        // the vent hot and the deep eastern bowls at their original depth.
        if (m==LAVA && i<COLS/2 && i!=vent) m=WATER;
        int depth=m==LAVA ? (zone>=3 ? range(g,10,19) : range(g,5,9)) : range(g,13,clamp(w,14,43));
        if (m==WATER && (roll==4 || (zone==0 && roll==5))) m=ICE;
        if (m==WATER && i>=COLS/2 && roll!=7) m=LAVA;
        if (w>=40 && roll==7) {
            basin(g,x-w/2-2,y,w/2-2,clamp(depth,13,w/2),reserved ? AIR : WATER);
            basin(g,x+w/2+2,y-6,w/2-2,depth/2+5,reserved ? AIR : SAND);
        } else basin(g,x,y,w,depth,reserved ? AIR : m);
    }
    // The upper spillway and its spring.
    fill(g,64,32,89,32,AIR);
    fill(g,72,64,48,7,ROCK);
    hollow(g,106,94,34,23);
    spillway(g);
    // Drain the spring through a slot narrower than the diver.
    fill(g,114,64,3,90,AIR);
    basin(g,37,55,range(g,21,30),range(g,18,31),SAND);
    for (int j=2;j<=32;j++) {
        int r=4+(32-j)/3;
        fill(g,115-r,j,2*r+1,1,ROCK);
    }
    fill(g,50,18,44,14,AIR);
    for (int i=0;i<RIVERS;i++) river(g,i,&path[i]);
    // A hanging sand pocket over the starter channel.
    fill(g,bankX+17,2,30,23,ROCK);
    fill(g,bankX+19,4,26,21,SAND);
    fill(g,bankX+17,25,30,2,FRAGILE);
    fill(g,bankX+45,27,2,4,ROCK);
    landing(g,rooms[ROWS/2][start]);
    int x=px(g);
    fixture(g,DRAIN,x-23,105,0);
    fixture(g,DRAIN,x+32,72,0);
    millrace(g);
    waymarks(g);
    for (int j=1;j<ROWS;j++) for (int i=0;i<COLS;i++)
        if (scenes[j][i]) works(g,scenes[j][i],i,j);
    // Expose part of the cracked roof under the old chambers.
    hollow(g,vault*DX+82,H-65,68,17);
    gallery(g,vault*DX);
    spring(g,0,115,32);
    for (int k=1;k<SPRINGS;k++) {
        for (int i=0;i<8 && !g->springs[k].x;i++) {
            int col=k%3*4+range(g,0,3);
            Point p=rooms[k/3][col];
            int x=p.x+range(g,-24,24);
            if (!scenes[k/3][col] && !(col==start && k/3==ROWS/2)) spring(g,k,x,p.y);
        }
    }
    veins(g);
    upland(g);
    shipyard(g);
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

static Mote *spray(Game *g,int x,int y,int kind) {
    // A turbulent landing can emit more routine spray than the entire
    // pool in ten ticks. Let the high arcs crest before reusing them.
    for (int i=0;i<MOTES;i++) {
        Mote *old=&g->motes[g->next];
        if (old->kind!=WATER || old->life<=25) break;
        g->next=(g->next+1)%MOTES;
    }
    Mote *p=&g->motes[g->next];
    g->next=(g->next+1)%MOTES;
    *p=(Mote){x*SCALE,y*SCALE,(int)(randomBits(g)%321)-160,
        -(int)(randomBits(g)%260),12+(int)(randomBits(g)%14),kind,0};
    return p;
}

static int overlapsSuit(int dx,int dy,int h) {
    return abs(dx)<=h+2 && abs(dy)<=h+3;
}

static int suit(const Game *g,int x,int y) {
    return overlapsSuit(x-px(g),y-py(g),0);
}

static int light(int m) { return m==AIR || m==WATER || m==GAS || m==PRIMED || m==FLAME || oil(m); }
static int openCell(int m) { return light(m) || m==LAVA; }
static int mineable(int m) {
    return m==ROCK || m==EARTH || m==SAND || m==OBSIDIAN || m==ICE || m==CRACK || m==FRAGILE || m==RUBBLE;
}

// Only the first drop through a new cut shines. A 27-cell mask covers
// even the widest tray and a full swing without marking untouched gaps.
static void watchCut(Glint *a,int x,int y) {
    a->origin=(Point){x,y};
    a->wait=45;
    memset(a->cut,0,sizeof a->cut);
}

static void opening(Game *g,int x,int y,int w,int h) {
    Glint *a=&g->fx.glint;
    watchCut(a,x-w,y-h);
    for (int j=0;j<=2*h;j++) a->cut[j]=(1u<<(2*w+1))-1;
}

static void cutCell(Game *g,int x,int y,int cx,int cy,int *first) {
    Glint *a=&g->fx.glint;
    if (*first) {
        watchCut(a,cx-REACH,cy-REACH);
        *first=0;
    }
    int i=x-a->origin.x,j=y-a->origin.y;
    if ((unsigned)i<ROTOR_SIZE && (unsigned)j<ROTOR_SIZE) a->cut[j]|=1u<<i;
}

static uint32_t cutRow(const Glint *a,int y) {
    unsigned j=y-a->origin.y;
    return j<ROTOR_SIZE ? a->cut[j] : 0;
}

static int inCut(const Glint *a,int x,int y) {
    unsigned i=x-a->origin.x;
    return i<ROTOR_SIZE && (cutRow(a,y)&(1u<<i));
}

static void startGlint(Glint *a,int x,int y) {
    a->wait=0;
    a->life=60;
    a->tip=(Point){x,y};
    a->still=0;
}

// A fed row advances at its lip, not at the donor.
// Keep this observer out of the hot per-drop loops on dense maps.
static __attribute__((noinline)) void follow(Glint *a,int x,int y,int u,int v) {
    if (a->wait && inCut(a,u,v)) startGlint(a,u,v);
    else if (a->life && a->tip.x==x && a->tip.y==y) {
        a->tip=(Point){u,v};
        a->still=0;
    }
}

// Never cut a sealed corner or enter the suit.
static inline int grain(Game *g,int x,int y,int d) {
    int m=g->cell[y+1][x+d];
    if (suit(g,x+d,y+1)) return 0;
    if (!openCell(m) || (d && !openCell(g->cell[y][x+d]))) return 0;
    if (g->cell[y][x]==OBSIDIAN || g->cell[y][x]==RUBBLE) {
        // Stagger submerged grains. A pause keeps the row active for another turn.
        if (liquid(m) && !(randomBits(g)%3)) return 1;
    } else if (m==LAVA || (d && g->cell[y][x+d]==LAVA)) return 0;
    if (g->cell[y][x]==OBSIDIAN && g->fx.hot && abs(x-px(g))<160 && abs(y-py(g))<150) {
        for (int i=0;i<CRUSTS;i++) {
            Site *s=&g->fx.crust[i];
            if (s->age && s->x==x && s->y==y) { s->x+=d; s->y++; }
        }
    }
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
    while (h<32 && light(g->cell[v->y-h-1][v->x])) h++;
    return h;
}

static int reaches(const Game *g,const Vent *v,int x,int y,int halfHeight) {
    if (!v->life || abs(v->x-x)>5 || y>v->y) return 0;
    int top=v->y-plume(g,v);
    int d=x>v->x ? 1 : -1;
    for (int j=y-halfHeight;j<=y+halfHeight && j<v->y;j++) {
        if (j<top) continue;
        int a=v->x;
        while (a!=x && light(g->cell[j][a+d])) a+=d;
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
    if (!light(g->cell[v->y-1][v->x])) return 0;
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
    for (int j=0;j<3;j++) spray(g,x,y,PUFF);
}

static const Point sides[]={{0,-1},{-1,0},{1,0},{0,1}};

static void meltCell(Game *g,int x,int y) {
    g->cell[y][x]=WATER;
    for (int i=0;i<FROST;i++) {
        Site *s=&g->frost[i];
        int distance=abs(s->x-x)+abs(s->y-y);
        if (!distance) *s=(Site){0};
        if (distance==1) s->age=1;
    }
}

// Melt the hit cell and one connected layer. The drops move like lake water.
static void thaw(Game *g,int x,int y) {
    meltCell(g,x,y);
    for (int k=0;k<4;k++) {
        int a=x+sides[k].x,b=y+sides[k].y;
        if (g->cell[b][a]==ICE) meltCell(g,a,b);
    }
    wake(g,x-1,x+1,y-1,y+1);
}

static void evaporate(Game *g,int x,int y) {
    g->cell[y][x]=AIR;
    g->sprayDelta--;
    wake(g,x,x,y,y);
    for (int i=0;i<3;i++) spray(g,x,y,PUFF);
}

static void cool(Game *g,int x,int y) {
    int m=g->cell[y][x];
    for (int k=0;k<4;k++) {
        int a=x+sides[k].x,b=y+sides[k].y;
        if (g->cell[b][a]!=ICE) continue;
        thaw(g,a,b);
        if (m==FLAME) g->cell[y][x]=AIR;
    }
    if (m==HOT_OIL || g->cell[y][x]==AIR || (m==LAVA && suit(g,x,y))) return;
    for (int k=0;k<4;k++) {
        int a=x+sides[k].x,b=y+sides[k].y;
        if (g->cell[b][a]!=WATER) continue;
        if (m==FLAME) {
            // Reserve shared drops for lava and try the next side.
            if (g->cell[b-1][a]==LAVA || g->cell[b+1][a]==LAVA ||
                g->cell[b][a-1]==LAVA || g->cell[b][a+1]==LAVA) continue;
            g->cell[y][x]=AIR;
            evaporate(g,a,b);
            wake(g,x,x,y,y);
            return;
        }
        g->cell[b][a]=AIR;
        g->cell[y][x]=OBSIDIAN;
        if (abs(x-px(g))<88 && abs(y-py(g))<70) {
            g->fx.crust[g->fx.nextCrust]=(Site){x,y,COOL_TICKS};
            g->fx.nextCrust=(g->fx.nextCrust+1)%CRUSTS;
            g->fx.hot=COOL_TICKS;
        }
        steam(g,x,y);
        wake(g,x-1,x+1,y-1,y+1);
        return;
    }
}

enum { IGNITING=BUILT+1, LIGHTING_OIL, MELTING, RISING, MOVING };

// Mark connected fuel before opening the crater. Even a cavern full of
// gas only burns one bounded front per burst, with no recursive calls.
static void burst(Game *g,int x,int y) {
    enum { LIMIT=4096 };
    Point pocket[LIMIT];
    pocket[0]=(Point){x,y};
    int fuel=1;
    g->cell[y][x]=IGNITING;
    for (int i=0;i<fuel;i++) {
        Point p=pocket[i];
        wake(g,p.x,p.x,p.y,p.y);
        for (int k=0;k<4 && fuel<LIMIT;k++) {
            int a=p.x+sides[k].x,b=p.y+sides[k].y;
            int m=g->cell[b][a];
            if (m!=GAS && m!=PRIMED) continue;
            g->cell[b][a]=IGNITING;
            pocket[fuel++]=(Point){a,b};
        }
    }

    // Break ice one cell at a time so the crater stops at its rim.
    int r=clamp(14+(int)sqrt(4*(fuel-1)),14,48);
    int chips=0;
    for (int j=-r;j<=r;j++) for (int i=-r;i<=r;i++) {
        int a=x+i,b=y+j;
        if (i*i+j*j>r*r || a<2 || a>=W-2 || b<2 || b>=H-2) continue;
        if (g->cell[b][a]==ROCK || g->cell[b][a]==EARTH) g->cell[b][a]=AIR;
        else if (g->cell[b][a]==ICE) {
            meltCell(g,a,b);
            if (chips++<r) {
                Mote *p=spray(g,a,b,ICE);
                p->vx+=i*SCALE/12;
                p->vy+=j*SCALE/12;
            }
        }
    }
    wake(g,x-r,x+r,y-r,y+r);

    // Retire the farthest effect first, oldest on ties.
    Point cam=camera(g);
    Blast next={x,y,r,BLAST_TICKS};
    int drop=0, farthest=blastDistance(g->blasts[0],cam);
    for (int i=1;i<BLASTS;i++) {
        int d=blastDistance(g->blasts[i],cam);
        if (d>farthest) { drop=i; farthest=d; }
    }
    if (blastDistance(next,cam)<=farthest) {
        memmove(g->blasts+drop,g->blasts+drop+1,(BLASTS-1-drop)*sizeof(Blast));
        g->blasts[BLASTS-1]=next;
    }

    // An expanding rim of sparks reaches the crater edge in 18 ticks.
    for (int i=0;i<2*r;i++) {
        Mote *p=spray(g,x,y,FLAME);
        double angle=i*3.141592653589793/r;
        int speed=r*SCALE/18;
        p->vx=(int)(cos(angle)*speed);
        p->vy=(int)(sin(angle)*speed);
        p->life=18+p->life%7;
    }
}

static int heat(const Game *g,int x,int y) {
    for (int k=0;k<4;k++) {
        int m=g->cell[y+sides[k].y][x+sides[k].x];
        if (m==LAVA || m==FLAME) return 1;
        if (m==HOT_OIL && (g->cell[y][x]==GAS || !(g->tick%4))) return 1;
    }
    return 0;
}

static int soil(int m) { return m==ROCK || m==EARTH || m==FRAGILE; }

static int burned(const Game *g,int x,int y) {
    return g->burned[y][x/8] & (1u<<(x%8));
}

static int shallowBank(const Game *g,int x,int y) {
    return g->cell[y+1][x]==WATER && soil(g->cell[y+2][x]);
}

// A flower shares a leaf's saved site and ember, with its stem in the
// air above a bank or a single shallow drop. Never reach through a lid.
static int bank(const Game *g,int x,int y) {
    // Flooding can raise the water under an existing wall leaf.
    return soil(g->cell[y+1][x]) || (shallowBank(g,x,y) && !burned(g,x,y+1));
}

int flowerHeight(const Game *g,int x,int y) {
    if (!bank(g,x,y) || g->cell[y][x]==WATER) return 0;
    int h=1;
    while (h<4-x%3 && g->cell[y-h][x]==AIR) h++;
    return h;
}

static int wall(const Game *g,int x,int y) {
    for (int k=0;k<4;k++) {
        int m=g->cell[y+sides[k].y][x+sides[k].x];
        if (soil(m)) return 1;
    }
    return 0;
}

static Site *vineAt(Game *g,int x,int y) {
    for (int i=0;i<VINES;i++)
        if (g->vines[i].x==x && g->vines[i].y==y) return &g->vines[i];
    return NULL;
}

static void lightPlant(Game *g,Site *v) {
    if (v->age>=EMBER) return;
    v->age=EMBER;
    g->shallow[v-g->vines]=shallowBank(g,v->x,v->y);
}

static int igniteVine(Game *g,int x,int y) {
    Site *v=vineAt(g,x,y);
    for (int d=1;!v && d<4 && g->cell[y+d][x]==AIR;d++)
        if (flowerHeight(g,x,y+d)>d) v=vineAt(g,x,y+d);
    if (!v || (v->y!=y && v->age>=EMBER)) return 0;
    lightPlant(g,v);
    return 1;
}

// Allow settling and two 25-tick scans on crowded banks.
enum { GROWTH_TICKS=GROWTH+50 };

static int focusDistance(const Game *g,int x,int y) {
    return abs(x-g->watered.x)+abs(y-g->watered.y);
}

// Rank competing plants from the patch, independent of the diver.
static int plantDistance(const Game *g,int x,int y) {
    int d=focusDistance(g,x,y);
    if (g->cell[y+1][x]!=WATER) return 2*RANGE+d;
    if (d<=GROWTH) return d-2*RANGE;
    if (g->cell[y+1][x-1]==WATER || g->cell[y+1][x+1]==WATER) d-=RANGE+GROWTH;
    return d;
}

// A passing drop or leaving the local scan pauses a climb.
static int canClimb(const Game *g,int x,int y) {
    return g->cell[y-1][x]!=WATER && abs(x-px(g))<=48 && abs(y-py(g))<=48;
}

// A flooded bank can have a submerged stem under its raised flower.
// Burn both positions of that flower, never the next leaf of a dry vine.
static void finishBurn(Game *g,int i) {
    int x=g->vines[i].x,y=g->vines[i].y;
    g->burned[y][x/8]|=1u<<(x%8);
    if (g->shallow[i] && soil(g->cell[y+2][x])) {
        g->burned[y+1][x/8]|=1u<<(x%8);
        Site *lower=vineAt(g,x,y+1);
        if (lower) *lower=(Site){0};
    }
    g->vines[i]=(Site){0};
}

// Legacy dormant roots need the decoded floor before we can match
// their dry position. Also discard submerged stems from older slots.
void restorePlants(Game *g) {
    for (int i=0;i<VINES;i++) {
        Site *v=&g->vines[i];
        if (!v->x) continue;
        if (v->age==BURNED) finishBurn(g,i);
        else if (burned(g,v->x,v->y)) *v=(Site){0};
        else if (v->age>=EMBER && shallowBank(g,v->x,v->y)) g->shallow[i]=1;
    }
}

// A crowded patch can lose an extension while its wet root survives.
// Follow the old climb to the first gap, keeping its original length limit.
static void resumeClimb(Game *g,Site *v) {
    Site *previous=NULL;
    for (int left=GROWTH;left && !v->age;left--) {
        int x=v->x,y=v->y;
        if (!canClimb(g,x,y)) return;
        Site *next=NULL;
        for (int k=0;k<3;k++) {
            int a=x+sides[k].x,b=y+sides[k].y;
            if (g->cell[b][a]!=AIR || burned(g,a,b) || !wall(g,a,b)) continue;
            next=vineAt(g,a,b);
            if (!next) { v->age=left; return; }
            if (next!=previous) break;
        }
        if (!next || next==previous) return;
        previous=v;
        v=next;
    }
}

static int inside(Piece p,int x,int y) {
    if (!p.motion.pitch) return abs(x-p.x)<=halfWidth(p) && abs(y-p.y)<=extent(p.kind);
    Motion m=p.motion;
    Point a=rotateCell(m.u,m.v,m.pitch);
    Point b=rotateCell(x-p.x+a.x,y-p.y+a.y,-m.pitch);
    return abs(b.x-m.u)<=HALF && abs(b.y-m.v)<=HALF;
}

static int pieceAt(const Game *g,int x,int y) {
    for (int i=0;i<g->count;i++) if (inside(g->pieces[i],x,y)) return i;
    return -1;
}

enum { BLOCKED, OCCUPIED, PLANTED, RETRY };
static int sprout(Game *g,int x,int y,int length,int root) {
    if (g->cell[y][x]!=AIR || burned(g,x,y)) return BLOCKED;
    // A shallow puddle raises the same flower one cell above its bank.
    if (shallowBank(g,x,y) && burned(g,x,y+1)) return BLOCKED;
    // Do not feed a fire front, even between burning oil's reaction ticks.
    for (int k=0;k<4;k++) {
        int m=g->cell[y+sides[k].y][x+sides[k].x];
        if (m==FLAME || m==LAVA || m==HOT_OIL) return RETRY;
    }
    Site *leaf=NULL;
    int fresh=g->growthTicks && focusDistance(g,x,y)<=GROWTH;
    int farthest=fresh ? plantDistance(g,x,y) : INT_MAX;
    for (int i=0;i<VINES;i++) {
        Site *v=&g->vines[i];
        if (v->x==x && v->y==y) {
            if (root && length) resumeClimb(g,v);
            return OCCUPIED;
        }
        if (v->age>=EMBER && abs(v->x-x)+abs(v->y-y)<=GROWTH) return RETRY;
        if (leaf && !leaf->x) continue;
        if (!v->x) { leaf=v; continue; }
        if (v->age>=EMBER) continue;
        if (i<FUSE_LEAVES) {
            Site fuse=fuseLeaf(g->home,i);
            if (v->x==fuse.x && v->y==fuse.y) continue;
        }
        // Keep the outer leaves and flower tips in view. Give wet roots
        // another climb's length beyond the old reuse margin for return trips.
        int dx=abs(v->x-px(g)),dy=abs(v->y-py(g));
        if (dx>96+GROWTH || dy>72+GROWTH ||
            ((dx>82 || dy>64) && g->cell[v->y+1][v->x]!=WATER)) {
            leaf=v;
            farthest=INT_MAX;
        } else if (farthest!=INT_MAX && (!v->age || root)) {
            int distance=plantDistance(g,v->x,v->y);
            if (distance>farthest) { leaf=v; farthest=distance; }
        }
    }
    if (!leaf) return RETRY;
    // Do not root plants inside open gates or operating devices.
    if (pieceAt(g,x,y)>=0) return BLOCKED;
    *leaf=(Site){x,y,length};
    return PLANTED;
}

// Follow a continuous strip from the water to its first bare spot.
// Rechecking the short path stops spread as soon as the water moves.
static void shore(Game *g,int x,int y,int d) {
    if (soil(g->cell[y][x+d])) y--;
    for (int n=0;n<GROWTH;n++) {
        x+=d;
        if (!soil(g->cell[y+1][x]) || sprout(g,x,y,0,0)!=OCCUPIED) return;
    }
}

// Adjacent stems overlap above a shallow drop. The dry stem must
// have open air at that height, and both must share the same floor.
static void burnAcrossBank(Game *g,int x,int y) {
    if (!bank(g,x,y)) return;
    int shallow=g->cell[y+1][x]==WATER;
    int row=y+shallow;
    for (int d=-1;d<=1;d+=2) {
        int a=x+d,wet=shallow ? x : a,dry=shallow ? a : x;
        if (g->cell[row][wet]!=WATER || !bank(g,wet,row-1) ||
            !soil(g->cell[row+1][dry]) || g->cell[row-1][dry]!=AIR) continue;
        int b=shallow ? row : row-1;
        Site *v=vineAt(g,a,b);
        if (v && g->cell[b][a]==AIR) lightPlant(g,v);
    }
}

static void vines(Game *g) {
    // Stride 40 visits all 97 columns in 25 ticks, with neighboring
    // shallows greening about four ticks apart (17*40 = 1 mod 97).
    for (int i=0;i<4;i++) {
        int x=px(g)+(int)((g->tick*4+i)*40%97)-48;
        if (x<2 || x>=W-2) continue;
        for (int y=clamp(py(g)-48,3,H-3);y<=py(g)+48 && y<H-2;y++) {
            if (g->cell[y][x]!=WATER || g->cell[y-1][x]!=AIR) continue;
            if (!wall(g,x,y)) continue;
            int climb=wall(g,x,y-1);
            // Give the root first use of the last available site.
            int planted=(climb || soil(g->cell[y+1][x])) && sprout(g,x,y-1,climb ? GROWTH : 0,1)==PLANTED;
            shore(g,x,y,-1);
            shore(g,x,y,1);
            if (planted) break;
        }
    }
    for (int i=0;i<VINES;i++) {
        Site *v=&g->vines[i];
        int x=v->x,y=v->y;
        if (!x) continue;
        int m=g->cell[y][x];
        // A lit flower can lose its shallow drop to a neighboring flame.
        if (v->age>=EMBER && shallowBank(g,x,y)) g->shallow[i]=1;
        int drying=v->age>=EMBER && g->shallow[i] && g->cell[y+1][x]==AIR && soil(g->cell[y+2][x]);
        if ((!drying && !wall(g,x,y) && !bank(g,x,y)) || (m!=AIR && m!=WATER && m!=FLAME)) {
            *v=(Site){0};
            continue;
        }
        if (m==WATER) {
            if (v->age>=EMBER) v->age=0;
            continue;
        }
        if (v->age>=EMBER) v->age++;
    }
    // Finish aging every ember before lighting neighbors in any slot.
    for (int i=0;i<VINES;i++) {
        Site *v=&g->vines[i];
        if (v->age!=BURNED) continue;
        int x=v->x,y=v->y;
        burnAcrossBank(g,x,y);
        finishBurn(g,i);
        g->cell[y][x]=FLAME;
        wake(g,x,x,y,y);
    }
    // Let every dry leaf see this tick's flames before any can expire.
    for (int i=0;i<VINES;i++) {
        Site *v=&g->vines[i];
        int x=v->x,y=v->y;
        if (!x || v->age>=EMBER || g->cell[y][x]==WATER) continue;
        if (g->cell[y][x]==FLAME || heat(g,x,y)) lightPlant(g,v);
        else if (v->age && (g->tick+i)%6==0) {
            if (!canClimb(g,x,y)) continue;
            int result=BLOCKED;
            for (int k=0;k<3;k++) {
                int a=x+sides[k].x,b=y+sides[k].y;
                if (!wall(g,a,b)) continue;
                result=sprout(g,a,b,v->age-1,0);
                if (result==PLANTED || result==RETRY) break;
            }
            if (result!=RETRY) v->age=0;
        }
    }
}

// The reaction pass runs top down. Mark bubbles so gravity wakes
// their new neighbors, even when the rest of the row was asleep.
static void rise(Game *g,int x,int y) {
    int side=(x+y+g->tick)&1 ? 1 : -1;
    for (int i=0;i<3;i++) {
        int d=i==0 ? 0 : i==1 ? side : -side;
        if (g->cell[y-1][x+d]!=AIR || (d && g->cell[y][x+d]!=AIR)) continue;
        g->cell[y-1][x+d]=RISING;
        g->cell[y][x]=AIR;
        wake(g,x-1,x+1,y-1,y);
        return;
    }
    // A rising bubble displaces a trapped layer towards its free edge.
    if (g->cell[y-1][x]!=GAS) return;
    for (int i=0;i<2;i++) {
        int d=i ? -side : side;
        int a=x;
        while (abs(a-x)<RANGE && g->cell[y-1][a]==GAS) a+=d;
        if (g->cell[y-1][a]!=AIR) continue;
        g->cell[y-1][a]=RISING;
        g->cell[y][x]=AIR;
        wake(g,a,a,y-1,y-1);
        wake(g,x,x,y,y);
        return;
    }
}

// Read the live row, including changes made earlier in this pass. The
// comparisons below work in either byte order and at unaligned positions.
static uint64_t eightCells(const uint8_t *p) {
    uint64_t word;
    memcpy(&word,p,sizeof word);
    return word;
}

static int skipReaction(const uint8_t *row,int x,int right) {
    // None of the first four materials initiates melting, ignition or cooling.
    // Lava still inspects adjacent sand and water, even across a batch edge.
    _Static_assert(AIR==0 && WATER==1 && SAND==2 && ROCK==3,"low two bits");
    return x+7<=right && !(eightCells(row+x) & UINT64_C(0xfcfcfcfcfcfcfcfc));
}

// Only lava present at the start of the tick melts sand and gold. Mark new liquid
// until the pass ends so scan direction and reload spans cannot extend a seam.
static void react(Game *g,uint8_t melted[H]) {
    int bursts=4;
    for (int y=2;y<H-2;y++) {
        int left=g->left[y],right=g->right[y];
        // Bottom-up settling can consume the wake above a moving row
        // before this pass sees the new contact. Include that row's span.
        if (y+1<H-2) {
            g->active[y]|=g->active[y+1];
            if (g->left[y+1]<left) left=g->left[y+1];
            if (g->right[y+1]>right) right=g->right[y+1];
        }
        if (left>right) continue;
        g->left[y]=left;
        g->right[y]=right;
        int length=right-left+1;
        uint8_t *row=&g->cell[y][left];
        if (!memchr(row,LAVA,length) && !memchr(row,OIL,length) && !memchr(row,GAS,length) && !memchr(row,PRIMED,length)) continue;
        for (int x=left;x<=right;x++) {
            if (skipReaction(g->cell[y],x,right)) { x+=7; continue; }
            int m=g->cell[y][x];
            if (m==PRIMED || ((m==OIL || m==GAS) && heat(g,x,y))) {
                if (m==OIL) g->cell[y][x]=LIGHTING_OIL;
                else if (!bursts) g->cell[y][x]=PRIMED;
                else {
                    burst(g,x,y);
                    bursts--;
                }
                wake(g,x,x,y,y);
                continue;
            }
            if (m!=LAVA) continue;
            for (int k=0;k<4;k++) {
                int a=x+sides[k].x,b=y+sides[k].y;
                int grain=g->cell[b][a];
                if (grain!=ORE && grain!=SAND) continue;
                g->cell[b][a]=MELTING;
                melted[b]=1;
                spray(g,a,b,grain);
                wake(g,a,a,b,b);
            }
        }
    }
    // Existing lava gets first use of water, then freshly melted grains.
    for (int y=2;y<H-2;y++) {
        int left=g->left[y],right=g->right[y];
        if (left>right) continue;
        uint8_t *row=&g->cell[y][left];
        int length=right-left+1;
        if (!memchr(row,LAVA,length) && !memchr(row,FLAME,length) && !memchr(row,HOT_OIL,length)) continue;
        for (int x=left;x<=right;x++) {
            if (skipReaction(g->cell[y],x,right)) { x+=7; continue; }
            int m=g->cell[y][x];
            if (m==LAVA || m==FLAME || m==HOT_OIL) cool(g,x,y);
        }
    }
    for (int y=2;y<H-2;y++) if (melted[y]) {
        for (int x=g->left[y];x<=g->right[y];x++) if (g->cell[y][x]==MELTING) {
            g->cell[y][x]=LAVA;
            cool(g,x,y);
        }
    }
    // Both cooling and blasts can open a diagonal escape on a later row.
    for (int y=2;y<H-2;y++) {
        int left=g->left[y],right=g->right[y];
        if (left>right || !memchr(&g->cell[y][left],GAS,right-left+1)) continue;
        for (int x=left;x<=right;x++) if (g->cell[y][x]==GAS) rise(g,x,y);
    }
}

// A continuous cracked seam shares its supports. Splitting it by mining
// leaves each side to stand or fall on its own.
static void collapse(Game *g,int y) {
    int x=g->left[y],right=g->right[y];
    while (x<=right) {
        uint8_t *seam=memchr(&g->cell[y][x],FRAGILE,right-x+1);
        if (!seam) break;
        int start=(int)(seam-g->cell[y]);
        while (g->cell[y][start-1]==FRAGILE) start--;
        int held=0;
        for (x=start;g->cell[y][x]==FRAGILE;x++) {
            int m=g->cell[y+1][x];
            held|=soil(m) || m==METAL || m==RIM;
        }
        if (!held) {
            fill(g,start,y,x-start,1,RUBBLE);
            wake(g,start,x-1,y,y);
        }
    }
}

static int sinks(int m,int below) {
    return below==AIR || below==GAS || (m==WATER && oil(below));
}

// A sloping bank can put the roof several cells beyond the sill. Look
// only along the open cut, never through a wall or across another liquid.
static int bankAbove(const Game *g,int end,int y,int d) {
    for (int i=-1;i<=6;i++) {
        int x=end+i*d;
        if (i>0 && g->cell[y][x]!=AIR) break;
        for (int j=1;j<=10;j++) if (!openCell(g->cell[y-j][x])) return 1;
    }
    return 0;
}

// A closed dam can sleep after a single scan. Track just the foot of
// each thin face, rechecking head independently of active row bounds.
// Direction zero is abrasion and needs a fresh impact every tick.
static void loadSite(Game *g,int x,int y,int d) {
    for (int i=0;i<g->loadCount;i++) {
        Load *p=&g->loads[i];
        if (p->x==x && p->y==y && p->direction==d) { p->hit=1; return; }
    }
    if (g->loadCount<LOADS) g->loads[g->loadCount++]=(Load){x,y,d,0,1};
}

static int thickness(const Game *g,int x,int y,int d) {
    int w=0;
    while (w<3 && g->cell[y][x+w*d]==EARTH) w++;
    return g->cell[y][x+w*d]==AIR ? w : 0;
}

// Mining or draining can wake just the dry edge. Look back through
// at most three cells and register the same wet foot from either side.
static void checkDam(Game *g,int x,int y,int d) {
    int wet=x;
    if (g->cell[y][x-d]!=WATER) {
        if (g->cell[y][x+d]!=AIR) return;
        for (int i=1;i<3 && g->cell[y][wet-d]==EARTH;i++) wet-=d;
        if (g->cell[y][wet-d]!=WATER) return;
    }
    if (g->cell[y+1][wet]!=EARTH && thickness(g,wet,y,d)) loadSite(g,wet,y,d);
}

static void wear(Game *g) {
    int kept=0;
    for (int i=0;i<g->loadCount;i++) {
        Load p=g->loads[i];
        int x=p.x,y=p.y,d=p.direction;
        if (g->cell[y][x]!=EARTH) continue;
        int w=1;
        if (d) {
            w=thickness(g,x,y,d);
            if (!w || g->cell[y][x-d]!=WATER || g->cell[y+1][x]==EARTH) continue;
            int h=0;
            while (h<19 && g->cell[y-h][x-d]==WATER && g->cell[y-h][x-2*d]==WATER) h++;
            if (h<19) { p.ticks=0; g->loads[kept++]=p; continue; }
        } else if (!p.hit) continue;
        p.hit=0;
        if (++p.ticks<(d ? 180 : 36)) {
            g->loads[kept++]=p;
            continue;
        }
        // Open one seam. A continuing jet must wear the next layer afresh.
        for (int j=0;j<w;j++) g->cell[y][x+j*d]=AIR;
        wake(g,x-w+1,x+w-1,y,y);
        opening(g,x,y,0,0);
        spray(g,x,y,EARTH);
    }
    g->loadCount=kept;
}

// Only exchange sand with a drop that actually landed on this arc.
static void jetImpact(Game *g,int x,int y,Point landing) {
    if (g->cell[y][x]==EARTH) loadSite(g,x,y,0);
    if (g->cell[y][x]==SAND && !(g->tick%12) && g->cell[landing.y][landing.x]==WATER) {
        scour(g,x,y,landing.x,landing.y,0);
        wake(g,x,x,y,y);
    }
}

// Each column travels horizontally first, then down. Only the part
// through the last valid landing carried water across the cut.
static void jetGlint(Glint *a,const Jet *jet,int n,int d) {
    if (jet->y>=a->origin.y+ROTOR_SIZE || jet->y+jet->drop[n]<a->origin.y) return;
    for (int k=1;k<=n;k++) {
        for (int v=jet->drop[k-1];v<=jet->drop[k];v++) {
            if (inCut(a,jet->x+k*d,jet->y+v)) {
                startGlint(a,jet->x+jet->dx,jet->y+jet->drop[n]);
                return;
            }
        }
    }
}

// Extend a fed row's normal transfer. Require a sill and roof
// so a waterfall hitting open ground cannot launch a jet.
static Point outflow(Game *g,int end,int y,int d,int width,int feed,int *cursor) {
    int lip=end+d;
    Point start={lip,y};
    if (width<5 || g->cell[y+1][end]==SAND) return start;
    if (openCell(g->cell[y+1][lip]) && openCell(g->cell[y+2][lip]) && openCell(g->cell[y+3][lip])) return start;
    // Take the greatest head along this run, even behind a flooded recess.
    // Two adjacent columns exclude a lone stream falling onto the row.
    int best=0;
    for (int i=4;i<width && i<=12 && best<MAX_HEAD;i++) {
        int x=end-i*d,head=0;
        while (head<MAX_HEAD && g->cell[y-head-1][x]==WATER && g->cell[y-head-1][x+d]==WATER) head++;
        if (head>best) best=head;
    }
    if (best<HEAD || !bankAbove(g,end,y,d)) return start;
    Jet jet={.x=end,.y=y};
    Point impact={0};
    int n=0,flight=0,drop=0;
    for (int k=1;k<=2*best;k++) {
        int x=end+k*d;
        if (g->cell[y+drop][x]>=SAND) { impact=(Point){x,y+drop}; break; }
        // A sill carries the stream level. Beyond it gravity accelerates
        // the jet. Cross previous falling drops but never replace them.
        if (!drop && (!openCell(g->cell[y+1][x]) || !openCell(g->cell[y+2][x]) ||
                      !openCell(g->cell[y+3][x]))) flight=0;
        else flight++;
        int fall=flight*flight/(2*best);
        while (drop<fall && g->cell[y+drop+1][x]<SAND) drop++;
        jet.drop[k]=drop;
        if (g->cell[y+drop][x]==AIR) n=k;
        if (drop<fall || (drop && g->cell[y+drop+1][x]>=SAND)) {
            impact=(Point){x,y+drop+1};
            break;
        }
    }
    drop=jet.drop[n];
    jet.dx=n*d;
    if (n>1) {
        // The caller moves the leading drop. Draw extra drops from the
        // same run, leaving the feed and occupied landings untouched.
        jet.volume=1;
        Point landing={0};
        int source=feed-1, left=d>0 ? end-width+1 : end;
        for (int k=n-2;k>1 && jet.volume<=best/7;k-=2) {
            int x=end+k*d,b=y+jet.drop[k];
            if (g->cell[b][x]!=AIR) continue;
            if (source<left || g->cell[y-1][source]!=WATER) break;
            g->cell[y-1][source--]=AIR;
            g->cell[b][x]=WATER;
            wake(g,x,x,b,b);
            // A trailing drop can still be level after the tip begins
            // to fall. Skip it even when the whole row is awake.
            if (b==y && x>*cursor) *cursor=x;
            landing=(Point){x,b};
            jet.volume++;
        }
        if (jet.volume>1) {
            if (impact.x && abs(impact.x-end)<=n+1) jetImpact(g,impact.x,impact.y,landing);
            // Follow the narrow throat, including a pilot hole through a
            // thicker wall. Only the first exposed layer takes the impact.
            for (int j=-1;j<=1;j+=2) for (int k=1;k<n && k<=4 && !jet.drop[k];k++) {
                int x=end+k*d;
                int m=g->cell[y+j][x];
                if (m==AIR || m==WATER) continue;
                jetImpact(g,x,y+j,landing);
                break;
            }
        }
        if (g->fx.glint.wait) jetGlint(&g->fx.glint,&jet,n,d);
        if (g->jetCount<JETS) g->jets[g->jetCount++]=jet;
        wake(g,end+jet.dx,end+jet.dx,y+drop,y+drop);
    }
    return (Point){end+jet.dx,y+drop};
}

// Exchange a slick or loose bed grain with its downstream neighbor.
// Work upstream so no grain can travel twice in the same pass.
static void carry(Game *g,Flow f) {
    int d=f.dx>0 ? 1 : -1;
    for (int x=f.x+f.dx-d;x!=f.x;x-=d) {
        if (g->cell[f.y][x]!=WATER) continue;
        int y=f.y-1;
        while (y>f.y-4 && g->cell[y][x]==WATER) y--;
        if (!oil(g->cell[y][x])) {
            y=f.y+1;
            while (y<f.y+7 && g->cell[y][x]==WATER) y++;
            if (g->cell[y][x]!=SAND && g->cell[y][x]!=RUBBLE) continue;
            if (suit(g,x+d,y)) continue;
        }
        int m=g->cell[y][x+d];
        if (m!=AIR && m!=WATER) continue;
        g->cell[y][x+d]=g->cell[y][x];
        g->cell[y][x]=m;
        wake(g,x-1,x+1,y,y);
    }
}

Point millCenter(const Game *g,int i) {
    Point s;
    if (i<RIVERS) s=g->rivers[i].source;
    else {
        Spring p=g->springs[(i-RIVERS)*MILL_STEP];
        s=(Point){p.x,p.y};
    }
    return s.x && s.x<W-7 && s.y<H-18 ? (Point){s.x+5,s.y+16} : (Point){0};
}

static int overlaps(Flow f,int x,int radius) {
    return abs(2*(x-f.x)-f.dx)<=abs(f.dx)+2*radius;
}

static int span(Point d) { return abs(d.x)>abs(d.y) ? abs(d.x) : abs(d.y); }

static int openCorner(const Game *g,Point from,Point to) {
    return openCell(g->cell[from.y][to.x]) || openCell(g->cell[to.y][from.x]);
}

static int openStep(const Game *g,Point from,Point to) {
    return openCell(g->cell[to.y][to.x]) && openCorner(g,from,to);
}

// The nearest point on the moving liquid segment must reach the swept disk.
// Trace its spoke so that a bank screens the paddles behind it.
static int paddle(const Game *g,Point p,Flow f) {
    int dx=f.x-p.x,dy=f.y-p.y;
    if (f.dy) dy=clamp(0,dy,dy+f.dy-1);
    else if (f.dx>0) dx=clamp(0,dx,dx+f.dx);
    else dx=clamp(0,dx+f.dx,dx);
    int r2=dx*dx+dy*dy;
    if (r2<16 || r2>MILL_RADIUS*MILL_RADIUS || !liquid(g->cell[p.y+dy][p.x+dx])) return 0;
    int steps=span((Point){dx,dy});
    Point from=p;
    for (int k=1;k<=steps;k++) {
        int x=(abs(dx)*k+steps/2)/steps,y=(abs(dy)*k+steps/2)/steps;
        Point to={p.x+(dx<0 ? -x : x),p.y+(dy<0 ? -y : y)};
        if (from.x!=to.x && from.y!=to.y && !openCorner(g,from,to)) return 0;
        int m=g->cell[to.y][to.x];
        // A floating deck at the hub can ride the same current.
        if (!openCell(m) && !(m==ICE && x*x+y*y<=16)) return 0;
        from=to;
    }
    int torque=dy*f.dx-dx*f.dy;
    return (torque>0)-(torque<0);
}

static int flowReaches(Flow f,int x,int y,int radius,int margin) {
    if (f.dy) return abs(f.x-x)<=radius && y>=f.y-2-margin && y<=f.y+f.dy+2+margin;
    return abs(y-f.y)<=3+margin && overlaps(f,x,radius);
}

// A jet can shift a log and a slab can carry the diver one cell before
// they sample the current. Keep the original order for competing flows.
static int movesMatter(const Game *g,Flow f) {
    // All spills can shift oil, grains or a slab on a drift tick.
    if (f.dx && !(g->tick%3)) return 1;
    if (f.dy>=10 && !(g->tick%12) && g->cell[f.y+f.dy][f.x]!=AIR) return 1;
    if (flowReaches(f,px(g),py(g),3,1)) return 1;
    for (int i=0;i<LOGS;i++) {
        Point p=g->logs[i];
        if (p.x && flowReaches(f,p.x,p.y,HALF_LOG+1,0)) return 1;
    }
    return 0;
}

// Piece footprints never overlap, so a ROTOR_SIZE-sized bin holds at most one
// hub, even for saves with a different grid origin. Indices last one tick.
typedef struct {
    uint16_t hub[(H+ROTOR_SIZE-1)/ROTOR_SIZE][(W+ROTOR_SIZE-1)/ROTOR_SIZE];
    int torque[PIECES];
} Rotors;

static void recordWater(Game *g,Flow f) {
    // Every impact counts, even when the flow is omitted from the motion list.
    if (f.dy>=18 && g->cell[f.y+f.dy][f.x]==EARTH) loadSite(g,f.x,f.y+f.dy,0);
    if (g->motionCount<FLOWS || (g->motionCount<MOTION_FLOWS && movesMatter(g,f)))
        g->flows[g->motionCount++]=f;
}

static void turnWheels(const Game *g,Flow f,int turning[MILLS],Rotors *rotors) {
    for (int i=0;i<MILLS;i++) {
        Point p=millCenter(g,i);
        if (p.x) turning[i]+=paddle(g,p,f);
    }
    // Sample every transfer, including those outside the capped motion list.
    if (!rotors) return;
    int left=f.x+(f.dx<0 ? f.dx : 0),right=f.x+(f.dx>0 ? f.dx : 0);
    int lastX=clamp(right+MILL_RADIUS,0,W-1)/ROTOR_SIZE,lastY=clamp(f.y+f.dy+MILL_RADIUS,0,H-1)/ROTOR_SIZE;
    for (int y=clamp(f.y-MILL_RADIUS,0,H-1)/ROTOR_SIZE;y<=lastY;y++)
        for (int x=clamp(left-MILL_RADIUS,0,W-1)/ROTOR_SIZE;x<=lastX;x++) {
            int k=rotors->hub[y][x]-1;
            if (k<0) continue;
            Piece p=g->pieces[k];
            rotors->torque[k]+=paddle(g,(Point){p.x,p.y},f);
        }
}

// A wall beside the flowing row or its supply confines the stream.
// Keep the original pressure and carry path against a bank.
static int freeSide(const Game *g,int x,int y) {
    return openCell(g->cell[y][x]) && openCell(g->cell[y-1][x]);
}

// A mixed fall turns one paddle. Only the water within it contributes
// spray, currents or erosion. Both spans use the same spill test.
typedef struct { int16_t last,bottom; } Fall;

static int descend(Fall *f,int y) {
    if (f->last!=y+1) f->bottom=y+1;
    f->last=y;
    return f->bottom-y;
}

// Credit each uninterrupted run of actual descents once. The liquid
// above it may stay put, ignite, or move sideways instead of following.
static void turnFall(const Game *g,int x,Fall f,int turning[MILLS],Rotors *rotors) {
    int h=f.bottom-f.last;
    if (h>=4) turnWheels(g,(Flow){x,f.last+1,0,h},turning,rotors);
}

static int spills(const Game *g,const Fall falls[W],int end,int y,int d,int target) {
    Point mouth=g->rivers[1].drain;
    if (target!=end+d) return 1;
    if (mouth.x && !g->off[RIM_DRAIN+1] && target<=mouth.x+1 && abs(y-mouth.y)<=8) return 1;
    for (int k=1;k<=4;k++) {
        int u=end+k*d;
        if (!openCell(g->cell[y][u])) break;
        Fall f=falls[u];
        if (f.last>=y && f.last<=y+3 && f.bottom>=y+5) return 1;
    }
    return 0;
}

void settle(Game *g) {
    Glint *glint=&g->fx.glint;
    int turning[MILLS]={0};
    Rotors index,*rotors=NULL;
    for (int i=0;i<g->count;i++) {
        Piece p=g->pieces[i];
        if (p.kind!=ROTOR) continue;
        if (!rotors) {
            rotors=&index;
            memset(rotors->hub,0,sizeof rotors->hub);
        }
        rotors->hub[p.y/ROTOR_SIZE][p.x/ROTOR_SIZE]=i+1;
        rotors->torque[i]=0;
    }
    // Merge consecutive one-cell descents in the bottom-up pass. Like
    // jets, these spans last one tick and have no authority over water.
    Fall falls[W]={0},water[W]={0};
    g->motionCount=0;
    g->jetCount=0;
    uint8_t melted[H]={0};
    react(g,melted);
    // Check dry leaves after cooling. A sprayed flame can burn out
    // during settling before the next vine pass.
    for (int i=0;i<VINES;i++) {
        Site *v=&g->vines[i];
        if (!v->x || v->age>=EMBER || g->cell[v->y][v->x]!=AIR) continue;
        for (int k=0;k<4;k++)
            if (g->cell[v->y+sides[k].y][v->x+sides[k].x]==FLAME) lightPlant(g,v);
    }
    for (int y=H-3;y>=2;y--) {
        int dir=randomBits(g)&1 ? 1 : -1;
        if (g->left[y]>g->right[y]) continue;
        collapse(g,y);
        // The solver scans bottom-up. A front can only stay on this
        // row or move to one already visited. Skip unrelated transfers.
        int tracked=glint->life && glint->tip.y==y;
        int falling=tracked || (glint->wait && cutRow(glint,y+1));
        int spilling=tracked || (glint->wait && cutRow(glint,y));
        int left=g->left[y],right=g->right[y];
        uint64_t active=g->active[y],changed=0;
        if (!active || (left==2 && right==W-3)) active=UINT64_MAX;
        g->active[y]=0;
        g->left[y]=W;
        g->right[y]=0;
        int first=W,last=0;
        for (int x=dir>0 ? left : right;x>=left && x<=right;x+=dir) {
            if (!(active & (1ull<<(x/32)))) {
                uint64_t rest=active & (dir>0 ? UINT64_MAX<<(x/32) : UINT64_MAX>>(63-x/32));
                if (!rest) break;
                x=dir>0 ? 32*__builtin_ctzll(rest)-1 : 32*(64-__builtin_clzll(rest));
                continue;
            }
            int m=g->cell[y][x];
            if (m==AIR || m==ROCK) {
                // Skip an inert run without repeating the active mask test.
                // Both here and in spread, stop at the current block edge.
                _Static_assert(W%32==0,"complete blocks");
                int end=dir>0 ? (x|31) : (x&~31);
                while (x!=end && g->cell[y][x+dir]==m) x+=dir;
                continue;
            }
            if (m==EARTH) {
                checkDam(g,x,y,-1);
                checkDam(g,x,y,1);
                continue;
            }
            if (m==PRIMED) { wake(g,x,x,y,y); continue; }
            // Stagger consumption over 26 seconds. With the traveling fire
            // front, a broad floating slick burns for about half a minute.
            if (m==LIGHTING_OIL || m==HOT_OIL) {
                // Retire only after a spread pass, so a newly lit drop
                // always gets to ignite its neighbors before going out.
                int phase=(37*x+61*y)&~3;
                if (m==HOT_OIL && !((g->tick+phase)%(26*60)))
                    m=g->cell[y+1][x]==WATER ? AIR : IGNITING;
                else m=HOT_OIL;
                g->cell[y][x]=m;
                wake(g,x,x,y,y);
            }
            if (m==RISING) g->cell[y][x]=GAS;
            else if (m==IGNITING || m==FLAME) {
                // Stagger burnout across the surface instead of flashing a whole pool.
                g->cell[y][x]=m==FLAME && !((g->tick+3*x+5*y)%24) ? AIR : FLAME;
            } else if (m==SAND || m==ORE || m==OBSIDIAN || m==RUBBLE) {
                if (!grain(g,x,y,0) && !grain(g,x,y,dir) && !grain(g,x,y,-dir)) continue;
            } else if (liquid(m)) {
                int d=0;
                if (!sinks(m,g->cell[y+1][x])) {
                    if (g->cell[y][x+dir]<SAND && sinks(m,g->cell[y+1][x+dir])) d=dir;
                    else if (g->cell[y][x-dir]<SAND && sinks(m,g->cell[y+1][x-dir])) d=-dir;
                    else continue;
                }
                g->cell[y][x]=g->cell[y+1][x+d];
                g->cell[y+1][x+d]=m;
                if (falling) follow(glint,x,y,x+d,y+1);
                if (!d) {
                    if (falls[x].last!=y+1) turnFall(g,x,falls[x],turning,rotors);
                    descend(&falls[x],y);
                }
                if (m==WATER) {
                    if (d && g->cell[y+1][x]==SAND) scour(g,x,y+1,x+d,y+1,d);
                    else if (!((x+y+g->tick)&3)) scour(g,x+dir,y,x+d,y+1,0);
                    if (!d) {
                        int h=descend(&water[x],y);
                        if (h>=4 && g->cell[y-1][x]!=WATER)
                            recordWater(g,(Flow){x,y+1,0,h});
                    }
                    if (abs(x-px(g))<88 && abs(y-py(g))<70 &&
                        g->cell[y+2][x+d]!=AIR && !(randomBits(g)%12)) spray(g,x+d,y,WATER);
                }
            } else continue;
            changed|=blocks(x-2,x+2);
            if (x<first) first=x;
            if (x>last) last=x;
        }
        // Spread a continuous liquid row towards its free ends. Feed from above
        // through a full row, so even a one-cell side outlet can drain a lake.
        // A falling cell can split a run. Include both halves, even if
        // the feed or outlet is far beyond the active span.
        int x=left-1;
        while (liquid(g->cell[y][x-1])) x--;
        for (;x<=right+1;) {
            int m=g->cell[y][x];
            if (!liquid(m)) {
                if (!(active & (1ull<<(x/32)))) {
                    uint64_t rest=active & (UINT64_MAX<<(x/32));
                    if (!rest) break;
                    x=32*__builtin_ctzll(rest);
                    while (x<=right+1 && liquid(g->cell[y][x-1])) x--;
                } else if (x%32<=24 && eightCells(&g->cell[y][x])==UINT64_C(0x0101010101010101)*m) x+=8;
                else x++;
                continue;
            }
            int a=x,west=-1,feed=-1;
            while (g->cell[y][x]==m) {
                if (g->cell[y-1][x]==m) {
                    if (west<0) west=x;
                    feed=x;
                }
                x++;
            }
            int b=x-1;
            // On an open sheet take a real drop near the center of the
            // supply. Always taking its east edge builds a westward wedge.
            // Against a full-height back wall draw from the bank instead.
            // Leave confined pressure outlets and stepped lips alone.
            if (m==WATER && feed>west && freeSide(g,b+1,y)) {
                if (freeSide(g,a-1,y)) {
                    int mid=(west+feed+(dir>0))/2;
                    if (g->cell[y-1][mid]==WATER) feed=mid;
                    else if (dir<0) feed=west;
                } else {
                    int j=0;
                    while (j<=HEAD && j<=y && !openCell(g->cell[y-j][a-1])) j++;
                    if (j>HEAD && !openCell(g->cell[y+1][a]) && !openCell(g->cell[y+1][a+1])) feed=west;
                }
            }
            for (int pass=0;pass<2;pass++) {
                int d=pass ? -dir : dir;
                int end=d>0 ? b : a;
                if (g->cell[y][end+d]!=AIR) continue;
                Point target=m==WATER && feed>=0 ? outflow(g,end,y,d,b-a+1,feed,&x) : (Point){end+d,y};
                if (feed<0 && g->cell[y+1][end+d]!=AIR) continue;
                Point from=feed>=0 ? (Point){feed,y-1} : (Point){end,y};
                g->cell[from.y][from.x]=AIR;
                g->cell[target.y][target.x]=m;
                if (spilling) follow(glint,end,y,target.x,target.y);
                // Skip the airborne drop even when a full scan reaches its landing.
                if (target.y==y && target.x>x) x=target.x;
                if (feed>=0 && m==WATER) scour(g,end,y+1,target.x,target.y,d);
                if (feed>=0 && abs(feed-end)>=6) {
                    Flow f={feed,y,end-feed,0};
                    if (spills(g,falls,end,y,d,target.x)) turnWheels(g,f,turning,rotors);
                    if (m==WATER && spills(g,water,end,y,d,target.x)) recordWater(g,f);
                }
                changed|=blocks(a-2,b+2);
                if (a<first) first=a;
                if (b>last) last=b;
                break;
            }
            if (g->cell[y][x]==m) x++;
        }
        // Include the row supplying water and the diagonal landing sites.
        // Rows below us will consume their new spans on the next tick.
        if (changed) mark(g,clamp(first-2,2,W-3),clamp(last+2,2,W-3),y-2,y+2,changed);
        // A newly molten grain can touch more grains even in a sealed pocket.
        if (melted[y]) wake(g,left,right,y-1,y+1);
    }
    for (int x=2;x<W-2;x++) turnFall(g,x,falls[x],turning,rotors);
    g->flowCount=clamp(g->motionCount,0,FLOWS);
    for (int i=0;i<g->motionCount;i++) {
        Flow f=g->flows[i];
        if (f.dx) {
            if (!(g->tick%3)) carry(g,f);
            continue;
        }
        int y=f.y+f.dy-1;
        if (g->cell[y+1][f.x]==AIR) continue;
        if (i<g->flowCount && abs(f.x-px(g))<88 && abs(y-py(g))<70) {
            Mote *p=spray(g,f.x,y,WATER);
            p->vx*=2;
            if (f.dy>40) p->vy*=2;
        }
        if (f.dy>=10 && !(g->tick%12)) {
            int d=g->tick%24 ? 1 : -1;
            // Lift a grain through shallow water. Let the usual gravity
            // and current settle it downstream, even outside the camera.
            int bed=y+1;
            while (bed<y+7 && g->cell[bed][f.x]==WATER) bed++;
            if (g->cell[bed][f.x]==SAND && g->cell[y][f.x]==WATER) {
                scour(g,f.x,bed,f.x,y,d);
                wake(g,f.x,f.x,y,bed);
            }
        }
    }
    wear(g);
    for (int i=0;i<MILLS;i++) {
        if (!millCenter(g,i).x) continue;
        Mill *m=&g->mills[i];
        m->light=clamp(m->light+(turning[i] ? 4 : -1),0,GLOW);
        if (turning[i]) m->turn=(m->turn+clamp(turning[i],-1,1)+64)%64;
    }
    if (rotors) for (int i=0;i<g->count;i++) {
        Piece *p=&g->pieces[i];
        if (p->kind!=ROTOR) continue;
        int torque=rotors->torque[i];
        p->light=clamp(p->light+(torque ? 4 : -1),0,GLOW);
        if (torque) p->turn=(p->turn+clamp(torque,-1,1)+64)%64;
    }
}

int clear(const Game *g,int x,int y) {
    if (x<4 || y<5 || x>W-5 || y>H-6) return 0;
    for (int j=y-3;j<=y+3;j++)
        for (int i=x-2;i<=x+2;i++) {
            int m=g->cell[j][i];
            if (m!=MOVING && !openCell(m)) return 0;
        }
    return 1;
}

static int shielded(const Game *g,int x,int y,int piece) {
    int dx=x-px(g),dy=y-py(g);
    int n=abs(dx)>abs(dy) ? abs(dx) : abs(dy);
    for (int i=1;i<n;i++) {
        int m=g->cell[py(g)+dy*i/n][px(g)+dx*i/n];
        if (m==METAL || (piece && !openCell(m))) return 1;
    }
    return 0;
}

static int inSwing(const Game *g,int x,int y) {
    int reach=REACH,width=6;
    int diagonal=g->dx && g->dy;
    int forward=x*g->dx+y*g->dy,side=x*g->dy-y*g->dx;
    return forward>=(diagonal ? 0 : 1) && x*x+y*y<=reach*reach &&
           side*side<=width*width*(diagonal ? 2 : 1);
}

static int solid(Piece p) {
    return p.kind==STONE || p.kind==WOOD || p.kind==BOMB || (p.kind==GATE && !p.state);
}

// The middle three rows form a solid tray. Every stored drop has a
// reserved cell to return to, even inside a completely flooded enclosure.
static int tray(int kind) { return kind==SPLITTER || kind==BUCKET; }

// Rim squares can overlap the home grid, and floating pieces can move off
// it. Placement snaps, but the removal outline and action need the same owner.
static Point buildTarget(const Game *g) {
#ifdef __EMSCRIPTEN__
    if (g->pinned) return g->pointed;
#endif
    return g->cursor;
}

static int overlapsBox(Piece p,int x,int y,int w,int h) {
    if (!p.motion.pitch) return abs(x-p.x)<=w+halfWidth(p) && abs(y-p.y)<=h+extent(p.kind);
    if (abs(x-p.x)>w+TIMBER_RADIUS || abs(y-p.y)>h+TIMBER_RADIUS) return 0;
    for (int j=-HALF;j<=HALF;j++) for (int a=-HALF;a<=HALF;a++) {
        Point q=plankCell(p,a,j);
        if (abs(x-q.x)<=w && abs(y-q.y)<=h) return 1;
    }
    return 0;
}

// A rotated square can fall between all four grid points. For a pad
// also accept its center inside the cursor square. A pixel hit always
// wins at a seam, and a mouse never picks a nearby piece by accident.
static int padCenter(const Game *g,Piece p) {
#ifdef __EMSCRIPTEN__
    if (g->pinned) return 0;
#endif
    return p.motion.pitch && abs(p.x-g->cursor.x)<=HALF && abs(p.y-g->cursor.y)<=HALF;
}

static int overlapsPiece(const Game *g,int x,int y,int w,int h,int *target) {
    int overlap=0;
    if (target) *target=-1;
    for (int i=0;i<g->count;i++) {
        Piece p=g->pieces[i];
        if (!overlapsBox(p,x,y,w,h)) continue;
        if (!target) return 1;
        // A preview can clip a neighbor before we find the cursor owner.
        overlap=1;
        Point hit=buildTarget(g);
        if (inside(p,hit.x,hit.y)) { *target=i; break; }
        if (padCenter(g,p)) *target=i;
    }
    return overlap;
}

// Solid footprints are a cache. Only the piece record is authoritative on disk.
static void footprint(Game *g,Piece p,int m,int changed) {
    int w=halfWidth(p),h=extent(p.kind);
    if (p.motion.pitch) {
        for (int j=-HALF;j<=HALF;j++) for (int i=-HALF;i<=HALF;i++) {
            Point q=plankCell(p,i,j);
            g->cell[q.y][q.x]=m;
        }
        w=h=TIMBER_RADIUS;
    } else fill(g,p.x-w,p.y-h,2*w+1,2*h+1,m);
    // Restoring temporary MOVING marks on an idle hull changes no cells.
    if (changed) wake(g,p.x-w,p.x+w,p.y-h,p.y+h);
}

// Replace in place, without invoking mining, thawing or ignition. Keep
// the same signed material balance as spraying and cooling.
static void replaceSquare(Game *g,Piece p) {
    int w=halfWidth(p),h=extent(p.kind);
    if (p.motion.pitch) w=h=TIMBER_RADIUS;
    for (int y=p.y-h;y<=p.y+h;y++) for (int x=p.x-w;x<=p.x+w;x++) {
        if (!inside(p,x,y)) continue;
        int m=g->cell[y][x];
        g->sprayDelta+=(m==LAVA || m==ORE || m==SAND)-(m==WATER || m==ICE);
    }
    footprint(g,p,p.kind==DIRT ? EARTH : solid(p) ? BUILT : AIR,1);
    if (tray(p.kind)) fill(g,p.x-w,p.y-1,2*w+1,3,BUILT);

    // Remove dislodged decorations and decks. Fixed mouths stay in the
    // world and only run through an open outlet. Unseal a replaced crack.
    for (int i=0;i<VINES;i++) if (inside(p,g->vines[i].x,g->vines[i].y)) {
        g->vines[i]=(Site){0};
        g->shallow[i]=0;
    }
    for (int i=0;i<LOGS;i++) {
        Point q=g->logs[i];
        if (overlapsBox(p,q.x,q.y,HALF_LOG,0)) g->logs[i]=(Point){0};
    }
    for (int i=0;i<SPRINGS;i++) {
        Spring *s=&g->springs[i];
        if (s->left>FALL && inside(p,s->x,s->y)) s->left=FALL;
    }
    // Frozen play can leave a shot inside the new wall, or wear on fresh dirt.
    for (int i=0;i<FROST;i++)
        if (inside(p,g->frost[i].x,g->frost[i].y)) g->frost[i]=(Site){0};
    for (int i=0;i<VENTS;i++)
        if (inside(p,g->vents[i].x,g->vents[i].y)) g->vents[i]=(Vent){0};
    for (int i=0;i<MOTES;i++)
        if (inside(p,g->motes[i].x/SCALE,g->motes[i].y/SCALE)) g->motes[i].life=0;
    for (int i=0;i<BLASTS;i++)
        if (inside(p,g->blasts[i].x,g->blasts[i].y)) g->blasts[i].life=0;
    if (inside(p,g->hit.x,g->hit.y)) g->hit=(Point){0};
    if (inside(p,g->watered.x,g->watered.y)) {
        g->watered=(Point){0};
        g->growthTicks=0;
    }
    int n=0;
    for (int i=0;i<g->loadCount;i++) {
        Load l=g->loads[i];
        if (!inside(p,l.x,l.y)) g->loads[n++]=l;
    }
    g->loadCount=n;
    n=0;
    for (int i=0;i<g->shotCount;i++) {
        Shot s=g->shots[i];
        if (!inside(p,s.x,s.y)) g->shots[n++]=s;
    }
    g->shotCount=n;
    // Falls can still draw spray before settle rebuilds these lists.
    n=0;
    int visible=0;
    for (int i=0;i<g->motionCount;i++) {
        Flow f=g->flows[i];
        if (overlaps(f,p.x,w) && f.y<=p.y+h && f.y+f.dy>=p.y-h) continue;
        g->flows[n++]=f;
        visible+=i<g->flowCount;
    }
    g->motionCount=n;
    g->flowCount=visible;
    // Curved jets are drawn over terrain until the next solver pass.
    n=0;
    for (int i=0;i<g->jetCount;i++) {
        Jet *j=&g->jets[i];
        int k=0;
        for (;k<=abs(j->dx);k++) {
            int x=j->x+(j->dx>0 ? k : -k);
            if (abs(x-p.x)<=w && j->y+j->drop[k]>=p.y-h &&
                j->y+j->drop[k>0 ? k-1 : 0]<=p.y+h) break;
        }
        if (k>abs(j->dx)) g->jets[n++]=*j;
    }
    g->jetCount=n;
}

// Keep the exact footprint out of the solver until the gate opens.
static void releaseGate(Game *g,int i) {
    Piece p=g->pieces[i];
    for (int j=0;j<GRID;j++)
        memcpy(g->cell[p.y-HALF+j]+p.x-HALF,g->contents[i].cell+j*GRID,GRID);
    g->contents[i]=(Contents){0};
    wake(g,p.x-HALF,p.x+HALF,p.y-HALF,p.y+HALF);
    opening(g,p.x,p.y,HALF,HALF);
}

static void dismantle(Game *g,int i) {
    Piece p=g->pieces[i];
    if (p.kind==GATE && !p.state) releaseGate(g,i);
    else if (solid(p)) {
        footprint(g,p,AIR,1);
        opening(g,p.x,p.y,HALF,HALF);
    }
    if (tray(p.kind)) {
        int w=halfWidth(p);
        opening(g,p.x,p.y,w,1);
        fill(g,p.x-w,p.y-1,2*w+1,3,AIR);
        if (p.kind==BUCKET) for (int j=0;j<p.state;j++)
            g->cell[p.y+1-j/GRID][p.x-HALF+j%GRID]=g->contents[i].cell[j];
        wake(g,p.x-w,p.x+w,p.y-1,p.y+1);
    }
    g->pieces[i]=g->pieces[--g->count];
    g->pieces[g->count]=(Piece){0};
    g->contents[i]=g->contents[g->count];
    g->contents[g->count]=(Contents){0};
    g->fx.cue[i]=g->fx.cue[g->count];
    g->fx.cue[g->count]=(Cue){0};
}

static int plankFits(const Game *g,Piece p,int loading) {
    // BUILT covers every solid. Check non-solid equipment once per
    // plank, not once for each cell of a large checkpoint.
    for (int i=0;i<g->count;i++) {
        Piece device=g->pieces[i];
        if (!solid(device) && overlapsBox(p,device.x,device.y,halfWidth(device),extent(device.kind))) return 0;
    }
    for (int j=-HALF;j<=HALF;j++) for (int i=-HALF;i<=HALF;i++) {
        Point q=plankCell(p,i,j);
        if (q.x<2 || q.x>=W-2 || q.y<2 || q.y>=H-2) return 0;
        int m=g->cell[q.y][q.x];
        if (loading ? m!=AIR : m==RIM || m==BUILT || suit(g,q.x,q.y)) return 0;
        if (!loading) for (int k=0;k<RIVERS;k++) {
            Point d=g->rivers[k].drain;
            if (d.x && abs(q.x-d.x)<=8 && abs(q.y-d.y)<=8) return 0;
        }
    }
    return 1;
}

int restorePiece(Game *g,Piece p) {
    int w=halfWidth(p),h=extent(p.kind);
    int maxState=p.kind==WOOD ? BURN : p.kind==BOMB ? FUSE :
        p.kind==BUCKET ? CAPACITY : p.kind==SPLITTER ? TO_RIGHT : interactive(p.kind);
    int maxTurn=p.kind==ROTOR ? 63 : tray(p.kind);
    if (p.motion.pitch) w=h=0;
    if (g->count>=PIECES || p.x<w+2 || p.x>=W-w-2 || p.y<h+2 || p.y>=H-h-2 ||
        p.kind>=KINDS || p.state>maxState || (p.kind!=ROTOR && p.light && !wideTray(p)) ||
        p.turn>maxTurn || (p.kind==BUCKET && ((!p.turn && p.state==CAPACITY) || (p.turn && !p.state))) ||
        p.light>GLOW || (p.motion.pitch ? !plankFits(g,p,1) : overlapsPiece(g,p.x,p.y,w,h,NULL))) return 0;
    if (solid(p)) {
        for (int j=-h;j<=h;j++) for (int i=-h;i<=h;i++)
            if (g->cell[p.y+j][p.x+i]!=AIR) return 0;
        footprint(g,p,BUILT,1);
    } else if (tray(p.kind)) {
        for (int j=-1;j<=1;j++) for (int i=-w;i<=w;i++)
            if (g->cell[p.y+j][p.x+i]!=AIR) return 0;
        fill(g,p.x-w,p.y-1,2*w+1,3,BUILT);
    }
    if (p.kind==BUCKET) memset(g->contents[g->count].cell,WATER,p.state);
    g->pieces[g->count++]=p;
    return 1;
}

static int protectedSite(const Game *g,Piece plank) {
    if (overlapsBox(plank,g->home.x,g->home.y,3,4)) return 1;
    for (int i=0;i<LOGS;i++) {
        Point p=g->logs[i];
        if (p.x && overlapsBox(plank,p.x,p.y,HALF_LOG,1)) return 1;
    }
    for (int i=0;i<SPRINGS;i++) {
        Spring p=g->springs[i];
        if (p.x && overlapsBox(plank,p.x,p.y,1,0)) return 1;
    }
    for (int i=0;i<RIVERS;i++) {
        River r=g->rivers[i];
        if (r.source.x && overlapsBox(plank,r.source.x,r.source.y,0,0)) return 1;
        if (r.drain.x && overlapsBox(plank,r.drain.x,r.drain.y,8,8)) return 1;
    }
    for (int i=0;i<MILLS;i++) {
        Point p=millCenter(g,i);
        if (p.x && overlapsBox(plank,p.x,p.y,3,3)) return 1;
    }
    for (int i=0;i<VINES;i++) {
        Site p=g->vines[i];
        if (p.x && overlapsBox(plank,p.x,p.y,0,0)) return 1;
    }
    return 0;
}

static Piece cursorPiece(const Game *g) {
    return (Piece){.x=g->cursor.x,.y=g->cursor.y,.kind=g->tool,.light=g->tool==SPLITTER ? WIDE_TRAY : 0};
}

// Removal and preview share the owner, even on a blocked square.
// Removal can swap the last piece into this slot. Never cache the index.
static int buildOverlap(const Game *g,Piece piece,int *target) {
    int w=halfWidth(piece),h=extent(piece.kind);
    int overlap=overlapsPiece(g,piece.x,piece.y,w,h,target);
    // Older builds can cover a pit. Remove the placed piece first.
    if (target && *target>=0) return 1;
    Point hit=buildTarget(g);
    for (int i=0;i<RIVERS;i++) {
        Point p=g->rivers[i].drain;
        if (!p.x || abs(piece.x-p.x)>w+8 || abs(piece.y-p.y)>h+8) continue;
        if (target && abs(hit.x-p.x)<=8 && abs(hit.y-p.y)<=8) *target=g->count+RIM_DRAIN+i;
        return 1;
    }
    return overlap;
}

static int fits(const Game *g,Piece p,int *target) {
    if (buildOverlap(g,p,target) || (p.kind!=DIRT && g->count==PIECES)) return 0;
    int x=p.x,y=p.y,w=halfWidth(p),h=extent(p.kind);
    if (x<w+2 || y<h+2 || x>=W-w-2 || y>=H-h-2) return 0;
    int wall=p.kind==DIRT || solid(p);
    for (int j=y-h;j<=y+h;j++) for (int i=x-w;i<=x+w;i++) {
        int m=g->cell[j][i];
        if (m==RIM || m==BUILT) return 0;
        if ((wall || (tray(p.kind) && abs(j-y)<=1)) && suit(g,i,j)) return 0;
    }
    return 1;
}

// A drifting plank can be up to half a square off the fixed Build grid.
// Snap only the wood preview and placement. Minus still owns the square
// under the pointer, even for an old save with offset neighbors.
int resolveBuild(const Game *g,Piece *out,int *target) {
    Piece p=cursorPiece(g);
    *out=p;
    int slot;
    if (!target) target=&slot;
    int ok=fits(g,p,target);
    if (p.kind!=WOOD || g->count==PIECES || *target>=0) return ok;
    Point hit=buildTarget(g);
    int best=INT_MAX;
    for (int i=0;i<g->count;i++) {
        Piece q=g->pieces[i];
        if (q.kind!=WOOD || abs(q.x-g->cursor.x)>2*GRID || abs(q.y-g->cursor.y)>2*GRID) continue;
        for (int d=0;d<4;d++) {
            int a=GRID*sides[d].x,b=GRID*sides[d].y;
            Point center=plankCell(q,a,b);
            int x=center.x,y=center.y;
            Piece snap={.x=x,.y=y,.kind=WOOD,.motion=q.motion};
            if (q.motion.pitch) { snap.motion.u+=a; snap.motion.v+=b; }
            int dx=x-g->cursor.x,dy=y-g->cursor.y;
            if (!q.motion.pitch && (abs(dx)>HALF || abs(dy)>HALF)) continue;
            if (dx*dx+dy*dy>=best) continue;
            if (!inside(snap,hit.x,hit.y) && !padCenter(g,snap)) continue;
            if (q.motion.pitch) {
                if (!plankFits(g,snap,0)) continue;
            } else if (!dx && !dy) {
                if (ok) { *out=p; return 1; }
                continue;
            }
            else if (!fits(g,snap,NULL)) continue;
            best=dx*dx+dy*dy;
            *out=snap;
        }
    }
    return ok || best!=INT_MAX;
}

static int snap(int value,int origin,int size) {
    int delta=value-origin;
    int pos=origin+(delta+(delta<0 ? -HALF : HALF))/GRID*GRID;
    while (pos<HALF+2) pos+=GRID;
    while (pos>=size-HALF-2) pos-=GRID;
    return pos;
}

// Include the last full square flush with either rim, then rejoin the
// home grid on the first step inward. No strip of ground is unreachable.
static int advance(int pos,int dir,int origin,int size) {
    if (!dir) return pos;
    int next=snap(pos+dir*GRID,origin,size);
    if ((next-pos)*dir>GRID) next-=dir*GRID;
    if ((next-pos)*dir<=0) return dir<0 ? HALF+2 : size-HALF-3;
    return next;
}

// Fine steps belong to Wood only. The flush rim squares are also valid
// grid stops, even when they fall between two home-grid centers.
static void alignCursor(Game *g) {
    Point p=g->cursor;
    if (p.x!=HALF+2 && p.x!=W-HALF-3) g->cursor.x=snap(p.x,g->home.x+17,W);
    if (p.y!=HALF+2 && p.y!=H-HALF-3) g->cursor.y=snap(p.y,g->home.y-1,H);
}

static void selectTool(Game *g,int tool) {
    if (g->tool==WOOD && tool!=WOOD) alignCursor(g);
    g->tool=tool;
}

#ifdef __EMSCRIPTEN__
// Use the displayed camera, even after keyboard travel. The cursor normally
// moves the camera, so freeze that translation until the next directional step.
static int pointedSquare(int pixel,int origin,int size) {
    if (pixel<4 || pixel>=2*(size-2)) return -1;
    int pos=snap(pixel/2,origin,size);
    if (pixel/2<pos-HALF) return HALF+2;
    if (pixel/2>pos+HALF) return size-HALF-3;
    return pos;
}

int pointBuild(Game *g,int x,int y,int click) {
    if (g->clicked) return 0; // A later move in this frame cannot redirect a press.
    if (y<40) {
        if (click==1 && x>=28 && x<28+22*BUILD_TOOLS && y>=3 && y<33)
            selectTool(g,(x-28)/22);
        return 0;
    }
    if (y>=219) return 0;
    Point cam=camera(g);
    int i=pointedSquare(x-cam.x,g->home.x+17,W);
    int j=pointedSquare(y-cam.y,g->home.y-1,H);
    if (i<0 || j<0) return 0;
    g->view=cam;
    g->pointed=(Point){(x-cam.x)/2,(y-cam.y)/2};
    g->pinned=1;
    g->cursor=(Point){i,j};
    g->clicked=click;
    return 1;
}
#endif

static void build(Game *g,int keys,int pressed) {
    int click=0;
#ifdef __EMSCRIPTEN__
    click=g->clicked;
    if (click) {
        g->blocked|=keys&15;
        keys&=~15;
    }
#endif
    if (pressed&(PREV|BRACE)) {
        selectTool(g,(g->tool+BUILD_TOOLS+!!(pressed&BRACE)-!!(pressed&PREV))%BUILD_TOOLS);
        // A wheel event and a grid press can arrive in one SDL batch.
        if (!click) return;
    }
    // A minus press belongs to the displayed square, even on an auto-repeat
    // tick. Never pass a held face button through to the next target.
    if (pressed&JET) {
        if (keys&FIRE) return;
        g->fx.stamp=0;
        int x=g->cursor.x,y=g->cursor.y,k;
        buildOverlap(g,cursorPiece(g),&k);
        if (k>=g->count) {
            int rim=k-g->count-RIM_DRAIN;
            g->rivers[rim].drain=(Point){0};
            g->off[RIM_DRAIN+rim]=0;
        } else if (k>=0) dismantle(g,k);
        else {
            int first=1;
            for (int j=y-HALF;j<=y+HALF;j++) for (int i=x-HALF;i<=x+HALF;i++) {
                if (g->cell[j][i]==ROCK || g->cell[j][i]==EARTH) {
                    cutCell(g,i,j,x,y,&first);
                    g->cell[j][i]=AIR;
                }
            }
            wake(g,x-HALF,x+HALF,y-HALF,y+HALF);
        }
        return;
    }
    if (!(keys&15) || (pressed&15)) g->repeat=g->travelTicks=0;
    if ((keys&15) && g->travelTicks<60) g->travelTicks++;
    if ((keys&15) && (!g->repeat || !--g->repeat)) {
        Point previous=g->cursor;
        g->repeat=pressed&15 ? 16 : g->travelTicks<45 ? 6 : 2;
        g->cursor.x=advance(previous.x,!!(keys&RIGHT)-!!(keys&LEFT),g->home.x+17,W);
        g->cursor.y=advance(previous.y,!!(keys&DOWN)-!!(keys&UP),g->home.y-1,H);
        // Two tilted neighbors can share a grid square. Make intermediate
        // stops with Wood so each seam and empty socket remains reachable.
        if (g->tool==WOOD) {
            int i=0;
            for (;i<g->count;i++) {
                Piece p=g->pieces[i];
                if (p.motion.pitch && abs(p.x-previous.x)<=2*GRID && abs(p.y-previous.y)<=2*GRID) break;
            }
            if (i==g->count) alignCursor(g);
            else {
                g->cursor.x=previous.x+clamp(g->cursor.x-previous.x,-3,3);
                g->cursor.y=previous.y+clamp(g->cursor.y-previous.y,-3,3);
            }
        }
        // A fresh direction or auto-repeat must not edit an unseen square.
        if (previous.x!=g->cursor.x || previous.y!=g->cursor.y) {
#ifdef __EMSCRIPTEN__
            g->pinned=0;
#endif
            return;
        }
    }
    Piece p;
    if (!(pressed&FIRE) || (keys&JET) || !resolveBuild(g,&p,NULL)) return;
    replaceSquare(g,p);
    if (p.kind!=DIRT) g->pieces[g->count++]=p;
    g->fx.stamp=SNAP_TICKS;
    if (p.kind==SOURCE || p.kind==LAVA_SOURCE) opening(g,p.x+HALF,p.y,0,0);
}

static void dig(Game *g,const Piece *gate);

static void toggle(Game *g,int k) {
    Piece *p=&g->pieces[k];
    if (p->kind==SPLITTER) {
        p->state=(p->state+1)%3;
        p->turn=0;
        if (p->state!=TO_LEFT) {
            int port=wideTray(*p) ? GRID : HALF;
            opening(g,p->x+(p->state==TO_RIGHT ? port : -port),p->y+2,0,0);
        }
    } else if (p->kind!=GATE) {
        p->state^=1;
        if ((p->kind==SOURCE || p->kind==LAVA_SOURCE) && !p->state) opening(g,p->x+HALF,p->y,0,0);
    } else if (!p->state) {
        p->state=1;
        releaseGate(g,k);
    } else {
        if (overlapsSuit(p->x-px(g),p->y-py(g),HALF)) return;
        for (int i=0;i<LOGS;i++) {
            Point q=g->logs[i];
            if (q.x && abs(q.x-p->x)<=HALF_LOG+HALF && abs(q.y-p->y)<=HALF) return;
        }
        for (int j=p->y-HALF;j<=p->y+HALF;j++) for (int i=p->x-HALF;i<=p->x+HALF;i++) {
            int m=g->cell[j][i];
            if (m!=AIR && !liquid(m)) {
                // Clear only the opening. Closing needs a fresh swing.
                dig(g,p);
                return;
            }
        }
        // Move the drops before replacing the opening so cleanup clears
        // stale shots and currents without charging the stored volume.
        for (int j=0;j<GRID;j++) {
            uint8_t *row=g->cell[p->y-HALF+j]+p->x-HALF;
            memcpy(g->contents[k].cell+j*GRID,row,GRID);
            memset(row,AIR,GRID);
        }
        p->state=0;
        replaceSquare(g,*p);
    }
}

// Natural valves share pickaxe aiming and feedback, but never
// occupy a Build square or use one of the player's device slots.
Piece swingPiece(const Game *g,int i) {
    if (i<g->count) return g->pieces[i];
    int x=g->home.x+17,k=i-g->count;
    if (k>=RIVER_HEAD) {
        Point p=k>=RIM_DRAIN ? g->rivers[k-RIM_DRAIN].drain : g->rivers[k-RIVER_HEAD].source;
        return (Piece){.x=p.x,.y=p.y,.kind=k>=RIM_DRAIN ? DRAIN : SOURCE,.state=g->off[k]};
    }
    if (x<=WEST || x>=EAST) return (Piece){0};
    return (Piece){.x=k==VOLCANO ? x+53 : x-67,.y=k==VOLCANO ? 37 : 54,
                   .kind=k==VOLCANO ? LAVA_SOURCE : SOURCE,.state=g->off[k]};
}

// Use the normal swing cone and reach, including exposed edges of a piece.
// Prefer the aimed tile and consume only one piece per blow.
int swingTarget(const Game *g,Point *hit) {
    int best=-1,score=INT_MAX;
    for (int i=0;i<g->count+VALVES;i++) {
        int natural=i>=g->count;
        Piece p=swingPiece(g,i);
        int w=natural ? 3 : halfWidth(p),h=natural ? 3 : extent(p.kind);
        if (p.motion.pitch) w=h=TIMBER_RADIUS;
        int dx=p.x-px(g),dy=p.y-py(g);
        if (abs(dx)>REACH+w || abs(dy)>REACH+h) continue;
        // Leave plugs mineable and solid walls opaque.
        if (natural && (!p.x || (p.kind!=DRAIN && !openCell(g->cell[p.y][p.x])) ||
                        shielded(g,p.x,p.y,1))) continue;
        // A gate touching the suit cannot close. Let the swing reach debris
        // even when aimed toward the part of the gate beyond the boots.
        if (interactive(p.kind) && abs(dx)<=w+2 && abs(dy)<=h+3) {
            if (p.kind==GATE && p.state) continue;
            if (!(abs(dx)>w && dx*g->dx>0) && !(abs(dy)>h && dy*g->dy>0)) continue;
        }
        // Score the nearest square of a long tray, not its distant hub.
        int aimX=dx-clamp(dx,h-w,w-h);
        int side=aimX*g->dy-dy*g->dx;
        int cost=aimX*aimX+dy*dy+side*side*3;
        if (cost>=score) continue; // Placed pieces come first and win ties.
        // An open gate still owns its square, even off the valve's center.
        if (natural && pieceAt(g,p.x,p.y)>=0) continue;
        for (int y=dy-h;y<=dy+h && cost<score;y++) for (int x=dx-w;x<=dx+w;x++) {
            if (p.motion.pitch && !inside(p,px(g)+x,py(g)+y)) continue;
            if (natural && (px(g)+x<2 || py(g)+y<2 || px(g)+x>=W-2 || py(g)+y>=H-2)) continue;
            if ((!g->dy && y>3) || !inSwing(g,x,y) || shielded(g,px(g)+x,py(g)+y,1)) continue;
            best=i; score=cost;
            *hit=(Point){px(g)+x,py(g)+y};
            break;
        }
    }
    return best;
}

static int minePiece(Game *g) {
    int best=swingTarget(g,&g->hit);
    if (best<0) return 0;
    Piece p=swingPiece(g,best);
    if (interactive(p.kind)) {
        if (best>=g->count) {
            g->off[best-g->count]^=1;
            if (p.kind!=DRAIN && p.state) opening(g,p.x,p.y,0,0);
        } else {
            toggle(g,best);
            if (p.kind==GATE && p.state!=g->pieces[best].state)
                g->fx.cue[best].motion=GATE_TICKS;
            if (p.kind==SPLITTER) g->fx.cue[best]=(Cue){0};
        }
        g->hit=(Point){p.x,p.y};
        g->blocked|=FIRE; // Consume the entire swing, including a refused close.
        return 1;
    }
    dismantle(g,best);
    for (int i=0;i<6;i++) {
        Mote *m=spray(g,g->hit.x,g->hit.y,ROCK);
        m->chip=p.kind==WOOD ? -m->life : m->life;
    }
    return 1;
}

static void dig(Game *g,const Piece *gate) {
    int a=px(g),b=py(g),first=1;
    for (int j=-REACH;j<=REACH;j++) for (int i=-REACH;i<=REACH;i++) {
        int x=a+i,y=b+j;
        if (x<2 || y<2 || x>=W-2 || y>=H-2) continue;
        if (gate && !inside(*gate,x,y)) continue;
        if ((!g->dy && j>3) || !inSwing(g,i,j)) continue;
        int m=g->cell[y][x];
        if (!mineable(m) || shielded(g,x,y,0)) continue;
        cutCell(g,x,y,a,b,&first);
        if (m==SAND) g->minedSand++;
        if (m==ICE) g->minedIce++;
        if (m==CRACK) for (int k=0;k<SPRINGS;k++) {
            Spring *s=&g->springs[k];
            if (s->x==x && s->y==y) s->left=FALL;
        }
        if (m==ICE) meltCell(g,x,y);
        else g->cell[y][x]=AIR;
        if (!g->hit.x || !(randomBits(g)%8)) {
            g->hit=(Point){x,y};
            Mote *chip=spray(g,x,y,m);
            chip->chip=chip->life;
        }
    }
    if (g->hit.x) wake(g,a-REACH,a+REACH,b-REACH,b+REACH);
}

static void swing(Game *g) {
    g->cooldown=SWING;
    g->hit=(Point){0};
    if (!minePiece(g)) dig(g,NULL);
}

static Point outlet(const Game *g,int i,int k) {
    Point p=g->rivers[i].drain;
    return (Point){p.x+(i ? 0 : k),p.y+(i ? k : 0)};
}

// Return the signed change for the caller's material balance.
static int emit(Game *g,int m,int x,int y) {
    if (g->cell[y][x]!=AIR) return 0;
    g->cell[y][x]=m;
    if (g->fx.glint.wait) follow(&g->fx.glint,x,y,x,y);
    wake(g,x,x,y,y);
    return m==WATER ? 1 : -1;
}

// A continuous feed replaces every falling cell in the same bottom-up
// pass. Leave real gaps in the stream so each surge travels over the lips.
static int lavaPulse(const Game *g) { return g->tick%16<12; }

static void leak(Game *g) {
    for (int i=0;i<RIVER_HEAD;i++) {
        Piece p=swingPiece(g,g->count+i);
        if (p.x && !p.state && (i!=VOLCANO || lavaPulse(g)))
            g->sprayDelta+=emit(g,i==VOLCANO ? LAVA : WATER,p.x,p.y);
    }
    // Each river starts at its own head. Nothing collected at the rim
    // feeds a source, even when both streams share one exit.
    for (int i=0;i<RIVERS;i++) {
        River *r=&g->rivers[i];
        if (!r->drain.x || g->off[RIM_DRAIN+i]) continue;
        for (int k=-8;k<=8;k++) {
            Point p=outlet(g,i,k);
            int m=g->cell[p.y][p.x];
            if (!liquid(m)) continue;
            g->cell[p.y][p.x]=AIR;
            r->drained++;
            g->riverDelta+=(m==LAVA)-(m==WATER);
            wake(g,p.x,p.x,p.y,p.y);
        }
    }
    for (int i=0;i<RIVERS;i++) {
        Point p=g->rivers[i].source;
        if (p.x && !g->off[RIVER_HEAD+i]) g->riverDelta+=emit(g,WATER,p.x,p.y);
    }
    for (int i=0;i<SPRINGS;i++) {
        Spring *s=&g->springs[i];
        if (!s->left) continue;
        int closed=s->left>FALL;
        if (!closed && !openCell(g->cell[s->y][s->x])) continue;
        if (closed && (s->left==SEALED || g->tick%120 || g->cell[s->y][s->x]!=CRACK ||
                       abs(s->x-px(g))>80 || abs(s->y-py(g))>60)) continue;
        int width=closed ? 0 : 1,y=s->y+closed;
        for (int x=s->x-width;x<=s->x+width && s->left;x++) {
            if (g->cell[y][x]!=AIR) continue;
            g->cell[y][x]=WATER;
            if (!closed && g->fx.glint.wait) follow(&g->fx.glint,x,y,x,y);
            g->released++;
            s->left--;
            wake(g,x,x,y,y);
        }
    }
}

// Look for liquid actually entering the drain along an unobstructed
// path. A solid bank or two touching corners cut off its pull.
int draining(const Game *g,int i,int x,int y) {
    if (!g->rivers[i].drain.x || g->off[RIM_DRAIN+i]) return AIR;
    for (int k=-8;k<=8;k++) {
        Point p=outlet(g,i,k);
        if (!liquid(g->cell[p.y][p.x])) continue;
        Point ray={p.x-x,p.y-y};
        int n=span(ray);
        Point from={x,y};
        for (int j=1;j<=n;j++) {
            Point to={x+ray.x*j/n,y+ray.y*j/n};
            if (!openStep(g,from,to)) break;
            from=to;
        }
        if (from.x==p.x && from.y==p.y) return g->cell[p.y][p.x];
    }
    return 0;
}

// Ice and wood both need unbroken water between the hull and the spill.
static int touchingFlow(const Game *g,Flow f,int x,int y,int radius,int depth) {
    if (!f.dx || f.y<=y || f.y>y+depth || !overlaps(f,x,radius)) return 0;
    while (y<f.y && g->cell[y+1][x]==WATER) y++;
    if (y!=f.y) return 0;
    int end=f.x+f.dx;
    int hit=f.dx>0 ? clamp(x,f.x,end) : clamp(x,end,f.x);
    while (x!=hit) {
        x+=x<hit ? 1 : -1;
        if (g->cell[y][x]!=WATER) return 0;
    }
    return 1;
}

static int firstFlow(const Game *g,int y) {
    int first=0,last=g->motionCount;
    while (first<last) {
        int mid=(first+last)/2;
        if (g->flows[mid].y>y) first=mid+1;
        else last=mid;
    }
    return first;
}

static Point rimPull(const Game *g,int x,int y,Point push) {
    for (int i=0;i<RIVERS;i++) {
        Point p=g->rivers[i].drain;
        int a=p.x-x,b=p.y-y;
        if (!p.x || a*a+b*b>18*18 || !draining(g,i,x,y)) continue;
        push.x=2*((a>0)-(a<0));
        push.y=b>0;
    }
    return push;
}

typedef struct { int16_t lo,hi; } HullSpan;

// Reserve a plank and its coast at a nearby outlet. Avoid a descending
// bank that cuts into the hull's room to rise, even with a dry bow.
static int throughFlow(const Game *g,Flow f,int d,int tail,int edge,int top) {
    if ((f.x-edge)*d>0 || (f.x+f.dx-edge)*d<2*GRID) return 0;
    for (int y=top-1;y>=0 && y>=top-GRID;y--)
        if (openCell(g->cell[y][edge]) && !openCell(g->cell[y][edge+2*GRID*d])) return 0;

    // Settle takes one drop from the supply. Trace both water rows
    // from the wet tail up to (but not including) the consumed drop.
    for (int x=tail;(f.x-x)*d>0;x+=d)
        if (g->cell[f.y-1][x]!=WATER || g->cell[f.y][x]!=WATER) return 0;
    return g->cell[f.y][f.x]==WATER;
}

static int woodCurrent(const Game *g,int x,int y,int deep,HullSpan hull,int top,HullSpan contact,
                       int8_t *through) {
    int push=0;
    for (int i=firstFlow(g,y+4);i<g->motionCount;i++) {
        Flow f=g->flows[i];
        if (f.y<=y) break;
        if (!f.dx) continue;
        int d=f.dx>0 ? 1 : -1;
        if (deep) {
            int edge=d>0 ? hull.hi : hull.lo;
            int end=f.x+f.dx;
            int ahead=(end-edge)*d;
            // Keep short interior currents and distant spills as recorded.
            if (ahead>=0 && ahead<=hull.hi-hull.lo) {
                int tail=d>0 ? contact.lo : contact.hi;
                if (!through[i]) through[i]=throughFlow(g,f,d,tail,edge,top) ? 1 : -1;
                if (through[i]<0) continue;
                // Sample the same span whichever supply drop was taken.
                f.x=tail;
                f.dx=end-tail;
            }
        }
        if (!touchingFlow(g,f,x,y,HALF,4)) continue;
        push=d;
    }
    return rimPull(g,x,y+1,(Point){push,0}).x;
}

static Point current(const Game *g,int x,int y,int radius) {
    Point push={0};
    for (int i=0;i<g->motionCount;i++) {
        Flow f=g->flows[i];
        if (!flowReaches(f,x,y,radius,0)) continue;
        if (f.dy) push.y=1;
        else if (g->cell[f.y][x]==WATER) push.x=f.dx>0 ? 1 : -1;
    }
    return rimPull(g,x,y,push);
}

// One index per tick. Moved wood collides through BUILT. Fixed devices
// still use their full bounds, including open gates, lamps and wide trays.
enum { ACROSS=W/GRID, DOWN_BINS=H/GRID };
typedef struct { uint16_t head[DOWN_BINS][ACROSS],link[PIECES]; } Bins;

static int moored(const Game *g,const Bins *bins,Piece plank) {
    int x=plank.x,y=plank.y,r=ROTOR_SIZE/2+(plank.motion.pitch ? TIMBER_RADIUS : HALF);
    for (int j=clamp((y-r)/GRID,0,DOWN_BINS-1);j<DOWN_BINS && j<=(y+r)/GRID;j++)
        for (int i=clamp((x-r)/GRID,0,ACROSS-1);i<ACROSS && i<=(x+r)/GRID;i++) {
            for (int k=bins->head[j][i]-1;k>=0;k=bins->link[k]-1) {
                Piece p=g->pieces[k];
                if (p.kind!=WOOD && overlapsBox(plank,p.x,p.y,halfWidth(p),extent(p.kind))) return 1;
            }
        }
    return protectedSite(g,plank);
}

static void widen(HullSpan *s,int center) {
    if (!s->hi || center-HALF<s->lo) s->lo=center-HALF;
    if (center+HALF>s->hi) s->hi=center+HALF;
}

// Within a hold, push only the material against the advancing wall.
static int displace(Game *g,int x,int y,int dx,int dy,int apply) {
    int m=g->cell[y][x];
    while (m!=AIR && m!=MOVING) {
        if (!openCell(m)) return 0;
        x+=dx; y+=dy;
        int next=g->cell[y][x];
        if (apply && m!=next) {
            g->cell[y][x]=m;
            wake(g,x,x,y,y);
        }
        m=next;
    }
    return 1;
}

// A submerged face can squeeze liquid around the hull only through
// the same liquid. Reuse the frontier for adjacent drops. All marks
// and reservations last for this move only.
enum { RESERVED=MOVING+1, REAR, OUTLET, CHECKED=64, AROUND=-1, PRESS=-2, WET_QUEUE=2*(W+H) };
enum { VISITS_PER_PLANK=GRID*16 };
typedef struct { int16_t x,y; } WetCell;

// A two-cell rim surrounds the world. Limit pressure to the immediate
// neighborhood of this hull and its contact points.
static int nearHull(const Game *g,int x,int y) {
    for (int j=y-2;j<=y+2;j++)
        for (int i=x-2;i<=x+2;i++) {
            int m=g->cell[j][i];
            if (m>=MOVING && m<CHECKED) return 1;
        }
    return 0;
}

typedef struct {
    WetCell queue[WET_QUEUE];
    int first,last,kind,budget;
} Pressure;

static void unmark(Game *g,Pressure *p) {
    for (int i=0;i<p->last && i<WET_QUEUE;i++)
        g->cell[p->queue[i].y][p->queue[i].x]&=~CHECKED;
    p->first=p->last=0;
}

// Retire only spent entries. A long deck can revisit a retired cell,
// but all visits still count against the same per-hull work limit.
static void enqueueWet(Game *g,Pressure *p,int x,int y) {
    WetCell *slot=&p->queue[p->last%WET_QUEUE];
    if (p->last>=WET_QUEUE) g->cell[slot->y][slot->x]&=~CHECKED;
    *slot=(WetCell){x,y};
    p->last++;
    g->cell[y][x]|=CHECKED;
}

// Support follows touching liquid layers down to the actual underside.
// Displacement instead needs an outlet through the same material.
static int wetPath(Game *g,Pressure *p,int dx,const HullSpan *span,int first,int last,WetCell *out) {
    while (p->first<p->last && p->budget-- > 0) {
        WetCell q=p->queue[p->first%WET_QUEUE];
        if (!out && q.x>=first && q.x<=last && q.y==span[q.x].hi+1) return 1;
        for (int i=0;i<4;i++) {
            int a=q.x+sides[i].x,b=q.y+sides[i].y;
            int m=g->cell[b][a];
            if (out) {
                int row=dx ? b : a, pos=dx ? a : b;
                if (m==REAR || (m==AIR && (!span || row<first || row>last || pos<=span[row].lo || pos>=span[row].hi))) {
                    *out=(WetCell){a,b};
                    g->cell[b][a]=OUTLET+p->kind;
                    return 1;
                }
            }
            if ((!out ? liquid(m) : m==p->kind || m==OUTLET+p->kind) && p->last-p->first<WET_QUEUE && nearHull(g,a,b))
                enqueueWet(g,p,a,b);
        }
        p->first++;
    }
    return 0;
}

static int wetOutlet(Game *g,Pressure *p,int x,int y,int dx,const HullSpan *span,int first,int last,WetCell *out) {
    if (!(g->cell[y][x]&CHECKED)) {
        unmark(g,p);
        p->kind=g->cell[y][x];
        enqueueWet(g,p,x,y);
    }
    return wetPath(g,p,dx,span,first,last,out);
}

// Probe the sides at deck height on level hulls. On a slope, start
// from the actual wet upper face. In either case the same body of
// liquid must reach an exposed underside, within one shared budget.
static int immersed(Game *g,const HullSpan *cols,int left,int right,HullSpan sides,int bottom,int n,int tilted) {
    Pressure p;
    p.first=p.last=0;
    p.budget=VISITS_PER_PLANK*n;
    // Seed all contacts together. Re-searching one trapped layer per
    // column could exhaust the budget before reaching the open lake.
    for (int i=0;i<(tilted ? right-left+1 : 2);i++) {
        int x=tilted ? left+i : i ? sides.hi+1 : sides.lo-1;
        if (tilted && !cols[x].lo) continue;
        int y=tilted ? cols[x].lo-1 : bottom-GRID+1;
        if (liquid(g->cell[y][x])) enqueueWet(g,&p,x,y);
    }
    int wet=wetPath(g,&p,0,cols,left,right,NULL);
    unmark(g,&p);
    return wet;
}

static WetCell leading(const HullSpan *span,int i,int dx,int dy) {
    int front=dx+dy>0 ? span[i].hi+1 : span[i].lo-1;
    return dx ? (WetCell){front,i} : (WetCell){i,front};
}

static int exterior(Game *g,HullSpan *span,int first,int last,int dx,int dy,int nwood) {
    int d=dx+dy;
    WetCell out[W];
    Pressure p;
    p.first=p.last=0;
    // Limit repeated searches through fragmented liquids per plank.
    p.budget=VISITS_PER_PLANK*nwood;
    // Reserve room straight ahead first, so that a pool on the floor
    // of an open hold keeps its own air even while the rim is submerged.
    int8_t direct[W];
    for (int i=first;i<=last;i++) {
        int back=d>0 ? span[i].lo : span[i].hi;
        g->cell[dx ? i : back][dx ? back : i]=REAR;
        WetCell front=leading(span,i,dx,dy);
        int x=front.x,y=front.y;
        int j=0;
        while (j<GRID && g->cell[y][x]!=AIR && openCell(g->cell[y][x])) {
            x+=dx; y+=dy; j++;
        }
        direct[i]=g->cell[y][x]==AIR ? j : AROUND;
        if (direct[i]>=0) g->cell[y][x]=RESERVED;
    }
    int n=0,ok=1;
    for (int i=first;i<=last;i++) {
        WetCell front=leading(span,i,dx,dy);
        int x=front.x,y=front.y;
        if (direct[i]>=0) continue;
        // A different surface material (such as flame on burning oil)
        // can push its immediate neighbor one cell.
        int m=g->cell[y+dy][x+dx];
        if (!(g->cell[y][x]&CHECKED) && m!=g->cell[y][x] && ((m&CHECKED) || openCell(m))) {
            x+=dx; y+=dy; direct[i]=PRESS;
        }
        if (!wetOutlet(g,&p,x,y,dx,span,first,last,&out[n])) { ok=0; break; }
        n++;
    }
    unmark(g,&p);
    for (int i=first;i<=last;i++) {
        int back=d>0 ? span[i].lo : span[i].hi;
        uint8_t *cell=&g->cell[dx ? i : back][dx ? back : i];
        if (*cell==REAR) *cell=AIR;

        WetCell front=leading(span,i,dx,dy);
        int x=front.x,y=front.y;
        if (direct[i]==PRESS && ok) {
            g->cell[y+dy][x+dx]=g->cell[y][x];
            wake(g,x+dx,x+dx,y+dy,y+dy);
        }
        if (direct[i]<0) continue;
        g->cell[y+dy*direct[i]][x+dx*direct[i]]=AIR;
        if (ok) displace(g,x,y,dx,dy,1);
    }
    for (int i=0;i<n;i++) {
        int x=out[i].x,y=out[i].y;
        g->cell[y][x]=ok ? g->cell[y][x]-OUTLET : AIR;
        if (ok) wake(g,x,x,y,y);
    }
    return ok;
}

static int onPlank(const Game *g,Piece p) {
    if (p.kind!=WOOD || abs(p.x-px(g))>TIMBER_RADIUS+2) return 0;
    for (int i=-2;i<=2;i++) if (inside(p,px(g)+i,py(g)+4)) return 1;
    return 0;
}

// A turn changes both faces at once. Reserve the entire new footprint,
// then find a connected outlet for each displaced drop before committing.
// Old cells start MOVING. Only genuinely vacated cells become REAR.
static int turnHull(Game *g,const Bins *bins,Piece **hull,int n,int rider,int angle,int dx,int dy) {
    Piece next[PIECES];
    Motion m=hull[0]->motion;
    int cx=0,cy=0;
    for (int i=0;i<n;i++) {
        cx+=hull[i]->x;
        cy+=hull[i]->y;
    }
    cx=(cx+n/2)/n; cy=(cy+n/2)/n;
    int shiftX=0,shiftY=0;
    for (int i=0;i<n;i++) {
        Piece p=*hull[i];
        Motion *r=&p.motion;
        if (!m.pitch) { r->u=p.x-cx; r->v=p.y-cy; }
        Point a=rotateCell(r->u,r->v,m.pitch),b=rotateCell(r->u,r->v,angle);
        shiftX+=b.x-a.x; shiftY+=b.y-a.y;
        p.x+=b.x-a.x; p.y+=b.y-a.y;
        r->pitch=angle;
        if (!angle) r->u=r->v=0;
        next[i]=p;
    }
    dx-=(shiftX+(shiftX<0 ? -n/2 : n/2))/n;
    dy-=(shiftY+(shiftY<0 ? -n/2 : n/2))/n;
    int x=px(g),y=py(g);
    if (rider>=0) {
        x+=next[rider].x+dx-hull[rider]->x;
        y+=next[rider].y+dy-hull[rider]->y;
    }
    int deck=H;
    for (int i=0;i<n;i++) {
        next[i].x+=dx; next[i].y+=dy;
        if (next[i].x>=W || next[i].y>=H) return 0;
        // The end of a long deck can swing farther than a plank width
        // in one angular step. Check overlapping footprints along the
        // arc's chord before reserving any liquid or carrying the rider.
        int u=next[i].x-hull[i]->x,v=next[i].y-hull[i]->y;
        int steps=1+(abs(u)+abs(v)-1)/HALF;
        for (int t=1;t<=steps;t++) {
            Piece p=next[i];
            p.x=hull[i]->x+u*t/steps;
            p.y=hull[i]->y+v*t/steps;
            if (moored(g,bins,p)) return 0;
            for (int j=-HALF;j<=HALF;j++) for (int k=-HALF;k<=HALF;k++) {
                Point q=plankCell(p,k,j);
                if (q.x<2 || q.x>=W-2 || q.y<2 || q.y>=H-2) return 0;
                int cell=g->cell[q.y][q.x];
                if (cell!=MOVING && !openCell(cell)) return 0;
                if (rider<0 && suit(g,q.x,q.y)) return 0;
                if (rider>=0 && t==steps && abs(q.x-x)<=2 && q.y>=y-3 && q.y<deck) deck=q.y;
            }
        }
    }
    if (rider>=0) {
        if (abs(deck-y-4)>3) return 0;
        y=deck-4;
        // The deck correction can lift the rider into the proposed roof.
        // clear() sees only external obstacles while the old hull is MOVING.
        for (int i=0;i<n;i++) if (overlapsBox(next[i],x,y,2,3)) return 0;
        int u=x-px(g),v=y-py(g),steps=1+abs(u)+abs(v);
        for (int t=1;t<=steps;t++)
            if (!clear(g,px(g)+u*t/steps,py(g)+v*t/steps)) return 0;
    }
    for (int i=0;i<n;i++) for (int j=-HALF;j<=HALF;j++) for (int k=-HALF;k<=HALF;k++) {
        Point q=plankCell(*hull[i],k,j);
        g->cell[q.y][q.x]=REAR;
    }
    for (int i=0;i<n;i++) for (int j=-HALF;j<=HALF;j++) for (int k=-HALF;k<=HALF;k++) {
        Point q=plankCell(next[i],k,j);
        uint8_t *c=&g->cell[q.y][q.x];
        if (*c==REAR) *c=MOVING;
        else if (*c==AIR) *c=RESERVED;
    }
    static WetCell outlets[PIECES*GRID*GRID];
    Pressure pressure;
    pressure.first=pressure.last=0;
    pressure.budget=VISITS_PER_PLANK*n;
    int count=0,ok=1;
    for (int i=0;i<n && ok;i++) for (int j=-HALF;j<=HALF && ok;j++) for (int k=-HALF;k<=HALF;k++) {
        Point q=plankCell(next[i],k,j);
        int cell=g->cell[q.y][q.x]&~CHECKED;
        if (cell==MOVING || cell==RESERVED) continue;
        if (!wetOutlet(g,&pressure,q.x,q.y,0,NULL,1,0,&outlets[count])) { ok=0; break; }
        count++;
    }
    unmark(g,&pressure);
    for (int i=0;i<count;i++) {
        WetCell q=outlets[i];
        uint8_t *c=&g->cell[q.y][q.x];
        *c=ok ? *c-OUTLET : AIR;
        if (ok) wake(g,q.x,q.x,q.y,q.y);
    }
    for (int i=0;i<n;i++) {
        Piece p=*hull[i];
        for (int j=-HALF;j<=HALF;j++) for (int k=-HALF;k<=HALF;k++) {
            Point q=plankCell(ok ? p : next[i],k,j);
            uint8_t *c=&g->cell[q.y][q.x];
            if (*c==(ok ? REAR : RESERVED)) *c=AIR;
            if (!ok) {
                // A failed outlet may have consumed a vacated cell.
                // Restore every old marker before the translation retry.
                Point old=plankCell(p,k,j);
                g->cell[old.y][old.x]=MOVING;
            }
        }
        if (ok) {
            wake(g,p.x-TIMBER_RADIUS,p.x+TIMBER_RADIUS,p.y-TIMBER_RADIUS,p.y+TIMBER_RADIUS);
            *hull[i]=next[i];
        }
    }
    if (ok && rider>=0) {
        g->x+=SCALE*(x-px(g));
        g->y=y*SCALE;
        g->vy=0;
    }
    return ok;
}

enum { CURRENT_REACH=144 };

// In a deep pool the spill can draw through the water below the boat
// even when the drop supplying it is beyond the bow. Follow only a
// continuous row. Beyond one hull length require its supply layer too,
// since settle can take the drop from the far end of that layer.
static int drawAhead(const Game *g,int x,int y,int d,int edge,int width) {
    for (int i=firstFlow(g,y+2*GRID);i<g->motionCount;i++) {
        Flow f=g->flows[i];
        if (f.y<=y) break;
        if (f.dx*d<=0 || (f.x+f.dx-edge)*d<width) continue;
        if (!touchingFlow(g,f,x,y,CURRENT_REACH,2*GRID)) continue;
        int gap=(f.x-x)*d;
        if (gap<=width) return d;
        int k=0;
        while (k<gap && g->cell[f.y-1][x+k*d]==WATER) k++;
        if (k==gap) return d;
    }
    return 0;
}

static int floatWood(Game *g,const Bins *bins,Piece **hull,int n,int canRide) {
    HullSpan cols[W],rows[H];
    int left=W,right=0,top=H,bottom=0,rider=-1;
    Motion m=hull[0]->motion;
    int r=m.pitch ? TIMBER_RADIUS : HALF;
    for (int k=0;k<n;k++) {
        Piece p=*hull[k];
        if (p.x-r<left) left=p.x-r;
        if (p.x+r>right) right=p.x+r;
        if (p.y-r<top) top=p.y-r;
        if (p.y+r>bottom) bottom=p.y+r;
    }
    left=clamp(left,0,W-1); right=clamp(right,0,W-1);
    top=clamp(top,0,H-1); bottom=clamp(bottom,0,H-1);
    memset(cols+left,0,(right-left+1)*sizeof *cols);
    memset(rows+top,0,(bottom-top+1)*sizeof *rows);
    int wet=0,push=0;
    for (int k=0;k<n;k++) {
        Piece p=*hull[k];
        if (canRide && onPlank(g,p)) rider=k;
        if (m.pitch) {
            for (int j=-HALF;j<=HALF;j++) for (int i=-HALF;i<=HALF;i++) {
                Point q=plankCell(p,i,j);
                g->cell[q.y][q.x]=MOVING;
                HullSpan *c=&cols[q.x],*s=&rows[q.y];
                if (!c->lo || c->lo>q.y) c->lo=q.y;
                if (c->hi<q.y) c->hi=q.y;
                if (!s->lo || s->lo>q.x) s->lo=q.x;
                if (s->hi<q.x) s->hi=q.x;
            }
        } else {
            fill(g,p.x-HALF,p.y-HALF,GRID,GRID,MOVING);
            for (int i=-HALF;i<=HALF;i++) {
                widen(&cols[p.x+i],p.y);
                widen(&rows[p.y+i],p.x);
            }
        }
    }
    while (!cols[left].hi) left++;
    while (!cols[right].hi) right--;
    while (!rows[top].hi) top++;
    while (!rows[bottom].hi) bottom--;
    int width=right-left+1;
    // Each occupied column has just one exposed underside, even at
    // seams and under stacked planks. Integrate its lift and moment once.
    int moment=0,deep=0,unsupported=0;
    HullSpan contact={W,0};
    for (int x=left;x<=right;x++) {
        int y=cols[x].hi;
        if (!y) continue;
        int d=1;
        while (d<=GRID && g->cell[y+d][x]==AIR) d++;
        if (d>GRID) unsupported+=2*x-left-right;
        if (d!=1 || !liquid(g->cell[y+1][x])) continue;
        if (g->cell[y+1][x]==WATER) {
            if (contact.lo==W) contact.lo=x;
            contact.hi=x;
        }
        wet++;
        moment+=left+right-2*x;
        deep+=liquid(g->cell[cols[x].lo-1][x]);
    }
    int under=wet && (!m.pitch || deep*4>=width) &&
        immersed(g,cols,left,right,rows[bottom-GRID+1],bottom,n,m.pitch);
    if (!under && !(g->tick%3) && (wet || !m.fall)) {
        // A deep column lets static side pressure escape beneath the
        // keel. Sample local spills before trying distant draw.
        int depth=0;
        while (contact.hi && depth<MAX_HEAD && g->cell[bottom+depth+1][(left+right)/2]==WATER &&
               g->cell[bottom+depth+1][(left+right+1)/2]==WATER) depth++;
        int deepPool=depth==MAX_HEAD;
        if (deepPool) {
            // Let the hull coast briefly when the spill runs out.
            m.drift=clamp(m.drift,-GRID,GRID);
        } else for (int y=top;y<=bottom;y++) if (rows[y].hi)
            push+=(g->cell[y][rows[y].lo-1]==WATER && g->cell[y][rows[y].lo-2]==WATER)
                -(g->cell[y][rows[y].hi+1]==WATER && g->cell[y][rows[y].hi+2]==WATER);
        // Each candidate spill is checked at most once for this hull.
        int8_t through[MOTION_FLOWS];
        if (deepPool) {
            int first=firstFlow(g,bottom+4);
            memset(through+first,0,firstFlow(g,top)-first);
        }
        int driven=0;
        for (int k=0;k<n;k++) {
            Piece p=*hull[k];
            int y=cols[p.x].hi;
            if (abs(p.y-y)>r || g->cell[y+1][p.x]!=WATER) continue;
            int force=woodCurrent(g,p.x,y,deepPool,(HullSpan){left,right},top,contact,through);
            push+=force;
            driven|=force!=0;
        }
        if (deepPool && !driven)
            push=drawAhead(g,contact.lo,cols[contact.lo].hi,-1,left,width)
                +drawAhead(g,contact.hi,cols[contact.hi].hi,1,right,width);
    }
    if (push && push*m.drift<0) m.drift+=push>0 ? 9 : -9;
    else if (push) m.drift=push>0 ? 96 : -96;
    else m.drift-=clamp(m.drift,wet ? -1 : -6,wet ? 1 : 6);
    int dx=g->tick%3 ? 0 : (m.drift>0)-(m.drift<0);
    int sinking=wet*2<=width;
    if (m.fall>36 && wet*5>width) {
        // Convert free fall into downward momentum. The wet fraction
        // below determines how fast the water absorbs it.
        m.fall=-m.fall;
        int drops=clamp(2*width,18,88);
        for (int i=0;i<drops;i++) {
            int x=left+i*width/drops;
            Mote *s=spray(g,x,cols[x].hi,WATER);
            s->vx+=440*(2*x-left-right)/width;
            s->vy-=280+randomBits(g)%480;
            s->life+=32;
        }
    }
    int dy=under ? -1 : sinking ? 1 : 0;
    if (m.fall<0) {
        dy=1;
        m.fall=clamp(m.fall+1+3*wet/width,-96,0);
    }
    else if (under || !sinking) m.fall=0;
    if (m.fall<0 || under) dx=0;
    else if (dx) dy=0;
    int angle=m.pitch;
    if (under) m.spin=clamp(-m.pitch*12,-60,60);
    else if (wet && n>1) {
        int torque=(moment*64+unsupported*84)/(width*width);
        m.spin=clamp(m.spin*7/8+torque-m.pitch,-60,60);
    } else if (wet) m.spin=-m.pitch*2;
    else m.spin=m.spin*7/8;
    if (abs(m.spin)>=12 && !(g->tick%2)) {
        angle=clamp(angle+(m.spin>0 ? 1 : -1),-MAX_PITCH,MAX_PITCH);
        m.spin/=2;
    }
    int move=dx || dy;
    if (m.pitch || angle) {
        move=(move || angle!=m.pitch) && turnHull(g,bins,hull,n,rider,angle,dx,dy);
        if (!move && angle!=m.pitch && (dx || dy))
            move=turnHull(g,bins,hull,n,rider,m.pitch,dx,dy);
        for (int k=0;k<n;k++) footprint(g,*hull[k],BUILT,move);
    } else {
        move=move && (rider<0 || clear(g,px(g)+dx,py(g)+dy));
        // Check the entire move before vacating any trailing face.
        for (int k=0;move && k<n;k++) {
            Piece p=*hull[k];
            if (moored(g,bins,(Piece){.x=p.x+dx,.y=p.y+dy,.kind=WOOD})) { move=0; break; }
            for (int i=-HALF;i<=HALF;i++) {
                int x=p.x+dx*(HALF+1)+i*dy,y=p.y+dy*(HALF+1)+i*dx;
                if (g->cell[y][x]==MOVING) continue;
                HullSpan s=dx ? rows[y] : cols[x];
                if (suit(g,x-(rider>=0)*dx,y-(rider>=0)*dy) || !openCell(g->cell[y][x]) ||
                    ((dx ? x : y)>=s.lo && (dx ? x : y)<=s.hi && !displace(g,x,y,dx,dy,0))) {
                    move=0;
                    break;
                }
            }
        }
        if (move) move=exterior(g,dx ? rows : cols,dx ? top : left,dx ? bottom : right,dx,dy,n);
        if (move) for (int k=0;k<n;k++) {
            Piece p=*hull[k];
            for (int i=-HALF;i<=HALF;i++) {
                int x=p.x-dx*HALF+i*dy,y=p.y-dy*HALF+i*dx;
                if (g->cell[y][x]==MOVING && g->cell[y-dy][x-dx]!=MOVING) g->cell[y][x]=AIR;
            }
        }
        if (move) for (int k=0;k<n;k++) {
            Piece *p=hull[k];
            for (int i=-HALF;i<=HALF;i++) {
                int x=p->x+dx*(HALF+1)+i*dy,y=p->y+dy*(HALF+1)+i*dx;
                HullSpan s=dx ? rows[y] : cols[x];
                if ((dx ? x : y)>=s.lo && (dx ? x : y)<=s.hi) displace(g,x,y,dx,dy,1);
            }
            wake(g,p->x-HALF-1,p->x+HALF+1,p->y-HALF-1,p->y+HALF+1);
            p->x+=dx; p->y+=dy;
        }
        for (int k=0;k<n;k++) fill(g,hull[k]->x-HALF,hull[k]->y-HALF,GRID,GRID,BUILT);
        if (move && rider>=0) {
            g->x+=dx*SCALE;
            g->y+=dy*SCALE;
        }
    }
    if (m.fall>=0 && move && dy>0 && !wet) m.fall=clamp(m.fall+1,0,96);
    else if (dy && (!move || dy<0) && (m.fall>=0 || !wet)) m.fall=0;
    for (int i=0;i<n;i++) {
        Motion *q=&hull[i]->motion;
        q->drift=m.drift; q->fall=m.fall; q->spin=m.spin;
    }
    if (move && rider>=0) wake(g,px(g)-5,px(g)+5,py(g)-6,py(g)+6);
    return move && rider>=0;
}

static int boats(Game *g,int canRide) {
    int start=0;
    while (start<g->count && g->pieces[start].kind!=WOOD) start++;
    if (start==g->count) return 0;
    Bins bins={0};
    uint8_t seen[PIECES]={0};
    Piece *hull[PIECES];
    for (int i=0;i<g->count;i++) {
        Piece p=g->pieces[i];
        uint16_t *head=&bins.head[p.y/GRID][p.x/GRID];
        bins.link[i]=*head;
        *head=i+1;
    }
    int carried=0;
    for (int i=start;i<g->count;i++) {
        if (seen[i] || g->pieces[i].kind!=WOOD) continue;
        seen[i]=1;
        hull[0]=&g->pieces[i];
        int n=1;
        for (int k=0;k<n;k++) {
            Piece p=*hull[k];
            int r=p.motion.pitch ? 2 : 1;
            for (int y=p.y/GRID-r;y<=p.y/GRID+r;y++) for (int x=p.x/GRID-r;x<=p.x/GRID+r;x++) {
                if ((unsigned)x>=ACROSS || (unsigned)y>=DOWN_BINS) continue;
                for (int j=bins.head[y][x]-1;j>=0;j=bins.link[j]-1) {
                    Piece *q=&g->pieces[j];
                    if (seen[j] || q->kind!=WOOD || p.motion.pitch!=q->motion.pitch) continue;
                    int a=p.x-q->x,b=p.y-q->y;
                    if (p.motion.pitch) {
                        a=p.motion.u-q->motion.u; b=p.motion.v-q->motion.v;
                        Point t=plankCell(*q,a,b);
                        if (t.x!=p.x || t.y!=p.y) continue;
                    }
                    if ((abs(a)==GRID && abs(b)<GRID) || (abs(b)==GRID && abs(a)<GRID)) {
                        seen[j]=1;
                        hull[n++]=q;
                    }
                }
            }
        }
        carried|=floatWood(g,&bins,hull,n,canRide && !carried);
    }
    return carried;
}

static int hotEdge(const Game *g,Piece p) {
    if (p.motion.pitch) {
        for (int j=-HALF;j<=HALF;j++) for (int i=-HALF;i<=HALF;i++) {
            Point q=plankCell(p,i,j);
            for (int k=0;k<4;k++) {
                int m=g->cell[q.y+sides[k].y][q.x+sides[k].x];
                if (m==FLAME || m==HOT_OIL || m==LAVA) return 1;
            }
        }
        return 0;
    }
    for (int i=-HALF;i<=HALF;i++) for (int j=0;j<4;j++) {
        int x=p.x+(HALF+1)*sides[j].x+i*sides[j].y;
        int y=p.y+(HALF+1)*sides[j].y+i*sides[j].x;
        int m=g->cell[y][x];
        if (m==FLAME || m==HOT_OIL || m==LAVA) return 1;
    }
    return 0;
}

// A wide mouth fits a three-cell spring. Only fan out after the center
// discharged this tick, so a plugged or flooded port still stops flow.
static int splitterOutlet(const uint8_t *out,int port,const int used[2]) {
    if (out[port]==AIR) return port;
    if (abs(port)==HALF || !used[port>0]) return 0;
    int d=port>0 ? 1 : -1;
    if (out[port-d]==AIR) return port-d;
    return out[port+d]==AIR ? port+d : 0;
}

// Blocked drops stay on the grid for overflow and reactions. Stored
// drops rejoin the simulation only when poured or dismantled.
static void routeLiquid(Game *g,int k) {
    Piece *p=&g->pieces[k];
    Cue *cue=&g->fx.cue[k];
    int x=p->x,y=p->y,w=halfWidth(*p),changed=0;
    int used[2]={0};
    uint8_t *in=g->cell[y-2]+x,*out=g->cell[y+2]+x;
    uint8_t *drops=g->contents[k].cell;
    if (p->kind==BUCKET && p->turn) {
        int poured=0;
        for (int i=-HALF;i<=HALF && p->state;i++) if (out[i]==AIR) {
            out[i]=drops[poured++];
            // Sample the outermost real discharge on each side.
            if (!changed) cue->leftMaterial=cue->centerMaterial=cue->rightMaterial=AIR;
            if (i<0 && !cue->leftMaterial) cue->leftMaterial=out[i];
            if (!i) cue->centerMaterial=out[i];
            if (i>0) cue->rightMaterial=out[i];
            p->state--;
            cue->motion=POUR_TICKS;
            changed=1;
        }
        if (poured) memmove(drops,drops+poured,p->state);
        if (!p->state) p->turn=0;
    } else for (int i=-w;i<=w;i++) {
        int m=in[i];
        if (!liquid(m)) continue;
        if (p->kind==BUCKET) {
            drops[p->state++]=m;
            cue->right=10;
            if (p->state==CAPACITY) p->turn=1;
        } else {
            int outlet=wideTray(*p) ? GRID : HALF;
            int port=p->state==TO_RIGHT || (p->state==BOTH && p->turn) ? outlet : -outlet;
            int side=splitterOutlet(out,port,used);
            if (!side && p->state==BOTH) side=splitterOutlet(out,-port,used);
            if (!side) break;
            out[side]=m;
            used[side>0]=1;
            if (side<0) { cue->motion=8; cue->leftMaterial=m; }
            else { cue->right=8; cue->rightMaterial=m; }
            follow(&g->fx.glint,x+i,y-2,x+side,y+2);
            if (p->state==BOTH) p->turn=side<0;
        }
        in[i]=AIR;
        changed=1;
        if (p->turn && p->kind==BUCKET) break;
    }
    if (changed) wake(g,x-w,x+w,y-2,y+2);
}

static void devices(Game *g) {
    for (int i=g->count-1;i>=0;i--) {
        Piece *p=&g->pieces[i];
        int x=p->x,y=p->y;
        Cue *cue=&g->fx.cue[i];
        if (cue->motion) cue->motion--;
        if (cue->right) cue->right--;
        if (tray(p->kind)) {
            routeLiquid(g,i);
            continue;
        }
        if (p->state && interactive(p->kind)) continue;
        switch (p->kind) {
        case SOURCE: case LAVA_SOURCE:
            // Line up with the innermost paddle of a centered wheel.
            g->sprayDelta+=emit(g,p->kind==SOURCE ? WATER : LAVA,x+HALF,y);
            break;
        case DRAIN:
            for (int a=x-HALF;a<=x+HALF;a++) for (int b=y-HALF;b<=y+HALF;b++)
                if (liquid(g->cell[b][a])) {
                    int m=g->cell[b][a];
                    g->cell[b][a]=AIR;
                    g->sprayDelta+=(m==LAVA)-(m==WATER);
                    wake(g,a,a,b,b);
                }
            break;
        case WOOD: case BOMB:
            if (!p->state && hotEdge(g,*p)) p->state=p->kind==WOOD ? BURN : FUSE;
            if (p->state && !--p->state) {
                int bomb=p->kind==BOMB;
                dismantle(g,i);
                g->cell[y][x]=bomb ? PRIMED : FLAME;
            }
            break;
        }
    }
}

// A stream can push the slab only through water touching its underside.
static int drift(const Game *g,Site **slab,int n) {
    for (int i=0;i<g->motionCount;i++) {
        Flow f=g->flows[i];
        if (!f.dx) continue;
        for (int k=0;k<n;k++) {
            if (touchingFlow(g,f,slab[k]->x,slab[k]->y,0,4)) return f.dx>0 ? 1 : -1;
        }
    }
    return 0;
}

// Only sprayed ice and the thin starter shelf can break free. The cells
// themselves stay in the grid, so Fire, mining and saves see the same mass.
static int floes(Game *g,int carried) {
    if (g->tick%3) return carried;
    uint8_t seen[FROST]={0};
    for (int i=0;i<FROST;i++) {
        Site *start=&g->frost[i];
        if (!start->x || seen[i] || g->cell[start->y][start->x]!=ICE) continue;
        Site *slab[FROST];
        slab[0]=start;
        seen[i]=1;
        int n=1,left=start->x,right=left,top=start->y,bottom=top;
        int held=0,rider=0,wet=0,under=0,age=start->age;
        for (int k=0;k<n;k++) {
            if (slab[k]->age==1) age=1;
            int x=slab[k]->x,y=slab[k]->y;
            if (x<left) left=x;
            if (x>right) right=x;
            if (y<top) top=y;
            if (y>bottom) bottom=y;
            if (!carried && y==py(g)+4 && abs(x-px(g))<=2 && g->vy>=0) rider=1;
            wet+=g->cell[y+1][x]==WATER;
            under+=g->cell[y-1][x]==WATER;
            for (int d=0;d<4;d++) {
                int a=x+sides[d].x,b=y+sides[d].y,m=g->cell[b][a];
                if (m!=ICE) {
                    if (d && !openCell(m)) held=1;
                    continue;
                }
                int j=0;
                while (j<FROST && (g->frost[j].x!=a || g->frost[j].y!=b)) j++;
                if (j==FROST) held=1;
                else if (!seen[j]) {
                    seen[j]=1;
                    slab[n++]=&g->frost[j];
                }
            }
        }
        int width=right-left+1;
        if (held && !age) continue;
        age=width<5 || bottom-top+1>=width ? 0 : clamp(age+3,1,CRACK_TICKS);
        for (int k=0;k<n;k++) slab[k]->age=age;
        if (age<CRACK_TICKS || held) continue;

        int dy=under*2>width ? -1 : !wet ? 1 : 0;
        int dx=dy ? 0 : drift(g,slab,n);
        if (!dx && !dy) continue;
        if (dy>0) rider=0; // Gravity takes over when the deck drops away.
        // A previous slab may have just moved alongside this one. Only
        // this component can pass through itself or displace a drop.
        for (int k=0;k<n;k++) g->cell[slab[k]->y][slab[k]->x]=MOVING;
        // The rider and this slab vacate their old positions together.
        if (rider && !clear(g,px(g)+dx,py(g)+dy)) held=1;
        for (int k=0;k<n;k++) {
            int a=slab[k]->x+dx,b=slab[k]->y+dy,m=g->cell[b][a];
            if (m!=MOVING && m>WATER) held=1;
            if (suit(g,a-rider*dx,b-rider*dy)) held=1;
        }
        if (held) {
            for (int k=0;k<n;k++) g->cell[slab[k]->y][slab[k]->x]=ICE;
            continue;
        }
        // A drop on the leading edge goes to the vacated trailing edge.
        int displaced[FROST];
        for (int k=0;k<n;k++) {
            int a=slab[k]->x,b=slab[k]->y;
            if (g->cell[b-dy][a-dx]==MOVING) displaced[k]=ICE;
            else {
                do { a+=dx; b+=dy; } while (g->cell[b][a]==MOVING);
                displaced[k]=g->cell[b][a];
            }
        }
        for (int k=0;k<n;k++) {
            Site *s=slab[k];
            g->cell[s->y][s->x]=displaced[k];
            s->x+=dx; s->y+=dy;
        }
        for (int k=0;k<n;k++) g->cell[slab[k]->y][slab[k]->x]=ICE;
        if (rider) {
            carried=1;
            wake(g,px(g)-2,px(g)+2,py(g)-3,py(g)+3);
            g->x+=dx*SCALE;
            g->y+=dy*SCALE;
        }
        wake(g,left-1,right+1,top-1,bottom+1);
    }
    return carried;
}

// One-way decks only support feet. Dive through with Down, and never
// push a rider into a ceiling or block a swim from underneath.
static int ride(Game *g,int canRide,int carried,int lifted) {
    int standing=0;
    for (int i=0;i<LOGS;i++) {
        Point *p=&g->logs[i];
        if (!p->x) continue;
        int oldX=p->x;
        for (int k=0;k<g->jetCount;k++) {
            const Jet *j=&g->jets[k];
            int d=j->dx>0 ? 1 : -1;
            int distance=(p->x-j->x)*d;
            if (distance<=0 || distance>abs(j->dx)+HALF_LOG) continue;
            int near=clamp(distance-HALF_LOG,1,abs(j->dx)),far=clamp(distance+HALF_LOG,1,abs(j->dx));
            // The arc spans both heights in each column. Only open
            // water or air can transmit the push up to the deck.
            int touches=0;
            for (int u=near;u<=far && !touches;u++) {
                int top=j->y+j->drop[u-1];
                if (top>p->y+3) break;
                if (j->y+j->drop[u]<p->y) continue;
                int y=p->y;
                while (y<top && openCell(g->cell[y][j->x+d*u])) y++;
                touches=y>=top;
            }
            if (!touches) continue;
            // Short jets give a gentler push. Test the deck's leading cell
            // before each single-cell move, then resolve buoyancy as usual.
            if (abs(j->dx)<16 && (g->tick&1)) continue;
            if (openCell(g->cell[p->y][p->x+d*(HALF_LOG+1)])) p->x+=d;
            break;
        }
        Point push=current(g,p->x,p->y,HALF_LOG);
        push.x=clamp(push.x,-1,1);
        if (p->x==oldX && push.x && !(g->tick%3) && light(g->cell[p->y][p->x+push.x*(HALF_LOG+1)]))
            p->x+=push.x;
        int wet=0,above=0,floor=0,roof=0;
        for (int x=p->x-HALF_LOG;x<=p->x+HALF_LOG;x++) {
            wet+=g->cell[p->y][x]==WATER;
            above+=g->cell[p->y-1][x]==WATER;
            floor|=!light(g->cell[p->y+1][x]);
            roof|=!light(g->cell[p->y-1][x]);
        }
        int dy=push.y && !floor ? 1 : above>HALF_LOG && !roof ? -1 : wet<=HALF_LOG && !floor ? 1 : 0;
        // A rising deck can cross the feet before gravity advances the suit.
        int gap=p->y-(py(g)+4);
        p->y+=dy;
        if (!canRide || standing || (lifted && gap+dy<0)) continue;
        int dx=p->x-oldX;
        if (!carried && dx && !gap && !g->vx && abs(px(g)-oldX)<=HALF_LOG+1 &&
            clear(g,px(g)+dx,py(g)) && clear(g,px(g)+dx,p->y-4))
            g->x+=dx*SCALE;
        if (abs(px(g)-p->x)>HALF_LOG+1) continue;
        if ((gap==0 || (gap>0 && gap+dy<=0)) && clear(g,px(g),p->y-4)) {
            g->y=(p->y-4)*SCALE;
            g->vy=0;
            standing=1;
        }
    }
    return standing;
}

// Dig through settled gold by exchanging it with the strip the suit vacates.
// Check the whole leading edge before moving any grains. One axis, one cell.
static int enter(Game *g,int x,int y,int digging) {
    if (clear(g,x,y)) return 1;
    if (!digging) return 0;
    int dx=x-px(g),dy=y-py(g);
    int a=x+2*dx,b=y+3*dy,r=dx ? 3 : 2;
    for (int i=-r;i<=r;i++) {
        int m=g->cell[b+i*dx][a+i*dy];
        if (m!=ORE && !openCell(m)) return 0;
    }
    for (int i=-r;i<=r;i++) {
        int u=a+i*dy,v=b+i*dx;
        if (g->cell[v][u]!=ORE) continue;
        g->cell[v][u]=g->cell[v-7*dy][u-5*dx];
        g->cell[v-7*dy][u-5*dx]=ORE;
    }
    wake(g,x-2,x+2,y-3,y+3);
    return 1;
}

// Check again after walking. A stationary deck also supports wet boots.
static int standingOnWood(const Game *g) {
    int x=px(g),y=py(g)+4;
    int contact=0;
    for (int i=-2;i<=2;i++) contact|=g->cell[y][x+i]==BUILT;
    if (!contact) return 0;
    for (int i=0;i<g->count;i++) if (onPlank(g,g->pieces[i])) return 1;
    return 0;
}

static void move(Game *g,int horizontal,int vertical,int boost,int digging) {
    int before=py(g);
    int carried=boats(g,!boost && g->vy>=0);
    carried=floes(g,carried);
    int x=px(g),y=py(g),m=g->cell[y][x],wet=liquid(m);
    Point push=current(g,x,y,2);
    int max=wet ? 116 : 155;
    g->vx=horizontal ? clamp(g->vx+horizontal*43,-max,max) : g->vx/2;

    if (!horizontal && !standingOnWood(g) && (abs(push.x)==2 || wet || g->cell[y+1][x]==WATER)) g->vx=clamp(g->vx+push.x*42,-max,max);

    // Every component advances less than one cell per tick. Step up small
    // crater lips only if the entire upward and sideways path is clear.
    int nx=(g->x+g->vx)/SCALE;
    if (!clear(g,nx,py(g)) && !clear(g,x,py(g)+1)) {
        for (int h=1;h<=2 && clear(g,x,py(g)-h);h++) {
            if (clear(g,nx,py(g)-h)) { g->y-=h*SCALE; break; }
        }
    }
    if (enter(g,nx,py(g),digging)) g->x+=g->vx;
    else g->vx=0;

    // Gravity can reverse an ascent on the very tick a deck reaches the feet.
    if (!wet) g->vy=clamp(g->vy+18,-207,246);
    int standing=ride(g,!boost && vertical<=0 && g->vy>=0,carried,y<before);
    if (boost) {
        g->vy=-250;
        spray(g,x,y+3,wet ? m : AIR)->vy=196;
    } else if (steamAt(g,px(g),py(g),3)) {
        g->vy=-224;
        standing=0;
    } else if (push.y && !vertical) {
        g->vy=clamp(g->vy+36,-132,200);
    } else if (wet && !standing && (vertical || g->vy<0 || !standingOnWood(g))) {
        g->vy=clamp(g->vy+(vertical ? vertical*28 : -12),-132,148);
    }
    if (enter(g,px(g),(g->y+g->vy)/SCALE,digging)) g->y+=g->vy;
    else g->vy=0;
    // Sand resting against the suit may now be free to fall.
    if (px(g)!=x || py(g)!=y) wake(g,x-2,x+2,y-3,y+3);
    g->grounded=standing || !clear(g,px(g),py(g)+1);
    g->wet=liquid(g->cell[py(g)][px(g)]);
    if (wet!=g->wet) for (int i=0;i<10;i++) spray(g,x,y,wet ? m : g->cell[py(g)][px(g)]);
}

enum { HOME_RADIUS=18 };

int atHome(const Game *g) {
    int x=px(g)-g->home.x,y=py(g)-g->home.y;
    if (x*x+y*y<=HOME_RADIUS*HOME_RADIUS) return 1;
    x=px(g)-g->landing.x; y=py(g)-g->landing.y;
    return g->landing.x && x*x+y*y<=HOME_RADIUS*HOME_RADIUS;
}

static void uncover(Game *g,int x,int y) {
    for (int r=4;r<W;r++) for (int t=-r;t<r;t++) for (int k=0;k<4;k++) {
        int a=g->home.x+r*sides[k].x-t*sides[k].y;
        int b=g->home.y+r*sides[k].y+t*sides[k].x;
        if (a<2 || a>=W-2 || b<2 || b>=H-2) continue;
        int m=g->cell[b][a];
        if (!openCell(m) && m!=ROCK) continue;
        g->cell[y][x]=m==ROCK ? AIR : m;
        g->cell[b][a]=ORE;
        wake(g,a,a,b,b);
        return;
    }
}

// An open shaft can leave the home point clear but unsupported. Search
// the home area for a ledge. If buried, keep looking for a clear suit.
static Point homeLanding(const Game *g,Point first) {
    int limit=first.x ? HOME_RADIUS+1 : W;
    for (int r=1;r<limit;r++) for (int t=-r;t<r;t++) for (int k=0;k<4;k++) {
        int x=g->home.x+r*sides[k].x-t*sides[k].y;
        int y=g->home.y+r*sides[k].y+t*sides[k].x;
        if (!clear(g,x,y)) continue;
        int floor=g->cell[y+4][x];
        if (!liquid(g->cell[y][x]) && (floor==ROCK || floor==METAL || floor==EARTH ||
            floor==BUILT || floor==RIM)) return (Point){x,y};
        if (!first.x) { first=(Point){x,y}; limit=r+HOME_RADIUS+1; }
    }
    // A broad cut can remove every nearby ledge. Follow the open shaft
    // to the first floor so the return point stays with the diver.
    while (first.x && clear(g,first.x,first.y+1)) first.y++;
    return first;
}

// A blocked dive is a failed return, even if a safe home exists elsewhere.
static int land(Game *g,Point p,int recall) {
    int home=p.x==g->home.x && p.y==g->home.y;
    if (home) g->landing=(Point){0};
    int found=0,radius=home ? 7 : 22;
    for (int r=0;r<=radius && !found;r++) {
        for (int j=-r;j<=r && !found;j++) for (int i=-r;i<=r;i++) {
            int x=p.x+i,y=p.y+j;
            if ((abs(i)!=r && abs(j)!=r) || !clear(g,x,y)) continue;
            p=(Point){x,y}; found=1;
            break;
        }
    }
    if (!found) {
        if (!home && clear(g,px(g),py(g))) return 0;
        p=g->home;
        // Preserve gold and ice recovery, but never excavate a build.
        int recoverable=1;
        for (int j=p.y-3;j<=p.y+3;j++) for (int i=p.x-2;i<=p.x+2;i++) {
            int m=g->cell[j][i];
            if (m!=ORE && m!=ICE && !openCell(m)) recoverable=0;
        }
        if (recoverable) {
            for (int j=p.y-3;j<=p.y+3;j++) for (int i=p.x-2;i<=p.x+2;i++) {
                if (g->cell[j][i]==ORE) uncover(g,i,j);
                if (g->cell[j][i]==ICE) meltCell(g,i,j);
            }
            wake(g,p.x-2,p.x+2,p.y-3,p.y+3);
        }
    }
    if (!found && !clear(g,p.x,p.y)) {
        p=homeLanding(g,(Point){0});
        if (!p.x) return 0;
        g->landing=p;
        found=home;
    } else if (recall && found && clear(g,p.x,p.y+1)) {
        p=homeLanding(g,p);
        g->landing=p;
    }
    wake(g,px(g)-2,px(g)+2,py(g)-3,py(g)+3);
    g->follow=(Point){0};
    g->x=p.x*SCALE; g->y=p.y*SCALE;
    g->vx=g->vy=g->cooldown=g->shooting=g->shotCount=0;
    g->wet=liquid(g->cell[p.y][p.x]);
    g->grounded=!clear(g,p.x,p.y+1);
    return found;
}

// Checkpoints and dive returns preserve a clear midair position.
int relocate(Game *g,Point p) {
    return land(g,p,0);
}

const int loadout[MATERIALS]={FLAME,LAVA,WATER,ROCK,OIL,SAND,ICE,GAS};
const int compass[MATERIALS]={UP,UP|RIGHT,RIGHT,DOWN|RIGHT,DOWN,DOWN|LEFT,LEFT,UP|LEFT};

void selectMaterial(Game *g,int direction) {
    for (int i=0;i<MATERIALS;i++) if (direction==compass[i]) {
        g->material=loadout[i];
        g->flash=24;
    }
}

void cycleMaterial(Game *g) {
    for (int i=0;i<MATERIALS;i++) if (g->material==loadout[i]) {
        selectMaterial(g,compass[(i+1)%MATERIALS]);
        return;
    }
}

// Build only in empty space or water. Leave room for the diver, recall,
// floating decks and every inlet and outlet.
static int harden(Game *g,int x,int y,int material) {
    int m=g->cell[y][x];
    if (m!=WATER && m!=AIR) return 0;
    if ((abs(x-px(g))<=3 && abs(y-py(g))<=4) ||
        (abs(x-g->home.x)<=3 && abs(y-g->home.y)<=4)) return 0;
    for (int i=0;i<LOGS;i++) {
        Point p=g->logs[i];
        if (p.x && abs(x-p.x)<=HALF_LOG && abs(y-p.y)<=1) return 0;
    }
    for (int i=0;i<RIVERS;i++) {
        const River *r=&g->rivers[i];
        if (x==r->source.x && y==r->source.y) return 0;
        if (r->drain.x && abs(x-r->drain.x)<=8 && abs(y-r->drain.y)<=8) return 0;
    }
    for (int i=0;i<SPRINGS;i++)
        if (x==g->springs[i].x && y==g->springs[i].y) return 0;
    if (m==WATER && material==ROCK) g->sprayDelta--;
    g->cell[y][x]=material==ROCK ? EARTH : material;
    if (material==ICE) frostCell(g,x,y);
    wake(g,x,x,y,y);
    return 1;
}

static int anchor(int m) {
    return soil(m) || m==METAL || m==ICE || m==CRACK || m==RIM;
}

// A downward grain slides past the lip of a hole. In a bounded
// cavity pack the supported layer out to both banks before raising it.
// Open ground still builds a narrow dam or a projecting ledge.
static void impact(Game *g,int x,int y,int down) {
    if (down) {
        int base=y,limit=clamp(py(g)+RANGE,2,H-3);
        while (base<limit && g->cell[base+1][x]<SAND) base++;
        // Without a reachable floor, keep the original wall contact.
        if (anchor(g->cell[base+1][x])) y=base;
        int a=x,b=x;
        while (x-a<RANGE && g->cell[y][a-1]<SAND) a--;
        while (b-x<RANGE && g->cell[y][b+1]<SAND) b++;
        if (anchor(g->cell[y+1][x]) && b-a<24 && anchor(g->cell[y][a-1]) && anchor(g->cell[y][b+1])) {
            // Fill lower steps before sealing this row over them.
            int bottom=y,deeper=0;
            while (bottom<limit && anchor(g->cell[bottom+1][a-1]) &&
                   anchor(g->cell[bottom+1][b+1])) bottom++;
            for (int i=a;i<=b;i++) {
                int j=y;
                while (j<bottom && g->cell[j+1][i]<SAND) j++;
                if (j>y && anchor(g->cell[j+1][i]) && harden(g,i,j,ROCK)) deeper=1;
            }
            if (deeper) return;
            if (!harden(g,x,y,ROCK)) { g->obstructed=1; return; }
            for (int d=-1;d<=1;d+=2)
                for (int i=x+d;i>=a && i<=b && anchor(g->cell[y+1][i]);i+=d)
                    if (!harden(g,i,y,ROCK)) break;
            return;
        }
    }
    for (int i=0;i<4;i++) {
        if (!anchor(g->cell[y+sides[i].y][x+sides[i].x])) continue;
        if (!harden(g,x,y,ROCK)) { g->obstructed=1; return; }
        for (int j=0;j<4;j++) harden(g,x+sides[j].x,y+sides[j].y,ROCK);
        return;
    }
}

// Take the leading drop back from its landing before freezing it.
static int freeze(Game *g,int x,int y) {
    if (g->cell[y][x]==WATER) {
        if (!harden(g,x,y,ICE)) return 0;
        for (int i=0;i<4;i++) for (int k=1;k<=2;k++) {
            int a=x+k*sides[i].x,b=y+k*sides[i].y;
            if (g->cell[b][a]!=WATER || !harden(g,a,b,ICE)) break;
        }
        return 1;
    }
    if (g->cell[y][x]!=AIR) return 0;
    for (int i=0;i<g->jetCount;i++) {
        Jet *jet=&g->jets[i];
        int k=(x-jet->x)*(jet->dx>0 ? 1 : -1),n=abs(jet->dx);
        if (k<1 || k>n || y<jet->y+jet->drop[k-1] || y>jet->y+jet->drop[k]) continue;
        int a=jet->x+jet->dx,b=jet->y+jet->drop[n];
        if (g->cell[b][a]!=WATER || !harden(g,x,y,ICE)) continue;
        g->cell[b][a]=AIR;
        wake(g,a,a,b,b);
        jet->dx=x-jet->x;
        jet->drop[k]=y-jet->y;
        return 1;
    }
    return 0;
}

// Lane is the signed spread at full range. Step sideways only when
// the integer offset changes, so each step still checks for obstacles.
static int spread(int age,int lane) {
    // The outer bands separate at the original seventh step, even on a tap.
    int offset=(age-4)*abs(lane)/(RANGE-4);
    return age>=7 && abs(lane)>=3 && !offset ? 1 : offset;
}

typedef struct { int x,y,material; } Contact;

static int fly(Game *g,Shot *p,Contact *hit) {
    int x=p->x,y=p->y,m=p->material,here=g->cell[y][x];
    if (!openCell(here)) return 0;
    if (m==FLAME && here==WATER) {
        *hit=(Contact){x,y,WATER};
        return 0;
    }
    int u=p->dx,v=p->dy;
    p->age++;
    if (p->age>4 && spread(p->age,p->lane)!=spread(p->age-1,p->lane)) {
        int side=p->lane<0 ? -1 : 1;
        if (!v) v=side;
        else if (!u) u=side;
        else if (side<0) u=0;
        else v=0;
    }
    int exposed=1;
    if (m==FLAME && u && v) {
        // A diagonal needs one dry opening. Otherwise hit the near face.
        int a=g->cell[y][x+u],b=g->cell[y+v][x];
        if (a!=AIR && a!=FLAME && b!=AIR && b!=FLAME) {
            // Split simultaneous hits between two exposed ice faces.
            if (a==ICE && (b!=ICE || p->lane<=0)) v=0;
            else if (b==ICE) u=0;
            else if (a==WATER) v=0;
            else if (b==WATER) u=0;
            else exposed=0; // Land normally without thawing the hidden tip.
        }
    }
    Point to={x+u,y+v};
    int next=g->cell[to.y][to.x];
    int clearPath=openStep(g,(Point){x,y},to);
    int corner=!clearPath && u && v && openCell(g->cell[y][to.x]) && openCell(g->cell[to.y][x]);
    // Let upward shots pass through falling oil. Other shots feed the slick.
    int pile=m==GAS || (m==OIL && p->dy>=0);
    if (m==FLAME && exposed && clearPath && next==AIR && p->age>4 && igniteVine(g,to.x,to.y)) return 0;
    if (m==ROCK) {
        if (!clearPath) {
            // On a convex corner, meet the exposed face instead of
            // leaving a grain attached only by its tip.
            if (corner) x=to.x;
            impact(g,x,y,p->dy>0);
            return 0;
        }
        if (next!=AIR && next!=WATER) return 0;
    } else if (m==ICE) {
        if (!clearPath) return 0;
        if (freeze(g,to.x,to.y)) return 0;
        if (next!=AIR && next!=WATER) return 0;
    } else if (m==FLAME && exposed && (next==ICE || (next==WATER && clearPath))) {
        *hit=(Contact){to.x,to.y,next};
        return 0;
    } else if (m==FLAME && clearPath && (next==OIL || next==GAS)) {
        // A diagonal hit must light the fuel itself. The previous cell
        // only touches its corner, outside the normal heat check.
        if (p->age>4 && !suit(g,to.x,to.y)) {
            g->cell[to.y][to.x]=next==OIL ? HOT_OIL : PRIMED;
            wake(g,to.x,to.x,to.y,to.y);
        }
        return 0;
    } else if (!clearPath || (next!=AIR && (next!=m || pile)) || p->age==RANGE) {
        // As with Earth, land on an exposed face of a diagonal corner.
        // When a cardinal fan first splits, leave the forward cell for the center lane.
        if (corner) {
            int freeX=g->cell[y][to.x]==AIR,freeY=g->cell[to.y][x]==AIR;
            int firstSplit=(!p->dx || !p->dy) && !spread(p->age-1,p->lane);
            int preferY=firstSplit ? !p->dy : p->lane<0;
            if (freeY && (preferY || !freeX)) y=to.y;
            else if (freeX) x=to.x;
        } else if (p->age==RANGE && clearPath && next==AIR) { x=to.x; y=to.y; }
        if (p->age>4 && g->cell[y][x]==AIR && !suit(g,x,y)) {
            // A corner can land off the shot's path. Light that leaf before burnout.
            if (m==FLAME) igniteVine(g,x,y);
            g->cell[y][x]=m;
            if (m==WATER) {
                g->sprayDelta++;
                int b=y;
                while (b<y+GROWTH && g->cell[b+1][x]==AIR) b++;
                g->watered=(Point){x,b};
                g->growthTicks=GROWTH_TICKS;
            }
            if (m==LAVA || m==SAND) g->sprayDelta--;
            wake(g,x,x,y,y);
        }
        return 0;
    }
    p->x=to.x; p->y=to.y;
    return p->age<RANGE;
}

static void shoot(Game *g,int button) {
    // Each group sweeps the same five lanes. Vary their order on horizontal
    // shots so falling drops don't keep blocking the same rows on a wall.
    static const int offsets[]={0,2,-1,1,-2, 2,-1,1,-2,0, -2,2,0,-1,1};
    int period=g->dy ? 5 : 15;
    g->fan=button && g->shooting ? (g->fan+1)%period : 0;
    g->shooting=button ? (g->tapMaterial ? g->tapMaterial : g->material) : 0;
    g->obstructed=0;
    if (button) for (int lane=-1;lane<=1 && g->shotCount<SHOTS;lane++)
        g->shots[g->shotCount++]=(Shot){px(g),py(g),g->dx,g->dy,5*lane+offsets[g->fan],0,g->shooting};
    // Resolve wet hits together. Overlapping lanes must stop at the same
    // surface without punching through a drop or boiling fresh meltwater.
    Contact hits[SHOTS];
    int n=0,count=0;
    for (int i=0;i<g->shotCount;i++) {
        Shot p=g->shots[i];
        Contact hit={0};
        if (fly(g,&p,&hit) && fly(g,&p,&hit)) g->shots[n++]=p;
        else if (hit.material) hits[count++]=hit;
        else if (p.age<=4) g->obstructed=1;
    }
    for (int i=0;i<count;i++) {
        int x=hits[i].x,y=hits[i].y;
        if (g->cell[y][x]!=hits[i].material) continue;
        if (hits[i].material==WATER) {
            evaporate(g,x,y);
            continue;
        }
        thaw(g,x,y);
        // Fan the splash past the boots, even when firing straight down.
        for (int j=-3;j<=3;j++) {
            Mote *drop=spray(g,x,y,WATER);
            drop->vx=j*100;
            drop->vy=-280+abs(j)*24;
            drop->life=28;
        }
    }
    g->shotCount=n;
}

static void menu(Game *g,int held,int pressed) {
    int dirs=(held|pressed)&15;
    if (g->mode==NEW_WORLD || g->mode==FAILED || g->mode==DISCARD) {
        if (pressed&(START|JET) || ((pressed&FIRE) && !g->choice && g->mode!=FAILED)) {
            g->choice=g->mode==NEW_WORLD ? 0 : g->exitChoice;
            g->mode=g->mode==NEW_WORLD ? PAUSED : g->exitFrom;
        } else if (g->neutral && dirs) {
            g->neutral=0;
            if (dirs&(LEFT|RIGHT)) g->choice=!!(dirs&RIGHT);
        } else if (pressed&FIRE) {
            if (g->mode==NEW_WORLD) newWorld(g);
            else if (g->mode==FAILED && g->choice) {
                g->mode=DISCARD; g->choice=g->neutral=0;
            } else g->mode=EXIT;
        }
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
                if (!relocate(g,g->trip)) g->returnBlocked=125;
                else g->landing=(Point){0};
                g->trip=(Point){0};
            } else {
                if (!here && (!g->trip.x || py(g)>=g->trip.y)) g->trip=(Point){px(g),py(g)};
                land(g,g->home,1);
            }
            g->saveNow=CHECKPOINT;
            g->mode=PLAY;
        } else {
            g->mode=NEW_WORLD; g->choice=g->neutral=0;
        }
    }
    if (g->mode==PLAY) { g->blocked=held; g->shooting=0; }
}

void step(Game *g,int held,int pressed) {
    int keys=held|pressed;
    if (!(keys&15)) g->neutral=1;
    if (g->mode!=PLAY && g->mode!=BUILD) {
        menu(g,held,pressed);
        return;
    }
    if (pressed&START) {
        g->wheel=0;
        g->mode=PAUSED; g->choice=g->neutral=0;
        g->saveNow=CHECKPOINT;
        return;
    }
#ifdef __EMSCRIPTEN__
    // Treat F and the pickaxe as one held action until both are released.
    // Blocking a switch hit must leave F's boost and aim available.
    if (g->mode==PLAY && (keys&CLIMB) && !(g->blocked&CLIMB)) {
        keys|=FIRE;
        if (held&CLIMB) held|=FIRE;
        pressed&=~FIRE;
    }
#endif
    g->blocked&=held&~pressed;
    keys&=~g->blocked;
    if (pressed&BUILD_KEY) {
        g->blocked=held;
        g->wheel=g->shooting=g->repeat=g->travelTicks=0;
        if (g->mode==BUILD) {
            g->mode=PLAY;
            g->saveNow=CHECKPOINT;
        } else {
            g->mode=BUILD;
            g->fx.snap=SNAP_TICKS;
            g->fx.stamp=0;
            // Anchor the grid to the starting shelf, even after travel.
            g->cursor.x=snap(px(g)+g->facing*GRID,g->home.x+17,W);
            g->cursor.y=snap(py(g),g->home.y-1,H);
            g->fx.preview=(Piece){.x=g->cursor.x,.y=g->cursor.y,.kind=g->tool};
        }
        return;
    }
    if (g->mode==BUILD) {
        Piece p=g->fx.preview;
        if (g->fx.stamp) g->fx.stamp--;
        if (g->fx.snap) g->fx.snap--;
        build(g,keys,pressed);
        Piece next={.x=g->cursor.x,.y=g->cursor.y,.kind=g->tool};
        if (next.x!=p.x || next.y!=p.y || next.kind!=p.kind) {
            g->fx.preview=next;
            g->fx.snap=SNAP_TICKS;
            if (g->fx.stamp!=SNAP_TICKS) g->fx.stamp=0;
        }
        return;
    }
    if (g->wheel && g->wheel<WHEEL) g->wheel++;
    if (g->wheel==WHEEL) {
        g->shooting=0;
        return;
    }
    g->tick++;
    Glint *a=&g->fx.glint;
    if (a->wait) a->wait--;
    if (a->life) { a->life--; a->still++; }
    if (g->fx.hot) g->fx.hot--;
    for (int i=0;i<CRUSTS;i++) {
        Site *s=&g->fx.crust[i];
        if (s->age) s->age=g->cell[s->y][s->x]==OBSIDIAN ? s->age-1 : 0;
    }
    for (int i=0;i<BLASTS;i++) if (g->blasts[i].life) g->blasts[i].life--;
    if (g->returnBlocked) g->returnBlocked--;
    for (int i=0;i<VENTS;i++) if (g->vents[i].life) g->vents[i].life--;
    for (int i=0;i<MOTES;i++) {
        Mote *p=&g->motes[i];
        if (!p->life) continue;
        p->life--; p->x+=p->vx; p->y+=p->vy;
        if (p->kind!=FLAME) p->vy+=p->kind==PUFF ? -10 : 17;
    }
    if (g->flash) g->flash--;
    int aim=keys&SHOOT ? held&keys : keys;
    int dx=!!(aim&RIGHT)-!!(aim&LEFT),dy=!!(aim&DOWN)-!!(aim&UP);
#ifdef __EMSCRIPTEN__
    // Climb uses the usual straight-up dig and boost, including collisions.
    if (keys&CLIMB) {
        keys|=JET;
        dx=0; dy=-1;
    }
#endif
    int horizontal=dx,vertical=dy;
#ifdef __EMSCRIPTEN__
    if (g->mouseAim && !(keys&(BRACE|CLIMB))) {
        dx=!!(g->mouseAim&RIGHT)-!!(g->mouseAim&LEFT);
        dy=!!(g->mouseAim&DOWN)-!!(g->mouseAim&UP);
    }
#endif
    if (dx) g->facing=dx;
    if (dx || dy || (keys&SHOOT)) {
        g->dx=dx || dy ? dx : g->facing;
        g->dy=dy;
    }
    if (g->cooldown) g->cooldown--;
    if ((keys&FIRE) && !g->cooldown) swing(g);
    devices(g);
    leak(g);
    settle(g);
    vines(g);
    if (g->growthTicks) g->growthTicks--;
    if (!g->follow.x) g->follow=(Point){g->x,g->y};
    move(g,keys&BRACE ? 0 : horizontal,keys&BRACE ? 0 : vertical,keys&JET,keys&FIRE);
    // Filter the discrete deck steps. Free movement already has
    // subcell precision. Ease out the last offset when leaving wood.
    if (g->grounded && standingOnWood(g)) {
        g->follow.x+=(g->x-g->follow.x)/5;
        g->follow.y+=(g->y-g->follow.y)/5;
    } else {
        g->follow.x=g->x+(g->follow.x-g->x)/2;
        g->follow.y=g->y+(g->follow.y-g->y)/2;
    }
    // Launch from the presented position. Gravity acts on deposits next tick.
    shoot(g,keys&SHOOT);
    if (a->life && (a->still>=3 || !liquid(g->cell[a->tip.y][a->tip.x]))) a->life=0;
}
