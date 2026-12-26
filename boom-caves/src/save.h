#pragma once
#include "game.h"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <cstdio>
namespace fs=std::filesystem;
struct Saves {
    fs::path directory;
    int serial=0;
    bool readOnly=false;
    fs::path slot(int n)const{return directory/(n%2?"grotto-a.sav":"grotto-b.sav");}
    static unsigned check(const string& data){
        unsigned hash=2166136261u;
        for(unsigned char c:data)hash=(hash^c)*16777619u;
        return hash;
    }
    static string pack(const Game& g,int version){
        ostringstream s;
        bool active=g.resolving();
        int previous=int(g.history.size())-int(active);
        s<<"BOOM2 "<<version<<' '<<g.room<<' '<<g.unlocked<<' '<<g.muted<<' '<<g.hunting<<' '<<previous<<' '<<g.assist<<'\n';
        for(int v:g.record)s<<v<<' ';
        s<<'\n';
        auto board=[&](const Board& b){
            s<<b.shots<<' '<<b.aim.a<<' '<<b.aim.p<<' '<<b.aim.b<<' ';
            for(auto obj:b.tiles)s<<obj.id;
            s<<'\n';
        };
        for(int i=0;i<previous;i++){
            s<<g.history[i].hunting<<' ';board(g.history[i].board);
        }
        board(active?g.history.back().board:g.b);
        string body=s.str();
        return to_string(check(body))+"\n"+body;
    }
    static int unpack(const string& file,Game& g){
        auto pos=file.find('\n');
        if(pos==string::npos)return 0;
        string data=file.substr(pos+1);
        if(to_string(check(data))!=file.substr(0,pos))return 0;
        istringstream s(data);
        string tag;
        int version,n,u,num;bool mute,hunt;
        if(!(s>>tag))return 0;
        // A valid checksum with an unfamiliar format may be newer progress.
        if(tag!="BOOM1"&&tag!="BOOM2")return -1;
        if(!(s>>version>>n>>u>>mute>>hunt>>num)||version<1||version>1000000000||
           n<0||n>u||u>=countRooms||num<0||num>64)return 0;
        bool legacy=tag=="BOOM1";
        if(legacy&&u>=72)return 0;
        g.load(n);g.unlocked=u;g.muted=mute;g.hunting=hunt;
        if(!legacy&&!(s>>g.assist))return 0;
        for(int i=0;i<(legacy?72:countRooms);i++){
            int& v=g.record[i];
            if(!(s>>v)||v< -1||v>10000000||(i<u&&v==0)||(i>u&&v!=0))return 0;
        }
        if(legacy&&g.record[71])g.unlocked=72;
        for(int i=0;i<=num;i++){
            bool bonus=false;
            if(!legacy&&i<num&&!(s>>bonus))return 0;
            Board b=makeRoom(n);
            string cells;
            Aim& a=b.aim;
            if(!(s>>b.shots>>a.a>>a.p>>a.b>>cells)||b.shots<0||b.shots>10000000||
               a.a<1||a.a>17||a.p<0||a.p>13||a.b<0||a.b>2||cells.size()!=b.tiles.size())return 0;
            for(size_t j=0;j<cells.size();j++){
                char& c=b.tiles[j].id;
                if(c==cells[j])continue;
                if(c=='#'||(cells[j]!='.'&&!(c=='H'&&cells[j]=='h')))return 0;
                if(puffTile(c))b.rescued++;
                if(c=='*')b.stars++;
                c=cells[j];
            }
            if(i==num)g.b=b;else g.history.push_back({b,legacy?b.rescued==b.total:bonus});
        }
        if(g.hunting&&(g.b.rescued!=g.b.total||g.b.stars==g.b.goal))return 0;
        if(g.b.rescued==g.b.total&&!g.hunting)g.mode=Won;
        g.dirty=false;
        return version;
    }
    // A short read can conceal a newer checkpoint. Only parse a complete file.
    static int readCheckpoint(istream& input,uintmax_t size,Game& copy){
        if(!input)return -1;
        if(size>65536)return -1;
        string bytes(size,'\0');
        if(!input.read(bytes.data(),size)||input.peek()!=EOF||input.bad())return -1;
        return unpack(bytes,copy);
    }
    void open(Game& g){
        error_code ec;
        fs::create_directories(directory,ec);
        readOnly=bool(ec);
        bool bad=false;
        if(!ec)for(int i=0;i<2;++i){
            auto status=fs::symlink_status(slot(i),ec);
            if(status.type()==fs::file_type::not_found&&(!ec||ec==errc::no_such_file_or_directory))continue;
            if(ec||!fs::is_regular_file(status)){readOnly=true;continue;}
            auto size=fs::file_size(slot(i),ec);
            if(ec){readOnly=true;continue;}
            ifstream input(slot(i),ios::binary);
            Game copy;
            int seq=readCheckpoint(input,size,copy);
            if(seq<0)readOnly=true;
            if(!seq)bad=true;
            if(seq>serial){g=copy;serial=seq;}
        }
        if(readOnly){
            g.saveError=ReadFailed;
            g.pause();g.panel=SaveFailed;
        }else if(bad)g.recovered=serial?BackupLoaded:NoValidSave;
    }
    void write(Game& g){
        g.dirty=false;
        // Never promote a possibly stale session, even if access comes back.
        if(readOnly||directory.empty()){g.saveError=ReadFailed;return;}
        string content=pack(g,serial+1);
        fs::path tmp=directory/"grotto.tmp";
        ofstream out(tmp,ios::binary|ios::trunc);
        out<<content;out.close();
        if(!out||rename(tmp.c_str(),slot(serial+1).c_str())){g.saveError=WriteFailed;return;}
        // Keep BAD SAVE visible through the fresh game's first startup write.
        if(serial)g.recovered=NoRecovery;
        serial++;g.saveError=NoError;
    }
};
