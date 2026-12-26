#include "app.h"
int main(){
    App a;
    if(!a.init()){fprintf(stderr,"%s\n",SDL_GetError());return 1;}
    auto last=SDL_GetTicksNS();
    double acc=1;
    while(!a.g.quit){
        a.input();
        auto now=SDL_GetTicksNS();
        acc+=min(.1,(now-last)*1e-9)*60;last=now;
        if(acc>=1){
            do{a.update();acc-=1;}while(acc>=1);
            a.render();
        }
        SDL_Delay(1);
    }
}
