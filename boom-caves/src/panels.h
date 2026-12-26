    void frame(int x,int y,int w,int h){
        box(x+3,y+4,w,h,0x0c0921);
        box(x,y,w,h,ink);box(x+1,y+1,w-2,h-2,0x7d7292);
        box(x+2,y+2,w-4,h-4,0x221b40);
        for(int i:{x+3,x+w-5})for(int j:{y+3,y+h-5})box(i,j,2,2,gold);
    }
    void panel(const Game& g){
        bool pad=g.gamepad;
        if(g.panel==Map){
            frame(16,26,288,184);
            center(36,"CAVE ATLAS",gold,2,true);
            int i=g.cursor;
            center(58,to_string(i/12+1)+" / "+worldNames[i/12],mint,1,true);
            int first=clamp(i/12-2,0,countRooms/12-6)*12;
            for(int j=first;j<first+72;j++){
                int x=39+j%12*22,y=75+(j-first)/12*14;
                int v=g.record[j];
                if(j==i)box(x-10,y-6,21,13,paper);
                C c=v>0&&v<=par[j]?gold:v>0?mint:v?blue:j<=g.unlocked?pink:0x575070;
                box(x-9,y-5,19,11,ink);
                if(j>g.unlocked)box(x-2,y-1,5,3,c);
                else text(x-(j%12>=9?5:2),y-3,to_string(j%12+1),c);
            }
            center(160,roomID(i)+" "+rooms[i].name,paper,1,true);
            string best=g.record[i]>0?to_string(g.record[i]):"-";
            center(173,"BEST "+best+"   PAR "+to_string(par[i])+"   GOLD "+to_string(g.goldCount())+"/"+to_string(countRooms),gold);
            center(187,pad?"D-PAD MOVE   BOTTOM ENTER   RIGHT BACK":"ARROWS MOVE   SPACE ENTER   Z BACK",mint);
        }else if(g.panel==Guide){
            frame(10,12,300,214);
            center(21,"FIELD NOTES",gold,2,true);
            center(43,rooms[g.room].tip,mint);
            center(56,pad?"ALL STARS IN PAR FOR GOLD. RIGHT BUTTON UNDO.":"ALL STARS IN PAR FOR GOLD. Z UNDO.");
            const char ids[]="f#Hzvp1B";
            const char* tips[]={"FLOWER / BLAST THREE CELLS OUT","ROCK / STOPS TOSSES BUT NOT BLASTS",
                "ICE / CRACK THEN SHATTER","LIGHTNING / CLEAR A ROW","ARROWS / CLEAR A COLUMN",
                "PEARL / LIGHT EVERY PEARL","FREE LOWEST GROUP FIRST EACH WAVE","ONE OR TWO MARKS / BANK THAT OFTEN"};
            for(int i=0;i<8;i++){
                tile({{37.,76.+i*17},ids[i]});text(55,73+i*17,tips[i],i%2?paper:blue);
            }
            center(209,pad?"RIGHT BACK   PAUSE MENU FOR CHAIN ASSIST":"Z BACK   PAUSE MENU FOR CHAIN ASSIST",gold);
        }else if(g.panel==SaveFailed){
            frame(17,42,286,154);
            if(g.saveError==ReadFailed){
                center(55,"SAVING OFF",pink,2,true);
                center(83,"UNREADABLE OR UNSUPPORTED SAVE");
                center(97,"BOTH SAVE FILES ARE PROTECTED",gold);
                center(117,"CHECK ACCESS OR REOPEN IN A NEWER VERSION",mint);
                center(144,pad?"RIGHT PLAY WITHOUT SAVING":"Z PLAY WITHOUT SAVING");
            }else{
                center(55,"SAVE FAILED",pink,2,true);
                center(83,"PROGRESS IS STILL IN MEMORY");
                center(105,pad?"BOTTOM RETRY SAVE AND QUIT":"SPACE RETRY SAVE AND QUIT",mint);
                if(!pad)center(119,"Q OR CLOSE ALSO RETRIES");
                center(144,pad?"RIGHT KEEP PLAYING":"Z KEEP PLAYING");
            }
            center(168,pad?"TOP BUTTON / REVIEW UNSAVED EXIT":"R REVIEW EXIT WITHOUT SAVING",gold);
        }else if(g.panel==ConfirmDiscard){
            frame(17,55,286,130);
            center(69,"LEAVE WITHOUT SAVING?",pink,2,true);
            center(100,"UNSAVED PROGRESS WILL BE LOST");
            center(126,pad?"RIGHT BUTTON / CANCEL EXIT":"Z CANCEL EXIT",mint);
            center(151,pad?"LEFT BUTTON / CONFIRM EXIT WITHOUT SAVING":"C CONFIRM EXIT WITHOUT SAVING",gold);
        }else if(g.panel==Ending){
            frame(22,49,276,138);
            center(62,"DAYLIGHT!",gold,2,true);
            for(int i=-4;i<=4;i++)critter(160+i*23,96,i+4);
            center(114,to_string(countRooms)+" CAVES OF HAPPY PUFFS",paper,1,true);
            center(132,"GOLD ROOMS  "+to_string(g.goldCount())+"/"+to_string(countRooms),gold);
            center(149,pad?"BOTTOM ATLAS   RIGHT BACK":"SPACE ATLAS   Z BACK",mint);
            center(165,"THANKS FOR PLAYING BOOM CAVES");
        }else{
            frame(40,27,240,184);
            center(38,"BOOM CAVES",gold,2,true);
            center(59,string(worldNames[world])+" / "+roomID(g.room),mint);
            string opts[]={"RESUME","FIELD NOTES","CAVE ATLAS",g.hunting?"END HUNT":"RESTART ROOM",g.muted?"SOUND OFF":"SOUND ON",
                g.assist?"CHAIN ASSIST ON":"CHAIN ASSIST OFF",g.saveError==ReadFailed?"EXIT OPTIONS":"SAVE AND QUIT"};
            for(int i=0;i<7;i++){
                int y=76+i*16;
                if(i==g.menu)box(80,y-3,160,13,0x5c3769);
                center(y,i==g.menu?"> "+opts[i]+" <":opts[i],i==g.menu?gold:paper,1,true);
            }
            center(192,g.saveError==ReadFailed?"SAVING OFF / EXIT OPTIONS TO QUIT":g.saveError?"SAVE FAILED":
                g.recovered==BackupLoaded?"BACKUP LOADED":g.recovered==NoValidSave?"DAMAGED SAVE / STARTED FRESH":
                pad?"BOTTOM CHOOSE  RIGHT BACK  START PLAY":"M SOUND   Q SAVE AND QUIT",g.saveError?pink:paper);
        }
    }
    void hud(Game& g){
        Board& b=g.b;bool pad=g.gamepad;
        text(5,8,roomID(g.room),gold,1,true);
        text(44,8,rooms[g.room].name,paper,1,true);
        critter(177,11,0);text(188,8,to_string(b.rescued)+"/"+to_string(b.total));
        star(222,11,6,gold);text(231,8,to_string(b.stars)+"/"+to_string(b.goal));
        text(257,8,"PAR "+to_string(b.shots)+"/"+to_string(par[g.room]),mint);
        if(g.paused){panel(g);return;}
        if(g.notice||g.saveError||g.muted||g.recovered){
            string msg=g.saveError?"NO SAVE":g.recovered==BackupLoaded?"RECOVER":
                g.recovered==NoValidSave?"BAD SAVE":g.muted?"MUTED":"SOUND ON";
            box(1,197,54,13,ink);text(4,200,msg,g.saveError?pink:gold);
        }
        if(g.mode==Won){
            frame(38,63,244,113);
            bool bonus=b.stars==b.goal;
            center(76,bonus&&b.shots<=par[g.room]?"GOLD CLEAR!":"ALL FREE!",gold,2,true);
            critter(68,86,1);critter(252,86,3);
            center(101,to_string(b.rescued)+" PUFFS    "+to_string(b.shots)+" TOSSES    PAR "+to_string(par[g.room]));
            center(115,bonus?"ALL STARS FOUND":pad?"LEFT STAY FOR STARS":"C STAY FOR STARS",mint,1,true);
            center(136,pad?"BOTTOM CONTINUE":"SPACE CONTINUE",gold,1,true);
            center(154,pad?"RIGHT UNDO     TOP RETRY":"Z UNDO     R RETRY");
            return;
        }
        text(5,219,"UP/DN "+to_string(b.aim.a*5),mint);
        text(63,219,"<> POWER "+to_string(b.aim.p+1),blue);
        text(151,219,string(pad?"LEFT":"C")+" BOUNCE "+to_string(b.aim.b),gold);
        text(240,219,pad?"START PAUSE":"ESC PAUSE");
        if(g.resolving())center(230,pad?"BOTTOM FINISH TOSS NOW   RIGHT UNDO":"SPACE FINISH TOSS NOW   Z UNDO",gold);
        else if(g.hunting)center(230,pad?"BOTTOM TOSS   RIGHT UNDO   START FOR END HUNT":"SPACE TOSS   Z UNDO   ESC FOR END HUNT",mint);
        else center(230,pad?"BOTTOM TOSS  RIGHT UNDO  TOP RESTART  SELECT MUTE":"SPACE TOSS   Z UNDO   R RESTART   M MUTE",paper);
        bool opening=!b.shots&&b.aim.a==9&&b.aim.p==7&&!b.aim.b;
        if(!g.room&&opening){
            frame(47,30,226,44);
            center(37,"BOOM CAVES",gold,2,true);
            center(59,pad?"BOTTOM BUTTON / TOSS A BOMB":"SPACE / TOSS TO FREE THE PUFFS",paper,1,true);
        }else if(opening||g.blocked){
            string msg=rooms[g.room].tip;
            if(g.blocked=='b')msg="BANK AT LEAST ONCE";
            if(g.blocked=='B')msg="BANK TWICE";
            if(numbered(g.blocked))msg=string("FREE GROUP ")+g.blocked+" FIRST";
            int w=int(msg.size())*6+14;
            box(160-w/2,24,w,13,ink);center(27,msg,mint);
        }
        if(g.mode==Chain&&g.chainCount>=2){
            box(3,110,66,15,ink);text(7,114,"CHAIN X"+to_string(g.chainCount),gold);
        }
    }
