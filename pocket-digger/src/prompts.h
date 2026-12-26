// Use the RG40XX H legends for the actual bound buttons, including swaps.
static const char *faceLabel(int key){
#ifdef __EMSCRIPTEN__
    return webLabel(faceButton(key)==SDL_GAMEPAD_BUTTON_SOUTH?0:1);
#else
    return faceButton(key)==SDL_GAMEPAD_BUTTON_SOUTH?"B":"A";
#endif
}
static void face(int x,int y,int key){
    if(key==START){
        for(int i=-1;i<=1;i+=2){
            int u=x+9*i;
            oval(u,y,8,5,i>0?GOLD:0x817492);
            if(i>0)box(u-4,y-3,9,2,MILK);
        }
        return;
    }
    int lit=faceButton(key)==SDL_GAMEPAD_BUTTON_SOUTH?DOWN:RIGHT;
    for(int i=0;i<4;i++)oval(x+12*dx[i],y+10*dy[i],4,4,0x9b8fab);
    int u=x+12*dx[lit],v=y+7*dy[lit];
    oval(u,v,11,11,INK);oval(u,v,10,10,GOLD);
    center(u,v-7,2,INK,faceLabel(key));
}
static void keycap(int x,int y,int key){
    if(SDL_MAJOR_VERSION==2||pad)face(x,y,key);
    else center(x,y-7,2,GOLD,key==PICK?"SPACE":key==LIFT?"X":"ESC");
}
static void crosspad(int x,int y){
    box(x-14,y-5,29,11,MINT);box(x-5,y-14,11,29,MINT);
    for(int i=0;i<4;i++)box(x+10*dx[i]-2,y+10*dy[i]-2,5,5,INK);
}
static void warning(int x,int y){
    for(int j=0;j<23;j++)box(x-j*3/5,y-12+j,j*6/5+1,1,GOLD);
    box(x-2,y-5,5,8,INK);box(x-2,y+5,5,4,INK);
}
static void disk(int x,int y,int lost){
    panel(x-13,y-13,27,27,INK,0x89bcec);box(x-7,y-11,13,9,INK);
    box(x+1,y-10,3,7,MILK);box(x-8,y+2,17,10,MILK);box(x-5,y+5,11,2,0x765280);
    if(lost)for(int i=-1;i<=1;i+=2)line(x-12,y-11*i,x+12,y+11*i,4,0xff574d);
}
static void door(int x,int y){
    box(x-11,y-12,16,25,MINT);box(x-8,y-9,10,19,INK);
    box(x-4,y-5,10,11,INK);pointer(x+5,y,RIGHT,MILK);
}
static void retryIcon(int x,int y){
    oval(x,y,11,11,GOLD);oval(x,y,7,7,INK);box(x-12,y,7,7,INK);
    for(int j=0;j<7;j++)box(x-9-j,y-j,1+j*2,1,GOLD);
}
static void house(int x,int y){
    box(x-10,y-1,21,14,0xc57850);box(x-5,y+3,7,10,INK);box(x+4,y+2,5,5,GOLD);
    for(int j=0;j<13;j++)box(x-j,y-12+j,j*2+1,2,j<9?ROSE:0xe24535);
    box(x+6,y-10,4,8,ROSE);
}
static void chart(int x,int y){
    for(int i=-1;i<=1;i++)box(x+9*i-4,y-10+(i?0:3),9,20,i?MILK:0xd9a66c);
    line(x-10,y+5,x-3,y,3,0x995840);line(x-3,y,x+2,y+4,3,0x995840);
    for(int i=-1;i<=1;i+=2)line(x+4,y-3+i*4,x+11,y-3-i*4,3,0xd33742);
}
static void speaker(int x,int y){
    box(x-12,y-4,9,9,MILK);
    for(int i=0;i<=7;i++)box(x-i,y-10+i,1,21-i*2,MILK);
    if(save.quiet)for(int i=-1;i<=1;i+=2)line(x+5,y+4*i,x+13,y-4*i,3,ROSE);
    else for(int i=0;i<2;i++)for(int j=-1;j<=1;j+=2)line(x+4+5*i,y-(4+3*i)*j,x+7+5*i,y,2,MINT);
}
static void eye(int x,int y){
    oval(x,y,13,8,MILK);oval(x,y,7,7,MINT);oval(x,y,4,4,INK);box(x-3,y-4,3,3,MILK);
    if(hints)line(x-12,y+10,x+12,y-10,3,ROSE);
}
static void pauseIcon(int x,int y){
    box(x-9,y-10,6,21,MILK);box(x+4,y-10,6,21,MILK);
}
static void menuIcon(int x,int y,int option){
    switch(option){
    case 0:for(int i=0;i<19;i++)box(x+i-7,y-11+i*3/5,1,23-i*6/5,MINT);break;
    case 1:
        for(int i=-1;i<=1;i+=2){
            panel(x+7*i-6,y-10,13,22,0xbb7845,MILK);
            for(int j=-1;j<=1;j++)box(x+7*i-2,y+j*4,6,2,0x995840);
        }
        break;
    case 2:house(x,y);break;
    case 3:retryIcon(x,y);break;
    case 4:
        if(!save.hatched){oval(x,y,9,12,GOLD);oval(x-3,y-5,3,4,MILK);}
        else mark(x,y,contains(&g,'m')&&prev==FIELD?'m':save.bird?'M':'H',2);
        break;
    case 5:speaker(x,y);break;
    case 6:face(x,y,PICK);break;
    case 7:disk(x,y,0);door(x+33,y);break;
    }
}
static void strip(void){panel(9,431,622,41,0x87644d,INK);}
static void prompt(int x,int key,void (*picture)(int,int),const char *name){
    keycap(x,451,key);picture(x+50,451);label(x+74,444,2,MILK,name);
}
static void chooseStrip(int digging){
    strip();crosspad(43,451);label(72,444,2,MILK,"CHOOSE");
    prompt(220,PICK,tickMark,digging?"DIG":"VISIT");
    prompt(449,LIFT,digging?chart:house,digging?"ROUTES":"SHELF");
}
static void backArrow(int x,int y){pointer(x,y,LEFT,MINT);}
static void menuStrip(void){
    strip();crosspad(43,451);label(72,444,2,MILK,"MOVE");
    prompt(218,PICK,tickMark,"SELECT");prompt(436,LIFT,backArrow,"BACK");
}
static void fieldStrip(void){
    strip();
    if(lifting){
        keycap(59,450,LIFT);house(581,449);
        center(320,439,2,MILK,"LIFT CALLED  /  ALL FINDS STAY WITH YOU");
        box(99,459,442,5,PANE);box(99,459,442*lifting/34,5,MINT);
        return;
    }
    crosspad(36,451);label(59,444,2,MILK,"MOVE");
    keycap(153,451,PICK);mark(198,451,'M',2);label(216,444,2,MILK,"DIG");
    keycap(280,451,LIFT);chart(320,451);label(340,444,2,MILK,"MAP");
    keycap(401,451,LIFT);house(443,451);label(464,444,2,MILK,"HOLD");
    for(int i=0;i<3;i++)box(474+i*10,462,6,4,tick/18%4>i?GOLD:0x847891);
    keycap(552,451,START);pauseIcon(598,451);
}
