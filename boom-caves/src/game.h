#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <deque>
#include <vector>
#include <string>
using namespace std;
struct V {
    double x=0,y=0;
    V operator+(V v)const{return {x+v.x,y+v.y};}
    V operator*(double k)const{return {x*k,y*k};}
    V operator-(V v)const{return {x-v.x,y-v.y};}
    double sq()const{return x*x+y*y;}
};
constexpr double pi=3.141592653589793;
constexpr int radius=34;
struct Aim {int a=9,p=7,b=0;};
struct Tile {V pos; char id;};
inline bool numbered(char c){return c>='1'&&c<='3';}
inline bool puffTile(char c){return c=='o'||c=='b'||c=='B'||numbered(c);}
struct Board {
    vector<Tile> tiles;
    Aim aim;
    int shots=0, rescued=0, total=0, stars=0, goal=0;
    char firstGroup()const{
        char first='4';
        for(auto tile:tiles)if(numbered(tile.id))first=min(first,tile.id);
        return first;
    }
    void put(int x,int y,char c){
        tiles.push_back({{8.+x*16,8.+y*16},c});
        if(puffTile(c))total++;
        if(c=='*')goal++;
    }
};
#include "rooms.h"
struct Flight {
    V pos{40,170}, vel;
    int bounce,t=0;
    bool stopped=false;
    Flight(Aim a){
        double speed=1.35+.225*a.p, r=a.a*pi/36;
        vel={cos(r)*speed,-sin(r)*speed};
        bounce=a.b;
    }
    bool solid(const Board& board,V p)const{
        if(p.x<5||p.x>315||p.y<29||p.y>204|| (p.x<48&&p.y>186))return true;
        for(auto tile:board.tiles)
            if(tile.id!='.'&&abs(p.x-tile.pos.x)<11&&abs(p.y-tile.pos.y)<11)return true;
        return false;
    }
    void step(const Board& board){
        if(stopped)return;
        vel.y+=.046;
        if(++t>=224){stopped=true;return;}
        for(int i=0;i<2;++i){
            V n=pos+vel*.5;
            if(!solid(board,n)){pos=n;continue;}
            if(bounce==0){stopped=true;return;}
            --bounce;
            if(solid(board,{n.x,pos.y}))vel.x*=-.93;
            else if(n.y>204){
                // The springy moss kicks even a shallow skip up into low tunnels.
                vel.x*=.76;vel.y=-3.75;
            }else vel.y*=-.93;
        }
    }
};
// Positive radius for circles, zero for rows, negative for columns.
struct Wave { V p; int r,banks=0; char source=0; };
inline Wave predict(const Board& b, Aim a, vector<V>* arc=nullptr,vector<V>* banks=nullptr){
    Flight f(a);
    while(!f.stopped){
        if(arc)arc->push_back(f.pos);
        int before=f.bounce;
        f.step(b);
        if(banks)for(int i=f.bounce;i<before;i++)banks->push_back(f.pos);
    }
    return {f.pos,radius,a.b-f.bounce};
}
template<class Hit> void explode(Board& b, Wave w,char group,vector<Wave>& next,Hit hit){
    for(auto& obj:b.tiles){
        char c=obj.id;
        if(c=='.'||c=='#')continue;
        if(w.r<0 ? obj.pos.x!=w.p.x : w.r==0 ? obj.pos.y!=w.p.y : (obj.pos-w.p).sq()>w.r*w.r)continue;
        bool locked=(c=='b'&&w.banks<1)||(c=='B'&&w.banks<2)||(numbered(c)&&c!=group);
        hit(obj,locked);
        if(locked)continue;
        if(puffTile(c))b.rescued++;
        if(c=='*')b.stars++;
        if(c=='f')next.push_back({obj.pos,48,w.banks,c});
        if(c=='z'||c=='v')next.push_back({obj.pos,c=='z'?0:-1,w.banks,c});
        if(c=='p'){
            for(auto& pearl:b.tiles)if(pearl.id=='p'){
                next.push_back({pearl.pos,48,w.banks,c});
                pearl.id='.';
            }
        }
        obj.id=c=='H'?'h':'.';
    }
}
inline int resolve(Board& b,Wave w){
    vector<Wave> waves{w};
    for(size_t i=0;i<waves.size();){
        char group=b.firstGroup();
        size_t end=waves.size();
        while(i<end)explode(b,waves[i++],group,waves,[](Tile,bool){});
    }
    return int(waves.size());
}
enum Key {Left,Right,Up,Down,Go,Undo,Type,Start,Retry,Exit,Silent,None};
enum Mode {Aiming,Flying,Chain,Won};
enum Panel {Pause,Map,Guide,Ending,SaveFailed,ConfirmDiscard};
enum SaveError {NoError,ReadFailed,WriteFailed};
enum Recovery {NoRecovery,BackupLoaded,NoValidSave};
enum Sound {Tick,Toss,Boom,Pip,Chime,Pop,Boing,NSounds};
struct Particle { V p,v; int life; char kind; int color; };
struct Game {
    int room=0, time=0, timer=0, shake=0, kick=0;
    Board b;
    struct Snapshot {Board board;bool hunting;};
    deque<Snapshot> history;
    Mode mode=Aiming;
    Flight bomb{Aim{}};
    vector<Wave> waves, rings;
    vector<Particle> fx;
    vector<Sound> sounds;
    bool paused=false,quit=false,muted=false,gamepad=false,hunting=false;
    char blocked=0;
    bool assist=false,discard=false;
    bool dirty=false;
    SaveError saveError=NoError;
    Recovery recovered=NoRecovery;
    Panel panel=Pause;
    int menu=0, cursor=0, unlocked=0,notice=0,chainCount=0;
    array<int,countRooms> record{}; // -1 rescued, positive = best all-shard toss count
    int goldCount()const{
        int result=0;
        for(int i=0;i<countRooms;i++)if(record[i]>0&&record[i]<=par[i])++result;
        return result;
    }
    void pause(){paused=true;panel=Pause;menu=0;cursor=room;}
    void mark(){
        if(b.rescued!=b.total)return;
        unlocked=max(unlocked,min(room+1,countRooms-1));
        int& best=record[room];
        if(!best)best=-1;
        if(b.stars==b.goal&&(best<0||b.shots<best))best=b.shots;
    }
    unsigned seed=421;
    int roll(int n){seed=seed*1664525u+1013904223u;return (seed>>8)%n;}
    Game(){load(0);}
    void clear(){
        mode=Aiming;paused=false;hunting=false;timer=shake=kick=chainCount=blocked=0;dirty=true;
        fx.clear();waves.clear();rings.clear();
    }
    void load(int n){
        room=n;b=makeRoom(n);history.clear();clear();
    }
    void remember(){
        if(history.size()>=64)history.pop_front();
        history.push_back({b,hunting});
    }
    bool resolving()const{return mode==Flying||mode==Chain;}
    void restart(){
        // In flight the last snapshot already holds the pre-toss position.
        if(!resolving()&&b.shots)remember();
        b=makeRoom(room);clear();
    }
    void sfx(Sound s){if(!muted)sounds.push_back(s);}
    void panelKey(Key k){
        if(panel==Ending){
            if(k==Go){panel=Map;cursor=0;}
            if(k==Undo)paused=false;
        }else if(panel==Map){
            if(k==Left)cursor=max(0,cursor-1);
            if(k==Right)cursor=min(unlocked,cursor+1);
            if(k==Up)cursor=max(0,cursor-12);
            if(k==Down)cursor=min(unlocked,cursor+12);
            if(k==Undo)panel=Pause;
            if(k==Go){if(room!=cursor)load(cursor);else paused=false;}
        }else if(panel==Guide){
            if(k==Undo||k==Go)panel=Pause;
        }else if(k==Undo)paused=false;
        else if(k==Down||k==Up)menu=(menu+(k==Down?1:6))%7;
        else if(k==Go){
            switch(menu){
            case 0:paused=false;break;
            case 1:panel=Guide;break;
            case 2:panel=Map;break;
            case 3:
                if(!hunting){restart();break;}
                if(resolving()){b=history.back().board;history.pop_back();}
                clear();mode=Won;break;
            case 4:key(Silent);break;
            case 5:assist=!assist;dirty=true;break;
            case 6:quit=true;break;
            }
        }
        sfx(Tick);
    }
    void key(Key k){
        if(k==Exit){quit=true;return;}
        if(paused&&(panel==SaveFailed||panel==ConfirmDiscard)){
            if(k==Go)quit=true;
            else if(k==Undo||k==Start){
                if(panel==ConfirmDiscard)panel=SaveFailed;
                else paused=false;
            }else if(k==Retry)panel=ConfirmDiscard;
            else if(k==Type&&panel==ConfirmDiscard)discard=quit=true;
            return;
        }
        if(k==Silent){muted=!muted;dirty=true;notice=90;sfx(Tick);return;}
        if(k==Start){if(paused)paused=false;else pause();sfx(Tick);return;}
        if(k==Retry){restart();sfx(Pop);return;}
        if(paused){panelKey(k);return;}
        if(k==Undo&&!history.empty()){
            clear();b=history.back().board;hunting=history.back().hunting;history.pop_back();
            if(b.rescued==b.total&&!hunting)mode=Won;
            sfx(Pop);return;
        }
        if(k==Go&&resolving()){
            while(resolving())advance();
            return;
        }
        if(mode==Won&&k==Go){
            if(room==countRooms-1){pause();panel=Ending;}
            else load(room+1);
            return;
        }
        if(mode==Won&&k==Type&&b.stars<b.goal){mode=Aiming;hunting=true;dirty=true;return;}
        if(mode!=Aiming)return;
        blocked=0;
        Aim& a=b.aim;
        switch(k){
        case Go:
            remember();b.shots++;chainCount=0;
            bomb=Flight(a);mode=Flying;sfx(Toss);kick=14;return;
        case Left:a.p=max(0,a.p-1);break;
        case Right:a.p=min(13,a.p+1);break;
        case Up:a.a=min(17,a.a+1);break;
        case Down:a.a=max(1,a.a-1);break;
        case Type:a.b=(a.b+1)%3;break;
        default:return;
        }
#ifdef __EMSCRIPTEN__
        dirty=true;
#endif
        sfx(Tick);
    }
    void burst(){
        vector<Wave> next;
        rings=waves;chainCount+=int(waves.size());
        char group=b.firstGroup();
        for(Wave w:waves){
            if((w.p-V{26,175}).sq()<2601)kick=32;
            for(int i=0;i<24;i++){
                double r=roll(628)*.01;
                fx.push_back({w.p,V{cos(r),sin(r)}*(1+roll(25)*.1),10+roll(14),'!',roll(3)});
            }
            explode(b,w,group,next,[&](Tile obj,bool locked){
                if(locked){blocked=numbered(obj.id)?group:obj.id;return;}
                if(puffTile(obj.id)||obj.id=='*'){
                    fx.push_back({obj.pos,{0,-1.2},40,obj.id=='*'?'*':'o',0});sfx(Pip);
                }else for(int i=0;i<10;++i)
                    fx.push_back({obj.pos,{(roll(51)-25)*.12,-roll(40)*.1},23+roll(22),obj.id,roll(4)});
            });
        }
        if(numbered(blocked)&&blocked!=b.firstGroup())blocked=0;
        waves=std::move(next);shake=5;timer=8;sfx(Boom);
    }
    void tick(){
        if(paused)return;
        time++;if(notice)notice--;
        if(shake)shake--;
        if(kick)kick--;
        for(auto& part:fx){
            part.p=part.p+part.v;--part.life;
            if(part.kind!='o'&&part.kind!='*'){
                part.v.y+=.13;
                if(part.p.y>207){part.p.y=207;part.v.y*=-.55;}
            }
        }
        fx.erase(remove_if(fx.begin(),fx.end(),[](auto& v){return v.life<=0;}),fx.end());
        advance();
    }
    void advance(){
        if(mode==Flying){
            int was=bomb.bounce;
            bomb.step(b);bomb.step(b);
            if(was!=bomb.bounce)sfx(Boing);
            if(bomb.stopped){
                mode=Chain;waves={{bomb.pos,radius,b.aim.b-bomb.bounce}};burst();
            }
        }else if(mode==Chain&&!--timer){
            if(waves.empty()){
                rings.clear();
                dirty=true;
                if(b.rescued==b.total&&(!hunting||b.stars==b.goal)){
                    hunting=false;mode=Won;mark();sfx(Chime);
                }
                else mode=Aiming;
            }else burst();
        }
    }
};
