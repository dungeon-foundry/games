# Siltwake — The Sunken City

The city is trapped under five layers of stone. Dig paths for water to wake its three engines, bring the lost divers home and ride the city back to sunlight.

![The diver breaks cooled rock above a hydraulic engine in the Magma Depths.](screenshots/gameplay.png)

## First dive

The gold square on the chart is you. Blue corners mark the camera. Look for cream dots for friends, a mint house for home and three pink engine lights. A filled engine stays lit even if you pump its water back out. The gray bell in the southeast turns green when the reactor is ready.

1. **Crystal Caverns** — On handheld, hold **→ + A** to walk up to the blue gem and swing through the sand. Touch the stranded diver to send them home.
2. **Sunken Mines** — Find the first brass tank southeast of home. Enter from above. Mine the floor beneath either spring to float the piston. In the west, open the bottom of the pool under the gold chest and touch the chest when dry for three gems.
3. **Buried Ruins** — Flip both pink levers outside the tank walls. Dig through each reservoir floor. Look for water under both shutters and watch the two side gauges.
4. **Magma Depths** — Enter the last tank from above and dig down to spill water on lava. Steam marks the new rock. Mine through it to flood the last engine.
5. **The Abyss** — Avoid the teeth, strike a creature with the pickaxe or drop sand onto its head. Use the green bell at the heart of the city. You can pause, save and resume the ascent.

Each engine needs eight bars on both gauges. The springs refill until it starts. Clear sand from the tank if it clogs. A low cut can empty a lake, a shallow one can skim the top and the pump can carry water uphill. The rim and brass walls resist the pickaxe. There is no air limit or fall damage. Heat and bites send you to the last engine you started or home, with a short grace period.

## Controls

| RG40XX H | Keyboard | Touch | Action |
|---|---|---|---|
| D-pad or left stick | Arrows or WASD | D-pad | Walk, swim, aim in eight directions and choose. Release to keep aiming. |
| A (east) | Space or C | B | Hold to swing the pickaxe. Tap to confirm. |
| B (south) | Z | A | Jet upward. Go back in menus. |
| X (north) | X | Y | Hold to aim without walking. Gravity and buoyancy still apply. |
| Y (west) | V | X | Use a nearby lever or reactor. Elsewhere, operate the pump. |
| Start | Esc or Enter | Pause | Pause or resume. At the ending, save and exit. |
| Hold M and tap Start | Esc → ↑ → Space | Pause → ↑ → B | Save and exit from play. |

In the browser, hold the left mouse button to swing the pickaxe and the right button to boost. The button diagrams follow the active controls. Release held buttons after a menu change.

## Diving and rescue

You can reach every depth from the start. Move close, aim in any of eight directions and hold the pickaxe button to mine rock and sand. Aim straight down to sink a shaft. Hold Jet to climb back out. Hold Aim to dig without walking.

The chart shows water, lava and unmined gems. Bright plus signs reveal two sealed crystal pockets. Hold Use within reach of water to fill the pump’s blue gauge. Release, aim and hold Use again to pour. Once empty, release before refilling.

Gems are optional. Each blue vein or rescued diver adds one to your total. Rescues light the town windows, extend the bridge and bring the town to life. Choose **Go Home** from Pause to visit, then **Return to Dive** to go back.

## Build and play

- Run `bash handheld/native/build.sh siltwake` from the repository root with the [native tools](../handheld/native/NATIVE.md). The KNULLI pair under `build/knulli/ports/` is `Siltwake.sh` and `siltwake/`.
- [Preview and back up](../SYNC.md) with `./sync-knulli.sh siltwake` before using `./sync-knulli.sh --apply siltwake`. Launch from Ports.
- Run `python3 web/arcade.py preview` with the [arcade toolchain](../web/README.md). Open [Siltwake locally](http://127.0.0.1:8432/?play=siltwake) or choose it under Other Games.

## Saves and removal

The pickaxe update starts a fresh expedition once, with a safe shaft beneath the launch shelf. Later sessions resume the new expedition. The game leaves the original `siltwake-0.sav` and `siltwake-1.sav` files and the browser’s `pixel-arcade/1/siltwake` data untouched.

Pause freezes the cave. Progress saves on pause, major discoveries, every 15 seconds of play and on normal exit. The browser also tries to save when leaving the page. Wait for the gallery or Ports after **Save and Exit**. Use a single tab or copy at a time.

- **Handheld** — Back up both `siltwake/conf/siltwake-v2-0.sav` and `siltwake/conf/siltwake-v2-1.sav` together with the game closed. The launcher sets `XDG_DATA_HOME` to that private directory.
- **Browser** — The arcade keeps these slots in local storage under `pixel-arcade/2/siltwake` for this origin. Clearing site data removes them. There is no cloud sync.
- **Recovery** — Each SWC2 slot has a sequence number, checksum and run-length encoded terrain and water. The newest valid slot wins. If both slots fail validation, ordinary saves stay off until you restore a backup or confirm a new dive. Reload restores the diver at a clear position, along with collected gems, pump contents, rescues, switches, engines and city progress. A blocked landing moves you nearby or home. Momentum and particles reset.
- **Save failed** — Retry after freeing space. Unreadable or newer saves can block writes for the session. Back up the entire folder before repairing it or restoring known good slots with the game closed. A second M + Start retries. Leaving without saving requires a separate confirmation and loses unsaved changes.
- **Replay** — Choose **New Dive** from Pause or **Play Again** after the ascent and confirm with a fresh press. Cancel with Back. The browser’s confirmed **Reset save** removes only the two current slots.

After backup, remove only `roms/ports/Siltwake.sh` and `roms/ports/siltwake/`, then update gamelists. Keep shared runtimes, other games, the list and artwork. See [recovery](../SYNC.md#recovery).

## Frame rate

**FPS** counts completed SDL presentations during play. The first completion starts a fresh window after launch, resume or retry. Dashes stay up until at least one second has elapsed. The number rounds the subsequent completions divided by the full elapsed monotonic time, including slow frames. SDL2 counts returns from its void present call. Web counts successful SDL3 presents, at most one per animation callback even during simulation catch-up. Neither measures physical panel refresh or input latency.

**Flood benchmark** — From a fresh dive, hold **→ + A + B** for 160 ticks (about 2.7 seconds), until you reach the ceiling above the stone tooth in the first lake. Switch directly to **↓ + A** for 240 ticks (4 seconds). Watch the counter while the floor breaks and the waterfall pours down the steps. On the web use **→ + Space + Z**, then **↓ + Space**. The test below replays the exact timings.

## Implementation and checks

The 960×660 byte grid spans six screens across and six down. Each cell covers 2×2 scene pixels, or 4×4 display pixels. The 320×240 scene doubles to 640×480, with 20 scene pixels reserved at the top for the HUD. The integer camera tracks the suit on both axes, even at the rim. Only nearby terrain is drawn. The first tick checks the whole cave. After that, a bottom-up pass visits unsettled spans of each row, including those offscreen. Pickaxe swings, movement of the suit and flowing material wake nearby cells. A connected row of water can still draw from a distant feed or drain at either end. The pickaxe removes earth, cooled rock and sand. Touching lava consumes one drop to form rock and steam. Movement checks a five-by-seven-cell suit one axis at a time.

The handheld build uses the SDL3 adapter and SDL2 2.26.5 build libraries. The browser uses Emscripten 7.0.5 and SDL3 3.4.2. Both target 60 simulation ticks per second. The arcade can run up to six ticks in one callback.

On Mac with SDL2, Clang and pkg-config, run `bash siltwake/tests/run.sh`. The silent dummy-driver test plays through with both virtual D-pad and stick, checks the rim, offscreen flow, collision, engines, rescues, the pump, rotating saves, failed writes, M + Start, menus, replay and FPS timing, and writes raw frames under ignored `build/`. It compares a draining lake against full scans and measures paced software presentation. A separate optimized benchmark runs 1,200 ticks per process for the route, flood and synthetic full-grid turbulence. It reports process CPU time per tick, peak resident memory and elapsed simulation, draw and combined frame times. Frame times exclude setup and SDL presentation. Device controls, performance, suspend and return to Ports remain untested.
