#include "marks.h"
static int cx(int p){return 32+p%W*T;}
static int cy(int p){return 111+p/W*T;}
typedef struct {Col sky,far,leaf,grass,top,deep,stone;} Season;
static const Season seasons[]={
    {0x70cef2,0x70babb,0x37926c,0xa8dd48,0xb85e3b,0x623044,0x64566a},
    {0xffcd86,0xf29469,0xb94f47,0xffae38,0xad493b,0x532441,0x6a4154},
    {0x68cfc7,0x359aaa,0x276073,0x76d890,0x95535b,0x402a4e,0x455475},
    {0x47407d,0x594c94,0x2d335e,0xb897ff,0x7d485d,0x322449,0x5d5082},
    {0xffa4a0,0xd97894,0x985480,0xffce68,0xba5843,0x5d2947,0x6e4866}
};
static Season season;
static void meadow(int ground){
    box(0,0,640,ground,season.sky);
    int grove=save.site/4;
    oval(455,ground-57,21,21,0xffeb9b);
    if(grove==3){
        oval(446,ground-64,18,18,season.sky);
        for(int i=0;i<32;i++)star(hash2(i,1)%640,hash2(i,3)%44,2,MILK);
    }
    for(int i=0;i<7&&grove!=3;i++){
        int x=hash2(i,4)%640,y=ground-65-(int)(hash2(i,5)%ground)/2;
        oval(x,y,25,7,MILK);oval(x-6,y-5,13,10,MILK);
    }
    for(int i=0;i<14;i++){
        int x=i*51,y=ground-15-hash2(i,6)%22;
        oval(x,y+6,60,24,season.far);
    }
    for(int i=0;i<42;i++){
        int x=i*16,y=ground-16-hash2(i,2)%17;
        oval(x,y,21,16,season.leaf);
        box(x,y-4,6,3,mix(season.leaf,season.grass,80));
    }
    for(int j=0;j<2;j++){
        int x=j?526:149;
        if(grove==1){
            for(int i=-1;i<=1;i++){
                int u=x+21*i,v=ground-54+abs(i)*15;
                box(u-5,v,11,30,0xffd88b);
                oval(u,v,17,11,0xd64436);oval(u-2,v-5,13,9,0xff6a38);
                box(u-9,v-8,6,6,MILK);box(u+5,v-3,5,4,MILK);
            }
            continue;
        }
        box(x-4,ground-53,9,38,0x773b3d);
        if(grove==2||grove==3){
            for(int i=-1;i<=1;i++)for(int k=0;k<3;k++){
                int u=x+28*i,v=ground-82+abs(i)*18+12*k;
                for(int w=1;w<=18;w+=2)box(u-w,v+w,w*2,3,w<9?MILK:season.leaf);
                box(u-4,v+12,6,3,season.grass);
            }
            continue;
        }
        for(int i=0;i<3;i++){
            int u=x+16*(i-1),v=ground-45-(i==1?13:0);
            oval(u,v,19,17,0x275659);
            oval(u,v-5,18,15,season.leaf);
            oval(u-4,v-11,13,8,season.grass);
            if(grove==4)flower(u,v,0xff9bb6);
            else box(u+1,v-1,5,6,0xff6345);
            box(u-7,v-9,6,3,0xfff08a);
        }
    }
    box(0,ground-10,640,12,season.leaf);
    for(int i=0;i<80;i++){
        int x=i*8,h=hash2(i,7)%9;
        box(x,ground-14,8,15+h,0x593043);
        box(x,ground-17,8,15+h,season.leaf);
        box(x,ground-19-h/2,8,10+h,season.grass);
        box(x,ground-19-h/2,8,3,0xffed95);
        if(h==3||h==6)flower(x,ground-25,h==3?MILK:0xff7071);
    }
}
static void stone(int x,int y){
    Col c=season.stone;
    for(int i=-21;i<=21;i+=2){
        int w=22-high(0,abs(i)-12);
        box(x-w,y+i,2*w,2,INK);
        if(abs(i)<19)box(x-w+3,y+i,2*w-6,2,mix(c,INK,i>11?116:0));
        if(i<-5&&i>=-17)box(x-w+4,y+i,17-i,2,mix(c,0xffe8cb,i<-13?125:55));
        if(abs(i)<12)box(x+9-i/2,y+i,7+i/2,2,mix(c,INK,55));
    }
    box(x-12,y-11,7,4,0xd2a990);box(x-11,y+7,5,4,mix(c,INK,80));
}
static int same(int p,int d){
    int q=neighbor(p,d);
    return q>=0&&tunnel(q);
}
static void tunnels(void){
    for(int layer=0;layer<3;layer++)for(int p=0;p<N;p++)if(tunnel(p)){
        int x=cx(p),y=cy(p);
        int r=25-layer*3;
        Col c=layer==0?0xe59551:layer==1?0x753334:0x28182f;
        oval(x,y,r,r,c);
        for(int d=0;d<4;d++)if(same(p,d)){
            if(dx[d])box(x+(d==LEFT?-24:0),y-r,25,r*2+1,c);
            else box(x-r,y+(d==UP?-24:0),r*2+1,25,c);
        }
    }
}
// Each root narrows from a leafy crown to spindly, forked tips.
static void carrot(int root,int *seen){
    int parent[N],q[N],r[N];
    int n=flood(root,CARROT,parent,q);
    for(int i=0;i<n;i++){
        int p=q[i],a=parent[p];
        seen[p]=1;
        r[p]=i?high(10,r[a]-(p/W==a/W?4:2)):22;
    }
    Col colors[]={0x842738,0xffbc37,0xff7022};
    for(int k=0;k<3;k++)for(int i=0;i<n;i++){
        int p=q[i],a=parent[p];
        int x=cx(p),y=cy(p),u=cx(a),v=cy(a);
        oval(x,y,r[p]-k*2,r[p]-k*2,colors[k]);
        if(!i)continue;
        for(int j=0;j<=T;j+=2){
            int w=r[p]+(r[a]-r[p])*j/T-k*2;
            if(x==u)box(x-w,y+(v-y)*j/T,2*w+1,2,colors[k]);
            else box(x+(u-x)*j/T,y-w,2,2*w+1,colors[k]);
        }
    }
    for(int i=0;i<n;i++){
        int p=q[i],x=cx(p),y=cy(p),w=r[p]/2;
        box(x-w-2,y-2,w+1,3,0xffc448);box(x+1,y+w,w,3,0xe64625);
        if(w>=6)box(x-w,y-8,4,4,0xffeb73);
    }
    int x=cx(root),y=cy(root);
    for(int j=-1;j<=1;j++){
        int u=x+j*15,v=y-35+abs(j)*7;
        line(x,y-17,u,v,8,0x197649);
        oval(u,v,6,8,0x219b4f);
        line(x,y-18,u,v-3,4,0xa9ea3c);
    }
}
static void terrain(void){
    season=seasons[save.site/4];
    for(int j=0;j<100;j++){
        Col soil=mix(season.top,season.deep,j*3);
        for(int i=0;i<80;i++){
            int h=hash2(i,j);
            int vein=(j+(int)(3*sin(i*.25+j*.04))+100)%18;
            box(i*8,84+j*4,8,4,mix(soil,vein<3?INK:0xf78545,(vein<3?28:0)+(h&15)));
            if((h&31)==7)box(i*8,84+j*4,4,3,mix(soil,INK,71));
        }
    }
    for(int i=0;i<145;i++){
        int x=hash2(i,9)%640,y=96+hash2(i,10)%384;
        Col c=mix(season.top,season.deep,(y-90)*3/4);
        box(x-3,y,9,5,mix(c,INK,68));box(x-3,y-2,6,3,mix(c,GOLD,61));
    }
    for(int i=0;i<10;i++){
        int x=i*64+hash2(i,save.site+1)%50,y=86;
        for(int j=0;j<6;j++){
            int u=x+((int)(hash2(i,j)%13)-6);
            line(x,y,u,y+8,6-j,0x743334);line(x,y,u,y+8,4-j/2,0xe5944e);
            if(j==2)line(x,y,x+12,y+7,3,0xe5944e);
            x=u;y+=8;
        }
    }
    meadow(84);
    for(int p=0;p<N;p++){
        if(tile(p)!='.'||hash2(p,save.site)%13)continue;
        int x=cx(p),y=cy(p);
        Col c=mix(season.deep,0xffb66a,75);
        if(p%2){
            for(int i=0;i<30;i++){
                double a=i*.42;
                box(x+cos(a)*i*.52,y+sin(a)*i*.52,4,4,c);
            }
        }else{
            line(x-11,y+10,x+12,y-11,3,c);
            for(int j=-1;j<=1;j++){
                box(x+j*6-7,y-j*6-4,6,4,c);box(x+j*6+2,y-j*6+1,4,6,c);
            }
        }
    }
    for(int p=0;p<N;p++)if(tile(p)=='#')stone(cx(p),cy(p));
}
static void landscape(void){
    // Soil and stones stay fixed through every dig on a board.
    static int site=-1;
    static Col soil[480][640];
    if(site!=save.site){
        terrain();site=save.site;
        for(int j=0;j<480;j++)memcpy(soil[j],pixels+j*pitch,sizeof soil[j]);
    }else for(int j=0;j<480;j++)memcpy(pixels+j*pitch,soil[j],sizeof soil[j]);
    int seen[N]={0};
    for(int p=0;p<N;p++){
        int x=cx(p),y=cy(p);
        if(tunnel(p))continue;
        if(tile(p)=='C'&&!seen[p])carrot(p,seen);
        else if(flowerAt(p)){star(x,y,6,GOLD);star(x+8,y-7,3,MILK);}
    }
    tunnels();
    int x=cx(mother),y=cy(mother);
    halo(x,y,52,GOLD,90);
    for(int i=-2;i<=2;i++)box(x+i*7-4,y+17-abs(i),9,7,0xe59138);
    char str[16];
    panel(12,10,124,42,GOLD,0x733945);label(22,24,2,MILK,"DIGS");
    snprintf(str,sizeof str,"%d",digsLeft());center(103,17,4,GOLD,str);
    panel(140,10,66,42,INK,0x38304a);
    snprintf(str,sizeof str,"%02d/%d",save.site+1,(int)COUNT);center(173,24,2,MILK,str);
    panel(486,10,44,42,INK,0x38304a);flower(508,31,hasFlower()?MILK:0x8d7a94);
    panel(538,10,90,42,INK,0x38304a);
}
