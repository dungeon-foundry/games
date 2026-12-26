#define PANE 0x272339
#define FADE 0xb9adc0
#include "prompts.h"

static void picture(int x,int y,char c){
    if(c=='G')specimen(x,y,save.site);
    else if(c=='p')pet(x,y+3,MINT);
    else if(c=='f')fossil(x,y,0xffbc8b);
    else if(c=='#')chart(x,y);
    else if(c=='!')warning(x,y);
    else if(c=='@')house(x,y);
    else if(strchr(arrows,c))pointer(x,y,(int)(strchr(arrows,c)-arrows),GOLD);
    else if(c=='~'){
        for(int i=-1;i<=1;i++)for(int j=0;j<20;j++)
            box(x-10+j,y+6*i+(j%8<4?0:-2),2,3,0x52baff);
        line(x-11,y+10,x+11,y-10,3,ROSE);
    }else mark(x,y,c,2);
}
// Read left to right, for example rain -> bud or mirror -> wings.
static void pair(int x,int y,char c){
    char a=c,b=0;
    switch(c){
    case 'G':if(g.loot&GEM)b='@';break;
    case 'r':case 'w':case 'W':a='r';b='w';break;
    case 'u':case 'n':case 'U':a='u';b='n';break;
    case 's':case 'S':case '~':a='s';b=c=='s'&&contains(&g,'i')?'i':'~';break;
    case 'I':case 'i':a='s';b='i';break;
    case 't':b=g.lever?'D':'A';break;
    case 'A':case 'D':a='t';b=c;break;
    case 'H':case 'M':if(contains(&g,'m')){a='m';b=c;}break;
    case 'm':b=save.bird?'H':'M';break;
    case 'o':b='o';break;
    case 'C':case '1':case '2':case '3':a='1'+low(2,g.bell);break;
    case 'K':case 'k':a=b='k';break;
    case 'Z':case 'z':
        for(int i=-1;i<=1;i++)mark(x+28*i,y,'z',2);
        return;
    }
    if(!b){picture(x,y,a);return;}
    picture(x-30,y,a);pointer(x,y,RIGHT,MINT);picture(x+30,y,b);
}
static void heading(const char *s){
    center(320,26,4,GOLD,s);box(90,72,460,2,0x925452);
    star(79,72,6,GOLD);star(561,72,6,GOLD);
}
static void backdrop(void){
    for(int y=0;y<480;y+=4)box(0,y,640,4,mix(0x17172a,0x43263d,y/2));
    for(int i=1;i<=60;i++){
        int x=hash2(i,1)%640,y=hash2(i,3)%480;
        if(i%11==0)star(x,y,3,0x775258);else box(x,y,3,3,0x52394b);
    }
}
static void counts(int x,int y,int n){
    int f=save.room[n].loot;
    for(int k=0;k<3;k++){
        if(f&(1<<k)){
            if(k==0)specimen(x+39*k,y,n);
            if(k==1)pet(x+39*k,y+2,MINT);
            if(k==2)fossil(x+39*k,y,0xffbc8b);
        }else{
            int u=x+39*k;
            oval(u,y,15,15,0x665772);oval(u,y,13,13,INK);
            stamp(u,y,relics[k],2,1);
        }
    }
}
static void compass(int px,int py){
    for(int k=0;k<3;k++)if(!(g.loot&(1<<k))){
        for(int j=1;j<H-1;j++){
            char *p=memchr(g.tile[j],relics[k],W);if(!p)continue;
            int x=px+((int)(p-g.tile[j])-g.x)*T,y=py+(j-g.y)*T;
            if(x<16||x>624||y<68||y>412){
                int u=clip(x,24,616),v=clip(y,82,401);
                if(k&&x!=u)v=clip(v+(k==1?-32:32),82,401);
                oval(u,v,16,16,INK);mark(u,v,relics[k],2);
            }else if(!save.site&&(g.loot&((1<<k)-1))==((1<<k)-1)){
                int u=x-33+(tick/16%2)*3;
                oval(u,y,11,11,INK);pointer(u,y,RIGHT,GOLD);
            }
        }
    }
}
static void field(void){
    int px=320,py=save.site?235:198;
    int X=px-g.x*T-22-walkX,Y=py-g.y*T-22-walkY;
    terrain(X,Y);
    if(!save.bird&&g.tile[g.y][g.x]==' '&&g.tile[g.y+1][g.x]==' '){
        line(px-7,py,px-7,py-45,3,0x533548);line(px-7,py,px-7,py-45,1,GOLD);
        box(px-12,py-45,11,4,MILK);
    }
    if(g.loot&PET)pal(px-look*39,py+4+sin(tick*.12)*3,regions[branch(save.site)].light);
    if(save.bird)wings(px,py+3*sin(tick*.15));else miner(px,py);
    if(swing)for(int i=0;i<9;i++){
        int t=12-swing;box(X+fx*T+22+(i-4)*t,Y+fy*T+22-((i*3+crumb)%7)*t+t*t/3,5,5,i%2?GOLD:ROSE);
    }
    if(pop){
        int y=py-55+(pop>55?pop-55:0);
        picture(px,y,badge);
        for(int i=0;i<9;i++)star(px+45*cos(i*.7+pop*.03),y+23*sin(i*.7+pop*.03),3,GOLD);
    }
    if(g.cargo)icon(px+look*42,py-24,g.cargo);
    if(hints||!save.site)compass(px,py);
    char str[90];
    panel(9,9,287,43,INK,PANE);
    if(night(save.site))snprintf(str,sizeof str,"* %s",regions[branch(save.site)].name);
    else if(save.site)snprintf(str,sizeof str,"%s %d",regions[branch(save.site)].name,save.site-first(branch(save.site))+1);
    else strcpy(str,"POCKET DIGGER");
    label(22,20,3,GOLD,str);
    panel(304,9,327,43,INK,PANE);
    snprintf(str,sizeof str,"%02d M",save.site?(branch(save.site)-1)*30+30+g.y:g.y-2);
    label(317,24,2,MILK,str);counts(422,31,save.site);
    if(paw(save.site)&&!(g.loot&PET)){
        mark(555,31,'p',2);pointer(581,31,RIGHT,MINT);padlock(607,31);
    }else{
        mark(552,31,save.bird?'H':'M',2);
        for(int i=0;i<3;i++)box(577+i*15,27,10,9,i<rank()?MINT:0x665772);
    }
    if(night(save.site)){
        panel(478,59,151,35,0xdb72a6,INK);
        for(int i=0;i<3;i++){
            if(i<g.stars)mark(505+i*45,76,'z',2);
            else oval(505+i*45,76,7,7,0x68435e);
        }
    }
    int x=33;
    if(g.sun){icon(x,81,'s');x+=42;}
    if(g.bell){icon(x,81,'0'+g.bell);x+=42;}
    for(int i=0;i<g.lights;i++){icon(x,81,'k');x+=42;}
    if(g.seed){icon(x,81,'v');x+=42;}
    if(g.blast){icon(x,81,'b');x+=42;}
    if(contains(&g,'t')){icon(x,81,'t');icon(x+42,81,g.lever?'D':'A');}
    if(burst){
        panel(130,58,380,43,GOLD,INK);
        mark(158,79,rank()==4?'H':'M',2);pointer(181,79,UP,MINT);
        center(348,72,2,GOLD,rank()==4?"THE EGG STIRS!  LIFT HOME":"PICK UPGRADED!  NEW ROUTES");
    }
    if(toastTime){
        int width=low(608,120+12*(int)strlen(toast));
        panel(320-width/2,382,width,39,0x896151,INK);
        pair(375-width/2,401,toastTile?toastTile:night(save.site)?'z':regions[region].icon);
        center(373,395,2,MILK,toast);
    }
    fieldStrip();
}
// Follow the same prerequisite order as the authored rooms. Clues are
// optional and never choose a particular bud, lamp, chick or shortcut.
typedef struct {char tile;const char *text;} Clue;
static Clue gateHint(char lock){
    if(lock=='D'&&!g.lever)return (Clue){'t',"FLIP THE LEVER TO OPEN PLUS DOORS"};
    if(lock=='A'&&g.lever)return (Clue){'t',"FLIP THE LEVER TO OPEN RING DOORS"};
    if(lock=='M'&&save.bird)return (Clue){'m',"USE A MIRROR FOR THE PICK DOORS"};
    if(lock=='H'&&!save.bird)return contains(&g,'m')?
        (Clue){'m',"USE A MIRROR FOR WINGS"}:(Clue){'H',"SWAP TO WINGS IN PAUSE"};
    return (Clue){0};
}
static int targetOpen(int x,int y){
    for(int d=0;d<4;d++)
        if(pass(&g,g.tile[y-dy[d]][x-dx[d]],d,rank(),save.bird))return 1;
    return 0;
}
static Clue mapHint(int n){
    if(g.loot&GEM)return (Clue){'@',"GEM FOUND!  GO BACK THEN HOLD TO RIDE HOME"};
    if(g.cargo=='u')return (Clue){'n',"BRING THE CHICK TO A NEST"};
    char sunLock=0,rainLock=0;
    Clue budGate={0};
    for(const char *s=sites[n].plan;*s;){
        char c=*s++;int p=point(*s++);
        char lock=*s&&*s!=' '?*s++:0;
        if(*s)s++;
        if(g.tile[placeY(p)][placeX(p)]!=c||strchr("@otmnf",c))continue;
        if(c=='p'&&!paw(n))continue;
        // Prefer a bud we can water now. Switch only if all remaining buds need it.
        if(g.cargo=='r'){
            if(c!='w')continue;
            if(targetOpen(placeX(p),placeY(p)))return (Clue){'w',"CARRY THE DROP TO A BUD"};
            budGate=gateHint(lock);
            continue;
        }
        // Sources stay on the map. Check their gates only while a delivery is needed.
        if(c=='r'){rainLock=lock;continue;}
        if(c=='s'){sunLock=lock;continue;}
        if(c=='w'){c='r';lock=rainLock;}
        if(lock=='S')for(int d=0;d<4;d++)
            if(g.tile[placeY(p)+dy[d]][placeX(p)+dx[d]]!='S')lock=0;
        if(!g.sun&&(c=='i'||lock=='S')){c='s';lock=sunLock;}
        if(c>='1'&&c<='3'&&g.bell>=c-'0')continue;
        Clue gate=gateHint(lock);
        if(gate.tile)return gate;
        switch(c){
        case 'u':return (Clue){c,"CARRY ONE CHICK AT A TIME TO A NEST"};
        case 'r':return (Clue){c,"FIND RAIN AND WATER EACH BUD"};
        case 'i':return (Clue){c,"STAY DRY AND LIGHT A LAMP"};
        case '1':return (Clue){c,"RING BELL 1"};
        case '2':return (Clue){c,"RING BELL 2"};
        case '3':return (Clue){c,"RING BELL 3"};
        case 'k':return (Clue){c,"FIND BOTH FIREFLIES"};
        case 's':return (Clue){c,"CARRY SUN AROUND THE WATER"};
        case 'v':return (Clue){c,"DIG TO THE SEED TO GROW VINES"};
        case 'b':return (Clue){c,"DIG TO THE FUSE TO BURST SHALE"};
        case 'z':return (Clue){c,"GATHER THE STARS"};
        case 'p':return (Clue){c,"RESCUE A PAL TO OPEN PAW DOORS"};
        }
    }
    return budGate.tile?budGate:(Clue){'G',"FOLLOW THE SPARK TO THE GEM"};
}
static void mapView(void){
    int n=save.site;
    center(320,10,3,GOLD,regions[branch(n)].name);
    Clue clue=(hints||(g.loot&GEM))?mapHint(n):night(n)?(Clue){'z',"FIND THREE STARS TO OPEN THE STAR GATE"}:
        (Clue){regions[branch(n)].icon,regions[branch(n)].clue};
    center(320,41,2,MILK,clue.text);
    int sx=86,sy=67;
    panel(sx-6,sy-6,W*12+12,H*12+12,0x785350,0x141627);
    for(int j=0;j<H;j++)for(int i=0;i<W;i++){
        int x=sx+i*12,y=sy+j*12;char c=g.tile[j][i];
        Col a=c=='#'?0x161427:strchr(" :l",c)?0x64536b:c=='.'||c==','?0x443650:symbol(c);
        if(!n&&j<2)a=0x638d95;
        box(x,y,12,12,a);
        if(strchr("., :l#",c))continue;
        if(c=='~'){line(x,y+6,x+5,y+3,2,INK);line(x+5,y+3,x+11,y+7,2,INK);continue;}
        if(c=='y'){star(x+6,y+6,4,INK);continue;}
        if(strchr(arrows,c)){
            int d=(int)(strchr(arrows,c)-arrows);
            for(int z=-1;z<=1;z+=2)line(x+6+4*dx[d],y+6+4*dy[d],x+6-2*dx[d]+z*4*dy[d],y+6-2*dy[d]+z*4*dx[d],2,INK);
        }else if(strchr(relics,c)||strchr(tools,c)||c=='?'){
            box(x,y,12,12,INK);
            if(buried(i,j)){star(x+6,y+6,3,MILK);continue;}
            mark(x+5,y+5,c,1);
        }else if(pass(&g,c,0,rank(),save.bird)){
            box(x,y,12,12,0x64536b);
            line(x+1,y+6,x+4,y+9,2,MINT);line(x+4,y+9,x+10,y+3,2,MINT);
        }else{
            box(x,y,12,12,INK);box(x+3,y+1,6,6,a);box(x+4,y+2,4,4,INK);
            box(x+1,y+5,10,6,a);box(x+5,y+7,2,3,INK);
        }
    }
    if(hints&&clue.tile!='H')for(int j=1;j<H-1;j++)for(int i=1;i<W-1;i++){
        if(g.tile[j][i]!=clue.tile||!targetOpen(i,j))continue;
        int x=sx+i*12+6,y=sy+j*12-13-tick/18%2*3;
        oval(x,y,9,9,INK);pointer(x,y,DOWN,GOLD);
    }
    int x=sx+g.x*12+6,y=sy+g.y*12+6;
    oval(x,y,8,8,INK);oval(x,y,4+tick/16%2,4+tick/16%2,MILK);
    if(clue.tile=='@'){
        keycap(160,367,LIFT);backArrow(210,367);label(234,360,2,MILK,"BACK");
        pointer(310,367,RIGHT,GOLD);
        keycap(350,367,LIFT);
        for(int i=0;i<3;i++)box(384+i*10,365,6,4,GOLD);
        house(434,367);label(456,360,2,MILK,"HOLD");
    }else if(hints){
        if(clue.tile=='H')keycap(281,367,START);
        else pointer(299,367,DOWN,GOLD);
        picture(338,367,clue.tile);
    }else pair(320,367,clue.tile);
    const char *names[]={"YOU","GEM","PAL","HAT","LOCK","OPEN"};
    for(int i=0;i<6;i++){
        int u=46+99*i;
        if(!i){oval(u,405,9,9,INK);oval(u,405,5,5,MILK);}
        else if(i<4)mark(u,405,relics[i-1],2);
        else if(i==4)padlock(u,405);
        else tickMark(u,405);
        label(u+20,398,2,MILK,names[i]);
    }
    strip();prompt(106,PICK,eye,hints?"HIDE CLUES":"SHOW CLUES");prompt(412,LIFT,backArrow,"BACK");
}
static void homeView(void){
    int b=branch(save.site),m=rank();
    char s[80];
    heading("CABIN SHELF");
    snprintf(s,sizeof s,"%d/%d GEMS   %d PALS   %d PRINTS",total(GEM),COUNT,total(PET),total(BONE));
    center(320,87,2,MILK,s);
    for(int j=0;j<4;j++){
        int y=139+j*45;
        for(int i=0;i<12;i++){
            int n=1+i+j*12,x=61+i*47;
            if(save.room[n].loot&GEM)specimen(x,y,n);else oval(x,y+8,10,4,0x171329);
            if(n==save.site)box(x-12,y+13,24,3,MINT);
        }
        box(32,y+16,576,8,0x86513e);box(32,y+16,576,3,0xdf9460);
    }
    for(int i=0;i<5;i++){
        int n=i?48+i:0,x=63+47*i;
        if(save.room[n].loot&GEM)specimen(x,323,n);else oval(x,331,10,4,0x171329);
    }
    box(32,339,250,6,0xca8255);
    for(int i=0;i<12;i++){
        int x=308+i*19;
        star(x,330+sin(i+tick*.1)*5,6,save.room[53+i].loot&GEM?0xff91db:0x67455c);
    }
    for(int i=0;i<low(4,total(PET));i++)pal(335+i*47,307+2*sin(i+tick*.1),regions[i+1].light);
    if(m==4)wings(567,316+sin(tick*.12)*4);
    else{
        halo(566,320,38,GOLD,40+m*22);
        oval(566,320,16,21,0xc96a32);oval(566,317,14,19,GOLD);
        for(int i=0;i<m;i++)star(560+i*6,315+i%2*9,4,MILK);
    }
    if(total(GEM)==COUNT&&total(PET)==COUNT&&total(BONE)==COUNT)strcpy(s,"MASTER DIGGER   /   EVERY TRAIL COMPLETE");
    else if(finished())strcpy(s,"DAWN RESTORED!  REVISIT SUNRISE TO CELEBRATE");
    else if(available(MIGRATION)){
        int n=MIGRATION;while(save.room[n].loot&GEM)n++;
        snprintf(s,sizeof s,"SUNRISE TRAIL  %d/36  /  NEXT %s",n-MIGRATION,regions[branch(n)].name);
    }else if(m==4)strcpy(s,"FLY TO SKY NEST FOR THE SKY CROWN");
    else if(!done(0))strcpy(s,"RETURN TO HONEY HILL FOR THE FIRST GEM");
    else snprintf(s,sizeof s,"TIER %d   /   %d OF 2 BRANCHES   /   %s",m+1,seals(m),m<3?"PICK UPGRADE":"HATCH EGG");
    center(320,362,2,GOLD,s);
    const char *events[]={"THE SKY CROWN CALLS THE FLOCK TO THE EAST","BLOSSOMS FEED THE BIRDS. CROSS THE TIDE!",
        "THE TIDE PARTS. FIND A WAY THROUGH THE MOON","MOONLIGHT SHOWS THE WAY TO THE LOST CHICKS",
        "FAMILIES TOGETHER! LIGHT THEIR WAY HOME","BEACONS ALIGHT! ONE RIDGE UNTIL HOME"};
    int next=destination();
    if(next!=b)strcpy(s,events[next-ORCHARD]);
    else snprintf(s,sizeof s,"LAST DIG   %s   /   %s",regions[b].name,g.loot&GEM?sites[save.site].name:"IN PROGRESS");
    center(320,396,2,MINT,s);
    strip();prompt(57,PICK,chart,"ATLAS");prompt(262,LIFT,backArrow,"DIG");prompt(455,START,pauseIcon,"MENU");
}
static void migration(void){
    heading("SUNRISE TRAIL");
    for(int b=ORCHARD;b<=DAWN;b++){
        int y=88+(b-ORCHARD)*47,ok=available(first(b));
        panel(56,y,528,43,b==region?GOLD:0x705669,b==region?0x583549:INK);
        if(b==region)pointer(36,y+22,RIGHT,GOLD);
        if(ok)mark(82,y+21,regions[b].icon,2);else padlock(82,y+21);
        label(109,y+11,3,ok?regions[b].light:FADE,regions[b].name);
        for(int i=0;i<6;i++){
            int n=first(b)+i,x=356+i*38;
            if(save.room[n].loot&GEM)specimen(x,y+21,n);
            else if(available(n))star(x,y+21,7,GOLD);
            else oval(x,y+21,5,5,0x594358);
        }
    }
    center(320,381,2,MILK,available(first(region))?regions[region].clue:
        region==ORCHARD?"WIN THE SKY CROWN IN SKY NEST":"FINISH THE SIX DIGS ABOVE FIRST");
    center(320,407,2,MINT,"UP FROM RAIN ORCHARD RETURNS TO SKY NEST");
    chooseStrip(0);
}
static void sunrise(void){
    int dawn=low(200,ending+40);
    for(int y=0;y<360;y+=3)box(0,y,640,3,mix(0x282044,mix(0x5886bc,0xffb779,y*3/4),dawn));
    int sy=306-dawn*3/4;
    halo(320,sy,145,GOLD,150);oval(320,sy,56,56,GOLD);oval(320,sy,47,47,MILK);
    for(int i=0;i<30;i++){
        int h=hash2(i,1)%75+23;
        for(int j=0;j<h;j+=3)box(i*24-j/2,320-h+j,j+2,4,0x4b5164);
    }
    box(0,320,640,40,0x376759);box(0,320,640,5,MINT);
    for(int i=0;i<8;i++){
        int x=52+76*i,y=304-abs((tick+i*23)%40-20)/2;
        pal(x,y,regions[i+1].light);
        int a=(tick*2+i*91)%740-50,b=155+30*sin(i+tick*.04),v=6*sin(tick*.15+i);
        line(a-9,b+v,a,b,3,INK);line(a,b,a+9,b+v,3,INK);
    }
    wings(320,sy+3*sin(tick*.12));
    for(int i=0;i<6;i++)star(200+i*48,91+sin(i+tick*.1)*5,8,GOLD);
    panel(83,18,474,55,GOLD,INK);center(320,32,4,MILK,"SUNRISE AT HOME");
    center(320,369,3,GOLD,"YOU LED THE FLOCK HOME!");
    char s[80];snprintf(s,sizeof s,"%d FRIENDS   %d PRINTS   %d CONSTELLATIONS",total(PET),total(BONE),hats());
    center(320,404,2,MINT,s);
    strip();prompt(206,PICK,house,"SHELF");
}
static void atlas(void){
    if(region>=ORCHARD){migration();return;}
    center(320,18,4,GOLD,"LIFT ROUTES");
    if(save.hatched){
        pointer(65,68,DOWN,GOLD);center(335,61,2,MILK,"DOWN FROM SKY NEST TO THE SUNRISE TRAIL");
    }else{
        tickMark(84,67);tickMark(107,67);pointer(136,67,DOWN,GOLD);
        center(369,61,2,MILK,"FINISH TWO BRANCHES TO OPEN A ROW");
    }
    for(int b=0;b<=13;b++){
        int x=b==0||b==13?219:14+206*((b-1)%3),y=b==0?92:b==13?352:144+((b-1)/3)*52;
        int ok=available(first(b));
        panel(x,y,200,45,b==region?GOLD:0x67445a,b==region?0x64404a:INK);
        if(ok)picture(x+23,y+22,regions[b].icon);else padlock(x+23,y+22);
        center(x+116,y+9,2,ok?regions[b].light:0x96899d,regions[b].name);
        if(ok)for(int k=0;k<(b?4:1);k++){
            int a=x+(b?45:85)+k*28;
            box(a,y+31,24,5,save.room[first(b)+k].loot&GEM?GOLD:0x735561);
        }else box(x+58,y+31,84,3,0x47374f);
        if(b==region)pointer(x+179,y+32,LEFT,GOLD);
    }
    center(320,407,2,MINT,available(first(region))?regions[region].clue:done(0)?"COMPLETE TWO BRANCHES IN THE ROW ABOVE":"GET THE HONEY GEODE FIRST");
    chooseStrip(0);
}
static void listView(void){
    heading(regions[region].name);
    center(320,91,2,MILK,regions[region].clue);
    for(int k=0;k<slots(region);k++){
        int n=siteAt(region,k),y=113+k*46;
        panel(40,y,560,43,k==choice?GOLD:0x72526a,k==choice?0x593848:INK);
        char s[48];snprintf(s,sizeof s,"%c  %s",night(n)?'*':'1'+k,available(n)?sites[n].name:night(n)?"NIGHT DIG":"LOCKED");
        if(k==choice)pointer(23,y+21,RIGHT,GOLD);
        if(!available(n))padlock(66,y+21);
        else if(night(n))mark(66,y+21,'z',2);
        else specimen(66,y+21,n);
        label(91,y+11,3,night(n)?0xff99dd:available(n)?MILK:FADE,s);counts(476,y+22,n);
        if(paw(n)&&!(save.room[n].loot&PET)){mark(403,y+21,'p',2);padlock(430,y+21);}
    }
    center(320,398,2,MINT,night(siteAt(region,choice))?"OPTIONAL STARS  /  WIN A CROWN FOR YOUR PALS":
        paw(siteAt(region,choice))?"RESCUE A PAL TO OPEN THE PAW DOORS":"A GEM OPENS THE NEXT DIG. FOSSILS GIVE HATS.");
    chooseStrip(1);
}
static void draw(void){
    if(mode==FIELD)field();
    else{
        backdrop();
        if(mode==MAP)mapView();
        if(mode==FINALE)sunrise();
        if(mode==SAVE_FAIL){
            heading("SAVE FAILED");
            warning(284,97);disk(320,97,1);warning(356,97);
            center(320,122,2,MILK,"YOUR LATEST FINDS ARE STILL IN THE GAME.");
            center(320,158,2,MILK,"CHECK DISK SPACE AND TRY AGAIN.");
            panel(93,220+menu*65,454,50,GOLD,0x573847);
            pointer(72,245+menu*65,RIGHT,GOLD);
            for(int i=0;i<2;i++){disk(121,245+65*i,i);door(153,245+65*i);}
            center(358,235,3,MINT,"RETRY SAVE AND EXIT");
            center(358,300,3,ROSE,"EXIT WITHOUT SAVING");
            menuStrip();
        }
        if(mode==CABIN)homeView();
        if(mode==ATLAS)atlas();
        if(mode==LIST)listView();
        if(mode==PAUSE){
            heading("TAKE A BREATHER");
            const char *options[]={"RESUME","FIELD GUIDE","LIFT TO CABIN","RESTART THIS DIG",
                !save.hatched?"EGG ASLEEP":contains(&g,'m')&&prev==FIELD?"USE THE MIRROR":save.bird?"PLAY AS MINER":"PLAY AS HATCHLING",
                save.quiet?"SOUND OFF":"SOUND ON",
#ifdef __EMSCRIPTEN__
                "SWAP PAD BUTTONS",
#else
                "SWAP A AND B",
#endif
                "SAVE AND EXIT"};
            for(int i=0;i<8;i++){
                int y=87+i*42;
                if(i==menu){panel(86,y,468,39,GOLD,0x573847);pointer(109,y+19,RIGHT,GOLD);}
                menuIcon(147,y+19,i);label(206,y+10,3,i==menu?GOLD:MILK,options[i]);
                if(i==6)mark(185,y+19,'M',2);
            }
            menuStrip();
        }
        if(mode==GUIDE){
            heading("FIELD GUIDE");
            const char *guide[]={"WALK AND DIG IN FOUR WAYS","SWING. HOLD TO DRILL.","TAP FOR MAP","HOLD TO RIDE HOME",
                "ON THE MAP TOGGLE CLUES","PAUSE, RESTART OR EXIT","GEMS OPEN THE NEXT DIG","RESCUE A PAL FOR PAW DOORS"};
            const int keys[]={0,PICK,LIFT,LIFT,PICK,START};
            for(int i=0;i<8;i++){
                int y=103+i*41;
                if(!i)crosspad(94,y);
                else if(i<6)keycap(94,y,keys[i]);
                else picture(94,y,i==6?'G':'p');
                if(i==3)for(int j=0;j<3;j++)box(128+j*10,y,6,4,GOLD);
                else pointer(141,y,RIGHT,GOLD);
                if(i<2)mark(183,y,'M',2);
                if(i==2)chart(183,y);
                if(i==3)house(183,y);
                if(i==4)eye(183,y);
                if(i==5)pauseIcon(183,y);
                if(i==6)tickMark(183,y);
                if(i==7){padlock(183,y);tickMark(198,y+4);}
                label(228,y-7,2,i%2?MILK:MINT,guide[i]);
            }
            strip();prompt(225,LIFT,backArrow,"BACK");
        }
        if(mode==RESET){
            heading("RESTART THIS DIG?");
            retryIcon(295,125);warning(345,125);
            center(320,175,2,MILK,"REBUILD TUNNELS AND RESET SWITCHES.");
            center(320,225,2,MINT,"KEEP EVERY FIND AND PICK UPGRADE.");
            counts(281,277,save.site);
            strip();prompt(113,PICK,retryIcon,"RESTART");prompt(413,LIFT,backArrow,"CANCEL");
        }
        if(mode==HATCH){
            heading("A CRACK OF LIGHT");
            halo(320,199,144,GOLD,126);wings(320,175+sin(tick*.1)*5);
            for(int i=0;i<24;i++)star(320+cos(i*4.1+tick*.02)*(52+i*3),188+sin(i*4.1+tick*.02)*(52+i*2),3+i%5,MILK);
            oval(320,245,35,13,GOLD);box(283,230,75,12,0xd78d43);
            center(320,305,3,GOLD,"YOU HAVE WINGS!");
            center(320,352,2,MILK,"FIND THE SKY CROWN. THE FLOCK NEEDS YOU!");
            center(320,386,2,MINT,"LEAD THEM HOME ALONG THE SUNRISE TRAIL.");
            strip();prompt(202,PICK,house,"SKY NEST");
        }
    }
    if(save.quiet&&mode==FIELD){panel(593,107,37,31,FADE,INK);speaker(611,122);}
    if(writeError&&mode!=SAVE_FAIL){
        panel(58,57,524,35,ROSE,INK);warning(83,74);disk(116,74,1);
        center(353,68,2,ROSE,"SAVE FAILED  /  CHECK WRITABLE SPACE");
    }
}
