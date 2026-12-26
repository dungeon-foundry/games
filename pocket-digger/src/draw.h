static Col symbol(char c);
static void gem(int x,int y,Col c){
    for(int j=-13;j<=13;j++){
        int w=low(13,15-abs(j));
        box(x-w-2,y+j,2*w+5,1,INK);
        box(x-w,y+j,2*w+1,1,mix(c,j<0?MILK:INK,j<0?85:55));
        box(x-w/2,y+j,w,1,j<0?MILK:c);
    }
    box(x-11,y-2,23,2,0xffffff);
}
static void pet(int x,int y,Col c){
    int f=(tick/32)%2;
    int species=c==MINT||c==GOLD?0:branch(save.site)%4;
    if(!species){oval(x-7,y-9-f,4,8,c);oval(x+7,y-9,4,8,c);}
    if(species==1){oval(x-10,y-7,6,6,c);oval(x+10,y-7,6,6,c);
        oval(x-10,y-7,3,3,ROSE);oval(x+10,y-7,3,3,ROSE);}
    if(species==2){for(int i=-1;i<=1;i+=2){
        line(x+i*7,y-5,x+i*11,y-15,4,c);box(x+i*10-3,y-14,6,8,c);}}
    if(species==3){for(int i=-1;i<=1;i+=2){
        line(x+i*8,y,x+i*17,y-5-f,4,c);line(x+i*9,y+7,x+i*18,y+3+f,4,c);}}
    oval(x,y+2,14,12,INK);oval(x,y+1,12,10,c);oval(x,y+5,9,6,MILK);
    for(int a=-1;a<=1;a+=2){box(x+a*6-1,y-2,3,5,INK);box(x+a*9-1,y+4,3,2,ROSE);}
    box(x-2,y+3,4,2,INK);
}
static void pal(int x,int y,Col c){
    pet(x,y,c);
    int prints=total(BONE),stars=hats();
    if(prints){
        Col cap=prints%3==1?ROSE:prints%3==2?MINT:GOLD;
        oval(x,y-11,9,6,INK);oval(x,y-11,7,5,cap);
        box(x-12,y-10,25,5,INK);box(x-11,y-9,23,3,cap);
        box(x-6,y-14,4,3,MILK);
    }
    if(stars){
        box(x-9,y-14,19,6,GOLD);
        for(int i=-1;i<=1;i++)star(x+8*i,y-19+abs(i)*3,4,i?GOLD:0xff99dd);
        if(stars>1)star(x+16*cos(tick*.06),y-23+4*sin(tick*.06),3,MILK);
    }
}
static void miner(int x,int y){
    int f=look<0?-1:1,b=(tick/32)%2;
    halo(x+f*10,y-8,70,GOLD,38);
    box(x-12,y+14,24,7,INK);box(x-2,y+15,4,7,0x563443);
    panel(x-11,y+2,22,15,INK,0x459492);
    box(x-f*14-4,y+1,9,14,0x873f36);
    box(x-13,y+1-b,26,6,0xe54432);box(x-f*14-4,y+4,9,5,0xff7840);
    oval(x,y-4-b,14,11,INK);oval(x+f*2,y-3-b,11,8,0xffc28a);
    for(int i=0;i<=1;i++){
        int eye=x+(i*9-2)*f;
        box(eye-1,y-4-b,3,tick%253>246?1:5,INK);
        if(tick%253<=246)box(eye,y-4-b,1,1,MILK);
    }
    box(x-7*f-2,y-b,4,2,ROSE);
    if(pop){box(x+f*3-2,y+2-b,5,2,INK);box(x+f*5,y+1-b,2,2,INK);}
    oval(x,y-15-b,14,7,INK);oval(x,y-15-b,12,6,0xf1952f);
    box(x-10,y-17-b,19,6,GOLD);box(x-16,y-11-b,32,5,INK);box(x-15,y-11-b,30,3,GOLD);
    oval(x+f*9,y-14-b,6,6,INK);oval(x+f*9,y-14-b,4,4,0xffffda);
    halo(x+f*9,y-14-b,25,GOLD,92);
    int lift=swing?12-abs(6-swing)*2:0;
    int ax=x+f*13,ay=y+10,ex=ax+f*(5+lift),ey=y-5+lift;
    if(swing&&g.face==UP){ax=x+f*12;ay=y-3;ex=x+f*(13-lift);ey=y-23;}
    if(swing&&g.face==DOWN){ax=x+f*11;ay=y+6;ex=x+f*(15-lift);ey=y+21;}
    if(cool&&walkX)box(x+f*6-4,y+18,9,5,0x422239);
    line(ax,ay,ex,ey,5,INK);line(ax,ay,ex,ey,3,0xba6745);
    line(ex-f*6,ey-4,ex+f*7,ey+4,5,INK);line(ex-f*6,ey-4,ex+f*7,ey+4,3,rank()?symbol(" adef"[low(3,rank())]):0xb0e4dd);
}
static void landscape(int X,int Y){
    for(int i=0;i<Y;i++)box(0,i,640,1,mix(0x608cab,0xffdea1,i*256/high(Y,1)));
    oval(504,Y-130,27,27,0xffefb7);
    for(int j=0;j<2;j++)for(int i=-1;i<30;i++){
        int scroll=X/(5-j);
        int x=i*31+scroll%31,h=42+hash2(i-scroll/31,j)%58-j*30;
        for(int k=0;k<h;k+=2)box(x-k/3,Y-h+k,k*2/3+1,2,j?0x316166:0x538484);
    }
    for(int i=0;i<3;i++){
        int bx=390+((tick/3+i*34)%311),by=Y-80+8*sin(i+tick*.04);
        int f=4*sin(i+tick*.16);
        line(bx,by,bx+5,by+f,2,0x546178);line(bx+5,by+f,bx+11,by,2,0x546178);
    }
    int x=X+T*16,y=Y;
    box(x+5,y-63,105,63,0x56333a);for(int i=0;i<6;i++)box(x+8,y-57+i*10,98,8,0xb96443);
    box(x+75,y-107,17,50,0x693945);
    for(int i=0;i<4;i++){int p=(tick/2+i*14)%56;oval(x+82+6*sin(.1*p),y-109-p,6+p/6,6+p/7,0xffe6bc);}
    for(int j=0;j<14;j++){
        box(x+54-j*5,y-108+j*4,8+j*10,8,0x582738);
        box(x+56-j*5,y-111+j*4,4+j*10,5,j%3?0xcd4834:0xf6703d);
    }
    panel(x+64,y-46,30,48,INK,0x693945);box(x+84,y-21,5,5,GOLD);
    panel(x+19,y-46,32,29,0x602e37,GOLD);box(x+33,y-46,4,29,0x753a37);box(x+19,y-34,32,4,0x753a37);
    halo(x+35,y-30,47,GOLD,92);
}
static void fossil(int x,int y,Col c){
    oval(x,y,13,12,INK);oval(x,y,11,10,c);
    int ax=x,ay=y;
    for(int k=0;k<22;k++){
        double t=k*.49;
        int bx=x+cos(t)*k*.5,by=y+sin(t)*k*.45;
        line(ax,ay,bx,by,2,0x855246);ax=bx;ay=by;
    }
    for(int i=0;i<4;i++)line(x+8-i*3,y+6,x+15-i*2,y+11,2,c);
}
static void wings(int x,int y){
    int f=look,j=sin(tick*.25)*5;
    for(int i=0;i<3;i++)oval(x-f*(12+i*4),y+7-i*i,6-i,6-i,0xe67f36);
    oval(x,y+5,14,14,INK);oval(x,y+5,12,12,GOLD);
    oval(x+f*3,y+8,8,8,MILK);
    for(int i=0;i<3;i++){
        line(x-f*5,y+5+i*2,x-f*(21-i*3),y+j-7+i*5,6,INK);
        line(x-f*5,y+5+i*2,x-f*(21-i*3),y+j-7+i*5,4,MINT);
    }
    oval(x+f*4,y-8,14,13,INK);oval(x+f*4,y-8,12,11,GOLD);
    for(int i=0;i<2;i++)line(x+f*6-i*8,y-15,x+f*2-i*8,y-23+i*3,4,0xff963c);
    box(x+f*8-2,y-13,5,7,INK);box(x+f*8-2,y-13,2,2,MILK);
    box(x+f*4-2,y-5,6,3,ROSE);box(x+f*16-4,y-7,8,5,0xf57d38);
    for(int i=0;i<3;i++)star(x-f*(23+(tick/2+17*i)%36),y+8*sin(i+tick*.1),2,GOLD);
}
static Col symbol(char c){
    switch(c){
    case 'r':case 'm':return 0x84e7ff;
    case 'u':case 'n':case 'U':return 0xffc06b;
    case 'w':case 'y':case 'W':return 0xaaff84;
    case 'Z':case 'z':return 0xff8ad1;
    case 'p':case 'P':return 0x7cead9;
    case 'f':return 0xffae85;
    case 'V':case 'v':return 0x88e967;
    case 'B':case 'b':return 0xff7454;
    case 'S':case 's':return 0xffb635;
    case 'K':case 'k':return 0xe7fc6c;
    case 'C':case '1':case '2':case '3':return 0x78edff;
    case 'o':case 'H':return 0xe8a1ff;
    case 'A':case '~':return 0x52baff;
    case 'a':return MINT;
    case 'd':return 0x6dadff;
    case 'e':return ROSE;
    default:return GOLD;
    }
}
static void specimen(int x,int y,int n){
    Col c=n?regions[branch(n)].light:0x69e9ff;
    if(n%4==0)gem(x,y,c);
    if(n%4==1){oval(x,y,13,13,INK);oval(x,y,11,11,mix(c,INK,60));oval(x-2,y-3,9,8,c);oval(x-4,y-5,4,3,MILK);}
    if(n%4==2){
        for(int i=-2;i<=2;i++){line(x,y+10,x+i*6,y-11+i*i*2,8,INK);
            line(x,y+10,x+i*6,y-11+i*i*2,5,i%2?c:mix(c,MILK,94));}
        box(x-6,y+9,13,4,c);
    }
    if(n%4==3){
        for(int i=0;i<6;i++)oval(x+8*cos(i*1.05),y+8*sin(i*1.05),6,6,c);
        oval(x,y,7,7,INK);oval(x,y,4,4,GOLD);
    }
    star(x+9,y-9,3+((tick/15+n)%4),MILK);
}
static char gateMark(char c){
    switch(c){
    case 'A':return 'O';
    case 'D':return '+';
    case 'a':return '1';
    case 'd':return '2';
    case 'e':return '3';
    case 'M':return 'X';
    default:return c;
    }
}
static void icon(int x,int y,char c){
    Col a=symbol(c);int w=(int)(2*sin(.08*tick));
    if(c=='G'){
        halo(x,y,46,GOLD,148);
        if(!save.site){
            oval(x,y+3,17,14,0x482d41);oval(x,y,15,12,0x815666);
            line(x-12,y+4,x,y-4,4,GOLD);line(x,y-4,x+8,y+4,4,0x84ebfa);
            star(x+6,y-6,7+w,MILK);
        }else specimen(x,y,save.site);
        return;
    }
    if(c=='p'){oval(x,y,20,19,INK);pet(x,y+4,regions[branch(save.site)].light);return;}
    if(c=='f'){fossil(x,y,0xffd49a);return;}
    if(c=='o'){
        for(int i=0;i<3;i++){oval(x,y,19-i*5,20-i*5,mix(a,INK,i*65));oval(x,y,16-i*5,17-i*5,INK);}
        star(x+14*cos(tick*.07),y+15*sin(tick*.07),4,MILK);return;
    }
    if(c=='?'||c=='y'){
        if(c=='?'){
            halo(x,y,28,MILK,65);
            line(x-4,y-21,x+5,y-7,5,INK);line(x+5,y-7,x-5,y+5,5,INK);line(x-5,y+5,x+4,y+21,5,INK);
            oval(x,y,11,11,INK);center(x,y-7,2,MILK,"?");
        }else{
            line(x,y+17,x+w,y-8,4,MINT);
            for(int i=0;i<6;i++)oval(x+w+9*cos(i*1.05),y-6+8*sin(i*1.05),5,5,ROSE);
            oval(x+w,y-6,6,6,GOLD);oval(x-5,y+8,6,3,MINT);
        }
        return;
    }
    if(strchr(tools,c)){
        halo(x,y,35,a,74);oval(x,y,17,17,INK);oval(x,y,15,15,a);oval(x,y,12,12,INK);
        if(c=='r'){for(int i=0;i<9;i++)box(x-i,y-9+i,2*i+1,2,a);oval(x,y+2,8,7,a);box(x-4,y,3,4,MILK);}
        if(c=='w'){box(x-1,y-2,3,12,MINT);oval(x,y-4,6,6,ROSE);oval(x+4,y+3,4,2,a);}
        if(c=='m'){oval(x,y,7,10,a);oval(x,y,5,8,0x6454ba);line(x-3,y+3,x+3,y-4,2,MILK);}
        if(c=='u'){oval(x,y+w,8,8,GOLD);box(x+2,y-3+w,3,4,INK);box(x+6,y+w,5,4,ROSE);}
        if(c=='n'){oval(x,y-2,5,7,MILK);for(int i=0;i<3;i++)box(x-10+i*2,y+2+i*3,21-4*i,2,0xdf895b);}
        if(c=='i'){panel(x-7,y-7,15,16,a,0x492c3a);box(x-2,y-11,5,4,a);box(x-1,y,3,6,MILK);}
        if(c=='s'){oval(x,y,6,6,GOLD);for(int i=0;i<8;i++)box(x-1+9*cos(i*.785),y-1+9*sin(i*.785),3,3,MILK);}
        if(c=='z')star(x,y,9+w,0xff9ad5);
        if(c=='v'){line(x,y+8,x,y-3,3,a);oval(x-5,y-6,5,3,MINT);oval(x+4,y-1,5,4,a);}
        if(c=='k'){oval(x-5,y-3-w,5,4,MILK);oval(x+5,y-3-w,5,4,MILK);oval(x,y+3-w,4,6,a);}
        if(c=='t'){box(x-7,y+6,15,3,MILK);line(x,y+5,x+(g.lever?6:-6),y-6,4,MILK);oval(x+(g.lever?6:-6),y-6,5,5,g.lever?GOLD:0x59c0ff);}
        if(c=='b'){box(x-6,y-5,13,14,a);box(x-6,y,13,4,MILK);star(x+3,y-8,4+w,GOLD);}
        if(c>='1'&&c<='3'){char s[]={c,0};center(x,y-7,2,g.bell>=c-'0'?MINT:MILK,s);}
        return;
    }
    if(c=='~'){
        box(x-22,y-20,44,42,0x245785);
        for(int j=0;j<3;j++)for(int i=0;i<44;i+=2)
            box(x-22+i,y-18+j*14+sin(i*.18+tick*.08+j)*2,2,3,j?a:0x9fe5ff);
        return;
    }
    if(c=='l'){
        box(x-12,y-22,5,T,0xb27550);box(x+8,y-22,5,T,0xb27550);
        for(int l=0;l<3;l++)box(x-11,y-19+l*15,23,4,0xf8c175);
        return;
    }
    if(c==' '||c==':'||c=='.'||c==','||c=='#')return;
    if(strchr(arrows,c)){
        int k=(int)(strchr(arrows,c)-arrows);
        oval(x,y,16,16,INK);
        for(int i=-1;i<=1;i+=2)line(x+9*dx[k],y+9*dy[k],x-2*dx[k]+i*9*dy[k],y-2*dy[k]+i*9*dx[k],4,MILK);
        line(x-10*dx[k],y-10*dy[k],x+8*dx[k],y+8*dy[k],4,GOLD);return;
    }
    int open=pass(&g,c,0,rank(),save.bird);
    panel(x-21,y-21,42,42,open?0x4d635c:a,open?0x2d3542:0x252033);
    if(open){
        char mark[]={gateMark(c),0};center(x,y-11,2,MILK,mark);
        line(x-10,y+8,x-3,y+14,3,MINT);line(x-3,y+14,x+11,y+5,3,MINT);return;
    }
    if(c=='V'){
        for(int i=-12;i<=12;i+=12){line(x+i,y-16,x-i,y+16,4,0x459655);oval(x+i,y+i/2,6,4,a);}
    }else if(c=='S'||c=='B'||c=='H'){
        for(int i=-12;i<=12;i+=12){
            line(x+i-5,y-16,x+i+5,y+16,4,c=='S'?0xa9e6ff:a);
            line(x+i+5,y-16,x+i-5,y+16,2,a);
        }
    }else{
        box(x-13,y-12,4,25,a);box(x+10,y-12,4,25,a);
        char name[]={gateMark(c),0};
        center(x,y-7,2,a,name);
    }
}
static void flora(int x,int y,int b,unsigned n){
    int p=sin(tick*.055+n%31)*2;
    Col a=regions[b].light;
    switch(b%6){
    case 0:case 1:
        for(int i=0;i<3;i++){
            int u=x+6*i,h=9+(n>>i)%12;
            line(u,y,u+i*2-2+p,y-h,3,0x679957);
            oval(u+i*2-2+p,y-h,3,3,i==1?MILK:a);
        }break;
    case 2:case 3:
        for(int i=-1;i<=1;i++){
            int h=17-abs(i)*7;
            line(x+i*6,y,x+i*10,y-h,7,mix(a,INK,80));line(x+i*6-1,y,x+i*10-1,y-h,3,a);
        }break;
    case 4:
        line(x,y,x+p,y-23,4,a);line(x,y-8,x-9,y-13,4,ROSE);
        line(x,y-14,x+10,y-19,4,ROSE);oval(x+p,y-22,4,4,MILK);break;
    case 5:
        for(int i=0;i<2;i++){int u=x+i*10,h=11+i*6;box(u-2,y-h,4,h,MILK);oval(u,y-h,8,5,a);box(u-3,y-h-3,4,3,MILK);}break;
    }
}
// Tunnelling permanently exposes nearby pockets. Map hints lift the veil.
static int buried(int x,int y){
    if(hints||!save.site||!strchr("Gpfvbks123z",g.tile[y][x]))return 0;
    for(int j=high(1,y-3);j<=low(H-2,y+3);j++)
    for(int i=high(1,x-3);i<=low(W-2,x+3);i++)
        if(abs(i-x)+abs(j-y)<=3&&((g.x==i&&g.y==j)||strchr(":l",g.tile[j][i])))return 0;
    return 1;
}
static void terrain(int X,int Y){
    int b=branch(save.site);
    Region r=regions[b];
    if(night(save.site)){
        r.top=mix(r.top,0x3c356a,145);r.base=0x33244b;r.rock=0x292041;
        r.light=0xff91d6;
    }
    box(0,0,640,480,0x171526);
    if(!b&&Y+3*T>0)landscape(X,Y+3*T);
    for(int j=0;j<H;j++)for(int i=0;i<W;i++){
        int x=X+i*T,y=Y+j*T;if(x<-T||x>640||y<-T||y>480||(!b&&j<3))continue;
        char c=g.tile[j][i];unsigned s=hash2(i+save.site,j);
        if(c==' '||c==':'||c=='l'||c=='o'){
            box(x,y,T,T,mix(0x201c30,r.base,40+s%32));
            for(int k=0;k<4;k++)box(x+(k*13+s%7)%36,y+7*k,6,4,0x211c30);
            continue;
        }
        int depth=(j*11+(int)(14*sin(i*.43))+s%15);
        Col dirt=mix(r.top,r.base,depth);
        if(c=='#'){
            box(x,y,T,T,0x211e31);
            Col dark=mix(r.rock,INK,90),edge=mix(r.rock,MILK,54);
            int split=11+s%16;
            for(int k=0;k<3;k++){
                int u=x+(k==2?split:0),v=y+(k?20:0),w=k==0?43:k==1?split-1:43-split,h=k?23:19;
                panel(u,v,w,h,dark,mix(r.rock,INK,(s>>k)%60));
                box(u+5,v+2,w-9,2,edge);box(u+3,v+h-5,w-6,4,dark);
                if(k==0&&s%3==0){
                    line(u+11,v,u+18,v+9,3,INK);line(u+18,v+9,u+14,v+16,2,INK);
                }
            }
            if(b==1||b==8||b==11){
                int a=(s%3)*7;
                line(x+a,y,x+a+12,y+22,4,0x363342);
                line(x+a+12,y+22,x+a+5,y+42,3,0x363342);
                oval(x+a+8,y+13,5,2,0x619368);
            }
            continue;
        }
        box(x,y,T,T,dirt);
        for(int k=0;k<8;k++){
            unsigned h=hash2(s,k);
            box(x+h%34,y+(h>>8)%38,3+h%8,2+h%4,mix(dirt,k%3?INK:r.light,42));
        }
        for(int k=0;k<T;k+=4){
            int h=(int)(sin((i*T+k)*.025)*11+sin((i*T+k)*.011)*14)+30;
            int m=(h+T*3-j*T)%(T*3);
            if(m<0)m+=T*3;
            if(m<T)box(x+k,y+m,4,5,mix(dirt,INK,51));
        }
        if(j>0&&strchr(" :l",g.tile[j-1][i])){
            box(x,y,T,4,mix(dirt,MILK,42));box(x,y+4,T,4,mix(dirt,INK,24));
        }
        if(!b&&j==3){
            for(int k=0;k<3;k++)line(x+22,y+3,x+12+k*10,y+13+(s>>k)%12,3,0x774231);
            box(x,y,T,11,0x39624b);box(x,y,T,6,0x8ebe42);
            for(int k=0;k<6;k++)box(x+k*7,y-(s>>k)%8,4,8,0xbedd62);
        }
        if(c==','&&s%8==0){
            Col a=mix(dirt,MILK,85);
            line(x+6,y+15,x+34,y+24,3,a);
            for(int k=0;k<5;k++)line(x+9+k*5,y+11+k*2,x+7+k*5,y+23+k*2,3,a);
            oval(x+33,y+24,6,5,a);box(x+33,y+22,3,3,dirt);
        }
    }
    for(int j=0;j<H;j++)for(int i=0;i<W;i++){
        int x=X+i*T+22,y=Y+j*T+22;if(x<-50||x>690||y<-50||y>530||(!b&&j<2))continue;
        unsigned s=hash2(i,j+b);
        if(b&&j>1&&g.tile[j][i]==' '&&g.tile[j-1][i]=='#'&&s%3==1){
            for(int l=0;l<3;l++)line(x-13+l*10,y-22,x-15+l*10,y-16-(s>>l)%6,5,r.rock);
            if(b==4||b==10)oval(x,y-12+(tick/2+s)%29,2,3,r.light);
        }
        if(j&&g.tile[j-1][i]==' '&&g.tile[j][i]!=' '&&s%3==0)
            flora(x-5,y-23,b,s);
        if(buried(i,j)){
            halo(x,y,26,GOLD,85);
            line(x-15,y+7,x,y-6,4,INK);line(x,y-6,x+12,y+6,4,INK);
            star(x,y-6,4+tick/10%5,MILK);continue;
        }
        if(b||j>2||g.tile[j][i]=='l')icon(x,y,g.tile[j][i]);
        if(strchr(relics,g.tile[j][i])){
            int t=(tick/2+s)%32;
            star(x+17*sin(s%99+t*.11),y-t,2+t%4,MILK);
        }
    }
    for(int k=0;k<20;k++){
        int x=(hash2(k,5)+tick/5)%640,y=60+hash2(k,1)%360+7*sin(k+tick*.035);
        if((tick/16+k)%5<2){
            if(night(save.site))star(x,y,3,0xffb3d3);
            else box(x,y,3,3,mix(r.light,INK,70));
        }
    }
}
