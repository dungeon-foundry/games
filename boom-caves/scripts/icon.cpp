// Draw our own app icon from the same shapes as the playable character.
#include "../src/art.h"
#include <SDL3/SDL.h>
int main(){
    Paint a{};
    for(int j=0;j<52;j++)for(int i=0;i<52;i++){
        int x=max(0,abs(i-26)-14),y=max(0,abs(j-26)-14);
        if(x*x+y*y<=110)a.dot(i,j,a.mix(0x261645,0x21768e,j*4));
    }
    a.hero(23,35,0);a.bomb(38,33,true);a.star(13,15,4,gold);
    auto raw=SDL_CreateSurfaceFrom(52,52,SDL_PIXELFORMAT_ARGB8888,a.pix,sizeof(a.pix[0]));
    for(int z:{16,32,128,256,512})for(int scale:{1,2}){
        auto img=SDL_CreateSurface(z*scale,z*scale,SDL_PIXELFORMAT_ARGB8888);
        SDL_ClearSurface(img,0,0,0,0);
        SDL_BlitSurfaceScaled(raw,nullptr,img,nullptr,SDL_SCALEMODE_NEAREST);
        string file="build/Caves.iconset/icon_"+to_string(z)+"x"+to_string(z)+(scale==1?"":"@2x")+".png";
        if(!SDL_SavePNG(img,file.c_str()))return 1;
        SDL_DestroySurface(img);
    }
    SDL_DestroySurface(raw);
}
