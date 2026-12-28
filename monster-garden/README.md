# Monster Garden 1.2.0

**Apple Silicon, macOS 26.0 or later.** Extract the ZIP and open Monster Garden.app. SDL3 travels inside the app. No setup, accounts, controller or connection needed. This is a local ad-hoc signed build. A downloaded copy may trigger macOS Gatekeeper.

**Start with a tap.** Press **A** on RG40XX H or **Z** on Mac. The first arrow pops the radish in front of you. In the next wave, hold shoot and jump to send one arrow through the pair. Then stand under a radish and shoot up. Move under its neighbor and try again.

| Action | Keyboard | RG40XX H |
| --- | --- | --- |
| Run and point the bow | Arrow keys | D-pad or left stick |
| Shoot / keep firing | Z or Space | A or Y |
| Jump / drop through a bed | X / ↓ + X | B or X / ↓ + either jump button |
| Guide, pause or resume | Return or P | Start |
| Select / back | Z / X | A / B |
| Pick a seed | Left or right, release, then Z | D-pad or left stick, center, then A |
| Retry wave / sound | R / M | Pause menu |
| Exit from seed choice | Escape | Select |

**Point and shoot.** Three dots show which way the bow points. Choose any of eight directions. With no direction pressed, arrows go straight ahead the last way you faced. Aim up or down to stay in place, or diagonally to keep running. Shoot at any point in a jump. An arrow travels straight through plants and ends at the edge. You have as many as you need.

**Keep moving.** Tap jump for a short hop or hold for a high jump. A little leeway at ledges and just before landing makes it easier to chain jumps. Hold shoot to fire four times per second, including across wave changes. The yellow line shows the reload. Tap near the end and it turns mint to show one queued shot. Pause, retry, a controller disconnect or a seed choice clears firing. Center the stick and press again.

**Watch for thorns.** A triangle and a short dotted trail warn of a volley. Jump through the gaps or pop the plant before it fires. On rescue waves, touch every winged bug and clear the monsters in either order. Each bug clears flying thorns. The moving red thorns still hurt during combat. After the last monster you can finish jumping safely.

**Pick a seed.** Two cards play short, looping demonstrations. Try Three for a fan of arrows or Block to absorb one hit per wave. Point left or right, let go, then press A (Mac Z) on the raised card with the gold arrow. Start and held buttons won't plant a seed. Your pick appears above your hat and beside the hearts. It stays for two plots.

**Take it easy.** Each new wave starts with at least four hearts. Pod waves, boss waves and retries start with five. In Pause, choose Relaxed for gentler incoming thorns, a protected last heart and optional bugs. Your run, jump and arrows keep their normal speed.

**Save and quit** — Pause, go up once, then select Save + Quit. Your wave, seeds, settings, map and earned flowers save automatically. Relaunch restarts the wave with full hearts or restores your seed choice. The map restarts an unlocked plot and replaces the current checkpoint.

**Save trouble** — A failed write retries automatically. When quitting fails, A (Mac Z) retries the save and exits on success. B (Mac X) cancels. Select (Mac Escape) opens a separate discard prompt. Only confirm with A (Mac Z) if you want to lose unsaved progress. Closing the window or pressing Command-Q also respects these prompts.

If you see **SAVING OFF**, a file or folder could not be checked or read. The game uses any accessible checkpoint, which may be older, or starts a temporary garden. Both slots stay protected for this session. Quit, restore read access and reopen the game before continuing. A damaged but readable record falls back to the backup. If both records are damaged the game starts fresh.

**Upgrading** — Back up the entire `Monster Garden/` folder in your user's Library under Application Support while the game is closed. Version 1.2.0 alternates between `sprout0.sav` and `sprout1.sav`. If both are missing it reads the old `bed0.sav` and `bed1.sav` without changing them. The former fifth wave in 1.0 becomes wave six. Existing flowers, unlocked plots, settings, progress toward the current goal and pending choices carry over. The second power ID now grants Rapid. Echo repeats the original direction. Avoid downgrading. Move the whole folder aside to start fresh. Delete the app and that folder to remove game and progress.

See the [play guide](PLAY.md) for all eight gardens, powers and optional mastery goals.

## Source and verification

Copy `src/`, `tools/`, `tests/`, the three root shell scripts, `README.md`, `PLAY.md`, `LICENSE` and `SDL3-LICENSE.txt` into any folder. Generated `build/`, `dist/` and `evidence/` are disposable. No parent project is required. Run from the game folder, including when its parent name contains spaces.

```sh
sh build.sh                 # development binary in build/
sh test.sh                  # controls, seed cards, pause, mute, save failures and cold restore
sh test.sh cards            # muted controller run with 640×480 captures, including text-free frames
sh tests/physics.sh         # beds, shots, powers, all waves without seeds and all 64 medals
sh test.sh full             # complete accelerated campaign with screenshots
sh test.sh fast             # muted, text-free gold run with a virtual left stick and buttons
sh package.sh               # app and versioned ZIP in dist/
sh tests/unpack.sh          # offline relocated launch and resume
sh tests/source-copy.sh     # repeat from a clean source copy
sh test.sh real             # the same gold run paced at 60 Hz, about 58 minutes
```

Tested with Apple clang 21, the macOS SDK and SDL3 3.4.22 for arm64. Building requires SDL3 headers and `libSDL3.0.dylib`. Scripts use `pkg-config` or an exported `SDL_PREFIX` containing `include/SDL3/` and `lib/`. Packaging uses macOS command-line tools, codesign, zip and unzip. For a different SDL version supply its license via `SDL_LICENSE` and check the deployment target. Scripts fetch nothing. They rebuild the icon from game art, copy the installed library, adjust load paths and sign locally. Tests use disposable home folders under build and SDL dummy audio/video. The unpack test denies network access to the child process and checks both Mach-O minimum versions against the bundle.

The campaign tests replay fixed sequences of direction, jump and shoot inputs through SDL at 640×480. Inputs depend on the plot, wave and tick. They never consult plant positions. The mixed run alternates keyboard and D-pad. The gold run uses a virtual stick, mutes sound in Pause and hides all lettering. Both finish all 366 waves and rescue 301 bugs. The timing report excludes menus, transitions, idle frames, failed attempts and retried waves from active time. A stricter count includes only directional movement, jumping with the button down or launching an arrow. It must exceed 30 minutes at 60 ticks per second. Crowded frames have at least 16 live plants and projectiles combined.

The cards test plays Sunpatch with a virtual controller and mutes sound from the pause menu. It reproduces both images in `screenshots/` under `evidence/1.2.0/`. It also captures the choices and gameplay without lettering. These tests run offscreen. Human playing time, handheld performance, physical controls, display latency, speaker output and downloaded-app Gatekeeper behavior remain untested.

Game code, pixel art, lettering, icon and synthesized effects are original to this project. No music or external art. The [MIT License](LICENSE) covers original code and assets to the extent the contributors hold the rights to license them. SDL3 is from [Simple DirectMedia Layer](https://www.libsdl.org/) under the zlib license. The complete upstream notice is in `Monster Garden.app/Contents/Resources/SDL3-LICENSE.txt`.
