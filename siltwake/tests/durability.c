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
}
