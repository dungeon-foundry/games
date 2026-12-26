#ifdef __EMSCRIPTEN__
#include "browser.h"
#endif
#include "app.h"
#ifdef __EMSCRIPTEN__
static App app;
static void webTick(){
    app.input();
    app.update();
    app.g.gamepad=webPad();
    app.render();
    webStatus(app.g.paused,0,app.g.quit);
}
int main(){
    if(!app.init())return 1;
    SDL_SetWindowResizable(app.window,false);
    emscripten_set_main_loop(webFrame,0,1);
}
#else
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
#endif
