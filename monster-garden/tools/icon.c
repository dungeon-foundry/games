// Render the game's own radish to a transparent PNG-backed Apple icon.
#include "../src/art.c"
#include <SDL3/SDL.h>
static void chunk(FILE *f,const char *name,int size){
    uint32_t be=SDL_Swap32BE(size);
    fwrite(name,4,1,f);fwrite(&be,4,1,f);
}
int main(void){
    oval(16,16,15,15,INK);oval(16,16,14,14,0x71dcc4);
    veggie((Veg){.x=16,.y=18,.base=18,.r=10,.period=300,.hp=1},0);
    uint32_t image[512][512];
    FILE *f=fopen("build/Garden.icns","wb");if(!f)return 1;
    chunk(f,"icns",0);
    const char *names[]={"ic07","ic08","ic09"};
    for(int i=0;i<3;i++){
        int n=128<<i;
        for(int y=0;y<n;y++)for(int x=0;x<n;x++)image[y][x]=pixels[y*32/n][x*32/n];
        SDL_Surface *s=SDL_CreateSurfaceFrom(n,n,SDL_PIXELFORMAT_ARGB8888,image,sizeof image[0]);
        if(!s||!SDL_SavePNG(s,"build/icon.png"))return 1;
        size_t size;void *p=SDL_LoadFile("build/icon.png",&size);
        if(!p)return 1;
        chunk(f,names[i],size+8);fwrite(p,size,1,f);SDL_free(p);SDL_DestroySurface(s);
    }
    int length=ftell(f);rewind(f);chunk(f,"icns",length);return fclose(f);
}
