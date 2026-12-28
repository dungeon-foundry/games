#pragma once
#include <stdint.h>

enum { W = 960, H = 660, SCALE = 256, RADIUS = 10, MOTES = 144 };
enum { AIR, WATER, SAND, ROCK, RIM };
enum { LEFT=1, RIGHT=2, UP=4, DOWN=8, FIRE=16, JET=32, START=64, BRACE=128 };
enum { PLAY, PAUSED, RETRY, WON, EXIT };
typedef struct { int x, y; } Point;
typedef struct { int x, y, vx, vy, life, kind; } Mote;
typedef struct {
    uint8_t cell[H][W];
    int left[H], right[H]; // inclusive bounds of unsettled cells per row
    int x, y, vx, vy; // center of diver, in 1/256 cells
    int dx, dy, facing, jet, cooldown, wet, grounded;
    int mode, choice, neutral, found, winDelay, blocked;
    unsigned tick, seed;
    Point hit;
    Mote motes[MOTES];
    int next;
} Game;

extern const Point cores[3], bell;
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
