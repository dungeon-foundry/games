<a id="butter-peak"></a>

# Sunken Summit

Carry the butter through 60 screens of sunken ruins to wake the sleeping sun.

![The mouse jumps between waterfalls beside the old water wheel.](screenshots/gameplay.png)

## First climb

Run right and tap **B** twice, once from the shore and again from the first stone. Then **hold B** to reach the tall pillar. Aim for the gold edges. You can jump through them from underneath.

| First hop | A second chance |
|:---:|:---:|
| ![Koi swim by the shore behind the direction arrows and B jump hint.](screenshots/intro.png) | ![The mouse slides down a pillar. The B arrow points away from the wall.](screenshots/wall.png) |

Missed it? Steer back toward a lower stone. Press toward a pillar to slide and tap **B** to kick away. You can climb the whole way with ordinary jumps. You can also fall the entire way back to shore. Pause freezes the action even in midair.

The little sun counts screens as you climb. Pass the stone guardians, look for the bells in the drowned gate and follow the waterfalls to the hanging gardens. Above the flowers, look for red flags at the sun temple. Try jumping over a low pair of leaves in one go. Take a side path to find a berry. All 12 are optional.

## Buttons

These are the letters printed on the RG40XX H. The game starts in play. When the sun smiles, **B** starts a fresh climb immediately.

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

![The mouse wears a crown. The butter has melted into a smile on the sun, surrounded by twelve berries.](screenshots/smile.png)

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
  butterpeak/ButterPeak-0.2.0.love
  images/butterpeak-gameplay-<16 hex digits>.png
```

- **KNULLI** — Follow the [sync and backup guide](../SYNC.md). Preview with `./sync-knulli.sh butterpeak` and check the destination. Use `./sync-knulli.sh --apply butterpeak` to build and install this game, picture and menu entry. The standalone XML is a sample. Keep the shared gamelist. Refresh the list and open **Ports → Sunken Summit**.
- **PortMaster** supplies the aarch64 LÖVE 11.5 runtime. The [launcher](packaging/portmaster/Butter%20Peak.sh) reads its `runtimes/love_11.5/love.txt`, keeps supplied SDL mappings, then tries KNULLI's generated database and finally a process-local RG40XX H mapping. See the [runtime notes](../ANBERNIC.md#tiny-dungeon-runtime-details). If launch fails, check `butterpeak/log.txt` for the runtime error or the latest `Sunken Summit graphics` line.
- **Web** — Open Sunken Summit in the [local arcade](../web/). Use arrows and Space. The browser also accepts Z to jump and C to choose. Keep the same site and port to resume.
- **Desktop** with a trusted LÖVE 11.5 installation can open the archive or run `love butter-peak/game`. The development checks below use an offscreen SDL2 host.

One player, offline, 640×480, 60 simulation updates per second. The game uses one nearest-filtered sprite sheet painted at startup and eight short synthesized effects. The Lua source, lettering, illustrations and effects are original to this game. No music, external art, fonts or runtime binaries ship in the archive.

## Saves and recovery

Save and exit remembers the last safe footing, berries and sound setting. Leaving during a jump restores the takeoff ledge. Leaving after reaching the temple restores the smiling sun. Replay starts with no berries and keeps the sound setting.

| Platform | Back up the entire folder |
|---|---|
| KNULLI | `roms/ports/butterpeak/conf/love/butter-peak/climb/` |
| macOS LÖVE | `~/Library/Application Support/LOVE/butter-peak/climb/` |

Back up both files before upgrading from 0.1.0. The game checks the old landing and finds the closest point at the same fraction of the new climb. A finished climb stays finished. Each of the four original berry spots keeps its credit in the first four spots of the new twelve-berry ring. The eight extra spots start empty. The sound setting carries over. The next save writes the new format to the alternate slot. Keep your backup for downgrades. The browser uses the same records in site storage and saves automatically on safe ground, pickups and sound changes.

The game alternates `pat0.dat` and `pat1.dat`. A damaged record can fall back to the last good one. Unknown formats, unreadable files or a damaged pair block writes. On a save error choose the circular arrow to retry, **B** to go back, or the crossed door to quit without saving. Check free space and storage access. Reopen after restoring access.

Quit before backing up or restoring. Keep the old folder aside and restore a known-good pair together. Preserve `conf/` on updates. To remove the port after backup, remove only `Butter Peak.sh` and `butterpeak/`. Keep the shared runtime, menu and artwork.

See the [local checks and remaining handheld work](TESTING.md).
