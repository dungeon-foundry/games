# Sprout Spout

Join the otter's pipes and send a drink to the sleepy sprout.

**Press A.** The first bend fits right into the gap and the water starts flowing. Watch the bubbles reach the pot and the flower stick out its tongue. Press **A** to meet the next sprout, or **B** to keep tinkering with this bed.

| Fit the bend | Wake the flower |
|:---:|:---:|
| ![A pale bend and an A button show where to join the two pipes.](screenshots/first-bend.png) | ![The otter throws up its paws and a pink flower winks above the filled pipes.](screenshots/bloom.png) |

## Follow the drop

Dots show where the water will go. The drop marks the end of the route. As soon as the pipes join the tap to the pot, follow the big white bubble. The pipe fills behind it and stays still. The big piece in the tray goes first. The next two slide toward it. Put a new piece over an old one whenever you like. Every tray has a straight and a bend. Turn a pipe to go around stones.

**Press Y to test an unfinished route.** A leak wiggles and points to the gap. Your pieces stay put. Follow the little button hints in the first few beds. Later, rest for five seconds to see a suggestion. There is no countdown.

| Fix a leak | Try a detour |
|:---:|:---:|
| ![A red arrow and a splash mark a missing bend.](screenshots/leak.png) | ![White bubbles round a bend in bed nine. The filled pipe behind them is bright and the dry pipe ahead is dark.](screenshots/gameplay.png) |

## Buttons

Use the letters printed on the RG40XX H. For each menu choice, tap the D-pad or nudge the stick and let it center. The D-pad works even if the stick rests slightly off center. On the board, hold to keep moving or move diagonally.

| Handheld | Keyboard | What it does |
|---|---|---|
| D-pad or left stick | Arrows | Move or choose |
| **A** · right | A | Place or replace a pipe, choose, advance after a bloom |
| **B** · bottom | B | Undo the last change, go back, or return to a blooming bed |
| **X** · top | X | Turn the pipe here, or turn the preview on bare soil |
| **Y** · left | Y | Test a route or replay it after B. During a pour, skip to the end |
| Start | Esc or Return | Pause, see the picture guide, resume |
| Select | M | Toggle sound |

**Start → ↑ → A** saves and quits from play. In Pause, choose the grid to revisit a bed, the round arrow to restart or the speaker for sound. Restarting or leaving an edited bed asks first. **B** cancels. Losing focus or unplugging the active pad pauses play.

## Grow the garden

One bloom unlocks the next bed. A flower earns one star, plus one for each star the water passes through. To try for all three after a bloom, press **B** and change the route. Water starts again when you reconnect the pipes. After three stars, **B** returns to the board and highlights **Y** to replay the pour. Your best score stays on the map.

There are **108 short beds in nine gardens**, from the windmill to the festival. Some have pipes to fix, others give you open soil. At the end, choose the die with **A** for **Mix**, or the grid with **B** to revisit the gardens. Mix cycles through 96 remixed layouts with reflected routes, swapped ends or extra stones. Advance with three stars to grow a streak. A shorter route resets the streak and keeps your record.

| Button guide | Moonlit garden |
|:---:|:---:|
| ![Pause shows four buttons in their physical positions, plus a grid, restart, sound and exit.](screenshots/controls.png) | ![On a moonlit bed, the bubbles have passed the first star and are heading toward the second.](screenshots/moon.png) |

## Build and play

From the project root on a Mac, use the [builder](packaging/portmaster/build.sh). It needs only built-in tools and works offline.

```sh
./sprout-spout/packaging/portmaster/build.sh
```

It creates `Sprout Spout.sh` beside `sproutspout/SproutSpout-1.0.2.love` under `build/knulli/ports/`. The archive contains only [game Lua files](game/), with fixed order, permissions and timestamps.

- **Mac** — Open the archive in LÖVE 11.5 or run `love sprout-spout/game` from the repository root.
- **KNULLI** — Use the installed aarch64 PortMaster LÖVE 11.5 runtime. Follow the [handheld setup](../ANBERNIC.md#sprout-spout) and [sync guide](../SYNC.md). Preview with `./sync-knulli.sh sproutspout`. Check backups and destination before `./sync-knulli.sh --apply sproutspout`. The [launcher](packaging/portmaster/Sprout%20Spout.sh) honors supplied SDL mappings, then the generated controller database, then the shared RG40XX H fallback for this process. Check `sproutspout/log.txt` if launch fails.

One player, offline, 640×480. All pixel art, lettering, puzzles and short synthesized effects are original. No music, external assets, bundled runtime, accounts, telemetry or network access. [Desktop checks and hardware gaps](VERIFICATION.md) cover the package, controls and playthroughs.

## Saves and recovery

The game alternates `bed0.sav` and `bed1.sav`. It saves after a short rest following an edit, on a bloom, when starting a bed and on exit. It remembers the board, tray, cursor, best stars, Mix round and records, and sound setting. An interrupted winning pour starts over when you reopen the game. A saved bloom stays in bloom. If you pressed **B** after the bloom, the bed reopens for editing. Undo history lasts for this visit only. The save contains game numbers and a checksum, with no personal data.

| Platform | Back up the entire folder with the game closed |
|---|---|
| KNULLI | `/userdata/roms/ports/sproutspout/conf/love/sprout-spout/beds/` |
| Mac | `~/Library/Application Support/LOVE/sprout-spout/beds/` |

Version 1.0.2 reads older SS1 saves and writes SS2. An older connected bed saved outside the bloom starts a pour on first load. Back up both slots before upgrading. Earlier builds cannot read SS2.

A red **!** means a checkpoint needs attention. The newest valid copy wins. A damaged slot can be replaced when a good one survives. If neither existing slot is valid, a file cannot be read, or another version's format is present, the game protects the files from writes. On a failed exit, **A** retries saving, **B** returns to play, and **↓ → A** leaves without saving.

Keep both slots together. To recover, quit, set the current folder aside, restore a known-good backup and reopen the same or a compatible newer build. Never run two copies at once. For removal, keep the backup and follow [Backups and removal](../ANBERNIC.md#backups-and-removal). Leave the shared runtime and other games in place.
