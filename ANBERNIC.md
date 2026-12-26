# Anbernic RG40XX H with KNULLI and PortMaster

**Try Tiny Dungeon first.** The Mac prepares two items ready to copy. No script editing or firmware changes are needed. This is experimental. Packaging was tested on macOS. Gameplay, controls and saves on the handheld remain untested.

## Copy and play

1. **On the Mac**, open `build/knulli/ports/` in this project. Look for **`tinydungeon/`** and **`Tiny Dungeon.sh`**. If missing, [prepare them with one command](#prepare-tiny-dungeon-on-the-mac).
2. **Save and quit.** Let scraping finish, then use [Start → Game Settings → Update Gamelists](https://knulli.org/systems/portmaster/) to save pending metadata. Leave the menu idle. EmulationStation can overwrite external edits.
3. **Follow [SYNC.md](SYNC.md)** to connect, [back up](#backups-and-removal), preview and apply with `tinydungeon`. Sync also adds the gameplay screenshot and menu entry under [`/userdata/roms/ports/`](https://knulli.org/play/quick-start/). Replacing a whole game folder can erase saves.
4. **Eject the share in Finder.** Update Gamelists again before playing. Open **Ports → Tiny Dungeon** and check the description and picture.

The program files should look like this on the share.

```text
roms/ports/
├── tinydungeon/
│   └── TinyDungeon-1.1.1-provisional.love
└── Tiny Dungeon.sh
```

## Quick controller check

Use the built-in D-pad and face buttons. [KNULLI's default layout](https://knulli.org/play/basic-inputs/) has **B at the bottom, A on the right, Y on the left and X at the top**. The frontend normally confirms with A. Tiny Dungeon confirms with B by default. Its **BOTTOM** and **RIGHT** prompts refer to the face buttons.

1. Hold **B (bottom)** to cut the vines. Walk through the arch with the D-pad. Check all four directions and a diagonal. Tap **A (right)** to dash. In menus, **B** confirms and **A** cancels.
2. Tap **Select** to mute and again to restore sound. Press **Start** to pause and again to resume. Check that the corners of the 640×480 screen are visible.
3. From play, press **Start**, tap **D-pad ↑** once to highlight **Save and Exit**, then press **B (bottom)**. Check that Ports returns. Relaunch and verify the room restarts with its entry health and your settings.

Tiny Dungeon needs no keyboard. If the two actions are reversed, check the attack option in Pause and any existing per-game **Switch A/B and X/Y** setting. [KNULLI identifies the built-in pad](https://knulli.org/configure/controls/) as `Anbernic RG40XX-H Controller`. Avoid global remapping.

## Prepare Tiny Dungeon on the Mac

Paste this command in Terminal at the repository root.

```sh
./tiny-dungeon/packaging/portmaster/build.sh
```

The [builder](tiny-dungeon/packaging/portmaster/build.sh) prints the absolute path to **`build/knulli/ports/`**. Paste it into **Finder → Go → Go to Folder** (⇧⌘G). Rebuilding refreshes only the Tiny Dungeon pair in this ignored folder. It uses macOS Bash and built-in tools. It needs no Mac app, local LÖVE installation or download.

The archive contains [main.lua](tiny-dungeon/packaging/love/main.lua), [conf.lua](tiny-dungeon/packaging/love/conf.lua) and eight game modules at the top level. All ten matched the current source files byte for byte. The Mac host `game/mac.lua` is excluded. The builder and [launcher](tiny-dungeon/packaging/portmaster/Tiny%20Dungeon.sh) passed Bash syntax checks. An isolated test of the packaged Lua with simulated LÖVE gamepad events reached room one, saved, quit and reloaded the checkpoint. This did not test the real engine or device.

## If Tiny Dungeon doesn't open

- **Missing from Ports** — Check that the script and folder are side by side as shown above. [KNULLI](https://knulli.org/devices/anbernic/rg40xx-h/) and [PortMaster](https://portmaster.games/installation/supported-handhelds/) list this model. Press Start and look for the KNULLI build in the menu or system information. Check for **PortMaster** in **Ports** without running an installer or updater.
- **Returns immediately to Ports** — Check the last lines of `roms/ports/tinydungeon/log.txt` and the archive name. If the runtime is missing, stop. [LÖVE 11.5 ships with PortMaster](https://portmaster.games/contribute/porting/engines/love2d/). This launcher needs the aarch64 engine with LuaJIT `ffi` and `bit`. No separate LÖVE install is documented in [Options → runtime manager](https://portmaster.games/installation/installing-portmaster/).
- **No response to buttons** — Check whether the D-pad works in KNULLI, then try Start in the game. The launcher depends on [KNULLI's SDL mapping](https://raw.githubusercontent.com/PortsMaster/PortMaster-GUI/main/PortMaster/knulli/shGenerator.py). See the runtime details below if only the game fails.

## Pocket Digger, Monster Garden and Boom Caves

See the [KNULLI native build guide (NATIVE.md)](handheld/native/NATIVE.md) for the H700 builds using the KNULLI SDL2 adapter. For each game, check that its matching launcher and folder are present in `build/knulli/ports/` before copying. Use [SYNC.md](SYNC.md) to transfer the complete program files, then select the title in **Ports**. Verify controls and saves on your KNULLI version.

| Game | Launcher | Folder |
|---|---|---|
| Pocket Digger | `Pocket Digger.sh` | `pocketdigger/` |
| Monster Garden | `Monster Garden.sh` | `monstergarden/` |
| Boom Caves | `Boom Caves.sh` | `boomcaves/` |

The [RG40XX H](https://anbernic.com/products/rg40xx-h) runs 64-bit ARM Linux. Leave `Play/` shortcuts, Mac apps, Mac ZIPs, `.dylib` files and build scripts on the Mac.

From normal play, press **Start**, tap **↑** once and confirm the highlighted save option. The letters below are the printed labels with default mappings. Arrows mean the D-pad.

| Game | First controller checks | Save and check after relaunch |
|---|---|---|
| [Pocket Digger](pocket-digger/src/play.h) | **B** swings, drills when held, confirms and toggles map clues. Dig left and down. Tap **A** for map/back or hold it about half a second in the field to ride home. Pause can swap A/B. | **Save and Exit → B** from field or cabin. Check location and finds. |
| [Monster Garden](monster-garden/src/main.c) | ←/→ run, ↑/↓ target. Hold **A** to focus, tap ←/→ to change aim and release to shoot. **A** confirms. **B** jumps or backs out. ↓ + **B** drops through. Retry and sound are in Pause. | **Save + Quit → A**. At seed choice use Select. Check for the same wave with full hearts or the seed choice. |
| [Boom Caves](boom-caves/src/app.h) | ↑/↓ angle, ←/→ power. **B** tosses, skips flight or chain, and confirms. **A** undoes or backs out. **Y** cycles bounces or stays for stars. **X** restarts. Select toggles sound. | **Save and Quit → B**. Check the settled board. An unfinished toss rewinds. |

## Backups and removal

Quit first. Copy each complete game folder from the share to a separate Mac backup. Keep all checkpoint files together. These paths are relative to the game's folder under `roms/ports/`. For native ports confirm the save settings in the [native guide](handheld/native/NATIVE.md).

| Game | Save location |
|---|---|
| [Tiny Dungeon](tiny-dungeon/game/save.lua) | `conf/love/tiny-dungeon/trails/` holds `trail0.dat` and `trail1.dat`. The launcher sets `XDG_DATA_HOME` to `tinydungeon/conf/`. |
| [Pocket Digger](pocket-digger/src/storage.h) | With `POCKET_SAVE_DIR` set to the port's `conf/`, keep `flight-1.sav` through `flight-3.sav`. Otherwise it uses SDL preferences and checks `Pocket Digger Saves` beside the executable. |
| [Monster Garden](monster-garden/src/local.h) | With the game process's `HOME` set to the port's `conf/`, look in `conf/Library/Application Support/Monster Garden/` for `sprout0.sav` and `sprout1.sav`. This game always uses the Mac-style suffix, even on Linux. |
| [Boom Caves](boom-caves/src/save.h) | With `BOOM_CAVES_SAVE` set to the port's `conf/`, keep `grotto-a.sav` and `grotto-b.sav`. Otherwise it uses SDL preferences. |

If saving fails, cancel any discard prompt, check space and writable storage and retry. A read lock requires reopening after access is restored. Avoid forced exits. Back up before trying sleep and resume.

Verify a recent save in the backup. If the files are missing, check the launcher's actual save path before deleting anything. Restore with the game closed, keeping the previous folder separate. To remove a manual port, remove only its `.sh` and matching game folder after backup. Update Gamelists and check Ports. Keep the shared list, runtimes and artwork. See [metadata recovery](SYNC.md#recovery) and the [new game checklist](NEW-GAME-CHECKLIST.md).

If using a card reader instead of the share, shut down fully before removing a card. Decline any prompt to initialize it. Eject in Finder before reinserting with power off.

## Tiny Dungeon runtime details

The launcher loads [PortMaster's LÖVE definition](https://raw.githubusercontent.com/PortsMaster/PortMaster-GUI/main/PortMaster/runtimes/love_11.5/love.txt) from the [standard KNULLI location](https://portmaster.games/installation/runtimes/) at `/userdata/system/.local/share/PortMaster/runtimes/love_11.5/love.txt`. It skips [PortMaster’s general KNULLI helper](https://raw.githubusercontent.com/PortsMaster/PortMaster-GUI/main/PortMaster/knulli/control.txt), which can change system files. It installs nothing and adds no forced-exit shortcut.

The launcher preserves [SDL_GAMECONTROLLERCONFIG](https://wiki.libsdl.org/SDL2/SDL_HINT_GAMECONTROLLERCONFIG) and [SDL_GAMECONTROLLERCONFIG_FILE](https://wiki.libsdl.org/SDL2/SDL_HINT_GAMECONTROLLERCONFIG_FILE). If neither is set, it uses KNULLI’s readable `/tmp/gamecontrollerdb.txt` when available. [LÖVE's gamepad buttons](https://raw.githubusercontent.com/love2d/love/11.5/src/modules/joystick/Joystick.cpp) reach the game as `dpup`, `dpdown`, `dpleft`, `dpright`, `a` (bottom), `b` (right), `start` and `back` (Select).
