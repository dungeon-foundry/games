// The first release stored 65 rooms without cargo, then six settings.
// Read it in place. Only version 2 checkpoints ever enter the rotation.
#include <errno.h>
#include <unistd.h>
#include <sys/stat.h>
#include <stddef.h>
enum {V1=0x50444731,V2=0x50444732,OLD_ROOM=908,OLD_DATA=65*OLD_ROOM+6};
typedef struct {uint32_t magic,serial,check;Save data;} Record;
static uint32_t serial;
static char folder[4096];
static int dirty,writeError,recovered;
static uint32_t checksum(const Record *a,size_t size){
    uint32_t h=2166136261u^a->serial;
    const unsigned char *p=(const unsigned char*)&a->data;
    for(size_t i=0;i<size;i++)h=(h^p[i])*16777619u;
    return h;
}
static int valid(const Save *s,int count){
    if(s->site>=count||s->bird>1||s->quiet>1||s->atCabin>1||s->swapped>1||s->hatched>1)return 0;
    for(int i=0;i<count;i++){
        const Room *r=&s->room[i];
        if(!r->x||r->x>=W-1||!r->y||r->y>=H-1||r->face>3||r->loot>7||
           r->seed>1||r->sun>1||r->blast>1||r->bell>3||r->lever>1||r->lights>2||
           r->stars>3||r->miner>1||contains(r,0)||(r->cargo&&r->cargo!='r'&&r->cargo!='u'))return 0;
        for(int x=0;x<W;x++)if(r->tile[0][x]!='#'||r->tile[H-1][x]!='#')return 0;
        for(int y=0;y<H;y++)if(r->tile[y][0]!='#'||r->tile[y][W-1]!='#')return 0;
    }
    return 1;
}
static int readRecord(const char *path,Record *a){
    FILE *f=fopen(path,"rb");if(!f)return 0;
    size_t bytes=fread(a,1,sizeof *a,f);
    int exact=fgetc(f)==EOF&&!ferror(f);
    if(fclose(f)!=0||!exact||bytes<12||!a->serial)return 0;
    if(a->magic==V2)return bytes==sizeof *a&&a->check==checksum(a,sizeof(Save))&&valid(&a->data,COUNT);
    if(a->magic!=V1||bytes!=12+OLD_DATA+2||a->check!=checksum(a,OLD_DATA))return 0;
    _Static_assert(offsetof(Room,cargo)==OLD_ROOM,"legacy room layout");
    Save old={0};
    const unsigned char *p=(const unsigned char*)&a->data;
    for(int i=0;i<MIGRATION;i++,p+=OLD_ROOM)memcpy(&old.room[i],p,OLD_ROOM);
    memcpy((unsigned char*)&old+offsetof(Save,site),p,6);
    a->data=old;
    return valid(&a->data,MIGRATION);
}
static const char *names[]={"flight-1.sav","flight-2.sav","flight-3.sav","dawn.sav","dusk.sav"};
static int useFolder(const char *p){
    if(!p||!*p||strlen(p)>=sizeof folder||!SDL_CreateDirectory(p))return 0;
    char test[4200];snprintf(test,sizeof test,"%s/.pocket-write-check",p);
    FILE *f=fopen(test,"wbx");if(!f)return 0;
    fclose(f);remove(test);snprintf(folder,sizeof folder,"%s",p);return 1;
}
static int storage(void){
    const char *test=SDL_getenv("POCKET_SAVE_DIR");
    if(test)return useFolder(test)||useFolder(SDL_getenv("POCKET_FALLBACK_DIR"));
    char *p=SDL_GetPrefPath("Pocket Digger","Pocket Digger");
    if(!p)return 0;
    SDL_strlcpy(folder,p,sizeof folder);
    SDL_free(p);
    return 1;
}
static SDL_Time newest;
static uint32_t highestSerial;
// Copies can reorder timestamps. Within a rotation, use time only when
// a returning unreadable slot and its replacement share a serial.
static void scanSeries(const char *dir,uint32_t version){
    if(!dir||!*dir)return;
    int firstSlot=version==V2?0:3,end=version==V2?3:SDL_arraysize(names);
    Record best={0};
    SDL_Time modified=0;
    for(int i=firstSlot;i<end;i++){
        char path[4200];snprintf(path,sizeof path,"%s/%s",dir,names[i]);
        SDL_PathInfo info;
        if(!SDL_GetPathInfo(path,&info))continue;
        Record a;
        if(info.type!=SDL_PATHTYPE_FILE||!readRecord(path,&a)||a.magic!=version){recovered=1;continue;}
        if(a.serial>best.serial||(a.serial==best.serial&&info.modify_time>modified)){
            best=a;modified=info.modify_time;
        }
    }
    if(!best.serial)return;
    if(best.serial>highestSerial)highestSerial=best.serial;
    if(!serial||modified>newest||(modified==newest&&best.serial>serial)){
        newest=modified;serial=best.serial;save=best.data;
        dirty=best.magic==V1||strcmp(dir,folder)!=0;
        if(best.magic==V1)for(int j=MIGRATION;j<COUNT;j++)generate(j);
    }
}
static void checkpoint(void){
    if(!dirty&&!writeError)return;
    if(!*folder&&!storage()){writeError=1;return;}
    writeError=1;
    // Leave missing versions and damaged files untouched. Rotate only
    // verified, older flight records, keeping the latest even on failure.
    char path[4200]="",tmp[4200];
    uint32_t oldest=serial;
    for(int i=0;i<3;i++){
        char candidate[4200];snprintf(candidate,sizeof candidate,"%s/%s",folder,names[i]);
        struct stat st;
        if(lstat(candidate,&st)!=0){
            if(errno==ENOENT){strcpy(path,candidate);break;}
            continue;
        }
        Record prior;
        if(S_ISREG(st.st_mode)&&readRecord(candidate,&prior)&&prior.magic==V2&&prior.serial<oldest){
            oldest=prior.serial;strcpy(path,candidate);
        }
    }
    if(!*path||serial==UINT32_MAX)return;
    Record a={.magic=V2,.serial=serial+1,.data=save};
    a.check=checksum(&a,sizeof(Save));
    snprintf(tmp,sizeof tmp,"%s/draft.XXXXXX",folder);
    int fd=mkstemp(tmp);if(fd<0)return;
    FILE *f=fdopen(fd,"wb");
    if(!f){close(fd);remove(tmp);return;}
    int ok=fwrite(&a,sizeof a,1,f)==1;
    if(fclose(f)==0&&ok&&rename(tmp,path)==0){
        serial=a.serial;dirty=writeError=0;
    }else remove(tmp);
}
static void loadGame(void){
    writeError=!storage();
    const char *dirs[3]={SDL_getenv("POCKET_SAVE_DIR")};
    char legacy[4096];
    if(dirs[0]){
        dirs[1]=SDL_getenv("POCKET_FALLBACK_DIR");
        dirs[2]=SDL_getenv("POCKET_LEGACY_DIR");
    }else{
        dirs[0]=folder;
        const char *base=SDL_GetBasePath();
        if(base){
            snprintf(legacy,sizeof legacy,"%sPocket Digger Saves",base);
            dirs[1]=legacy;
        }
    }
    // A downgrade can write a newer legacy file anywhere. Only import
    // old saves if every known location lacks a valid flight checkpoint.
    for(size_t i=0;i<SDL_arraysize(dirs);i++)scanSeries(dirs[i],V2);
    if(!serial)for(size_t i=0;i<SDL_arraysize(dirs);i++)scanSeries(dirs[i],V1);
    // Independently played profiles can have different counters.
    serial=highestSerial;
    if(!serial)for(int i=0;i<COUNT;i++)generate(i);
    if(dirty)checkpoint();
}
