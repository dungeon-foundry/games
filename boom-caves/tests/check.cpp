#include <set>
#define CHECKS_ONLY
#include "play.cpp"

static void verifyAudio(Play& p){
    for(auto& clip:p.app.audio.clips){
        double energy=0;
        for(float v:clip){assert(isfinite(v)&&abs(v)<=1.5);energy+=v*v;}
        assert(energy>0&&clip.size()<24000);
    }
    p.tap(Silent);int before=p.app.audio.samples;
    p.tap(Up);p.tap(Down);p.step(10);
    assert(p.g.muted&&before==p.app.audio.samples);
    p.tap(Silent);p.step(10);assert(p.app.audio.samples>before);
}
static void mutedAim(){
    Game g;Paint paint{};
    g.b.aim={15,0,0}; // 75 degrees, power 1 in Hello Hollow
    V hit=predict(g.b,g.b.aim).p;
    auto checkSpark=[&]{
        paint.draw(g,true);
        assert(paint.pix[int(hit.y)][int(hit.x)]==(paper|0xff000000));
        if(g.saveError||g.recovered)assert(paint.pix[205][11]==(gold|0xff000000)); // warning under launcher
    };
    g.key(Silent);assert(g.muted&&g.notice);
    for(int ticks=g.notice;ticks>=0;ticks--){
        checkSpark();
        g.tick();
    }
    assert(!g.notice);
    for(auto error:{ReadFailed,WriteFailed}){g.saveError=error;checkSpark();}
    g.saveError=NoError;
    for(auto recovery:{BackupLoaded,NoValidSave}){g.recovered=recovery;checkSpark();}
}
static void hiddenChoir(){
    Game g;Paint paint{};
    g.load(56);g.key(Silent);
    // Sample the gold rim on the right edge of each pearl.
    auto marked=[&](int x,int y){return paint.pix[y][x+10]==(gold|0xff000000);};
    paint.draw(g,true);
    assert(marked(136,184));
    for(int y:{72,136,200})assert(!marked(216,y));
    // Two low bank shots open the ice. The third links the pearls with one puff left.
    g.b.aim={1,1,1};
    for(int shot=1;shot<=3;shot++){
        g.key(Go);
        while(g.resolving()||!g.fx.empty())g.tick();
        paint.draw(g,true);
        assert(g.mode==Aiming&&marked(136,184)==(shot<3));
    }
    assert(g.b.rescued==g.b.total-1);
    assert(string(rooms[g.room].tip)=="PEARLS LINK THROUGH STONE");
    g.key(Undo);paint.draw(g,true);assert(marked(136,184));
}
static void press(App& app,Key key,bool pad=false){
    event(key,pad,true);app.input();
    if(!app.g.quit){event(key,pad,false);app.input();}
}
static void closeWindow(App& app,Uint32 type=SDL_EVENT_QUIT){
    SDL_Event e{};e.type=type;assert(SDL_PushEvent(&e));app.input();
    if(!app.g.quit)app.input();
}
static void repeatKey(App& app,Key k){
    SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;
    e.key.scancode=keys[k];e.key.repeat=true;
    assert(SDL_PushEvent(&e));app.input();
}
static void unplug(App& app,Panel panel){
    assert(app.g.gamepad);
    event(Left,true,true);app.input();
    assert(app.held[Left]);
    SDL_Event e{};e.type=SDL_EVENT_GAMEPAD_REMOVED;
    assert(SDL_PushEvent(&e));app.input();
    event(Left,true,false);app.input();
    assert(!app.g.gamepad&&!app.held[Left]&&app.g.paused&&app.g.panel==panel);
    assert(!app.g.quit&&!app.g.discard);
}
static void stickTest(){
    assert(string(Paint::faceLabel(pad(SDL_GAMEPAD_BUTTON_EAST)))=="A");
    assert(string(Paint::faceLabel(pad(SDL_GAMEPAD_BUTTON_SOUTH)))=="B");
    assert(string(Paint::faceLabel(pad(SDL_GAMEPAD_BUTTON_NORTH)))=="X");
    assert(string(Paint::faceLabel(pad(SDL_GAMEPAD_BUTTON_WEST)))=="Y");
    App app;assert(app.init());auto& g=app.g;
    app.saves.directory/="stick";
    assert(fs::create_directory(app.saves.directory));
    auto axis=[&](int axis,int value){
        SDL_Event e{};e.type=SDL_EVENT_GAMEPAD_AXIS_MOTION;
        e.gaxis.axis=axis;e.gaxis.value=value;
        assert(SDL_PushEvent(&e));app.input();
    };
    int x=SDL_GAMEPAD_AXIS_LEFTX,y=SDL_GAMEPAD_AXIS_LEFTY;
    axis(SDL_GAMEPAD_AXIS_RIGHTX,32000);axis(x,12000);
    assert(!g.gamepad&&g.b.aim.p==7);
    axis(x,25000);axis(y,-24000);axis(x,13000);
    assert(g.b.aim.p==8&&g.b.aim.a==10);
    event(Right,true,true);axis(x,0);assert(app.held[Right]&&g.b.aim.p==8);
    axis(x,22000);event(Right,true,false);axis(y,0);
    for(int i=0;i<16;++i)app.update();
    assert(g.b.aim.p==9&&g.b.aim.a==10);
    axis(x,-24000);axis(x,0);assert(g.b.aim.p==8&&!app.held[Left]);
    axis(y,-23000);press(app,Start,true);axis(y,-22000);axis(y,0);
    assert(g.paused&&!g.menu);
    for(int i=0;i<3;i++){axis(y,24000);axis(y,0);}
    press(app,Go,true);assert(!g.paused&&g.b.aim.p==7);
    g.unlocked=16;press(app,Start,true);
    for(int i=0;i<2;i++){axis(y,24000);axis(y,0);}
    press(app,Go,true);
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI,"0");
    SDL_SetHint(SDL_HINT_JOYSTICK_IOKIT,"0");
    SDL_SetHint(SDL_HINT_JOYSTICK_MFI,"0");
    assert(SDL_InitSubSystem(SDL_INIT_GAMEPAD));
    auto attach=[&](){
        SDL_VirtualJoystickDesc desc;SDL_INIT_INTERFACE(&desc);
        desc.type=SDL_JOYSTICK_TYPE_GAMEPAD;desc.naxes=SDL_GAMEPAD_AXIS_COUNT;desc.nbuttons=SDL_GAMEPAD_BUTTON_COUNT;
        SDL_JoystickID id=SDL_AttachVirtualJoystick(&desc);app.input();
        assert(id&&app.controller&&g.gamepad&&SDL_GetGamepadID(app.controller)==id);
        return id;
    };
    auto padAxis=[&](int axis,int value){
        assert(SDL_SetJoystickVirtualAxis(SDL_GetGamepadJoystick(app.controller),axis,value));app.input();
    };
    auto first=attach();
    padAxis(y,24000);padAxis(x,23000);
    assert(g.panel==Map&&g.cursor==12&&app.held[Down]);
    assert(SDL_DetachVirtualJoystick(first));app.input();
    assert(!app.controller&&!g.gamepad&&g.paused&&g.panel==Map);
    assert(attach()!=first&&g.cursor==12&&app.stick[0]==None&&app.stick[1]==None);
    for(int i=0;i<4;i++)assert(!app.held[i]&&!app.sources[i]);
    padAxis(y,-24000);assert(g.cursor==0);padAxis(y,0);
    press(app,Start,false);
    for(int i=0;i<20;i++)app.update();
    assert(!g.paused&&g.b.aim.p==7&&g.b.aim.a==9);
    padAxis(y,24000);assert(g.b.aim.a==8);
    press(app,Start,false);padAxis(y,0);padAxis(y,-26000);assert(g.menu==6);
    assert(SDL_SetJoystickVirtualButton(SDL_GetGamepadJoystick(app.controller),SDL_GAMEPAD_BUTTON_SOUTH,true));
    app.input();assert(g.quit&&!g.saveError);
    cout<<"Left stick, D-pad overlap, drift, diagonal aim, repeat, pause, atlas, retry, virtual reopen and exit OK\n";
}
static void prompt(App& app,const string& name){
    int w,h;assert(SDL_GetRenderOutputSize(app.renderer,&w,&h)&&w==640&&h==480);
    app.render(("evidence/v1.1.2/checks/"+name+".png").c_str());
    for(int y=216;y<240;y++)for(auto pixel:app.paint.pix[y])assert(pixel==(ink|0xff000000));
}
static void failedQuit(App& app){
    auto& g=app.g;
    auto& s=app.saves;
    auto tmp=s.directory/"grotto.tmp";
    assert(fs::create_directory(tmp));
    int generation=s.serial;
    press(app,Exit);
    assert(g.paused&&g.panel==SaveFailed&&!g.quit&&g.saveError==WriteFailed);
    prompt(app,"failed-quit");
    press(app,Go,true);assert(!g.quit&&s.serial==generation);
    prompt(app,"failed-pad");
    unplug(app,SaveFailed);
    repeatKey(app,Retry);assert(g.panel==SaveFailed&&!g.quit);
    press(app,Retry);press(app,Retry);
    assert(g.panel==ConfirmDiscard&&!g.quit&&!g.discard);
    prompt(app,"confirm");
    press(app,Undo);assert(g.paused&&g.panel==SaveFailed);
    press(app,Undo);assert(!g.paused&&!g.quit);
    closeWindow(app);
    assert(g.paused&&g.panel==SaveFailed&&!g.quit);
    press(app,Retry,true);unplug(app,ConfirmDiscard);press(app,Exit);
    assert(g.panel==SaveFailed&&!g.quit);
    press(app,Retry);assert(g.panel==ConfirmDiscard);
    assert(fs::remove(tmp));closeWindow(app);
    assert(g.quit&&!g.saveError&&s.serial==generation+1);
    Saves reopened;reopened.directory=s.directory;
    Game restored;reopened.open(restored);
    assert(reopened.serial==s.serial&&restored.b.shots==g.b.shots);
}
static void nestedSaveTests(){
    // The test runner always creates a *fresh* directory inside build.
    checkDrivers();
    fs::path dir=getenv("BOOM_CAVES_SAVE");
    assert(fs::canonical(dir).parent_path()==fs::canonical("build")&&fs::is_empty(dir));
    stickTest();
    mutedAim();
    hiddenChoir();
    {
        Play p(false);auto& g=p.g;
        assert(!g.assist);
        p.tap(Start);p.tap(Up);p.tap(Up);p.tap(Go);p.tap(Start);
        assert(g.assist);p.frame("assisted");
        p.frame();verifyAudio(p);
        p.tap(Go);p.step(6);
        assert(g.mode==Flying);
        p.verifyMenus();
        p.tap(Undo);assert(g.mode==Aiming&&g.b.shots==0);
        event(Up,false,true);p.step(23);event(Up,false,false);p.frame();
        assert(g.b.aim.a>10);
        p.tap(Retry);assert(g.b.aim.a==9);
        p.pad=true;
        event(Up,true,true);event(Right,true,true);p.frame();
        assert(g.b.aim.a==10&&g.b.aim.p==8);
        event(Up,true,false);p.step(20);event(Right,true,false);p.frame();
        assert(g.b.aim.a==10&&g.b.aim.p>8&&!p.app.held[Right]);
        p.tap(Retry);
        p.shot(g.b.aim);
        assert(g.b.rescued==1&&!g.history.empty());
        p.tap(Retry);assert(!g.b.shots);
        Game copy;
        assert(Saves::unpack(Saves::pack(g,3),copy)==3&&copy.assist);
        copy.key(Undo);assert(copy.b.shots==1&&copy.b.rescued==1);
        p.tap(Undo);assert(g.b.shots==1);
        p.tap(Go);assert(g.mode==Flying);
        p.pad=false;p.tap(Exit);assert(g.quit);
    }
    {
        App app;assert(app.init());auto& g=app.g;
        assert(g.b.rescued==1&&g.b.shots==1&&g.mode==Aiming&&g.history.size()==1);
        event(Undo,true,true);app.input();app.update();app.render();
        assert(g.b.rescued==0&&g.b.shots==0&&g.mode==Aiming);
        event(Undo,true,false);app.input();
        event(Go,false,true);app.input();
        for(int i=0;i<320&&g.mode!=Aiming;i++){app.update();app.render();}
        assert(g.b.rescued==1&&g.b.shots==1&&g.mode==Aiming);
        failedQuit(app);
    }
    auto damage=[&](fs::path slot){ofstream out(slot,ios::trunc);out<<"torn write";};
    {
        Saves s;s.directory=dir;Game before;s.open(before);
        assert(before.b.rescued==1);damage(s.slot(s.serial));
    }
    {
        App app;assert(app.init());
        assert(app.g.recovered==BackupLoaded&&app.g.b.rescued==1);
        app.render("evidence/v1.1.2/checks/recovered.png");
        assert(!app.g.saveError);
        damage(dir/"grotto.tmp"); // abandoned temporary file must never be treated as a save
        event(Retry,true,true);app.input();app.update();app.render();
        assert(app.g.b.shots==0&&!app.g.saveError&&!app.g.recovered);
        event(Undo,true,true);app.input();assert(app.g.b.shots==1);
        assert(fs::create_directory(dir/"grotto.tmp"));
        press(app,Exit);assert(!app.g.quit&&app.g.panel==SaveFailed);
        press(app,Retry,true);press(app,Retry,true);
        assert(!app.g.quit&&app.g.panel==ConfirmDiscard);
        prompt(app,"confirm-pad");
        press(app,Type,true);assert(app.g.quit&&app.g.discard);
        assert(fs::remove(dir/"grotto.tmp"));
    }
    damage(dir/"grotto-a.sav");damage(dir/"grotto-b.sav");
    {
        App app;assert(app.init());
        assert(app.g.recovered==NoValidSave&&app.g.room==0&&app.g.b.shots==0);
        app.render("evidence/v1.1.2/checks/damaged.png");
        event(Go,true,true);app.input();app.update();app.render();assert(app.g.mode==Flying);
        SDL_Event e{};e.type=SDL_EVENT_WINDOW_FOCUS_LOST;SDL_PushEvent(&e);app.input();
        auto pos=app.g.bomb.pos;app.update();app.render();
        assert(app.g.paused&&(app.g.bomb.pos-pos).sq()==0);
    }
    {
        Saves blocked;blocked.directory=dir/"grotto-a.sav";Game g;
        blocked.open(g);assert(g.saveError);blocked.write(g);assert(g.saveError);
    }
    cout<<"Audio clip bounds, mute, pause, keyboard, held D-pad equivalent, injected pad buttons, focus loss, undo, restart, exit OK\n"
        <<"Mid-flight restore, persisted history, torn save, stale temp, both slots corrupt, invalid destination, retry, discard OK\n";
}
static void deniedReads(){
    // Only the fresh isolated directory already checked by nestedSaveTests.
    Saves slots;slots.directory=getenv("BOOM_CAVES_SAVE");
    Game old,newer;
    newer.key(Go);newer.key(Go);assert(newer.b.rescued==1);
    const string first=Saves::pack(old,1),last=Saves::pack(newer,2);
    auto a=slots.slot(1),b=slots.slot(2);
    ofstream(a)<<first;ofstream(b)<<last;
    auto bytes=[](const fs::path& file){
        ifstream input(file,ios::binary);
        return string(istreambuf_iterator<char>(input),{});
    };
    enum Denied {Both,Newest,Oldest,Metadata};
    for(auto denied:{Both,Newest,Oldest,Metadata}){
        if(denied==Metadata){
            fs::permissions(slots.directory,fs::perms::owner_read|fs::perms::owner_write);
            error_code ec;auto status=fs::symlink_status(a,ec);
            assert(ec==errc::permission_denied&&!fs::status_known(status));
        }else{
            if(denied!=Newest)fs::permissions(a,fs::perms::owner_write);
            if(denied!=Oldest)fs::permissions(b,fs::perms::owner_write);
            assert(bool(ifstream(a))==(denied==Newest)&&bool(ifstream(b))==(denied==Oldest));
            assert(ofstream(slots.directory/"write-test"));
        }
        App app;assert(app.init());auto& g=app.g;
        int generation=denied==Oldest?2:denied==Newest?1:0;
        assert(app.saves.serial==generation&&g.saveError==ReadFailed&&!g.recovered);
        assert(g.paused&&g.panel==SaveFailed);
        app.update();
        if(denied==Newest)prompt(app,"protected");
        press(app,Undo);assert(!g.paused);
        press(app,Silent);app.update();assert(g.saveError==ReadFailed&&!g.dirty);
        closeWindow(app);assert(!g.quit&&g.panel==ConfirmDiscard);
        if(denied==Metadata)fs::permissions(slots.directory,fs::perms::owner_all);
        for(auto f:{a,b})fs::permissions(f,fs::perms::owner_read|fs::perms::owner_write);
        assert(bytes(a)==first&&bytes(b)==last);
        press(app,Undo);assert(g.paused&&g.panel==SaveFailed);
        press(app,Undo);press(app,Retry);app.update();
        press(app,Exit);press(app,Go,true);
        assert(!g.quit&&g.panel==ConfirmDiscard&&app.saves.serial==generation);
        press(app,Undo,true);assert(g.panel==SaveFailed);
        if(denied==Newest)prompt(app,"protected-pad");
        press(app,Retry);app.render();press(app,Type);assert(g.quit&&g.discard);
        assert(bytes(a)==first&&bytes(b)==last);
    }
    {
        App app;assert(app.init());app.update();
        assert(app.saves.serial==2&&app.g.b.rescued==1&&!app.g.saveError&&!app.g.recovered);
        assert(bytes(a)==first&&bytes(b)==last);
    }
    istringstream shortRead(last.substr(0,last.size()-1));
    assert(Saves::readCheckpoint(shortRead,last.size(),old)<0);
    assert(fs::remove(a));
    Game loaded;slots.open(loaded);
    assert(slots.serial==2&&!loaded.recovered&&!loaded.saveError);
    slots.write(loaded);assert(slots.serial==3&&fs::exists(a));
    string future="BOOM3 different fields\n";
    future=to_string(Saves::check(future))+"\n"+future;
    ofstream(b)<<future;
    string known=bytes(a);
    {
        App app;assert(app.init());auto& g=app.g;
        app.update();
        assert(g.paused&&g.panel==SaveFailed&&g.saveError==ReadFailed&&!g.recovered);
        assert(app.saves.serial==3&&g.b.rescued==1);
        event(Exit,false,true);event(Type,false,true);app.input();app.input();
        assert(!g.quit&&!g.discard&&g.panel==ConfirmDiscard);
        event(Type,false,false);event(Exit,false,false);app.input();
        repeatKey(app,Type);repeatKey(app,Exit);
        closeWindow(app,SDL_EVENT_WINDOW_CLOSE_REQUESTED);closeWindow(app);
        assert(g.panel==ConfirmDiscard&&!g.quit&&!g.discard);
        prompt(app,"protected-exit");
        repeatKey(app,Type);assert(!g.quit&&!g.discard);
        press(app,Undo);press(app,Undo);assert(!g.paused);
        press(app,Silent);app.update();
        press(app,Start,true);press(app,Up,true);press(app,Go,true);
        assert(g.panel==ConfirmDiscard&&!g.quit&&!g.discard);
        prompt(app,"protected-exit-pad");
        unplug(app,ConfirmDiscard);prompt(app,"protected-unplugged");
        press(app,Start);assert(g.panel==SaveFailed);
        press(app,Undo);
        SDL_Event close{};close.type=SDL_EVENT_WINDOW_CLOSE_REQUESTED;assert(SDL_PushEvent(&close));
        event(Type,true,true);app.input();app.render();app.input();
        assert(g.paused&&g.panel==ConfirmDiscard&&!g.quit);
        event(Type,true,false);app.input();
        press(app,Type,true);assert(g.quit&&g.discard);
        assert(bytes(a)==known&&bytes(b)==future);
    }
    cout<<"Checksummed unknown version protected, repeated Q/close, cancel, pause exit, explicit discard and unplug in both save dialogs OK\n";
    cout<<"Denied reads (both, newer, older), metadata denial, short read, protected startup/autosave/quit, restored bytes, newest reload and missing slot OK\n";
}
// Take the original straight-shot route through Skylight, leaving the star.
static void huntAndRestart(){
    Game g;g.load(2);g.unlocked=2;g.record[0]=g.record[1]=-1;
    for(Aim a:vector<Aim>{{7,5},{14,6},{14,7},{13,11}}){
        g.b.aim=a;g.key(Go);g.key(Go);
    }
    assert(g.mode==Won&&!g.b.stars&&g.unlocked==3);
    App app;assert(app.init());
    for(bool pad:{false,true}){
        app.g=g;
        press(app,Left,pad);
        assert(app.g.gamepad==pad);
        repeatKey(app,Go);repeatKey(app,Type);
        assert(app.g.mode==Won&&app.g.room==2);
        prompt(app,pad?"won-pad":"won");
        press(app,Type,pad);assert(app.g.hunting);
        app.g=g;
        press(app,Go,pad);assert(app.g.room==3);
        app.g.assist=pad;
        press(app,Go,pad);press(app,Go,pad);
        assert(app.g.mode==Won&&app.g.record[3]==1&&app.g.goldCount()==1);
        prompt(app,pad?"gold-pad":"gold");
    }
    unplug(app,Pause);
    cout<<"640x480 clear controls, both hint modes, keyboard repeats, unplug pause and equal gold with assist OK\n";
    g.key(Type);
    assert(g.hunting&&g.mode==Aiming);
    Game resumed;
    assert(Saves::unpack(Saves::pack(g,12),resumed)==12);
    for(Game* test:{&g,&resumed}){
        auto& h=*test;
        assert(h.hunting&&h.b.shots==4);
        h.key(Start);h.key(Down);h.key(Down);h.key(Down);h.key(Go);
        assert(h.mode==Won&&!h.hunting&&h.b.shots==4&&h.record[2]==-1);
        h.key(Retry);h.key(Undo);assert(h.mode==Won);
        h.key(Type);h.key(Retry);h.key(Undo);assert(h.hunting);
        h.key(Go);h.key(Start);h.key(Down);h.key(Down);h.key(Down);h.key(Go);
        assert(h.mode==Won&&h.b.shots==4);
        h.key(Go);assert(h.room==3);
    }
    // A real 1.0 board after one toss in Crooked Path, with the original tile order.
    ostringstream old;
    old<<"BOOM1 21 62 71 1 0 0\n";
    for(int i=0;i<72;i++)old<<"-1 ";
    old<<"\n1 2 7 0 ###########hhh#hhh#HzH#HHHoHHH*HoHfHfHrrrHHHrorHHHrrrHoH\n";
    Game migrated;
    assert(Saves::unpack(to_string(Saves::check(old.str()))+"\n"+old.str(),migrated)==21);
    assert(migrated.muted&&migrated.b.shots==1&&migrated.unlocked==72&&!migrated.assist);
    cout<<"End Hunt from 1-3, resume, cancel mid-flight, restart undo, BOOM1 6-3 and old finale OK\n";
}
static void chainRules(){
    for(char id:string("fzvp")){
        Board relay;relay.put(6,7,id);
        vector<Wave> next;
        explode(relay,{{104,120},34,2},'1',next,[](Tile,bool){});
        assert(next.size()==1&&next[0].source==id&&next[0].banks==2);
    }
    Board b;b.put(7,6,'1');b.put(8,6,'2');b.put(9,6,'3');
    resolve(b,{{120,104},48});assert(b.rescued==1);
    b.put(8,7,'v');b.put(8,8,'z');b.put(9,8,'v');
    assert(resolve(b,{{136,120},34})==4&&b.rescued==3);
    Board bank;bank.put(6,7,'f');bank.put(8,7,'B');bank.put(7,8,'b');
    auto skip=bank;
    resolve(bank,{{104,120},34,1});assert(bank.rescued==1);
    resolve(skip,{{104,120},34,2});assert(skip.rescued==2);
    // A straight opening that chipped 4-2 and the old 6-3 now hits different geometry.
    Aim low{2,7,0};
    auto a=makeRoom(37),c=makeRoom(62);
    assert((predict(a,low).p-predict(c,low).p).sq()>100);
    Game regular;regular.load(3);regular.key(Go);
    Game instant=regular;
    while(regular.resolving())regular.tick();
    instant.key(Go);
    assert(regular.chainCount>1&&regular.mode==Won&&instant.mode==Won);
    assert(Saves::pack(regular,1)==Saves::pack(instant,1));
    cout<<"Numbered waves, bank inheritance, column to row, separate openings and instant finish OK\n";
}
static void checkRoute(int i,const vector<Aim>& path){
    Game g;g.load(i);
    for(auto a:path){
        if(g.mode==Won)g.key(Type);
        assert(g.mode==Aiming);
        g.b.aim=a;g.key(Go);
        while(g.resolving())g.tick();
    }
    assert(g.mode==Won&&g.b.stars==g.b.goal&&g.record[i]>0&&g.record[i]<=par[i]);
}
static string layout(const Board& b){
    string grid(260,'.');
    for(auto obj:b.tiles)grid[int(obj.pos.y/16)*20+int(obj.pos.x/16)]=obj.id;
    return grid;
}
int main(){
    nestedSaveTests();deniedReads();huntAndRestart();chainRules();
    int tests=0,flightMax=0,chainMax=0,puffs=0,stars=0,alternates=0,under=0;
    set<string> layouts;
    ifstream solutions("tests/gold.txt");
    for(int i=0;i<countRooms;++i){
        auto board=makeRoom(i);
        assert(layouts.insert(layout(board)).second);
        assert(board.total>0&&board.goal>0);
        puffs+=board.total;stars+=board.goal;
        auto path=goldRoute(solutions,i);
        checkRoute(i,path);
        if(int(path.size())<par[i])under++;
        auto first=predict(board,path.front());
        bool alternate=false;
        int triggers=0;
        for(auto ob:board.tiles)if(ob.id=='p'||ob.id=='f'||ob.id=='z'||ob.id=='v')triggers++;
        for(int a=1;a<=17;a++)for(int p=0;p<=13;p++)for(int b=0;b<=2;b++){
            Board trial=board;
            Flight f(Aim{a,p,b});
            while(!f.stopped){
                f.step(board);assert(f.t<=224&&f.bounce>=0&&!f.solid(board,f.pos));
            }
            flightMax=max(flightMax,f.t);
            vector<V> banks;
            auto preview=predict(board,{a,p,b},nullptr,&banks);
            assert((preview.p-f.pos).sq()==0&&int(banks.size())==b-f.bounce);
            int count=resolve(trial,{f.pos,radius,b-f.bounce});
            assert(count<=1+triggers);
            chainMax=max(chainMax,count);
            int safe=trial.rescued;
            for(size_t j=0;j<trial.tiles.size();j++){
                safe+=puffTile(trial.tiles[j].id);
                if(board.tiles[j].id=='#')assert(trial.tiles[j].id=='#');
            }
            assert(safe==trial.total);
            // Independently replace the first impact by one at least half a cell away.
            if(!alternate&&(f.pos-first.p).sq()>=64){
                for(size_t k=1;k<path.size();k++)resolve(trial,predict(trial,path[k]));
                if(trial.rescued==trial.total&&trial.stars==trial.goal){
                    auto other=path;other[0]={a,p,b};checkRoute(i,other);
                    alternate=true;
                }
            }
            ++tests;
        }
        alternates+=alternate;
    }
    assert(alternates>0&&under>0);
    cout<<"Opening grid checks "<<tests<<" longest flight "<<flightMax<<" steps peak blasts "<<chainMax
        <<" unique rooms "<<countRooms<<" creatures "<<puffs<<" stars "<<stars<<" all fixed gold routes valid, "
        <<under<<" under par, "<<alternates<<" alternative gold openings\n";
}
