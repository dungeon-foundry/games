// A map-reading player. The only control it has is SDL_PushEvent.
// It follows the authored waypoints, solving doors with a BFS on visible
// tiles and wet/dry, lever and mirror state. No save/state writes.
#define TEST
#include "../src/main.c"
static FILE *trace;
static int sprint,fast,all,controller,frames,active,keys,pads,unique,repeat,moves;
static int warps,turns,swaps,flights,previous=-1,ladders;
static Uint64 beginNS,renderNS,worst,stats[1001];
static int touched[COUNT][H][W];
static void check(int ok,const char *label){
    if(!ok){fprintf(stderr,"FAIL %s site %d at %d,%d mode %d step %d frame %d\n",label,save.site,g.x,g.y,mode,stepCount,frames);exit(1);}
}
static void snap(const char *s){
    if(fast)return;
    char name[256];snprintf(name,sizeof name,"evidence/%s%s.png",all?"all-":"",s);
    check(SDL_SavePNG(screen,name),"screenshot");
}
static void button(int k,int down){
    SDL_Event e={0};
    if(controller){
        static const int c[]={SDL_GAMEPAD_BUTTON_DPAD_UP,SDL_GAMEPAD_BUTTON_DPAD_RIGHT,
            SDL_GAMEPAD_BUTTON_DPAD_DOWN,SDL_GAMEPAD_BUTTON_DPAD_LEFT,
            SDL_GAMEPAD_BUTTON_SOUTH,SDL_GAMEPAD_BUTTON_EAST,SDL_GAMEPAD_BUTTON_START};
        e.type=down?SDL_EVENT_GAMEPAD_BUTTON_DOWN:SDL_EVENT_GAMEPAD_BUTTON_UP;
        e.gbutton.button=c[k];e.gbutton.down=down;if(down)pads++;
    }else{
        static const SDL_Scancode code[]={SDL_SCANCODE_UP,SDL_SCANCODE_RIGHT,SDL_SCANCODE_DOWN,SDL_SCANCODE_LEFT,SDL_SCANCODE_SPACE,SDL_SCANCODE_X,SDL_SCANCODE_ESCAPE};
        e.type=down?SDL_EVENT_KEY_DOWN:SDL_EVENT_KEY_UP;
        e.key.scancode=code[k];e.key.down=down;if(down)keys++;
    }
    if(trace)fprintf(trace,"%d %d %d %d\n",frames,controller,controller?e.gbutton.button:e.key.scancode,down);
    check(SDL_PushEvent(&e),"push");
}
static void run(int n){
    for(int i=0;i<n;i++){
        Uint64 start=SDL_GetTicksNS();
        int old=stepCount,moving=cool,field=mode==FIELD;
        if(fast){SDL_Event e;while(SDL_PollEvent(&e))event(&e);update();}
        else frame();
        frames++;
        if(field&&(moving||cool||old!=stepCount||lifting))active++;
        if(old!=stepCount){
            if(touched[save.site][g.y][g.x]++)repeat++;else unique++;
            if(save.bird)flights++;
            if(g.tile[g.y][g.x]=='l')ladders++;
            if(g.tile[g.y][g.x]=='o')warps++;
            if(g.tile[g.y][g.x]=='t')swaps++;
            if(previous!=g.face)turns++;previous=g.face;
        }
        Uint64 stop=SDL_GetTicksNS(),t=stop-start;
        stats[low(1000,(int)(t/10000))]++;renderNS+=t;
        if(t>worst)worst=t;
    }
}
static void tap(int k){button(k,1);run(trace?4:1);button(k,0);run(trace?3:1);}
static void lift(void){
    button(LIFT,1);run(35);button(LIFT,0);run(1);
    if(mode==HATCH){snap("hatch");tap(PICK);}
    if(mode==FINALE){snap("finale");tap(PICK);}
    check(mode==CABIN,"ride home");
}
static void visit(int n){
    tap(PICK);check(mode==ATLAS,"atlas");
    for(int i=0;i<20&&region!=branch(n);i++)tap(RIGHT);
    if(n==13)snap("atlas");
    if(n==65)snap("migration");
    tap(PICK);check(mode==LIST,"unlocked branch");if(n==53)snap("digs");
    for(int i=0;i<6&&choice!=(night(n)?4:n-first(region));i++)tap(DOWN);
    tap(PICK);check(mode==FIELD&&save.site==n,"travel");
}
typedef struct {int x,y,sun,lever,bird,prev,dir;} Node;
enum {LIMIT=W*H*8};
static int route(int tx,int ty,char target,int *path){
    unsigned char seen[H][W][2][2][2]={0};
    Node q[LIMIT+1];int end=1;
    q[0]=(Node){g.x,g.y,g.sun,g.lever,save.bird,-1,-1};
    Room map=g;
    for(int k=0;k<end;k++){
        Node a=q[k];
        if(k&&(target?(g.tile[a.y][a.x]==target&&(target!='i'||a.sun)):(a.x==tx&&a.y==ty&&(g.tile[ty][tx]!='i'||a.sun)))){
            int n=0;while(k){path[n++]=q[k].dir;k=q[k].prev;}
            return n;
        }
        map.sun=a.sun;map.lever=a.lever;
        for(int d=0;d<4;d++){
            int x=a.x+dx[d],y=a.y+dy[d];char c=g.tile[y][x];
            if(!pass(&map,c,d,rank(),a.bird))continue;
            int hot=c=='~'?0:c=='s'?1:a.sun,lever=a.lever^(c=='t'),bird=a.bird^(c=='m');
            if(c=='o')portal(&map,&x,&y);
            if(seen[y][x][hot][lever][bird])continue;
            seen[y][x][hot][lever][bird]=1;
            q[end++]=(Node){x,y,hot,lever,bird,k,d};
        }
    }
    return -1;
}
static void travel(int x,int y,char target){
    for(int retry=0;retry<30;retry++){
        int path[LIMIT],len=route(x,y,target,path);
        if(len<0){
            fprintf(stderr,"unreachable %d %d '%c'\n",x,y,target?target:g.tile[y][x]);
            for(int j=0;j<H;j++)fprintf(stderr,"%.*s\n",W,g.tile[j]);
        }
        check(len>=0,"route");
        int holding=0,drill=0;
        while(len){
            int d=path[--len],old=stepCount,n=save.site;
            char c=g.tile[g.y+dy[d]][g.x+dx[d]];
            int k=(!n&&!moves&&g.y==2&&d==DOWN?PICK:d);
            if(!holding){button(k,1);run(1);}
            else run(cool);
            check(old+1==stepCount,"walk");moves++;
            if(!n&&moves==1)snap("geode");
            if(n==1&&c=='v')snap("moss");
            if(n==13&&c=='3')snap("reef");
            if(n==50&&len==2)snap("wings");
            if(n==6&&len==3)snap("ice");
            if(n==65&&c=='w')snap("bloom");
            if(n==83&&c=='u')snap("chick");
            if(n==89&&c=='i')snap("lamp");
            holding=len&&path[len-1]==d&&held[k]&&c!='?'&&k!=PICK;
            if(holding){
                if(sprint&&!drill&&!save.bird){button(PICK,1);drill=1;}
                continue;
            }
            run(low(3,cool-1));button(k,0);
            if(drill){button(PICK,0);drill=0;}
            run(cool);
            if(c=='?'&&len)break;
            if(!len)return;
        }
    }
    check(0,"route retries");
}
static void go(int x,int y){
    if(g.x!=x||g.y!=y)travel(x,y,0);
    check(g.x==x&&g.y==y,"arrival");
}
static void clearSite(int n){
    if(!n){go(19,3);if(all){go(15,6);snap("bunny");go(24,9);}return;}
    if(n==53)snap("night");
    if(n==1||n==5||n==28||n==41||n==61||n>=MIGRATION){
        tap(LIFT);check(mode==MAP,"map");
        if(n==1||n==5){if(!hints)tap(PICK);snap("chart");}
        if(n==28)snap("levers");
        if(n==61)snap("constellation");
        if(n==41)snap("clock");
        if(n==100)snap("last-map");
        tap(LIFT);
    }
    for(const char *s=sites[n].plan;*s;){
        char c=*s++;int p=point(*s++);
        while(*s&&*s!=' ')s++;
        if(*s)s++;
        if(strchr("@otmnr",c))continue;
        if(!all&&(c=='f'||(c=='p'&&!paw(n))))continue;
        int x=placeX(p),y=placeY(p);
        if(c=='u'){
            while(contains(&g,'u')||g.cargo=='u'){
                if(!g.cargo)travel(0,0,'u');
                travel(0,0,'n');
            }
        }else if(c=='w'||c=='i'){
            for(int j=0;(sprint?contains(&g,c):g.tile[y][x]==c)&&j<10;j++){
                if(c=='w'&&!g.cargo)travel(0,0,'r');
                if(c=='i'&&!g.sun)travel(0,0,'s');
                travel(x,y,sprint?c:0);
            }
            check(g.tile[y][x]!=c,"delivery");
        }else if(g.tile[y][x]==c)go(x,y);
        if(!all&&(g.loot&GEM))break;
    }
}
static void report(void){
    int p=0;Uint64 sum=0;
    while(p<1000&&(sum+=stats[p])<(Uint64)(frames*.99))p++;
    printf("frames=%d sim=%.3fs active=%.3fs wall=%.3fs meanUpdateDraw=%.3fms p99Bucket=%.2fms max=%.3fms\n",
        frames,frames/60.,active/60.,(SDL_GetTicksNS()-beginNS)/1e9,renderNS/1e6/frames,p*.01,worst/1e6);
    printf("keys=%d padButtons=%d steps=%d newTiles=%d retreads=%d directionChanges=%d ladderSteps=%d warps=%d leverHits=%d flight=%d queuedEffects=%d\n",
        keys,pads,stepCount,unique,repeat,turns,ladders,warps,swaps,flights,sounds);
}
int main(int argc,char **argv){
    fast=argc>1&&!strcmp(argv[1],"fast");
    sprint=fast;
    all=argc>1&&!strcmp(argv[1],"all");
    const char *skip=argc>2?argv[2]:"0";
    check(strlen(skip)==1||strlen(skip)==4,"one skip per row");
    check(SDL_getenv("POCKET_SAVE_DIR")!=NULL,"isolated saves");
    check(boot(),"boot");check(!serial&&audio,"fresh game + audio");
    check(!strcmp(SDL_GetCurrentVideoDriver(),"dummy")&&!strcmp(SDL_GetCurrentAudioDriver(),"dummy"),"offscreen");
    if(!fast&&!all){trace=fopen("evidence/route.txt","w");check(trace!=NULL,"trace");}
    beginNS=SDL_GetTicksNS();run(1);snap("welcome");
    for(int n=0;n<COUNT;n++){
        int b=branch(n);
        if(!all&&night(n))continue;
        if(!all&&b>0&&b<SKY&&(b-1)%3==skip[strlen(skip)==1?0:(b-1)/3]-'0')continue;
        controller=n%2;
        if(n)visit(n);
        int start=stepCount,ret=repeat;
        clearSite(n);check(all?g.loot==7:g.loot&GEM,"goal");
        lift();if(n==4)snap("shelf");
        printf("%02d %-15s %-14s pick=%d steps=%d retraced=%d active=%.2f sim=%.2f wall=%.2f\n",n,regions[branch(n)].name,sites[n].name,rank(),stepCount-start,repeat-ret,active/60.,frames/60.,(SDL_GetTicksNS()-beginNS)/1e9);
        fflush(stdout);
    }
    if(all)check(total(GEM)==COUNT&&total(PET)==COUNT&&total(BONE)==COUNT,"collection");
    check(save.hatched&&finished(),"completion");snap("full-shelf");
    tap(START);snap("pause");tap(UP);tap(PICK);
    check(!running&&!writeError,"save and exit");
    if(trace)fclose(trace);
    report();finish();return 0;
}
