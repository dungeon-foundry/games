# Crate Quay

Dock the cargo on twenty little piers. There's no clock or move limit. Finish a room to unlock the next one. Every clear earns at least one star. Only unsolved rooms have none.

The flag shows the room number. The arrow and crate count pushes. The three stars show par, the fewest possible pushes. Walking is free. A slide counts as one push. Undo removes the step and any push it made.

| Stars | Pushes |
|---|---|
| ★★★ | Exactly par |
| ★★☆ | Over par by up to 2 for par 1–11, 4 for par 12–19 or 6 for par 20–23 |
| ★☆☆ | Any other clear |

Many piers only allow extra pushes in pairs. The two-star allowance rounds a quarter of par to the nearest pair, with a minimum of two. Room 1 can only be cleared at par.

![A puffin and three crates on a pier](screenshots/gameplay.png)

## Launch

- **Handheld** — From the repository root on a Mac run `./crate-quay/packaging/portmaster/build.sh`. The output is `build/knulli/ports/Crate Quay.sh` and `cratequay/CrateQuay-0.1.2.love` beside it. Use the [sync guide](../SYNC.md) with selector `cratequay`. Open **Ports → Crate Quay** offline on KNULLI with PortMaster LÖVE 11.5.
- **Desktop** — Run `love crate-quay/game` with LÖVE 11.5.
- **Browser** — Run `python3 web/arcade.py preview` and choose Crate Quay in [Dungeon Arcade](../web/README.md). The first build needs the pinned toolchain. All game assets run locally.

| Action | RG40XX H | Keyboard |
|---|---|---|
| Move or choose | D-pad or left stick | Arrows or WASD |
| Undo or back | B | Z |
| Restart | X | R |
| Pick or advance | A | Enter, Space or C |
| Pause or resume | Start | Esc |

Tap to step one tile or hold to keep moving. Undo takes back the latest step even while the puffin or a crate is moving. In the browser, left-click during play to undo one step. On the result, click **Retry** or **Next** (**Rooms** after room 20). The Undo button and Z still undo the winning push. Touch controls are also available. Pause → Rooms opens the room picker. A check marks each clear. Rooms shows your best stars for each pier, empty outlines for the next unsolved pier and locks on later piers.

After the last crate lands, the result shows **this run** and the push target for the next star. Release the controls and confirm **Next** to advance, or move left and confirm **Retry** to play again. After room 20, **Rooms** opens the picker. A lower score on replay keeps your best. Undo on the result takes back the winning push and restores the previous record.

## Saves and removal

Choose **Start → ↑ → A** to save and exit. Resume restores the board, undo history and room records. Restart or choosing a room begins that room again. The browser's **Reset save** asks for confirmation and clears only this game's progress for that site.

Old checkpoints load automatically. A former par medal gives three stars. Other clears keep one star unless the saved moves show a two-star finish. New checkpoints use CQ2. Back up both slots before upgrading if you plan to return to the older version.

Quit before copying files. On the handheld back up `roms/ports/cratequay/conf/love/crate-quay/pier/`. On macOS use `~/Library/Application Support/LOVE/crate-quay/pier/`. Keep both `quay0.sav` and `quay1.sav` together. If a room changed and the saved moves no longer work, the game restores a playable backup with matching progress or restarts the room with earned stars intact. An unreadable, damaged or unknown slot disables saving to protect both files. **Exit → Leave** confirms leaving unsaved. **Cancel** returns to pause.

If saving fails, preserve the folder, check space and permissions and retry. Restore both files together from a known good backup. To remove the port after backup, remove only `Crate Quay.sh`, `cratequay/` and this game's entry and image as described in the [handheld guide](../ANBERNIC.md#backups-and-removal).

## Source and verification

[Rooms](game/rooms.lua) and [harbor art](game/view.lua) are original. The art is drawn in Lua on a 320×240 grid and doubled with nearest sampling. The block lettering and drawing primitives in [pixel.lua](game/pixel.lua), checkpoint pattern and PortMaster scripts come from this project's Sprout Spout. The gallery image is a gameplay frame. No external art, music, telemetry or network service is used by the game.

From the repository root, with LuaJIT, the [arcade prerequisites](../web/README.md) and macOS build tools available, run the following checks.

```sh
export SDL_AUDIODRIVER=dummy SDL_AUDIO_DRIVER=dummy ALSOFT_DRIVERS=null
bash crate-quay/tests/proof.sh
/bin/zsh tests/sync-knulli.sh
python3 web/arcade.py test --browser chromium
python3 web/arcade.py preview
```

With the preview running at its default address, run the replay in a second terminal.

```sh
bash crate-quay/tests/proof.sh http://127.0.0.1:8432/
```

The [search](tests/solve.lua) runs on the unpacked handheld game. It explores pushes in breadth-first order, reconstructs the walks and checks each minimum against par. The [headless test](tests/proof.lua) plays the inputs via LÖVE callbacks with temporary saves. The [muted Chromium replay](../web/tests/quay.mjs) compares the served cartridge with a fresh web package, uses newly solved inputs and checks saved pushes, best scores and the stars drawn on every result. Generated inputs and frames stay under ignored `build/`. Neither package includes test code or solutions.

## Device checklist · untested

- Verify offline launch, picture, button letters, readable edges and the return to Ports. Repeat with D-pad and left stick separately, including taps, holds, diagonals, drift and reconnect.
- Check every tile state, undo through a win, restart, pause, replay, suspend, exit and resume after reboot. Verify both checkpoints, upgrade and backup recovery without affecting other titles.
- Play for 30 minutes. Record firmware, renderer, FPS, typical and slow frame times, stalls and input latency during movement, long slides and a final celebration.
