#define TEST
#include "../src/main.c"
#include <assert.h>

// Relax distances independently of the game's queue and tie breaking.
static void distances(int *dist,int root){
    for(int p=0;p<N;p++)dist[p]=N;
    dist[root]=0;
    int changed;
    do{
        changed=0;
        for(int p=0;p<N;p++)if(tunnel(p))for(int d=0;d<4;d++){
            int q=neighbor(p,d);
            if(q>=0&&dist[q]+1<dist[p]){
                dist[p]=dist[q]+1;changed=1;
            }
        }
    }while(changed);
}
static int rescues,biggest;
static void verify(int before){
    int dist[N],starts=0;
    distances(dist,mother);
    assert(dist[save.pos]<N);
    for(int i=0;i<count;i++){
        Run *r=&kits[i];
        assert(!!linked(i)==(dist[babies[i]]<N));
        if(!r->length||(before&(1<<i)))continue;
        starts++;rescues++;
        assert(r->path[0]==babies[i]&&r->length==dist[babies[i]]);
        for(int j=0;j<r->length;j++){
            int p=r->path[j],q=r->path[j+1];
            assert(abs(p%W-q%W)+abs(p/W-q/W)==1);
            assert(tunnel(p)&&dist[p]==dist[q]+1);
        }
        assert(r->path[r->length]==mother);
    }
    biggest=high(biggest,starts);
}
static void button(int code){
    SDL_Event e={0};
    e.gbutton.button=code;
    e.type=SDL_EVENT_GAMEPAD_BUTTON_DOWN;e.gbutton.down=1;event(&e);
    e.type=SDL_EVENT_GAMEPAD_BUTTON_UP;e.gbutton.down=0;event(&e);
}
static void move(int d){
    const int buttons[]={SDL_GAMEPAD_BUTTON_DPAD_UP,SDL_GAMEPAD_BUTTON_DPAD_RIGHT,
                         SDL_GAMEPAD_BUTTON_DPAD_DOWN,SDL_GAMEPAD_BUTTON_DPAD_LEFT};
    int before=0,left=digsLeft(),q=neighbor(save.pos,d);
    int cost=!allLinked()&&left&&q>=0&&tile(q)!='#'&&!tunnel(q);
    for(int i=0;i<count;i++)if(linked(i))before|=1<<i;
    button(buttons[d]);
    assert(digsLeft()==left-cost);
    verify(before);
    for(int k=0;k<STRIDE;k++)update();
}
// Wander until the digs run out, then retry with one press. Earlier wins stay.
static int lose(void){
    static unsigned seed=1;
    uint8_t flowers[COUNT];
    memcpy(flowers,save.flowers,sizeof flowers);
    for(int tries=0;tries<1000;tries++){
        while(!allLinked()&&!stuck()){
            seed=seed*1103515245u+12345;
            move(seed>>16&3);
        }
        int lost=stuck(),level=save.site,at=save.pos;
        if(lost){
            // No walk through open tunnels reaches a bunny still waiting.
            int dist[N];
            distances(dist,save.pos);
            for(int i=0;i<count;i++)assert(!!linked(i)==(dist[babies[i]]<N));
            for(int i=0;i<4;i++)move(i);
            assert(save.pos==at&&!digsLeft());
            for(int k=0;k<1200;k++)update();
            assert(!complete()&&!memcmp(flowers,save.flowers,sizeof flowers));
            button(SDL_GAMEPAD_BUTTON_SOUTH);
        }else startBoard(level);
        assert(save.site==level&&digsLeft()==digs[level]&&!stuck()&&!save.home);
        assert(!memcmp(flowers,save.flowers,sizeof flowers));
        if(lost)return 1;
    }
    return 0;
}
int main(int argc,char **argv){
    assert(argc==2&&boot());
    int wantFlower=atoi(argv[1]),losses=0,last=0;
    for(int level=0;level<COUNT;level++){
        char routes[2][256];
        assert(scanf("%255s%255s",routes[0],routes[1])==2);
        assert(save.site==level&&count>=1&&count<=KITS&&strlen(caves[level])==N);
        for(int p=0;p<N;p++)assert(strchr(".HM-#b*C",tile(p)));
        for(int i=0;i<count;i++)assert(!linked(i));
        losses+=lose();
        assert(!save.flowers[level]);
        for(char *c=routes[wantFlower];*c;c++){
            assert(!allLinked());
            move(*c=='U'?UP:*c=='R'?RIGHT:*c=='D'?DOWN:LEFT);
        }
        assert(allLinked()&&!stuck());
        if(!digsLeft())last++;
        printf("cave %d won with %d of %d digs left\n",level+1,digsLeft(),digs[level]);
        for(int k=0;k<1200&&!complete();k++)update();
        assert(complete()&&save.flowers[level]==wantFlower);
        for(int i=0;i<CELEBRATE;i++)update();
        button(SDL_GAMEPAD_BUTTON_SOUTH);
    }
    assert(mode==PICNIC&&!writeError&&biggest>=3&&losses==COUNT&&last);
    for(int i=0;i<COUNT;i++)assert(save.flowers[i]==wantFlower);
    if(wantFlower){
        frame();
#if SDL_MAJOR_VERSION >= 3
        assert(SDL_SavePNG(screen,"evidence/flowers.png"));
#endif
    }
    printf("PASS %d caves %s the flower, %d on the last dig, %d losses retried, %d rescues, up to %d at once\n",
        (int)COUNT,wantFlower?"with":"without",last,losses,rescues,biggest);
    finish();
}
