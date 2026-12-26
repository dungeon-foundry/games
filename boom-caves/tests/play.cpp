#include "../src/app.h"
#include "routes.h"
#include <chrono>
#include <thread>
#include <iostream>
#include <numeric>
#include <iomanip>
using Clock=chrono::steady_clock;
using Seconds=chrono::duration<double>;
static const SDL_Scancode keys[]={SDL_SCANCODE_LEFT,SDL_SCANCODE_RIGHT,SDL_SCANCODE_UP,SDL_SCANCODE_DOWN,SDL_SCANCODE_SPACE,SDL_SCANCODE_Z,SDL_SCANCODE_C,SDL_SCANCODE_ESCAPE,SDL_SCANCODE_R,SDL_SCANCODE_Q,SDL_SCANCODE_M};
static const int buttons[]={SDL_GAMEPAD_BUTTON_DPAD_LEFT,SDL_GAMEPAD_BUTTON_DPAD_RIGHT,SDL_GAMEPAD_BUTTON_DPAD_UP,SDL_GAMEPAD_BUTTON_DPAD_DOWN,SDL_GAMEPAD_BUTTON_SOUTH,SDL_GAMEPAD_BUTTON_EAST,SDL_GAMEPAD_BUTTON_WEST,SDL_GAMEPAD_BUTTON_START,SDL_GAMEPAD_BUTTON_NORTH,-1,SDL_GAMEPAD_BUTTON_BACK};
void event(Key k,bool pad,bool press){
    SDL_Event e{};
    e.type=pad?(press?SDL_EVENT_GAMEPAD_BUTTON_DOWN:SDL_EVENT_GAMEPAD_BUTTON_UP):(press?SDL_EVENT_KEY_DOWN:SDL_EVENT_KEY_UP);
    if(pad)e.gbutton.button=buttons[k];
    else e.key.scancode=keys[k];
    if(!SDL_PushEvent(&e))abort();
}
static void checkDrivers(){
    for(const char* k:{"SDL_VIDEO_DRIVER","SDL_AUDIO_DRIVER","BOOM_CAVES_SAVE"}){
        if(!getenv(k)||(!string(k).compare(0,3,"SDL")&&string(getenv(k))!="dummy"))abort();
    }
}
struct Play {
    App app;
    Game &g=app.g;
    bool pad=false,real=false,instant=false,adjusting=false;
    int frames=0,active=0,tosses=0,banked=0,peak=0,chains=0,keysIn=0,padIn=0,stars=0,puffs=0;
    int activeFlight=0,duplicate=0;
    double activeWall=0,aimWall=0,maxUpdate=0,maxDraw=0;
    vector<double> work,gaps;
    string folder;
    Clock::time_point start,prev;
    explicit Play(bool realtime,string label="checks"):real(realtime){
        checkDrivers();
        if(!app.init()){puts(SDL_GetError());abort();}
        assert(g.room==0&&!g.b.shots&&g.unlocked==0&&app.audio.out);
        folder="evidence/v1.1.2/"+label+"/";
        fs::create_directories(folder);
        start=prev=Clock::now();
        cout<<fixed<<setprecision(3)<<"SDL "<<SDL_GetVersion()<<" video "<<SDL_GetCurrentVideoDriver()
            <<" audio "<<SDL_GetCurrentAudioDriver()<<" renderer "<<SDL_GetRendererName(app.renderer)
            <<" realtime "<<real<<"\n";
    }
    void frame(const string& png=""){
        auto begin=Clock::now();
        double gap=Seconds(begin-prev).count()*1000;
        if(frames)gaps.push_back(gap);
        prev=begin;
        app.input();
        bool playing=!g.paused&&!g.quit&&(g.resolving()||(adjusting&&g.mode==Aiming));
        bool aiming=playing&&g.mode==Aiming;
        if(playing){
            ++active;
            if(g.mode!=Aiming)++activeFlight;
        }
        auto before=Clock::now();
        app.update();
        auto draw=Clock::now();
        string file=folder+png+".png";
        app.render(png.empty()?nullptr:file.c_str());
        assert(!g.saveError);
        peak=max(peak,int(g.fx.size()));
        ++frames;
        auto end=Clock::now();
        double update=Seconds(draw-before).count()*1000,render=Seconds(end-draw).count()*1000;
        maxUpdate=max(maxUpdate,update);maxDraw=max(maxDraw,render);
        work.push_back(Seconds(end-begin).count()*1000);
        if(work.back()>16.667||gap>25)
            cout<<"slow frame "<<frames<<" room "<<roomID(g.room)<<" gap_ms "<<gap
                <<" input_ms "<<Seconds(before-begin).count()*1000<<" update_ms "<<update
                <<" draw_ms "<<render<<" capture "<<png<<endl;
        if(real){
            this_thread::sleep_until(start+chrono::nanoseconds(frames*1000000000LL/60));
            double duration=Seconds(Clock::now()-begin).count();
            if(playing)activeWall+=duration;
            if(aiming)aimWall+=duration;
        }
    }
    void step(int n){for(int i=0;i<n;++i)frame();}
    void tap(Key k,int n=2){
        if(pad)padIn++;else keysIn++;
        event(k,pad,true);frame();
        if(g.quit)return;
        event(k,pad,false);frame();
        step(n-2);
    }
    void verifyMenus(){
        tap(Start);assert(g.paused);
        int t=g.time;V here=g.bomb.pos;
        tap(Down);tap(Go);assert(g.panel==Guide);frame("guide");
        tap(Undo);tap(Down);tap(Go);assert(g.panel==Map);frame("map");
        tap(Undo);frame("pause");
        assert(t==g.time&&(here-g.bomb.pos).sq()==0);
        tap(Start);assert(!g.paused);
    }
    void shot(Aim target){
        auto& a=g.b.aim;
        assert(g.mode==Aiming&&!g.paused);
        int adjustments=0;
        auto move=[&](Key k){tap(k,12);if(++adjustments>40)abort();};
        adjusting=true;
        while(a.b!=target.b)move(Type);
        while(a.a!=target.a)move(a.a<target.a?Up:Down);
        while(a.p!=target.p)move(a.p<target.p?Right:Left);
        adjusting=false;
        if(!adjustments&&g.b.shots)duplicate++;
        if(a.b)banked++;
        Board expected=g.b;
        auto impact=predict(expected,a);
        int waveCount=resolve(expected,impact);
        if(g.b.shots==0&&g.room%12==0)frame("aim-"+roomID(g.room));
        if(waveCount>1)chains++;
        ++tosses;tap(Go);
        if(instant&&g.resolving())tap(Go);
        int count=0;
        while(g.mode!=Aiming&&g.mode!=Won){
            if(++count>3500)abort();
            string pic;
            if(g.mode==Flying&&tosses==1&&g.bomb.t==24)pic="flight";
            if(g.room==0&&g.mode==Chain&&g.timer==8&&g.b.shots==1)pic="shower";
            if(g.room==71&&g.mode==Chain&&g.timer==6&&g.chainCount>=3)pic="cascade-"+to_string(g.chainCount);
            frame(pic);
            int remaining=0;
            for(auto ob:g.b.tiles)remaining+=puffTile(ob.id);
            assert(remaining+g.b.rescued==g.b.total);
        }
        assert((impact.p-g.bomb.pos).sq()==0&&waveCount==g.chainCount&&waveCount<=int(g.b.tiles.size())+1);
        assert(expected.rescued==g.b.rescued&&expected.stars==g.b.stars);
        for(size_t j=0;j<expected.tiles.size();++j)assert(expected.tiles[j].id==g.b.tiles[j].id);
    }
    void report(){
        auto elapsed=Seconds(Clock::now()-start).count();
        cout<<"frames "<<frames<<" sim_s "<<frames/60.<<" active_s "<<active/60.<<" adjustments_s "<<(active-activeFlight)/60.
            <<" resolution_s "<<activeFlight/60.<<" active_wall_s "<<activeWall
            <<" excluded_s "<<(frames-active)/60.<<" wall_s "<<elapsed<<" rate "<<frames/elapsed<<" fps\n";
        cout<<"max update_ms "<<maxUpdate<<" max draw_ms "<<maxDraw<<endl;
        cout<<"tosses "<<tosses<<" consecutive same aim "<<duplicate<<" bounce enabled "<<banked<<" cascades "<<chains
            <<" keys "<<keysIn<<" pad "<<padIn<<" peak particles "<<peak<<" nonzero dummy audio samples "<<app.audio.samples
            <<" rescues "<<puffs<<" stars "<<stars<<" gold "<<g.goldCount()<<endl;
        for(auto* v:{&work,&gaps}){
            sort(v->begin(),v->end());
            cout<<(v==&work?"update_render":"frame_interval")<<" ms p50 "<<(*v)[v->size()/2]<<" p95 "<<(*v)[v->size()*95/100]
                <<" p99 "<<(*v)[v->size()*99/100]<<" max "<<v->back()<<" over_25ms "<<count_if(v->begin(),v->end(),[](double x){return x>25;})<<endl;
        }
    }
};
#ifndef CHECKS_ONLY
// Ignore repeated setup even if a different arc makes the same board change.
static string cells(const Board& b){
    string state;
    for(auto t:b.tiles)state+=t.id;
    return state;
}
struct Plan {
    vector<Aim> rescue,gold;
    vector<string> changes;
    int stars=0;
};
static string change(Play& p,Aim a){
    auto before=cells(p.g.b);
    p.shot(a);
    auto after=cells(p.g.b);
    assert(before!=after);
    return before+after;
}
static void masteryPass(Play& p,const Plan* plans){
    auto& g=p.g;
    int first=p.active-p.activeFlight,flight=p.activeFlight,firstGold=g.goldCount();
    int shared=0,repeated=0,hunts=0;
    double sharedWall=0,firstWall=p.aimWall;
    cout<<"first clears "<<countRooms<<" gold "<<firstGold<<" adjustments_s "<<first/60.
        <<" resolution_s "<<flight/60.<<" aim_wall_s "<<firstWall<<endl;
    p.tap(Go); // Ending -> Atlas
    for(int i=0;i<countRooms;++i){
        auto& gold=plans[i].gold;
        if(g.record[i]>0&&g.record[i]<=par[i])continue;
        p.pad=bool(i%2);
        if(!g.paused){p.tap(Start);p.tap(Down);p.tap(Down);p.tap(Go);}
        assert(g.paused&&g.panel==Map&&g.cursor<=i);
        while(i-g.cursor>=12)p.tap(Down);
        while(g.cursor<i)p.tap(Right);
        p.tap(Go);
        assert(g.room==i&&!g.b.shots&&!g.paused);
        auto& prior=plans[i].changes;
        assert(plans[i].stars<g.b.goal);
        for(auto a:gold){
            if(g.mode==Won){p.tap(Type);assert(g.hunting);hunts++;}
            int aim=p.active-p.activeFlight;
            double wall=p.aimWall;
            auto played=change(p,a);
            if(find(prior.begin(),prior.end(),played)!=prior.end()){
                shared+=p.active-p.activeFlight-aim;
                sharedWall+=p.aimWall-wall;
                repeated++;
            }
        }
        assert(g.mode==Won&&g.b.stars==g.b.goal&&g.record[i]==int(gold.size()));
        cout<<"new gold "<<roomID(i)<<" throws "<<g.b.shots<<" stars "<<plans[i].stars<<" -> "<<g.b.stars
            <<" net_adjustments_s "<<(p.active-p.activeFlight-shared)/60.<<endl;
    }
    assert(g.goldCount()==countRooms);
    int net=p.active-p.activeFlight-shared;
    cout<<"mastery new gold "<<countRooms-firstGold<<" hunts "<<hunts<<" repeated transitions "<<repeated
        <<" excluded_adjustments_s "<<shared/60.<<" new_adjustments_s "<<(net-first)/60.
        <<" resolution_s "<<(p.activeFlight-flight)/60.<<" aim_wall_s "<<p.aimWall-sharedWall-firstWall<<endl;
    cout<<"combined net_adjustments_s "<<net/60.<<" net_aim_wall_s "<<p.aimWall-sharedWall
        <<" instant_resolution_s "<<p.activeFlight/60.<<endl;
}
int main(int argc,char** argv){
    string mode=argc==2?argv[1]:"fast";
    bool sprint=mode=="sprint",sample=mode=="short";
    bool mastery=mode=="mastery"||mode=="mastery-fast";
    ifstream solutions("tests/gold.txt");
    Plan plans[countRooms];
    for(int i=0;i<countRooms;i++){
        auto& gold=plans[i].gold;
        gold=goldRoute(solutions,i);
        if(sample){plans[i].rescue=gold;continue;}
        auto rescue=rescueRoute(i,sprint,mastery);
        size_t limit=mastery?par[i]:gold.size();
        plans[i].rescue=rescue.empty()||rescue.size()>limit?gold:rescue;
    }
    Play p(mode=="realtime"||mode=="mastery"||sample,mode);
    p.instant=sprint||mastery;
    auto& g=p.g;
    if(sample)g.load(71); // Isolated Daybreak rendering check, never counted in a campaign.
    for(int i=g.room;i<countRooms;i++){
        p.pad=bool((i/3)%2);
        assert(g.room==i&&!g.b.shots&&!g.paused);
        if(i%12==0||i==countRooms-1)p.frame("room-"+roomID(i));
        for(auto target:plans[i].rescue){
            if(mastery)plans[i].changes.push_back(change(p,target));
            else p.shot(target);
            if(g.mode==Won)break;
        }
        assert(g.mode==Won&&g.b.rescued==g.b.total);
        plans[i].stars=g.b.stars;
        p.stars+=g.b.stars;p.puffs+=g.b.rescued;
        cout<<"rescue "<<roomID(i)<<" "<<rooms[i].name<<" "<<g.b.shots<<" throws, "<<g.b.rescued<<" safe, stars "
            <<g.b.stars<<"/"<<g.b.goal<<" active_s "<<p.active/60.<<" resolution_s "<<p.activeFlight/60.
            <<" wall_s "<<Seconds(Clock::now()-p.start).count()<<endl;
        if(sample){p.report();return 0;}
        if(i==countRooms-1||i==0)p.frame("clear-"+roomID(i));
        if(i<countRooms-1)p.tap(Go);
    }
    p.tap(Go);assert(g.panel==Ending);p.frame("ending");
    if(mastery)masteryPass(p,plans);
    else p.tap(Undo);
    assert(p.app.audio.samples>0);
    p.pad=true;p.tap(Start);p.tap(Up);p.tap(Go);assert(g.quit);
    if(!mastery)cout<<"first clears "<<countRooms<<", no revisits, exit via gamepad pause menu OK\n";
    p.report();
    if(mastery){
        Saves saved;Game restored;
        saved.directory=p.app.saves.directory;saved.open(restored);
        assert(!restored.saveError&&restored.goldCount()==countRooms&&restored.record==g.record);
        cout<<"all gold records reloaded after pause exit OK"<<endl;
        return 0;
    }
    if(!sprint)assert(p.active>=1800*60);
    if(p.real)assert(p.activeWall>=1800);
}
#endif
