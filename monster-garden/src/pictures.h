// The same thirteen-pixel emblems on the cards, in the HUD and on the field.
static const int seedColor[]={GOLD,0x9cff73,0xff9f72,0x75eaff,GOLD,0x6decff,PINK,0x9ddc42,0xe793ff};
static void seedIcon(int x,int y,int k,int size){
    static const char art[ECHO+1][13][14]={
        [FORK]={
            "......*......",".....***.....","....**+**....","......+......",
            "****..+..****","**....+....**","*.*...+...*.*","*..+..+..+..*",
            "....+.+.+....",".....+++.....","......+......",".....+++.....","......o......"},
        [RAPID]={
            "......*......","......**.....",".+++++***....","......**.....",
            "......*..+...",".........++..","...******+++.",".........++..",
            "......*..+...","......**.....",".+++++***....","......**.....","......*......"},
        [FROST]={
            "......*......","....+.*.+....",".+...+*+...+.",".*+...*...+*.",
            ".++*..*..*++.","....*+*+*....","..+++***+++..","....*+*+*....",
            ".++*..*..*++.",".*+...*...+*.",".+...+*+...+.","....+.*.+....","......*......"},
        [BLAST]={
            ".......o.....",".o....o+o....",".ooo.o++o..oo","..o+++*+ooo+.",
            "..o++***+++o.","o+++*****+o..",".o+*******++o","..o+*****+oo.",
            "..++****++o..",".o++o+*+o++o.","o+oo.o++o.oo.",".....o+o.....","......o......"},
        [SHELL]={
            ".....***.....","..***+++***..",".*+++++++++*.",".*++ooooo++*.",
            ".*+oooooo*+*.",".*+ooo**oo+*.",".*+*o**ooo+*.",".*+***oooo+*.",
            "..*+*oooo+*..","..*++ooo++*..","...*+++++*...","....**+**....","......*......"},
        [HONEY]={
            "..+++...+++..",".+++++.+++++.","++**+++++++++","+++++***+++++",
            "+++++***++++o","+++*******++o","+++*******+oo",".++++***++oo.",
            "..+++***+oo..","...+++++oo...","....+++oo....",".....+oo.....","......o......"},
        [GIANT]={
            "..........+++",".+....++..+o.",".+.+++.+.oo..","....++++++...",
            "...++***+++..","..++**+++++o.","..+**++++++o.","..+*+++++++o.",
            "..++++++++oo.","..o++++++ooo.","...oo++oooo..","....oooooo...","............."},
        [ECHO]={
            ".............",".............",".++.....**...","..++.....**..",
            "...++.....**.","....++.....**","++++++o******","....++.....**",
            "...++.....**.","..++.....**..",".++.....**...",".............","............."}
    };
    static const int shade[]={0,0x36bc98,0xe85157,0x288bc1,0xff5448,0x3964b1,0xb63363,0x48ae65,0x904ecc};
    for(int j=0;j<13;j++)for(int i=0;i<13;i++){
        char c=art[k][j][i];
        if(c!='.')rect(x+(i-6)*size,y+(j-6)*size,size,size,c=='*'?0xffffff:c=='+'?seedColor[k]:shade[k]);
    }
}
static void arrow(int x,int y,int dx,int dy,int c){
    for(int i=-1;i<=0;i++)line(x-5*dx+i*dy,y-5*dy-i*dx,x+3*dx+i*dy,y+3*dy-i*dx,c);
    for(int i=0;i<=4;i++){
        int u=x+(5-i)*dx,v=y+(5-i)*dy;
        line(u+i*dy,v-i*dx,u-i*dy,v+i*dx,c);
    }
}
static void checkMark(int x,int y,int c){
    for(int i=0;i<2;i++){
        line(x-4,y+i,x-1,y+3+i,c);line(x-1,y+3+i,x+5,y-4+i,c);
    }
}
static void heart(int x,int y,int c){
    for(int j=0;j<6;j++)rect(x-5+j,y+j,11-2*j,1,c);
    oval(x-2,y-2,3,3,c);oval(x+3,y-2,3,3,c);
    if(c==PINK)rect(x-3,y-4,2,2,CREAM);
}
// The KNULLI build uses the SDL2 adapter, including before a pad connects.
static int padHints(const Game *g){return SDL_MAJOR_VERSION==2||g->pad;}
static const char *faceLabel(int key){
#ifdef __EMSCRIPTEN__
    return webLabel(key==A?1:key==B?0:key==Y?2:3);
#else
    return key==A?"A":key==B?"B":key==Y?"Y":"X";
#endif
}
static void control(int x,int y,int pad,int key){
    if(!pad){center(x,y-3,key==A?"Z":key==B?"X":key==START?"ENTER":"ESC",1,GOLD);return;}
    if(key==START||key==BACK){
        for(int i=-1;i<=1;i+=2){
            int c=(key==START)==(i>0)?GOLD:0x7584a3;
            int u=x+6*i;
            rect(u-4,y-1,9,3,c);rect(u-3,y-2,7,5,c);
            if(c==GOLD)rect(u-2,y-2,5,1,CREAM);
        }
        return;
    }
    for(int i=-1;i<=1;i+=2){
        oval(x+i*7,y,2,2,0x8996b6);oval(x,y+i*6,2,2,0x8996b6);
    }
    int u=x+(key==A?7:key==Y?-7:0),v=y+(key==B?5:key==X?-5:0);
    oval(u,v,6,6,INK);oval(u,v,5,5,GOLD);center(u,v-3,faceLabel(key),1,INK);
}
static void warning(int x,int y){
    for(int i=0;i<=12;i++)rect(x-i/2,y-6+i,1+i/2*2,1,GOLD);
    rect(x-1,y-2,3,4,INK);rect(x-1,y+3,3,2,INK);
}
static void target(int x,int y){
    oval(x,y,6,6,PINK);oval(x,y,4,4,CREAM);oval(x,y,2,2,PINK);
}
static void bow(int x,int y){
    for(int i=-1;i<=1;i+=2){
        line(x-3,y+i*7,x+3,y,GOLD);line(x-2,y+i*7,x+4,y,CREAM);
        line(x-3,y+i*7,x-6,y,AQUA);
    }
    arrow(x+3,y,1,0,CREAM);
}
static void doorway(int x,int y){
    rect(x-7,y-7,10,15,AQUA);rect(x-5,y-5,6,11,INK);
    rect(x-3,y-3,9,7,INK);arrow(x+3,y,1,0,CREAM);
}
enum {RESUME,EASY,SOUND,RETRY,PLOT,SAVE,DISCARD,RETURN};
static void action(int x,int y,int k,int on){
    oval(x,y,9,9,INK);
    if(k==RESUME){
        for(int i=0;i<10;i++)rect(x-3+i,y-6+i*2/3,1,13-i*4/3,AQUA);
    }else if(k==EASY){
        heart(x,y,on?PINK:0x7584a3);
        if(on){oval(x+4,y+2,5,5,INK);checkMark(x+3,y+1,AQUA);}
        else rect(x-3,y-1,7,2,CREAM);
    }else if(k==SOUND){
        rect(x-6,y-2,5,5,CREAM);
        for(int i=0;i<5;i++)rect(x-i,y-5+i,1,11-2*i,CREAM);
        if(on){oval(x+3,y,3,5,AQUA);oval(x+2,y,3,4,INK);rect(x+2,y-2,2,5,AQUA);}
        else{line(x+2,y+2,x+6,y-2,PINK);line(x+2,y-2,x+6,y+2,PINK);}
    }else if(k==RETRY){
        oval(x,y,6,6,GOLD);oval(x,y,4,4,INK);
        rect(x-7,y,5,4,INK);
        for(int i=0;i<4;i++)rect(x-7,y-i,7-2*i,1,GOLD);
    }else if(k==PLOT){
        for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++)
            rect(x+i*5-1,y+j*5-1,3,3,i==j?GOLD:AQUA);
    }else if(k==RETURN)arrow(x,y,-1,0,CREAM);
    else{
        rect(x-6,y-6,13,13,0x7cb1ff);rect(x-3,y-6,7,5,INK);
        rect(x+1,y-5,2,3,CREAM);rect(x-4,y+1,9,6,CREAM);rect(x-3,y+3,6,1,0x5279ad);
        if(k==DISCARD)for(int i=-1;i<=1;i++){
            line(x-7,y+6+i,x+7,y-6+i,PINK);line(x-7,y-6+i,x+7,y+6+i,PINK);
        }
    }
}
