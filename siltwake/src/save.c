#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE // syncfs
#endif
#include "game.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef __EMSCRIPTEN__
#include <fcntl.h>
#include <unistd.h>

static int flushDisk(int fd) {
    int rc;
    do rc=fsync(fd); while (rc<0 && errno==EINTR);
    return rc==0;
}

static int flushDirectory(void) {
    int dir=open(getenv("XDG_DATA_HOME"),O_RDONLY|O_DIRECTORY);
    if (dir<0) return 0;
    int ok=flushDisk(dir);
#ifdef __linux__
    // Some card filesystems lack directory fsync. Flush this mount only
    // on unsupported operations. Never mask a real write error.
    if (!ok && (errno==EINVAL || errno==EOPNOTSUPP || errno==ENOSYS)) {
        int rc;
        do rc=syncfs(dir); while (rc<0 && errno==EINTR);
        ok=rc==0;
    }
#endif
    return close(dir)==0 && ok;
}
#endif

// Little-endian SWC1. Keep the two slots independent, including their
// checksums and sequence numbers. No layout or padding from Game on disk.
enum { MAGIC=0x31435753, FIELDS=22 };
static uint8_t bytes[W*H+4*(FIELDS+1)];
static uint32_t sequence;
static int slot, locked, damaged;

static int path(char *out,int index) {
#ifdef __EMSCRIPTEN__
    const char *dir="/save";
#else
    const char *dir=getenv("XDG_DATA_HOME");
    if (!dir || !*dir) return 0;
#endif
    return snprintf(out,1024,"%s/siltwake-%s",dir,
                    index==0 ? "0.sav" : index==1 ? "1.sav" : "write.tmp")<1024;
}

static uint32_t checksum(int n) {
    uint32_t hash=2166136261u;
    for (int i=0;i<n;i++) hash=(hash^bytes[i])*16777619u;
    return hash;
}

static void put(int offset,uint32_t v) {
    for (int i=0;i<4;i++) bytes[offset+i]=v>>(8*i);
}

static uint32_t get(int offset) {
    uint32_t v=0;
    for (int i=0;i<4;i++) v|=(uint32_t)bytes[offset+i]<<(8*i);
    return v;
}

int saveGame(const Game *g) {
    char dest[1024],tmp[1024];
    if (locked || sequence==UINT32_MAX || !path(dest,slot) || !path(tmp,2)) return 0;
    // A confirmed new expedition can replace invalid records. Never
    // override an I/O failure or an unfamiliar version, even on reset.
    if (g->saveNow==NEW_GAME) damaged=0;
    if (damaged) return 0;
    uint32_t fields[]={MAGIC,sequence+1,g->tick,g->seed,px(g),py(g),g->engines,g->valves,
        g->cooled,g->gear,g->mined,g->rescued,g->loot,g->tank,g->slain,g->checkpoint,
        g->trip.x,g->trip.y,g->ascent,g->mode==WON || g->ascent==reactor.y-30,
        g->dx+1,g->dy+1};
    _Static_assert(sizeof fields==FIELDS*4,"header size");
    for (int i=0;i<FIELDS;i++) put(4*i,fields[i]);
    int n=FIELDS*4;
    // 3 material bits, 5 length bits, optional extension for long spans.
    for (int y=0;y<H;y++) for (int x=0;x<W;) {
        int start=x,m=g->cell[y][x++];
        while (x<W && x-start<287 && g->cell[y][x]==m) x++;
        int len=x-start;
        bytes[n++]=m*32+(len<32 ? len-1 : 31);
        if (len>=32) bytes[n++]=len-32;
    }
    put(n,checksum(n));
    n+=4;
    if (remove(tmp) && errno!=ENOENT) return 0;
    FILE *f=fopen(tmp,"wb");
    if (!f) return 0;
    int ok=fwrite(bytes,1,n,f)==(size_t)n;
#ifndef __EMSCRIPTEN__
    if (ok) ok=fflush(f)==0 && flushDisk(fileno(f));
#endif
    if (fclose(f) || !ok || rename(tmp,dest)) return 0;
#ifndef __EMSCRIPTEN__
    // Retry this same slot on failure, keeping the last durable one intact.
    if (!flushDirectory()) return 0;
#endif
    slot^=1;
    sequence++;
    return 1;
}

// Decode into a scratch game so a damaged newer slot can't spoil its backup.
static int decode(Game *g,int n) {
    if (n<FIELDS*4+4 || get(0)!=MAGIC || checksum(n-4)!=get(n-4)) return 0;
    uint32_t v[FIELDS];
    for (int i=0;i<FIELDS;i++) v[i]=get(i*4);
    if (!v[1] || v[4]>=W || v[5]>=H || v[6]>7 || v[7]>3 || v[8]>1 ||
        v[9]>31 || v[10]>=1u<<VEINS || v[11]>=1u<<PEOPLE || v[12]>1 ||
        v[13]>CAPACITY || v[14]>=1u<<BEASTS || v[15]>3 || v[16]>=W || v[17]>=H ||
        v[18]>(unsigned)reactor.y-30 || v[19]>1 || v[20]>2 || v[21]>2 ||
        (v[20]==1 && v[21]==1) || ((v[18] || v[19]) && v[6]!=7) ||
        ((v[6]&2) && v[7]!=3) || ((v[6]&4) && !v[8])) return 0;
    dive(g);
    int pos=4*FIELDS;
    for (int y=0;y<H;y++) for (int x=0;x<W;) {
        if (pos>=n-4) return 0;
        int b=bytes[pos++],m=b>>5,len=(b&31)+1;
        if (len==32) {
            if (pos>=n-4) return 0;
            len+=bytes[pos++];
        }
        if (x+len>W || m>RIM) return 0;
        for (int j=0;j<len;j++,x++) {
            if ((g->cell[y][x]==RIM)!=(m==RIM)) return 0;
            g->cell[y][x]=m;
        }
    }
    if (pos!=n-4) return 0;
    // Early SWC1 maps let a vein replace two columns of the ruins tank.
    // Restore only the immutable wall, before finding a safe landing.
    for (int y=285;y<=291;y++) g->cell[y][456]=g->cell[y][457]=METAL;
    g->tick=v[2]; g->seed=v[3]; g->engines=v[6]; g->valves=v[7]; g->cooled=v[8];
    g->gear=v[9]; g->mined=v[10]; g->rescued=v[11]; g->loot=v[12];
    g->tank=v[13]; g->slain=v[14]; g->checkpoint=v[15]; g->trip=(Point){v[16],v[17]};
    g->ascent=v[18]; g->mode=v[19] ? WON : g->ascent ? RISING : PLAY;
    g->dx=(int)v[20]-1; g->dy=(int)v[21]-1;
    if (g->dx) g->facing=g->dx;
    if (gems(g)<0) return 0;
    relocate(g,(Point){v[4],v[5]});
    measure(g);
    return 1;
}

int loadGame(Game *g) {
    static Game candidate;
    dive(g);
    sequence=slot=locked=0;
    int bad=0;
    for (int i=0;i<2;i++) {
        char file[1024];
        if (!path(file,i)) { locked=1; continue; }
        FILE *f=fopen(file,"rb");
        if (!f) {
            if (errno!=ENOENT) locked=1;
            continue;
        }
        int n=fread(bytes,1,sizeof bytes,f);
        int extra=fgetc(f),error=ferror(f);
        if (fclose(f) || error) { locked=1; continue; }
        if (n>=4 && !memcmp(bytes,"SWC",3) && get(0)!=MAGIC) locked=1;
        if (extra!=EOF || !decode(&candidate,n)) { bad=1; continue; }
        if (get(4)>sequence) {
            sequence=get(4);
            slot=i^1;
            *g=candidate;
        }
    }
    damaged=bad && !sequence;
    g->saveError=locked || damaged;
    return sequence!=0;
}
