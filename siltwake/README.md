# Siltwake

Blast through the cave, touch all three pink lamp cores and swim or jet into the lit diving bell.

![The diver follows water through the blasted floor of the first reservoir.](screenshots/gameplay.png)

The diver stays in the center. On the chart at upper left, **gold is you**, pink marks the remaining cores and the gray bell turns green when it opens. The blue corners mark your view. The chart shows directions through solid rock, so you can choose your own route.

Hold **→ + A** (web **→ + Space**) for three blasts to break through the shelf and spill sand onto the bridge below. Or head left through the broken arch to find a core above the western pool. Descend through the gaps in the broken arches to find a second core between the forks of the deep western lake. The third sits among three stone needles in the high eastern reservoir. Follow the staircase below the hanging lake to the bell in the southeast.

Jet over a lake to keep it intact, skim water off the top with a side cut or blast through the floor to flood the steps below. You can ride the water back up. There's no air limit or fall damage.

## Controls

| RG40XX H | Keyboard | Action |
|---|---|---|
| D-pad or left stick | Arrows or WASD | Walk and aim in eight directions. Release to keep aiming that way. Swim up or down. |
| A (east) | Space or C | Blast at the crosshair. Hold to keep digging. Confirm in menus. |
| B (south) | Z | Jet upward. Hold for repeated bursts. Go back in menus. |
| X (north) | X | Hold while aiming to stop walking. Gravity and buoyancy still apply. |
| Start | Esc or Enter | Pause or resume. After winning, exit. |
| Hold M and tap Start | Pause → ↑ → Space | Exit the dive. |

On the web, left click blasts and right click boosts. The small diagrams follow the active controls. The slots at the top light up to match the cores. When all three are lit, look for the green hatch. After the dive, release fire and press again at **Again**.

If sand buries you, hold up and blast, then hold the jet. The rim, cores and bell survive every blast. **Pause → Retry → A** requires a second, fresh confirmation. B cancels. There is no automatic reset.

## Build and play

- Run `bash handheld/native/build.sh siltwake` from the repository root with the [native tools](../handheld/native/NATIVE.md). The KNULLI pair under `build/knulli/ports/` is `Siltwake.sh` and `siltwake/`.
- [Preview and back up](../SYNC.md) with `./sync-knulli.sh siltwake` before using `./sync-knulli.sh --apply siltwake`. Launch from Ports.
- Run `python3 web/arcade.py preview` with the [arcade toolchain](../web/README.md). Open [Siltwake locally](http://127.0.0.1:8432/?play=siltwake) or choose it under Other Games.

## Saves and removal

One cave per session. Pause freezes the entire cave. Retry, exit or a page reload loses the dive. There are no save files, browser checkpoints, network services or audio tracks. The native launcher may create an empty `conf/` directory. Quit and back up the Ports list, artwork and any custom files. Remove only `roms/ports/Siltwake.sh` and `roms/ports/siltwake/`, then update gamelists. Keep shared runtimes, other games, the list and artwork. See [recovery](../SYNC.md#recovery).

## Frame rate

**FPS** counts completed SDL presentations during play. The first completion starts a fresh window after launch, resume or retry. Dashes stay up until at least one second has elapsed. The number rounds the subsequent completions divided by the full elapsed monotonic time, including slow frames. SDL2 counts returns from its void present call. Web counts successful SDL3 presents, at most one per animation callback even during simulation catch-up. Neither measures physical panel refresh or input latency.

**Flood benchmark** — From a fresh dive, hold **→ + A + B** for 160 ticks (about 2.7 seconds), until you are above the stone tooth in the first lake. Switch directly to **↓ + A** for 240 ticks (4 seconds). Watch the counter while the floor breaks and the waterfall pours down the steps. On the web use **→ + Space + Z**, then **↓ + Space**. The test below replays the exact timings.

## Implementation and checks

The 960×660 byte grid spans six screens across and six down. Each cell covers 2×2 scene pixels, or 4×4 display pixels. The 320×240 scene doubles to 640×480, with 20 scene pixels reserved at the top for the HUD. The integer camera tracks the suit on both axes, even at the rim. Only nearby terrain is drawn. The first tick checks the whole cave. After that, a bottom-up pass visits unsettled spans of each row, including those offscreen. Blasts, movement of the suit and flowing material wake nearby cells. A connected row of water can still draw from a distant feed or drain at either end. Blasts remove only earth and sand. Movement checks a five-by-seven-cell suit one axis at a time.

The handheld build uses the SDL3 adapter and SDL2 2.26.5 build libraries. The browser uses Emscripten 7.0.5 and SDL3 3.4.2. Both target 60 simulation ticks per second. The arcade can run up to six ticks in one callback.

On Mac with SDL2, Clang and pkg-config, run `bash siltwake/tests/run.sh`. The silent dummy-driver test plays through with both virtual D-pad and stick, checks the rim, offscreen flow, collision, menus, replay and FPS timing, and writes raw frames under ignored `build/`. It compares a draining lake against full scans and measures paced software presentation. A separate optimized benchmark runs 1,200 ticks per process for the route, flood and synthetic full-grid turbulence. It reports process CPU time per tick, peak resident memory and elapsed simulation, draw and combined frame times. Frame times exclude setup and SDL presentation. Device controls, performance, suspend and return to Ports remain untested.
