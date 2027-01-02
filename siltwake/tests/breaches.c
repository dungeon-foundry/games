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
    g.count=0;
    memset(g.pieces,0,sizeof g.pieces);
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
    assert(restorePiece(&g,(Piece){300,100,SOURCE,0,0,.light=0}));
    assert(restorePiece(&g,(Piece){300,gate,GATE,1,0,.light=0}));
    assert(restorePiece(&g,(Piece){300,drain-2*GRID,ROTOR,0,0,.light=0}));
    assert(restorePiece(&g,(Piece){300,drain,DRAIN,0,0,.light=0}));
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
    int held=0;
    for (int j=0;j<GRID*GRID;j++) held+=g.contents[1].cell[j]==WATER;
    assert(held==GRID && amount(284,95,22,363,WATER)+held==347+g.sprayDelta);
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

static void wheelBalance(void) {
    // Displaced oil stays above the moving water in a sealed chamber.
    // Two separate runs on the right must also beat one on the left.
    for (int split=0;split<=1;split++) {
        tank(6,4,ROCK,0);
        rect(720,140,60,70,OIL);
        rect(754,166,1,8,WATER);
        if (split) {
            rect(754,166,1,4,OIL);
            rect(754,161,1,4,WATER);
            rect(746,166,1,8,WATER);
        }
        g.springs[0]=(Spring){745,154,0};
        assert(restorePiece(&g,(Piece){750,170,ROTOR,0,0,.light=0}));
        step(&g,0,0);
        assert(g.cell[166][754]==OIL && g.cell[174][754]==WATER);
        assert(g.motionCount==(split ? 3 : 1));
        assert(g.pieces[0].turn==63 && g.pieces[0].light==4);
        assert(g.mills[RIVERS].turn==63 && g.mills[RIVERS].light==4);
    }

    tank(6,4,ROCK,0);
    rect(720,140,60,70,AIR);
    rect(746,155,1,30,WATER);
    rect(754,155,1,30,LAVA);
    g.cell[154][754]=OIL;
    g.springs[0]=(Spring){745,154,0};
    assert(restorePiece(&g,(Piece){750,170,ROTOR,0,0,.light=0}));
    step(&g,0,0);
    assert(g.cell[155][754]==HOT_OIL && g.cell[185][754]==LAVA);
    assert(!g.pieces[0].turn && !g.pieces[0].light);
    assert(!g.mills[RIVERS].turn && !g.mills[RIVERS].light);
    assert(g.motionCount==1 && g.flows[0].x==746 && g.flows[0].dy==30);

    // A supported row can still spread into the last empty cell with
    // the pit paused. Only a working exit drives current and torque.
    for (int off=0;off<=1;off++) {
        tank(6,4,ROCK,0);
        rect(2,175,25,27,AIR);
        rect(3,201,24,1,WATER);
        g.cell[200][25]=WATER;
        g.rivers[1].drain=(Point){2,201};
        g.off[RIM_DRAIN+1]=off;
        assert(restorePiece(&g,(Piece){16,197,ROTOR,0,0,.light=0}));
        step(&g,0,0);
        assert(g.cell[201][2]==WATER && !g.jetCount);
        assert(g.motionCount==!off && !!g.pieces[0].turn==!off);
    }
    puts("PASS submerged and split falls, opposed ignition, separate water flow and switched side current");
}

static void remoteWheels(int m) {
    tank(6,4,ROCK,0);
    // Fill both flow lists before this offscreen fall and horizontal spill.
    g.tick=11;
    for (int j=0;j<3;j++) {
        rect(600,600+20*j,1000,10,WATER);
        rect(600,610+20*j,1000,1,AIR);
    }
    rect(700,150,100,100,AIR);
    rect(754,155,1,30,m);
    rect(720,201,34,1,m);
    rect(720,202,34,1,ROCK);
    g.cell[201][719]=ROCK;
    g.cell[200][720]=m;
    rect(754,201,1,10,m);
    // A natural wheel on the same fall must see the same uncapped torque.
    g.springs[0]=(Spring){745,154,0};
    assert(restorePiece(&g,(Piece){750,170,ROTOR,0,0,.light=0}));
    assert(restorePiece(&g,(Piece){739,201-HALF,ROTOR,0,0,.light=0}));
    assert(restorePiece(&g,(Piece){780,160,SOURCE,0,0,.light=0}));
    g.cell[160][784]=ROCK;
    step(&g,0,0);
    assert(g.motionCount==MOTION_FLOWS && g.flowCount==FLOWS);
    assert(g.pieces[0].turn==63 && g.pieces[1].turn==1);
    assert(g.mills[RIVERS].turn==63 && g.mills[RIVERS].light==4);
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
        g.seed=988003896u; // Original seed-42 drift sequence for this synthetic jet.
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
        assert(restorePiece(&g,(Piece){800,100,SOURCE,0,0,.light=0}));
        assert(restorePiece(&g,(Piece){800,120,SPLITTER,mode,0,.light=0}));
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
    assert(restorePiece(&g,(Piece){800,100,SOURCE,0,0,.light=0}));
    assert(restorePiece(&g,(Piece){800,120,BUCKET,0,0,.light=0}));
    assert(restorePiece(&g,(Piece){800,147,BUCKET,0,0,.light=0}));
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
    assert(restorePiece(&g,(Piece){x,y,BUCKET,CAPACITY,1,.light=0}));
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
    assert(!resolveBuild(&g,&(Piece){0},NULL));
    g.cursor.x-=GRID;
    step(&g,FIRE,FIRE);
    assert(g.count==1 && g.pieces[0].kind==SPLITTER && g.sprayDelta==prior-CAPACITY);
    assert(!amount(x-HALF,y-HALF,GRID,GRID,WATER));
    puts("PASS rim bucket, partial tip, reload, removal and replacement balance");

    tank(6,4,ROCK,0);
    rect(796,100,GRID,250,AIR);
    assert(restorePiece(&g,(Piece){800,100,LAVA_SOURCE,1,0,.light=0}));
    rect(796,195,GRID,5,WATER);
    for (int i=0;i<60;i++) step(&g,0,0);
    assert(!g.sprayDelta);
    g.pieces[0].state=0;
    assert(saveGame(&g) && loadGame(&g));
    for (int i=0;i<300;i++) {
        step(&g,0,0);
        if (i<160) assert(g.sprayDelta==-i-1);
    }
    int cooled=amount(796,100,GRID,250,OBSIDIAN);
    assert(cooled && amount(796,100,GRID,250,WATER)+cooled==45);
    assert(cooled+amount(796,100,GRID,250,LAVA)==-g.sprayDelta);
    int emitted=g.sprayDelta;
    g.cell[100][804]=ROCK;
    for (int t=0;t<60;t++) step(&g,0,0);
    assert(g.sprayDelta==emitted);
    puts("PASS isolated offscreen lava, blocked outlets, bucket recovery, reload and exact mass");
}

// A solid column can occupy the same pixels forever. Follow the leading
// edge of each real surge down all three drops, including after reload.
static void volcano(void) {
    for (int seed=0;seed<4;seed++) {
        dive(&g,seed);
        int x=g.home.x+17;
        g.off[WATER_HEAD]=1;
        g.pieces[0].state=1;
        // Isolate the volcano from the independent lake's steady supply.
        g.pieces[49].state=g.pieces[50].state=1;
        int volume=amount(x,2,94,92,LAVA);
        for (int near=0;near<2;near++) {
            if (near) {
                assert(relocate(&g,(Point){x+12,72}));
                assert(saveGame(&g) && loadGame(&g));
                volume=amount(x,2,94,92,LAVA);
            }
            for (int t=0;t<120;t++) step(&g,0,0);
            Point falls[]={{53,38},{47,44},{41,54},{34,65}};
            int fronts[4]={0};
            for (int t=0;t<480;t++) {
                int falling[4];
                for (int k=0;k<4;k++) {
                    int i=x+falls[k].x,j=falls[k].y;
                    falling[k]=g.cell[j][i]==LAVA && g.cell[j+1][i]==AIR;
                }
                step(&g,0,0);
                for (int k=0;k<4;k++) if (falling[k]) {
                    assert(g.cell[falls[k].y+1][x+falls[k].x]==LAVA);
                    fronts[k]++;
                }
                assert(amount(x,2,94,92,LAVA)==volume-g.sprayDelta);
            }
            printf("volcano seed %d %s, 480 ticks, %d cells, fronts %d/%d/%d/%d\n",
                   seed,near ? "near reload" : "far",volume,fronts[0],fronts[1],fronts[2],fronts[3]);
            for (int k=0;k<4;k++) assert(fronts[k]==30);
        }
        // Cut the last step with the real pickaxe. The falling column
        // now enters the cut instead of running to the old lip.
        assert(relocate(&g,(Point){x+38,57}));
        step(&g,DOWN|FIRE,DOWN|FIRE);
        for (int t=0;t<120;t++) step(&g,0,0);
        int diverted=0,old=0;
        for (int t=0;t<120;t++) {
            step(&g,0,0);
            diverted+=amount(x+35,64,7,1,LAVA);
            old+=g.cell[64][x+34]==LAVA;
        }
        printf("pickaxe cut, new/old occupancy %d/%d\n",diverted,old);
        assert(diverted && !old);
        assert(amount(x,2,94,92,LAVA)==volume-g.sprayDelta);
        assert(g.cell[37][x+53]==AIR);
        g.cell[37][x+53]=ROCK;
        for (int t=0;t<120;t++) step(&g,0,0);
        assert(!amount(x+46,44,2,4,LAVA) && amount(x,2,94,92,LAVA)==volume-g.sprayDelta);
    }
    puts("PASS volcano surges, reload, diversion, plugged vent and exact volume");
}

static void surfaceRiver(void) {
    // Mine beside the head, then drive a new chute through the bed. The
    // lower pool now keeps its water independently of the head.
    dive(&g,0);
    int x=g.home.x+17;
    for (int i=0;i<120;i++) step(&g,0,0);
    assert(relocate(&g,(Point){x-65,54}));
    step(&g,LEFT|BRACE|FIRE,FIRE);
    assert(g.hit.x);
    for (int i=0;i<60;i++) step(&g,0,0);
    assert(g.cell[60][x-67]==WATER);
    assert(relocate(&g,(Point){x-52,78}));
    for (int i=0;i<37;i++) step(&g,DOWN|FIRE,i ? 0 : FIRE);
    assert(relocate(&g,(Point){x,g.home.y}));
    for (int i=0;i<900;i++) step(&g,0,0);
    assert(g.cell[115][x-20]==WATER);
    assert(saveGame(&g) && loadGame(&g));
    int wet=0;
    for (int t=0;t<1200;t++) {
        step(&g,0,0);
        assert(g.cell[60][x-67]==WATER);
        wet+=amount(x-62,91,23,1,WATER);
    }
    assert(wet>=1200);
    g.cell[54][x-67]=ROCK;
    for (int t=0;t<90;t++) step(&g,0,0);
    assert(g.cell[60][x-67]==AIR);
    assert(relocate(&g,(Point){x-62,54}));
    step(&g,LEFT|BRACE|FIRE,FIRE);
    assert(g.hit.x && g.cell[55][x-67]==WATER);
    puts("PASS surface river, adjacent swing, independent pool, offscreen diversion, reload, plug and pickaxe restart");
}

static void wideSplitters(void) {
    for (int d=-1;d<=1;d++) {
        tank(6,4,ROCK,0);
        rect(760,90,81,240,AIR);
        g.mode=BUILD;
        g.tool=SPLITTER;
        g.cursor=(Point){800,120};
        step(&g,FIRE,FIRE);
        assert(g.count==1 && wideTray(g.pieces[0]));
        assert(amount(787,119,27,3,BUILT)==81);
        g.cursor.x+=d*GRID;
        int target=-1;
        assert(!resolveBuild(&g,&(Piece){0},&target) && target==0);
        step(&g,FIRE,FIRE);
        assert(!g.pieces[0].state);
        step(&g,BUILD_KEY,BUILD_KEY);
        int a=800+d*13;
        g.cell[118][a]=WATER;
        step(&g,0,0);
        assert(g.cell[123][791]==WATER && g.pieces[0].turn);
        assert(saveGame(&g) && loadGame(&g) && wideTray(g.pieces[0]));
        g.cell[118][a]=WATER;
        step(&g,0,0);
        assert(g.cell[123][809]==WATER && !g.pieces[0].turn);
        // Both uses the free port. With neither open, retain the input.
        g.cell[122][791]=ROCK;
        g.cell[118][a]=WATER;
        step(&g,0,0);
        assert(g.cell[123][809]==WATER);
        g.cell[122][809]=ROCK;
        g.cell[118][800]=WATER;
        step(&g,0,0);
        assert(g.cell[118][800]==WATER && amount(760,90,81,240,WATER)==4);
        assert(relocate(&g,(Point){800+d*GRID,112}));
        step(&g,UP|BRACE|FIRE,FIRE);
        assert(!g.pieces[0].state);
        for (int t=0;t<12;t++) step(&g,JET,0);
        assert(relocate(&g,(Point){800+d*GRID,112}));
        for (int t=0;t<24;t++) step(&g,DOWN|BRACE|FIRE,t ? 0 : FIRE);
        assert(g.pieces[0].state==TO_LEFT);
        step(&g,BUILD_KEY,BUILD_KEY);
        g.cursor=(Point){800+d*GRID,120};
        step(&g,JET,JET);
        assert(!g.count && !amount(787,119,27,3,BUILT));
    }
    // Send a single drop through two mirrored trays flush with either rim.
    for (int d=-1;d<=1;d+=2) {
        tank(6,4,ROCK,0);
        int x=d<0 ? 2+GRID+HALF : W-3-GRID-HALF;
        rect(x-13,100,27,120,AIR);
        g.mode=BUILD;
        g.tool=SPLITTER;
        g.cursor=(Point){x+d,120};
        assert(!resolveBuild(&g,&(Piece){0},NULL));
        g.cursor.x=x;
        step(&g,FIRE,FIRE);
        g.cursor.y+=GRID;
        step(&g,FIRE,FIRE);
        assert(g.count==2);
        g.pieces[0].state=d<0 ? TO_LEFT : TO_RIGHT;
        g.pieces[1].state=d<0 ? TO_RIGHT : TO_LEFT;
        step(&g,BUILD_KEY,BUILD_KEY);
        g.cell[118][x-13*d]=WATER;
        g.cell[122][x+GRID*d]=ROCK;
        step(&g,0,0);
        assert(g.cell[118][x-13*d]==WATER);
        g.cell[122][x+GRID*d]=AIR;
        for (int t=0;t<20;t++) step(&g,0,0);
        assert(amount(x-13,100,27,120,WATER)==1 && amount(x-GRID*d,132,1,50,WATER)==1);
    }
    // A compact v13 splitter touching a device on each side stays compact.
    tank(6,4,ROCK,0);
    rect(787,100,27,160,AIR);
    assert(restorePiece(&g,(Piece){791,120,STONE,0,0,.light=0}));
    assert(restorePiece(&g,(Piece){800,120,SPLITTER,TO_RIGHT,0,.light=0}));
    assert(restorePiece(&g,(Piece){809,120,STONE,0,0,.light=0}));
    assert(saveGame(&g) && loadGame(&g) && g.count==3 && !wideTray(g.pieces[1]));
    g.cell[118][800]=WATER;
    step(&g,0,0);
    assert(g.cell[123][804]==WATER);
    g.mode=BUILD;
    g.cursor=(Point){800,120};
    step(&g,JET,JET);
    g.tool=SPLITTER;
    assert(!resolveBuild(&g,&(Piece){0},NULL) && g.count==2);
    assert(amount(787,116,27,9,BUILT)==2*GRID*GRID);
    puts("PASS wide intake, both outlets, mirrored rim chains, back pressure, three targets, held pickaxe, tight v13 neighbors");
}

// Leave space for overflow on both sides. Count only water below the
// mouths as routed, and include every other drop in the mass balance.
static void springSplitter(void) {
    enum { TRAVEL=(118-102)+(150-123) }; // Spring to intake, then discharge to meter.
    for (int mode=BOTH;mode<=TO_RIGHT;mode++) {
        tank(6,4,ROCK,0);
        rect(760,90,81,120,AIR);
        assert(restorePiece(&g,(Piece){800,120,SPLITTER,mode,0,.light=WIDE_TRAY}));
        g.springs[0]=(Spring){800,102,FALL};
        int left=0,right=0;
        for (int t=-TRAVEL;t<FALL/3;t++) {
            step(&g,0,0);
            int l=amount(790,150,3,1,WATER),r=amount(808,150,3,1,WATER);
            assert(l+r==(t<0 ? 0 : 3));
            left+=l;
            right+=r;
            rect(790,150,3,1,AIR);
            rect(808,150,3,1,AIR);
            assert(left+right+amount(760,90,81,120,WATER)==(int)g.released);
        }
        assert(left==(mode==BOTH ? FALL/2 : mode==TO_LEFT ? FALL : 0));
        assert(left+right==FALL);
    }
    puts("PASS full offscreen spring through Both, Left and Right without overflow");
}

// Meter the discharge far below the buckets to keep the test channel open.
static void sustainedSource(void) {
    tank(6,4,ROCK,0);
    rect(787,96,27,200,AIR);
    assert(restorePiece(&g,(Piece){800,100,SOURCE,0,0,.light=0}));
    assert(restorePiece(&g,(Piece){800,118,SPLITTER,BOTH,0,.light=WIDE_TRAY}));
    assert(restorePiece(&g,(Piece){791,136,BUCKET,0,0,.light=0}));
    assert(restorePiece(&g,(Piece){809,136,BUCKET,0,0,.light=0}));
    int left=0,right=0;
    for (int t=0;t<24000;t++) {
        if (t==12000) assert(saveGame(&g) && loadGame(&g));
        step(&g,0,0);
        assert(g.sprayDelta==t%12000+1);
        left+=amount(787,200,13,1,WATER);
        right+=amount(800,200,14,1,WATER);
        rect(787,200,27,1,AIR);
    }
    int held=amount(787,96,27,104,WATER)+g.pieces[2].state+g.pieces[3].state;
    printf("24000 source ticks, discharged %d/%d, retained %d\n",left,right,held);
    assert(left+right+held==24000 && left>11800 && right>11800);
    g.cell[100][804]=ROCK;
    for (int t=0;t<90;t++) step(&g,0,0);
    assert(g.sprayDelta==12000);
    g.cell[100][804]=AIR;
    step(&g,0,0);
    assert(g.sprayDelta==12001);
    g.pieces[0].state=1;
    for (int t=0;t<90;t++) step(&g,0,0);
    assert(g.sprayDelta==12001);
    g.mode=BUILD;
    g.cursor=(Point){800,100};
    step(&g,JET,JET);
    assert(g.count==3);
    step(&g,BUILD_KEY,BUILD_KEY);
    for (int t=0;t<90;t++) step(&g,0,0);
    assert(g.sprayDelta==12001);
    puts("PASS continuous offscreen supply, wide splitter and bucket pair, reload, restart, off and removal");
}

static void removeDevice(int x,int y) {
    step(&g,BUILD_KEY,BUILD_KEY);
    g.cursor=(Point){x,y};
    step(&g,JET,JET);
    step(&g,BUILD_KEY,BUILD_KEY);
}

static void liquidDevices(void) {
    const int liquids[]={WATER,LAVA,OIL,HOT_OIL};
    for (int wide=0;wide<=1;wide++) for (int mode=BOTH;mode<=TO_RIGHT;mode++)
        for (int radius=0;radius<=wide;radius++) for (int k=0;k<4;k++) {
            tank(6,4,ROCK,0);
            int m=liquids[k],port=wide ? GRID : HALF;
            rect(781,100,39,60,AIR);
            assert(restorePiece(&g,(Piece){800,120,SPLITTER,mode,0,.light=wide}));
            int side=mode==TO_RIGHT ? port : -port;
            int width=2*radius+1;
            rect(800-radius,118,width,1,m);
            g.cell[122][800+side]=ROCK;
            step(&g,0,0);
            if (mode==BOTH) assert(amount(800-side-radius,123,width,1,m)==width);
            else {
                assert(amount(800-radius,118,width,1,m)==width);
                g.cell[122][800+side]=AIR;
                step(&g,0,0);
                assert(amount(800+side-radius,123,width,1,m)==width);
            }
            assert(amount(781,100,39,60,m)==width && !g.sprayDelta);
        }

    tank(6,4,ROCK,0);
    rect(780,100,40,60,AIR);
    assert(restorePiece(&g,(Piece){785,120,LAMP,0,0,.light=0}));
    assert(restorePiece(&g,(Piece){800,120,BUCKET,0,0,.light=0}));
    uint8_t input[CAPACITY];
    for (int j=0;j<CAPACITY;j++) input[j]=liquids[j%4];
    for (int j=0;j<CAPACITY;j+=GRID) {
        memcpy(g.cell[118]+796,input+j,GRID);
        step(&g,0,0);
        assert(g.pieces[1].state==j+GRID && !memcmp(g.contents[1].cell,input,j+GRID));
        assert(saveGame(&g) && loadGame(&g));
    }
    removeDevice(785,120); // Swap a full bucket into the vacated slot.
    rect(796,122,GRID,1,ROCK);
    g.cell[118][800]=OIL;
    step(&g,0,0);
    assert(g.pieces[0].turn && g.pieces[0].state==CAPACITY && g.cell[118][800]==OIL);
    g.cell[122][796]=g.cell[122][804]=AIR;
    step(&g,0,0);
    assert(g.cell[123][796]==WATER && g.cell[123][804]==LAVA);
    assert(saveGame(&g) && loadGame(&g));
    assert(g.pieces[0].turn && g.pieces[0].state==25 && !memcmp(g.contents[0].cell,input+2,25));
    removeDevice(800,120);
    for (int j=0;j<25;j++) assert(g.cell[121-j/GRID][796+j%GRID]==input[j+2]);
    assert(!g.count && !g.sprayDelta);

    // One press shuts a flooded channel, even with no displacement space.
    // Removal restores the exact footprint. Opening resumes normal cooling.
    tank(6,4,ROCK,0);
    rect(796,116,GRID,GRID,AIR);
    rect(797,109,7,7,AIR);
    assert(restorePiece(&g,(Piece){800,120,GATE,1,0,.light=0}));
    assert(relocate(&g,(Point){800,112}));
    uint8_t full[GRID*GRID];
    for (int j=0;j<GRID*GRID;j++) g.cell[116+j/GRID][796+j%GRID]=full[j]=liquids[j%4];
    step(&g,DOWN|FIRE,FIRE);
    assert(!g.pieces[0].state && !g.sprayDelta && !memcmp(g.contents[0].cell,full,sizeof full));
    assert(amount(796,116,GRID,GRID,BUILT)==GRID*GRID);
    assert(saveGame(&g) && loadGame(&g) && !memcmp(g.contents[0].cell,full,sizeof full));
    removeDevice(800,120);
    for (int j=0;j<GRID*GRID;j++) assert(g.cell[116+j/GRID][796+j%GRID]==full[j]);
    assert(loadGame(&g));
    step(&g,DOWN|FIRE,FIRE);
    int cooled=amount(796,116,GRID,GRID,OBSIDIAN);
    assert(g.pieces[0].state && cooled>0);
    assert(amount(796,116,GRID,GRID,WATER)+cooled==21 && amount(796,116,GRID,GRID,LAVA)+cooled==20);
    assert(amount(796,116,GRID,GRID,OIL)+amount(796,116,GRID,GRID,HOT_OIL)==40);
    puts("PASS four liquids, compact and wide routing, full and partial mixed bucket, flooded gate, cooling and reload");
}

static void sinks(void) {
    tank(6,4,ROCK,0);
    g.rivers[0]=(River){{310,180},{500,H-3},0};
    g.off[RIVER_HEAD]=1;
    assert(restorePiece(&g,(Piece){800,120,DRAIN,0,0,.light=0}));
    for (int k=0;k<4;k++) {
        int m=(int[]){WATER,LAVA,OIL,HOT_OIL}[k];
        g.cell[120][800]=g.cell[H-3][500]=m;
        g.cell[120][801]=g.cell[H-3][501]=RUBBLE;
        assert(draining(&g,0,500,H-3)==m);
        step(&g,0,0);
        assert(g.cell[120][800]==AIR && g.cell[H-3][500]==AIR);
        assert(g.cell[120][801]==RUBBLE && g.cell[H-3][501]==RUBBLE);
        assert(g.rivers[0].drained==(unsigned)k+1 && g.sprayDelta==g.riverDelta);
    }
    assert(!g.sprayDelta && !g.riverDelta);
    puts("PASS both drain types consume all four liquids without replacing solids or returning drops");
}

static void valves(void) {
    for (int k=0;k<VALVES;k++) {
        dive(&g,42);
        Piece p=swingPiece(&g,g.count+k);
        int vertical=k==RIM_DRAIN,dir=vertical ? DOWN : k==VOLCANO ? RIGHT : LEFT;
        Point stand={p.x+(vertical ? 0 : dir==LEFT ? 9 : -9),p.y-(vertical ? 9 : 0)};
        assert(relocate(&g,stand));
        step(&g,BRACE|dir|FIRE,FIRE);
        assert(g.off[k] && g.hit.x==p.x && g.hit.y==p.y);
        for (int t=0;t<25;t++) step(&g,BRACE|dir|FIRE,0);
        assert(g.off[k] && saveGame(&g) && loadGame(&g) && g.off[k]);
        if (k<RIM_DRAIN) {
            assert(!liquid(g.cell[p.y][p.x]));
            assert(relocate(&g,stand));
            step(&g,BRACE|dir|FIRE,FIRE);
            assert(!g.off[k]);
            for (int t=0;t<10;t++) step(&g,0,0);
            assert(liquid(g.cell[p.y+1][p.x]));
        } else {
            int i=k-RIM_DRAIN;
            assert(!g.rivers[i].drained && !draining(&g,i,p.x,p.y));
            removeDevice(p.x+(i ? HALF : 0),p.y-(i ? 0 : HALF));
            assert(!g.rivers[i].drain.x && saveGame(&g) && loadGame(&g) && !g.rivers[i].drain.x);
            for (int t=0;t<120;t++) step(&g,0,0);
            assert(!g.rivers[i].drained && g.cell[p.y][p.x]==WATER);
        }
    }
    for (int k=0;k<2;k++) {
        dive(&g,42);
        int x=g.home.x+17;
        int generated=g.count;
        assert(generated==51 && g.pieces[k].kind==DRAIN);
        for (int t=0;t<1200;t++) step(&g,0,0);
        assert(amount(x-35,110,31,6,WATER)==186 && amount(x+17,77,18,6,LAVA)==108);
        Piece p=g.pieces[k];
        int m=k ? LAVA : WATER;
        int n=amount(x-80,2,170,116,m);
        assert(relocate(&g,(Point){p.x-9,p.y}));
        step(&g,BRACE|RIGHT|FIRE,FIRE);
        assert(g.pieces[k].state && saveGame(&g) && loadGame(&g) && g.pieces[k].state);
        for (int t=0;t<60;t++) step(&g,0,0);
        assert(amount(x-80,2,170,116,m)>n+35);
        removeDevice(p.x,p.y);
        assert(saveGame(&g) && loadGame(&g) && g.count==generated-1);
        for (int t=0;t<60;t++) step(&g,0,0);
        assert(amount(x-80,2,170,116,m)>n+80);
    }
    puts("PASS four independent heads, held swing, switched and removed rim and surface drains, sustained overflow");
}

// Use real swings from clear approaches, then leave while the works run.
// The terrain and all device states come from dive, including the feeds.
static Piece *deviceAt(int row,int kind,int x) {
    for (int i=2;i<g.count;i++) {
        Piece *p=&g.pieces[i];
        if (p->y/DY==row && p->kind==kind && (!x || p->x==x) &&
            (kind!=LAMP || abs(p->x-W/2)>DX/4)) return p;
    }
    abort();
}

static Piece *device(int row,int kind) {
    return deviceAt(row,kind,0);
}

static void idle(int ticks) {
    for (int t=0;t<ticks;t++) step(&g,0,0);
}

static void operate(Piece *p,int dx,int dy) {
    int x=p->x+dx,y=p->y+dy,state=p->state;
    assert(clear(&g,x,y) && relocate(&g,(Point){x,y}));
    int aim=dx<0 ? RIGHT : dx>0 ? LEFT : dy<0 ? DOWN : UP;
    step(&g,BRACE|aim|FIRE,FIRE);
    assert(p->state!=state && g.hit.x==p->x && g.hit.y==p->y);
    assert(relocate(&g,g.home));
    idle(SWING);
}

static void waterworks(void) {
    for (unsigned i=1;i<=8;i++) {
        unsigned seed=i*2654435761u;
        dive(&g,seed);
        idle(180);
        for (int k=2;k<g.count;k++) {
            Piece p=g.pieces[k];
            if (p.kind==ROTOR) assert(!p.light && !p.turn);
            if (p.kind==BUCKET || p.kind==GATE) assert(!p.state);
        }
        assert(relocate(&g,(Point){g.home.x+17,g.home.y}));
        int x=px(&g),y=py(&g);
        int pond=amount(x-53,y+4,50,10,WATER);
        saved=g;
        for (int t=0;t<90;t++) step(&g,DOWN|FIRE,t ? 0 : FIRE);
        Piece mill=g.pieces[2];
        assert(py(&g)>y+50 && mill.kind==ROTOR && mill.light && mill.turn);
        assert(relocate(&g,(Point){mill.x+16,mill.y}));
        idle(SWING);
        step(&g,BRACE|LEFT|FIRE,FIRE);
        assert(g.count==saved.count-1 && g.pieces[2].kind!=ROTOR);
        g=saved;
        step(&g,DOWN|FIRE,FIRE);
        idle(40);
        assert(py(&g)>y+12 && g.pieces[2].light && g.pieces[2].turn);
        assert(amount(x-53,y+4,50,10,WATER)<pond);

        Piece *gate=device(5,GATE);
        x=gate->x; y=gate->y;
        assert(!amount(x-16,y+5,33,20,WATER));
        operate(gate,0,10);
        idle(13);
        assert(amount(x-10,y+5,21,19,WATER)>20);
        idle(260);
        assert(!amount(x-22,y-20,45,15,WATER));

        Piece *split=device(3,SPLITTER);
        Piece *left=deviceAt(3,ROTOR,split->x-16),*right=deviceAt(3,ROTOR,split->x+16);
        operate(split,0,-9);
        operate(device(3,SOURCE),-10,0);
        idle(75);
        assert(left->light && !right->light);
        operate(split,0,-9);
        idle(110);
        assert(!left->light && right->light);

        Piece *top=device(7,BUCKET);
        operate(deviceAt(7,SOURCE,top->x-HALF),-10,0);
        int tips[3]={0};
        for (int t=1;t<=155;t++) {
            step(&g,0,0);
            for (int b=0;b<3;b++)
                if (!tips[b] && top[b].turn) tips[b]=t;
            if (t==54) {
                saved=g;
                assert(saveGame(&g) && loadGame(&g));
                assert(!memcmp(g.cell,saved.cell,sizeof g.cell));
                assert(!memcmp(g.pieces,saved.pieces,g.count*sizeof(Piece)));
            }
        }
        assert(tips[0] && tips[0]<tips[1] && tips[1]<tips[2]);

        split=device(7,SPLITTER);
        x=split->x; y=split->y;
        operate(deviceAt(7,SOURCE,x-HALF),-10,0);
        idle(65);
        assert(device(7,ROTOR)->light && !amount(x,y+20,40,30,OBSIDIAN));
        operate(split,0,-9);
        idle(70);
        assert(g.vents[0].life && amount(x,y+20,40,30,OBSIDIAN)>10);
        operate(device(10,LAVA_SOURCE),-10,0);
        idle(1200);
        int crust=amount(x,y+20,40,30,OBSIDIAN);
        assert(crust>300 && crust+amount(x,y+20,40,30,LAVA)==31*12);
        assert(device(10,ROTOR)->light);
        // No backing up once the lava bed is solid, even with all
        // four generated feeds running well outside the viewport.
        int level=amount(x-45,y-12,92,70,WATER);
        idle(900);
        assert(abs(amount(x-45,y-12,92,70,WATER)-level)<3);
        assert(amount(top->x-8,top->y-12,17,60,WATER)<100);
        for (int row=8;row<=10;row+=2) {
            Piece *lamp=device(row,LAMP);
            int roof=row*DY+51,a=lamp->x-(row==8 ? 24 : 1);
            assert(relocate(&g,(Point){a,roof-4}));
            idle(16);
            assert(py(&g)==roof-4);
            for (int t=0;t<70;t++) step(&g,DOWN|FIRE,0);
            assert(py(&g)>roof+20);
        }
    }
    puts("PASS eight generated mill breaches, gates, both wheel routes, bucket cascades, steam, overflow and buried lakes");
}

enum { STERN_INDEX=43 };

static void deckContact(void) {
    assert(g.grounded && clear(&g,px(&g),py(&g)));
    int contact=0;
    for (int i=-2;i<=2;i++) contact|=g.cell[py(&g)+4][px(&g)+i]==BUILT;
    assert(contact && abs(px(&g)-g.pieces[STERN_INDEX].x)<=HALF+2);
}

static void launch(void) {
    const int wait[]={0,1,2,46,95,201,450,901,1802,3600,7201,10802};
    enum { RUNS=sizeof wait/sizeof wait[0] };
    _Static_assert(RUNS>=12,"retain at least twelve launch delays");
    for (int live=0;live<=1;live++) for (unsigned i=0;i<RUNS;i++) {
        dive(&g,i*2654435761u);
        int x=px(&g),y=py(&g),left=g.pieces[42].x-216;
        int water=amount(left,2,292,184,WATER);
        assert(water==9837 && !atHome(&g) && g.count==51);
        if (live) idle(wait[i]);
        else {
            // Isolate exact source/drain accounting for checkpoint runs.
            g.off[WATER_HEAD]=g.off[VOLCANO]=1;
            g.pieces[0].state=g.pieces[1].state=1;
            idle(i ? 21*i : 3600);
            assert(amount(left,2,292,184,WATER)==water+g.sprayDelta);
        }
        assert(px(&g)==x && py(&g)==y && g.grounded && !g.wet);
        water+=g.sprayDelta;
        if (!live) assert(saveGame(&g) && loadGame(&g));
        step(&g,FIRE,FIRE);
        assert(g.pieces[42].state);
        int tipped=0,wet=0,deepest=0,impact=0,reloaded=0;
        Point last=camera(&g);
        for (int t=0;t<1350;t++) {
            Piece stern=g.pieces[STERN_INDEX],bow=g.pieces[STERN_INDEX+4];
            if (!live && (t==350 || t==700 || (!reloaded && stern.motion.fall<0))) {
                if (stern.motion.fall<0) reloaded=1;
                water+=g.sprayDelta;
                saved=g;
                assert(saveGame(&g) && loadGame(&g));
                assert(!memcmp(saved.pieces,g.pieces,sizeof g.pieces));
                assert(!memcmp(saved.cell,g.cell,sizeof g.cell));
                assert(px(&g)==px(&saved) && py(&g)==py(&saved));
                last=camera(&g);
            }
            step(&g,0,0);
            deckContact();
            Point cam=camera(&g);
            assert(abs(cam.x-last.x)<=4 && abs(cam.y-last.y)<=5);
            last=cam;
            tipped|=bow.y>=stern.y+6 && px(&g)<x-95;
            if (py(&g)>deepest) deepest=py(&g);
            wet+=g.wet && py(&g)>120;
            if (!impact && stern.motion.fall<0) {
                assert(px(&g)<x-100);
                impact=t;
            }
            for (int k=0;k<6;k++) {
                Piece p=g.pieces[STERN_INDEX+k];
                Point center=plankCell(g.pieces[STERN_INDEX],-(k==5 ? 4 : k)*GRID,k==5 ? -GRID : 0);
                assert(p.kind==WOOD && p.x==center.x && p.y==center.y);
                for (int u=-HALF;u<=HALF;u++) for (int v=-HALF;v<=HALF;v++) {
                    Point q=plankCell(p,u,v);
                    assert(g.cell[q.y][q.x]==BUILT);
                }
            }
            if (!live) assert(amount(left,2,292,184,WATER)==water+g.sprayDelta);
        }
        printf("launch %u, wait %d, impact %d, depth %d, wet %d, dry %d, pitch %d\n",
               i,live ? wait[i] : -1,impact,deepest,wet,!g.wet,g.pieces[STERN_INDEX].motion.pitch);
        assert(tipped && (live || reloaded) && impact && deepest>=150 && wet>5 && wet<240);
        assert(py(&g)>120 && py(&g)<150 && !g.wet);
        assert(abs(g.pieces[STERN_INDEX].motion.pitch)<=2);
        // A dry rider can still be parked against the shaft. Keep the
        // controls released for a full minute after splashdown.
        int gate=g.pieces[42].x;
        for (int t=1350;t<impact+3600;t++) {
            idle(1);
            deckContact();
            if (!live) assert(amount(left,2,292,184,WATER)==water+g.sprayDelta);
            Piece stern=g.pieces[STERN_INDEX],bow=g.pieces[STERN_INDEX+4];
            assert(stern.x+HALF<gate);
            if (t>=impact+1800) {
                assert(bow.x-HALF>gate-150 && !g.wet);
                assert(py(&g)>120 && py(&g)<150 && abs(stern.motion.pitch)<=2);
            }
        }
        // The delayed ride can stop under a low ceiling. Walk back,
        // boost over the raised plank, then swim to the diagonal exit.
        if (live && wait[i]==2) {
            for (int t=0;t<180;t++) {
                int boost=t>=45 && t<60;
                step(&g,LEFT|(boost ? JET : 0),t==45 ? JET : 0);
            }
            assert(px(&g)<gate-90);
            for (int t=0;t<310;t++) {
                int a=px(&g)-gate;
                int height=a< -115 ? 121 : a< -62 ? 100+(-62-a)*21/53 : 102;
                step(&g,RIGHT|(py(&g)>height+3 ? JET : 0),0);
            }
            assert(px(&g)>gate+24 && py(&g)>=96 && py(&g)<110);
        }
    }
}

// With the same controls and no head of water there is no launch.
// Mirror a custom five-piece raft over a dry drop, then repair it at pitch.
static void changedFlow(void) {
    dive(&g,42);
    int x=g.pieces[42].x;
    rect(x+5,34,65,9,AIR);
    g.pieces[49].state=1;
    step(&g,FIRE,FIRE);
    idle(1000);
    assert(g.pieces[42].state && px(&g)==x-14 && py(&g)==33);
    assert(!g.pieces[43].motion.pitch && !g.pieces[43].motion.drift);
    for (int d=-1;d<=1;d+=2) {
        rockWorld();
        memset(g.vines,0,sizeof g.vines);
        rect(180,120,161,140,AIR);
        rect(d>0 ? 180 : 255,185,86,75,WATER);
        assert(relocate(&g,(Point){210,145}));
        for (int k=-2;k<=2;k++)
            assert(restorePiece(&g,(Piece){.x=260+k*GRID,.y=180,.kind=WOOD}));
        int water=amount(180,120,161,140,WATER);
        for (int t=0;t<60 && abs(g.pieces[2].motion.pitch)<4;t++) idle(1);
        Piece mid=g.pieces[2];
        assert(d*mid.motion.pitch>=4 && amount(180,120,161,140,WATER)==water);
        step(&g,BUILD_KEY,BUILD_KEY);
        step(&g,BRACE,BRACE);
        assert(g.tool==WOOD);
        for (int t=0;t<40;t++) {
            int dx=mid.x-g.cursor.x,dy=mid.y-g.cursor.y;
            if (abs(dx)<=1 && abs(dy)<=1) break;
            int key=(dx>1 ? RIGHT : dx< -1 ? LEFT : 0)|(dy>1 ? DOWN : dy< -1 ? UP : 0);
            step(&g,key,key);
        }
        Piece p;
        int slot;
        assert(!resolveBuild(&g,&p,&slot) && slot==2);
        step(&g,JET,JET);
        assert(g.count==4 && amount(180,120,161,140,BUILT)==4*GRID*GRID);
        assert(resolveBuild(&g,&p,&slot) && p.motion.pitch==mid.motion.pitch);
        assert(p.x==mid.x && p.y==mid.y);
        step(&g,FIRE,FIRE);
        assert(g.count==5 && amount(180,120,161,140,BUILT)==5*GRID*GRID);
        step(&g,BUILD_KEY,BUILD_KEY);
        assert(saveGame(&g) && loadGame(&g) && g.pieces[4].motion.pitch==mid.motion.pitch);
    }
    puts("PASS empty dam, opposite torque from mirrored pools, tilted split and repair");
}

// Mirror the pool and sweep every supply width that fits beneath the
// raised outer plank. Settle takes the eastern drop in both pools.
static void lakeCurrent(void) {
    enum { DRAW, STILL, BLOCKED, BRANCH, OVERHANG, PAIRED, WET_EDGE, GAP, FLAT, LEVEL, LOW, CLEAR, WIDE, OUTLET };
    for (int d=-1;d<=1;d+=2) for (int test=DRAW;test<=OUTLET;test++)
    for (int width=1;width<=(test==WET_EDGE ? GRID : 1);width++) {
        rockWorld();
        rect(200,150,101,35,AIR);
        rect(200,185,101,32,WATER);
        int lip=250+51*d;
        g.cell[185][lip]=g.cell[185][lip+d]=AIR;
        rect(lip+d,186,1,17,WATER);
        g.cell[203][lip+d]=AIR;
        int feed=250+28*d,x=250,y=180,r=1;
        if (test==BRANCH) { feed=250-46*d; x-=20*d; }
        if (test==OVERHANG) feed=250-18*d;
        int stepped=test==WET_EDGE || test==GAP;
        int drops=width;
        if (test==GAP) drops=3;
        if (test==PAIRED) { feed=250-22*d; drops=2; }
        if (stepped) feed=250-13*d;
        int branch=test>=BRANCH && test<=GAP;
        if (branch) { y-=GRID+stepped; r=2; }
        if (test>=FLAT && test<=CLEAR) { feed=250-28*d; r=2; }
        // A level low passage stays navigable. A descending bank must
        // leave a plank of headroom at the end of the coasting reserve.
        if (test==LEVEL) rect(200,150,101,18,ROCK);
        if (test==LOW || test==CLEAR) rect(d>0 ? 280 : 200,150,21,test==LOW ? 18 : 17,ROCK);
        if (test==WIDE) { feed=250-48*d; x-=12*d; r=3; }
        if (test==OUTLET) { feed=250-28*d; x+=18*d; r=2; }
        if (test!=STILL) for (int i=0;i<drops;i++) g.cell[184][feed+i*d]=WATER;
        if (test==GAP) g.cell[184][feed+d]=AIR;
        if (test==BLOCKED) g.cell[185][250+20*d]=ROCK;
        for (int k=-r;k<=r;k++)
            assert(restorePiece(&g,(Piece){.x=x+k*GRID,.y=y,.kind=WOOD}));
        // Both deck ends are dry. Lift the outer two lower planks
        // one cell to hold the supply along the wet edge.
        if (branch) for (int k=-1;k<=1;k++) {
            int bottom=stepped && k ? 179 : 180;
            assert(restorePiece(&g,(Piece){.x=x+k*GRID,.y=bottom,.kind=WOOD}));
        }
        assert(relocate(&g,(Point){x,y-8}));
        int water=amount(198,150,105,68,WATER);
        g.tick=2;
        idle(1);
        int spill=0;
        for (int i=0;i<g.motionCount;i++) {
            Flow f=g.flows[i];
            if (f.y==185 && f.dx*d>0) {
                if (test>=BRANCH) assert(f.x==feed+(d>0 ? drops-1 : 0) && f.x+f.dx==lip-d);
                spill++;
            }
        }
        assert(!!spill==(test!=STILL));
        int move=test!=STILL && test!=BLOCKED && test!=LOW && test!=OUTLET;
        // A gap cannot extend the chosen drop back to the tail. The
        // opposite spill already starts at the tail and crosses the deck.
        if (test==GAP && d>0) move=0;
        assert(g.pieces[r].x==x+move*d && px(&g)==g.pieces[r].x);
        assert(g.grounded && amount(198,150,105,68,WATER)==water);
    }
    puts("PASS mirrored deep lake draw, stopped, screened, branched and wide hull currents and outlet clearance");
}

static void partition(void) {
    for (int open=0;open<=1;open++) {
        rockWorld();
        rect(200,158,90,27,AIR);
        rect(200,185,90,1,WATER);
        rect(200,187,90,1,WATER);
        rect(290,187,1,16,WATER);
        rect(290,203,1,1,AIR);
        g.cell[186][200]=WATER;
        if (open) g.cell[186][250]=WATER;
        assert(restorePiece(&g,(Piece){.x=250,.y=180,.kind=WOOD}));
        assert(relocate(&g,(Point){210,165}));
        g.tick=2;
        idle(1);
        int spill=0;
        for (int j=0;j<g.motionCount;j++) {
            Flow f=g.flows[j];
            if (f.y==187 && f.x<=250 && f.x+f.dx>250) spill++;
        }
        assert(spill && g.cell[185][250]==WATER);
        assert(g.pieces[0].x==250+open && g.pieces[0].y==180);
    }
    // A spill beginning under the edge must connect to the sampled water.
    for (int feed=252;feed<=254;feed+=2) for (int open=0;open<=1;open++) {
        rockWorld();
        rect(200,158,90,27,AIR);
        rect(200,185,90,1,WATER);
        rect(250,187,40,1,WATER);
        rect(290,187,1,16,WATER);
        g.cell[203][290]=AIR;
        g.cell[186][250]=g.cell[186][feed]=WATER;
        if (!open) g.cell[187][251]=ROCK;
        assert(restorePiece(&g,(Piece){.x=250,.y=180,.kind=WOOD}));
        assert(relocate(&g,(Point){210,165}));
        g.tick=2;
        idle(1);
        int spill=0;
        for (int j=0;j<g.motionCount;j++) {
            Flow f=g.flows[j];
            if (f.y==187 && f.x==feed && f.dx>0) spill++;
        }
        assert(spill && g.cell[187][250]==WATER && g.cell[186][250]==WATER);
        assert(g.pieces[0].x==250+open && g.pieces[0].y==180);
    }
    puts("PASS isolated lower current, continuous contact and offset spills");
}

static void repair(void) {
    rockWorld();
    int x=g.home.x+17,y=g.home.y-1;
    rect(x-50,y-35,100,70,AIR);
    assert(relocate(&g,(Point){x-30,y}));
    const Point offsets[]={{-5,0},{13,0},{0,-9}};
    for (int i=0;i<3;i++)
        assert(restorePiece(&g,(Piece){.x=x+offsets[i].x,.y=y+offsets[i].y,.kind=WOOD}));
    step(&g,BUILD_KEY,BUILD_KEY);
    g.cursor=(Point){x,y};
    g.tool=WOOD;
    for (int pass=0;pass<2;pass++) {
#ifdef __EMSCRIPTEN__
        if (pass) {
            Point cam=camera(&g);
            assert(pointBuild(&g,cam.x+2*x+1,cam.y+2*y+1,0));
            assert(g.pinned && g.pointed.x==x && g.pointed.y==y);
        }
#endif
        int k;
        Piece p;
        assert(resolveBuild(&g,&p,&k) && p.x==x+4 && p.y==y && k==-1);
        step(&g,FIRE,FIRE);
        assert(g.count==4 && g.pieces[3].x==p.x && g.pieces[3].y==p.y);
        assert(!resolveBuild(&g,&(Piece){0},&k) && k==3);
        step(&g,0,0);
        step(&g,JET,JET);
        assert(g.count==3 && g.cell[y][x]==AIR);
        step(&g,0,0);
    }
    puts("PASS offset repair, legal preview, placement and removal at the seam");
}

static void submergedDeck(int x,int n) {
    rockWorld();
    rect(60,120,15,12,AIR);
    assert(relocate(&g,(Point){67,126}));
    rect(x-10,130,n*GRID+20,90,WATER);
    rect(x,176,n*GRID,GRID,AIR);
    for (int i=0;i<n;i++)
        assert(restorePiece(&g,(Piece){.x=x+HALF+i*GRID,.y=180,.kind=WOOD}));
}

static void wetRider(void) {
    for (int held=0;held<=1;held++) for (int jet=0;jet<=1;jet++) {
        submergedDeck(246,2);
        if (held) g.cell[175][246]=ROCK;
        assert(relocate(&g,(Point){255,172}));
        for (int i=1;i<=5;i++) {
            idle(1);
            assert(g.wet && g.grounded && py(&g)+8==g.pieces[0].y);
            assert(g.pieces[0].y==(held ? 180 : 180-i));
        }
        step(&g,jet ? JET : UP,0);
        assert(g.vy<0 && py(&g)+8<g.pieces[0].y && !g.grounded);
    }
    submergedDeck(246,2);
    assert(relocate(&g,(Point){255,155}));
    idle(1);
    assert(g.wet && g.vy<0 && !g.grounded);
    // Launch immediately through the splash at the second drop.
    dive(&g,4*2654435761u);
    for (int i=0;i<500;i++) {
        step(&g,i ? 0 : FIRE,i ? 0 : FIRE);
        deckContact();
    }
    puts("PASS wet deck contact, swim and boost off, free swim and launch splash");
}

static void wetTurns(void) {
    // The attempted rotation sweeps into a trapped strip of water.
    // Translating one cell without turning is legal and must still run.
    rockWorld();
    rect(190,120,125,120,AIR);
    assert(relocate(&g,(Point){210,150}));
    for (int i=-2;i<=2;i++)
        assert(restorePiece(&g,(Piece){.x=250+i*GRID,.y=180,.kind=WOOD,.motion={.spin=60,.drift=96}}));
    rect(266,185,8,1,WATER);
    rect(266,186,8,1,ROCK);
    g.cell[185][265]=g.cell[185][274]=ROCK;
    g.tick=5;
    idle(1);
    assert(g.pieces[2].x==251 && !g.pieces[2].motion.pitch);
    assert(amount(266,185,8,1,WATER)==8 && amount(229,176,45,9,BUILT)==405);

    // A wet top and bottom alone do not form a continuous pool.
    for (int pool=0;pool<=1;pool++) {
        rockWorld();
        rect(190,120,125,120,AIR);
        assert(relocate(&g,(Point){210,150}));
        Piece p={.x=250,.y=180,.kind=WOOD,.motion={.pitch=8}};
        assert(restorePiece(&g,p));
        for (int x=240;x<=260;x++) {
            int y=170;
            while (y<190 && g.cell[y][x]!=BUILT) y++;
            if (y==190) continue;
            if (x>=248 && x<=252) g.cell[y-1][x]=WATER;
            while (g.cell[y][x]==BUILT) y++;
            rect(x,y,1,205-y,WATER);
        }
        if (pool) for (int y=150;y<220;y++) for (int x=210;x<290;x++)
            if (g.cell[y][x]==AIR) g.cell[y][x]=WATER;
        int water=amount(190,120,125,120,WATER);
        // Sample this exact contact pattern before the upper drops spread.
        for (int y=120;y<240;y++) g.left[y]=W;
        idle(1);
        assert(g.pieces[0].y==180-pool && amount(190,120,125,120,WATER)==water);
    }
    puts("PASS failed wet turn retries translation, isolated drips and connected tilted lift");
}

// Two isolated rows in a hold must not consume the search budget
// before the submerged end gets a turn, in either direction.
static void trappedLayer(int n,int wall,int dir,int lake) {
    rockWorld();
    rect(50,150,W-100,200,AIR);
    assert(relocate(&g,(Point){90,160}));
    Piece root={.x=dir>0 ? 90 : W-90,.y=220,.kind=WOOD,.motion={.pitch=dir}};
    for (int i=0;i<n;i++) for (int j=0;j<=(i==0 || i==wall);j++) {
        Piece p=root;
        p.motion.u=dir*i*GRID;
        p.motion.v=-j*GRID;
        Point q=plankCell(root,p.motion.u,p.motion.v);
        p.x=q.x; p.y=q.y;
        assert(restorePiece(&g,p));
    }
    for (int u=-HALF;u<n*GRID+25;u++) {
        int exposed=lake && u>wall*GRID+HALF;
        int hold=u>HALF && u<wall*GRID-HALF;
        for (int v=-HALF-3;v<=20;v++) {
            if (v<=HALF && !exposed && !(hold && v>=-HALF-2 && v< -HALF)) continue;
            Point q=plankCell(root,dir*u,v);
            if (g.cell[q.y][q.x]==AIR) g.cell[q.y][q.x]=WATER;
        }
    }
    // Start asleep so the only wake in this room is an actual move.
    for (int y=150;y<350;y++) {
        g.left[y]=W;
        g.right[y]=g.active[y]=0;
    }
    int water=amount(50,150,W-100,200,WATER);
    saved=g;
    idle(1);
    assert(g.pieces[0].y==root.y-lake);
    assert(amount(50,150,W-100,200,WATER)==water);
    assert(amount(50,150,W-100,200,BUILT)==(n+2)*GRID*GRID);
    assert(!!g.active[root.y]==lake);
    if (!lake) assert(!memcmp(g.cell,saved.cell,sizeof g.cell));
}

static void immersion(void) {
    for (int d=-1;d<=1;d+=2) for (int lake=0;lake<=1;lake++) {
        trappedLayer(7,4,d,lake);
        trappedLayer(7,5,d,lake);
        trappedLayer(200,198,d,lake);
    }
    puts("PASS mirrored short and long tilted holds, connected lift, mass and idle wake");
    // At 200 planks the two wet layers exceed the entire search queue.
    for (int trial=0;trial<6;trial++) {
        int n=trial==5 ? 200 : 2,x=n==2 ? 246 : 108;
        submergedDeck(x,n);
        if (trial<2) g.cell[180][trial ? 264 : 245]=ROCK;
        else if (trial<4) rect(trial==2 ? 245 : 264,130,1,90,ROCK);
        int water=amount(x-10,130,n*GRID+20,90,WATER);
        for (int t=1;t<=12;t++) {
            idle(1);
            for (int i=0;i<n;i++)
                assert(g.pieces[i].x==x+HALF+i*GRID && g.pieces[i].y==180-t);
            assert(amount(x,176-t,n*GRID,GRID,BUILT)==n*GRID*GRID);
            assert(amount(x-10,130,n*GRID+20,90,WATER)==water);
        }
    }

    // Only the right side is wet. A partition under the deck leaves
    // support at the edge, unless a shelf also isolates the side pool.
    for (int sealed=0;sealed<=1;sealed++) {
        submergedDeck(246,2);
        rect(236,130,38,46,AIR);
        rect(245,130,1,90,ROCK);
        rect(257,185,1,35,ROCK);
        rect(264,176,10,4,OIL);
        if (sealed) rect(264,185,10,1,ROCK);
        int water=amount(246,130,28,90,WATER);
        idle(1);
        assert(g.pieces[0].y==179+sealed && g.pieces[1].y==179+sealed);
        assert(amount(246,130,28,90,WATER)==water && amount(246,130,28,90,OIL)==40);
        if (sealed) assert(amount(264,176,10,9,WATER)==50);
    }
    // Genuine immersion cannot force a trapped pocket through the deck.
    submergedDeck(246,2);
    rect(245,174,20,2,ROCK);
    rect(246,175,18,1,OIL);
    saved=g;
    idle(1);
    assert(g.pieces[0].y==180 && !memcmp(g.cell,saved.cell,sizeof g.cell));

    submergedDeck(246,2);
    rect(236,130,38,46,AIR);
    rect(236,176,10,9,AIR);
    rect(264,176,10,9,AIR);
    idle(12);
    assert(g.pieces[0].y==180 && g.pieces[1].y==180);
    puts("PASS submerged walls and mirrors, long deck, layered and isolated support, surface rest");
}

static void reservoirs(void) {
    for (int tank=0;tank<=1;tank++) for (int i=0;i<2;i++) {
        int m=i ? OIL : WATER;
        int radius=tank ? 6 : 2, depth=tank ? 4 : 1, floor=tank ? 200 : 180;
        int x=tank ? 219 : 238,y=tank ? 159 : 166,n=tank ? 63 : 25;
        rockWorld();
        rect(170,120,160,floor+5-120,AIR);
        rect(170,floor+5,160,2,WATER);
        assert(relocate(&g,(Point){180,140}));
        for (int k=-radius;k<=radius;k++)
            for (int j=0;j<=(abs(k)==radius ? depth : 0);j++)
                assert(restorePiece(&g,(Piece){.x=250+k*GRID,.y=floor-j*GRID,.kind=WOOD}));
        if (tank) rect(x-1,y-1,n+2,3,ROCK);
        else {
            rect(x-1,y+1,n+2,1,ICE);
            g.cell[y][x-1]=g.cell[y][x+n]=ROCK;
        }
        rect(x,y,n,1,m);
        idle(1);
        assert(g.pieces[0].y==floor && amount(x,y,n,1,m)==n);
        assert(amount(170,floor+4,160,3,WATER)==320);
        assert(!amount(x,y+2,n,floor-y-2,m));
    }
    puts("PASS independent ice shelf and stone tank retain their water and oil");
}

static void compartments(void) {
    for (int roof=0;roof<=1;roof++) for (int drops=0;drops<=27;drops+=27) {
        rockWorld();
        rect(180,100,140,110,AIR);
        assert(relocate(&g,(Point){190,150}));
        for (int i=-2;i<=2;i++) {
            int x=250+i*GRID;
            assert(restorePiece(&g,(Piece){.x=x,.y=180,.kind=WOOD}));
            if (abs(i)==2) assert(restorePiece(&g,(Piece){.x=x,.y=171,.kind=WOOD}));
            if (roof) assert(restorePiece(&g,(Piece){.x=x,.y=162,.kind=WOOD}));
        }
        rect(237,175,drops,1,WATER);
        rect(180,185,140,1,ROCK);
        idle(30);
        assert(g.pieces[0].y==180 && amount(237,167,27,9,WATER)==drops);
        rect(180,185,140,1,AIR);
        idle(8);
        assert(g.pieces[0].y==188 && amount(237,175,27,9,WATER)==drops);
        // Submerge the hull without adding water inside the walls.
        for (int y=110;y<210;y++) for (int x=180;x<320;x++)
            if (g.cell[y][x]==AIR && (x<237 || x>263 || y<175 || y>183)) g.cell[y][x]=WATER;
        int total=amount(180,100,140,110,WATER);
        for (int t=1;t<=12;t++) {
            step(&g,0,0);
            assert(g.pieces[0].y==188-t);
            assert(amount(180,100,140,110,WATER)==total);
            if (roof) assert(amount(237,175-t,27,9,WATER)==drops);
        }
    }
    puts("PASS dry and falling wells, submerged rise, trapped water and air");
}

// The stern drops a cell, but the high edge under one boot keeps the
// rider at row 292. The proposed cabin roof would enter the head at 289.
static void cabin(void) {
    const Point wood[]={{473,300},{482,300},{491,300},{500,300},{509,300},{518,300},
                        {482,291},{527,292},{518,284}};
    for (int d=-1;d<=1;d+=2) for (int i=0;i<4;i++) {
        rockWorld();
        rect(400,250,201,101,AIR);
        for (unsigned k=0;k<sizeof wood/sizeof wood[0];k++)
            assert(restorePiece(&g,(Piece){.x=500+d*(wood[k].x-500),.y=wood[k].y,.kind=WOOD}));
        // Same hull with the rider under the roof, one square over, or
        // rising at the other end with and without a low rock ceiling.
        int x=500+d*(i==0 ? 18 : i==1 ? 9 : -27);
        if (i==2) g.cell[288][x]=ROCK;
        assert(relocate(&g,(Point){x,292}) && px(&g)==x && py(&g)==292);
        for (int j=0;j<32;j++) g.cell[305][500-d*j]=WATER;
        // Sample this waterline before it spreads into the open room.
        for (int y=250;y<=350;y++) g.left[y]=W;
        g.tick=1;
        saved=g;
        idle(1);
        assert(g.grounded && px(&g)==x && py(&g)==292-(i==3) && clear(&g,x,py(&g)));
        assert(amount(400,250,201,101,WATER)==32 && amount(400,250,201,101,BUILT)==9*GRID*GRID);
        assert(g.pieces[0].motion.pitch==(i%2 ? d : 0));
        if (!(i%2)) assert(!memcmp(saved.cell,g.cell,sizeof g.cell));
    }
    puts("PASS mirrored cabin and rock clearance, legal turns and unchanged mass");
}

static void hulls(void) {
    rockWorld();
    // A one-step turn sweeps the tip of this deck 14 cells.
    rect(300,120,1000,130,AIR);
    assert(relocate(&g,(Point){310,145}));
    for (int k=-50;k<=50;k++)
        assert(restorePiece(&g,(Piece){.x=800+k*GRID,.y=180,.kind=WOOD,.motion={.spin=60}}));
    g.cell[187][1250]=ROCK;
    idle(2);
    assert(!g.pieces[100].motion.pitch && g.pieces[100].y==182 && g.cell[187][1250]==ROCK);
    g.cell[187][1250]=AIR;
    idle(2);
    assert(g.pieces[100].motion.pitch && g.pieces[100].y>190);

    rockWorld();
    rect(190,100,200,150,AIR);
    rect(190,170,200,80,WATER);
    assert(relocate(&g,(Point){210,246}));
    // Build an open U, including a bridge that can be removed and rejoined.
    step(&g,BUILD_KEY,BUILD_KEY);
    g.tool=WOOD;
    const Point shape[]={{0,0},{1,0},{2,0},{0,-1},{2,-1}};
    for (int k=0;k<5;k++) {
        g.cursor=(Point){260+shape[k].x*GRID,140+shape[k].y*GRID};
        step(&g,FIRE,FIRE);
        assert(g.count==k+1);
    }
    step(&g,BUILD_KEY,BUILD_KEY);
    assert(relocate(&g,(Point){269,132}));
    g.cell[145][256]=ROCK;
    idle(5);
    assert(g.pieces[2].y==140 && py(&g)==132);
    g.cell[145][256]=AIR;
    idle(3);
    assert(g.pieces[2].y==143 && py(&g)==135);
    step(&g,BUILD_KEY,BUILD_KEY);
    g.cursor=(Point){269,140};
    step(&g,JET,JET);
    assert(g.count==4);
    step(&g,FIRE,FIRE);
    assert(g.count==5 && g.pieces[4].y==143);
    step(&g,BUILD_KEY,BUILD_KEY);
    assert(saveGame(&g) && loadGame(&g));
    idle(45);
    assert(py(&g)==157 && g.pieces[0].y==165 && g.pieces[4].y==165);
    assert(amount(190,100,200,150,WATER)==16000);
    // Cut through the bridge from above. Drain only the right channel.
    step(&g,DOWN|FIRE,FIRE);
    assert(g.count==4);
    rect(269,170,1,80,ROCK);
    rect(270,170,120,20,AIR);
    int water=amount(190,100,200,150,WATER);
    idle(40);
    assert(g.pieces[0].y==165 && g.pieces[2].y==185);
    assert(amount(190,100,200,150,WATER)==water);

    // A submerged ring must stop under a low ceiling with its rider.
    // Once free, each run moves the drops on both sides of the hole.
    rockWorld();
    rect(200,100,100,150,WATER);
    for (int j=-1;j<=1;j++) for (int i=-1;i<=1;i++) if (i || j) {
        int x=250+i*GRID,y=180+j*GRID;
        rect(x-HALF,y-HALF,GRID,GRID,AIR);
        assert(restorePiece(&g,(Piece){.x=x,.y=y,.kind=WOOD}));
    }
    assert(relocate(&g,(Point){250,163}));
    g.cell[159][250]=ROCK;
    idle(1);
    assert(g.pieces[0].y==171 && py(&g)==163);
    g.cell[159][250]=WATER;
    idle(1);
    assert(g.pieces[0].y==170 && py(&g)<=162 && clear(&g,250,py(&g)));
    assert(amount(200,100,100,150,WATER)==15000-8*GRID*GRID);
    assert(amount(246,175,GRID,GRID,WATER)==GRID*GRID);

    // One-cell seam, offset upper plank and an inside corner. Rise as
    // one offscreen through each liquid. A lamp occupies no grid cells.
    for (int i=0;i<4;i++) {
        int m=(int[]){WATER,OIL,LAVA,HOT_OIL}[i];
        rockWorld();
        rect(200,100,100,150,m);
        rect(1400,800,11,7,AIR);
        assert(relocate(&g,(Point){1405,803}));
        Piece parts[]={{250,175,WOOD,0,0,.light=0},{259,183,WOOD,0,0,.light=0},{257,166,WOOD,0,0,.light=0},{257,157,LAMP,0,0,.light=0}};
        for (int k=0;k<4;k++) {
            Piece p=parts[k];
            if (k<3) rect(p.x-HALF,p.y-HALF,GRID,GRID,AIR);
            assert(restorePiece(&g,p));
        }
        idle(1);
        assert(g.pieces[0].y==175 && g.pieces[1].y==183);
        removeDevice(257,157);
        for (int t=1;t<=20;t++) {
            step(&g,0,0);
            for (int k=0;k<3;k++) assert(g.pieces[k].y==parts[k].y-t);
            assert(amount(200,100,100,150,BUILT)==3*GRID*GRID);
            if (m!=HOT_OIL) assert(amount(200,100,100,150,m)==15000-3*GRID*GRID);
        }
        if (m==LAVA || m==HOT_OIL) {
            assert(g.pieces[0].state);
            idle(BURN);
            assert(!g.count);
        }
    }
    puts("PASS wood seams, blocked rider, split, rejoin, pickaxe, reload, offscreen rise and burn");
}

int main(void) {
#ifdef __EMSCRIPTEN__
    assert(!mkdir("/save",0700));
#else
    const char *root=getenv("XDG_DATA_HOME");
    if (!root || !strstr(root,"/build/siltwake/saves.")) return 1;
#endif
    lakeCurrent();
    partition();
    repair();
    wetTurns();
    immersion();
    wetRider();
    reservoirs();
    compartments();
    cabin();
    hulls();
    changedFlow();
    launch();
    waterworks();
    wheelBalance();
    sinks();
    liquidDevices();
    valves();
    surfaceRiver();
    wideSplitters();
    springSplitter();
    sustainedSource();
    volcano();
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
    for (int i=0;i<4;i++) remoteWheels((int[]){WATER,LAVA,OIL,HOT_OIL}[i]);
    seal();
    puts("PASS discharge, taper, closed and pilot dams, safety and exact mass");
    return 0;
}
