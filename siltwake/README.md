# Siltwake

Blast through the cave, touch all three pink lamp cores and swim or jet into the lit diving bell.

![A brass diver opens the first dune beside the blue reservoir.](screenshots/gameplay.png)

Tap **A** immediately to crack the wall under the sand. Follow the slide down or jet across the gap. A hole near the top of the blue lake lets you swim in. Cut through the bottom to flood the lower tunnels instead. The water can lift you to a high ledge. There's no air limit or fall damage.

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

## Implementation and checks

SDL handles the display, controller mapping, events and timing. A fixed 160×110 byte grid is both the persistent collision map and the material simulation. A rigid-body shape per grain or rebuilding a mesh on every shot would add work each frame. A bottom-up pass moves sand into space or swaps it with water. Water falls and spreads along connected rows. The model conserves water and approximates flow without solving for pressure. Blasts remove only earth and sand. Movement checks a five-by-seven-cell suit, one axis at a time. The 320×240 pixel scene scales exactly twice to 640×480. All artwork is drawn by the game.

On Mac with SDL2, Clang and pkg-config, run `bash siltwake/tests/run.sh`. The dummy-driver test plays the cave twice using a virtual controller, checks material counts, pits, an enclosed suit, retry and exit, writes raw frames under ignored `build/` and times 1,200 active simulation and drawing ticks. That excludes presentation and input latency. Device controls, performance, suspend and return to Ports remain untested.
