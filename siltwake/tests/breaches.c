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

static void rockWorld(void) {
    dive(&g,42);
    memset(g.springs,0,sizeof g.springs);
    memset(g.rivers,0,sizeof g.rivers);
    memset(g.logs,0,sizeof g.logs);
    rect(2,2,W-4,H-4,ROCK);
}

// The only exit is a horizontal cut at the foot of the wall.
static void tank(int depth,int width,int material,int open) {
    rockWorld();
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

static void longChain(void) {
    // Three screens from inlet to drain. The diver can stand at either
    // end or in a separate dry chamber, without touching the column.
    Point top={289,100},bottom={289,430},away={1700,1100};
    rockWorld();
    int gate=100+2*GRID,drain=447+HALF;
    rect(300-HALF,95,GRID,363,AIR);
    rect(284,97,16-HALF,7,AIR);
    rect(284,427,16-HALF,7,AIR);
    rect(1695,1097,11,7,AIR);
    assert(restorePiece(&g,(Piece){300,100,SOURCE,0,0,0}));
    assert(restorePiece(&g,(Piece){300,gate,GATE,1,0,0}));
    assert(restorePiece(&g,(Piece){300,drain-2*GRID,ROTOR,0,0,0}));
    assert(restorePiece(&g,(Piece){300,drain,DRAIN,0,0,0}));
    assert(relocate(&g,top));
    saved=g;
    assert(relocate(&g,away));
    for (int t=1;t<=500;t++) {
        step(&g,0,0);
        step(&saved,0,0);
        int drops=t<347 ? t : 347;
        assert(amount(295,95,11,363,WATER)==drops && g.sprayDelta==drops);
        assert(saved.sprayDelta==drops && saved.pieces[2].turn==g.pieces[2].turn);
        assert(saved.pieces[2].light==g.pieces[2].light);
        if (t>350) assert(g.cell[447][304]==WATER && g.pieces[2].light==GLOW);
    }
    assert(!memcmp(saved.cell,g.cell,sizeof g.cell));
    int turn=g.pieces[2].turn;
    assert(saveGame(&g) && loadGame(&g) && px(&g)==away.x);
    assert(g.pieces[2].turn==turn && g.pieces[2].light==GLOW);
    for (int t=0;t<80;t++) {
        if (t==40) assert(relocate(&g,bottom));
        step(&g,0,0);
        assert(g.pieces[2].turn==(turn+63)%64 && g.pieces[2].light==GLOW);
        assert(!g.sprayDelta && g.cell[447][304]==WATER);
        turn=g.pieces[2].turn;
    }
    // Shut the gate at the top, then leave while the tail drains.
    assert(relocate(&g,top));
    step(&g,BUILD_KEY,BUILD_KEY);
    g.cursor=(Point){300,gate};
    step(&g,FIRE,FIRE);
    assert(g.pieces[1].state);
    step(&g,BUILD_KEY,BUILD_KEY);
    assert(relocate(&g,(Point){300,gate-9}));
    step(&g,DOWN|FIRE,DOWN|FIRE);
    assert(!g.pieces[1].state);
    assert(relocate(&g,away));
    for (int i=0;i<420;i++) step(&g,0,0);
    assert(!g.pieces[2].light && !amount(295,128,11,330,WATER));
    assert(amount(284,95,22,363,WATER)==347+g.sprayDelta);
    assert(relocate(&g,top));
    step(&g,RIGHT|FIRE,RIGHT|FIRE);
    assert(g.count==4 && g.pieces[0].state);
    step(&g,BUILD_KEY,BUILD_KEY);
    g.cursor=(Point){300,100};
    step(&g,JET,JET);
    step(&g,BUILD_KEY,BUILD_KEY);
    int remaining[KINDS]={0};
    for (int i=0;i<g.count;i++) remaining[g.pieces[i].kind]++;
    assert(g.count==3 && !remaining[SOURCE] && remaining[GATE]==1 &&
           remaining[ROTOR]==1 && remaining[DRAIN]==1);
    int balance=g.sprayDelta;
    assert(relocate(&g,away));
    for (int i=0;i<60;i++) step(&g,0,0);
    assert(g.sprayDelta==balance);
    printf("PASS %d-cell grid, 347-drop chain near and far, wheel, drain, reload, return, gate and pickaxe\n",GRID);
}

static void seams(void) {
    rockWorld();
    rect(300-HALF,70,2*GRID,50,AIR);
    rect(300-HALF,70,2*GRID,30-HALF,WATER);
    rect(279,97,11,7,AIR);
    assert(relocate(&g,(Point){284,100}));
    g.mode=BUILD;
    for (int i=0;i<2;i++) {
        g.cursor=(Point){300+i*GRID,100};
        step(&g,FIRE,FIRE);
        assert(g.count==i+1);
    }
    step(&g,BUILD_KEY,BUILD_KEY);
    assert(saveGame(&g) && loadGame(&g));
    assert(amount(300-HALF,100-HALF,2*GRID,GRID,BUILT)==2*GRID*GRID);
    for (int i=0;i<100;i++) step(&g,0,0);
    assert(amount(300-HALF,70,2*GRID,30-HALF,WATER)==2*GRID*(30-HALF));
    step(&g,BUILD_KEY,BUILD_KEY);
    g.cursor=(Point){300+HALF,100};
    step(&g,JET,JET);
    assert(g.count==1 && g.pieces[0].x==300+GRID);
    assert(amount(300-HALF,100-HALF,GRID,GRID,AIR)==GRID*GRID);
    assert(amount(301+HALF,100-HALF,GRID,GRID,BUILT)==GRID*GRID);
    g.cursor.x++;
    step(&g,JET,JET);
    assert(!g.count && !amount(300-HALF,100-HALF,2*GRID,GRID,BUILT));
    printf("PASS %d-cell dam seam, reload, both inclusive edges\n",GRID);
}

static void remoteWheels(void) {
    tank(6,4,ROCK,0);
    // Fill both flow lists before this offscreen fall and horizontal spill.
    g.tick=11;
    for (int j=0;j<3;j++) {
        rect(600,600+20*j,1000,10,WATER);
        rect(600,610+20*j,1000,1,AIR);
    }
    rect(700,150,100,100,AIR);
    rect(754,155,1,30,WATER);
    rect(720,201,34,1,WATER);
    rect(720,202,34,1,ROCK);
    g.cell[201][719]=ROCK;
    g.cell[200][720]=WATER;
    rect(754,201,1,10,WATER);
    assert(restorePiece(&g,(Piece){750,170,ROTOR,0,0,0}));
    assert(restorePiece(&g,(Piece){739,201-HALF,ROTOR,0,0,0}));
    assert(restorePiece(&g,(Piece){780,160,SOURCE,0,0,0}));
    g.cell[160][784]=ROCK;
    step(&g,0,0);
    assert(g.motionCount==MOTION_FLOWS && g.flowCount==FLOWS);
    assert(g.pieces[0].turn==63 && g.pieces[1].turn==1);
    assert(!g.sprayDelta && g.cell[160][784]==ROCK);
    g.cell[160][784]=AIR;
    step(&g,0,0);
    assert(g.sprayDelta==1 && g.cell[161][784]==WATER);
    puts("PASS remote vertical and horizontal wheels beyond both flow limits, blocked and reopened outlet");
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

// The same sheet lands on a flat ledge with two open sides. Count real
// exits, not just the highlighted stream or the first splash.
static void spillways(void) {
    for (int k=0;k<14;k++) {
        int x=430+k*57,y=160+k*57,w=(int[]){30,64,100,200}[k%4],height=(int[]){20,39,86}[(k/4)%3];
        int block=k<12 ? 0 : k==12 ? -1 : 1;
        if (block) { x=900; y=510; w=64; }
        rockWorld();
        rect(x-w-35,y-height-8,2*w+71,height+258,AIR);
        rect(x-w,y,2*w+1,250,ROCK);
        if (block) rect(x+block*w,y-40,1,40,ROCK);
        rect(1780,1290,40,30,AIR);
        assert(relocate(&g,(Point){1800,1300}));
        g.springs[1]=(Spring){x,y-height,FALL};
        g.seed=4242+k;
        for (int t=1;t<=2400;t++) {
            step(&g,0,0);
            if (t!=300 && t!=1200 && t!=2400) continue;
            int l=amount(x-w-35,y,35,250,WATER),r=amount(x+w+1,y,35,250,WATER);
            assert(amount(x-w-35,y-height-8,2*w+71,height+258,WATER)==(int)g.released);
            if (t<2400) continue;
            printf("floor %d drop %d wall %d exits %d/%d\n",2*w+1,height,block,l,r);
            assert(g.released>(block ? 5500u : 7000u));
            if (block) assert(block<0 ? !l && r>3500 : !r && l>3500);
            else assert(l+r>4500 && abs(l-r)*20<l+r);
        }
    }
}

static void plumbing(void) {
    for (int mode=BOTH;mode<=TO_RIGHT;mode++) {
        tank(6,4,ROCK,0);
        rect(796,100,GRID,250,AIR);
        assert(restorePiece(&g,(Piece){800,100,SOURCE,0,0,0}));
        assert(restorePiece(&g,(Piece){800,120,SPLITTER,mode,0,0}));
        for (int t=0;t<120;t++) step(&g,0,0);
        int l=amount(796,122,4,228,WATER),r=amount(801,122,4,228,WATER);
        printf("splitter %d after 120 ticks %d/%d\n",mode,l,r);
        assert(l+r>95 && (mode==BOTH ? abs(l-r)<=1 : mode==TO_LEFT ? !r : !l));
        assert(amount(796,100,GRID,250,WATER)==120);
        rect(796,122,GRID,1,ROCK);
        int start=amount(796,100,GRID,250,WATER)-g.sprayDelta;
        for (int i=0;i<300;i++) step(&g,0,0);
        assert(start==amount(796,100,GRID,250,WATER)-g.sprayDelta);
        assert(g.cell[100][804]==WATER);
    }

    // Two distant buckets in series. Hold the second pulse against a
    // plug, save on the tip, then remove the full bucket into the flood.
    tank(6,4,ROCK,0);
    rect(796,100,GRID,250,AIR);
    assert(restorePiece(&g,(Piece){800,100,SOURCE,0,0,0}));
    assert(restorePiece(&g,(Piece){800,120,BUCKET,0,0,0}));
    assert(restorePiece(&g,(Piece){800,147,BUCKET,0,0,0}));
    int pulses=0,previous=0;
    for (int t=1;t<=300;t++) {
        step(&g,0,0);
        int passed=amount(796,149,GRID,201,WATER);
        if (!previous && passed) assert(passed==GRID);
        if (passed-previous==GRID) pulses++;
        previous=passed;
        assert(amount(796,100,GRID,250,WATER)+g.pieces[1].state+g.pieces[2].state==t);
        if (t==37 || t==45) {
            saved=g;
            assert(saveGame(&g) && loadGame(&g));
            assert(!memcmp(saved.pieces,g.pieces,sizeof g.pieces));
        }
    }
    assert(pulses>=18 && previous>200);
    printf("bucket chain %d full rows, %d downstream at 300 ticks\n",pulses,previous);
    int stored=amount(796,100,GRID,250,WATER)+g.pieces[1].state+g.pieces[2].state-g.sprayDelta;
    for (int i=0;i<60 && amount(796,149,GRID,1,WATER);i++) step(&g,0,0);
    assert(!amount(796,149,GRID,1,WATER));
    rect(796,149,GRID,1,ROCK);
    for (int i=0;i<300;i++) step(&g,0,0);
    assert(g.pieces[2].state==CAPACITY && g.pieces[2].turn);
    int total=stored+g.sprayDelta;
    assert(saveGame(&g) && loadGame(&g));
    step(&g,BUILD_KEY,BUILD_KEY);
    g.cursor=(Point){800,147};
    step(&g,FIRE,FIRE);
    assert(g.count==3 && g.pieces[2].state==CAPACITY);
    step(&g,JET,JET);
    assert(g.count==2 && amount(796,100,GRID,250,WATER)+g.pieces[1].state==total);

    // At the southeast rim, only two drops fit under the tray. Reload
    // halfway through tipping, dismantle, then account for the new cut.
    tank(6,4,ROCK,0);
    int x=W-7,y=H-7;
    rect(x-HALF,y-1,GRID,3,AIR);
    rect(x,y+2,2,1,AIR);
    assert(restorePiece(&g,(Piece){x,y,BUCKET,CAPACITY,1,0}));
    step(&g,0,0);
    assert(g.pieces[0].state==CAPACITY-2 && g.pieces[0].turn);
    assert(saveGame(&g) && loadGame(&g));
    step(&g,0,0);
    assert(g.pieces[0].state==CAPACITY-2 && g.pieces[0].turn);
    step(&g,BUILD_KEY,BUILD_KEY);
    g.cursor=(Point){x,y};
    step(&g,JET,JET);
    assert(!g.count && amount(x-HALF,y-HALF,GRID,GRID,WATER)==CAPACITY);
    g.tool=SPLITTER;
    int prior=g.sprayDelta;
    step(&g,FIRE,FIRE);
    assert(g.count==1 && g.pieces[0].kind==SPLITTER && g.sprayDelta==prior-CAPACITY);
    assert(!amount(x-HALF,y-HALF,GRID,GRID,WATER));
    puts("PASS rim bucket, partial tip, reload, removal and replacement balance");

    tank(6,4,ROCK,0);
    rect(796,100,GRID,250,AIR);
    assert(restorePiece(&g,(Piece){800,100,LAVA_SOURCE,1,0,0}));
    rect(796,195,GRID,5,WATER);
    for (int i=0;i<60;i++) step(&g,0,0);
    assert(!g.sprayDelta);
    g.pieces[0].state=0;
    assert(saveGame(&g) && loadGame(&g));
    for (int i=0;i<300;i++) step(&g,0,0);
    int cooled=amount(796,100,GRID,250,OBSIDIAN);
    assert(cooled && amount(796,100,GRID,250,WATER)+cooled==45);
    assert(cooled+amount(796,100,GRID,250,LAVA)==-g.sprayDelta);
    puts("PASS isolated offscreen lava, blocked outlets, bucket recovery, reload and exact mass");
}

int main(void) {
#ifdef __EMSCRIPTEN__
    assert(!mkdir("/save",0700));
#else
    const char *root=getenv("XDG_DATA_HOME");
    if (!root || !strstr(root,"/build/siltwake/saves.")) return 1;
#endif
    plumbing();
    spillways();
    discharge();
    dams();
    sprayedPlug();
    impacts();
    sleepingDams();
    remoteFalls();
    longChain();
    seams();
    remoteWheels();
    seal();
    puts("PASS discharge, taper, closed and pilot dams, safety and exact mass");
    return 0;
}
