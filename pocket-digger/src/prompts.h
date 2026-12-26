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
    else center(x,y-7,2,GOLD,key==PICK?"SPACE":key==BACK?"X":"ESC");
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
static void speaker(int x,int y){
    box(x-12,y-4,9,9,MILK);
    for(int i=0;i<=7;i++)box(x-i,y-10+i,1,21-i*2,MILK);
    if(save.quiet)for(int i=-1;i<=1;i+=2)line(x+5,y+4*i,x+13,y-4*i,3,ROSE);
    else for(int i=0;i<2;i++)for(int j=-1;j<=1;j+=2)line(x+4+5*i,y-(4+3*i)*j,x+7+5*i,y,2,MINT);
}
