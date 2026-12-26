#pragma once
#include "game.h"
using C=uint32_t;
constexpr C ink=0x110e29,paper=0xfff1cc,gold=0xffc442,mint=0x75ffca,pink=0xff7192,blue=0x67d9ff;
struct Paint {
    C pix[240][320];
    int dx=0,dy=0,t=0;
    bool padLabels=false;
    void dot(int x,int y,C c){
        x+=dx;y+=dy;
        if(unsigned(x)<320&&unsigned(y)<240)pix[y][x]=c|0xff000000;
    }
    void box(int x,int y,int w,int h,C c){
        for(int j=0;j<h;++j)for(int i=0;i<w;++i)dot(x+i,y+j,c);
    }
    void line(int x,int y,int X,int Y,C c){
        int n=max(1,max(abs(X-x),abs(Y-y)));
        for(int i=0;i<=n;++i)dot(x+i*(X-x)/n,y+i*(Y-y)/n,c);
    }
    void disk(int x,int y,int r,C c){
        for(int j=-r;j<=r;j++){
            int u=int(sqrt(r*r-j*j));box(x-u,y+j,u*2+1,1,c);
        }
    }
    void rim(int x,int y,int r,C c,int stride=1){
        for(int i=0;i<r*8;i+=stride){
            double a=pi*.25*i/r;
            dot(x+lround(cos(a)*r),y+lround(sin(a)*r),c);
        }
    }
    C mix(C a,C b,int f){
        C rb=((a&0xff00ff)*(256-f)+(b&0xff00ff)*f)>>8;
        C g=((a&0xff00)*(256-f)+(b&0xff00)*f)>>8;
        return (rb&0xff00ff)|(g&0xff00);
    }
    void star(int x,int y,int r,C c){
        for(int i=-r;i<=r;i++){
            int w=i==0?r:(r-abs(i))/2;box(x-w,y+i,2*w+1,1,c);
        }
    }
    static const char* glyph(char c){
        // Original five-column lettering. Each byte describes one horizontal row.
        static const char* abc[]={
            "0e11111f111111","1e11111e11111e","0f10101010100f","1e11111111111e",
            "1f10101e10101f","1f10101e101010","0f10101711110f","1111111f111111",
            "0e04040404040e","0702020212120c","11121418141211","1010101010101f",
            "111b1515111111","11191513111111","0e11111111110e","1e11111e101010",
            "0e11111115120d","1e11111e141211","0f10100e01011e","1f040404040404",
            "1111111111110e","11111111110a04","1111111515150a","11110a040a1111",
            "11110a04040404","1f01020408101f","0e11131519110e","040c040404040e",
            "1e01010e10101f","1e01010e01011e","02060a121f0202","1f10101e01011e",
            "0e10101e11110e","1f010204080808","0e11110e11110e","0e11110f01010e"};
        if(c>='A'&&c<='Z')return abc[c-'A'];
        if(c>='0'&&c<='9')return abc[26+c-'0'];
        switch(c){
        case '!':return "04040404040004";case '?':return "0e110102040004";
        case '/':return "01010204081010";case '-':return "0000001f000000";
        case '+':return "0004041f040400";case '.':return "00000000000606";
        case '<':return "01020408040201";case '>':return "10080402040810";
        case ':':return "00060000000600";case '^':return "040a1100000000";
        default:return "00000000000000";
        }
    }
    void text(int x,int y,string s,C c=paper,int z=1,bool bold=false){
        for(char ch:s){
            auto g=glyph(ch);
            for(int j=0;j<7;j++){
                auto nib=[](char a){return a>='a'?a-'a'+10:a-'0';};
                int v=nib(g[j*2])*16+nib(g[j*2+1]);
                for(int i=0;i<5;i++)if(v&(16>>i))box(x+i*z,y+j*z,z+bold,z,c);
            }
            x+=6*z+bold;
        }
    }
    void center(int y,string s,C c=paper,int z=1,bool bold=false){
        text(160-int(s.size())*(6*z+bold)/2,y,s,c,z,bold);
    }
    int world=0;
    void cave(){
        // Sky, water, far stone, near stone, foliage, luminous highlights.
        static constexpr C palette[][6]={
            {0x27163e,0x33afa3,0x25445f,0x202043,0x299f85,0x9cffac},
            {0x321634,0xff9254,0x79404e,0x472442,0xd86044,0xffd970},
            {0x10183d,0x75d4e6,0x35467a,0x292453,0x407fbc,0xc0fbff},
            {0x271946,0x8784ec,0x40396f,0x211c4a,0x9f4f9c,0xffa4c7},
            {0x101b47,0x17a5b1,0x144167,0x10254b,0x1b838b,0x6fffd4},
            {0x361846,0xfa6471,0x772c51,0x401944,0xe76449,0xffdb69},
            {0x172648,0x68c479,0x285e63,0x183a47,0x399f80,0xe3fb83},
            {0x342456,0xeb87cf,0x774788,0x462955,0xda548e,0xffcf93},
            {0x102b62,0x4abfeb,0x245589,0x162d58,0x307fc3,0xaefbfe},
            {0x301f30,0xed9e60,0x79403c,0x42223a,0xd66a35,0xffda8b},
            {0x241651,0x4ed6c8,0x2d5082,0x20234c,0x6a8dea,0xfcaadd},
            {0x0d2744,0x419ba9,0x194468,0x101f44,0x347879,0xf3ee87},
            {0x211638,0x988acd,0x4e467e,0x262049,0x5772ab,0xaaf2ff},
            {0x422450,0xffc257,0x974953,0x512741,0xf27b4f,0xffeaaa}
        };
        auto& pal=palette[world];C glint=pal[5];
        for(int j=0;j<240;j++)box(0,j,320,1,mix(pal[0],pal[1],j));
        // Long, broken shafts of light in the grotto.
        for(int x=0;x<320;x++){
            int u=(x+47*world)%113;
            if(u>29)continue;
            for(int y=30;y<198;++y){
                int X=(x+(195-y)/3)%320;
                dot(X,y,mix(pix[y][X],glint,u<20?17:8));
            }
        }
        for(int i=0;i<3;i++){
            C sh=i==2?ink:pal[2+i];
            for(int x=0;x<320;x++){
                int u=x+i*61+world*16;
                int tooth=abs(u%73-36),h=17+4*i+tooth*(4-i)/3+13*sin(.044*u+i*3);
                box(x,20,1,max(0,77-i*24-h/2+(tooth<6?(6-tooth)*5:0)),sh);
                int y=165+31*i-h/2+int(11*cos(.09*u+i));
                box(x,y,1,100,sh);
                if(!i)dot(x,y,mix(sh,glint,48));
            }
            if(!i){
                for(int j=0;j<4;j++){
                    int x=(20+j*87+11*world)%303;
                    for(int k=0;k<8;k++){
                        int y=121+int(13*sin(x*.064))+k%3;
                        box(x+k,y,1,60,mix(pal[2],pal[1],k%3==0?130:85));
                        box(x+k,y+(t/2+17*k)%39,1,3,mix(pal[2],glint,94));
                    }
                }
            }
        }
        for(int k=0;k<52;k++){
            int x=k*103%320,y=34+(k*43+k*k*7)%165-int(5*sin(t*.022+k));
            if((t+k*31)%210<14)star(x,y,2,glint);else dot(x,y,0x7bb4c0);
        }
        for(int k=0;k<16;k++){
            int x=4+k*21,y=26+(k*61)%37;
            line(x,22,x,y,0x0d152f);
            for(int j=26;j<y;j+=5){
                int s=(j%2)?1:-1;line(x,j,x+s*3,j-2,pal[4]);dot(x+2*s,j-1,glint);
            }
            disk(x,y,2,pal[4]);dot(x,y,glint);
        }
        for(int i=0;i<24;i++){
            int x=52+(i*61)%280, h=4+(i*23)%15;
            C c=mix(pal[3],pal[4],100);
            if(world==2||world==4||world==8||world==10||world==12){
                for(int j=0;j<h;++j){
                    int w=min(4,(h-j)/2);box(x-j/4-w,208-j,2*w+1,1,c);
                    line(x-j/4,208-j,x-j/4+w,208-j,pal[4]);
                }
                line(x-1,202,x-h/4,209-h,glint);
            }else{
                box(x-1,208-h,3,h,c);
                int w=h/3+1;
                disk(x,208-h,w,c);box(x-w,208-h,w*2+1,w+1,pal[3]);
                box(x-1,209-h,3,h-1,c);
                box(x-2,208-h-w+2,2,1,glint);dot(x+2,207-h,glint);
            }
        }
        for(int x=0;x<320;x++){
            int h=x<48?190:208;
            box(x,h,1,30,ink);box(x,h,1,4+(x*7%5),mix(pal[3],pal[4],134));
            box(x,h,1,2+(x/5%2),pal[4]);dot(x,h,glint);
            if(x%7==0)line(x,h-1,x+1,h-1-x%4,pal[4]);
        }
    }
    void critter(int x,int y,int i){
        int bob=sin(t*.11+i)*1.6;
        y+=bob;
        for(int d:{-1,1}){
            int xx=x+d*5;
            disk(xx,y-5,3,ink);disk(xx,y-5,2,0xe590f4);box(xx-1,y+5,3,2,pink);
            line(xx,y+2,xx+3*d,y-1+bob,0xeaa8ff);
        }
        disk(x,y,7,ink);disk(x,y,6,0xc578dd);disk(x,y-1,5,0xf5bdff);
        box(x-4,y,9,4,paper);
        for(int d:{-1,1}){
            box(x+d*3-1,y-2,2,(t+i*6)%107<6?1:3,ink);
            dot(x+d*4,y+1,0xf2748d);
        }
        box(x-1,y+1,2,1,ink);
    }
    void hero(int x,int y,int kick){
        x-=min(kick,10);y-=int(sin(min(1.,kick/32.)*pi)*15);
        for(int d:{-5,5}){disk(x+d,y+8,4,ink);box(x+d-2,y+7,5,3,0xb35447);}
        disk(x,y+3,8,ink);disk(x,y+3,6,0x43b9ae);box(x-3,y+3,6,4,0x226789);
        box(x-10,y-1,18,4,ink);box(x-9,y,17,2,0xff5569);
        line(x-8,y,x-15,y-2+int(sin(t*.12)*2),pink);
        int h=y-6+int(1.25*sin(t*.08));
        disk(x,h,11,ink);disk(x,h,10,0xdc7833);disk(x,h-1,9,gold);
        box(x-9,h-5,19,3,0xffdf74);
        disk(x+3,h,8,ink);box(x-5,h-3,17,7,ink);
        for(int e:{1,8})box(x+e,h-2,2,kick>15||t%137<6?1:4,paper);
        box(x+3,h+3,3,1,pink);
        box(x-11,h-7,22,3,0xd66a35);box(x-10,h-7,20,1,gold);
        disk(x+4,h-8,5,ink);disk(x+4,h-8,4,0x71d6da);disk(x+5,h-9,3,paper);
        disk(x+10,y+3,3,ink);disk(x+10,y+3,2,gold);
    }
    void bomb(int x,int y,bool lit){
        int wig=int(sin(t*(lit?.81:.17))*3);
        line(x,y-5,x+wig,y-9,ink);line(x+wig,y-9,x+4+wig,y-10,gold);
        star(x+4+wig,y-10,lit?4:2,t%6<3?gold:paper);
        disk(x,y,6,ink);disk(x,y,5,0x584672);disk(x+1,y+1,4,0x241733);
        box(x-3,y-3,2,2,paper);box(x-2,y,1,2,paper);box(x+2,y,1,2,paper);
    }
    void chevrons(int x,int y,int n){
        if(!n){box(x-5,y,11,2,gold);return;}
        for(int i=0;i<n;i++){
            int u=x+8*i-4*(n-1);
            for(int d:{-1,1})for(int j=0;j<=1;j++)line(u,y-2+j,u+d*3,y+1+j,gold);
        }
    }
    void groupDots(int x,int y,char group,bool next){
        int n=group-'0';
        box(x-8,y-4,17,9,ink);
        if(next){
            box(x-7,y-3,15,7,mint);
            for(int i=0;i<3;i++)box(x-2+i,y+4+i,5-i*2,1,mint);
        }
        for(int i=0;i<n;i++)box(x+5*i-(n-1)*5/2-1,y-1,3,3,next?ink:paper);
    }
    void tile(Tile tile,char group='1'){
        int x=tile.pos.x,y=tile.pos.y;
        char c=tile.id;
        if(c=='.')return;
        if(puffTile(c)){
            disk(x,y,11,ink);disk(x,y,10,0x3d87bb);rim(x,y,10,blue);
            critter(x,y,x);box(x-6,y-7,4,1,paper);
            if(numbered(c))groupDots(x,y-10,c,c==group);
            if(c=='b'||c=='B'){
                box(x-8,y-12,17,7,ink);chevrons(x,y-9,c=='b'?1:2);
            }
            return;
        }
        if(c=='*'){
            int Y=y+int(sin(t*.07)*2);
            star(x,Y,10,ink);star(x,Y,8,gold);star(x,Y,5,paper);return;
        }
        if(c=='p'){
            disk(x,y,9,ink);disk(x,y,8,0x1d7e8d);disk(x,y-1,6,mint);
            disk(x,y,4,0x216181);star(x,y,3,paper);box(x-5,y-5,3,2,paper);return;
        }
        if(c=='v'){
            disk(x,y,9,ink);disk(x,y,8,0x215796);
            box(x-1,y-6,3,13,paper);
            for(int d:{-1,1})for(int i=1;i<=4;i++)box(x-i,y+d*(7-i),2*i+1,1,blue);
            return;
        }
        if(c=='z'){
            disk(x,y,9,ink);disk(x,y,8,0x972d66);
            for(int i=-2;i<2;++i){
                line(x+i-3,y+1,x+i+2,y-6,gold);line(x+i-3,y,x+i+3,y,paper);
                line(x+i+3,y,x+i-2,y+6,gold);
            }
            return;
        }
        if(c=='f'){
            for(int i=0;i<6;i++){
                double a=i*pi/3+t*.014;int X=x+cos(a)*6,Y=y+sin(a)*6;
                disk(X,Y,4,ink);disk(X,Y,3,pink);dot(X,Y,paper);
            }
            disk(x,y,6,0x931c47);disk(x,y,4,gold);star(x,y,3,paper);return;
        }
        C a=0xf89958,d=0xbb4a46,l=0xffd77e;
        if(c=='#'){a=0x544d79;d=0x34304e;l=0x897ea1;}
        if(c=='h'||c=='H'){a=0x57b8d7;d=0x3363ae;l=0xa9fffa;}
        box(x-8,y-8,16,16,ink);box(x-6,y-7,12,14,d);box(x-7,y-5,14,10,d);
        box(x-6,y-6,11,10,a);box(x-5,y-7,9,2,l);box(x-7,y-4,2,6,a);
        box(x-5,y-5,3,2,l);box(x+5,y-4,2,6,a);
        if(c=='#'){box(x-3,y-3,6,6,d);box(x-2,y-2,4,4,a);}
        else if(c=='H'){
            disk(x,y,6,0x235895);box(x,y-5,1,11,paper);
            for(int i:{-1,1})for(int j:{-1,1}){
                line(x,y,x+4*i,y+3*j,l);line(x,y+4*j,x+2*i,y+3*j,paper);
                line(x+3*i,y+2*j,x+4*i,y+j,paper);
            }
            disk(x,y,1,paper);
        }
        else{
            int s=(x*y/64+x/16)%3-1;
            line(x+3*s,y-6,x-2,y,d);line(x-2,y,x+2,y-1,d);line(x+2,y-1,x+s,y+5,d);
            dot(x-4,y+3,l);box(x+3,y+2,2,2,d);
        }
    }
    void draw(Game& g,bool pad){
        padLabels=pad;
        if(g.shake)box(0,0,320,240,ink);
        t=g.time;dx=g.shake?int(sin(3*t)*2):0;dy=g.shake?int(cos(2*t)*2):0;
        world=g.room/12;cave();
        Board& b=g.b;
        char group=b.firstGroup();
        for(auto ob:b.tiles)if(!puffTile(ob.id)&&ob.id!='f')tile(ob);
        for(auto ob:b.tiles)if(puffTile(ob.id)||ob.id=='f')tile(ob,group);
        hero(24,178,g.kick);
        if(g.mode==Aiming){
            // Hidden Choir: mark the lone pearl on the near side of the wall.
            if(g.room==56)for(auto o:b.tiles)if(o.id=='p'&&o.pos.x<160){
                int x=o.pos.x,y=o.pos.y;
                rim(x,y,11,ink);rim(x,y,10,gold);rim(x,y,9,gold);
            }
            vector<V> arc,banks;Wave w=predict(b,b.aim,&arc,&banks);
            if(g.assist){
                Board preview=b;
                resolve(preview,w);
                for(size_t j=0;j<b.tiles.size();j++){
                    auto o=b.tiles[j];int x=o.pos.x,y=o.pos.y;
                    if(o.id==preview.tiles[j].id)continue;
                    if(puffTile(o.id)||o.id=='*'||o.id=='p'||o.id=='f'||o.id=='z'||o.id=='v'){
                        rim(x,y,12,ink);rim(x,y,11,mint,2);
                        if(t%60<42)star(x+8,y-8,3,paper);
                    }else{box(x-5,y-5,4,1,mint);box(x-5,y-5,1,4,mint);}
                }
            }
            for(int i=0;i<int(arc.size());i+=4){
                V p=arc[i];disk(p.x,p.y,2,ink);disk(p.x,p.y,1,i%20==t/4%5*4?gold:paper);
            }
            for(size_t i=0;i<banks.size();i++){
                V p=banks[i];
                bool twice=i+1<banks.size()&&(banks[i+1]-p).sq()<64;
                if(twice)i++;
                disk(p.x,p.y,twice?8:5,ink);chevrons(p.x,p.y,twice?2:1);
            }
            if(g.assist||g.room<3){
                rim(w.p.x,w.p.y,w.r,ink,2);rim(w.p.x,w.p.y,w.r-1,gold,2);
            }
            star(w.p.x,w.p.y,5,ink);star(w.p.x,w.p.y,4,paper);
            bomb(40,170,false);
        }else if(g.mode==Flying){
            V p=g.bomb.pos;bomb(p.x,p.y,true);
        }
        for(auto w:g.rings){
            if(w.r<0){
                box(w.p.x-2,0,5,220,blue);box(w.p.x,0,1,220,paper);continue;
            }
            if(!w.r){
                box(0,w.p.y-2,320,5,pink);box(0,w.p.y,320,1,paper);continue;
            }
            int r=int(w.r*(1-g.timer/9.));
            if(g.timer>6)disk(w.p.x,w.p.y,r,paper);
            rim(w.p.x,w.p.y,r+2,gold);rim(w.p.x,w.p.y,r,paper);
        }
        for(auto f:g.fx){
            int x=f.p.x,y=f.p.y;
            C cols[]={gold,pink,blue,paper};
            if(f.kind=='o')critter(x,y,0);
            else if(f.kind=='*')star(x,y,7,gold);
            else if(f.kind=='!')star(x,y,min(3,f.life/3),cols[f.color]);
            else {disk(x,y,2,ink);box(x-1,y-1,3,3,cols[f.color]);dot(x-1,y-1,paper);}
        }
        // Keep the initiating relay visible through the sparks of its wave.
        for(auto w:g.rings)if(w.source)tile({w.p,w.source});
        dx=dy=0;
        box(0,0,320,23,ink);box(0,216,320,24,ink);
        hud(g);
    }
    #include "panels.h"
};
