# Games

**[Anbernic RG40XX H setup](ANBERNIC.md)** · KNULLI with PortMaster · **[Sync games and screenshots](SYNC.md)** · **[New game checklist](NEW-GAME-CHECKLIST.md)**

Use the **D-pad or left stick** to move, aim and navigate menus. Use the letters printed on the RG40XX H. By default, **B** confirms in Pocket Digger, Tiny Dungeon and Boom Caves. **A** confirms in Monster Garden, Duck & Cover, Sprout Spout and Butter Peak. See the [button layout and remap checks](ANBERNIC.md#quick-controller-check). From play, press **Start**, tap **↑** once and confirm to save and quit. Handheld support is experimental and untested on the device.

| [Pocket Digger](pocket-digger/) | [Monster Garden](monster-garden/) |
|:---:|:---:|
| ![A miner uncovers a blue gem above a buried bunny beside a log cabin.](pocket-digger/screenshots/gameplay.png)<br>Dig for gems and rescue buried friends. | ![A gardener in an orange hat fires three arrows in midair between beds of carrots and a radish.](monster-garden/screenshots/gameplay.png)<br>Jump and shoot through rows of garden monsters. |
| **[Tiny Dungeon](tiny-dungeon/)** | **[Boom Caves](boom-caves/)** |
| ![A hooded hero dodges red blast circles beneath the shielded Eclipse Moth.](tiny-dungeon/screenshots/gameplay.png)<br>Dash between seals to break a boss’s shield. | ![A chain reaction shatters blue ice beside purple puffs trapped in orange blocks.](boom-caves/screenshots/gameplay.png)<br>Bounce bombs off walls to free the puffs. |
| **[Duck & Cover](duck-and-cover/)** | **[Sprout Spout](sprout-spout/)** |
| ![A duck in a teapot hat heads toward a newly freed duckling.](duck-and-cover/screenshots/gameplay.png)<br>Pop crates and lead the ducklings home. | ![An otter watches white bubbles round a bend toward two stars and a sleeping sprout.](sprout-spout/screenshots/gameplay.png)<br>Join the pipes and wake silly flowers. |

<p align="center">
  <a href="butter-peak/"><strong>Butter Peak</strong></a><br>
  <img src="butter-peak/screenshots/gameplay.png" width="48%" alt="A blue mouse leaps from a roll toward a steaming waffle above the bakery roofs."><br>
  Carry butter up a mountain of bread and make the waffle smile.
</p>

## Play in a browser

Run `python3 web/arcade.py preview` from the repository root to build and play all seven games locally. See [Pixel Arcade](web/README.md) for requirements, controls, browser tests and delivery.

## Sync to KNULLI

From the project root on a Mac, run `./sync-knulli.sh` to build all seven games and preview changes on `smb://knulli/share`. After [checking prerequisites and backing up](SYNC.md), run `./sync-knulli.sh --apply`. Either command builds from source, even on a fresh checkout. Append a game ID such as `butterpeak` to build and sync just that game.

## Play on Mac

[Duck & Cover](duck-and-cover/#build-and-play), [Sprout Spout](sprout-spout/#build-and-play) and [Butter Peak](butter-peak/#build-and-launch) run in LÖVE 11.5. Open the game's `.love` file or run `love duck-and-cover/game`, `love sprout-spout/game` or `love butter-peak/game` from the repository root.

The four standalone Mac apps require **Apple silicon and macOS 26.0 or later**.

**Before upgrading**, quit and [back up your saves](#saves-and-removal). Never run two copies at once or open shared saves with an older build.

**Fresh clone** — [Build a game from source](#build-from-source) first. Git excludes the Mac apps and local `Play/` shortcuts.

**Prebuilt games** — Open **Play** in Finder and double-click a game. Keep **Play** beside their game folders so the shortcuts work.

If a shortcut is missing or outdated, find the highest-version Mac ZIP in the game’s `dist/` folder.

- **App** — Select the app and press ⌘I (Get Info). Double-click it if its version matches the ZIP. If several builds share that version, use the ZIP.
- **ZIP** — Copy the ZIP to an empty folder, double-click it to extract it, then open the extracted app.

## Mac keyboard controls

| Game and guide | First moves | Pause and quit |
|---|---|---|
| [Pocket Digger](pocket-digger/PLAY.md) | Press Space to swing. Dig left and down with the arrows. | Esc → Save and Exit |
| [Monster Garden](monster-garden/PLAY.md) | Use the arrows to run and aim in eight directions. Tap or hold Z to shoot. Jump with X. | Return → ↑ → Z for Save + Quit |
| [Tiny Dungeon](tiny-dungeon/README.md) | Hold Z to cut vines. Walk through the arch with the arrows. | Esc → Save and Exit |
| [Boom Caves](boom-caves/README.md) | Press Space to toss. Adjust aim and power with the arrows. | Esc pauses. Q saves and quits. |
| [Duck & Cover](duck-and-cover/README.md) | Z starts and lays an egg. Turn a corner with the arrows. X kicks. V pops your eggs with the remote. | Esc → ↑ → Z for Save + Exit |
| [Sprout Spout](sprout-spout/README.md) | A fits the bend. Y sends water. Move with arrows, turn with X and undo with B. | Esc → ↑ → A to save and quit |
| [Butter Peak](butter-peak/README.md) | Run with the arrows. Tap Space to hop or hold it for a high jump. | Esc → ↑ → Return to save and quit |

## Saves and removal

Quit first. Copy each complete save folder separately and keep the original files together.

- **Pocket Digger** — Back up the game’s folder in Application Support and any `Pocket Digger Saves` folder beside the app. If upgrading from 1.0, [follow the import steps](pocket-digger/PLAY.md#saves-and-removal) before first launch. A valid `flight-*.sav` in either location takes priority over newer `dawn.sav` or `dusk.sav` files. Within a folder, the highest valid checkpoint number wins. Ties go to the more recently modified file, then the first slot.
- **Monster Garden** — If the only post-upgrade checkpoint is damaged, back up the entire [save folder](monster-garden/README.md) with the game closed. To restore older progress, rename the original folder, recreate `Monster Garden/` and copy in only known-good `bed0.sav` or `bed1.sav` files. Reopen the current app.
- **Tiny Dungeon** — If saves are locked, quit and restore read access before reopening. If both files are damaged, [restore a backup](tiny-dungeon/README.md#saves-and-removal) before playing further.
- **Boom Caves** — Keep [both checkpoints](boom-caves/README.md#checkpoints) together. The game loads the highest valid checkpoint number across 1.0 and 1.1 saves.
- **Duck & Cover** — Keep both checkpoints together in [the pond folder](duck-and-cover/#saves-and-recovery). Save and exit restarts Adventure at the selected stage with full health.
- **Sprout Spout** — Keep both [bed checkpoints](sprout-spout/#saves-and-recovery) together. The game restores your pipes, tray, cursor, best stars and sound.
- **Butter Peak** — Keep both [climb checkpoints](butter-peak/#saves-and-recovery) together. The game restores the last safe landing, berries and sound setting.

To remove a shortcut, trash only its entry in **Play**. To uninstall, quit and trash the app and any downloaded ZIP. Keep all save folders to preserve progress.

## Build from source

Duck & Cover, Sprout Spout and Butter Peak use built-in Mac tools to build their LÖVE archives. The first two builders write to `build/knulli/ports/`. The standalone Butter Peak preview includes artwork and a sample menu entry under `butter-peak/build/knulli/`. Sync builds all selected games under `build/knulli/ports/`.

For the four standalone apps, install Apple developer tools and the dependencies in the linked build guide. Those apps use SDL3. Tiny Dungeon also needs LuaJIT and sdl2-compat.

Run the command for your game in Terminal from the repository root. For a standalone app, open its `dist/` folder and double-click the new app. Packaging does not create `Play/` shortcuts.

| Build guide | Command |
|---|---|
| [Pocket Digger](pocket-digger/README.md#standalone-build) | `sh pocket-digger/package.sh` |
| [Monster Garden](monster-garden/README.md#source-and-verification) | `sh monster-garden/package.sh` |
| [Tiny Dungeon](tiny-dungeon/README.md#from-source) | `sh tiny-dungeon/build.sh` |
| [Boom Caves](boom-caves/README.md#source-build-on-macos) | `sh boom-caves/scripts/package.sh` |
| [Duck & Cover](duck-and-cover/#build-and-play) | `./duck-and-cover/packaging/portmaster/build.sh` |
| [Sprout Spout](sprout-spout/#build-and-play) | `./sprout-spout/packaging/portmaster/build.sh` |
| [Butter Peak](butter-peak/#build-and-launch) | `/bin/bash butter-peak/packaging/portmaster/build.sh` |
