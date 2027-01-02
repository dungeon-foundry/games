#pragma once
#include <limits.h>
#include <stdint.h>

enum { COLS=12, ROWS=12, DX=168, DY=120, W=COLS*DX, H=ROWS*DY };
enum { WEST=5*DX, EAST=8*DX, GROUND=76 };
enum { SCALE = 256, REACH = 11, SWING = 9, MOTES = 144, RANGE=32, SHOTS=48, LOGS=27, HALF_LOG=8, VENTS=16, STEAM=150 };
enum { AIR, WATER, SAND, ROCK, METAL, LAVA, RIM, ORE, OBSIDIAN, ICE, CRACK, OIL, GAS, FLAME, FRAGILE, RUBBLE, PRIMED, HOT_OIL, EARTH, PUFF };
enum { SPRINGS=ROWS*3, FALL=7200, HEAD=4, SEALED=FALL+1, DRIPS=12, JETS=32 };
enum { RIVERS=2, FLOWS=96 };
enum { LEFT=1, RIGHT=2, UP=4, DOWN=8, FIRE=16, JET=32, START=64, BRACE=128, CYCLE=256, SHOOT=512, BUILD_KEY=1024, PREV=2048 };
enum { PLAY, PAUSED, NEW_WORLD, FAILED, DISCARD, EXIT, BUILD };
enum { CHECKPOINT=1, NEW_GAME };

typedef struct { int x, y; } Point;
typedef struct { int x, y, vx, vy, life, kind, chip; } Mote; // chip holds initial life, negative for wood
enum { BLASTS=8, BLAST_TICKS=40 };
typedef struct { int x, y, radius, life; } Blast;
typedef struct { int x, y, dx, dy, lane, age, material; } Shot;
typedef struct { int x, y, life; } Vent;
typedef struct { int x, y, left; } Spring; // SEALED + drips, or remaining waterfall cells
typedef struct { Point source,drain; unsigned drained; } River;
enum { MAX_HEAD=24, WHEEL=16, MATERIALS=8 };
typedef struct { int x, y, dx, volume; uint8_t drop[2*MAX_HEAD+1]; } Jet;
typedef struct { int16_t x, y, dx, dy; } Flow;
enum { LOADS=64 };
typedef struct { int16_t x, y, direction, ticks, hit; } Load;
enum { VINES=40, FUSE_LEAVES=12, FROST=96, MILLS=5, CRACK_TICKS=36, GLOW=60 };
enum { MILL_RADIUS=12, MILL_STEP=12, HOME_MILL=4, HOME_SPRING=(HOME_MILL-RIVERS)*MILL_STEP };
// A vine counts down its remaining growth, then up while burning.
enum { GROWTH=10, EMBER=GROWTH+1, BURNED=EMBER+6 };
typedef struct { int x, y, age; } Site;
typedef struct { int turn, light; } Mill;
enum { STONE, WOOD, GATE, ROTOR, SOURCE, DRAIN, LAMP, BOMB, LAVA_SOURCE, SPLITTER, BUCKET, KINDS };
enum { DIRT=KINDS, BUILD_TOOLS }; // Dirt is terrain, never a saved Piece.
enum { BUILT=PUFF+1, PIECES=COLS*ROWS*16, HALF=4, GRID=2*HALF+1, BURN=120, FUSE=45 };
enum { ROTOR_SIZE=3*GRID, CAPACITY=3*GRID };
enum { BOTH, TO_LEFT, TO_RIGHT };
static inline int interactive(int kind) {
    return kind==GATE || kind==SOURCE || kind==LAVA_SOURCE || kind==DRAIN || kind==LAMP || kind==SPLITTER;
}
static inline int extent(int kind) { return kind==ROTOR ? ROTOR_SIZE/2 : HALF; }
// Local coordinates survive splitting. Pitch is in 1/32 radian steps.
enum { MAX_PITCH=16, TIMBER_RADIUS=7 };
typedef struct {
    int16_t u,v;
    int8_t pitch,spin,drift;
    int8_t fall; // unsupported descent, negative while water absorbs the impact
} Motion;
typedef struct {
    uint16_t x,y;
    uint8_t kind,state,turn,light; // state also holds splitter direction or stored drops
    // turn is wheel angle, next splitter side, or bucket tipping flag
    Motion motion;
} Piece;

// Three reversible integer shears rotate a lattice without duplicating
// or losing cells. Shared edges and enclosed holds use the same origin.
static inline int rounded(int n) { return (n+(n<0 ? -512 : 512))/1024; }
static inline Point rotateCell(int x,int y,int angle) {
    int half=angle*(3072+angle*angle/4)/192;
    int sine=angle*(6144-angle*angle)/192;
    x-=rounded(half*y);
    y+=rounded(sine*x);
    x-=rounded(half*y);
    return (Point){x,y};
}

static inline Point plankCell(Piece p,int i,int j) {
    Motion m=p.motion;
    if (!m.pitch) return (Point){p.x+i,p.y+j};
    Point a=rotateCell(m.u,m.v,m.pitch),b=rotateCell(m.u+i,m.v+j,m.pitch);
    return (Point){p.x+b.x-a.x,p.y+b.y-a.y};
}

static inline int oil(int m) { return m==OIL || m==HOT_OIL; }
static inline int liquid(int m) { return m==WATER || m==LAVA || oil(m); }
enum { WATER_HEAD, VOLCANO, RIVER_HEAD, RIM_DRAIN=RIVER_HEAD+RIVERS, VALVES=RIM_DRAIN+RIVERS };
typedef struct { uint8_t cell[GRID*GRID]; } Contents; // gate footprint or oldest bucket drops first

// Render-only history. Pieces and the v13 codec never carry animation ages.
enum { CRUSTS=48, COOL_TICKS=48, GATE_TICKS=9, POUR_TICKS=14, SNAP_TICKS=8 };
// Gate motion, left/right flow or bucket discharge/intake.
typedef struct { uint8_t motion, right, leftMaterial, rightMaterial, centerMaterial; } Cue;
typedef struct {
    Point origin;
    uint32_t cut[ROTOR_SIZE];
    int wait;
    Point tip;
    int life, still;
} Glint;
typedef struct {
    Cue cue[PIECES];
    Glint glint;
    Site crust[CRUSTS];
    int nextCrust, hot;
    Piece preview;
    int snap, stamp;
} Effects;

// The light byte was always zero on v13 splitters. Keep their nine-cell
// plumbing intact, including neighbors, on every subsequent save.
enum { WIDE_TRAY=1 };
static inline int wideTray(Piece p) { return p.kind==SPLITTER && p.light==WIDE_TRAY; }
static inline int halfWidth(Piece p) { return wideTray(p) ? GRID+HALF : extent(p.kind); }
// A Frost cell samples four rows. A hull can meet four spills per row
// and three falls per column, including one step of lateral motion.
enum { MOTION_FLOWS=FLOWS+4*FROST+(LOGS+1)*(7*4+(2*HALF_LOG+3)*3) };
typedef struct {
    uint8_t cell[H][W];
    uint64_t active[H]; // awake 32-cell blocks between the two bounds
    int left[H], right[H]; // inclusive bounds of unsettled cells per row
    int x, y, vx, vy; // center of diver, in 1/256 cells
    int dx, dy, facing, cooldown, wet, grounded;
    int mode, choice, neutral, blocked;
    unsigned tick, seed, world;
    Point hit;
    unsigned minedSand, minedIce, released; // material accounting since load
    Mote motes[MOTES];
    int next;
    Point logs[LOGS];
    Vent vents[VENTS];
    Spring springs[SPRINGS];
    River rivers[RIVERS];
    int riverDelta;
    Jet jets[JETS];
    int jetCount;
    Load loads[LOADS];
    int loadCount;
    Flow flows[MOTION_FLOWS]; // Visible spans first, then local overflow.
    int flowCount, motionCount;
    Site vines[VINES], frost[FROST];
    Mill mills[MILLS];
    int nextFrost;

    int wheel, direction;
    int material, flash, tapMaterial, shooting, obstructed, returnBlocked;
    Shot shots[SHOTS];
    int shotCount, sprayDelta, fan;
    Point home,landing,trip,watered;
    uint8_t burned[H][W/8], shallow[VINES];
    int growthTicks;
    int exitFrom, exitChoice, saveNow, saveError;
    Piece pieces[PIECES];
    Contents contents[PIECES];
    uint8_t off[VALVES];
    int count, tool, repeat, travelTicks;
    Point cursor;
#ifdef __EMSCRIPTEN__
    int mouseAim, pinned, clicked;
    Point view, pointed;
#endif
    Blast blasts[BLASTS];
    Effects fx;
    Point follow; // filtered diver position in subcells
} Game;

int resolveBuild(const Game *g,Piece *out,int *target);

#ifdef __EMSCRIPTEN__
enum { CLIMB=4096 };
int pointBuild(Game *g,int x,int y,int click);
#endif
int restorePiece(Game *g,Piece p);
Piece swingPiece(const Game *g,int i);
int swingTarget(const Game *g,Point *hit);
void restorePlants(Game *g);

static inline int px(const Game *g) { return g->x / SCALE; }
static inline int py(const Game *g) { return g->y / SCALE; }
// World to scene translation in whole 320x240 pixels, including at the rim.
static inline Point camera(const Game *g) {
    Point cam={160-g->x/128-1,120-g->y/128-1};
    if (g->mode!=BUILD && g->follow.x)
        cam=(Point){159-g->follow.x/128,119-g->follow.y/128};
    if (g->mode==BUILD) {
#ifdef __EMSCRIPTEN__
        if (g->pinned) return g->view;
#endif
        int x=cam.x+2*g->cursor.x+1,y=cam.y+2*g->cursor.y+1;
        if (x<88 || x>232) cam.x+=(x<88 ? 88 : 232)-x;
        if (y<92 || y>156) cam.y+=(y<92 ? 92 : 156)-y;
    }
    return cam;
}
// Distance to the viewport in scene pixels. Unreachable effects go first.
static inline int blastDistance(Blast b,Point cam) {
    if (!b.life) return INT_MAX;
    int x=2*b.x+1+cam.x,y=2*b.y+1+cam.y;
    int dx=x<0 ? -x : x>=320 ? x-319 : 0;
    int dy=y<0 ? -y : y>=240 ? y-239 : 0;
    // Chips travel up to 33 ticks. Gravity only extends the vertical reach.
    int reach=5*b.radius;
    if (dx>reach || dy>reach+112) return INT_MAX;
    return dx>dy ? dx : dy;
}
void dive(Game *g,unsigned seed);
void newWorld(Game *g);
void step(Game *g, int held, int pressed);
void settle(Game *g);
int flowerHeight(const Game *g,int x,int y);
Point millCenter(const Game *g,int i);
int draining(const Game *g,int i,int x,int y);
int clear(const Game *g, int x, int y);
extern const int loadout[MATERIALS];
extern const int compass[MATERIALS];
void cycleMaterial(Game *g);
void selectMaterial(Game *g,int direction);
void draw(const Game *g, uint32_t pixels[240][320], const char *buttons);
void drawFPS(unsigned fps);
int region(int y);
extern const int boundaries[4];
int plume(const Game *g,const Vent *v);
int steamAt(const Game *g,int x,int y,int halfHeight);
int atHome(const Game *g);
int relocate(Game *g,Point p);
int loadGame(Game *g);
int saveGame(const Game *g);
