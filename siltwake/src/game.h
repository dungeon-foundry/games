#pragma once
#include <stdint.h>

enum { W = 1344, H = 960, SCALE = 256, REACH = 11, SWING = 9, MOTES = 144, CAPACITY=240, LOGS=12, HALF_LOG=8, VENTS=16, STEAM=150 };
enum { AIR, WATER, SAND, ROCK, METAL, LAVA, RIM, ORE };
enum { LEFT=1, RIGHT=2, UP=4, DOWN=8, FIRE=16, JET=32, START=64, BRACE=128, USE=256 };
enum { PLAY, PAUSED, NEW_WORLD, FAILED, DISCARD, EXIT };
enum { CHECKPOINT=1, NEW_GAME };
enum { HEAT=1, RETURN_BLOCKED };
typedef struct { int x, y; } Point;
typedef struct { int x, y, vx, vy, life, kind; } Mote;
typedef struct { int x, y, life; } Vent;
typedef struct {
    uint8_t cell[H][W];
    int left[H], right[H]; // inclusive bounds of unsettled cells per row
    int x, y, vx, vy; // center of diver, in 1/256 cells
    int dx, dy, facing, cooldown, wet, grounded;
    int mode, choice, neutral, blocked;
    unsigned tick, seed, world;
    Point hit;
    Mote motes[MOTES];
    int next;
    Point logs[LOGS];
    Vent vents[VENTS];

    int tank, grace, pumping, notice, timer;
    Point trip;
    int exitFrom, saveNow, saveError;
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
int clear(const Game *g, int x, int y);
void draw(const Game *g, uint32_t pixels[240][320], const char *buttons);
int region(int y);
int plume(const Game *g,const Vent *v);
int steamAt(const Game *g,int x,int y,int halfHeight);
int atHome(const Game *g);
int waterInReach(const Game *g);
int relocate(Game *g,Point p);
int loadGame(Game *g);
int saveGame(const Game *g);
