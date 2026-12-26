    // RG40XX H legends differ from SDL's logical button names.
    static const char *faceLabel(Key key){
#ifdef __EMSCRIPTEN__
        return webLabel(key==Go?0:key==Undo?1:key==Type?2:3);
#else
        switch(key){
        case Go:return "B";
        case Undo:return "A";
        case Type:return "Y";
        case Retry:return "X";
        default:return "";
        }
#endif
    }
    void keycap(int x,int y,Key key){
        if(!padLabels){
            const char *names[]={"","","","","SPACE","Z","C","ESC","R","Q","M"};
            string name=names[key];
            text(x-3*int(name.size()),y-3,name,gold);
            return;
        }
        if(key==Start||key==Silent){
            for(int i:{-1,1}){
                int u=x+6*i;
                C c=(key==Start)==(i>0)?gold:0x79779e;
                box(u-4,y-1,9,3,c);box(u-3,y-2,7,5,c);
                if(c==gold)box(u-2,y-2,5,1,paper);
            }
            return;
        }
        for(int i:{-1,1}){
            disk(x+7*i,y,2,0x8984ae);disk(x,y+6*i,2,0x8984ae);
        }
        int u=x+7*((key==Undo)-(key==Type)),v=y+5*((key==Go)-(key==Retry));
        disk(u,v,6,ink);disk(u,v,5,gold);
        text(u-2,v-3,faceLabel(key),ink);
    }
    void arrow(int x,int y,int u,int v,C c=mint){
        for(int i=0;i<2;i++)line(x-5*u+i*v,y-5*v+i*u,x+3*u+i*v,y+3*v+i*u,c);
        for(int i=0;i<5;i++){
            int X=x+(5-i)*u,Y=y+(5-i)*v;
            line(X-i*v,Y-i*u,X+i*v,Y+i*u,c);
        }
    }
    void check(int x,int y){
        for(int i=0;i<2;i++){
            line(x-4,y+i,x-1,y+3+i,mint);line(x-1,y+3+i,x+5,y-4+i,mint);
        }
    }
    void warning(int x,int y){
        for(int i=0;i<13;i++)box(x-i/2,y-6+i,i/2*2+1,1,gold);
        box(x-1,y-2,3,4,ink);box(x-1,y+3,3,2,ink);
    }
    void lock(int x,int y){
        disk(x,y-2,3,0x9286b0);disk(x,y-2,1,ink);
        box(x-4,y-1,9,6,0x9286b0);box(x,y,1,3,ink);
    }
    void saveIcon(int x,int y,bool lost){
        box(x-6,y-6,13,13,blue);box(x-3,y-6,7,5,ink);box(x+1,y-5,2,3,paper);
        box(x-4,y+1,9,6,paper);box(x-3,y+3,6,1,0x5279ad);
        if(lost)for(int i:{-1,1})for(int j=0;j<2;j++)
            line(x-7,y+6*i+j,x+7,y-6*i+j,0xff3d63);
    }
    void doorway(int x,int y){
        box(x-7,y-7,10,15,mint);box(x-5,y-5,6,11,ink);
        box(x-3,y-3,9,7,ink);arrow(x+3,y,1,0,paper);
    }
    void soundIcon(int x,int y,bool muted){
        box(x-6,y-2,5,5,paper);
        for(int i=0;i<5;i++)box(x-i,y-5+i,1,11-2*i,paper);
        if(muted)for(int i:{-1,1})line(x+2,y+2*i,x+6,y-2*i,pink);
        else for(int i:{-1,1}){
            line(x+2,y+2*i,x+3,y,mint);line(x+4,y+4*i,x+6,y,mint);
        }
    }
    enum Sign {Play,Book,Atlas,Again,Speaker,Assist,Save,Back,OK,Next,Hunt,Lost,Skip,Stop};
    void sign(int x,int y,Sign s,const Game& g){
        disk(x,y,8,ink);
        switch(s){
        case Play:case Skip:
            for(int i=0;i<9;i++)box(x-3+i,y-5+i*2/3,1,11-i*4/3,mint);
            if(s==Skip)box(x+6,y-5,2,11,mint);
            break;
        case Book:
            for(int i:{-1,1}){
                box(x+4*i-3,y-5,7,11,gold);box(x+4*i-2,y-4,5,9,paper);
                for(int j:{-2,0,2})box(x+4*i-1,y+j,3,1,0x754767);
            }
            break;
        case Atlas:
            for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++)
                box(x+5*i-1,y+5*j-1,3,3,i==j?gold:blue);
            break;
        case Again:
            disk(x,y,6,gold);disk(x,y,4,ink);box(x-7,y,5,4,ink);
            for(int i=0;i<4;i++)box(x-7+i,y-3+i,7-2*i,1,gold);
            break;
        case Speaker:soundIcon(x,y,g.muted);break;
        case Assist:
            rim(x,y,7,mint,2);star(x,y,5,gold);
            if(!g.assist)line(x-6,y+6,x+6,y-6,pink);
            else check(x+5,y+2);
            break;
        case Save:case Lost:saveIcon(x,y,s==Lost);doorway(x+18,y);break;
        case Back:
            arrow(x-2,y-2,-1,0);box(x+2,y-2,5,2,mint);box(x+5,y,2,5,mint);
            box(x+1,y+4,5,2,mint);break;
        case OK:check(x,y);break;
        case Next:arrow(x,y,1,0);break;
        case Hunt:star(x,y,6,gold);star(x,y,3,paper);break;
        case Stop:box(x-5,y-5,4,11,paper);box(x+2,y-5,4,11,paper);break;
        }
    }
    void choice(int x,int y,const Game& g,Key key,Sign s,const string& label,C c=paper){
        keycap(x,y,key);
        sign(x+29,y,s,g);
        text(x+(s==Save||s==Lost?61:43),y-3,label,c);
    }
    // A compact version of each relay effect for the guide and the live HUD.
    void demo(int x,int y,char id){
        tile({{double(x),double(y)},id});
        arrow(x+18,y,1,0,paper);
        int u=x+40;
        switch(id){
        case 'f':rim(u,y,8,pink);star(u,y,5,gold);break;
        case 'z':box(u-13,y-1,27,3,pink);box(u-13,y,27,1,paper);break;
        case 'v':box(u-1,y-8,3,17,blue);box(u,y-8,1,17,paper);break;
        case 'p':
            for(int i:{-1,1}){
                disk(u+7*i,y,6,0x216181);rim(u+7*i,y,6,mint);star(u+7*i,y,4,paper);
            }
            break;
        case 'H':tile({{double(u),double(y)},'h'});break;
        case '#':star(u-8,y,4,gold);box(u-2,y-6,4,13,0x897ea1);star(u+8,y,4,gold);break;
        case '1':groupDots(u-5,y-3,'1',true);groupDots(u+7,y+5,'2',false);break;
        case 'B':
            for(int i:{-1,1}){
                line(u+6*i,y+4,u,y-5,paper);line(u+6*i,y+4,u+12*i,y-5,paper);
                chevrons(u+6*i,y+5,1);
            }
            break;
        }
    }
