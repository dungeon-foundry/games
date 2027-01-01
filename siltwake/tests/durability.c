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
    assert(!loadGame(&game));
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
    assert(save(14) && get(0)==SWCC);
    n+=H*BURN_ROW;
    assert(decode(&old,n) && !memcmp(old.burned,game.burned,sizeof game.burned));
    put(n-4-BURN_ROW,H);
    put(n-4,checksum(n-4));
    assert(!decode(&old,n));
    assert(loadGame(&game) && game.tick==14 && !game.saveError);
    // Fill every possible Earth row alongside the full burn map. Even
    // a correctly checksummed mask must never replace a non-rock cell.
    for (int y=2;y<H-2;y++) game.cell[y][3]=EARTH;
    assert(save(15) && get(0)==SWCD);
    assert(path(latest,slot^1));
    f=fopen(latest,"rb");
    assert(f);
    n=fread(bytes,1,sizeof bytes,f);
    assert(!fclose(f) && decode(&old,n));
    assert(!memcmp(old.cell,game.cell,sizeof old.cell));
    assert(!memcmp(old.burned,game.burned,sizeof old.burned));
    bytes[n-BURN_ROW]|=1; // x=0 belongs to the rim.
    put(n-4,checksum(n-4));
    assert(!decode(&old,n));
    puts("PASS full Earth and burn maps, malformed Earth mask");
    // Append two devices to a full Earth and burn map. Reject duplicates,
    // invalid state and over-capacity records even with a matching checksum.
    assert(restorePiece(&game,(Piece){.x=300,.y=300,.kind=LAMP}));
    assert(restorePiece(&game,(Piece){.x=320,.y=300,.kind=GATE,.state=1}));
    assert(save(16) && get(0)==SWCF);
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
    puts("PASS SWCF with Earth and burns, overlapping devices, bad gate state and capacity");
    game.mode=BUILD;
    game.cursor=(Point){400,300};
    game.tool=SPLITTER;
    step(&game,FIRE,FIRE);
    assert(save(17) && get(0)==SWCG);
    assert(loadGame(&game) && game.count==3 && wideTray(game.pieces[2]));
    puts("PASS wide header with readable SWCF sibling");
    assert(path(latest,slot^1));
    f=fopen(latest,"r+b");
    assert(f && fwrite("SWCH",1,4,f)==4 && !fclose(f));
    assert(loadGame(&game) && game.tick==16 && game.saveError && !save(18));
    puts("PASS dormant v11 root, full burn map, malformed row and newer slot lock");
}
