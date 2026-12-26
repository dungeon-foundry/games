#define TEST
#include "../src/main.c"
#include <assert.h>
static FILE *route;
static int frames;
static void advance(void){frame();frames++;}
static void sendKey(int code,int down){
    fprintf(route,"%d 0 %d %d\n",frames,code,down);
    SDL_Event e={0};e.type=down?SDL_EVENT_KEY_DOWN:SDL_EVENT_KEY_UP;
    e.key.scancode=code;e.key.down=down;assert(SDL_PushEvent(&e));
}
static void tap(int code){
    sendKey(code,1);sendKey(code,0);advance();
}
static void walk(char c){
    const int keys[]={SDL_SCANCODE_UP,SDL_SCANCODE_RIGHT,SDL_SCANCODE_DOWN,SDL_SCANCODE_LEFT};
    tap(keys[c=='U'?UP:c=='R'?RIGHT:c=='D'?DOWN:LEFT]);
    for(int j=1;j<STRIDE;j++)advance();
}
static void shot(const char *name){
    char path[128];snprintf(path,sizeof path,"evidence/%s.png",name);
    assert(SDL_SavePNG(screen,path));
}
int main(void){
    route=fopen("evidence/route.txt","w");assert(route);
    assert(boot());advance();shot("opening");
    for(int level=0;level<COUNT;level++){
        assert(save.site==level);
        char name[64];snprintf(name,sizeof name,"board-%02d",level+1);shot(name);
        char moves[256];
        assert(scanf("%*s%255s",moves)==1); // Take the flower route.
        if(!level){
            // Dig the first row until stuck, then retry with one press.
            for(const char *c="UUULLLLD";*c;c++)walk(*c);
            assert(stuck());
            for(int j=0;j<CELEBRATE;j++)advance();
            shot("stuck");
            tap(SDL_SCANCODE_SPACE);assert(!stuck()&&save.pos==43);
        }
        for(const char *c=moves;*c;c++){assert(!allLinked());walk(*c);}
        assert(allLinked());
        for(int j=0;!complete();j++){
            assert(j<1200);advance();
            if(level==0&&j==5)shot("run");
            if(level==0&&j==44)shot("hug");
            if(level==4&&j==12)shot("twins");
            if(level==19&&j==0)shot("last");
        }
        for(int i=0;i<CELEBRATE;i++)advance();
        if(level==4)shot("beds");
        tap(SDL_SCANCODE_SPACE);
    }
    assert(mode==PICNIC);shot("picnic");
    printf("PASS %d boards, %d steps\n",(int)COUNT,stepCount);
    tap(SDL_SCANCODE_ESCAPE);shot("pause");
    tap(SDL_SCANCODE_DOWN);tap(SDL_SCANCODE_SPACE);shot("guide");
    tap(SDL_SCANCODE_X);tap(SDL_SCANCODE_UP);
    tap(SDL_SCANCODE_UP);tap(SDL_SCANCODE_SPACE);
    assert(!running&&!writeError);
    sendKey(SDL_SCANCODE_SPACE,0); // End marker for the timed replay reader.
    fclose(route);finish();
}
