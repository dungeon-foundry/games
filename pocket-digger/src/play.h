enum {FIELD,MAP,CABIN,ATLAS,LIST,PAUSE,GUIDE,RESET,HATCH,FINALE,SAVE_FAIL};
static int mode,prev,menu,region,choice,running=1,pad;
static SDL_Gamepad *gamepad;
static int stick[2]={-1,-1};
enum {KEYBOARD=1,ALT_KEY=2,BUTTON=4,STICK=8};
static int held[KEYS],tick,cool,lifting,swing,fx,fy,walkX,walkY,look=1;
static int toastTime,burst,pop,blockedTime,crumb,heldDir=-1,queued=-1;
static int badge,stepCount,ending,hints;
static char toast[80],toastTile;
static SDL_AudioStream *audio;
static int sounds;
static void sound(int kind){
    if(save.quiet||!audio)return;
    float a[7200],v=0;unsigned noise=17;
    for(int i=0;i<7200;i++){
        float t=i/7200.f,e=(1-t)*(1-t)*(1-t);
        noise=noise*1664525u+1013904223u;
        v+=kind==0?.019f+.085f*e:kind==1?.25f+.04f*t:kind==2?.045f+.14f*t:
           kind==3?.029f+.042f*t:kind==4?.31f+.22f*sinf(t*13):.032f;
        a[i]=e*(kind==0?.19f*sinf(v)+.27f*((noise>>16)/32768.f-1)*e:
           kind==3?.14f*sinf(v)+.1f*((noise>>16)/32768.f-1):
           .19f*sinf(v)+.06f*sinf(2.36f*v));
    }
    if(SDL_GetAudioStreamQueued(audio)>18000)SDL_ClearAudioStream(audio);
    if(SDL_PutAudioStreamData(audio,a,kind==0?10000:sizeof a))sounds++;
}
static void note(char tile,const char *s,int t){toastTile=tile;snprintf(toast,sizeof toast,"%s",s);toastTime=t;}
static void page(int m){
    mode=m;heldDir=queued=-1;lifting=0;memset(held,0,sizeof held);
}
static void enter(int n){
    save.site=n;save.atCabin=0;
    if(branch(n)>=SKY)save.bird=!g.miner;
    region=branch(n);choice=night(n)?4:n-first(region);
    walkX=walkY=toastTime=pop=swing=cool=burst=blockedTime=0;
    page(FIELD);
    if(n)note(0,night(n)?"NIGHT DIG  /  LINK THE THREE PINK STARS":regions[region].clue,200);
    dirty=1;checkpoint();
}
static int destination(void){
    if(g.loot&GEM){
        if(save.site==52)return ORCHARD;
        if(save.site>=MIGRATION&&!finished())return branch(save.site+1);
    }
    return branch(save.site);
}
static void cabin(void){
    dirty=save.atCabin=1;region=destination();
    page(CABIN);sound(3);
    if(rank()==4&&!save.hatched){
        save.hatched=1;save.bird=1;page(HATCH);
    }
    if(save.site==COUNT-1&&finished()){ending=0;page(FINALE);}
    checkpoint();
}
static void step(int d){
    g.face=d;if(dx[d])look=dx[d];
    int x=g.x+dx[d],y=g.y+dy[d]; char c=g.tile[y][x];
    int before=rank();
    if(!pass(&g,c,d,before,save.bird)){
        if(!blockedTime&&!pop){note(c,blocked(c),92);sound(5);}
        cool=10;blockedTime=16;return;
    }
    blockedTime=0;
    int dig=strchr(".,adeVBSCPKZ^>_<?WIU",c)!=NULL;
    char *at=&g.tile[y][x];
    if(!save.bird&&dy[d]&&strchr(" :",g.tile[g.y][g.x]))g.tile[g.y][g.x]='l';
    walkX=-dx[d]*T;walkY=-dy[d]*T;
    dirty=1;stepCount++;
    cool=save.bird?6:held[PICK]?7:dig?12:9;
    if(dig||strchr(relics,c)||strchr("vbkz",c)){
        *at=(!save.bird&&dy[d])?'l':':';
        swing=12;fx=x;fy=y;crumb=hash2(x,y)%9;
    }
    if(c=='G'||c=='p'||c=='f'){
        g.loot|=c=='G'?GEM:c=='p'?PET:BONE;
        if(c=='p')note(c,paw(save.site)?"PAW DOORS OPEN!":"RESCUED!  A NEW TRAIL FRIEND",140);
        if(c=='f')note(c,"FOSSIL HAT  /  LOOK AT YOUR PALS!",140);
        if(c=='G'){
            const char *title=sites[save.site].name;
            if(night(save.site))title="STAR CROWN FOR YOUR PALS!";
            if(save.site==52)title="SKY CROWN!  FLY TO RAIN ORCHARD";
            if(save.site==COUNT-1)title="SUNRISE!  LIFT HOME TO LEAD THE FLOCK";
            note(c,title,140);
        }
        // Stop a held drill on a find so the player can see it.
        for(int k=0;k<=PICK;k++)held[k]=0;
        heldDir=-1;pop=72;badge=c;sound(c=='p'?4:1);
        if(rank()!=before)burst=200;
    }else if(c=='?'){
        for(int j=1;j<H-1;j++)for(int i=1;i<W-1;i++)
            if(g.tile[j][i]=='?')g.tile[j][i]='#';
        note(c,"NEW TUNNEL!  OTHER CRACK SEALED",110);sound(3);
    }else if(c=='m'){
        g.miner^=1;save.bird=!g.miner;note(c,save.bird?"WINGS SLIP THROUGH MESH":"PICK CUTS THROUGH STONE DOORS",100);sound(2);
    }else if(c=='r'){
        if(!g.cargo&&contains(&g,'w')){g.cargo='r';note(c,"RAIN DROP!  WATER A BUD",100);sound(2);}
    }else if(c=='w'){
        if(g.cargo=='r'){*at='y';g.cargo=0;sound(4);
            note(c,contains(&g,'w')?"BLOOM!  FETCH ANOTHER DROP":"GARDEN GROWN!  BUD DOORS OPEN",100);}
        else note(c,"BRING A DROP OF RAIN",100);
    }else if(c=='u'){
        if(!g.cargo){*at=' ';g.cargo='u';sound(4);note(c,"A CHICK!  CARRY IT TO A NEST",100);}
        else note(c,"ONE AT A TIME  /  FIND A NEST",100);
    }else if(c=='n'&&g.cargo=='u'){
        g.cargo=0;sound(4);note(c,contains(&g,'u')?"HOME SAFE!  FIND ANOTHER CHICK":"FLOCK HOME!  NEST DOORS OPEN",100);
    }else if(c=='i'){
        if(g.sun){*at='s';g.sun=0;sound(1);
            note(c,contains(&g,'i')?"BEACON LIT!  REVISIT FOR SUN":"ALL LIT!  LAMP DOORS OPEN",100);}
        else note(c,"BRING A DRY FLAME FROM THE SUN",100);
    }else if(c=='~'&&g.sun){g.sun=0;note(c,"SPLASH!  RELIGHT AT THE SUN",95);sound(3);}
    else if(c=='s'){g.sun=1;note(c,"LANTERN LIT  /  AVOID WATER",95);sound(1);}
    else if(c=='v'){g.seed=1;note(c,"SEED PLANTED  /  VINES UNFURL",100);sound(2);}
    else if(c=='b'){g.blast=1;note(c,"FUSE POP!  SHALE IS CRACKED",100);sound(3);}
    else if(c=='z'){
        g.stars++;note(c,g.stars==3?"CONSTELLATION COMPLETE!":g.stars==2?"TWO STARS  /  ONE TO GO":"FIRST STAR  /  TWO TO GO",105);sound(1);
    }else if(c=='k'){
        g.lights++;note(c,g.lights==2?"TWO FIREFLIES  /  NEST LIT":"ONE FIREFLY  /  SEEK ITS TWIN",95);sound(4);
    }else if(c=='t'){g.lever^=1;note(c,g.lever?"PLUS OPEN  /  RING CLOSED":"RING OPEN  /  PLUS CLOSED",100);sound(5);}
    else if(c>='1'&&c<='3'){
        if(g.bell==c-'1'){g.bell++;note(c,g.bell==3?"ECHO GATES OPEN":g.bell==2?"RING BELL 3":"RING BELL 2",92);sound(1);}
        else if(g.bell<c-'1')note(c,g.bell?"RING BELL 2 FIRST":"RING BELL 1 FIRST",92);
    }else if(c=='o'){portal(&g,&x,&y);walkX=walkY=0;note(c,"WARP!  STEP BACK TO RETURN",70);sound(2);}
    else if(dig)sound(0);
    g.x=x;g.y=y;
    if(c=='?'||strchr(relics,c)||strchr(tools,c)||stepCount%16==0)checkpoint();
}
static void saveExit(void){
    checkpoint();
    if(!writeError){running=0;return;}
    page(SAVE_FAIL);menu=0;
}
static void menuKey(int k){
    int a=k==PICK,b=k==LIFT,s=k==START;
    int delta=k==UP||k==LEFT?-1:k==DOWN||k==RIGHT?1:0;
    switch(mode){
    case MAP:if(a)hints^=1;if(b||s)page(FIELD);break;
    case FINALE:if(a||b){page(CABIN);sound(4);}break;
    case HATCH:
        if(a||b){page(CABIN);region=SKY;choice=0;sound(4);}break;
    case CABIN:
        if(a){page(ATLAS);region=region?region:1;}
        if(b)enter(save.site);
        if(s){prev=CABIN;menu=0;page(PAUSE);}break;
    case ATLAS:
        if(b||s)page(CABIN);
        if(k==LEFT)region=(region+DAWN)%(DAWN+1);
        if(k==RIGHT)region=(region+1)%(DAWN+1);
        if(k==UP)region=region>SKY?region-1:high(0,region-3);
        if(k==DOWN)region=region>=SKY?low(DAWN,region+1):region?low(SKY,region+3):1;
        if(a&&available(first(region))){
            if(!region){enter(0);break;}
            choice=0;
            while(choice<slots(region)-1&&(save.room[siteAt(region,choice)].loot&GEM))choice++;
            page(LIST);
        }
        break;
    case LIST:
        if(b||s)page(ATLAS);
        if(delta)choice=(choice+delta+slots(region))%slots(region);
        if(a&&available(siteAt(region,choice)))enter(siteAt(region,choice));
        break;
    case PAUSE:
        if(b||s){page(prev);break;}
        if(delta)menu=(menu+delta+8)%8;
        if(!a)break;
        switch(menu){
        case 0:page(prev);break;
        case 1:page(GUIDE);break;
        case 2:cabin();break;
        case 3:page(RESET);break;
        case 4:if(save.hatched&&(!contains(&g,'m')||prev==CABIN)){save.bird^=1;dirty=1;page(prev);sound(4);}break;
        case 5:save.quiet^=1;dirty=1;if(save.quiet&&audio)SDL_ClearAudioStream(audio);sound(2);break;
        case 6:save.swapped^=1;dirty=1;page(PAUSE);break;
        case 7:saveExit();break;
        }
        break;
    case SAVE_FAIL:
        if(b||s){menu=0;page(PAUSE);}
        if(delta)menu^=1;
        if(a){if(menu)running=0;else saveExit();}
        break;
    case GUIDE:if(a||b||s)page(PAUSE);break;
    case RESET:
        if(a){generate(save.site);enter(save.site);}
        if(b||s)page(PAUSE);
        break;
    }
}
static void press(int key,int down,int source){
    int was=held[key];
    if(down)held[key]|=source;else held[key]&=~source;
    if(!!was==!!held[key])return;
    if(!down){
        if(key==LIFT&&mode==FIELD){if(lifting<34)page(MAP);lifting=0;}
        if(heldDir==key)heldDir=-1;
        return;
    }
    if(mode!=FIELD){menuKey(key);return;}
    if(key==START){prev=FIELD;menu=0;page(PAUSE);checkpoint();return;}
    if(key==LIFT){lifting=1;return;}
    if(key<PICK)heldDir=key;
    if(key<=PICK&&!lifting){
        int d=key==PICK?g.face:key;
        if(!cool)step(d);
        else queued=d; // Remember one quick turn, never a backlog of swings.
    }
}
static void tilt(int axis,int value){
    if(axis!=SDL_GAMEPAD_AXIS_LEFTX&&axis!=SDL_GAMEPAD_AXIS_LEFTY)return;
    int y=axis==SDL_GAMEPAD_AXIS_LEFTY,old=stick[y],other=stick[!y];
    int d=y?(value<0?UP:DOWN):(value<0?LEFT:RIGHT);
    // Engage at half travel and let go near center. A diagonal keeps its
    // first direction until that axis releases, without queuing a second dig.
    if(abs(value)<(d==old?10000:16384))d=-1;
    if(d==old)return;
    stick[y]=d;
    if(old>=0)press(old,0,STICK);
    if(d<0)return;
    pad=1;
    if(other<0)press(d,1,STICK);
    else if(mode==FIELD&&(held[other]&STICK))held[d]|=STICK;
}
static int faceButton(int key){
    return (key==PICK)^save.swapped?SDL_GAMEPAD_BUTTON_SOUTH:SDL_GAMEPAD_BUTTON_EAST;
}
static void event(SDL_Event *e){
    if(e->type==SDL_EVENT_QUIT||e->type==SDL_EVENT_WINDOW_CLOSE_REQUESTED){
        prev=save.atCabin?CABIN:FIELD;saveExit();
    }
    if(e->type==SDL_EVENT_WINDOW_FOCUS_LOST){
        memset(held,0,sizeof held);lifting=0;
        if(mode==FIELD){prev=FIELD;menu=0;page(PAUSE);}
        checkpoint();
    }
    if(e->type==SDL_EVENT_KEY_DOWN||e->type==SDL_EVENT_KEY_UP){
        const SDL_Scancode code[]={SDL_SCANCODE_UP,SDL_SCANCODE_RIGHT,SDL_SCANCODE_DOWN,SDL_SCANCODE_LEFT,SDL_SCANCODE_SPACE,SDL_SCANCODE_X,SDL_SCANCODE_ESCAPE,
                                  SDL_SCANCODE_W,SDL_SCANCODE_D,SDL_SCANCODE_S,SDL_SCANCODE_A,SDL_SCANCODE_Z,SDL_SCANCODE_BACKSPACE,SDL_SCANCODE_RETURN};
        if(!e->key.repeat)for(int i=0;i<14;i++)if(e->key.scancode==code[i]){pad=0;press(i%7,e->key.down,i<7?KEYBOARD:ALT_KEY);}
    }
    if(e->type==SDL_EVENT_GAMEPAD_AXIS_MOTION&&(!gamepad||SDL_GetGamepadID(gamepad)==e->gaxis.which))
        tilt(e->gaxis.axis,e->gaxis.value);
    if(e->type==SDL_EVENT_GAMEPAD_BUTTON_DOWN||e->type==SDL_EVENT_GAMEPAD_BUTTON_UP){
        if(gamepad&&SDL_GetGamepadID(gamepad)!=e->gbutton.which)return;
        const int keys[]={SDL_GAMEPAD_BUTTON_DPAD_UP,SDL_GAMEPAD_BUTTON_DPAD_RIGHT,
            SDL_GAMEPAD_BUTTON_DPAD_DOWN,SDL_GAMEPAD_BUTTON_DPAD_LEFT,
            faceButton(PICK),faceButton(LIFT),SDL_GAMEPAD_BUTTON_START};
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
        gamepad=NULL;pad=0;stick[0]=stick[1]=-1;
        // SDL can release a held lift as a map tap just before removal.
        if(mode==FIELD||mode==MAP){prev=FIELD;menu=0;page(PAUSE);}
        else page(mode);
    }
}
static void update(void){
    if(mode==PAUSE||mode==GUIDE||mode==RESET||mode==SAVE_FAIL)return;
    tick=(tick+1)%360000;
    if(mode==FINALE)ending=low(360,ending+1);
    if(mode!=FIELD)return;
    if(toastTime)toastTime--;
    if(swing)swing--;
    if(pop)pop--;
    if(burst)burst--;
    if(blockedTime)blockedTime--;
    if(cool)cool--;
    walkX-=clip(walkX,-7,7);walkY-=clip(walkY,-7,7);
    if(held[LIFT]){if(++lifting>=34)cabin();return;}
    if(!cool){
        if(queued>=0){int d=queued;queued=-1;step(d);}
        else if(heldDir>=0&&held[heldDir])step(heldDir);
        else if(held[PICK])step(g.face);
        else for(int i=0;i<4;i++)if(held[i]){heldDir=i;step(i);break;}
    }
}
