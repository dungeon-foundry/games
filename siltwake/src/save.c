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

// Little-endian SWCB, SWCC, SWCD, SWCF, SWCG, SWCH or SWCI. Keep the two slots independent, including their
// checksums and sequence numbers. No layout or padding from Game on disk.
enum { LEGACY_LAKES=ROWS*COLS, LEGACY_STOCK=9600 };
enum { SWCB=0x42435753, SWCC=0x43435753, SWCD=0x44435753, SWCF=0x46435753, SWCG=0x47435753, SWCH=0x48435753, SWCI=0x49435753 };
enum { BASE=12, FIELDS=BASE+2*LOGS+3*VENTS+3*SPRINGS+4*LEGACY_LAKES+5*RIVERS };
_Static_assert(RUBBLE<16,"cell materials must fit the save nibble");
enum { BURN_ROW=4+W/8 };
_Static_assert(W%8==0,"whole bytes per burn row");
static uint8_t bytes[W*H+4*(FIELDS+1)+2*H*BURN_ROW+(8+4+GRID*GRID)*PIECES+8];
static uint32_t sequence;
static int slot, locked, damaged;

static int knownFormat(uint32_t magic) {
    return magic==SWCB || magic==SWCC || magic==SWCD || magic==SWCF || magic==SWCG || magic==SWCH || magic==SWCI;
}

static int path(char *out,int index) {
#ifdef __EMSCRIPTEN__
    const char *dir="/save";
#else
    const char *dir=getenv("XDG_DATA_HOME");
    if (!dir || !*dir) return 0;
#endif
    return snprintf(out,1024,"%s/siltwake-v13-%s",dir,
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

static int storedSize(Piece p) {
    return p.kind==BUCKET ? p.state : p.kind==GATE && !p.state ? GRID*GRID : 0;
}

int saveGame(const Game *g) {
    char dest[1024],tmp[1024];
    if (locked || sequence==UINT32_MAX || !path(dest,slot) || !path(tmp,2)) return 0;
    // A confirmed new world can replace invalid records. Never
    // override an I/O failure or an unfamiliar version, even on reset.
    if (g->saveNow==NEW_GAME) damaged=0;
    if (damaged) return 0;
    uint32_t fields[FIELDS]={SWCH,sequence+1,g->tick,g->seed,px(g),py(g),g->world,
        g->material,g->trip.x,g->trip.y,g->dx+1,g->dy+1};
    // Older v11 readers only accept the original three selectors. For
    // extra tools keep Water as their fallback and split the uniform
    // top rim at the tool ID. Both encodings expand to identical cells.
    int firstRun=271;
    if (g->material!=WATER && g->material!=LAVA && g->material!=ROCK) {
        fields[7]=WATER;
        firstRun=g->material;
    }
    int k=BASE;
    for (int i=0;i<LOGS;i++) {
        fields[k++]=g->logs[i].x; fields[k++]=g->logs[i].y;
    }
    for (int i=0;i<VENTS;i++) {
        fields[k++]=g->vents[i].x; fields[k++]=g->vents[i].y; fields[k++]=g->vents[i].life;
    }
    for (int i=0;i<SPRINGS;i++) {
        fields[k++]=g->springs[i].x; fields[k++]=g->springs[i].y; fields[k++]=g->springs[i].left;
    }
    // Retired lake records are ignored by existing v11 readers. A marker
    // on the bottom rim distinguishes these sites from real legacy lakes.
    _Static_assert(3+VINES+FROST+MILLS<=LEGACY_LAKES,"site records must fit");
    fields[k+2]=H-1;
    fields[k+3]=g->nextFrost+1;
    int pos=k+4;
    for (int i=0;i<VINES+FROST;i++,pos+=4) {
        Site s=i<VINES ? g->vines[i] : g->frost[i-VINES];
        if (i<VINES && s.age>=EMBER && g->shallow[i]) {
            fields[pos]=2;
        }
        fields[pos+1]=s.x; fields[pos+2]=s.y; fields[pos+3]=s.age;
    }
    for (int i=0;i<MILLS;i++,pos+=4) {
        fields[pos+1]=g->mills[i].turn; fields[pos+2]=g->mills[i].light;
    }
    fields[pos+1]=g->home.x; fields[pos+2]=g->home.y;
    // Spare words in the final two site records keep the recall point
    // independent of the original map and grid origin.
    fields[pos+3]=g->landing.y; fields[pos+7]=g->landing.x;
    // Last spray focus occupies the final unused v11 lake record.
    fields[pos+5]=g->watered.x; fields[pos+6]=g->watered.y;
    k+=4*LEGACY_LAKES;
    for (int i=0;i<RIVERS;i++) {
        River r=g->rivers[i];
        fields[k++]=r.source.x; fields[k++]=r.source.y; fields[k++]=0; // retired reserve
        fields[k++]=r.drain.x; fields[k++]=r.drain.y;
    }
    for (int i=0;i<FIELDS;i++) put(4*i,fields[i]);
    int n=FIELDS*4;
    // 4 material bits, 4 length bits, optional extension for long spans.
    for (int y=0;y<H;y++) for (int x=0;x<W;) {
        int start=x,m=g->cell[y][x++];
        int limit=!y && !start ? firstRun : 271;
        // Split the two left rim cells to mark burning oil, including old queued drops.
        // On marked rows only sealed springs use the normal CRACK tile.
        if (!start && y>=2 && y<H-2 && memchr(g->cell[y],HOT_OIL,W)) limit=1;
        while (x<W && x-start<limit && g->cell[y][x]==m) x++;
        int len=x-start;
        // Rim exists only on the border. Reuse its code inside the
        // cave for gas that must burst even if its heat source is gone.
        if (m==BUILT) m=AIR;
        if (m==EARTH) m=ROCK;
        if (m==PRIMED) m=RIM;
        if (m==HOT_OIL) m=CRACK;
        bytes[n++]=m*16+(len<16 ? len-1 : 15);
        if (len>=16) bytes[n++]=len-16;
    }
    // Optional rows after the grid, covered by the same slot checksum.
    static const uint8_t empty[W/8];
    for (int y=0;y<H;y++) if (memcmp(g->burned[y],empty,sizeof empty)) {
        put(n,y);
        memcpy(bytes+n+4,g->burned[y],sizeof empty);
        n+=BURN_ROW;
    }
    // Earth shares the rock nibble. A second range of optional row
    // numbers marks only sprayed cells. Never infer them in old worlds.
    for (int y=2;y<H-2;y++) if (memchr(g->cell[y],EARTH,W)) {
        put(n,H+y);
        memset(bytes+n+4,0,W/8);
        for (int x=2;x<W-2;x++) if (g->cell[y][x]==EARTH)
            bytes[n+4+x/8]|=1u<<(x%8);
        n+=BURN_ROW;
    }
    // SWCH and later always record the valves, even after the last device is
    // removed. Older readers lock writes on the unfamiliar header.
    for (int i=0;i<g->count;i++) {
        Piece p=g->pieces[i];
        Motion m=p.motion;
        if (p.kind==WOOD && (m.pitch || m.spin || m.drift || m.fall)) {
            // Share the bounded contents section. A moving plank cannot
            // also hold gate or bucket contents. Old readers lock writes.
            put(0,SWCI);
            put(n,2*H+i);
            put(n+4,(uint16_t)m.u | ((uint32_t)(uint16_t)m.v<<16));
            bytes[n+8]=m.pitch; bytes[n+9]=m.spin;
            bytes[n+10]=m.drift; bytes[n+11]=m.fall;
            n+=12;
            continue;
        }
        int size=storedSize(p);
        const uint8_t *drops=g->contents[i].cell;
        int j=0;
        while (j<size && drops[j]==(p.kind==BUCKET ? WATER : AIR)) j++;
        if (j==size) continue;
        put(n,2*H+i);
        memcpy(bytes+n+4,drops,size);
        n+=4+size;
    }
    unsigned switches=0;
    for (int i=0;i<VALVES;i++) switches|=g->off[i]<<i;
    put(n,switches);
    n+=4;
    for (int i=0;i<g->count;i++) {
        Piece p=g->pieces[i];
        put(n,p.x | ((uint32_t)p.y<<16));
        bytes[n+4]=p.kind; bytes[n+5]=p.state;
        bytes[n+6]=p.turn; bytes[n+7]=p.light;
        n+=8;
    }
    put(n,g->count);
    n+=4;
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
    if (n<FIELDS*4+4 || !knownFormat(get(0)) || checksum(n-4)!=get(n-4)) return 0;
    uint32_t v[FIELDS];
    for (int i=0;i<FIELDS;i++) v[i]=get(i*4);
    if (!v[1] || v[4]>=W || v[5]>=H || v[8]>=W || v[9]>=H ||
        v[10]>2 || v[11]>2 || (v[10]==1 && v[11]==1)) return 0;
    if (v[7]!=WATER && v[7]!=LAVA && v[7]!=ROCK) return 0;
    memset(g,0,sizeof *g);
    int k=BASE;
    for (int i=0;i<LOGS;i++,k+=2) {
        if (!v[k] && !v[k+1]) continue;
        if (v[k]<HALF_LOG+2 || v[k]>=W-HALF_LOG-2 || v[k+1]<2 || v[k+1]>=H-2) return 0;
        g->logs[i]=(Point){v[k],v[k+1]};
    }
    for (int i=0;i<VENTS;i++,k+=3) {
        if (!v[k+2]) continue;
        if (v[k]<2 || v[k]>=W-2 || v[k+1]<2 || v[k+1]>=H-2 || v[k+2]>STEAM) return 0;
        g->vents[i]=(Vent){v[k],v[k+1],v[k+2]};
    }
    for (int i=0;i<SPRINGS;i++,k+=3) {
        if (!v[k] && !v[k+2]) continue; // Empty springs still locate their wheels.
        if (v[k]<3 || v[k]>=W-3 || v[k+1]<2 || v[k+1]>=H-3 || v[k+2]>SEALED+DRIPS) return 0;
        g->springs[i]=(Spring){v[k],v[k+1],v[k+2]};
    }
    g->home=(Point){85,60}; // Original v11 landing.
    if (!v[k] && !v[k+1] && v[k+2]==H-1 && v[k+3]) {
        if (v[k+3]>FROST) return 0;
        g->nextFrost=v[k+3]-1;
        int pos=k+4;
        for (int i=0;i<VINES+FROST;i++,pos+=4) {
            unsigned x=v[pos+1],y=v[pos+2],age=v[pos+3];
            if (x && (x<2 || x>=W-2 || y<2 || y>=H-2)) return 0;
            if (age>(i<VINES ? BURNED-1 : CRACK_TICKS)) return 0;
            Site *s=i<VINES ? &g->vines[i] : &g->frost[i-VINES];
            if (i<VINES && v[pos]==1) {
                // Earlier v11 saves recorded recently burned wet roots.
                if (!x || !age || age>GROWTH) return 0;
                g->shallow[i]=1;
                age=BURNED;
            } else if (i<VINES && v[pos]==2) {
                if (!x || age<EMBER) return 0;
                g->shallow[i]=1;
            }
            *s=(Site){x,y,age};
        }
        for (int i=0;i<MILLS;i++,pos+=4) {
            if (v[pos+1]>=64 || v[pos+2]>GLOW) return 0;
            g->mills[i]=(Mill){v[pos+1],v[pos+2]};
        }
        if (v[pos+1]) {
            if (v[pos+1]<4 || v[pos+1]>W-5 || v[pos+2]<5 || v[pos+2]>H-6) return 0;
            g->home=(Point){v[pos+1],v[pos+2]};
        }
        if (v[pos+3] || v[pos+7]) {
            if (v[pos+7]<4 || v[pos+7]>W-5 || v[pos+3]<5 || v[pos+3]>H-6) return 0;
            g->landing=(Point){v[pos+7],v[pos+3]};
        }
        g->watered=(Point){v[pos+5],v[pos+6]};
    }
    // Validate old records without restoring their hidden water.
    for (int i=0;i<LEGACY_LAKES;i++,k+=4) {
        if (v[k]>v[k+1] || v[k+1]>=W || v[k+2]>=H || v[k+3]>9*DX*DY) return 0;
    }
    for (int i=0;i<RIVERS;i++,k+=5) {
        if (!v[k]) continue;
        if (v[k]<3 || v[k]>=W-3 || v[k+1]<2 || v[k+1]>=H-2 || v[k+2]>LEGACY_STOCK) return 0;
        int removed=v[0]>=SWCH && !v[k+3] && !v[k+4];
        if (!removed && (i ? v[k+3]!=2 || v[k+4]<10 || v[k+4]>=H-10 :
                v[k+4]!=H-3 || v[k+3]<10 || v[k+3]>=W-10)) return 0;
        g->rivers[i]=(River){{v[k],v[k+1]},{v[k+3],v[k+4]},0};
    }
    int pos=4*FIELDS,queued=0;
    for (int y=0;y<H;y++) for (int x=0;x<W;) {
        if (pos>=n-4) return 0;
        int b=bytes[pos++],m=b>>4,len=(b&15)+1;
        if (len==16) {
            if (pos>=n-4) return 0;
            len+=bytes[pos++];
        }
        if (x+len>W) return 0;
        if (!x) queued=y>=2 && y<H-2 && len==1;
        if (queued && m==CRACK) m=HOT_OIL;
        for (int j=0;j<len;j++,x++) {
            int border=x<2 || x>=W-2 || y<2 || y>=H-2;
            if (border && m!=RIM) return 0;
            g->cell[y][x]=!border && m==RIM ? PRIMED : m;
        }
    }
    int end=n-4,count=0;
    if (v[0]>=SWCF) {
        if (end-pos<4 || get(end-4)>PIECES) return 0;
        count=get(end-4);
        end-=4+8*count;
        if (end<pos || (!count && v[0]<SWCH)) return 0;
    }
    int pieces=end;
    if (v[0]>=SWCH) {
        if (end-pos<4 || get(end-4)>=(1u<<VALVES)) return 0;
        end-=4;
        for (int i=0;i<VALVES;i++) g->off[i]=(get(end)>>i)&1;
    } else {
        // Old maps have no surface drains. Never flood a player's build
        // or place new devices on top of it during migration.
        g->off[WATER_HEAD]=g->off[VOLCANO]=1;
    }
    int last=-1;
    while (pos<end) {
        if (end-pos<4) return 0;
        if (v[0]>=SWCH && get(pos)>=2*H) break;
        if (end-pos<BURN_ROW || get(pos)>=(v[0]>=SWCD ? 2*H : H)) return 0;
        int y=get(pos);
        if (y<=last) return 0;
        last=y;
        if (y<H) memcpy(g->burned[y],bytes+pos+4,sizeof g->burned[y]);
        else for (int x=0;x<W;x++) if (bytes[pos+4+x/8]&(1u<<(x%8))) {
            if (g->cell[y-H][x]!=ROCK) return 0;
            g->cell[y-H][x]=EARTH;
        }
        pos+=BURN_ROW;
    }
    for (int i=0;i<count;i++,pieces+=8) {
        uint32_t xy=get(pieces);
        Piece p={xy&65535,xy>>16,bytes[pieces+4],bytes[pieces+5],bytes[pieces+6],.light=bytes[pieces+7]};
        int payload=end-pos>=4 && get(pos)==(unsigned)(2*H+i);
        if (payload && p.kind==WOOD) {
            if (v[0]!=SWCI || end-pos<12) return 0;
            uint32_t uv=get(pos+4);
            Motion m={(int16_t)uv,(int16_t)(uv>>16),(int8_t)bytes[pos+8],(int8_t)bytes[pos+9],
                      (int8_t)bytes[pos+10],(int8_t)bytes[pos+11]};
            if (abs(m.pitch)>MAX_PITCH || abs(m.spin)>60 || abs(m.drift)>96 ||
                m.fall< -96 || m.fall>96 || abs(m.u)>W+H || abs(m.v)>W+H ||
                (!m.pitch && (m.u || m.v))) return 0;
            p.motion=m;
            pos+=12;
            payload=0;
        }
        if (!restorePiece(g,p)) return 0;
        if (!payload) continue;
        int size=storedSize(p);
        if (!size || end-pos<4+size) return 0;
        for (int j=0;j<size;j++) {
            int m=bytes[pos+4+j];
            if (!liquid(m) && !(p.kind==GATE && m==AIR)) return 0;
            g->contents[i].cell[j]=m;
        }
        pos+=4+size;
    }
    if (pos!=end) return 0;
    restorePlants(g);
    for (int i=0;i<SPRINGS;i++) {
        Spring s=g->springs[i];
        if (s.left>FALL && g->cell[s.y][s.x]==HOT_OIL) g->cell[s.y][s.x]=CRACK;
    }
    for (int y=0;y<H;y++) { g->left[y]=2; g->right[y]=W-3; }
    g->tick=v[2]; g->seed=v[3]; g->world=v[6];
    g->material=v[7];
    int firstRun=1+(bytes[FIELDS*4]&15);
    for (int i=0;i<MATERIALS;i++) if (firstRun==loadout[i]) g->material=firstRun;
    g->trip=(Point){v[8],v[9]};
    g->dx=(int)v[10]-1; g->dy=(int)v[11]-1;
    g->facing=g->dx ? g->dx : 1;
    relocate(g,(Point){v[4],v[5]});
    return clear(g,px(g),py(g));
}

int loadGame(Game *g) {
    static Game candidate;
    int bad=0;
    sequence=slot=locked=0;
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
        if (n>=4 && !memcmp(bytes,"SWC",3) && !knownFormat(get(0))) locked=1;
        if (extra!=EOF || !decode(&candidate,n)) { bad=1; continue; }
        if (get(4)>sequence) {
            sequence=get(4);
            slot=i^1;
            *g=candidate;
        }
    }
    damaged=bad && !sequence;
    if (!sequence) {
        newWorld(g);
        g->saveNow=0;
    }
    g->saveError=locked || damaged;
    return sequence!=0;
}
