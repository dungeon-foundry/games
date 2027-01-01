# Dungeon Arcade

**[Play in browser](https://games.klacan.sk/)**

I built these 12 games for the **Anbernic RG40XX H** with my son as my design partner.
We wanted kids to be able to pick up the handheld, work out what to do from the
pictures and try again quickly.

We designed for a 640×480 screen, a D-pad and a few buttons. In early builds of
**Quiver Deep**, running away meant aiming the wrong way. Now a ring marks your
target, so you can retreat and tap to shoot.

We picked the ideas, playtested prototypes and gave feedback. AI wrote and
revised the code. Pocket Digger uses C and SDL, Sprout Spout uses Lua and LÖVE,
and Quiver Deep uses Godot.

[Browser build](web/README.md) · [Handheld setup](ANBERNIC.md) · [KNULLI sync](SYNC.md) · [Game design](GAME-DESIGN.md) · [New game checklist](NEW-GAME-CHECKLIST.md)

## Screenshot gallery

| [Pocket Digger](pocket-digger/) | [Monster Garden](monster-garden/) |
|:---:|:---:|
| ![A mole faces a giant branching carrot between two baby rabbits.](pocket-digger/screenshots/gameplay.png)<br>Dig tunnels so the bunnies can run home. | ![A gardener in an orange hat fires three arrows in midair between beds of carrots and a radish.](monster-garden/screenshots/gameplay.png)<br>Jump and shoot through rows of garden monsters. |
| **[Tiny Dungeon](tiny-dungeon/)** | **[Boom Caves](boom-caves/)** |
| ![A hooded hero dodges red blast circles beneath the Eclipse Moth.](tiny-dungeon/screenshots/gameplay.png)<br>Dodge the boss, beat its helpers and grab the key. | ![A chain reaction shatters blue ice beside purple puffs trapped in orange blocks.](boom-caves/screenshots/gameplay.png)<br>Bounce bombs off walls to free the puffs. |
| **[Duck & Cover](duck-and-cover/)** | **[Sprout Spout](sprout-spout/)** |
| ![A duck in a teapot hat heads toward a newly freed duckling.](duck-and-cover/screenshots/gameplay.png)<br>Pop crates and lead the ducklings home. | ![An otter watches white bubbles round a bend toward two stars and a sleeping sprout.](sprout-spout/screenshots/gameplay.png)<br>Join the pipes and wake silly flowers. |
| **[Sunken Summit](sunken-summit/)** | **[Crate Quay](crate-quay/)** |
| ![A lantern-bearing hunter jumps toward a strawberry beside the falls.](sunken-summit/screenshots/gameplay.png)<br>Relight three beacons and guide a boat home through the fog. | ![A puffin in a rain hat beside cargo on an icy pier.](crate-quay/screenshots/gameplay.png)<br>Dock the cargo across twenty little piers. |
| **[Bellforge](bellforge/)** | **[Quiver Deep](quiver-deep/)** |
| ![A caped knight swings a golden sword at two green mites in the Moss Foundry.](bellforge/screenshots/gameplay.png)<br>Roll past danger and wake three sleeping bells. | ![A hooded archer dodges across the Thorn Stag’s marked charge in Mosswood.](quiver-deep/screenshots/gameplay.png)<br>Find every crystal and hunt the Ash Dragon across nine stages. |
| **[Cairn Key](cairn-key/)** | **[Siltwake](siltwake/)** |
| ![A warrior faces the crowned guardian’s charge in the ruins.](cairn-key/screenshots/gameplay.png)<br>Choose a hero, cross the ruins and claim the Cairn King’s treasure. | ![A diver flies beside a waterwheel, a waterfall and a smoking volcano.](siltwake/screenshots/gameplay.png)<br>Dig to the sky, build waterwheels and cool volcanic lava into Obsidian. |

<details>
<summary>Controls, builds and save recovery</summary>

Use the **D-pad or left stick** to move, aim and navigate menus. Use the letters printed on the RG40XX H. By default, **B** confirms in Pocket Digger, Tiny Dungeon and Boom Caves. **A** confirms in Monster Garden, Duck & Cover, Sprout Spout, Crate Quay, Bellforge, Sunken Summit, Quiver Deep, Cairn Key and Siltwake. See the [button layout and remap checks](ANBERNIC.md#quick-controller-check). From play, press **Start**, tap **↑** once and confirm to quit. Or hold **M** and tap **Start** to [save and exit](handheld/HOTKEY.md). Quiver Deep remembers the start of your stage and your chosen bow. Cairn Key always starts at hero choice. Siltwake remembers the cave and your selected material. The remaining games save on exit. Handheld support is experimental. Testing on the device varies by game and build.

## Play in a browser

Run `python3 web/arcade.py preview` from the repository root to build and play all twelve games locally. See [Dungeon Arcade](web/README.md) for requirements, controls, browser tests and delivery.

## Sync to KNULLI

From the project root on a Mac, run `./sync-knulli.sh` to build all twelve games and preview changes on `smb://knulli/share`. Apply adds any missing [shared Godot handheld dependencies](ANBERNIC.md#quiver-deep). After [checking prerequisites and backing up](SYNC.md), run `./sync-knulli.sh --apply`. Either command builds from source, even on a fresh checkout. Append a game ID such as `sunken-summit` to build and sync just that game.

## Play on Mac

Run `godot --audio-driver Dummy --path quiver-deep/game` with Godot 4.1.3 to play [Quiver Deep](quiver-deep/). For [Cairn Key](cairn-key/), use `godot --audio-driver Dummy --path cairn-key/game` with the same version.

[Duck & Cover](duck-and-cover/#build-and-play), [Sprout Spout](sprout-spout/#build-and-play), [Crate Quay](crate-quay/), [Bellforge](bellforge/) and [Sunken Summit](sunken-summit/#build-and-launch) run in LÖVE 11.5. Open the game's `.love` file or run `love duck-and-cover/game`, `love sprout-spout/game`, `love crate-quay/game`, `love bellforge/game` or `love sunken-summit/game` from the repository root.

The four standalone Mac apps require **Apple silicon and macOS 26.0 or later**.

**Before upgrading**, quit and [back up your saves](#saves-and-removal). Never run two copies at once or open shared saves with an older build.

**Fresh clone.** [Build a game from source](#build-from-source) first. Git excludes the Mac apps and local `Play/` shortcuts.

**Prebuilt games.** Open **Play** in Finder and double-click a game. Keep **Play** beside their game folders so the shortcuts work.

If a shortcut is missing or outdated, find the highest-version Mac ZIP in the game’s `dist/` folder.

- **App.** Select the app and press ⌘I (Get Info). Double-click it if its version matches the ZIP. If several builds share that version, use the ZIP.
- **ZIP.** Copy the ZIP to an empty folder, double-click it to extract it, then open the extracted app.

## Mac keyboard controls

| Game and guide | First moves | Pause and quit |
|---|---|---|
| [Pocket Digger](pocket-digger/PLAY.md) | Dig with arrows or WASD before your digs run out. Space tries again or continues. Hold it to restart. | Esc → Save and Exit |
| [Monster Garden](monster-garden/PLAY.md) | Use the arrows to run and aim in eight directions. Tap or hold Z to shoot. Jump with X. | Return → ↑ → Z for Save + Quit |
| [Tiny Dungeon](tiny-dungeon/README.md) | Hold Z to cut vines. Walk through the arch with the arrows. | Esc → Save and Exit |
| [Boom Caves](boom-caves/README.md) | Press Space to toss. Adjust aim and power with the arrows. | Esc pauses. Q saves and quits. |
| [Duck & Cover](duck-and-cover/README.md) | Z starts and lays an egg. Turn a corner with the arrows. X kicks. V pops your eggs with the remote. | Esc → ↑ → Z for Save + Exit |
| [Sprout Spout](sprout-spout/README.md) | A fits the bend and water flows automatically. Arrows move, X turns, B undoes. Y tests, replays or skips the pour. | Esc → ↑ → A to save and quit |
| [Sunken Summit](sunken-summit/README.md) | Choose with the arrows and Return. Tap Space to hop or hold it for a high jump. | Esc → ↑ → Return to save and quit |
| [Crate Quay](crate-quay/) | Arrows or WASD move. Z undoes, R restarts and Enter picks. | Esc → ↑ → Enter to save and exit |
| [Bellforge](bellforge/) | Move with arrows or WASD. Hold C to slash. Tap Z to roll through foes. M toggles sound. | Esc → ↑ → Enter to save and exit |
| [Siltwake](siltwake/) | In the browser, aim with arrows or WASD. Hold Space to dig, tap to switch a device or confirm. Z boosts and R steadies aim. Hold ↑ + Space + Z to reach the surface. G opens Build, L / R choose, Space places and Z removes. Tap X to cycle clockwise. Hold X, aim and release X to select. Release without aiming to cancel. Clockwise from the top, the wheel shows Fire, Lava, Water, Earth, Oil, Sand, Frost and Gas. Hold Y or V to spray. Pause for labeled controls. | Esc → ↑ → Space to save and exit |
| [Cairn Key](cairn-key/) | Move with arrows or WASD. Choose with ← →. C or Space confirms. Hold to attack. Z dodges or goes back. Enter pauses. | Enter → ↑ → Space to exit |
| [Quiver Deep](quiver-deep/) | Move with arrows or WASD. Tap C once per shot. Z dodges or goes back. Choose a bow with ← →, tap C to review and tap C again to confirm. Tap C to retry. | Esc → ↑ → C to quit. Resume at the stage entrance. |

## Saves and removal

Quit first. Copy each complete save folder separately and keep the original files together.

- **Pocket Digger.** [Keep the rescue checkpoints together](pocket-digger/PLAY.md#saves-and-removal). Version 2 leaves the earlier adventure’s saves in place and starts a separate game.
- **Monster Garden.** If the only post-upgrade checkpoint is damaged, back up the entire [save folder](monster-garden/README.md) with the game closed. To restore older progress, rename the original folder, recreate `Monster Garden/` and copy in only known-good `bed0.sav` or `bed1.sav` files. Reopen the current app.
- **Tiny Dungeon.** If saves are locked, quit and restore read access before reopening. If both files are damaged, [restore a backup](tiny-dungeon/README.md#saves-and-removal) before playing further.
- **Boom Caves.** Keep [both checkpoints](boom-caves/README.md#checkpoints) together. The game loads the highest valid checkpoint number across 1.0 and 1.1 saves.
- **Duck & Cover.** Keep both checkpoints together in [the pond folder](duck-and-cover/#saves-and-recovery). Save and exit restarts Adventure at the selected stage with full health.
- **Sprout Spout.** Keep both [bed checkpoints](sprout-spout/#saves-and-recovery) together. The game restores your pipes, tray, cursor, best stars and sound.
- **Bellforge.** Back up both room checkpoints in `~/Library/Application Support/LOVE/bellforge/forge/` on Mac. See [handheld backups](ANBERNIC.md#backups-and-removal).
- **Siltwake.** Back up [both world slots](siltwake/#saves-and-removal) for the cave, fluids and diver.
- **Cairn Key.** Runs last one session. Older quest and digging saves stay untouched in `~/Library/Application Support/Godot/app_userdata/Cairn Key/` on Mac.
- **Quiver Deep.** Keep [both stage checkpoints](quiver-deep/#saves-and-recovery) together in `~/Library/Application Support/Godot/app_userdata/Quiver Deep/` on Mac.
- **Crate Quay.** Keep [both pier checkpoints](crate-quay/#saves-and-removal) for progress and undo history.
- **Sunken Summit.** Keep the [rotating saves](sunken-summit/#saves-and-recovery) for all three climbs together. The game restores the last safe landing, lit beacons, strawberries and sound setting.

To remove a shortcut, trash only its entry in **Play**. To uninstall, quit and trash the app and any downloaded ZIP. Keep all save folders to preserve progress.

## Build from source

Duck & Cover, Sprout Spout, Crate Quay, Bellforge and Sunken Summit use built-in Mac tools to build their LÖVE archives. The Duck & Cover, Sprout Spout, Crate Quay and Bellforge builders write to `build/knulli/ports/`. The standalone Sunken Summit preview includes artwork and a sample menu entry under `sunken-summit/build/knulli/`. Sync builds all selected games under `build/knulli/ports/`.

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
| [Sunken Summit](sunken-summit/#build-and-launch) | `/bin/bash sunken-summit/packaging/portmaster/build.sh` |
| [Crate Quay](crate-quay/) | `./crate-quay/packaging/portmaster/build.sh` |
| [Bellforge](bellforge/) | `/bin/bash bellforge/packaging/portmaster/build.sh` |
| [Siltwake handheld pack](siltwake/) | `bash handheld/native/build.sh siltwake` |
| [Cairn Key handheld pack](ANBERNIC.md#cairn-key) | `/bin/bash cairn-key/packaging/portmaster/build.sh` |
| [Quiver Deep handheld pack](ANBERNIC.md#quiver-deep) | `/bin/bash quiver-deep/packaging/portmaster/build.sh` |

</details>

## License

The [MIT License](LICENSE) covers the original code, documentation and assets
(including artwork, screenshots and sound effects) to the extent the contributors
hold the rights to license them. Third-party software, fonts and other materials
retain their own terms. When redistributing a game or build, include the MIT
notice and the applicable third-party notices.
