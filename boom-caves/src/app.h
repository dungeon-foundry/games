#pragma once
#include <SDL3/SDL.h>
#include "art.h"
#include "save.h"
#include <cstdio>
struct Audio {
    SDL_AudioStream *out=nullptr;
    vector<float> clips[NSounds];
    struct Voice {Sound s;size_t i;};
    vector<Voice> voices;
    int samples=0;
    void start(){
        SDL_AudioSpec spec{SDL_AUDIO_F32,1,24000};
        out=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,nullptr,nullptr);
        if(out)SDL_ResumeAudioStreamDevice(out);
        int lengths[]={55,210,370,240,490,190,200};
        uint32_t rand=71;
        for(int s=0;s<NSounds;s++){
            int n=24*lengths[s];double phase=0,noise=0;
            for(int i=0;i<n;++i){
                double k=i/double(n),e=1-k;
                rand=rand*1664525u+1013904223u;
                double hiss=(rand>>12)/524288.-1;
                noise=.84*noise+.16*hiss;
                double hz[]={730-310*k,290+640*k,48+114*e*e,560+530*sin(k*2.7),580+880*k,710-550*k,180+640*e*e};
                phase+=hz[s]*2*pi/24000;
                double a=.13*sin(phase);
                if(s==Boom)a=a*1.6+noise*.9;
                if(s==Chime)a*=sin(71*k);
                clips[s].push_back(float(a*min(1.,i/48.)*e*e));
            }
        }
    }
    void pump(Game& g){
        if(!out||g.muted){if(out&&!voices.empty())SDL_ClearAudioStream(out);voices.clear();g.sounds.clear();return;}
        for(Sound s:g.sounds)if(voices.size()<16)voices.push_back({s,0});
        g.sounds.clear();
        if(SDL_GetAudioStreamQueued(out)>4800)return;
        float buf[400]={};
        for(auto& voice:voices){
            auto& data=clips[voice.s];
            for(int j=0;j<400&&voice.i<data.size();++j)buf[j]+=data[voice.i++];
        }
        voices.erase(remove_if(voices.begin(),voices.end(),[&](Voice v){return v.i>=clips[v.s].size();}),voices.end());
        for(float& a:buf){a=clamp(a,-.88f,.88f);if(a)samples++;}
        SDL_PutAudioStreamData(out,buf,sizeof buf);
    }
};
inline Key keyboard(SDL_Scancode s){
    switch(s){
    case SDL_SCANCODE_LEFT:return Left;
    case SDL_SCANCODE_RIGHT:return Right;
    case SDL_SCANCODE_UP:return Up;
    case SDL_SCANCODE_DOWN:return Down;
    case SDL_SCANCODE_SPACE:case SDL_SCANCODE_RETURN:case SDL_SCANCODE_A:return Go;
    case SDL_SCANCODE_Z:case SDL_SCANCODE_B:case SDL_SCANCODE_BACKSPACE:return Undo;
    case SDL_SCANCODE_C:case SDL_SCANCODE_X:return Type;
    case SDL_SCANCODE_ESCAPE:case SDL_SCANCODE_P:return Start;
    case SDL_SCANCODE_R:return Retry;
    case SDL_SCANCODE_Q:return Exit;
    case SDL_SCANCODE_M:return Silent;
    default:return None;
    }
}
inline Key pad(int button){
    switch(button){
    case SDL_GAMEPAD_BUTTON_DPAD_LEFT:return Left;
    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:return Right;
    case SDL_GAMEPAD_BUTTON_DPAD_UP:return Up;
    case SDL_GAMEPAD_BUTTON_DPAD_DOWN:return Down;
    case SDL_GAMEPAD_BUTTON_SOUTH:return Go;
    case SDL_GAMEPAD_BUTTON_EAST:return Undo;
    case SDL_GAMEPAD_BUTTON_WEST:return Type;
    case SDL_GAMEPAD_BUTTON_START:return Start;
    case SDL_GAMEPAD_BUTTON_NORTH:return Retry;
    case SDL_GAMEPAD_BUTTON_BACK:return Silent;
    default:return None;
    }
}
struct App {
    Game g;
    Saves saves;
    Paint paint{};
    Audio audio;
    SDL_Window *window=nullptr;
    SDL_Renderer *renderer=nullptr;
    SDL_Texture *texture=nullptr;
    SDL_Gamepad *controller=nullptr;
    int held[4]{},sources[4]{};
    Key stick[2]{None,None};
    enum {Keys=1,Buttons=2,Stick=4};
    void clearDirections(){
        fill_n(held,4,0);fill_n(sources,4,0);
    }
    void direction(Key k,bool down,int source){
        if(down){
            if(!sources[k]){held[k]=1;g.key(k);}
            sources[k]|=source;
        }else{
            sources[k]&=~source;
            if(!sources[k])held[k]=0;
        }
    }
    void tilt(int axis,int value){
        if(axis!=SDL_GAMEPAD_AXIS_LEFTX&&axis!=SDL_GAMEPAD_AXIS_LEFTY)return;
        bool y=axis==SDL_GAMEPAD_AXIS_LEFTY;
        Key old=stick[y],k=y?(value<0?Up:Down):(value<0?Left:Right);
        if(abs(value)<(k==old?10000:16384))k=None;
        if(k==old)return;
        stick[y]=k;
        if(old!=None)direction(old,false,Stick);
        if(k==None)return;
        g.gamepad=true;
        // Angle and power can change together. In the atlas take one step.
        if(g.paused&&(g.panel==Map?stick[!y]!=None:!y))return;
        direction(k,true,Stick);
    }
    Uint64 discardShownAt=0;
    bool init(){
        if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS))return false;
        if(auto dir=SDL_getenv("BOOM_CAVES_SAVE"))saves.directory=dir;
        else if(auto dir=SDL_GetPrefPath(nullptr,"Boom Caves")){
            saves.directory=dir;SDL_free(dir);
        }
        saves.open(g);
        if(!SDL_CreateWindowAndRenderer("Boom Caves",640,480,SDL_WINDOW_RESIZABLE,&window,&renderer))return false;
        SDL_SetRenderLogicalPresentation(renderer,640,480,SDL_LOGICAL_PRESENTATION_LETTERBOX);
        texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,320,240);
        if(!texture)return false;
        SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST);
#ifndef __EMSCRIPTEN__
        if(string(SDL_GetCurrentVideoDriver())!="dummy")SDL_InitSubSystem(SDL_INIT_GAMEPAD);
#endif
        if(SDL_InitSubSystem(SDL_INIT_AUDIO))audio.start();
        return true;
    }
    void input(){
        SDL_Event e;
        while(SDL_PollEvent(&e)){
            Key k=None;bool down=false;
            switch(e.type){
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:case SDL_EVENT_QUIT: g.key(Exit);break;
            case SDL_EVENT_GAMEPAD_ADDED:
                if(!controller){
                    controller=SDL_OpenGamepad(e.gdevice.which);
                    if(controller)g.gamepad=true;
                }
                break;
            case SDL_EVENT_GAMEPAD_REMOVED:
                if(!controller&&!g.gamepad)break;
                if(controller&&SDL_GetGamepadID(controller)!=e.gdevice.which)break;
                if(controller)SDL_CloseGamepad(controller);
                controller=nullptr;g.gamepad=false;stick[0]=stick[1]=None;
                [[fallthrough]];
            case SDL_EVENT_WINDOW_FOCUS_LOST:
                if(!g.paused)g.pause();
                clearDirections();break;
            case SDL_EVENT_GAMEPAD_AXIS_MOTION:
                if(!controller||SDL_GetGamepadID(controller)==e.gaxis.which)tilt(e.gaxis.axis,e.gaxis.value);
                break;
            case SDL_EVENT_GAMEPAD_BUTTON_DOWN:case SDL_EVENT_GAMEPAD_BUTTON_UP:
                if(controller&&SDL_GetGamepadID(controller)!=e.gbutton.which)break;
                k=pad(e.gbutton.button);down=e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN;
                if(down)g.gamepad=true;
                break;
            case SDL_EVENT_KEY_DOWN:case SDL_EVENT_KEY_UP:
                if(!e.key.repeat){g.gamepad=false;k=keyboard(e.key.scancode);down=e.type==SDL_EVENT_KEY_DOWN;}
                break;
            }
            if(k<4){
                direction(k,down,e.type==SDL_EVENT_KEY_DOWN||e.type==SDL_EVENT_KEY_UP?Keys:Buttons);
                continue;
            }
            if(down&&(k==Start||k==Retry||(g.paused&&(k==Go||k==Undo))))clearDirections();
            // A bounce or star-hunt press queued before the prompt cannot confirm exit.
            if(!g.paused||g.panel!=ConfirmDiscard)discardShownAt=0;
            else if(k==Type&&(!discardShownAt||e.common.timestamp<discardShownAt))continue;
            if(down&&k!=None)g.key(k);
            if(g.quit)break;
        }
        if(g.quit&&!g.discard){
            saves.write(g);
            if(g.saveError){
                g.quit=false;clearDirections();g.pause();
                g.panel=g.saveError==ReadFailed?ConfirmDiscard:SaveFailed;
            }
        }
    }
    void update(){
        if(g.quit)return;
        for(int i=0;i<4;i++)if(held[i]&&++held[i]>=16&&(held[i]-16)%5==0)g.key(Key(i));
        g.tick();audio.pump(g);
        if(g.dirty)saves.write(g);
    }
    void render(const char* path=nullptr){
        paint.draw(g,SDL_MAJOR_VERSION==2||g.gamepad);
        SDL_UpdateTexture(texture,nullptr,paint.pix,sizeof(paint.pix[0]));
        SDL_RenderClear(renderer);
        SDL_RenderTexture(renderer,texture,nullptr,nullptr);
        if(path){
            SDL_Surface *s=SDL_RenderReadPixels(renderer,nullptr);
            if(!s||!SDL_SavePNG(s,path)){fprintf(stderr,"%s\n",SDL_GetError());abort();}
            SDL_DestroySurface(s);
        }
        if(SDL_RenderPresent(renderer)&&g.paused&&g.panel==ConfirmDiscard&&!discardShownAt)
            discardShownAt=SDL_GetTicksNS();
    }
    ~App(){
        if(controller)SDL_CloseGamepad(controller);
        if(audio.out)SDL_DestroyAudioStream(audio.out);
        SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();
    }
};
