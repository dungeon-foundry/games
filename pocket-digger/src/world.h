enum {W=13,H=8,N=W*H,T=48,COUNT=SDL_arraysize(caves),KITS=4};
enum {UP,RIGHT,DOWN,LEFT,PICK,BACK,START,KEYS};
static const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
typedef struct {
    uint8_t site,pos,quiet,swapped,picnic,home,flowers[COUNT],dug[N];
} Save;
static Save save;
static int mother,babies[KITS],count;
static int neighbor(int p,int d){
    int x=p%W+dx[d],y=p/W+dy[d];
    return x<0||x>=W||y<0||y>=H?-1:y*W+x;
}
static char tile(int p){return caves[save.site][p];}
// A flower dug on this try stays only after every bunny gets home.
static int hasFlower(void){
    for(int p=0;p<N;p++)if(tile(p)=='*'&&save.dug[p])return 1;
    return save.flowers[save.site];
}
static int flowerAt(int p){return tile(p)=='*'&&!hasFlower();}
static int tunnel(int p){return save.dug[p]||strchr("HM-b",tile(p));}
static void locate(void){
    count=0;
    for(int p=0;p<N;p++){
        if(tile(p)=='H')mother=p;
        if(tile(p)=='b')babies[count++]=p;
    }
}
static void fresh(int site){
    save.site=site;save.home=save.picnic=0;
    memset(save.dug,0,sizeof save.dug);
    locate();
    save.pos=strchr(caves[site],'M')-caves[site];
}
// Breadth-first parents point back to the root.
enum {OPEN,CARROT};
static int flood(int root,int kind,int *parent,int *queue){
    for(int i=0;i<N;i++)parent[i]=-1;
    parent[root]=root;queue[0]=root;
    int n=1;
    for(int i=0;i<n;i++)for(int d=0;d<4;d++){
        int p=neighbor(queue[i],d);
        if(p<0||parent[p]!=-1)continue;
        if(kind==OPEN?!tunnel(p):tile(p)!='C')continue;
        parent[p]=queue[i];queue[n++]=p;
    }
    return n;
}
// Count from the saved tunnels. A connected carrot opens in one dig.
static int digsLeft(void){
    int n=digs[save.site],seen[N]={0},parent[N],queue[N];
    for(int p=0;p<N;p++){
        if(!save.dug[p]||seen[p])continue;
        n--;
        if(tile(p)=='C')for(int i=flood(p,CARROT,parent,queue);i--;)seen[queue[i]]=1;
    }
    return high(n,0);
}
