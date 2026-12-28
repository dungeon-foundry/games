#include <errno.h>
#include <unistd.h>
#include <sys/stat.h>
enum {RESCUE_V1=0x52414231};
typedef struct {uint32_t magic,serial,check;Save data;} Record;
static uint32_t serial;
static char folder[4096];
static int dirty,writeError,readLocked;
static enum {CLEAN,UNREADABLE,RESTORED} recovered;
static uint32_t checksum(const Record *a){
    uint32_t h=2166136261u^a->serial;
    const unsigned char *p=(const unsigned char*)&a->data;
    for(size_t i=0;i<sizeof a->data;i++)h=(h^p[i])*16777619u;
    return h;
}
static int valid(const Save *s){
    if(s->site>=COUNT||s->pos>=N||s->quiet>1||s->swapped>1||s->picnic>1)return 0;
    for(int i=0;i<COUNT;i++)if(s->flowers[i]>1)return 0;
    const char *map=caves[s->site];
    int kits=0;
    for(int i=0;i<N;i++){
        if(s->dug[i]>1||(s->dug[i]&&map[i]=='#'))return 0;
        kits+=map[i]=='b';
    }
    return s->home<(1<<kits)&&(s->dug[s->pos]||strchr("HM-b",map[s->pos]));
}
static int readRecord(const char *path,Record *a){
    FILE *f=fopen(path,"rb");if(!f)return -1;
    size_t bytes=fread(a,1,sizeof *a,f);
    int exact=fgetc(f)==EOF;
    int failed=ferror(f);
    if(fclose(f)!=0||failed)return -1;
    if(!exact||bytes!=sizeof *a)return 0;
    return a->serial&&a->magic==RESCUE_V1&&a->check==checksum(a)&&valid(&a->data);
}
static const char *names[]={"rescue-v1-1.sav","rescue-v1-2.sav","rescue-v1-3.sav"};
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
static void scanSeries(const char *dir){
    if(!dir||!*dir)return;
    for(int i=0;i<3;i++){
        char path[4200];snprintf(path,sizeof path,"%s/%s",dir,names[i]);
        SDL_PathInfo info;
        if(!SDL_GetPathInfo(path,&info)){
            // The handheld adapter uses stat. Only ENOENT is an empty slot.
            if(SDL_MAJOR_VERSION==2&&errno!=ENOENT)readLocked=writeError=1;
            continue;
        }
        Record a;
        int status=info.type==SDL_PATHTYPE_FILE?readRecord(path,&a):-1;
        // A hidden newer rescue could otherwise lose to a stale checkpoint.
        if(SDL_MAJOR_VERSION==2&&status<0)readLocked=writeError=1;
        if(status<=0){recovered=UNREADABLE;continue;}
        if(a.serial>serial||(a.serial==serial&&info.modify_time>newest)){
            newest=info.modify_time;serial=a.serial;save=a.data;
            dirty=strcmp(dir,folder)!=0;
        }
    }
}
static void checkpoint(void){
    if(readLocked)return;
    if(!dirty&&!writeError)return;
    if(!*folder&&!storage()){writeError=1;return;}
    writeError=1;
    // Leave missing versions and damaged files untouched. Rotate only
    // verified, older rescue records, keeping the latest even on failure.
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
        if(S_ISREG(st.st_mode)&&readRecord(candidate,&prior)>0&&prior.serial<oldest){
            oldest=prior.serial;strcpy(path,candidate);
        }
    }
    if(!*path||serial==UINT32_MAX)return;
    Record a={.magic=RESCUE_V1,.serial=serial+1,.data=save};
    a.check=checksum(&a);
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
    const char *primary=SDL_getenv("POCKET_SAVE_DIR");
    scanSeries(primary?primary:folder);
    if(primary)scanSeries(SDL_getenv("POCKET_FALLBACK_DIR"));
    if(recovered&&serial)recovered=RESTORED;
    if(serial)locate();else fresh(0);
    if(dirty)checkpoint();
}
