# Sunken Summit

Carry a lantern up three drowned lighthouse towers. Light the summit beacons in any order to bring the boat home through the fog. Each 60-screen climb has 12 strawberries. Pick as many as you like. The boat only needs the beacons.

![The hunter jumps toward a glowing strawberry between waterfalls.](screenshots/gameplay.png)

## Choose a climb

Move left or right and press **A** (Return) to start or resume. More peaks mean tighter jumps. Each picture shows your strawberry count and saved screen, or **Summit** after victory. **Start → Climbs → A** saves your footing and returns here.

- **Sunken Ruins** starts with five screens of wide stones. Later jumps need a little more run-up. Cracked stones give you extra time to jump.
- **Frost Ridge** has narrower landings and blue ice with hanging icicles. Even from the middle, a running landing can carry you off the far edge. Steer back early to brake or jump as you slide. Watch the snow and arrow. Three flakes count down to a gust, then two arrows mean the wind pushes you in the air. Wait on a solid stone for calm.
- **Ember Chasm** has the tightest jumps. Ice survives in patches. Striped planks tip toward the side where you land. The first plank starts sliding you downhill after half a second. Jump sooner on higher planks. Each plank levels out when you leave.

## First climb

Run right and tap **B** twice, once from the shore and again from the first stone. Then **hold B** to reach the tall pillar. Aim for the gold edges. You can jump through them from underneath.

| First hop | A second chance |
|:---:|:---:|
| ![Koi swim by the shore behind the direction arrows and B jump hint.](screenshots/intro.png) | ![The relic hunter slides down a pillar. The B arrow points away from the wall.](screenshots/wall.png) |

Missed it? Steer back toward a lower stone. Press toward a pillar to slide and tap **B** to kick away. You can climb the whole way with ordinary jumps. You can also fall the entire way back to shore. Pause freezes the action even in midair.

The little sun counts screens as you climb. Pass the stone guardians, look for the bells in the drowned gate and follow the waterfalls to the hanging gardens. Above the flowers, look for red flags at the sun temple. Try jumping over a low pair of leaves in one go. For a long crossing, get a running start and hold **B** just before the edge. Steer back to brake over the gold lip.

There are **12 optional strawberries**, one every five screens starting on screen 3. Look to the opposite side of the main path for a small stone with a pink star. Jump out from the fork below it. On Sunken Ruins, touching down on the star stone collects the strawberry.

On Frost Ridge and Ember Chasm, look for **BRAKE**. Take a running jump, then let go of the direction or steer back so you stop or turn on the star. The strawberry arcs into your lantern and reappears in the beam at the summit. Sliding straight off leaves the strawberry in place and keeps your previous checkpoint. Run back across the star and hold **B** to reach the small stone opposite.

On the two harder climbs, a missed jump out toward a strawberry drops you onto a wide bank. Climb back one step on Frost Ridge or three in Ember Chasm. You keep your strawberries. Take the other fork to skip the detour.

Watch for **cracked stones**. In Sunken Ruins, the first is above a safe catch on screen 10. It gives you 2½ seconds after landing. Later ones give you 1½ seconds. On Frost and Ember, those times are halved. Take your jump before the stone falls apart. Dust gathers just before it returns after two seconds of play. Pause stops the clock. Your checkpoint stays on permanent ground.

The counter shows strawberries collected out of 12. Read the marks from shore to summit, left to right. **✓** means collected, **×** means you landed above a strawberry without picking it up, and **○** means ahead. Pause to see the key. A miss stays marked through falls and reloads. Before reaching the altar, drop back down to try again. The final count stays on the victory screen.

## Buttons

These are the letters printed on the RG40XX H. When the beacon lights, **B** starts a fresh climb immediately.

| Handheld | Keyboard | Action |
|---|---|---|
| D-pad or left stick | Arrows or WASD | Left and right to run and steer. Up and down to choose in Pause. |
| **B** · bottom | Space | Jump, wall kick, back from Pause, play again after the beacon |
| **A** · right | Return | Choose a climb or a Pause action |
| **X** · top | X | Toggle the frame meter while paused |
| **Y** · left | Y | Toggle sound while paused |
| Start | Esc | Pause or resume |
| Select | M | Mute or restore sound |

**Start → ↑ → A** saves and exits. Choose the curved arrow for a fresh climb. The stick engages at 52%. Return both axes to 32% or less between menu choices or after switching screens. If the stick drifts, use the D-pad and center the stick before switching back. Losing focus or a controller pauses the game. Reconnect, center and press Start.

<details>
<summary>At the summit</summary>

![Twelve strawberries join the lighthouse beam above the fog.](screenshots/beacon.png)

![With three beacons alight, the boat reaches the village.](screenshots/home.png)

</details>

## Build and launch

Run this from the Games root with the built-in macOS tools.

```sh
/bin/bash sunken-summit/packaging/portmaster/build.sh
```

The [builder](packaging/portmaster/build.sh) prints the local output folder. The standalone preview stays under `sunken-summit/build/knulli/`.

```text
Sunken Summit.entry.xml
ports/
  Sunken Summit.sh
  sunken-summit/SunkenSummit-1.0.0.love
  images/sunken-summit-gameplay-<16 hex digits>.png
```

- **KNULLI** — Follow the [sync and backup guide](../SYNC.md). Preview with `./sync-knulli.sh sunken-summit` and check the destination. Use `./sync-knulli.sh --apply sunken-summit` to build and install this game, picture and menu entry. The standalone XML is a sample. Keep the shared gamelist. Refresh the list and open **Ports → Sunken Summit**.
- **PortMaster** supplies the aarch64 LÖVE 11.5 runtime. The [launcher](packaging/portmaster/Sunken%20Summit.sh) reads its `runtimes/love_11.5/love.txt`, keeps supplied SDL mappings, then tries KNULLI's generated database and finally a process-local RG40XX H mapping. See the [runtime notes](../ANBERNIC.md#tiny-dungeon-runtime-details). If launch fails, check `sunken-summit/log.txt` for the runtime error or the latest `Sunken Summit graphics` line.
- **Web** — Open Sunken Summit in the [local arcade](../web/). Use arrows and Space. The browser also accepts Z to jump and C to choose. Keep the same site and port to resume.
- **Desktop** with a trusted LÖVE 11.5 installation can open the archive or run `love sunken-summit/game`. The development checks below use an offscreen SDL2 host.

One player, offline, 640×480, 60 simulation updates per second. The game uses one nearest-filtered sprite sheet painted at startup and eight short synthesized effects. The Lua source, lettering, illustrations and effects are original to this game. No music, external art, fonts or runtime binaries ship in the archive.

## Saves and recovery

Save and exit remembers the last safe footing, found and missed strawberries, and sound setting. Leaving during a jump restores the takeoff ledge. Returning to a summit shows its beacon. Replay resets that climb’s route and strawberries while keeping its beacon lit and sound setting intact. The arcade’s confirmed Reset save clears all three climbs.

| Platform | Back up the entire folder |
|---|---|
| KNULLI | `roms/ports/sunken-summit/conf/love/sunken-summit/climb/` |
| macOS LÖVE | `~/Library/Application Support/LOVE/sunken-summit/climb/` |

New climbs start at **0/12**. Existing Sunken Summit saves keep their counts and missed pickups. The browser saves automatically on safe ground, pickups and sound changes.

Sunken Ruins uses `summit0.dat` and `summit1.dat`. Frost Ridge and Ember Chasm use separate alternating pairs named `frost0.dat` / `frost1.dat` and `ember0.dat` / `ember1.dat` in the same folder. A damaged record can fall back to the last good one. Unknown formats, unreadable files or a damaged pair block writes. On a save error choose the circular arrow to retry, **B** to go back, or the crossed door to quit without saving. Check free space and storage access. Reopen after restoring access.

Quit before backing up or restoring. Keep the old folder aside and restore a known-good pair together. Preserve `conf/` on updates. After [sync](../SYNC.md#what-changes), the active launcher is `Sunken Summit.sh`. To remove the port after backup, remove only that launcher and `sunken-summit/`. Keep the shared runtime, menu, artwork and backups.

See the [local checks and remaining handheld work](TESTING.md).
