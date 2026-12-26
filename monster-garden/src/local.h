// The shell owns persistence and sound. No SDL types enter the simulation.
#include <errno.h>
#include <stddef.h>
#include <sys/stat.h>
#include <unistd.h>
typedef struct {uint32_t version,serial;Progress data;uint32_t check;} Record;
static char root[4096],slots[2][4150];
static uint32_t serial;
static uint32_t checksum(const Record *r){
    const unsigned char *p=(const unsigned char *)r;
    uint32_t c=1;
    for(size_t i=0;i<offsetof(Record,check);i++)c=c*33+p[i];
    return c;
}
static int valid(Record *r){
    Progress p=r->data;
    int waves=waveCount(p.stage);
    if(r->version==1&&p.stage>=8)waves--;
    return (r->version==1||r->version==2)&&r->serial&&r->check==checksum(r)&&p.stage<STAGES&&p.wave<(unsigned)waves
       &&p.unlocked<STAGES&&p.stage<=p.unlocked&&p.seed<=8&&p.old<=8&&p.goal<=8&&p.relax<=1&&p.muted<=1
       &&(!p.complete||(p.wave+1==(unsigned)waves&&p.complete==(p.stage==STAGES-1?1u:2u)));
}
static void loadSlots(Game *g,char paths[][4150]){
    int bad=0;
    for(int i=0;i<2;i++){
        struct stat st;
        if(lstat(paths[i],&st)!=0){
            if(errno!=ENOENT)g->error=SAVE_LOCKED;
            continue;
        }
        FILE *f=S_ISREG(st.st_mode)?fopen(paths[i],"rb"):NULL;
        if(!f){g->error=SAVE_LOCKED;continue;}
        Record r;
        int exact=fread(&r,sizeof r,1,f)==1&&fgetc(f)==EOF;
        int failed=ferror(f);
        if(fclose(f)!=0||failed){g->error=SAVE_LOCKED;continue;}
        if(!exact||!valid(&r)){bad++;continue;}
        if(r.serial>serial){
            // The new rescue comes just before the old fifth wave.
            if(r.version==1&&r.data.wave==4)r.data.wave++;
            resume(g,r.data);serial=r.serial;
        }
    }
    g->recovered=bad?(serial?1:2):0;
}
static void loadGame(Game *g){
    serial=0;
    begin(g);
#ifdef __EMSCRIPTEN__
    strcpy(root,"/save");
#else
#ifdef TEST
    const char *home="build/test-home";
#else
    const char *home=getenv("HOME");
#endif
    if(!home||!*home||snprintf(root,sizeof root,"%s/Library/Application Support/Monster Garden",home)>=(int)sizeof root){
        g->error=SAVE_LOCKED;return;
    }
#endif
    for(int i=0;i<2;i++)snprintf(slots[i],sizeof slots[i],"%s/sprout%d.sav",root,i);
    loadSlots(g,slots);
    // Older builds can only write the original pair. Import only on first use.
    if(!serial&&!g->error&&!g->recovered){
        char legacy[2][4150];
        for(int i=0;i<2;i++)snprintf(legacy[i],sizeof legacy[i],"%s/bed%d.sav",root,i);
        loadSlots(g,legacy);
    }
    g->dirty=0;
}
static void storeGame(Game *g){
    static int cooldown;
    // An unseen slot might be newer. Only a fresh load can resolve that.
    if(!g->dirty||g->quit==2||g->exitPrompt||g->error==SAVE_LOCKED)return;
    if(!g->quit&&g->error&&cooldown){cooldown--;return;}
    cooldown=120;
    g->error=SAVE_RETRY;
    if(!SDL_CreateDirectory(root))return;
    Record r={2,serial+1,g->save,0};r.check=checksum(&r);
    char path[4180];snprintf(path,sizeof path,"%s/.plant-XXXXXX",root);
    int fd=mkstemp(path);if(fd<0)return;
    int ok=write(fd,&r,sizeof r)==sizeof r&&fsync(fd)==0;
    if(close(fd)!=0||!ok||rename(path,slots[r.serial%2])!=0){remove(path);return;}
    serial=r.serial;g->dirty=g->error=0;
}
static SDL_AudioStream *audio;
static int sounds;
static void sound(Game *g){
    if(!audio)return;
    if(g->muted){if(g->fx||SDL_GetAudioStreamQueued(audio))SDL_ClearAudioStream(audio);return;}
    if(!g->fx||SDL_GetAudioStreamQueued(audio)>4096)return;
    // Short, independently synthesized pops, swoops and rustles, no backing track.
    static const float start[]={370,230,880,640,164,580,510,255};
    static const float end[]={1050,510,210,1190,65,1360,740,151};
    int16_t pcm[3200];
    int k=(g->fx&WIN)?5:(g->fx&HURT)?4:0;
    while(!(g->fx&(1<<k)))k++;
    int n=k==5?3100:k==4?2200:k==7?550:1200;
    unsigned noise=17;
    float phase=0;
    for(int i=0;i<n;i++){
        float p=(float)i/n;
        phase+=(start[k]+(end[k]-start[k])*p)*6.283185f/24000;
        noise=noise*1664525u+1013904223u;
        float hiss=(int)(noise>>16)/32768.f-1;
        float env=fminf(1,p*22)*(1-p)*(1-p);
        pcm[i]=(sinf(phase)+(.13f+.45f*(k==2||k==4))*hiss)*env*(k==7?1700:5500);
    }
    if(SDL_PutAudioStreamData(audio,pcm,n*2))sounds++;
}
