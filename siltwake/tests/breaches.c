// Exercise the shared step and checkpoint paths without SDL or audio.
#include "../src/game.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static Game g, saved;

static void rect(int x,int y,int w,int h,int m) {
    for (int j=y;j<y+h;j++) memset(g.cell[j]+x,m,w);
}

static int amount(int x,int y,int w,int h,int m) {
    int n=0;
    for (int j=y;j<y+h;j++) for (int i=x;i<x+w;i++) n+=g.cell[j][i]==m;
    return n;
}

// The only exit is a horizontal cut at the foot of the wall.
static void tank(int depth,int width,int material,int open) {
    dive(&g,42);
    memset(g.springs,0,sizeof g.springs);
    memset(g.rivers,0,sizeof g.rivers);
    memset(g.logs,0,sizeof g.logs);
    rect(2,2,W-4,H-4,ROCK);
    rect(90,40,110,61,AIR);
    rect(90,101-depth,110,depth,WATER);
    rect(200,40,width,61,material);
    rect(200+width,40,100,310,AIR);
    if (open) rect(200,100,width,1,AIR);
    assert(relocate(&g,(Point){260,346}));
}

static void discharge(void) {
    for (int depth=6;depth<=25;depth+=19) {
        tank(depth,3,ROCK,1);
        int start=110*depth,reach=0,first=0,last=0,lateReach=0;
        for (int t=0;t<1200;t++) {
            step(&g,0,0);
            int left=amount(90,40,110,61,WATER);
            int right=amount(200,40,110,310,WATER);
            assert(left+right==start);
            if (!t) reach=g.jets[0].dx;
            if (t==59) first=right;
            if (t==900) last=right;
            if (t>=901 && t<=960 && g.jetCount && g.jets[0].dx>lateReach)
                lateReach=g.jets[0].dx;
            if (t==960) last=right-last;
        }
        printf("depth %d: first 60 ticks %d drops, reach %d; ticks 901-960 %d drops, reach %d; water %d\n",
               depth,first,reach,last,lateReach,amount(0,0,W,H,WATER));
        assert(amount(0,0,W,H,WATER)==start);
        if (depth==6) assert(first==60 && reach==10);
        else assert(first>=180 && reach==48 && last>0 && last<first && lateReach>0 && lateReach<reach);
    }
}

static void dams(void) {
    enum { CLOSED, SHALLOW, THICK, STONE, PILOT, FLOODED };
    const char *names[]={"closed","shallow","thick","stone","pilot","flooded"};
    for (int i=CLOSED;i<=FLOODED;i++) {
        int depth=i==SHALLOW ? 9 : 32,width=i==THICK ? 6 : 2,m=i==STONE ? ROCK : EARTH;
        tank(depth,width,m,i==PILOT);
        if (i==FLOODED) rect(202,40,100,310,WATER);
        int initial=amount(0,0,W,H,WATER),breach=0;
        int original=amount(200,40,width,61,m);
        for (int t=1;t<=450;t++) {
            step(&g,0,0);
            if (!breach && amount(200,40,width,61,m)<original) breach=t;
            if (i==CLOSED && t==60) {
                saved=g;
                assert(saveGame(&g) && loadGame(&g));
                assert(!memcmp(saved.cell,g.cell,sizeof g.cell));
            }
        }
        printf("%s dam: first loss %d, total loss %d, water %d\n",names[i],breach,
               original-amount(200,40,width,61,m),initial);
        assert(amount(0,0,W,H,WATER)==initial);
        if (i==CLOSED || i==PILOT) {
            assert(breach==(i==PILOT ? 36 : 240));
            assert(amount(202,40,100,310,WATER)>100);
            assert(original-amount(200,40,width,61,m)<=24);
        } else assert(!breach);
    }

    // Lower the surface for one tick without touching the sleeping base.
    tank(32,2,EARTH,0);
    for (int i=0;i<170;i++) step(&g,0,0);
    rect(90,69,110,20,AIR);
    step(&g,0,0);
    rect(90,69,110,20,WATER);
    for (int i=0;i<179;i++) step(&g,0,0);
    assert(g.cell[100][200]==EARTH);
    step(&g,0,0);
    assert(g.cell[100][200]==AIR && g.cell[100][201]==AIR);
    puts("PASS interrupted load needs 180 fresh ticks");
}

// A single downward Earth tap plugs an empty channel. Fill the
// upstream basin afterwards so the whole wall comes from the sprayer.
static void sprayedPlug(void) {
    tank(32,3,ROCK,1);
    rect(90,40,110,61,AIR);
    rect(200,40,3,40,AIR);
    rect(201,80,1,20,AIR);
    rect(203,101,12,1,ROCK);
    assert(relocate(&g,(Point){201,76}));
    cycleMaterial(&g);
    step(&g,BRACE|DOWN|SHOOT,0);
    for (int i=0;i<20;i++) step(&g,0,0);
    assert(amount(200,100,3,1,EARTH)==3);
    assert(relocate(&g,(Point){260,346}));
    rect(90,81,110,20,WATER);
    for (int y=81;y<=101;y++) { g.left[y]=2; g.right[y]=W-3; }
    for (int i=1;i<=360;i++) {
        step(&g,0,0);
        if (i<180) assert(g.cell[100][201]==EARTH && !amount(203,40,100,310,WATER));
        if (i==180) assert(g.cell[100][201]==AIR);
        assert(amount(90,40,220,310,WATER)==2200);
    }
    assert(amount(203,40,100,310,WATER)>100);
    puts("PASS sprayed three-cell plug, dry for 179 ticks, rupture at 180");
}

// A horizontal swing just reaches the outer layer, never the wet edge.
// In the second case the cut opens the support under one trapped drop.
static void sleepingDams(void) {
    for (int flooded=0;flooded<=1;flooded++) {
        tank(32,flooded ? 3 : 4,EARTH,0);
        if (flooded) {
            rect(203,100,4,2,ROCK);
            g.cell[100][203]=WATER;
        }
        // More ineligible faces than slots must not starve the real one.
        for (int i=0;i<LOADS+1;i++) {
            int x=400+10*i;
            rect(x,150,3,30,WATER);
            rect(x+3,150,4,30,EARTH);
            rect(x+7,150,1,30,AIR);
        }
        for (int i=0;i<10;i++) step(&g,0,0);
        assert(g.left[100]>g.right[100] && !g.loadCount);
        assert(relocate(&g,(Point){214,100+flooded}));
        int water=amount(0,0,W,H,WATER);
        step(&g,LEFT|BRACE|FIRE,0);
        assert(g.cell[100][203]==AIR && amount(200,100,3,1,EARTH)==3);
        int t=1;
        while (t<190 && g.cell[100][200]==EARTH) {
            assert(g.loadCount<=1);
            step(&g,0,0);
            t++;
        }
        printf("Sleeping dam %s opened at tick %d\n",flooded ? "drained" : "thinned",t);
        assert(t>=180 && t<=181 && !amount(200,100,3,1,EARTH));
        for (int i=0;i<60;i++) step(&g,0,0);
        assert(amount(203,40,100,310,WATER)>100 && amount(0,0,W,H,WATER)==water);
    }
}

// Lower rows are processed first. Saturate the visible flow list before
// the remote fall reaches Earth, without any logs or diver near the hit.
static void remoteFalls(void) {
    for (int prior=0;prior<=FLOWS;prior+=FLOWS) {
        tank(6,4,ROCK,0);
        rect(400,10,100,300,AIR);
        rect(450,10,1,90,WATER);
        g.cell[100][450]=EARTH;
        rect(600,180,prior,200,AIR);
        rect(600,180,prior,90,WATER);
        int water=amount(0,0,W,H,WATER),visible=0;
        for (int t=1;t<=36;t++) {
            step(&g,0,0);
            for (int j=0;j<g.flowCount;j++) visible+=g.flows[j].x==450;
            assert(g.cell[100][450]==(t<36 ? EARTH : AIR));
        }
        assert(visible==(prior ? 0 : 36) && amount(0,0,W,H,WATER)==water);
        printf("Earth impact after %d earlier falls, visible %d ticks, wore through at 36\n",prior,visible);
    }
}

static void impacts(void) {
    const char *names[]={"Earth","sand","rock"};
    for (int i=0;i<3;i++) {
        int m=(int[]){EARTH,SAND,ROCK}[i];
        tank(32,3,ROCK,1);
        rect(207,101,5,5,ROCK);
        rect(208,100,3,1,m);
        int hit=0;
        for (int t=1;t<=150;t++) {
            step(&g,0,0);
            if (!hit && g.cell[100][208]!=m) hit=t;
        }
        printf("%s impact: tick %d\n",names[i],hit);
        assert(amount(0,0,W,H,WATER)==3520);
        if (m==SAND) assert(amount(0,0,W,H,SAND)==3 && hit==12);
        else if (m==EARTH) assert(hit>=36 && hit<150);
        else assert(!hit);
    }
}

static void seal(void) {
    for (unsigned seed=0;seed<8;seed++) {
        dive(&g,seed);
        int y=H-62,x=g.cell[y][DX]==FRAGILE ? DX : (COLS-3)*DX;
        int a=x+82;
        // A maximum-radius blast against the roof, then flood it and
        // swim down. Even a single-cell gap would fail the shell check.
        rect(a-18,y-12,37,12,GAS);
        g.cell[y-1][a]=PRIMED;
        assert(relocate(&g,(Point){a,y-4}));
        step(&g,0,0);
        assert(g.blasts[BLASTS-1].radius==48);
        rect(a-25,y-32,51,32,WATER);
        for (int j=y-32;j<y;j++) { g.left[j]=2; g.right[j]=W-3; }
        assert(relocate(&g,(Point){a,y-4}));
        for (int i=0;i<210;i++) step(&g,DOWN,0);
        assert(py(&g)<=y-4);
        for (int i=0;i<40;i++) step(&g,JET|DOWN,0);
        assert(amount(x,y,2*DX,20,FRAGILE)==2*DX*20);
        for (int d=0;d<2;d++) assert(amount(x+d*(2*DX-20),y,20,60,FRAGILE)==1200);
    }
    puts("PASS eight intact shells after blast, flood, swim and boost");
}

int main(void) {
#ifdef __EMSCRIPTEN__
    assert(!mkdir("/save",0700));
#else
    const char *root=getenv("XDG_DATA_HOME");
    if (!root || !strstr(root,"/build/siltwake/saves.")) return 1;
#endif
    discharge();
    dams();
    sprayedPlug();
    impacts();
    sleepingDams();
    remoteFalls();
    seal();
    puts("PASS discharge, taper, closed and pilot dams, safety and exact mass");
    return 0;
}
