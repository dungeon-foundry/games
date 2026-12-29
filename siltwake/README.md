# Siltwake

Explore an underground world with a pickaxe, a jet and a water pump. Follow a twisting shaft, dig your own shortcut or cut a lake loose and ride the waterfall.

![Steam lifts the diver over a lava pool beside a shelf of gold in the Crystal Caverns.](screenshots/gameplay.png)

## Finding your way

You start on a dry shelf. The diver stays in the center of the screen. On the chart, gold marks you, pale blue corners show the view and mint marks home. Look for blue pools, orange sand and red lava. The chart samples the cave, so narrow passages and thin seams can be hard to see.

Try digging straight down from the dry shelf, then hold Boost to fly back up. The brass home pad and the outer rim resist the pickaxe. To the left is a dune. Follow the upper passage right to a lake, then keep going east for a lava pool and gold.

- **Sand and water** — Cut a notch near a sandy lake bed. Flow can carry grains out through the gap, widening the channel. Sand sinks through water and piles up downstream as the current fades. Still pools leave their banks alone.
- **Logs** — Land on a log from above. It rises and falls with the water at that spot. Walk off, boost away or hold ↓ to slip through.
- **Steam** — Take water from the lake and pour it on lava. A drop hardens one cell of lava into rock you can mine. The white plume lifts you for a few seconds. Walls and ceilings block the steam.
- **Gold** — Dig out the thin shelf beneath the bright yellow pile. Lava melts the gold one layer at a time, adding one cell of flowing lava per grain. Cut an outlet to let the pool spill.

Beyond the opening, each world has its own paths and deposits. Look for high chimneys in the Crystal Caverns, stepped tunnels in the Sunken Mines, round chambers in the Buried Ruins, hot fissures in the Magma Depths and deep pools in the dark Abyss.

## Controls

| RG40XX H | Keyboard | Touch | Action |
|---|---|---|---|
| D-pad or left stick | Arrows or WASD | D-pad | Walk, swim, aim in eight directions and choose. Release to keep aiming. |
| A (east) | Space or C | B | Hold to swing the pickaxe. Tap to confirm. |
| B (south) | Z | A | Boost upward. Go back in menus. |
| X (north) | X | Y | Hold to aim without walking. Gravity and buoyancy still apply. |
| Y (west) | V | X | Hold near water to fill the pump. Release, aim and hold again to pour. |
| Start | Esc or Enter | Pause | Pause or resume. |
| Hold M and tap Start | Esc → ↑ → Space | Pause → ↑ → B | Save and exit from play. |

The blue bar shows the pump contents. Release the button before refilling. In the browser, hold the left mouse button to mine or the right button to boost. Button diagrams follow the active controls. Release held buttons after a menu change.

## Returning and starting fresh

- **Resume** continues your cave. Opening the game again restores the latest save.
- **Go Home** takes you to the starting pad. Near home, choose **Return to Dive** to go back. A shallow trip keeps your deeper return point. If sand buries the spot, you land nearby or stay home.
- **Heat** sends you home with brief protection. Your tunnels and flowing water stay in place. There is no air limit or fall damage.
- **New World** replaces the current cave. Pause, choose **New World**, move right from **Cancel** to **Replace** and confirm with a fresh press. Back or Start cancels. Back up your save first to keep a copy of the old cave.

## Build and play

- Run `bash handheld/native/build.sh siltwake` from the repository root with the [native tools](../handheld/native/NATIVE.md). The KNULLI pair under `build/knulli/ports/` is `Siltwake.sh` and `siltwake/`.
- [Preview and back up](../SYNC.md) with `./sync-knulli.sh siltwake` before using `./sync-knulli.sh --apply siltwake`. Launch from Ports.
- Run `python3 web/arcade.py preview` with the [arcade toolchain](../web/README.md). Open [Siltwake locally](http://127.0.0.1:8432/?play=siltwake) or choose it under Other Games.

## Saves and removal

This version starts a fresh cave once. It leaves earlier files and browser keys untouched. The game saves when creating a world, on pause, on recall or heat recovery, every 15 seconds of play and on normal exit. The browser also tries to save when leaving the page. Wait for Ports or the gallery after **Save and Exit**. Use one tab or copy at a time.

- **Handheld** — Back up both `siltwake/conf/siltwake-v3-0.sav` and `siltwake/conf/siltwake-v3-1.sav` together with the game closed.
- **Browser** — The arcade stores both slots under `pixel-arcade/3/siltwake` in local storage for this origin. Confirming **Reset save** removes the current slots. There is no cloud sync.
- **Recovery** — Each SWC3 slot contains a sequence number, checksum, world seed, simulation state, compressed material grid, log positions, active steam vents, diver position, aim, pump contents and return point. The newest valid slot wins. Reload resets momentum and particles. A blocked landing moves you nearby or home. If both slots are damaged, restore a backup or confirm **New World**.
- **Save failed** — Check free space and retry. Unreadable or newer saves can prevent writes. Back up the entire folder before repairs. A second M + Start retries. Leaving without saving requires a separate confirmation and loses unsaved changes.

After backup, remove only `roms/ports/Siltwake.sh` and `roms/ports/siltwake/`, then update gamelists. Keep shared runtimes, other games, the list and artwork. See [recovery](../SYNC.md#recovery).

## Implementation and checks

The 1344×960 material grid uses one byte per cell. A cell spans 2×2 scene pixels or 4×4 display pixels at 640×480. The game draws nearby terrain and samples the whole map. The first simulation tick scans the full cave. Later ticks update unsettled spans, including offscreen flows. Both builds target 60 simulation ticks per second.

To bound handheld drawing and save costs, the game tracks up to 16 steam vents. Every water contact still hardens lava. When the slots fill, plumes that reach the diver take priority, followed by nearby open shafts. Distant or blocked plumes can disappear early or never appear.

On Mac with SDL2, Clang and pkg-config, run `bash siltwake/tests/run.sh`. The silent, headless suite uses disposable saves and virtual controls. It checks generated layouts with the five-by-seven-cell suit, compares active spans with full scans, checks erosion, riding, gold and steam, soaks multiple worlds with pumping and mining, exercises recovery and save failures, and captures gameplay under `build/siltwake/`. Separate 1,200-tick benchmarks report simulation and drawing time and peak resident memory for mining, flooding and synthetic full-grid turbulence. They exclude SDL presentation. Device performance, controls, suspend and return to Ports remain untested.
