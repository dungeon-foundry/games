#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {W=320,H=240, LEFT=6, RIGHT=313, TOP=26, FLOOR=211, N=16, STAGES=64};
enum {WARN=48,MAX_VOLLEY=12,ARROW_TICKS=48};
enum {L=1,R=2,U=4,D=8,A=16,B=32,START=64,RESET=128,MUTE=256,BACK=512,Y=1024,X=2048};
enum {PLAY,PAUSE,REST,DOWN,MAP,FINISH};
enum {SAVE_OK,SAVE_RETRY,SAVE_LOCKED};
enum {EXIT_NONE,EXIT_FAILED,EXIT_CONFIRM};
enum {POP=1,JUMP=2,TWANG=4,BLOCK=8,HURT=16,WIN=32,PICK=64,ALERT=128};
// Persisted IDs. The second slot now grants a shorter reload.
enum {FORK=1,RAPID=2,FROST,BLAST,SHELL,HONEY,GIANT,ECHO};
enum {RADISH,CARROT,PEA,BEET,CHILI,ONION,SQUASH,POD,GIANTVEG};
typedef struct {float x,y;} Point;
typedef struct {int x,y,w;} Bed;
typedef struct {
    float x,y,base,speed,lo,hi,r;
    int hp,type,age,period,flash,stun,max,phase;
} Veg;
typedef struct {
    float x,y,vx,vy;
    int life,hits,mask,air;
} Shot;
typedef struct {float x,y,vx,vy;int life,kind;} Speck;
typedef struct {
    uint32_t stage,wave,unlocked,medals[2],seed,old,goal,muted,relax,complete;
} Progress;
typedef struct {
    Progress save;
    int mode,stage,wave,tick,clock,prev,ground,grace,buffer,drop,hearts,inv,cd;
    int facing,firing,queued,fx,combo,comboTime,cleared,muted,relax,quit;
    int nbed,n,shots,kills,jumps,damage;
    int dirty,error,exitPrompt,recovered,menu,via,goal,echo,orb,flies,pad,toast;
    int offers[2],ready,pickup,rainX,ward;
    struct {int x,y,life;} bloom[ECHO+1];
    Point tapDir,echoDir;
    float x,y,vx,vy;
    Bed bed[8];
    Veg veg[N];
    Shot arrow[24];
    Speck dust[164],danger[64];
    unsigned rng;
} Game;
extern uint32_t pixels[H][W];
extern const char *zones[],*bosses[],*goals[],*plots[];
void begin(Game *g);
void resume(Game *g,Progress save);
void pauseGame(Game *g);
void step(Game *g,int buttons);
void stepWithTap(Game *g,int buttons,Point tap);
void draw(Game *g);
Point direction(int key,int facing);
int reload(Game *g);
int living(Game *g);
int power(Game *g,int k);
int goalType(Game *g);
int goalNeed(Game *g);
int weather(Game *g);
int volley(const Veg *v,Speck out[MAX_VOLLEY]);
int hazardX(Game *g);
int waveCount(int stage);
int podWave(Game *g);
int medal(Game *g,int stage);
