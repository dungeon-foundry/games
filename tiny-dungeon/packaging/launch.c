#include <mach-o/dyld.h>
#include <limits.h>
#include <libgen.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    char executable[PATH_MAX], save[PATH_MAX];
    uint32_t length = sizeof executable;
    if (_NSGetExecutablePath(executable, &length) ||
        chdir(dirname(executable)) || chdir("../Resources")) return 1;
    const char *target = getenv("TINY_DUNGEON_SAVE");
    if (!target) {
        const char *home = getenv("HOME");
        if (!home || snprintf(save,sizeof save,"%s/Library/Application Support/Tiny Dungeon",home) >= sizeof save) return 1;
        target = save;
        setenv("TINY_DUNGEON_SAVE",target,1);
    }
    // A read-only disk still permits a session. The game reports save failures.
    mkdir(target,0700);
    execl("../MacOS/luajit","Tiny Dungeon","game/mac.lua",(char *)NULL);
    return 1;
}
