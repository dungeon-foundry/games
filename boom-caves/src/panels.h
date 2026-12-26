    void frame(int x,int y,int w,int h){
        box(x+3,y+4,w,h,0x0c0921);
        box(x,y,w,h,ink);box(x+1,y+1,w-2,h-2,0x7d7292);
        box(x+2,y+2,w-4,h-4,0x221b40);
        for(int i:{x+3,x+w-5})for(int j:{y+3,y+h-5})box(i,j,2,2,gold);
    }
    #include "signs.h"

    void atlas(const Game& g){
        frame(16,26,288,184);
        center(35,"CAVE ATLAS",gold,2,true);
        int i=g.cursor;
        center(56,to_string(i/12+1)+" / "+worldNames[i/12],mint,1,true);
        int first=clamp(i/12-2,0,countRooms/12-6)*12;
        for(int j=first;j<first+72;j++){
            int x=39+j%12*22,y=73+(j-first)/12*14,v=g.record[j];
            bool selected=j==i;
            box(x-10,y-6,21,13,selected?gold:ink);
            if(j>g.unlocked){lock(x,y);continue;}
            C c=selected?ink:v>0?mint:paper;
            if(selected)for(int k=0;k<4;k++)box(x-9+k,y-3+k,1,7-2*k,ink);
            else if(v>0&&v<=par[j])star(x-6,y,3,gold);
            else if(v)box(x-8,y-2,4,5,mint);
            else box(x-7,y,3,1,0x9286b0);
            text(x+(j%12>=9?-1:2),y-3,to_string(j%12+1),c);
        }
        center(156,roomID(i)+" "+rooms[i].name,paper,1,true);
        string best=g.record[i]>0?to_string(g.record[i]):"-";
        center(169,"BEST "+best+"   PAR "+to_string(par[i])+"   GOLD "+to_string(g.goldCount())+"/"+to_string(countRooms),gold);
        arrow(39,192,-1,0);arrow(53,192,1,0);
        choice(87,192,g,Go,Play,"OPEN");choice(200,192,g,Undo,Back,"BACK");
    }
    void guide(const Game& g){
        frame(8,21,304,190);
        center(29,"FIELD NOTES",gold,2,true);
        center(48,rooms[g.room].tip,mint);
        const struct {char id; const char *name,*effect;} notes[]={
            {'f',"FLOWER","WIDE BLAST"}, {'#',"ROCK","BLAST PAST"},
            {'H',"ICE","HIT TWICE"}, {'z',"LIGHTNING","CLEAR ROW"},
            {'v',"ARROWS","CLEAR COLUMN"}, {'p',"PEARLS","LINK ALL"},
            {'1',"PUFF DOTS","LOWEST FIRST"}, {'B',"TWO MARKS","BANK TWICE"}
        };
        for(int i=0;i<8;i++){
            int x=28+i/4*146,y=72+i%4*33;
            demo(x,y,notes[i].id);
            text(x+60,y-8,notes[i].name,blue);text(x+60,y+3,notes[i].effect,paper);
        }
        keycap(43,197,Type);chevrons(64,197,2);text(79,194,"BOUNCE",gold);
        choice(213,197,g,Undo,Back,"BACK",gold);
    }
    void savePanel(const Game& g){
        bool discard=g.panel==ConfirmDiscard,locked=g.saveError==ReadFailed;
        frame(16,34,288,166);
        center(46,discard?"LEAVE WITHOUT SAVING?":locked?"SAVING OFF":"SAVE FAILED",pink,2,true);
        warning(138,78);saveIcon(160,78,true);warning(182,78);
        center(96,discard?"UNSAVED PROGRESS WILL BE LOST":locked?
            "UNREADABLE SAVE / BOTH FILES PROTECTED":"PROGRESS IS STILL IN MEMORY");
        if(discard){
            choice(55,128,g,Undo,Back,"CANCEL EXIT",mint);
            choice(55,166,g,Type,Lost,"EXIT WITHOUT SAVING",pink);
        }else{
            if(locked)center(117,"CHECK ACCESS OR REOPEN IN A NEWER VERSION",mint);
            else choice(55,119,g,Go,Save,"RETRY SAVE AND QUIT",mint);
            choice(55,147,g,Undo,Play,locked?"PLAY WITHOUT SAVING":"KEEP PLAYING");
            choice(55,175,g,Retry,Lost,"REVIEW UNSAVED EXIT",gold);
        }
    }
    void saveNotice(int x,int y,const Game& g){
        warning(x,y);saveIcon(x+21,y,g.saveError||g.recovered==NoValidSave);
    }
    void panel(const Game& g){
        if(g.panel==Map){atlas(g);return;}
        if(g.panel==Guide){guide(g);return;}
        if(g.panel==SaveFailed||g.panel==ConfirmDiscard){savePanel(g);return;}
        if(g.panel==Ending){
            frame(22,49,276,138);
            center(62,"DAYLIGHT!",gold,2,true);
            for(int i=-4;i<=4;i++)critter(160+i*23,96,i+4);
            center(114,to_string(countRooms)+" CAVES OF HAPPY PUFFS",paper,1,true);
            center(132,"GOLD ROOMS  "+to_string(g.goldCount())+"/"+to_string(countRooms),gold);
            choice(64,160,g,Go,Atlas,"ATLAS");choice(190,160,g,Undo,Back,"BACK");
            return;
        }
        frame(34,26,252,185);
        bool locked=g.saveError==ReadFailed;
        if(g.saveError||g.recovered){
            saveNotice(57,41,g);
            text(96,38,locked?"SAVING OFF / EXIT OPTIONS":g.saveError?"SAVE FAILED":
                g.recovered==BackupLoaded?"BACKUP LOADED":"DAMAGED SAVE / STARTED FRESH",pink);
        }else center(34,"BOOM CAVES",gold,2,true);
        const struct {Sign icon; const char *name; Key shortcut;} opts[]={
            {Play,"RESUME",Start}, {Book,"FIELD NOTES",None}, {Atlas,"CAVE ATLAS",None},
            {g.hunting?Next:Again,g.hunting?"END HUNT":"RESTART ROOM",g.hunting?None:Retry},
            {Speaker,g.muted?"SOUND OFF":"SOUND ON",Silent},
            {Assist,g.assist?"CHAIN ASSIST ON":"CHAIN ASSIST OFF",None},
            {locked?Lost:Save,locked?"EXIT OPTIONS":"SAVE AND QUIT",padLabels?None:Exit}
        };
        for(int i=0;i<7;i++){
            int y=62+i*18;
            if(i==g.menu){box(49,y-8,222,17,0x63376d);arrow(59,y,1,0,gold);}
            sign(80,y,opts[i].icon,g);
            if(opts[i].icon==Next)star(97,y,6,gold);
            text(111,y-3,opts[i].name,i==g.menu?gold:paper,1,true);
            if(opts[i].shortcut!=None)keycap(249,y,opts[i].shortcut);
        }
        arrow(57,194,0,-1);arrow(69,194,0,1);
        choice(101,194,g,Go,OK,"SELECT");choice(203,194,g,Undo,Back,"BACK");
    }
    void clearPanel(const Game& g){
        const Board& b=g.b;
        frame(30,52,260,134);
        bool bonus=b.stars==b.goal;
        center(65,bonus&&b.shots<=par[g.room]?"GOLD CLEAR!":"ALL FREE!",gold,2,true);
        critter(60,73,1);critter(260,73,3);
        center(91,to_string(b.rescued)+" PUFFS    "+to_string(b.shots)+(b.shots==1?" TOSS":" TOSSES")+"    PAR "+to_string(par[g.room]));
        choice(63,119,g,Go,Next,"CONTINUE",gold);
        if(!bonus)choice(175,119,g,Type,Hunt,"HUNT STARS",mint);
        else{star(191,119,6,gold);check(206,119);text(222,116,"ALL STARS",mint);}
        choice(63,155,g,Undo,Back,"UNDO");choice(175,155,g,Retry,Again,"RETRY");
    }
    void controls(const Game& g){
        const Aim& a=g.b.aim;
        int y=228;
        if(g.resolving()){
            choice(42,y,g,Go,Skip,"FINISH TOSS NOW",gold);
            choice(210,y,g,Undo,Back,"UNDO");return;
        }
        arrow(7,223,0,-1);arrow(7,234,0,1);
        line(18,235,34,235,0x8679a5);
        double angle=a.a*pi/36;
        int u=18+int(15*cos(angle)),v=235-int(15*sin(angle));
        line(18,235,u,v,gold);disk(u,v,2,gold);
        text(37,225,to_string(a.a*5),mint);
        arrow(60,y,-1,0,blue);arrow(72,y,1,0,blue);
        text(80,219,"POWER "+to_string(a.p+1),blue);
        for(int i=0;i<14;i++)box(81+3*i,234-i/3,2,3+i/3,i<=a.p?blue:0x53476b);
        keycap(139,y,Type);text(150,218,"BANK",gold);
        chevrons(157,232,a.b);text(168,229,to_string(a.b),gold);
        keycap(191,y,Go);
        disk(214,233,5,0x63577f);rim(214,233,5,paper);
        box(212,230,2,2,paper);star(218,227,2,gold);
        text(202,217,"TOSS");
        keycap(235,y,Undo);sign(259,232,Back,g);text(249,217,"UNDO");
        keycap(285,232,Start);sign(307,232,Stop,g);text(280,217,"PAUSE");
    }
    void counters(const Game& g){
        const Board& b=g.b;
        text(5,3,roomID(g.room),gold,1,true);text(44,3,rooms[g.room].name,paper,1,true);
        text(5,13,"PAR "+to_string(b.shots)+"/"+to_string(par[g.room]),mint);
        for(int i=0;i<par[g.room];i++)box(69+i*4,14,3,5,i<b.shots?gold:0x514b72);
        critter(220,11,0);text(234,3,to_string(b.rescued)+"/"+to_string(b.total));
        for(int i=0;i<b.total;i++)box(234+4*i,14,3,5,i<b.rescued?mint:0x514b72);
        star(284,11,6,gold);text(295,3,to_string(b.stars)+"/"+to_string(b.goal));
        for(int i=0;i<b.goal;i++)star(299+i*9,16,3,i<b.stars?gold:0x6a6086);
        if(g.paused||g.mode==Won)return;
        for(auto w:g.rings)if(w.source){demo(153,11,w.source);return;}
        if(g.hunting){arrow(162,11,1,0);star(183,11,7,gold);return;}
        char group=b.firstGroup();
        if(numbered(group)){groupDots(161,10,group,true);critter(186,11,1);}
    }
    void hud(const Game& g){
        const Board& b=g.b;
        counters(g);
        if(g.paused){panel(g);return;}
        if(g.saveError||g.recovered)saveNotice(13,205,g);
        else if(g.muted||g.notice)soundIcon(24,205,g.muted);
        if(g.mode==Won){clearPanel(g);return;}
        controls(g);
        bool opening=!b.shots&&b.aim.a==9&&b.aim.p==7&&!b.aim.b;
        if(!g.room&&opening){
            frame(47,30,226,52);center(37,"BOOM CAVES",gold,2,true);
            keycap(76,66,Go);bomb(107,69,false);
            for(int i=0;i<9;i++)disk(118+i*6,67-i*(8-i)/2,i==t/6%9?2:1,i==t/6%9?gold:paper);
            tile({{182,67},'o'});arrow(202,67,1,0);critter(225,67,2);check(244,67);
        }else if(g.blocked){
            box(59,25,202,21,ink);warning(73,35);
            if(numbered(g.blocked)){
                groupDots(102,34,g.blocked,true);critter(122,35,1);
                text(145,32,string("FREE GROUP ")+g.blocked+" FIRST",mint);
            }else{
                int n=g.blocked=='b'?1:2;
                keycap(99,35,Type);chevrons(122,35,n);
                text(145,32,n==1?"BANK AT LEAST ONCE":"BANK TWICE",mint);
            }
        }else if(opening){
            string msg=rooms[g.room].tip;
            int w=int(msg.size())*6+14;
            box(160-w/2,24,w,13,ink);center(27,msg,mint);
        }
        if(g.mode==Chain&&g.chainCount>=2){
            box(3,110,66,15,ink);text(7,114,"CHAIN X"+to_string(g.chainCount),gold);
        }
    }
