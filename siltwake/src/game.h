#pragma once
#include <stdint.h>

enum { W = 960, H = 660, SCALE = 256, RADIUS = 10, MOTES = 144,
       PEOPLE=4, VEINS=18, BEASTS=5, DEPTH=390, CAPACITY=240, LEVEL=8 };
enum { AIR, WATER, SAND, ROCK, METAL, LAVA, RIM };
enum { LEFT=1, RIGHT=2, UP=4, DOWN=8, FIRE=16, JET=32, START=64, BRACE=128, USE=256 };
enum { PLAY, PAUSED, RETRY, WON, SHOP, RISING, FAILED, DISCARD, EXIT };
enum { SUIT=1, DRILL=2, PACK=4, PUMP=8, SONAR=16 };
enum { SHOPPING, VALVE_L, VALVE_R, REACTOR, SIPHON, NONE };
enum { CHECKPOINT=1, NEW_GAME };
enum { MINED=1, RESCUED, CHARGED, HEAT, BITE, LOOT, EMPTY, BOUGHT, COOLED, FELL, REPAIRED, RETURN_BLOCKED };
typedef struct { int x, y; } Point;
typedef struct { int x, y, vx, vy, life, kind; } Mote;
typedef struct {
    uint8_t cell[H][W];
    int left[H], right[H]; // inclusive bounds of unsettled cells per row
    int x, y, vx, vy; // center of diver, in 1/256 cells
    int dx, dy, facing, jet, cooldown, wet, grounded;
    int mode, choice, neutral, winDelay, blocked;
    unsigned tick, seed;
    Point hit;
    Mote motes[MOTES];
    int next;

    int engines, valves, cooled, gear, mined, rescued, loot, tank, slain;
    int level[3][2], checkpoint, grace, pumping, notice, timer, ascent;
    Point trip;
    int pausedFrom, resetFrom, exitFrom, saveNow, saveError;
} Game;

extern const Point engine[3], home, reactor, valve[2], people[PEOPLE], vein[VEINS], chest;
extern const Point lair[BEASTS];
static inline int px(const Game *g) { return g->x / SCALE; }
static inline int py(const Game *g) { return g->y / SCALE; }
// World to scene translation in whole 320x240 pixels, including at the rim.
static inline Point camera(const Game *g) {
    return (Point){160-g->x/128-1,120-g->y/128-1};
}
void dive(Game *g);
void step(Game *g, int held, int pressed);
void settle(Game *g);
Point target(const Game *g);
int clear(const Game *g, int x, int y);
void draw(const Game *g, uint32_t pixels[240][320], const char *buttons, int fps);
int region(int y);
int action(const Game *g);
int gems(const Game *g);
Point beast(const Game *g,int i);
int relocate(Game *g,Point p);
void measure(Game *g);
int loadGame(Game *g);
int saveGame(const Game *g);
