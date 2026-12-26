#define TEST
#include "../src/main.c"
#include <assert.h>

static void waitSteps(int n){
    for(int i=0;i<STRIDE*n;i++)update();
}
static void tap(int k){press(k,1,BUTTON);press(k,0,BUTTON);}
static void controls(void){
    int start=save.pos;
    tap(START);
    press(UP,1,BUTTON);press(LEFT,1,BUTTON);assert(menu==4);
    press(UP,0,BUTTON);press(RIGHT,1,KEYBOARD);press(LEFT,0,BUTTON);
    tilt(1,-30000);press(RIGHT,0,KEYBOARD);tap(LEFT);assert(menu==4);
    tilt(1,0);tap(DOWN);assert(menu==0);
    press(LEFT,1,KEYBOARD);press(UP,1,ALT_KEY);assert(menu==4);
    press(LEFT,0,KEYBOARD);press(UP,0,ALT_KEY);tap(DOWN);assert(menu==0);
    tilt(1,-30000);assert(menu==4);
    tilt(0,-32000);tilt(1,0);assert(menu==4);
    tilt(0,0);tilt(0,-32000);assert(menu==3);
    tilt(0,0);tap(START);
    tilt(1,-30000);tilt(0,-32000);tilt(1,0);waitSteps(1);
    assert(save.pos==start-W-1);
    tilt(0,0);fresh(0);beginBoard();
    tilt(0,15800);assert(save.pos==start);
    tilt(0,20000);tilt(1,20500);tilt(1,15900);
    tilt(0,11500);tilt(1,0);tilt(0,9500);
    waitSteps(3);assert(save.pos==start+1);
    tilt(1,21000);tilt(0,31000);tilt(0,0);tilt(1,0);waitSteps(2);
    assert(save.pos==start+W+1);
    tilt(0,31000);
    assert(save.pos==start+W+2);
    tap(START);assert(mode==PAUSE);
    tilt(1,32000);tilt(0,0);assert(menu==0);
    tap(START);waitSteps(3);assert(save.pos==start+W+2);
    tilt(1,0);
    fresh(0);beginBoard();
    press(DOWN,1,KEYBOARD);waitSteps(2);press(DOWN,0,KEYBOARD);waitSteps(2);
    assert(save.pos==start+3*W);
    tap(RIGHT);tap(UP);waitSteps(2);assert(save.pos==start+2*W+1);
    tap(DOWN);waitSteps(1);assert(hasFlower()&&!save.flowers[0]);
    fresh(0);beginBoard();
    tap(UP);waitSteps(1);tap(LEFT);waitSteps(1);tap(UP);
    assert(bump&&save.pos==start-W-1);
    tap(START);tap(DOWN);tap(PICK);assert(mode==GUIDE);frame();
    tap(BACK);tap(START);assert(mode==FIELD);
    SDL_Event e={.type=SDL_EVENT_WINDOW_FOCUS_LOST};event(&e);assert(mode==PAUSE);
    tap(START);press(RIGHT,1,BUTTON);
    e.type=SDL_EVENT_GAMEPAD_REMOVED;pad=1;event(&e);assert(mode==PAUSE);
    int end=save.pos;tap(START);waitSteps(3);assert(save.pos==end);
    fresh(4);beginBoard();
    press(UP,1,BUTTON);assert(pieces==10&&kits[0].length&&kits[1].length);
    for(int i=0;i<250&&!complete();i++)update();
    assert(complete());
    for(int i=0;i<CELEBRATE;i++){
        tap(PICK);assert(save.site==4);update();
    }
    tap(PICK);end=save.pos;waitSteps(3);assert(save.site==5&&save.pos==end);
    press(UP,0,BUTTON);
    fresh(COUNT-1);beginBoard();save.home=(1<<count)-1;
    tap(PICK);assert(mode==PICNIC);
    uint32_t last=serial;
    for(int i=0;i<10;i++){tap(PICK);waitSteps(1);}
    press(PICK,1,BUTTON);waitSteps(3);press(PICK,0,BUTTON);
    press(PICK,1,BUTTON);waitSteps(3);assert(mode==PICNIC&&serial==last);
    waitSteps(2);assert(mode==FIELD&&save.site==0&&save.pos==start);
    press(PICK,0,BUTTON);
    printf("PASS taps, holds, turns, hysteresis, neutral, rock, flower, help, disconnect and twins\n");
}
static void finishRescue(void){
    for(int i=0;i<1200&&!complete();i++)update();
    assert(complete());
}
static void limit(void){
    int start=save.pos;
    // Confirm never moves, digs or points the way, even after a long wait.
    for(int i=0;i<900;i++)update();
    tap(PICK);waitSteps(4);
    assert(save.pos==start&&!stepCount&&digsLeft()==digs[0]);
    // Old tunnels are free. Fresh soil and rock cost one and nothing.
    tap(LEFT);waitSteps(1);tap(DOWN);waitSteps(1);tap(UP);waitSteps(1);tap(RIGHT);waitSteps(1);
    assert(save.pos==start&&digsLeft()==digs[0]);
    save.flowers[7]=1;
    // Hold both buttons through the last dig. Neither can retry or move on.
    press(PICK,1,BUTTON);
    for(const char *c="UUULLLL";*c;c++){tap(*c=='U'?UP:LEFT);waitSteps(1);press(PICK,0,BUTTON);press(PICK,1,BUTTON);}
    assert(digsLeft()==1&&!stuck());
    press(DOWN,1,BUTTON);assert(stuck()&&!digsLeft());
    int lost=save.pos;
    waitSteps(20);assert(stuck()&&save.pos==lost&&!restart);
    press(PICK,0,BUTTON);press(PICK,1,BUTTON);
    assert(!stuck()&&save.pos==start&&digsLeft()==digs[0]&&save.flowers[7]);
    waitSteps(20);assert(save.pos==start&&digsLeft()==digs[0]); // Down and confirm stay held.
    press(DOWN,0,BUTTON);press(PICK,0,BUTTON);
    // A new press during the first moments of a loss is ignored.
    for(const char *c="UUULLLLD";*c;c++){waitSteps(1);tap(*c=='U'?UP:*c=='L'?LEFT:DOWN);}
    assert(stuck());tap(PICK);assert(stuck());waitSteps(3);tap(PICK);assert(!stuck());
    // Restart takes one long hold. A tap, a pause or a held button afterwards does nothing.
    tap(UP);waitSteps(1);
    press(PICK,1,BUTTON);for(int i=1;i<RESTART;i++)update();
    press(PICK,0,BUTTON);waitSteps(1);assert(digsLeft()==digs[0]-1);
    press(PICK,1,BUTTON);waitSteps(4);tap(START);tap(START);waitSteps(6);
    assert(mode==FIELD&&digsLeft()==digs[0]-1);press(PICK,0,BUTTON);
    press(PICK,1,BUTTON);for(int i=0;i<RESTART;i++)update();
    assert(save.pos==start&&digsLeft()==digs[0]&&!restart);
    uint32_t last=serial;waitSteps(20);assert(serial==last);press(PICK,0,BUTTON);
    // A flower dug on a lost or restarted try is not kept.
    tap(DOWN);waitSteps(1);tap(DOWN);waitSteps(1);tap(DOWN);waitSteps(1);tap(RIGHT);waitSteps(1);
    assert(hasFlower());startBoard(0);assert(!hasFlower());
    // The very last dig wins, and holding confirm cannot restart the win.
    fresh(4);beginBoard();
    for(int i=0;i<5;i++){tap(LEFT);waitSteps(1);}
    for(int i=0;i<5;i++){tap(RIGHT);waitSteps(1);}
    for(int i=0;i<2;i++){tap(RIGHT);waitSteps(1);}
    assert(digsLeft()==1&&!allLinked());
    for(int i=0;i<2;i++){tap(LEFT);waitSteps(1);}
    press(PICK,1,BUTTON);press(UP,1,BUTTON);
    assert(!digsLeft()&&allLinked()&&!stuck());
    // Keep holding confirm through the hop home, well past the restart time.
    int ticks=0;
    for(;!complete();ticks++){assert(allLinked()&&!restart);update();}
    assert(ticks>2*RESTART);waitSteps(20);
    assert(complete()&&save.site==4&&save.flowers[4]&&save.flowers[7]);
    press(PICK,0,BUTTON);press(UP,0,BUTTON);
    // A hold started before the win, or during the run home, is dropped too.
    fresh(4);beginBoard();
    press(PICK,1,BUTTON);for(int i=1;i<RESTART;i++)update();
    assert(restart==RESTART-1);tap(UP);assert(allLinked()&&!restart);
    waitSteps(1);press(PICK,0,BUTTON);press(PICK,1,BUTTON);
    finishRescue();press(PICK,0,BUTTON);
    press(PICK,1,BUTTON);waitSteps(20);assert(complete()&&save.site==4);
    press(PICK,0,BUTTON);tap(PICK);assert(save.site==5&&save.flowers[4]);
    // Older saves can hold more digs than the limit. They retry, not crash.
    for(int p=0;p<N;p++)save.dug[p]=tile(p)=='.'&&p<3*W;
    assert(valid(&save));beginBoard();assert(!digsLeft()&&stuck());draw();
    tap(PICK);assert(!stuck()&&save.site==5&&digsLeft()==digs[5]&&save.flowers[4]&&save.flowers[7]);
    printf("PASS costs, last dig, loss, held keys, retry, restart, optional flower and no hint\n");
}
int main(int argc,char **argv){
    assert(argc==2&&boot());
    const char *test=argv[1];
    if(!strcmp(test,"controls"))controls();
    else if(!strcmp(test,"limit"))limit();
    else if(!strcmp(test,"lose")){
        for(int i=0;i<8;i++){tap(i<3?UP:i<7?LEFT:DOWN);waitSteps(1);}
        assert(stuck());saveExit();assert(!running);
    }else if(!strcmp(test,"lost")){
        assert(stuck()&&save.pos==W&&!save.home);draw();
        tap(PICK);assert(!stuck()&&save.pos==43&&digsLeft()==digs[0]);
    }else if(!strcmp(test,"retried")){
        assert(!stuck()&&save.pos==43&&digsLeft()==digs[0]);
    }
    else if(!strcmp(test,"write")){
        assert(!serial&&!recovered);
        tap(RIGHT);checkpoint();waitSteps(1);
        tap(DOWN);checkpoint();waitSteps(1);
        tap(LEFT);checkpoint();
        assert(serial==3&&!writeError);
    }else if(!strcmp(test,"resume")){
        assert(serial==3&&save.pos==56&&!recovered);
        tap(UP);checkpoint();assert(serial==4);
    }else if(!strcmp(test,"backup")){
        assert(serial==3&&save.pos==56&&recovered==RESTORED);
        tap(DOWN);checkpoint();assert(serial==4&&!writeError);
    }else if(!strcmp(test,"damaged")){
        assert(recovered==UNREADABLE&&!serial);
        tap(RIGHT);checkpoint();assert(serial&&recovered==UNREADABLE);
        Save bad=save;bad.flowers[COUNT-1]=2;assert(!valid(&bad));
    }else if(!strcmp(test,"full")){
        tap(DOWN);saveExit();assert(mode==SAVE_FAIL&&running&&writeError);
        tap(PICK);assert(running&&writeError);
        tap(DOWN);tap(PICK);assert(!running);
    }else if(!strcmp(test,"picnic")){
        save.picnic=1;beginBoard();tap(START);tap(UP);tap(PICK);
        assert(mode==SAVE_FAIL);tap(BACK);tap(START);assert(mode==PICNIC);
    }else if(!strcmp(test,"draw")){
        assert(serial==1&&save.pos==44);
    }else if(!strcmp(test,"connect")){
        tap(RIGHT);waitSteps(1);tap(RIGHT);assert(kits[0].length==5);
    }else if(!strcmp(test,"reload")){
        assert(kits[0].length==5&&!save.home);
        waitSteps(10);assert(complete());
    }else if(!strcmp(test,"home")){
        assert(complete()&&!kits[0].length);
    }else assert(0);
    finish();
}
