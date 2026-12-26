# Pocket Digger 1.1.2

Unzip **dist/Pocket-Digger-1.1.2-arm64-macOS.zip**, double-click **Pocket Digger 1.1.2.app**, and press Space. The same app is in **dist/** after packaging. Open the map with X and press Space to reveal clues. See [PLAY.md](PLAY.md) for all controls, progression, saves, recovery and removal.

## Standalone build

Copy **src/**, **tests/**, **packaging/**, **build.sh**, **package.sh**, **PLAY.md**, **README.md**, [SDL3-LICENSE.txt](SDL3-LICENSE.txt) and **.gitignore** into a writable folder. No repository, network or account is required. This is an offline C11 game with its own 640 × 480 artwork, characters, puzzles, tiny lettering and synthesized effects. No music, imported game assets, personal data or network services are used.

The arm64 executable and bundled SDL3 library both declare **macOS 26.0** as their minimum. Packaging reads their Mach-O deployment targets with vtool and records the higher one in LSMinimumSystemVersion before signing. The extraction test checks both independently with otool.

On Apple silicon the build uses Apple clang, SDL3 3.4 or newer for PNG output, and pkg-config. An explicit SDL_PREFIX can instead provide include/SDL3 and lib/libSDL3.0.dylib. The packaged library here is SDL 3.4.22. For another version, set SDL_LICENSE to its matching license file. Packaging uses the local macOS icon, load path, signing, plist and ZIP tools. Python 3 is used only for the extracted-app test.

```sh
./build.sh
./package.sh
./tests/unpack.sh
```

The development executable is **build/pocket**. Packaging builds a fresh bundle, embeds the SDL library and notice, adjusts the load ID and reference, ad hoc signs both components and verifies the result. A signature warning from install_name_tool is expected before re-signing. This is a local build without notarization. SDL is distributed under its [zlib notice](SDL3-LICENSE.txt). No separate license grant is supplied for the original game.

## Design

The initial hatch was reachable in about 12 simulated minutes. More than nine minutes of the old full collection came from optional night digs. The new route keeps the two-of-three rule, then adds a 36-dig migration after Sky Nest. Each region introduces or combines decisions about water, switchable bridges, mirrors, carrying chicks and relighting lamps. A successful delivery changes the cave. The last lift from Sunrise leads the flock home. Optional nights and fossils dress up the rescued pals. Digging reveals buried pockets, and choosing a cracked wall seals its partner until a restart. The map can reveal the clues immediately.

SDL handles surfaces, events, physical scancodes, gamepad mappings, audio, timing, paths and PNGs. The game remembers one turn during swing recovery because the previous implementation allowed a complete move for each rapid press. Save records carry their own format, size check and checksum. The SDL preference directory stays fixed across moves. The bundle-parent setting locates adjacent legacy saves. Current flight checkpoints in any known location take precedence over older versions. The game imports legacy saves only if no intact flight checkpoint exists. Back up before upgrading and avoid downgrading. A unique temporary file and same-directory rename keep a partially written checkpoint out of the rotation. The game can keep running after an error.

## Verification

Run the scripts separately. Each uses dummy drivers and disposable profiles under **build/**. The app, ZIP, temporary homes, evidence and logs are ignored. The normal game never runs the route planner.

```sh
./tests/check.sh
./tests/routes.sh
./tests/run.sh fast 2011
./tests/run.sh all
./tests/run.sh paced
./tests/realtime.sh > evidence/realtime.log
./tests/source-copy.sh
```

- **check.sh** covers movement, input buffering, guide, map, pause, controls, sound, restart, focus, saves across processes, mixed and reordered backups, legacy import, unreadable files, corruption, protected versions, failed close, retry and explicit unsaved exit.
- **routes.sh** runs three alternative branch orders with restarts, checks progression locks and returns from flight to mining.
- **run.sh** follows authored landmarks and uses breadth-first search on the tile map with flame, mirror and switch state. It sends SDL key and button events, holds straight runs and releases at turns. It never grants items or moves the player directly. Fast mode skips rendering, uses the drill on straight stretches, and chooses nearby deliveries. The four digits indicate which branch to skip per row, numbered from zero. All mode visits every dig. Paced mode generates **evidence/route.txt** and screenshots. It uses ordinary directional movement and takes the second and third branches per row.
- **realtime.sh** extracts the versioned ZIP, verifies the signature and byte comparison, then feeds the recorded inputs to the actual packaged executable through standard input. Run paced mode first and keep its trace unchanged during replay. The offscreen entry point requires dummy audio and video and an explicit save directory. It only accepts key and button input. The output includes the isolated profile, hashes, transitions, active seconds, elapsed time, maximum frame work and gaps between presentations. Only field movement, swing recovery and lift input count as active. Map reading, travel menus, celebrations and pauses do not.
- **unpack.sh** checks the archive, version, license, loader, signing and bundled dependencies. The extracted executable handles a blocked checkpoint, retry, pause, resume, exit and relocation under an isolated profile. **source-copy.sh** starts with a fresh source-only tree in a parent folder containing spaces, then builds, exercises, packages and verifies it.

### Automated route timings

These are simulated active times at 60 updates per second, rounded to the nearest second. The fast route is the quickest tested combination. No optimality or human playtime is implied.

| Route | Hatch | Sky Crown | Sunrise |
| --- | ---: | ---: | ---: |
| Normal, 73 main digs | 11:55 | 12:41 | 31:21 |
| Drill and nearby deliveries, 73 main digs | 7:53 | 8:39 | 24:43 |
| Complete collection, 101 digs | 21:44 | 23:57 | 49:31 |

The full route also takes four extra branches, all 12 night digs and every rescue and fossil. Incidental finds along the main route do not require detours. The automated test uses offscreen presentation and synthetic controller events. Physical display, controller, audio hardware, handheld compatibility and player enjoyment remain untested.

## Handheld follow-up

No RG40XX H runtime or firmware is included. Check the target ABI, SDL availability, launcher conventions, controls, 640 × 480 legibility, sound, suspend, writable storage and return to launcher before choosing a handheld build.
