#define W 39
#define H 23
#define T 44
enum {UP,RIGHT,DOWN,LEFT,PICK,LIFT,START,KEYS};
static const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
enum {GEM=1,PET=2,BONE=4};
typedef struct {
    char tile[H][W];
    uint8_t x,y,face,loot,seed,sun,blast,bell,lever,lights,stars,cargo,miner;
} Room;
typedef struct {
    Room room[COUNT];
    uint8_t site,bird,quiet,atCabin,swapped,hatched;
} Save;
static Save save;
static int contains(const Room *r,char c){return memchr(r->tile,c,sizeof r->tile)!=NULL;}
static int paw(int n){
    return strchr(sites[n].plan,'P')!=NULL;
}
static int hats(void){
    int n=0;
    for(int i=53;i<MIGRATION;i++)n+=save.room[i].loot&GEM;
    return n;
}
static int finished(void){return save.room[COUNT-1].loot&GEM;}

#define g (save.room[save.site])
static int total(int flag){
    int n=0;for(int i=0;i<COUNT;i++)if(save.room[i].loot&flag)n++;
    return n;
}
static int done(int b){return !!(save.room[b*4].loot&GEM);}
static int seals(int tier){
    int n=0;for(int i=1;i<=3;i++)n+=done(tier*3+i);return n;
}
static int rank(void){int i=0;while(i<4&&seals(i)>=2)i++;return i;}
static int available(int n){
    if(n==0)return 1;
    if(n>=MIGRATION)return save.room[n==MIGRATION?52:n-1].loot&GEM;
    if(night(n))return done(branch(n));
    if(!done(0)||branch(n)>rank()*3+3)return 0;
    return (n-1)%4==0||(save.room[n-1].loot&GEM);
}
static int point(char k){return k>='A'?10+k-'A':k-'0';}
static int placeX(int i){return 3+8*(i%5);}
static int placeY(int i){return 3+8*(i/5);}
static const char arrows[]="^>_<";
static const char *relics="Gpf";
static const char *tools="vsb123tokzrwmuni";
// Fractures form different paths between the fifteen chambers. Each web
// contains a continuous route before the optional pick seams are opened.
static void ridge(Room *r,int mode,int i,int j,int vert,int path,int n){
    int u=vert?i:j,v=vert?j:i;
    int a=(mode+n/4)%3;
    int gap=1+hash2(i+n,j+mode)%4;
    for(int k=0;k<8;k++){
        int x=vert?7+8*u:8*v+k,y=vert?8*v+k:7+8*u;
        if(!x||!y||x>=W-1||y>=H-1)continue;
        if(path&&k>=gap&&k<=gap+1)continue;
        char c='#';
        if(!path&&k>=3&&k<=4)c="ade"[(a+i+j)%3];
        if(!path&&strchr(sites[n].plan,'b')&&k>0&&k<6)c='B';
        if(!path&&mode%4==2&&k>=2&&k<=5)c='H';
        r->tile[y][x]=c;
    }
}
static void generate(int n){
    Room *r=&save.room[n];int loot=r->loot;
    *r=(Room){.face=DOWN,.loot=loot};
    int form=sites[n].form;
    const char *plan=sites[n].plan;
    for(int j=0;j<H;j++)for(int i=0;i<W;i++){
        unsigned h=hash2(i+n,j);
        char c=h%5?'.':',';
        if(n==0){
            if(j==2)c=' ';
            if(j<2||j>=12||i<8||i>30)c='#';
        }else{
            int w=i%8,m=j%8;
            if((w==1||w==5||m==1||m==5)&&h%7<3)c=' ';
            if(strchr(plan,'s')&&m==5&&w>0&&w<6&&((i/8+j/8+n)%2))c='~';
            if(w==3&&m==3&&h%2)c='#';
        }
        if(!i||!j||i==W-1||j==H-1)c='#';
        r->tile[j][i]=c;
    }
    if(!n){
        r->x=19;r->y=2;
        if(!(loot&GEM))r->tile[3][19]='G';
        if(!(loot&PET))r->tile[6][15]='p';
        if(!(loot&BONE))r->tile[9][24]='f';
        return;
    }
    // A spine and ribs, a snake, or a braided delta. Open extra gaps in
    // selected walls, then stamp authored doors and clues over the geology.
    for(int j=0;j<3;j++)for(int i=0;i<4;i++){
        int path=form%2?1:j==(form/2+i*(form/6))%3;
        if(hash2(i+n,j)%5==0)path=1;
        ridge(r,form,i,j,1,path,n);
    }
    for(int i=0;i<5;i++)for(int j=0;j<2;j++){
        int path=form%2?i==(form/2+j*(form%3+2))%5:1;
        if(hash2(i,j+n)%5==1)path=1;
        ridge(r,form,i,j,0,path,n);
    }
    // A single burst can pierce one of two distant walls. Keep the
    // permanent spine walkable even after the other crack closes.
    char *west=NULL,*east=NULL;
    for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){
        char *c=&r->tile[y][x];
        if(!strchr("adeBH",*c))continue;
        if(n>=MIGRATION){
            if(branch(n)==TIDE)*c=(x/8+y/8)%2?'A':'D';
            else *c='#';
        }
        if((x%8==3||y%8==3)){
            if(!west&&x<17)west=c;
            if(!east&&x>21)east=c;
        }
    }
    if(west&&east)*west=*east='?';
    for(const char *s=plan;*s;){
        char c=*s++;int p=point(*s++),x=placeX(p),y=placeY(p);
        char lock=*s&&*s!=' '?*s++:0;
        if(*s)s++;
        int flag=c=='G'?GEM:c=='p'?PET:c=='f'?BONE:0;
        if(c=='@'){r->x=x;r->y=y;c=' ';}
        if(c=='h')c='H';
        if(lock&&!(flag&loot)){
            for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)if(i||j)
                r->tile[y+j][x+i]=i*j?'#':lock;
        }
        r->tile[y][x]=(flag&loot)?' ':c;
    }
}
static int pass(Room *r,char c,int d,int level,int bird){
    if(strchr(arrows,c))return arrows[d]==c;
    switch(c){
    case '#':return 0;
    case 'a':return level>=1;
    case 'd':return level>=2;
    case 'e':return level>=3;
    case 'V':return r->seed;
    case 'S':return r->sun;
    case 'B':return r->blast;
    case 'C':return r->bell==3;
    case 'A':return !r->lever;
    case 'D':return r->lever;
    case 'P':return r->loot&PET;
    case 'K':return r->lights==2;
    case 'Z':return r->stars==3;
    case 'H':return bird;
    case 'M':return !bird;
    case 'W':return !contains(r,'w');
    case 'I':return !contains(r,'i');
    case 'U':return r->cargo!='u'&&!contains(r,'u');
    default:return 1;
    }
}
static const char *blocked(char c){
    switch(c){
    case '#':return "BEDROCK   /   TAP MAP TO SCOUT";
    case 'a':return "JADE SEAM   /   PICK 1";
    case 'd':return "AZURE SEAM   /   PICK 2";
    case 'e':return "ROSE SEAM   /   PICK 3";
    case 'V':return "VINES   /   FIND A GREEN SEED";
    case 'S':return "ICE   /   CARRY SUN HERE DRY";
    case 'B':return "SHALE   /   FIND THE RED FUSE";
    case 'C':return "BELLS   /   RING 1 THEN 2 THEN 3";
    case 'A':return "RING SHUT  /  STEP ON THE LEVER";
    case 'D':return "PLUS SHUT  /  STEP ON THE LEVER";
    case 'P':return "PAW LOCK   /   RESCUE A FRIEND";
    case 'K':return "NEST   /   FIND BOTH FIREFLIES";
    case 'Z':return "CONSTELLATION   /   FIND THREE STARS";
    case 'M':return "PICK DOOR  /  USE THE MIRROR AS A BIRD";
    case 'W':return "CARRY RAIN TO EACH BUD";
    case 'I':return "LIGHT EACH LAMP WITH SUN";
    case 'U':return "CARRY EACH CHICK TO A NEST";
    case 'H':return contains(&g,'m')?"MESH  /  USE A MIRROR TO GET WINGS":"MESH   /   ONLY WINGS FIT";
    default:return "DIG IN THE ARROW DIRECTION";
    }
}
static void portal(Room *r,int *x,int *y){
    for(int j=1;j<H-1;j++)for(int i=1;i<W-1;i++)
        if(r->tile[j][i]=='o'&&(*x!=i||*y!=j)){*x=i;*y=j;return;}
}
