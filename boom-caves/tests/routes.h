#pragma once
#include "../src/game.h"
#include <cassert>
#include <fstream>
#include <sstream>

// Fixed solutions from a separate search over distinct board states.
// Never regenerate them during verification or derive par from this file.
inline vector<Aim> goldRoute(istream& input,int room){
    string row,id;
    getline(input,row);
    istringstream line(row);
    line>>id;assert(id==roomID(room));
    vector<Aim> result;
    int a,p,k;char x,y;
    while(line>>a>>x>>p>>y>>k){
        assert(x=='/'&&y=='/'&&a%5==0&&a>=5&&a<=85&&p>=1&&p<=14&&k>=0&&k<=2);
        result.push_back({a/5,p-1,k});
    }
    assert(!result.empty()&&int(result.size())<=par[room]);
    return result;
}
// Plan rescues from legal controls. The sprint favors nearby settings.
inline vector<Aim> rescueRoute(int n,bool sprint,bool direct){
    Board b=makeRoom(n);
    vector<Aim> path;
    while(b.rescued<b.total){
        double best=-1e9;
        Aim pick;
        for(int k=0;k<3;k++)for(int p=0;p<=13;p++)for(int d=1;d<=17;d++){
            Aim a{d,p,k};
            Board result=b;
            Flight f(a);
            while(!f.stopped)f.step(b);
            int waves=resolve(result,{f.pos,radius,k-f.bounce});
            // Rescue challenge: free the most puffs, open terrain, then prefer short flights.
            if(direct){
                int hits=0;
                for(size_t i=0;i<b.tiles.size();i++)
                    hits+=b.tiles[i].id!=result.tiles[i].id&&b.tiles[i].id!='*';
                if(!hits)continue;
                int score=((result.rescued-b.rescued)*int(b.tiles.size())+hits)*225-f.t;
                if(score>best){pick=a;best=score;}
                continue;
            }
            double score=(result.rescued-b.rescued)*600+(result.stars-b.stars)*30;
            bool hit=false;
            for(size_t i=0;i<b.tiles.size();i++)if(b.tiles[i].id!=result.tiles[i].id){
                hit=true;
                double near=0;
                for(auto tile:result.tiles)if(puffTile(tile.id))
                    near=max(near,90./(2+sqrt((tile.pos-b.tiles[i].pos).sq())));
                score+=5+near;
            }
            if(!hit)continue;
            int cost=abs(b.aim.a-d)+abs(b.aim.p-p)+3*((k+3-b.aim.b)%3);
            score+=waves*2-k*1.25-(sprint?18:.22)*cost;
            if(score>best){pick=a;best=score;}
        }
        if(best==-1e9)return {};
        b.aim=pick;path.push_back(pick);
        resolve(b,predict(b,pick));
    }
    return path;
}
