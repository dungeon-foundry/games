static void heart(int x,int y,int s){
    for(int j=0;j<2;j++){
        int a=x+(j?1:-3)*s;
        box(a,y-3*s,3*s,3*s,0xf43861);
        box(a-s,y-2*s,5*s,2*s,0xf43861);
    }
    for(int i=0;i<4;i++)box(x-(3-i)*s,y+i*s,(7-i*2)*s,s,i<2?0xf43861:0xc92854);
    box(x-2*s,y-2*s,s,s,MILK);
}
static void flower(int x,int y,Col c){
    for(int d=0;d<4;d++)box(x+dx[d]*4-2,y+dy[d]*4-2,5,5,c);
    box(x-2,y-2,5,5,GOLD);
}
static void sprite(int x,int y,int s,int flip,const char **art,int h,const Col *pal){
    for(int j=0;j<h;j++)for(int i=0;art[j][i];i++){
        char c=art[j][i];
        if(c!='.')box(x+(i-9)*s*flip-(flip<0?s:0),y+(j-h/2)*s,s,s,pal[c-'a']);
    }
}
static void mole(int x,int y,int s,int f,int moving){
    // Blue-black fur, broad cream claws, marigold kerchief and pink nose.
    static const char *art[]={
        "......aaaaaa......",
        "....aabbbccca.....",
        "...abbbcccccca....",
        "..abbccccccccca...",
        "..abcccccaaacca...",
        "..accccccaeaddaaa.",
        ".aaccccccaaaddfffa",
        ".agacccchhddddfffa",
        ".aagggccddddddaaa.",
        "agiggggggggggaa...",
        "aaaacggggggga.....",
        "..abccccdddda.....",
        ".abbbcccdddda.....",
        ".accccacdddda.....",
        "..aaaaaaaaaa......"};
    const Col colors[]={INK,0x657199,0x363959,0xffd5aa,0xffffff,0xff7284,0xffad27,0xd97584,0xff582e};
    int stride=moving?(tick/4%2?3:-3):0;
    for(int i=-1;i<=1;i+=2){
        int u=x+(4*s+stride)*i;
        panel(u-3*s,y+6*s,6*s,3*s+1,INK,0xdc8391);
    }
    sprite(x,y,s,f,art,SDL_arraysize(art),colors);
    int paw=x+f*(5*s+stride);
    panel(paw-3*s,y+3*s,6*s,5*s,INK,0xe88980);
    for(int j=-1;j<2;j++)box(paw+j*s*2-1,y+5*s,s,2*s,MILK);
    if(tick%174>167)box(x+f*2*s-s,y-3*s,3*s,2*s,0x363959);
}
static const Col coats[]={0xfff7dc,0xffbf75,0xffe6be,0xd6d2fc};
static void bunny(int x,int y,int s,int color,int wave,int happy){
    static const char *art[]={
        "....aa.....aa.....",
        "...abba...abba....",
        "...abca...acba....",
        "...abca...acba....",
        "...abca...acba....",
        "...abbbaabbbba...",
        "..abbbbbbbbbba....",
        ".abbbbbbbbbbbba...",
        ".abbbbabbbabbba..",
        ".abbbbabbbabbba...",
        ".abccbbddbbccba...",
        "..abbbbbbbbbba....",
        "...aeeeeeeeea.....",
        "...abbbffbbba.....",
        "...abffffffba.....",
        "..abbbbaabbbba....",
        "...aaaa..aaaa....."};
    const Col colors[]={0x412039,coats[color],0xff9090,0x9d4754,s==3?0xe54056:0x21b9ac,0xfff9e9};
    sprite(x+s,y,s,1,art,SDL_arraysize(art),colors);
    if(happy||tick%160>154)for(int j=-1;j<=1;j+=2){
        int u=x+(j<0?-2:2)*s;box(u-s,y,3*s,2*s,coats[color]);box(u-s,y,3*s,s,INK);
    }
    else for(int j=-1;j<=1;j+=2)box(x+(j<0?-3:2)*s,y,2*s,2*s,INK);
    for(int j=-1;j<=1;j+=2){
        int u=x+j*5*s,v=y+s*5;
        if(j>0&&wave){u+=s*2;v-=s*(3+tick/9%3);}
        panel(u-2*s,v-2*s,4*s+1,4*s+1,0x412039,coats[color]);
    }
}
