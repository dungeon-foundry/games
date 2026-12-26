enum {FIELD,PAUSE,GUIDE,SAVE_FAIL,PICNIC};
enum {KEYBOARD=1,ALT_KEY=2,BUTTON=4,STICK=8};
enum {STRIDE=10,HOP=9,HUG=38,CELEBRATE=24,RESTART=48};
static int mode,menu,running=1,pad,tick,stepCount;
static SDL_Gamepad *gamepad;
static int held[KEYS],stick[2],axis=-1,neutral,direction=-1,queued=-1;
static int cool,faceDir,look=1,bump,idle,notice;
static int debris[N],pieces,age,picked,celebration,restart;
typedef struct {int path[N],length,time;} Run;
static Run kits[KITS];
static SDL_AudioStream *audio;
enum {DIG,CHIRP,CRUNCH,THUD,KISS};
static void sound(int kind){
    if(save.quiet||!audio)return;
    float a[6000],v=0;
    unsigned noise=17;
    int n=kind==KISS?6000:kind==CRUNCH?4500:2400;
    for(int i=0;i<n;i++){
        float t=(float)i/n,e=(1-t)*(1-t);
        noise=noise*1664525u+1013904223u;
        float grit=(noise>>16)/32768.f-1;
        switch(kind){
        case DIG:v+=.02f+.07f*e;a[i]=.16f*sinf(v)+.20f*grit*e;break;
        case THUD:v+=.044f;a[i]=.24f*sinf(v)+.07f*sinf(3*v);break;
        case CRUNCH:v+=.09f*e;a[i]=.2f*sinf(v)+.32f*grit*fabsf(sinf(14*t));break;
        default:v+=kind==KISS?.16f+.15f*t:.27f-.12f*t;
            a[i]=.18f*sinf(v)+.05f*sinf(2*v);
        }
        a[i]*=e;
    }
    if(SDL_GetAudioStreamQueued(audio)>8000)SDL_ClearAudioStream(audio);
    SDL_PutAudioStreamData(audio,a,n*sizeof *a);
}
static int complete(void){return save.home==(1<<count)-1;}
static int linked(int i){return (save.home&(1<<i))||kits[i].length;}
static int allLinked(void){
    for(int i=0;i<count;i++)if(!linked(i))return 0;
    return 1;
}
static void connectKits(void){
    int parent[N],queue[N];
    flood(mother,OPEN,parent,queue);
    for(int i=0;i<count;i++){
        int p=babies[i];
        if(linked(i)||parent[p]<0)continue;
        Run *r=&kits[i];
        do{r->path[r->length++]=p;}while((p=parent[p])!=mother);
        r->path[r->length]=mother;
        // Stagger arrivals on shared stretches, including a shorter path
        // joining an earlier rescue. Start together when distances allow.
        int arrival=r->length*HOP;
        for(int j=0;j<count;j++){
            Run *other=&kits[j];
            if(j==i||!other->length)continue;
            int gap=arrival-(other->length*HOP-other->time);
            if(abs(gap)<18){
                arrival+=18-gap;
                j=-1;
            }
        }
        r->time=r->length*HOP-arrival;
    }
}
static int hint(void){
    int parent[N],queue[N],n=flood(save.pos,SOIL,parent,queue);
    for(int j=1;j<n;j++)for(int i=0;i<count;i++){
        if(linked(i)||queue[j]!=babies[i])continue;
        int p=queue[j];
        while(parent[p]!=save.pos)p=parent[p];
        for(int d=0;d<4;d++)if(neighbor(save.pos,d)==p)return d;
    }
    return -1;
}
static void page(int m){
    mode=m;restart=0;direction=queued=-1;neutral=axis>=0;
    // Carry held directions across menus until every source releases.
    for(int k=(m==FIELD||m==PICNIC)?0:PICK;k<KEYS;k++)held[k]=0;
}
static void resumeGame(void){page(save.picnic?PICNIC:FIELD);}
static void beginBoard(void){
    memset(kits,0,sizeof kits);
    cool=bump=idle=pieces=0;look=1;
    connectKits();
    resumeGame();
}
static void advanceBoard(void){
    if(mode==PICNIC)fresh(0);
    else if(save.site+1==COUNT)save.picnic=1;
    else fresh(save.site+1);
    beginBoard();dirty=1;checkpoint();sound(CHIRP);
}
static void step(int d){
    if(allLinked())return;
    if(d==PICK)d=hint();
    if(d<0)return;
    faceDir=d;if(dx[d])look=dx[d];
    int p=neighbor(save.pos,d);
    idle=0;
    if(p<0||tile(p)=='#'){
        bump=9;direction=-1;sound(THUD);return;
    }
    bump=0;save.pos=p;dirty=1;stepCount++;cool=STRIDE;
    if(!tunnel(p)){
        int parent[N];
        pieces=1;debris[0]=p;age=0;
        if(tile(p)=='C')pieces=flood(p,CARROT,parent,debris);
        for(int i=0;i<pieces;i++)save.dug[debris[i]]=1;
        picked=flowerAt(p);
        if(picked)save.flowers[save.site]=1;
        sound(pieces>1?CRUNCH:picked?CHIRP:DIG);
        connectKits();
    }
    if(allLinked()||stepCount%12==0)checkpoint();
}
static void saveExit(void){
    checkpoint();
    if(!writeError){running=0;return;}
    page(SAVE_FAIL);menu=0;
}
static void menuKey(int k){
    int accept=k==PICK,back=k==BACK||k==START;
    int delta=k==UP||k==LEFT?-1:k==DOWN||k==RIGHT?1:0;
    switch(mode){
    case PAUSE:
        if(back){resumeGame();break;}
        menu=(menu+delta+5)%5;
        if(!accept)break;
        switch(menu){
        case 0:resumeGame();break;
        case 1:page(GUIDE);break;
        case 2:save.quiet^=1;dirty=1;if(save.quiet&&audio)SDL_ClearAudioStream(audio);sound(CHIRP);break;
        case 3:save.swapped^=1;dirty=1;page(PAUSE);break;
        case 4:saveExit();break;
        }
        break;
    case SAVE_FAIL:
        if(back){menu=0;page(PAUSE);}
        if(delta)menu^=1;
        if(accept){if(menu)running=0;else saveExit();}
        break;
    case GUIDE:if(accept||back)page(PAUSE);break;
    }
}
static void pauseGame(void){
    if(mode==FIELD||mode==PICNIC){menu=0;page(PAUSE);}
    checkpoint();
}
static void press(int key,int down,int source){
    int was=held[key];
    if(down)held[key]|=source;else held[key]&=~source;
    if(!!was==!!held[key])return;
    if(!down){
        if(key==PICK)restart=0;
        // A stick can briefly cross the other axis on its way to center.
        if(source==STICK&&queued==key)queued=-1;
        if(direction==key){
            direction=-1;
            for(int d=0;d<4;d++)if(held[d])direction=d;
        }
        return;
    }
    if(mode!=FIELD&&mode!=PICNIC){
        // A diagonal is one menu gesture. Keep both presses for release tracking.
        if(key<PICK)for(int d=0;d<4;d++)if(d!=key&&held[d])return;
        menuKey(key);return;
    }
    if(key==START||key==BACK){pauseGame();return;}
    if(mode==PICNIC)return;
    if(complete()){
        if(key==PICK&&!celebration)advanceBoard();
        return;
    }
    direction=key;
    if(cool)queued=key; // Remember one new press, never repeat a released hold.
    else step(key);
}
static void tilt(int a,int value){
    if(a!=SDL_GAMEPAD_AXIS_LEFTX&&a!=SDL_GAMEPAD_AXIS_LEFTY)return;
    stick[a==SDL_GAMEPAD_AXIS_LEFTY]=value;
    if(neutral){
        if(abs(stick[0])>=10000||abs(stick[1])>=10000)return;
        neutral=0;
    }
    int major=abs(stick[1])>abs(stick[0]);
    if(axis>=0&&abs(stick[axis])>=10000&&abs(stick[major])<abs(stick[axis])+5500)major=axis;
    int old=axis;
    axis=abs(stick[major])>=(major==old?10000:16384)?major:-1;
    int d=axis<0?-1:axis?(stick[1]<0?UP:DOWN):(stick[0]<0?LEFT:RIGHT);
    static int active=-1;
    if(d==active)return;
    if(active>=0)press(active,0,STICK);
    active=d;
    if(d>=0){
        if(mode==PAUSE||mode==SAVE_FAIL)neutral=1;
        pad=1;press(d,1,STICK);
    }
}
static int faceButton(int key){
    return (key==PICK)^save.swapped?SDL_GAMEPAD_BUTTON_SOUTH:SDL_GAMEPAD_BUTTON_EAST;
}
static void event(SDL_Event *e){
    if(e->type==SDL_EVENT_QUIT||e->type==SDL_EVENT_WINDOW_CLOSE_REQUESTED){
        saveExit();
    }
    if(e->type==SDL_EVENT_WINDOW_FOCUS_LOST){
        memset(held,0,sizeof held);pauseGame();
    }
    if(e->type==SDL_EVENT_KEY_DOWN||e->type==SDL_EVENT_KEY_UP){
        const SDL_Scancode code[]={SDL_SCANCODE_UP,SDL_SCANCODE_RIGHT,SDL_SCANCODE_DOWN,SDL_SCANCODE_LEFT,SDL_SCANCODE_SPACE,SDL_SCANCODE_X,SDL_SCANCODE_ESCAPE,
                                  SDL_SCANCODE_W,SDL_SCANCODE_D,SDL_SCANCODE_S,SDL_SCANCODE_A,SDL_SCANCODE_Z,SDL_SCANCODE_BACKSPACE,SDL_SCANCODE_RETURN};
        if(!e->key.repeat)for(size_t i=0;i<SDL_arraysize(code);i++)if(e->key.scancode==code[i]){
            pad=0;press(i%KEYS,e->key.down,i<KEYS?KEYBOARD:ALT_KEY);
        }
    }
    if(e->type==SDL_EVENT_GAMEPAD_AXIS_MOTION&&(!gamepad||SDL_GetGamepadID(gamepad)==e->gaxis.which))
        tilt(e->gaxis.axis,e->gaxis.value);
    if(e->type==SDL_EVENT_GAMEPAD_BUTTON_DOWN||e->type==SDL_EVENT_GAMEPAD_BUTTON_UP){
        if(gamepad&&SDL_GetGamepadID(gamepad)!=e->gbutton.which)return;
        const int keys[]={SDL_GAMEPAD_BUTTON_DPAD_UP,SDL_GAMEPAD_BUTTON_DPAD_RIGHT,
            SDL_GAMEPAD_BUTTON_DPAD_DOWN,SDL_GAMEPAD_BUTTON_DPAD_LEFT,
            faceButton(PICK),faceButton(BACK),SDL_GAMEPAD_BUTTON_START};
        for(int i=0;i<KEYS;i++)if(e->gbutton.button==keys[i]){pad=1;press(i,e->gbutton.down,BUTTON);break;}
    }
    if(e->type==SDL_EVENT_GAMEPAD_ADDED&&!gamepad){
        gamepad=SDL_OpenGamepad(e->gdevice.which);
        if(gamepad)pad=1;
    }
    if(e->type==SDL_EVENT_GAMEPAD_REMOVED){
        if(gamepad&&SDL_GetGamepadID(gamepad)!=e->gdevice.which)return;
        if(!gamepad&&!pad)return;
        if(gamepad)SDL_CloseGamepad(gamepad);
        gamepad=NULL;pad=0;
        stick[0]=stick[1]=0;tilt(SDL_GAMEPAD_AXIS_LEFTX,0);
        memset(held,0,sizeof held);pauseGame();
    }
}
static void update(void){
    if(mode!=FIELD&&mode!=PICNIC)return;
    tick=(tick+1)%360000;
    if(notice)notice--;
    if(mode==PICNIC){
        if(held[PICK]&&++restart==RESTART)advanceBoard();
        return;
    }
    if(celebration)celebration--;
    if(age<24)age++;
    if(bump)bump--;
    if(cool)cool--;
    if(idle<600)idle++;
    for(int i=0;i<count;i++){
        Run *r=&kits[i];
        if(!r->length)continue;
        int hug=++r->time-r->length*HOP;
        if(hug==0)sound(KISS);
        if(hug==HUG){
            save.home|=1<<i;r->length=0;
            dirty=1;checkpoint();
            if(complete()){celebration=CELEBRATE;page(FIELD);}
        }
    }
    if(!cool&&!allLinked()){
        int d=queued>=0?queued:direction;
        queued=-1;
        if(d>=0)step(d);
    }
}
