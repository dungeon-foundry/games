# Anbernic RG40XX H with KNULLI and PortMaster

**Try Tiny Dungeon first.** The Mac prepares two items ready to copy. No script editing or firmware changes are needed. This is experimental. Packaging was tested on macOS. Gameplay, controls and saves on the handheld remain untested.

## Copy and play

1. **Save and quit.** Let scraping finish, then use [Start → Game Settings → Update Gamelists](https://knulli.org/systems/portmaster/) to save pending metadata. Leave the menu idle. EmulationStation can overwrite external edits.
2. **On the Mac**, run `./sync-knulli.sh tinydungeon` from the project root. It builds Tiny Dungeon, connects to `smb://knulli/share` and previews changes. [Check the destination](SYNC.md) and [back up](#backups-and-removal) before applying.
3. **Run `./sync-knulli.sh --apply tinydungeon`.** Sync rebuilds and installs the game, gameplay screenshot and menu entry under [`/userdata/roms/ports/`](https://knulli.org/play/quick-start/). Replacing a whole game folder can erase saves.
4. **Eject the share in Finder.** Update Gamelists again before playing. Open **Ports → Tiny Dungeon** and check the description and picture.

The program files should look like this on the share.

```text
roms/ports/
├── tinydungeon/
│   └── TinyDungeon-1.2.0-provisional.love
└── Tiny Dungeon.sh
```

## Quick controller check

Use the **D-pad or left stick** to move and choose. The letters in these instructions match the buttons printed on the RG40XX H with [KNULLI's default layout](https://knulli.org/play/basic-inputs/).

| Button | Position | SDL / LÖVE button | Duck & Cover | Sprout Spout | Sunken Summit |
|---|---|---|---|---|---|
| **A** | East · right | `b` | Egg / Pick | Put / Pick | Choose climb / Pick |
| **B** | South · bottom | `a` | Kick / Back | Undo / Back | Jump / Back / Replay |
| **X** | North · top | `y` | — | Turn | Frame meter in Pause |
| **Y** | West · left | `x` | Pop with remote | Test / replay / skip | Sound in Pause |

For all twelve games, match the icon and action word to the printed letter. Check gameplay, help, menus, pause, retry and exit with the default controls and any available in-game swaps. Confirm that the displayed letter changes with the action. Arrow prompts indicate movement or selection.

**M + Start** — Hold the handheld’s **M** (Menu) button, tap **Start**, then release both. This asks the game to save where supported and return to Ports. Cairn Key ends the run. If saving fails, check the warning and retry before leaving. **Start** alone still opens the game menu. Test both actions after a [full sync](SYNC.md), then relaunch to check your progress. The shortcut is unverified on hardware.

KNULLI normally confirms with A. For **Tiny Dungeon** with default controls, try these checks.

1. Hold **B** to cut the vines. Walk through the arch with the D-pad. Check all four directions and a diagonal. Tap **A** to dash. In menus, **B** confirms and **A** cancels.
2. Tap **Select** to mute and again to restore sound. Press **Start** to pause and again to resume. Check that the corners of the 640×480 screen are visible.
3. From play, press **Start**, tap **D-pad ↑** once to highlight **Save and Exit**, then press **B**. Check that Ports returns. Relaunch and verify the room restarts with its entry health and your settings.
4. After the fifth exit, wait for the next chest without pressing a button. Check that pausing freezes the rescue and exiting there resumes at the next chest. After world 24, relaunch at dawn and confirm that **Play Again** defaults to **Cancel**.

Repeat the checks separately with the D-pad and the left stick in each game. Check title and level choices, turns, held diagonals, pause, retry and save and exit. Release to center between choices. Verify no drift, extra menu steps or carried input after a screen change. Disconnect and reconnect a mapped pad.

Tiny Dungeon needs no keyboard. If the two actions are reversed, check the attack option in Pause and any existing per-game **Switch A/B and X/Y** setting. [KNULLI identifies the built-in pad](https://knulli.org/configure/controls/) as `Anbernic RG40XX-H Controller`. Avoid global remapping.

## Prepare Tiny Dungeon on the Mac

Sync runs this builder automatically. To prepare just the local files without connecting, run this command at the repository root.

```sh
./tiny-dungeon/packaging/portmaster/build.sh
```

The [builder](tiny-dungeon/packaging/portmaster/build.sh) prints the absolute path to **`build/knulli/ports/`**. Paste it into **Finder → Go → Go to Folder** (⇧⌘G). Rebuilding refreshes only the Tiny Dungeon pair in this ignored folder. It uses macOS Bash and built-in tools. It needs no Mac app, local LÖVE installation or download.

The archive contains [main.lua](tiny-dungeon/packaging/love/main.lua), [conf.lua](tiny-dungeon/packaging/love/conf.lua) and eight game modules at the top level. All ten matched the current source files byte for byte. The Mac host `game/mac.lua` is excluded. The builder and [launcher](tiny-dungeon/packaging/portmaster/Tiny%20Dungeon.sh) passed Bash syntax checks. An isolated test of the packaged Lua with simulated LÖVE gamepad events reached room one, saved, quit and reloaded the checkpoint. This did not test the real engine or device.

## If Tiny Dungeon doesn't open

- **Missing from Ports** — Check that the script and folder are side by side as shown above. [KNULLI](https://knulli.org/devices/anbernic/rg40xx-h/) and [PortMaster](https://portmaster.games/installation/supported-handhelds/) list this model. Press Start and look for the KNULLI build in the menu or system information. Check for **PortMaster** in **Ports** without running an installer or updater.
- **Returns immediately to Ports** — Check the last lines of `roms/ports/tinydungeon/log.txt` and the archive name. If the runtime is missing, stop. [LÖVE 11.5 ships with PortMaster](https://portmaster.games/contribute/porting/engines/love2d/). This launcher needs the aarch64 engine with LuaJIT `ffi` and `bit`. No separate LÖVE install is documented in [Options → runtime manager](https://portmaster.games/installation/installing-portmaster/).
- **No response to buttons** — Check whether the D-pad works in KNULLI, then try Start in the game. The launcher depends on [KNULLI's SDL mapping](https://raw.githubusercontent.com/PortsMaster/PortMaster-GUI/main/PortMaster/knulli/shGenerator.py). See the runtime details below if only the game fails.

## Duck & Cover

For a local build with built-in Mac tools, run `./duck-and-cover/packaging/portmaster/build.sh`. For a transfer, follow [Copy and play](#copy-and-play) with `duckandcover` in both commands. Check these two paths together under `roms/ports/`.

```text
Duck & Cover.sh
duckandcover/DuckAndCover-1.0.2.love
```

Select the chick with **A**. Tap A to lay an egg, move two tiles right and turn down. **B** backs out or kicks. **Y** triggers eggs with the remote. Select toggles sound. From play use **Start → ↑ → A** to save and exit. Relaunch and check the selected stage, hat and sound. See the [picture guide and modes](duck-and-cover/) and [save recovery](duck-and-cover/#saves-and-recovery).

The [launcher](duck-and-cover/packaging/portmaster/Duck%20%26%20Cover.sh) follows the [same runtime setup](#tiny-dungeon-runtime-details). If launch fails, check `duckandcover/log.txt`. It keeps supplied SDL mappings, then tries KNULLI's generated `/tmp/gamecontrollerdb.txt`. If neither is available, it supplies the RG40XX H mapping for this process only. The physical **A / B / X / Y** buttons use raw buttons **3 / 4 / 6 / 5** on that fallback.

The [input map](duck-and-cover/game/input.lua) uses SDL `leftx` / `lefty` events and polls the pair each update. The stick engages at 55% travel. During play, return below 45% to finish the current step, or hold the new direction through a corner. Return both axes below 35% between menu choices, after reconnecting or to switch back from the D-pad.

Check the blue stone below the second square of the first row. The duck's feet should disappear behind its rim. With sound off, stand on a popping egg to see **−1** beside the duck and the hearts. Wait for the protection line to empty, then repeat to reach Retry. Press **A** for two fresh hearts. Break a crate and let the flames fade. A second blast should burn a loose treat and leave a freed duckling safe.

After launching and exiting, look in `roms/ports/duckandcover/log.txt` for the latest `Duck & Cover graphics` line. It lists the graphics API, driver version, vendor and renderer. Look for Mali or Panfrost for GPU rendering. A renderer such as `llvmpipe` or `softpipe` indicates software rendering. The launcher leaves the renderer choice to the runtime. This information stays in the local log.

On the handheld, enable **Pause → Frame time → A**, then resume. The footer shows FPS, average frame time in milliseconds and the longest frame since enabling the meter. Switch it off and on to reset. Record results for walking, a chain with three rivals and a boss fight. Check input latency separately. See the [required device checks](NEW-GAME-CHECKLIST.md#verify-on-the-device). RG40XX H performance is untested.

## Cairn Key

Preview with `./sync-knulli.sh cairnkey`. [Back up and check the destination](SYNC.md) before `./sync-knulli.sh --apply cairnkey`. Cairn Key and [Quiver Deep](#quiver-deep) share the FRT runtime and controller helper. Each has its own launcher and can be installed alone. For a local build run `/bin/bash cairn-key/packaging/portmaster/build.sh`. Keep `Cairn Key.sh` beside `cairnkey/CairnKey-<SHA-256>.pck`. Check `cairnkey/log.txt` if launch fails.

Choose Warrior, Archer or Mage with **← →** and **A**. Release, then hold **A** to attack the nearest foe. Move with the D-pad or left stick, even while firing. Tap **B** to dodge. Red arrows point to foes out of view. Follow gold arrows across six bridges. Time the Mage’s bolts to hit while the King’s shield is down. Tap **A** beside the chest.

**Start** pauses, **A** confirms or retries and **B** goes back. Use **Start → ↑ → A** or hold **M** and tap **Start** to exit. Relaunch at hero choice. Retries last only for this session. Combat performance and controls still need a handheld test.

## Quiver Deep

Quiver Deep runs offline on the RG40XX H after sync. It remembers the start of your stage and your chosen bow.

1. On the Mac, preview with `./sync-knulli.sh quiverdeep`. Check the destination and [back up before applying](SYNC.md). Preview lists missing dependencies without fetching them.
2. Run `./sync-knulli.sh --apply quiverdeep` or the normal all-game apply. Sync adds only missing files under `/userdata/system/.local/share/PortMaster/`. It uses the two Linux ARM64 files below directly. It does not install or update the PortMaster app. Other games that use PortMaster's LÖVE runtime still need [PortMaster setup](https://portmaster.games/installation/installing-portmaster/).
3. Eject the share, use **Start → Game Settings → Update Gamelists** on KNULLI and open **Ports → Quiver Deep**.

| File under PortMaster | Source and license | SHA-256 for new installs |
| --- | --- | --- |
| `gptokeyb` (0755) | [PortMaster helper](https://github.com/PortsMaster/PortMaster-GUI/blob/ab303d33da28a2a3d32882e20fc3bef882bbb9eb/PortMaster/gptokeyb), [2026.02.28-2318 source and GPL v2](https://github.com/PortsMaster/gptokeyb/tree/2026.02.28-2318) | `38b4787b8870c5ff38f3d46c804cf239cf6a5a0717cc521d013700ce3eeb7d1d` |
| `libs/frt_4.1.3.squashfs` (0644) | [PortMaster runtime](https://github.com/PortsMaster/PortMaster-New/releases/download/2024-02-11_0846/frt_4.1.3.squashfs), [FRT](https://github.com/Cebion/frt/blob/master/LICENSE) and [Godot](https://godotengine.org/license/) (MIT) | `3f827fe66741b9cee45dd4808a9d4303ca1ced3a8820084754d99b653455d07b` |

The handheld needs the standard KNULLI data path, SDL2, EGL/GLES, writable `/dev/uinput` and permission to loop-mount SquashFS and run its `frt_4.1.3` executable. SMB cannot verify these conditions. See [sync recovery](SYNC.md#quiver-deep-dependencies) for missing or damaged files.

For a local build only, run `/bin/bash quiver-deep/packaging/portmaster/build.sh`. Keep `Quiver Deep.sh` beside `quiverdeep/QuiverDeep-<SHA-256>.pck`. The [launcher](handheld/godot/launcher.sh) checks both hashes, mounts FRT read-only and runs gptokeyb for this session because [FRT disables joystick events](https://github.com/Cebion/frt/blob/master/sdl2_adapter.h#L516-L523). No downloads are needed at launch. Check `quiverdeep/log.txt` if it returns to Ports immediately. Leave permissions and shared settings alone.

Move freely with the D-pad or left stick. Tap **A** once per shot. The ring marks the nearest visible foe in range, even behind you. Tap **B** to dodge in your movement direction. The speed icon returns when you can dodge again. The helper sends **C** for printed **A** (east), **Z** for **B** (south), **F8** for **M** and **Enter** for **Start**.

Clear the fight and collect every crystal. Each boss arena has two. Explore the dark parts of the map to find missing crystals and the arch. Open the [bow chest](quiver-deep/#choose-a-bow) on stages 1, 3, 5, 6 and 8. Release movement and **A**, choose with **← →** and tap **A** to review. Tap **A** again to confirm or **B** to go back. The checked bow keeps your gear.

After defeat, release **A** and tap it again to retry the same stage with your gear. After victory, wait for the replay prompt and tap **A** to start over. **Start** pauses or resumes. **B** backs out of pause. To quit, press **Start → ↑ → A**. Relaunch and check the same stage and bow. [Device launch, saves, controls and performance](NEW-GAME-CHECKLIST.md#verify-on-the-device) remain untested.

## Bellforge

Build with `/bin/bash bellforge/packaging/portmaster/build.sh`. Use selector `bellforge` in the [sync guide](SYNC.md). Keep `Bellforge.sh` beside `bellforge/Bellforge-0.2.0.love`. The launcher uses [PortMaster LÖVE 11.5](#tiny-dungeon-runtime-details) and the same controller fallback as Crate Quay.

Move with the D-pad or left stick. Hold **A** to slash. Tap **B** to roll through hot grates or foes. Leave space between you and the guardians even while they rest. **A** also picks and rings bells. **Start** pauses or resumes and **Select** toggles sound. Use **Start → ↑ → A** to save and exit. Relaunch and check the room entrance and sound setting. See the [release checklist](bellforge/RELEASE.md). Handheld play and performance are untested.

## Crate Quay

Build with `./crate-quay/packaging/portmaster/build.sh` and use selector `cratequay` in the [sync guide](SYNC.md). Keep `Crate Quay.sh` beside `cratequay/CrateQuay-0.1.2.love`. This port uses the same LÖVE 11.5 runtime and controller mapping as Sprout Spout.

Use **B** for undo or back, **X** for restart and **A** to choose or advance. **Start** pauses or resumes. **Start → ↑ → A** saves and exits. Check that the board and undo history return on launch. See [the device checklist](crate-quay/#device-checklist--untested).

## Sprout Spout

Build locally with `./sprout-spout/packaging/portmaster/build.sh`. For a transfer, follow [Copy and play](#copy-and-play) with `sproutspout` in both commands. Keep these two paths together under `roms/ports/`.

```text
Sprout Spout.sh
sproutspout/SproutSpout-1.0.2.love
```

Press **A** to fit the first bend. Water flows automatically when the pipes reach the pot. **Y** tests an unfinished route, replays a connected route after **B**, or skips a pour. Use **X** to turn a piece and **B** to undo. Try a longer route through both stars. **Start** shows the button diagram and the bed picker. **Select** toggles sound. From play use **Start → ↑ → A** to save and quit. Relaunch and check the pipes, tray, stars and sound. See the [picture guide](sprout-spout/) and [recovery steps](sprout-spout/#saves-and-recovery).

The [launcher](sprout-spout/packaging/portmaster/Sprout%20Spout.sh) uses the [same PortMaster runtime](#tiny-dungeon-runtime-details) and controller fallback as Duck & Cover. Check `sproutspout/log.txt` if launch fails. The [input map](sprout-spout/game/input.lua) uses the printed buttons above. The stick engages at 52% travel and releases at 32%. Center it between menu choices. On the board, hold to repeat and turn freely. Device performance remains untested.

## Sunken Summit

For a local preview run `/bin/bash sunken-summit/packaging/portmaster/build.sh`. For a transfer, follow [Copy and play](#copy-and-play) with `sunken-summit` in both commands. Fresh installs and [verified upgrades](SYNC.md#what-changes) use these paths under `roms/ports/`.

```text
Sunken Summit.sh
sunken-summit/SunkenSummit-1.0.0.love
```

Choose a climb with left or right and **A**. **Start → Climbs → A** saves and returns to the chooser. Run right and tap **B** to hop. Hold **B** to reach the first stone pillar. Light all three summit beacons in any order to guide the boat home. On Frost and Ember, brake or reverse on each star to pick its strawberry. For narrow stones, jump from the edge facing the target. Pause for the strawberry key. Steer back to a gold edge during a fall or press toward a pillar and tap **B** to kick off it. **Select** toggles sound. **Start → ↑ → A** saves and exits. Relaunch and check the last safe landing, strawberries and sound. Once the beacon lights, tap **B** to play again. See the [picture guide](sunken-summit/).

The [launcher](sunken-summit/packaging/portmaster/Sunken%20Summit.sh) uses the [same PortMaster runtime](#tiny-dungeon-runtime-details) and controller fallback as Duck & Cover. Check `sunken-summit/log.txt` if launch fails. The stick engages at 52% and releases at 32%. Test D-pad takeover with stick drift. Use **Start → X → Start** to show the frame meter. [Handheld performance](sunken-summit/TESTING.md#still-to-verify) remains untested.

## Pocket Digger, Monster Garden and Boom Caves

[Siltwake](siltwake/) uses the same native build.

Check the [native build prerequisites](handheld/native/NATIVE.md). Follow [SYNC.md](SYNC.md) to build and transfer up to twelve games with `./sync-knulli.sh --apply`, or append one selector from the table. Select the title in **Ports** and verify controls and saves on your KNULLI version.

| Game | Launcher | Selector |
|---|---|---|
| Siltwake | `Siltwake.sh` | `siltwake` |
| Pocket Digger | `Pocket Digger.sh` | `pocketdigger` |
| Monster Garden | `Monster Garden.sh` | `monstergarden` |
| Boom Caves | `Boom Caves.sh` | `boomcaves` |

The [RG40XX H](https://anbernic.com/products/rg40xx-h) runs 64-bit ARM Linux. Leave `Play/` shortcuts, Mac apps, Mac ZIPs, `.dylib` files and build scripts on the Mac.

From normal play, press **Start**, tap **↑** once and confirm the highlighted exit option. The letters below are the printed labels with default mappings. Arrows mean the D-pad or left stick.

| Game | First controller checks | Save and check after relaunch |
|---|---|---|
| [Siltwake](siltwake/) | Aim with the D-pad or stick. Hold **A** to swing the pickaxe, tap to confirm. **B** boosts or cancels. Hold **R1** to aim in place. Swim in water or lava with ↑/↓. Tap **X** (north) to cycle clockwise. Hold X, aim and release X to select. Release without aiming to cancel. Clockwise from the top, the wheel shows Fire, Lava, Water, Earth, Oil, Sand, Frost and Gas. Hold **Y** (west) to spray and steer with a direction. Hold ↑ + A + B to reach the surface. Select opens Build. Hold directions to scroll, L1 / R1 choose, A places and B removes a device or ground. Tap A in play to switch gates, sources, drains, lamps and splitters. Buckets tip automatically. | **Save and Exit → A**. Check a tunnel and the selected material on reload. |
| [Pocket Digger](pocket-digger/src/play.h) | Move to dig and watch **DIGS** count down. A whole carrot uses one. **B** tries again, confirms or continues. Hold **B** to restart the cave. **A** pauses or goes back. Pause can swap A/B. | **Save and Exit → B**. Check the tunnel, digs left and beds on reload. |
| [Monster Garden](monster-garden/src/main.c) | Run with ←/→ and aim in eight directions. Center to shoot straight ahead. Tap or hold **A** or **Y** to shoot. **B** or **X** jumps. Hold for height or press ↓ + jump to drop through a bed. **A** confirms and **B** backs out. Retry and sound are in Pause. | **Save + Quit → A**. At seed choice use Select. Check for the same wave with full hearts or the seed choice. |
| [Boom Caves](boom-caves/src/app.h) | ↑/↓ angle, ←/→ power. **B** tosses, skips flight or chain, and confirms. **A** undoes or backs out. **Y** cycles bounces or stays for stars. **X** restarts. Select toggles sound. | **Save and Quit → B**. Check the settled board. An unfinished toss rewinds. |

## Backups and removal

Quit first. Copy each complete game folder from the share to a separate Mac backup. Keep all checkpoint files together. These paths are relative to the game's folder under `roms/ports/`. For native ports confirm the save settings in the [native guide](handheld/native/NATIVE.md).

| Game | Save location |
|---|---|
| [Siltwake](siltwake/) | Keep both `conf/siltwake-v13-0.sav` and `conf/siltwake-v13-1.sav`, plus any older backups. After backup, remove only `Siltwake.sh` and `siltwake/`. |
| [Cairn Key](cairn-key/) | No new saves. Preserve older `quest0.sav` and `quest1.sav` under `cairnkey/conf/godot/app_userdata/Cairn Key/`. Keep the old digging files `cairn-1.sav` and `cairn-2.sav` there too. After backup, removal needs only `Cairn Key.sh` and `cairnkey/`. Keep the shared helper and FRT. |
| [Quiver Deep](quiver-deep/) | Keep `quiver-1.sav` and `quiver-2.sav` together under `conf/godot/app_userdata/Quiver Deep/`. The launcher sets `XDG_DATA_HOME` to `quiverdeep/conf/`. See [recovery](quiver-deep/#saves-and-recovery). |
| [Tiny Dungeon](tiny-dungeon/game/save.lua) | `conf/love/tiny-dungeon/trails/` holds `trail0.dat` and `trail1.dat`. The launcher sets `XDG_DATA_HOME` to `tinydungeon/conf/`. |
| [Duck & Cover](duck-and-cover/game/save.lua) | `conf/love/duck-and-cover/pond/` holds `nest0.dat` and `nest1.dat`. Keep both together. |
| [Bellforge](bellforge/game/save.lua) | Keep both `bell0.sav` and `bell1.sav` in `conf/love/bellforge/forge/`. |
| [Crate Quay](crate-quay/game/save.lua) | Keep both `quay0.sav` and `quay1.sav` in `conf/love/crate-quay/pier/`. |
| [Sprout Spout](sprout-spout/game/save.lua) | `conf/love/sprout-spout/beds/` holds `bed0.sav` and `bed1.sav`. Keep both together. |
| [Sunken Summit](sunken-summit/game/save.lua) | `conf/love/sunken-summit/climb/` holds alternating pairs for all three climbs. Keep all six files together. See [save recovery](sunken-summit/#saves-and-recovery). |
| [Pocket Digger](pocket-digger/src/storage.h) | Keep the port’s entire `conf/` folder. Version 2 uses `rescue-v1-1.sav` through `rescue-v1-3.sav` and leaves `flight-*.sav`, `dawn.sav` and `dusk.sav` alone. |
| [Monster Garden](monster-garden/src/local.h) | With the game process's `HOME` set to the port's `conf/`, look in `conf/Library/Application Support/Monster Garden/` for `sprout0.sav` and `sprout1.sav`. This game always uses the Mac-style suffix, even on Linux. |
| [Boom Caves](boom-caves/src/save.h) | With `BOOM_CAVES_SAVE` set to the port's `conf/`, keep `grotto-a.sav` and `grotto-b.sav`. Otherwise it uses SDL preferences. |

If saving fails, cancel any discard prompt, check space and writable storage and retry. A read lock requires reopening after access is restored. Avoid forced exits. Back up before trying sleep and resume.

Verify a recent save in the backup. If the files are missing, check the launcher's actual save path before deleting anything. Restore with the game closed, keeping the previous folder separate. To remove a manual port, remove only its `.sh` and matching game folder after backup. Update Gamelists and check Ports. Keep the shared list, runtimes and artwork. See [metadata recovery](SYNC.md#recovery) and the [new game checklist](NEW-GAME-CHECKLIST.md).

If using a card reader instead of the share, shut down fully before removing a card. Decline any prompt to initialize it. Eject in Finder before reinserting with power off.

## Tiny Dungeon runtime details

The launcher loads [PortMaster's LÖVE definition](https://raw.githubusercontent.com/PortsMaster/PortMaster-GUI/main/PortMaster/runtimes/love_11.5/love.txt) from the [standard KNULLI location](https://portmaster.games/installation/runtimes/) at `/userdata/system/.local/share/PortMaster/runtimes/love_11.5/love.txt`. It skips [PortMaster’s general KNULLI helper](https://raw.githubusercontent.com/PortsMaster/PortMaster-GUI/main/PortMaster/knulli/control.txt), which can change system files. It installs nothing and adds no forced-exit shortcut.

The launcher preserves [SDL_GAMECONTROLLERCONFIG](https://wiki.libsdl.org/SDL2/SDL_HINT_GAMECONTROLLERCONFIG) and [SDL_GAMECONTROLLERCONFIG_FILE](https://wiki.libsdl.org/SDL2/SDL_HINT_GAMECONTROLLERCONFIG_FILE). If neither is set, it uses KNULLI’s readable `/tmp/gamecontrollerdb.txt` when available. [LÖVE's gamepad buttons](https://raw.githubusercontent.com/love2d/love/11.5/src/modules/joystick/Joystick.cpp) reach the game as `dpup`, `dpdown`, `dpleft`, `dpright`, `a` (physical **B**), `b` (physical **A**), `start` and `back` (Select).
