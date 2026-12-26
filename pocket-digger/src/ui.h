#include "prompts.h"
static void field(void){
    static Col background[640*480];
    static Save cache;
    static int ready;
    if(!ready||cache.site!=save.site||memcmp(cache.dug,save.dug,N)){
        landscape();
        for(int j=0;j<480;j++)memcpy(background+j*640,pixels+j*pitch,640*4);
        ready=1;cache=save;
    }else for(int j=0;j<480;j++)memcpy(pixels+j*pitch,background+j*640,640*4);
    keycap(570,31,START);box(600,22,6,18,MILK);box(611,22,6,18,MILK);
    for(int i=0;i<count;i++){
        int x=320+(2*i-count+1)*29;
        oval(x,39,26,13,0x542a37);oval(x,36,23,11,0xf5ab51);oval(x,34,19,9,0x723842);
        if(save.home&(1<<i))bunny(x,28,2,i,0,1);
        else for(int j=-1;j<2;j++)box(x+j*9-2,33,5,4,0xffd77b);
        box(x-17,41,34,6,0xffb54a);box(x-12,44,12,3,0xffde74);
    }
    if(age<22)for(int i=0;i<pieces;i++){
        int p=debris[i],x=cx(p),y=cy(p);
        for(int j=0;j<12;j++){
            int u=x+(j%5-2)*age,v=y+age*(age-4*(j%6+1))/6;
            int w=7-age/4;
            box(u,v,w,w,j%3?tile(p)=='C'?0xff9134:0xd97842:GOLD);
        }
        if(picked)flower(x,y-age*2,MILK);
    }
    int x=cx(save.pos),y=cy(save.pos);
    int shift=bump?9-abs(9-2*bump):-T*cool/STRIDE;
    int px=x+dx[faceDir]*shift,py=y+dy[faceDir]*shift-(cool?2:tick/36%2);
    if(save.pos!=mother)mole(px,py,3,look,cool);
    int mx=cx(mother),my=cy(mother),hug=0;
    for(int i=0;i<count;i++)if(kits[i].length&&kits[i].time>=kits[i].length*HOP)hug=1;
    bunny(mx,my-3-tick/25%2,3,0,!hug,hug);
    if(!hug)heart(mx+(save.pos==mother?24:-26),my-24-tick/15%3,2);
    if(save.pos==mother)mole(px-12,py+8,2,look,cool);
    for(int i=0;i<count;i++){
        if(save.home&(1<<i))continue;
        Run *r=&kits[i];
        int u=cx(babies[i]),v=cy(babies[i]);
        int hugging=0;
        if(r->length&&r->time>=0){
            int n=r->time/HOP,t=r->time%HOP;
            if(n>=r->length){
                hugging=1;u=mx+(i%2?-14:14);v=my+8;
                heart(u,my-24-(r->time-r->length*HOP)/2,3);
                star(mx-19,my-16,6,GOLD);
            }else{
                int a=r->path[n],b=r->path[n+1];
                u=cx(a)+(cx(b)-cx(a))*t/HOP;
                v=cy(a)+(cy(b)-cy(a))*t/HOP-t*(HOP-t)/5;
            }
        }else{
            v-=tick/14%2*2;
            if(tick%100<65)heart(u+9,v-25-tick%100/12,2);
        }
        bunny(u,v,2,i,!r->length,r->length);
        if(hugging)panel(u+(i%2?2:-14),my+10,12,10,0x412039,MILK);
    }
    int won=complete();
    if(won){
        for(int j=0;j<12;j++){
            int u=mx+(int)(hash2(j,83)%125)-62,v=my-((tick+j*13)%67);
            if(abs(u-mx)>25)star(u,v,2+j%3,j%2?GOLD:MILK);
        }
    }
    if((won||stuck())&&!celebration){
        panel(140,50,360,42,won?MINT:ROSE,INK);
        label(158,64,2,MILK,won?"ALL HOME!":"OUT OF DIGS!");
        keycap(342,71,PICK);label(386,64,2,GOLD,won?"CONTINUE":"TRY AGAIN");
    }else if(restart){
        panel(240,50,160,42,GOLD,INK);center(320,58,2,MILK,"RESTART");
        box(250,79,140*restart/RESTART,5,GOLD);
    }
}
static void picnic(void){
    season=seasons[COUNT/4-1];
    meadow(315);
    box(0,315,640,165,season.grass);
    for(int j=0;j<7;j++)for(int i=0;i<24;i++)
        box(80+20*i,295+15*j,20,15,(i+j)%2?MILK:0xf46d61);
    for(int i=0;i<42;i++){
        int x=hash2(i,1)%640,y=(tick+hash2(i,2))%300;
        if(i%4)box(x,y,5,7,i%2?MILK:0xf73d65);
        else star(x,y,5,GOLD);
    }
    for(int i=0;i<10;i++){
        int x=50+i*60,y=24+40-abs(5-i)*7;
        line(x-30,y-(i<5?4:-4),x+30,y+(i<5?4:-4),3,INK);
        for(int j=0;j<20;j++)box(x-20+j,y+j,40-j*2,1,i%2?MINT:GOLD);
    }
    center(320,104,5,INK,"ALL HOME!");
    for(int i=0;i<3;i++){
        int x=292+i*24;
        line(x,300,x-6,270,5,0x197649);line(x,300,x+6,270,5,0x23934d);
        for(int j=0;j<17;j++)box(x-9+j/2,284+j*2,19-j,2,0xf9661e);
        box(x-6,288,6,6,GOLD);
    }
    oval(316,312,51,13,0x843242);oval(316,308,46,10,0xc96a32);
    for(int j=0;j<5;j++)box(279+j*16,303,9,13,0xf5ae46);
    panel(19,402,602,24,0x86413e,0x493445);
    for(int i=0;i<COUNT;i++){
        int x=35+i*30;
        if(save.flowers[i])flower(x,414,MILK);
        else box(x-2,412,5,5,0xa36a60);
    }
    mole(210,282,5,1,0);bunny(399,275,6,0,1,1);
    for(int i=0;i<4;i++)bunny(146+116*i,345-abs(tick%40-20)/2,3,i,1,1);
    heart(317,226,5);panel(176,428,288,48,INK,0x38304a);
    keycap(221,450,PICK);label(267,444,2,MILK,"HOLD TO REPLAY");
    box(185,466,270*restart/RESTART,4,GOLD);
}
static void overlay(void){
    panel(128,74,384,334,GOLD,INK);
    center(320,101,3,GOLD,mode==GUIDE?"HOW TO PLAY":mode==SAVE_FAIL?"SAVE FAILED":"PAUSED");
    if(mode==GUIDE){
        crosspad(188,161);mole(268,158,3,1,0);bunny(392,162,3,0,1,0);
        center(320,202,2,MILK,"DIG TO EVERY LITTLE BUNNY");
        center(320,226,2,MILK,"SOIL OR A CARROT USES 1 DIG");
        center(320,250,2,MILK,"WALKING IN TUNNELS IS FREE");
        star(162,281,6,GOLD);label(180,274,2,MILK,"HIDES AN OPTIONAL FLOWER");
        keycap(190,324,PICK);label(235,317,2,MINT,"HOLD TO RESTART CAVE");
    }else{
        const char *names[]={"RESUME","HOW TO PLAY",save.quiet?"SOUND OFF":"SOUND ON","SWAP BUTTONS","SAVE AND EXIT"};
        const char *fail[]={"RETRY SAVE","EXIT WITHOUT SAVE"};
        for(int i=0;i<(mode==SAVE_FAIL?2:5);i++){
            int y=164+i*41;
            if(i==menu)panel(153,y-19,334,38,MINT,0x374463);
            label(225,y-7,2,MILK,mode==SAVE_FAIL?fail[i]:names[i]);
            if(mode==SAVE_FAIL)disk(189,y,i);
            else if(i==0)mole(189,y,1,1,0);
            else if(i==1)center(189,y-10,3,GOLD,"?");
            else if(i==2)speaker(189,y);
            else if(i==3)face(189,y,PICK);
            else disk(189,y,0);
        }
    }
    keycap(190,372,PICK);label(235,365,2,MINT,"OK");
    keycap(352,372,BACK);label(392,365,2,MINT,"BACK");
}
static void draw(void){
    if(save.picnic)picnic();else field();
    if(mode!=FIELD&&mode!=PICNIC)overlay();
    if(writeError||notice){
        panel(208,3,274,45,ROSE,INK);warning(230,25);
        center(357,18,2,MILK,writeError?"SAVE FAILED":recovered==RESTORED?"BACKUP RESTORED":"SAVES UNREADABLE");
    }
}
