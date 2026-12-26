#define TEST
#include "../src/main.c"
#include <assert.h>

// Relax distances independently of the game's queue and tie breaking.
static void distances(int *dist,int root,int soil){
    for(int p=0;p<N;p++)dist[p]=N;
    dist[root]=0;
    int changed;
    do{
        changed=0;
        for(int p=0;p<N;p++){
            if(soil?tile(p)=='#':!tunnel(p))continue;
            for(int d=0;d<4;d++){
                int q=neighbor(p,d);
                if(q>=0&&dist[q]+1<dist[p]){
                    dist[p]=dist[q]+1;changed=1;
                }
            }
        }
    }while(changed);
}
static int rescues,biggest;
static void verify(int before){
    int dist[N],starts=0;
    distances(dist,mother,0);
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
int main(int argc,char **argv){
    assert(argc==2&&boot());
    int order=atoi(argv[1]);
    const int buttons[]={SDL_GAMEPAD_BUTTON_DPAD_UP,SDL_GAMEPAD_BUTTON_DPAD_RIGHT,
                         SDL_GAMEPAD_BUTTON_DPAD_DOWN,SDL_GAMEPAD_BUTTON_DPAD_LEFT};
    for(int level=0;level<COUNT;level++){
        assert(save.site==level&&count>=1&&count<=KITS&&strlen(caves[level])==N);
        int flowerCell=-1;
        for(int p=0;p<N;p++){
            assert(strchr(".HM-#b*C",tile(p)));
            // In cave 9 the route to the right sparkle rescues both kits first.
            if(flowerAt(p)&&(level!=8||flowerCell<0))flowerCell=p;
        }
        for(int i=0;i<count;i++)assert(!linked(i));
        while(!allLinked()){
            int before=0,dist[N],target=-1;
            for(int i=0;i<count;i++){
                if(linked(i))before|=1<<i;
                else if(target<0||order!=0)target=babies[i];
            }
            if(order==2&&flowerCell>=0&&!save.flowers[level])target=flowerCell;
            distances(dist,target,1);
            assert(dist[save.pos]>0&&dist[save.pos]<N);
            for(int d=0;d<4;d++){
                int q=neighbor(save.pos,d);
                if(q<0||dist[q]>=dist[save.pos])continue;
                button(buttons[d]);assert(save.pos==q);break;
            }
            verify(before);
            for(int k=0;k<STRIDE;k++)update();
            assert(stepCount<2000);
        }
        for(int k=0;k<1200&&!complete();k++)update();
        assert(complete());
        if(order==2){
            assert(save.flowers[level]);
            for(int p=0;p<N;p++)assert(!flowerAt(p));
        }
        for(int i=0;i<CELEBRATE;i++)update();
        button(SDL_GAMEPAD_BUTTON_SOUTH);
    }
    assert(mode==PICNIC&&!writeError&&biggest>=3);
    if(order==2){
        frame();
        for(int i=0;i<COUNT;i++)assert(save.flowers[i]==1);
#if SDL_MAJOR_VERSION >= 3
        assert(SDL_SavePNG(screen,"evidence/flowers.png"));
#endif
        printf("PASS %d/%d picnic flowers\n",COUNT,COUNT);
    }
    printf("PASS order %d, %d rescues, up to %d simultaneous, %d steps\n",order,rescues,biggest,stepCount);
    finish();
}
