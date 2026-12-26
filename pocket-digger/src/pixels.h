// Opaque pixels on a 640 x 480 SDL software surface. RGB swatches throughout.
typedef unsigned int Col;
static SDL_Surface *screen;
static Col *pixels;
static int pitch;
static int low(int a,int b){return a<b?a:b;}
static int high(int a,int b){return a>b?a:b;}
static int clip(int n,int a,int b){return low(b,high(a,n));}
static unsigned hash2(int x,int y){
    unsigned z=x*198491317u+y*6542989u+89213u;
    z=(z^(z>>16))*0x7feb352du; z=(z^(z>>15))*0x846ca68bu;
    return z^(z>>16);
}
static Col mix(Col a,Col b,int t){
    unsigned n=clip(t,0,256);
    return ((((a&0xff00ff)*(256-n)+(b&0xff00ff)*n)>>8)&0xff00ff) |
        ((((a&0xff00)*(256-n)+(b&0xff00)*n)>>8)&0xff00);
}
static void box(int x,int y,int w,int h,Col c){
    int a=high(x,0),b=low(x+w,640),l=low(y+h,480);
    if(a>=b)return;
    for(int j=high(y,0);j<l;j++){
        Col *p=pixels+j*pitch;
        for(int i=a;i<b;i++)p[i]=0xff000000|c;
    }
}
static void oval(int x,int y,int w,int h,Col c){
    for(int j=-h;j<=h;j++){
        int dx=(int)(w*sqrt(1.0-(double)(j*j)/(h*h)));
        box(x-dx,y+j,2*dx+1,1,c);
    }
}
static void halo(int x,int y,int r,Col c,int alpha){
    for(int j=high(0,y-r);j<low(480,y+r);j+=2)
    for(int i=high(0,x-r);i<low(640,x+r);i+=2){
        int d=(i-x)*(i-x)+(j-y)*(j-y);
        if(d<r*r){
            int k=alpha*(r*r-d)/(r*r);
            box(i,j,2,2,mix(pixels[j*pitch+i],c,k*k/alpha));
        }
    }
}
static void line(int x,int y,int X,int Y,int w,Col c){
    int n=high(abs(X-x),abs(Y-y)); if(!n)n=1;
    for(int i=0;i<=n;i++)box(x+(X-x)*i/n-w/2,y+(Y-y)*i/n-w/2,w,w,c);
}
#define INK 0x19192e
#define MILK 0xfff1cc
#define GOLD 0xffcf59
#define MINT 0x79f0c4
#define ROSE 0xff886b
static void panel(int x,int y,int w,int h,Col a,Col b){
    box(x+4,y,w-8,h,a); box(x,y+4,w,h-8,a);
    box(x+5,y+2,w-10,h-4,b); box(x+2,y+5,w-4,h-10,b);
}
static const char abc[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.!?/-+:<>[]=*'%,@";
static const unsigned char glyph[][7]={
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{15,16,16,16,16,16,15},
 {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
 {15,16,16,19,17,17,15},{17,17,17,31,17,17,17},{31,4,4,4,4,4,31},
 {7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
 {17,27,21,21,17,17,17},{17,25,25,21,19,19,17},{14,17,17,17,17,17,14},
 {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
 {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
 {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
 {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
 {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,30,1,1,17,14},
 {6,8,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
 {14,17,17,15,1,2,12},{0,0,0,0,0,6,6},{4,4,4,4,4,0,4},{14,17,1,2,4,0,4},
 {1,1,2,4,8,16,16},{0,0,0,31},{0,4,4,31,4,4},{0,6,6,0,6,6},
 {1,2,4,8,4,2,1},{16,8,4,2,4,8,16},{14,8,8,8,8,8,14},{14,2,2,2,2,2,14},
 {0,0,31,0,31},{0,21,14,31,14,21},{4,4,8},{17,2,4,8,17},{0,0,0,0,6,6,4},{14,17,23,21,23,16,14}
};
static void label(int x,int y,int s,Col c,const char *str){
    for(;*str;str++,x+=s*6){
        const char *q=strchr(abc,*str); if(!q)continue;
        for(int j=0;j<7;j++)for(int i=0;i<5;i++)
            if(glyph[q-abc][j]&(16>>i))box(x+i*s,y+j*s,s,s,c);
    }
}
static void center(int x,int y,int s,Col c,const char *str){label(x-(int)strlen(str)*s*3+s/2,y,s,c,str);}
static void star(int x,int y,int n,Col c){
    box(x-1,y-n,3,n*2+1,c);box(x-n,y-1,n*2+1,3,c);box(x-2,y-2,5,5,c);
}
