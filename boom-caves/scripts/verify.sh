#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/tmp evidence
export TMPDIR="$PWD/build/tmp"
root=$(mktemp -d "$PWD/build/Unpack check.XXXXXX")
cd "$root"
archive="../../dist/Boom-Caves-1.1.2-macOS-$(uname -m).zip"
unzip -tq "$archive"
unzip -qq "$archive"
cmp README.md ../../README.md
cmp NOTES.md ../../NOTES.md
cmp LICENSE ../../LICENSE
app="Boom Caves.app"
bin="$app/Contents/MacOS/BoomCaves"
lib="$app/Contents/Frameworks/libSDL3.0.dylib"
codesign --verify --deep --strict "$app"
test -x "$bin"
cmp LICENSE "$app/Contents/Resources/LICENSE"
test -s "$app/Contents/Resources/SDL3-LICENSE.txt"
otool -L "$bin" "$lib" > deps.log
if grep -E '^[[:space:]]+/' deps.log | grep -Ev '^[[:space:]]+/(usr/lib|System/Library)/'; then exit 1; fi
grep -q '@executable_path/../Frameworks/libSDL3.0.dylib' deps.log
mkdir "working space" "isolated saves"
# Run without any inherited loader, SDL or shell configuration. SDL turns
# SIGTERM into a normal quit event. A saved state and a clean return prove it ran.
python3 - <<'PY'
from pathlib import Path
import subprocess as sp,time,tempfile
base=Path.cwd()
saves=base/'isolated saves'
cmd=['/usr/bin/sandbox-exec','-p','(version 1)(allow default)(deny network*)',
     '/usr/bin/env','DYLD_PRINT_LIBRARIES=1',str(base/'Boom Caves.app/Contents/MacOS/BoomCaves')]
env=dict(SDL_VIDEO_DRIVER="dummy",SDL_AUDIO_DRIVER="dummy",SDL_RENDER_DRIVER="software",BOOM_CAVES_SAVE=str(saves),HOME=str(base),TMPDIR=str(base))
for i in range(2):
    log=tempfile.TemporaryFile(dir=base)
    run=sp.Popen(cmd,cwd=base/'working space',env=env,stderr=log,stdout=sp.DEVNULL)
    try:
        time.sleep(1.2)
        assert run.poll() is None
        run.terminate()
        run.wait(timeout=6)
        log.seek(0)
        errors=log.read().decode()
        log.close()
        assert run.returncode==0,(run.returncode,errors[-300:])
        local=str(base/'Boom Caves.app/Contents/Frameworks/libSDL3.0.dylib')
        assert local in errors,errors[-300:]
        versions=[int(p.read_text().split()[2]) for p in saves.glob('*.sav')]
        assert versions and max(versions)>=2+i,versions
        print("Extracted app, isolated cold launch" if not i else "Resume from same isolated folder", "OK. Network denied. Bundled SDL verified by dyld. Clean SDL quit. Save generation",max(versions))
    finally:
        if run.poll() is None:run.kill();run.wait()
assert not list((base/'working space').iterdir())
PY
diff -r "../../dist/$app" "$app"
cat deps.log
