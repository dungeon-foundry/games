#pragma once
#include <stdint.h>

enum { W = 160, H = 110, SCALE = 256, RADIUS = 10, MOTES = 144 };
enum { AIR, WATER, SAND, ROCK, RIM };
enum { LEFT=1, RIGHT=2, UP=4, DOWN=8, FIRE=16, JET=32, START=64, BRACE=128 };
enum { PLAY, PAUSED, RETRY, WON, EXIT };
typedef struct { int x, y; } Point;
typedef struct { int x, y, vx, vy, life, kind; } Mote;
typedef struct {
    uint8_t cell[H][W];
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
void dive(Game *g);
void step(Game *g, int held, int pressed);
void settle(Game *g);
Point target(const Game *g);
int clear(const Game *g, int x, int y);
void draw(const Game *g, uint32_t pixels[240][320], const char *buttons);
