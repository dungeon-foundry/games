#define PANE 0x272339
#define FADE 0xb9adc0
static void hint(const char *kb,const char *gp){
    char line[96];
    if(pad&&gp){
        snprintf(line,sizeof line,gp,save.swapped?"RIGHT":"BOTTOM",save.swapped?"BOTTOM":"RIGHT");
        kb=line;
    }
    panel(9,431,622,41,0x87644d,INK);center(320,444,2,MILK,kb);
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
        }else{oval(x+39*k,y,9,9,0x17132a);box(x+39*k-3,y-1,7,3,0x7d6275);}
    }
}
static void compass(int px,int py){
    for(int k=0;k<3;k++)if(!(g.loot&(1<<k))){
        for(int j=1;j<H-1;j++){
            char *p=memchr(g.tile[j],relics[k],W);if(!p)continue;
            int x=px+((int)(p-g.tile[j])-g.x)*T,y=py+(j-g.y)*T;
            if(x<12||x>628||y<62||y>416){
                int u=clip(x,24,616),v=clip(y,82,401);
                if(k&&x!=u)v=clip(v+(k==1?-32:32),82,401);
                oval(u,v,14,14,INK);
                if(!k)star(u,v,9,GOLD);
                if(k==1){oval(u-5,v-5,3,5,MINT);oval(u+5,v-5,3,5,MINT);oval(u,v+3,8,6,MINT);}
                if(k==2)center(u,v-7,2,ROSE,"F");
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
        if(badge=='G')specimen(px,y,save.site);
        if(badge=='f')fossil(px,y,MILK);
        if(badge=='p')center(px,y,3,ROSE,"<3");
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
    if(paw(save.site)&&!(g.loot&PET))strcpy(str,"NEED P");
    else snprintf(str,sizeof str,"PICK %d",low(3,rank()));
    label(542,24,2,MINT,str);
    if(night(save.site)){
        panel(478,59,151,35,0xdb72a6,INK);
        for(int i=0;i<3;i++)star(505+i*45,76,10,i<g.stars?0xff95d4:0x68435e);
    }
    if(g.sun||g.bell||g.lights||g.seed||g.blast){
        int x=19;
        if(g.sun){icon(x+14,81,'s');x+=42;}
        if(g.bell){icon(x+14,81,'0'+g.bell);x+=42;}
        if(g.lights){for(int i=0;i<g.lights;i++){icon(x+14,81,'k');x+=42;}}
        if(g.seed){icon(x+14,81,'v');x+=42;}
        if(g.blast)icon(x+14,81,'b');
    }
    if(burst){
        panel(130,58,380,43,GOLD,INK);
        center(320,72,2,GOLD,rank()==4?"THE EGG STIRS!  LIFT HOME":"PICK UPGRADED!  NEW ROUTES");
    }
    if(toastTime){panel(30,382,580,39,0x896151,INK);center(320,395,2,MILK,toast);}
    if(lifting){
        hint("LIFT CALLED  /  ALL FINDS STAY WITH YOU",NULL);
        box(25,462,590*lifting/34,4,MINT);
    }else if(save.site==COUNT-1&&finished())hint("HOLD X TO LEAD THE FLOCK HOME","%s DRILL   HOLD %s TO LEAD THE FLOCK HOME");
    else if(!save.site&&!(g.loot&GEM))hint("SPACE SWING   ARROWS DIG   ESC GUIDE","%s SWING   D-PAD DIG   START PAUSE");
    else if(!save.site&&!(g.loot&PET))hint("ARROWS DIG TO BUNNY    X MAP    HOLD X HOME","DIG TO BUNNY  %s DRILL  %s MAP/HOLD HOME");
    else if(g.loot&GEM)hint("HOLD X HOME + TRAVEL    X MAP    ESC PAUSE","%s DRILL  %s MAP/HOLD HOME  START PAUSE");
    else hint("ARROWS DIG   X MAP   HOLD X HOME   ESC PAUSE","D-PAD DIG   %s DRILL   %s MAP / HOLD HOME");
}
// Follow the same prerequisite order as the authored rooms. Clues are
// optional and never choose a particular bud, lamp, chick or shortcut.
static const char *mapHint(int n){
    if(g.loot&GEM)return "GEM FOUND!  HOLD LIFT IN THE MINE TO TRAVEL";
    if(g.cargo=='u')return "BRING THE CHICK TO N";
    if(g.cargo=='r')return "CARRY THE DROP TO A BUD W";
    char sunLock=0;
    for(const char *s=sites[n].plan;*s;){
        char c=*s++;int p=point(*s++);
        char lock=*s&&*s!=' '?*s++:0;
        if(*s)s++;
        if(g.tile[placeY(p)][placeX(p)]!=c||strchr("@otmnrf",c))continue;
        if(c=='p'&&!paw(n))continue;
        // A sun stays on the map after delivery. Hint at it only for
        // a remaining lamp or an unopened ice enclosure.
        if(c=='s'){sunLock=lock;continue;}
        if(lock=='S')for(int d=0;d<4;d++)
            if(g.tile[placeY(p)+dy[d]][placeX(p)+dx[d]]!='S')lock=0;
        if(!g.sun&&(c=='i'||lock=='S')){c='s';lock=sunLock;}
        if(c>='1'&&c<='3'&&g.bell>=c-'0')continue;
        if(lock=='D'&&!g.lever)return "TRY T TO OPEN PLUS DOORS";
        if(lock=='A'&&g.lever)return "TRY T TO OPEN RING DOORS";
        if(lock=='M'&&save.bird)return "STEP ON M FOR THE PICK TO FIT X";
        if(lock=='H'&&!save.bird)return contains(&g,'m')?"STEP ON M FOR WINGS TO FIT H":"SWAP TO WINGS IN PAUSE";
        switch(c){
        case 'u':return "CARRY ONE CHICK U AT A TIME TO N";
        case 'w':return "FIND RAIN R AND WATER EACH BUD W";
        case 'i':return "STAY DRY AND LIGHT A LAMP I";
        case '1':return "RING BELL 1";
        case '2':return "RING BELL 2";
        case '3':return "RING BELL 3";
        case 'k':return "FIND BOTH FIREFLIES K";
        case 's':return "CARRY SUN S AROUND THE WATER";
        case 'v':return "DIG TO V TO GROW A SEED";
        case 'b':return "DIG TO B TO BURST THE FUSE";
        case 'z':return "GATHER THE STARS Z";
        case 'p':return "RESCUE P TO OPEN PAW DOORS";
        }
    }
    return "FOLLOW G TO THE GEM";
}
static void mapView(void){
    int n=save.site;
    center(320,10,3,GOLD,regions[branch(n)].name);
    const char *clue=hints?mapHint(n):night(n)?"FIND THREE STARS Z TO OPEN THE STAR GATE":regions[branch(n)].clue;
    center(320,41,2,MILK,clue);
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
            char s[]={c=='o'?'@':c>='a'&&c<='z'?c-32:c,0};
            center(x+6,y-1,2,a,s);
        }else{
            int open=pass(&g,c,0,rank(),save.bird);
            if(open){
                box(x,y,12,12,0x64536b);
                line(x+1,y+6,x+4,y+9,2,MINT);line(x+4,y+9,x+10,y+3,2,MINT);
            }else{
                char s[]={gateMark(c),0};
                box(x+1,y+1,10,10,INK);center(x+6,y+2,1,MILK,s);
            }
        }
    }
    int x=sx+g.x*12+6,y=sy+g.y*12+6;
    oval(x,y,8,8,INK);oval(x,y,4+tick/16%2,4+tick/16%2,MILK);
    center(320,356,2,MILK,paw(n)&&!(g.loot&PET)?"DOT YOU   G GEM   P REQUIRED   F HAT":"DOT YOU   G GEM   P PAL   F HAT   @ WARP");
    char key[100]="";
    const char *tags[]={"V SEED  ","S SUN  ","B FUSE  ","123 BELLS  ","","","T SWITCH  ","","K BUG  ","Z STAR  ",
        "R RAIN  ","W BUD  ","M SWAP  ","U CHICK  ","N NEST  ","I LAMP  "};
    for(int k=0;tools[k];k++)if(contains(&g,tools[k]))strcat(key,tags[k]);
    center(320,379,2,MINT,*key?key:"CHECK MARKS SHOW OPEN SHORTCUTS");
    center(320,403,2,GOLD,contains(&g,'t')?(g.lever?"PLUS OPEN   O SHUT   T TO SWAP":"O OPEN   PLUS SHUT   T TO SWAP"):
        contains(&g,'m')?"X PICK ONLY    H WINGS ONLY    M SWAPS":"? CUT ONE CRACK    BOX LOCKED    CHECK OPEN");
    if(hints)hint("SPACE HIDE CLUES    X BACK","%s HIDE CLUES    %s BACK");
    else hint("SPACE REVEAL CLUES    X BACK","%s REVEAL CLUES    %s BACK");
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
    hint("SPACE ATLAS    X RETURN TO DIG    ESC MENU","%s ATLAS   %s RETURN TO DIG   START MENU");
}
static void migration(void){
    heading("SUNRISE TRAIL");
    for(int b=ORCHARD;b<=DAWN;b++){
        int y=88+(b-ORCHARD)*47,ok=available(first(b));
        panel(56,y,528,43,b==region?GOLD:0x705669,b==region?0x583549:INK);
        label(76,y+11,3,ok?regions[b].light:FADE,regions[b].name);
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
    hint("ARROWS CHOOSE    SPACE VISIT    X SHELF","D-PAD CHOOSE   %s VISIT   %s SHELF");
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
    hint("SPACE SHELF    FLY AGAIN ANY TIME","%s SHELF    FLY AGAIN ANY TIME");
}
static void atlas(void){
    if(region>=ORCHARD){migration();return;}
    center(320,18,4,GOLD,"LIFT ROUTES");
    center(320,61,2,MILK,save.hatched?"DOWN FROM SKY NEST TO THE SUNRISE TRAIL":"FINISH ANY TWO BRANCHES TO OPEN THE NEXT ROW");
    for(int b=0;b<=13;b++){
        int x=b==0||b==13?219:14+206*((b-1)%3),y=b==0?92:b==13?352:144+((b-1)/3)*52;
        int ok=available(first(b));
        panel(x,y,200,45,b==region?GOLD:0x67445a,b==region?0x64404a:INK);
        center(x+100,y+9,2,ok?regions[b].light:0x96899d,regions[b].name);
        if(ok)for(int k=0;k<(b?4:1);k++){
            int a=x+(b?45:85)+k*28;
            box(a,y+31,24,5,save.room[first(b)+k].loot&GEM?GOLD:0x735561);
        }else box(x+58,y+31,84,3,0x47374f);
    }
    center(320,407,2,MINT,available(first(region))?regions[region].clue:done(0)?"COMPLETE TWO BRANCHES IN THE ROW ABOVE":"GET THE HONEY GEODE FIRST");
    hint("ARROWS CHOOSE    SPACE VISIT    X SHELF","D-PAD CHOOSE   %s VISIT   %s SHELF");
}
static void listView(void){
    heading(regions[region].name);
    center(320,91,2,MILK,regions[region].clue);
    for(int k=0;k<slots(region);k++){
        int n=siteAt(region,k),y=113+k*46;
        panel(40,y,560,43,k==choice?GOLD:0x72526a,k==choice?0x593848:INK);
        char s[48];snprintf(s,sizeof s,"%c  %s",night(n)?'*':'1'+k,available(n)?sites[n].name:night(n)?"NIGHT DIG":"LOCKED");
        label(60,y+11,3,night(n)?0xff99dd:available(n)?MILK:FADE,s);counts(476,y+22,n);
        if(paw(n)&&!(save.room[n].loot&PET))label(373,y+15,2,MINT,"NEED P");
    }
    center(320,398,2,MINT,night(siteAt(region,choice))?"OPTIONAL STARS  /  WIN A CROWN FOR YOUR PALS":
        paw(siteAt(region,choice))?"RESCUE P TO OPEN THE PAW DOORS":"A GEM OPENS THE NEXT DIG. FOSSILS GIVE HATS.");
    hint("ARROWS CHOOSE    SPACE DIG    X ROUTES","D-PAD CHOOSE   %s DIG   %s ROUTES");
}
static void draw(void){
    if(mode==FIELD)field();
    else{
        backdrop();
        if(mode==MAP)mapView();
        if(mode==FINALE)sunrise();
        if(mode==SAVE_FAIL){
            heading("SAVE FAILED");
            center(320,122,2,MILK,"YOUR LATEST FINDS ARE STILL IN THE GAME.");
            center(320,158,2,MILK,"CHECK DISK SPACE AND TRY AGAIN.");
            panel(93,220+menu*65,454,50,GOLD,0x573847);
            center(320,235,3,MINT,"RETRY SAVE AND EXIT");
            center(320,300,3,ROSE,"EXIT WITHOUT SAVING");
            hint("ARROWS CHOOSE   SPACE CONFIRM   ESC BACK","D-PAD CHOOSE   %s CONFIRM   START BACK");
        }
        if(mode==CABIN)homeView();
        if(mode==ATLAS)atlas();
        if(mode==LIST)listView();
        if(mode==PAUSE){
            heading("TAKE A BREATHER");
            const char *options[]={"RESUME","FIELD GUIDE","LIFT TO CABIN","RESTART THIS DIG",
                !save.hatched?"EGG ASLEEP":contains(&g,'m')&&prev==FIELD?"USE THE MIRROR":save.bird?"PLAY AS MINER":"PLAY AS HATCHLING",
                save.quiet?"SOUND OFF":"SOUND ON",save.swapped?"RIGHT SWINGS":"BOTTOM SWINGS","SAVE AND EXIT"};
            for(int i=0;i<8;i++){
                int y=87+i*42;
                if(i==menu)panel(108,y,424,39,GOLD,0x573847);
                center(320,y+10,3,i==menu?GOLD:MILK,options[i]);
            }
            hint("ARROWS MOVE   SPACE SELECT   ESC RETURN","D-PAD MOVE   %s SELECT   START RETURN");
        }
        if(mode==GUIDE){
            heading("FIELD GUIDE");
            const char *guide[]={"ARROWS / D-PAD  WALK AND DIG IN FOUR WAYS","ON MAP USE SWING TO REVEAL CLUES.",
               save.swapped?"SPACE / RIGHT  SWING. HOLD TO DRILL.":"SPACE / BOTTOM  SWING. HOLD TO DRILL.",
               save.swapped?"X / BOTTOM  TAP FOR MAP. HOLD TO RIDE HOME.":"X / RIGHT  TAP FOR MAP. HOLD TO RIDE HOME.",
               "ESC / START  PAUSE, RESTART OR EXIT.","GOLD SPARKS OPEN THE NEXT DIG.",
               "PAW DOOR? RESCUE P FIRST. FOSSILS GIVE HATS.","FINISH 2 OF 3 BRANCHES IN EACH ROW.",
               "CUT ONE ? SHORTCUT. THE OTHER CLOSES.","CHECK MARKS SHOW USABLE GATES AND SEAMS."};
            for(int i=0;i<10;i++)center(320,94+32*i,2,i%2?MILK:MINT,guide[i]);
            hint("SPACE BACK","%s BACK");
        }
        if(mode==RESET){
            heading("RESTART THIS DIG?");
            center(320,175,2,MILK,"REBUILD TUNNELS AND RESET SWITCHES.");
            center(320,225,2,MINT,"KEEP EVERY FIND AND PICK UPGRADE.");
            hint("SPACE RESTART     X CANCEL","%s RESTART     %s CANCEL");
        }
        if(mode==HATCH){
            heading("A CRACK OF LIGHT");
            halo(320,199,144,GOLD,126);wings(320,175+sin(tick*.1)*5);
            for(int i=0;i<24;i++)star(320+cos(i*4.1+tick*.02)*(52+i*3),188+sin(i*4.1+tick*.02)*(52+i*2),3+i%5,MILK);
            oval(320,245,35,13,GOLD);box(283,230,75,12,0xd78d43);
            center(320,305,3,GOLD,"YOU HAVE WINGS!");
            center(320,352,2,MILK,"FIND THE SKY CROWN. THE FLOCK NEEDS YOU!");
            center(320,386,2,MINT,"LEAD THEM HOME ALONG THE SUNRISE TRAIL.");
            hint("SPACE MEET THE SKY NEST","%s MEET THE SKY NEST");
        }
    }
    if(save.quiet&&mode==FIELD){panel(539,107,91,31,FADE,INK);center(584,116,2,MILK,"MUTED");}
    if(writeError&&mode!=SAVE_FAIL){panel(78,57,484,35,ROSE,INK);center(320,68,2,ROSE,"SAVE FAILED  /  CHECK WRITABLE SPACE");}
}
