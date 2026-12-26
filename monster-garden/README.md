# Monster Garden 1.1.1

**Apple Silicon, macOS 26.0 or later.** Extract the ZIP and open Monster Garden.app. SDL3 travels inside the app. No setup, accounts, controller or connection needed. This is a local ad-hoc signed build. A downloaded copy may trigger macOS Gatekeeper.

**First shot** — Tap A on RG40XX H or Z on Mac. Follow the dots to the wall and watch the radish burst. Every seed can pierce several targets. A bounce doubles its damage. Ammo never runs out. The thin yellow line shows the reload. Release early to queue one shot. The line turns mint until it fires.

| Action | Keyboard | RG40XX H |
| --- | --- | --- |
| Run / pick target | Left and right / up and down | D-pad or left stick |
| Jump / drop through | X / down + X | B / down + B |
| Focus, release to fire | Hold Z or Space | Hold A |
| Cycle West, East, Sky, Low, Line | Tap left or right while focused | Tap D-pad or tilt left stick |
| Guide, pause or resume | Return or P | Start |
| Select / back | Z / X | A / B |
| Pick a seed | Left or right, release, then Z | D-pad or left stick, center, then A |
| Retry wave / sound | R / M | Pause menu |
| Exit from seed choice | Escape | Select |

Use either control for menus, the map and seed choices. Center the stick between choices or aim changes. You can run and change targets diagonally. On the RG40XX H hold **A** (right) to focus and release to shoot.

**When you see a shield** — Follow the arrow on the monster. The first bounce must be off that wall. Hold A (Mac Z) and tap the direction shown at the bottom until a check mark appears beside the arrow. Release. Switch targets to line up two matching shields or stop a monster with a warning triangle. Your bank stays selected across waves and retries in the same plot. A new plot or cold start resets aim. Pause or losing focus cancels pending shots.

**When you see winged bugs** — Jump to the winged bugs above the beds. Each clears flying projectiles. Clear the monsters and collect every bug, in either order. The moving red thorns still hurt during combat. Watch for dotted lanes. After the last monster you can finish jumping safely.

**Pick a seed** — After a plot, two cards show their powers in a loop. The first pair gives you three arrows or a shield. Take your time. Point left or right, let go, then press A (Mac Z) on the raised card with the big arrow. Held buttons and Start won't plant a seed. Watch for its picture above your hat and beside your hearts. Your previous pick stays for one more plot.

**Take it easy** — Pause and choose Relaxed to slow hazards, protect the last heart, ignore shields and make bugs optional. Retry restores five hearts at the current wave.

**Save and quit** — Pause, go up once, then select Save + Quit. Your wave, seeds, settings, map and earned flowers save automatically. Relaunch restarts the wave with full hearts or restores your seed choice. The map restarts an unlocked plot and replaces the current checkpoint.

**Save trouble** — A failed write retries automatically. When quitting fails, A (Mac Z) retries the save and exits on success. B (Mac X) cancels. Select (Mac Escape) opens a separate discard prompt. Only confirm with A (Mac Z) if you want to lose unsaved progress. Closing the window or pressing Command-Q also respects these prompts.

If you see **SAVING OFF**, a file or folder could not be checked or read. The game uses any accessible checkpoint, which may be older, or starts a temporary garden. Both slots stay protected for this session. Quit, restore read access and reopen the game before continuing. A damaged but readable record falls back to the backup. If both records are damaged the game starts fresh.

**Upgrading** — Back up the entire `Monster Garden/` folder in your user's Library under Application Support while the game is closed. Version 1.1.1 alternates between `sprout0.sav` and `sprout1.sav`. If both are missing it reads the old `bed0.sav` and `bed1.sav` without changing them. The former fifth wave in 1.0 becomes wave six. Older versions only see their old progress. Avoid downgrading. Move the whole folder aside to start fresh. Delete the app and that folder to remove game and progress.

See the [play guide](PLAY.md) for all eight gardens, powers and optional mastery goals.

## Source and verification

Copy `src/`, `tools/`, `tests/`, the three root shell scripts, `README.md`, `PLAY.md` and `SDL3-LICENSE.txt` into any folder. Generated `build/`, `dist/` and `evidence/` are disposable. No parent project is required. Run from the game folder, including when its parent name contains spaces.

```sh
sh build.sh                 # development binary in build/
sh test.sh                  # controls, seed cards, pause, mute, denied access, exit and cold restore
sh test.sh cards            # muted controller run with 640×480 captures, including text-free frames
sh tests/physics.sh         # geometry, seed offers, boss/power matrix and movement routes
sh test.sh full             # complete accelerated campaign with screenshots
sh test.sh fast             # complete faster route using a virtual left stick and pad buttons
sh package.sh               # app and versioned ZIP in dist/
sh tests/unpack.sh          # offline relocated launch and resume
sh tests/source-copy.sh     # repeat from a clean source copy
sh test.sh real             # full 60 Hz run, about 38 minutes wall
```

Tested with Apple clang 21, the macOS SDK and SDL3 3.4.22 for arm64. Building requires SDL3 headers and `libSDL3.0.dylib`. Scripts use `pkg-config` or an exported `SDL_PREFIX` containing `include/SDL3/` and `lib/`. Packaging uses macOS command-line tools, codesign, zip and unzip. For a different SDL version supply its license via `SDL_LICENSE` and check the deployment target. Scripts fetch nothing. They rebuild the icon from game art, copy the installed library, adjust load paths and sign locally. Tests use disposable home folders under build and SDL dummy audio/video. The unpack test denies network access to the child process and checks both Mach-O minimum versions against the bundle.

The automated campaign uses SDL keyboard and gamepad events at 640×480. Its active total counts input frames on first-attempt clears only. It excludes menus, transitions, no-input frames, failed attempts and replays. The faster route changes aim at reload speed. Tests report the slowest frame, save and wave with locations. These are offscreen simulations. Human playing time, physical controls, display latency, speaker output and downloaded-app Gatekeeper behavior remain untested.

The cards test plays Sunpatch with a virtual controller and mutes sound from the pause menu. It reproduces both images in `screenshots/` under `evidence/1.1.1/`. It also hides all lettering for `quiet-1.png` through `quiet-8.png` and `gameplay-quiet.png`.

Game code, pixel art, lettering, icon and synthesized effects are original to this project. No music or external art. No separate redistribution license is granted for the game. SDL3 is from [Simple DirectMedia Layer](https://www.libsdl.org/) under the zlib license. The complete upstream notice is in `Monster Garden.app/Contents/Resources/SDL3-LICENSE.txt`.
