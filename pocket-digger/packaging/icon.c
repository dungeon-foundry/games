// Build the macOS icon from the game's own pixels without opening a window.
#define TEST
#include "../src/main.c"
int main(void){
    (void)boot;(void)finish;(void)frame;
    screen=SDL_CreateSurface(640,480,SDL_PIXELFORMAT_ARGB8888);
    if(!screen)return 1;
    pixels=screen->pixels;pitch=screen->pitch/4;
    SDL_FillSurfaceRect(screen,NULL,0);
    for(int y=5;y<123;y++){
        int p=high(0,abs(y-64)-36);
        int x=28-(int)sqrt(23*23-p*p);
        box(x,y,128-x*2,1,mix(0x28586a,0x23162f,y*2));
        if(y>88)box(x,y,128-x*2,1,mix(0xb76036,0x52253c,(y-88)*7));
        if(y==89||y==90)box(x,y,128-x*2,1,MINT);
    }
    tick=31;halo(70,57,51,GOLD,70);
    star(25,36,5,GOLD);star(98,66,5,MILK);star(94,24,7,MINT);
    miner(60,66);gem(85,39,0x42c8ee);star(94,32,5,MILK);
    for(int i=0;i<15;i++)box(20+hash2(i,1)%85,96+hash2(i,2)%16,3,3,0xd58449);
    for(int n=16;n<=1024;n*=2){
        SDL_Surface *out=SDL_CreateSurface(n,n,SDL_PIXELFORMAT_ARGB8888);
        if(!out)return 1;
        SDL_Rect area={0,0,128,128};
        SDL_SetSurfaceBlendMode(screen,SDL_BLENDMODE_NONE);
        if(!SDL_BlitSurfaceScaled(screen,&area,out,NULL,SDL_SCALEMODE_NEAREST))return 2;
        char path[80];snprintf(path,sizeof path,"build/icon%d.png",n);
        if(!SDL_SavePNG(out,path))return 3;
        SDL_DestroySurface(out);
    }
    SDL_DestroySurface(screen);return 0;
}
