# Duck & Cover

Pop open crates, round up the peeps and lead them through the gate.

| Ripple Pier | Chaos in Mooncap Wood |
|:---:|:---:|
| ![The teapot duck rounds a corner toward a freed duckling.](screenshots/gameplay.png) | ![A heart and minus one show the crowned duck took a hit from a two-egg chain.](screenshots/rainbow.png) |

**Try it in ten seconds.** Choose the chick with **A**. Tap A again, walk two squares right and turn down. The glowing squares show where the egg will pop. Wait for the fire to fade, then grab the treat. Ducklings hide in ordinary crates. Pop the crates and walk over each freed duckling. Solid blocks stop a blast. A patterned crate breaks and protects the tile behind it. Other eggs can set off a chain.

## Buttons

Use the **D-pad or left stick** for play and every menu. Nudge once per choice and return to center. Move sideways on Adventure to revisit stages, on Battle to pick 1–3 rivals and on Hats to try one on. Each diagram highlights the printed **A**, **B** or **Y** next to its action icon. See the [hardware layout and SDL mapping](../ANBERNIC.md#quick-controller-check).

| RG40XX H | Mac | Action |
|---|---|---|
| D-pad / left stick | Arrows / WASD | Walk, turn or choose |
| **A · Egg** | Z / Space | Lay an egg, confirm, next stage or retry |
| **B · Kick** | X / Backspace | Kick the egg underfoot or ahead, stun a nearby small foe or go back |
| **Y · Pop** | V | Pop your eggs early after finding the remote |
| Start | Esc / Return | Pause or resume |
| Select | M | Toggle sound |

On the [web](../web/), left click or **Z** lays an egg. Right click or **X** kicks. **V** uses the remote. On touch screens use **B** for eggs, **A** to kick and **X** for the remote.

**Start → ↑ → A** saves and exits. Pause also offers a quick retry, the picture guide, sound and the main menu. Removing a controller or losing focus pauses play. Reconnect, center the stick and press Start.

Flick the stick from rest to walk one tile. Hold it through a corner to turn, or reverse mid-step. Center it to finish just the current step. The D-pad takes over immediately. Center the stick before switching back.

## Hearts and hits

Start or retry any mode with **two hearts**. Your own eggs, active foes and pink hazards can each cost one heart. Without healing, two separate hits end the attempt. Press **A** to retry. Heart pickups restore up to two hearts and Survival clears restore one, up to five. In Battle every duck has two hearts and crates never drop hearts.

- **−1 and a heart** beside the duck mean a heart was lost. Look for the same minus sign by the hearts at the top.
- **Steady sparkles and a shrinking line under the hearts** show the 2.5 seconds of protection after a hit. Keep moving. Frozen or stunned foes cannot hurt you on contact. Ghost lets you walk through crates and eggs, but you can still take damage. Peeps are safe even before you collect them.

## Pick a game

- **Adventure** — Rescue every chick and clear the grumps. Blast the marked lock and walk into the pool with the arrow. A clean run earns a star. Each of five worlds has six handmade stages and a boss. Watch for the frog's landing, the chef's rolling lane, the moth's starbursts, falling ice and the king's three-part fireworks. Each boss earns a hat.
- **Battle** — Be the last duck standing against one, two or three computer ducks. The fizzy flood closes in from the edges after a minute. Win to unlock the UFO.
- **Survival** — Clear wave after wave. Get a heart back between waves and face a boss every fifth wave. The scenery changes after each boss. The hot dog hat appears as soon as wave three clears. The clear counts even if you leave during the break.
- **Chaos** — Grab 15 stars in 90 seconds. Powers change every eight seconds. Extra time adds to your score. Win the bumblebee hat.

**A red cross over a treat** means a blast burned it. A crate protects its treat through the whole chain and fading flames. Grab it before another blast hits, even if it’s a heart. Ducklings, gates and Chaos stars always survive.

Treats last for the round unless they have a timer. An egg adds capacity, a burst extends range, and a winged shoe speeds up walking. A snowflake freezes foes for five seconds. A remote enables Y. A ghost slips through crates and eggs for eight seconds. A rainbow adds diagonal blasts. The same pictures appear in the guide, on pickups and in the status bar.

## Build and play

Run from the repository root on a Mac. The local [builder](packaging/portmaster/build.sh) uses built-in tools, with no download or native compilation.

```sh
./duck-and-cover/packaging/portmaster/build.sh
```

The two files under `build/knulli/ports/` are `Duck & Cover.sh` and `duckandcover/DuckAndCover-1.0.2.love`. Quote the launcher name in a shell. The archive has fixed timestamps and only the Lua files from [game/](game/).

- **KNULLI / PortMaster** — Quit the game and back up the [save folder](#saves-and-recovery). Preview just this game with `./sync-knulli.sh duckandcover`. Check the destination, then run `./sync-knulli.sh --apply duckandcover`. The [sync tool](../SYNC.md) leaves older archives and saves in place. The [launcher](../ANBERNIC.md#duck--cover) uses the installed aarch64 LÖVE 11.5 runtime and redirects game data into this port's own `conf/`. It uses the built-in RG40XX H fallback only when both a supplied mapping and the generated database are absent.
- **Mac** — With LÖVE 11.5 available, open the archive in LÖVE or run `love build/knulli/ports/duckandcover/DuckAndCover-1.0.2.love`. To play directly from source use `love duck-and-cover/game`.

One player, offline. The game targets 640×480 at 60 updates per second. Lua 5.1 / LuaJIT code draws the original sprites, lettering and environments and synthesizes short effects. No music, external assets, network calls or analytics. Hardware performance, physical controls and return to Ports still need a handheld check.

**Frame-time meter** — Press Start, select the bar chart (**Frame time**) with A and resume. Once a second, the footer shows FPS and mean frame time in ms. MAX is the longest gameplay frame in ms since switching on the meter. A steady 60 FPS takes about 16.7 ms per frame. Toggle off and on to reset the peak before each test. The meter starts off, writes no data and leaves the board visible. It does not measure button latency.

**Renderer** — After quitting on the handheld, check the last `Duck & Cover graphics` line in `roms/ports/duckandcover/log.txt`. It includes the renderer reported by LÖVE. For example, `llvmpipe` indicates software rendering. The [launcher](packaging/portmaster/Duck%20%26%20Cover.sh) leaves driver selection to PortMaster. No data leaves the device.

## Saves and recovery

Adventure saves the selected stage and unlocked progress. Restarting a stage resets the board and restores two hearts. Arcade rounds start fresh. Hats, stars, sound, rival count and records persist. Finishing a stage saves automatically.

| Platform | Keep the entire folder |
|---|---|
| Handheld | `roms/ports/duckandcover/conf/love/duck-and-cover/pond/` |
| Mac | `~/Library/Application Support/LOVE/duck-and-cover/pond/` |

The game alternates `nest0.dat` and `nest1.dat`, checking version, fields and checksum. A torn write can fall back to the older valid file. If access fails, a newer format is present or no existing slot is valid, saving locks. Keep both files. On write failure, choose the circular arrow to retry or B to go back. The red cross quits without saving.

Quit before backing up, updating or restoring. Set the current folder aside, restore a known-good pair together and reopen the game. To uninstall on the handheld, back up first and remove only `Duck & Cover.sh` and `duckandcover/`. Keep shared runtimes, artwork and the gamelist. On Mac, remove the archive and keep the save folder.

## Local checks

```sh
/bin/bash duck-and-cover/tests/check.sh
LOVE=/path/to/love.app/Contents/MacOS/love /bin/bash duck-and-cover/tests/controller.sh
LOVE=/path/to/love.app/Contents/MacOS/love /bin/bash duck-and-cover/tests/controller.sh --profile
/bin/zsh tests/sync-knulli.sh
```

The first command needs LuaJIT. It checks the package, launcher mapping precedence, damage, healing, save recovery, a complete input-driven campaign and over 30 minutes of accelerated movement across modes. The second runs the archive in LÖVE 11.5 with a process-local SDL virtual gamepad and disposable saves. It checks buttons, obstacle and hit pixels, stick release with missing axis events, menus, reconnect and progression. The last uses fake shares and the [native prerequisites](../handheld/native/NATIVE.md) for the full suite.

The optional desktop profile turns off vsync in its test window. It measures idle scenes and forces five-egg chains while three opponents plan or a boss attacks. It reports simulation, draw submission and total frame times including presentation, plus LÖVE draw calls, operations before batching and canvas switches. Run the [handheld checks](../NEW-GAME-CHECKLIST.md#verify-on-the-device) separately on the packaged game.
