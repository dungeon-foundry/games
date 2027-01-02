// Run only in the disposable directory created by run.sh. Stop the writer
// process at commit boundaries without interrupting the host or SDL.
#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

enum { BEFORE_FILE=1, AFTER_FILE, BEFORE_DIR, AFTER_DIR };
static int stop, fail, interrupt, synced;

static int probeSync(int fd) {
    struct stat st;
    assert(!fstat(fd,&st));
    int phase=S_ISDIR(st.st_mode) ? BEFORE_DIR : BEFORE_FILE;
    assert(phase==synced+1);
    if (stop==phase) _exit(phase);
    if (interrupt) { interrupt=0; errno=EINTR; return -1; }
    if (fail==phase) { errno=EIO; return -1; }
    assert(!fsync(fd));
    synced=phase+1;
    if (stop==synced) _exit(synced);
    return 0;
}

#define fsync probeSync
#include "../src/save.c"
#undef fsync

static Game game;
static int save(unsigned tick) {
    game.tick=tick;
    synced=0;
    int ok=saveGame(&game);
    if (ok) assert(synced==AFTER_DIR);
    return ok;
}

int main(void) {
    const char *root=getenv("XDG_DATA_HOME");
    if (!root || !strstr(root,"/build/siltwake/saves.")) return 1;
    assert(!loadGame(&game) && game.count==51);
    // A valid checksum must not let an invalid motion record replace
    // the older, stationary deck. Keep the two real slot readers in use.
    assert(save(0) && get(0)==SWCH);
    game.pieces[43].motion.drift=12;
    assert(save(1) && get(0)==SWCI);
    char moving[1024];
    struct stat st;
    assert(path(moving,slot^1) && !stat(moving,&st));
    int record=st.st_size-12-8*game.count-12;
    assert(get(record)==2*H+43 && bytes[record+10]==12);
    bytes[record+8]=MAX_PITCH+1;
    put(st.st_size-4,checksum(st.st_size-4));
    FILE *bad=fopen(moving,"wb");
    assert(bad && fwrite(bytes,1,st.st_size,bad)==(size_t)st.st_size && !fclose(bad));
    assert(loadGame(&game) && !game.tick && !game.pieces[43].motion.drift);
    puts("PASS invalid SWCI pitch with valid checksum falls back to SWCH");
    for (int y=0;y<H;y++) for (int x=0;x<W;x++)
        if (game.cell[y][x]==BUILT) game.cell[y][x]=AIR;
    game.count=0; // Exercise the earlier device-free headers.
    game.cell[204][310]=ROCK;
    game.cell[203][310]=AIR;
    game.cell[202][310]=AIR;
    assert(save(1) && save(2));
    for (stop=BEFORE_FILE;stop<=AFTER_DIR;stop++) {
        unsigned previous=game.tick;
        pid_t child=fork();
        assert(child>=0);
        if (!child) { save(previous+1); _exit(99); }
        int status;
        assert(waitpid(child,&status,0)==child && WIFEXITED(status) && WEXITSTATUS(status)==stop);
        assert(loadGame(&game));
        assert(game.tick==previous+(stop>=BEFORE_DIR));
    }
    stop=0;
    fail=BEFORE_FILE;
    assert(!save(10) && loadGame(&game) && game.tick==4);
    fail=BEFORE_DIR;
    assert(!save(11) && !save(12));
    fail=0; interrupt=1;
    assert(save(13) && !interrupt);
    // Losing the retry must still leave the last confirmed generation.
    char latest[1024];
    assert(path(latest,slot^1) && !remove(latest));
    assert(loadGame(&game) && game.tick==4);
    puts("PASS interrupted writes, sync failures, retry and durable fallback");

    // Earlier v11 saves left the retired lake records empty. Keep the
    // original terrain and do not insert starter features on reload.
    static Game old;
    assert(path(latest,slot^1));
    FILE *f=fopen(latest,"rb");
    assert(f);
    int n=fread(bytes,1,sizeof bytes,f);
    assert(!fclose(f) && n>4*FIELDS);
    n-=8; // No valve word or device count in SWCB.
    put(0,SWCB);
    memset(bytes+4*(FIELDS-5*RIVERS-4*LEGACY_LAKES),0,16*LEGACY_LAKES);
    put(n-4,checksum(n-4));
    assert(decode(&old,n) && !memcmp(game.cell,old.cell,sizeof old.cell));
    assert(old.home.x==85 && old.home.y==60 && px(&old)==px(&game) && py(&old)==py(&game));
    assert(!old.vines[0].x && !old.frost[0].x && !old.nextFrost);
    puts("PASS earlier v11 terrain and empty site records");

    // A former dormant root is a known burn even in a pre-map slot.
    int sites=4*(FIELDS-5*RIVERS-4*LEGACY_LAKES);
    put(sites+8,H-1); put(sites+12,1);
    assert(get(0)==SWCB);
    put(sites+16,1); put(sites+20,310); put(sites+24,202); put(sites+28,GROWTH);
    put(sites+36,310); put(sites+40,203);
    // An empty slot has no coordinates to look up, even with stale age.
    put(sites+56,H-1); put(sites+60,EMBER);
    put(n-4,checksum(n-4));
    assert(decode(&old,n) && !old.vines[0].x && old.burned[202][310/8]==(1u<<(310%8)));
    assert(!old.vines[1].x && old.burned[203][310/8]==(1u<<(310%8)));

    // Every row can carry burns without consuming a live site. A bad
    // row index must fail even when the enclosing checksum is valid.
    memset(game.burned,0x55,sizeof game.burned);
    assert(save(14) && get(0)==SWCH);
    n+=H*BURN_ROW+8;
    assert(decode(&old,n) && !memcmp(old.burned,game.burned,sizeof game.burned));
    put(n-12-BURN_ROW,H);
    put(n-4,checksum(n-4));
    assert(!decode(&old,n));
    assert(loadGame(&game) && game.tick==14 && !game.saveError);
    // Fill every possible Earth row alongside the full burn map. Even
    // a correctly checksummed mask must never replace a non-rock cell.
    for (int y=2;y<H-2;y++) game.cell[y][3]=EARTH;
    assert(save(15) && get(0)==SWCH);
    assert(path(latest,slot^1));
    f=fopen(latest,"rb");
    assert(f);
    n=fread(bytes,1,sizeof bytes,f);
    assert(!fclose(f) && decode(&old,n));
    assert(!memcmp(old.cell,game.cell,sizeof old.cell));
    assert(!memcmp(old.burned,game.burned,sizeof old.burned));
    bytes[n-8-BURN_ROW]|=1; // x=0 belongs to the rim.
    put(n-4,checksum(n-4));
    assert(!decode(&old,n));
    puts("PASS full Earth and burn maps, malformed Earth mask");
    // Append two devices to a full Earth and burn map. Reject duplicates,
    // invalid state and over-capacity records even with a matching checksum.
    // The SWCF fixture below turns this lamp into a bucket. Its three
    // tray rows must be clear regardless of the generated terrain.
    for (int y=299;y<=301;y++) memset(&game.cell[y][300-HALF],AIR,GRID);
    assert(restorePiece(&game,(Piece){.x=300,.y=300,.kind=LAMP}));
    assert(restorePiece(&game,(Piece){.x=320,.y=300,.kind=GATE,.state=1}));
    assert(save(16) && get(0)==SWCH);
    assert(path(latest,slot^1));
    f=fopen(latest,"rb");
    assert(f);
    n=fread(bytes,1,sizeof bytes,f);
    assert(!fclose(f) && decode(&old,n) && old.count==2);
    assert(!memcmp(old.cell,game.cell,sizeof old.cell));
    assert(!memcmp(old.burned,game.burned,sizeof old.burned));
    put(n-16,get(n-24));
    put(n-4,checksum(n-4));
    assert(!decode(&old,n));
    put(n-16,320+(300<<16));
    bytes[n-11]=2;
    put(n-4,checksum(n-4));
    assert(!decode(&old,n));
    bytes[n-11]=1;
    put(n-8,PIECES+1);
    put(n-4,checksum(n-4));
    assert(!decode(&old,n));
    puts("PASS SWCH with Earth and burns, overlapping devices, bad gate state and capacity");
    game.mode=BUILD;
    game.cursor=(Point){400,300};
    game.tool=SPLITTER;
    step(&game,FIRE,FIRE);
    assert(save(17) && get(0)==SWCH);
    assert(loadGame(&game) && game.count==3 && wideTray(game.pieces[2]));
    // Make a pre-valve slot with a wide tray. Preserve all builds and
    // pause only surface outlets, even with no old river stock left.
    assert(path(latest,slot^1));
    f=fopen(latest,"rb");
    assert(f);
    n=fread(bytes,1,sizeof bytes,f);
    assert(!fclose(f));
    assert(decode(&old,n) && !old.off[WATER_HEAD] && !old.off[VOLCANO]);
    put(0,SWCG);
    memmove(bytes+n-36,bytes+n-32,28);
    n-=4;
    put(n-4,checksum(n-4));
    assert(decode(&old,n) && old.count==3 && !memcmp(game.pieces,old.pieces,sizeof game.pieces));
    assert(old.off[WATER_HEAD] && old.off[VOLCANO] && !old.off[RIVER_HEAD] && !old.off[RIVER_HEAD+1]);
    puts("PASS legacy wide tray, builds intact, both surface valves paused");
    // A compact tray and a partly tipped bucket in SWCF carry no
    // material payload. Each of the remaining drops must be water.
    put(0,SWCF);
    bytes[n-9]=0;
    bytes[n-28]=BUCKET;
    bytes[n-27]=15;
    bytes[n-26]=1;
    put(n-4,checksum(n-4));
    assert(decode(&old,n) && old.count==3 && !wideTray(old.pieces[2]));
    assert(old.pieces[0].kind==BUCKET && old.pieces[0].state==15 && old.pieces[0].turn);
    for (int j=0;j<15;j++) assert(old.contents[0].cell[j]==WATER);

    // All slots can hold flooded gates, even alongside both full maps.
    // Recompute checksums to exercise the record validation itself.
    game.count=0;
    for (int i=0;i<PIECES;i++) {
        int x=20+i%144*GRID,y=200+i/144*GRID;
        for (int j=-HALF;j<=HALF;j++) memset(game.cell[y+j]+x-HALF,AIR,GRID);
        assert(restorePiece(&game,(Piece){.x=x,.y=y,.kind=GATE}));
        for (int j=0;j<GRID*GRID;j++) game.contents[i].cell[j]=(int[]){LAVA,OIL,WATER,HOT_OIL}[j%4];
    }
    assert(save(18) && loadGame(&old) && old.count==PIECES);
    assert(!memcmp(game.contents,old.contents,sizeof game.contents));
    assert(path(latest,slot^1));
    f=fopen(latest,"rb");
    assert(f);
    n=fread(bytes,1,sizeof bytes,f);
    assert(!fclose(f) && decode(&old,n));
    int flags=n-12-8*PIECES;
    bytes[flags-1]=GAS;
    put(n-4,checksum(n-4));
    assert(!decode(&old,n));
    bytes[flags-1]=LAVA;
    put(flags,1u<<VALVES);
    put(n-4,checksum(n-4));
    assert(!decode(&old,n));
    puts("PASS 2304 flooded gates, invalid contents and valve mask, legacy water bucket");
    assert(path(latest,slot^1));
    f=fopen(latest,"r+b");
    assert(f && fwrite("SWCJ",1,4,f)==4 && !fclose(f));
    assert(loadGame(&game) && game.tick==17 && game.saveError && !save(19));
    puts("PASS dormant v11 root, full burn map, malformed row and newer slot lock");
}
