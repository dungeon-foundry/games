#pragma once
#include <stdint.h>

enum { COLS=12, ROWS=12, DX=168, DY=120, W=COLS*DX, H=ROWS*DY };
enum { SCALE = 256, REACH = 11, SWING = 9, MOTES = 144, CAPACITY=240, NOZZLE=6, LOGS=27, HALF_LOG=8, VENTS=16, STEAM=150 };
enum { AIR, WATER, SAND, ROCK, METAL, LAVA, RIM, ORE, OBSIDIAN, ICE, CRACK, OIL, GAS, FLAME, FRAGILE, RUBBLE, PRIMED, PUFF };
enum { SPRINGS=ROWS*3, FALL=7200, LAKES=ROWS*COLS, HEAD=4, SEALED=FALL+1, DRIPS=12, JETS=32 };
enum { RIVERS=2, STOCK=9600, FLOWS=96 };
enum { LEFT=1, RIGHT=2, UP=4, DOWN=8, FIRE=16, JET=32, START=64, BRACE=128, INTAKE=256, POUR=512 };
enum { PLAY, PAUSED, NEW_WORLD, FAILED, DISCARD, EXIT };
enum { CHECKPOINT=1, NEW_GAME };

typedef struct { int x, y; } Point;
typedef struct { int x, y, vx, vy, life, kind; } Mote;
typedef struct { int x, y, life; } Vent;
typedef struct { int x, y, left; } Spring; // SEALED + drips, or remaining waterfall cells
typedef struct { int a, b, y, left; } Lake;
typedef struct { Spring source; Point drain; unsigned drained; } River;
typedef struct { int x, y, dx; } Jet;
typedef struct { int x, y, dx, dy; } Flow;
typedef struct {
    uint8_t cell[H][W];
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
    Lake lakes[LAKES];
    Jet jets[JETS];
    int jetCount;
    Flow flows[FLOWS];
    int flowCount;

    int tank, fluid, pumping, stream, jetReach, returnBlocked;
    int pulse, pulseFluid; // positive into tank, negative out
    unsigned pulseStart;
    Point origin, target; // world cells of the most recent successful transfer
    Point ray; // original vector from the nozzle, before clipping
    Point trail; // visible end after clipping to changed terrain
    int pumpBlocked;
    Point trip;
    int exitFrom, exitChoice, saveNow, saveError;
} Game;

extern const Point home;
static inline int px(const Game *g) { return g->x / SCALE; }
static inline int py(const Game *g) { return g->y / SCALE; }
// World to scene translation in whole 320x240 pixels, including at the rim.
static inline Point camera(const Game *g) {
    return (Point){160-g->x/128-1,120-g->y/128-1};
}
void dive(Game *g,unsigned seed);
void newWorld(Game *g);
void step(Game *g, int held, int pressed);
void settle(Game *g);
int draining(const Game *g,int i,int x,int y);
int clear(const Game *g, int x, int y);
int hoseVisible(const Game *g,int x,int y);
void draw(const Game *g, uint32_t pixels[240][320], const char *buttons);
int region(int y);
extern const int boundaries[4];
int plume(const Game *g,const Vent *v);
int steamAt(const Game *g,int x,int y,int halfHeight);
int atHome(const Game *g);
int relocate(Game *g,Point p);
int loadGame(Game *g);
int saveGame(const Game *g);
