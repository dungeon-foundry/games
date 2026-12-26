# Butter Peak

Carry a pat of butter up a mountain of fresh bread and make the giant waffle smile.

![A blue mouse leaps from a roll toward a steaming waffle above the bakery roofs.](screenshots/gameplay.png)

## First climb

Start on the picnic blanket. Move right and tap **B** for the baguette. Run along it, tap **B** to hop to the round roll, then **hold B** on a running jump toward the slice of toast. Steer in the air. Aim for the bright top crusts.

| First hop | A second chance |
|:---:|:---:|
| ![The picnic blanket, movement arrows and physical B jump hint.](screenshots/intro.png) | ![A B kick hint appears as the mouse slides down the left crust of a slice of toast.](screenshots/wall.png) |

Missed it? Turn back onto a thin breadstick, or press toward a toast wall to slide. Tap **B** there to kick away, then steer back over the edge. You can climb all four screens with ordinary jumps. Look for one shortcut on each screen and four strawberries for the waffle. Every lower landing stays in place, all the way to the blanket.

## Buttons

These are the letters printed on the RG40XX H. The game starts in play. When the waffle smiles, **B** starts a fresh climb immediately.

| Handheld | Keyboard | Action |
|---|---|---|
| D-pad or left stick | Arrows or WASD | Left and right to run and steer. Up and down to choose in Pause. |
| **B** · bottom | Space | Jump, wall kick, back from Pause, play again after the smile |
| **A** · right | Return | Choose the highlighted picture in Pause |
| **X** · top | X | Toggle the frame meter while paused |
| **Y** · left | Y | Toggle sound while paused |
| Start | Esc | Pause or resume |
| Select | M | Mute or restore sound |

![Pause with resume, replay, save and exit, and four physical button pictures.](screenshots/pause.png)

**Start → ↑ → A** saves and exits. Choose the curved arrow for a fresh climb. The stick engages at 52%. Return both axes to 32% or less between menu choices or after switching screens. If the stick drifts, use the D-pad and center the stick before switching back. Losing focus or a controller pauses the game. Reconnect, center and press Start.

<details>
<summary>At the summit</summary>

![The butter has melted into a smile and four collected strawberries sit on the waffle.](screenshots/smile.png)

</details>

## Build and launch

Run this from the Games root with the built-in macOS tools.

```sh
/bin/bash butter-peak/packaging/portmaster/build.sh
```

The [builder](packaging/portmaster/build.sh) prints the local output folder. The standalone preview stays under `butter-peak/build/knulli/`.

```text
Butter Peak.entry.xml
ports/
  Butter Peak.sh
  butterpeak/ButterPeak-0.1.0.love
  images/butterpeak-gameplay-<16 hex digits>.png
```

- **KNULLI** — Follow the [sync and backup guide](../SYNC.md). Preview with `./sync-knulli.sh butterpeak` and check the destination. Use `./sync-knulli.sh --apply butterpeak` to build and install this game, picture and menu entry. The standalone XML is a sample. Keep the shared gamelist. Refresh the list and open **Ports → Butter Peak**.
- **PortMaster** supplies the aarch64 LÖVE 11.5 runtime. The [launcher](packaging/portmaster/Butter%20Peak.sh) reads its `runtimes/love_11.5/love.txt`, keeps supplied SDL mappings, then tries KNULLI's generated database and finally a process-local RG40XX H mapping. See the [runtime notes](../ANBERNIC.md#tiny-dungeon-runtime-details). If launch fails, check `butterpeak/log.txt` for the runtime error or the latest `Butter Peak graphics` line.
- **Desktop** with a trusted LÖVE 11.5 installation can open the archive or run `love butter-peak/game`. The development checks below use an offscreen SDL2 host.

One player, offline, 640×480, 60 simulation updates per second. The game uses one nearest-filtered sprite sheet painted at startup and eight short synthesized effects. The Lua source, lettering, illustrations and effects are original to this game. No music, external art, fonts or runtime binaries ship in the archive.

## Saves and recovery

Save and exit remembers the last safe footing, berries and sound setting. Leaving during a jump restores the takeoff ledge. Leaving after reaching the waffle restores its smile. Replay starts with no berries and keeps the sound setting.

| Platform | Back up the entire folder |
|---|---|
| KNULLI | `roms/ports/butterpeak/conf/love/butter-peak/climb/` |
| macOS LÖVE | `~/Library/Application Support/LOVE/butter-peak/climb/` |

The game alternates `pat0.dat` and `pat1.dat`. A damaged record can fall back to the last good one. Unknown formats, unreadable files or a damaged pair block writes. On a save error choose the circular arrow to retry, **B** to go back, or the crossed door to quit without saving. Check free space and storage access. Reopen after restoring access.

Quit before backing up or restoring. Keep the old folder aside and restore a known-good pair together. Preserve `conf/` on updates. To remove the port after backup, remove only `Butter Peak.sh` and `butterpeak/`. Keep the shared runtime, menu and artwork.

See the [local checks and remaining handheld work](TESTING.md).
