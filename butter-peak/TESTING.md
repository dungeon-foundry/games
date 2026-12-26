# Butter Peak verification

Game-specific record for the [new game checklist](../NEW-GAME-CHECKLIST.md). The target is KNULLI with PortMaster on an RG40XX H. The results here are from an Apple silicon laptop.

## Reproduce

From the repository root, use LuaJIT and SDL2 with virtual gamepad support. The default library path is `/opt/homebrew/lib/libSDL2.dylib`. Set `SDL2_LIB` to an existing local SDL2 library if needed.

```sh
/bin/bash butter-peak/tests/check.sh
/bin/bash butter-peak/tests/check.sh --endurance
```

The [check script](tests/check.sh) rebuilds the package and uses disposable homes and saves inside the game's ignored build directory. It makes no downloads or mount requests. The [test host](tests/desktop.lua) runs the extracted game with JIT disabled, delivers SDL virtual controller events through its regular callbacks and renders its RGBA sheet and draw calls into a 640×480 software surface. Audio goes to SDL's dummy queue. The host is excluded from the package.

The normal run compares the two controllers' play frames byte for byte before converting them to PNG under `butter-peak/build/frames/`. To refresh the five source captures, run `/bin/bash butter-peak/tests/check.sh --capture`. A clean copy with no screenshots regenerated all five PNGs and the same game archive.

## Checked locally

- **Package** — Flat versioned archive, two independent builds, byte comparison against the sources, failed build with stale output, executable launcher, mapping precedence, isolated save directory, menu entry and matching gameplay image. A simulated update preserved both save slots and the port log.
- **Movement** — Run reaches full speed in nine ticks (150 ms) and brakes in five. Short, intermediate and full jumps rose 25.6, 43.6 and 60 logical pixels. Tested late and early presses, lip catches, midair turns, a breadstick rescue, wall slide and kick, a continuous fall from the final roll and an immediate jump on the blanket.
- **Controls** — Separate D-pad and left-stick routes through every main landing, all four shortcuts, all four berries, the smile and immediate replay. Holding B through the smile requires a fresh tap to replay. The actual drawn A/B/X/Y shapes and positions are checked in the captured frames. A separate muted pass hides captions in a temporary menu copy.
- **Drift and resume** — Reproduced 40% idle drift blocking D-pad navigation in Pause before the fix. Tested 52% engagement, 32% release, drift after a full deflection, D-pad takeover, both axis event orders in shallow rolls, diagonals and taps between updates. Resume checks the same game, position, tick, landing, safe coordinate and berries. Tested focus loss with pending input and replacement of a virtual controller while holding B and left. A fresh B still jumps.
- **Recovery** — Fresh play, interrupted jump, restored sound and berries, completed climb, retry after a failed write, cancel, discard, damaged record, damaged pair and unknown format. Restored the center and both safe edges of all 28 landmarks. A half-second of held input reached the same coordinates at 30, 60 and 120 Hz.
- **Effects** — Sample bounds, silent ends, nonzero peaks, dummy audio submission and zero playback requests during muted play.

## One climb

The [scripted route](tests/route.lua) sends only directions and B. Both virtual controls took **17.38 seconds** (1,043 ticks) from the blanket to the waffle with ordinary jumps and **12.70 seconds** (762 ticks) with all four shortcuts. The smile takes another 63 ticks (1.05 seconds) before B can replay.

I also paced each rendered frame to the SDL clock at 60 Hz. The ordinary D-pad run reached the waffle in 17.39 seconds and the smile in 18.44 seconds. The left-stick shortcut run took 12.70 and 13.75 seconds respectively. These are clean scripted runs. Human completion time is unmeasured.

The shortcuts jump from landmarks 4 to 6, 8 to 10, 14 to 16 and 21 to 23. With the scripted takeoffs and steering, holding B for eight ticks (about 133 ms) cleared each jump. Seven ticks came up short. The route holds B for 25 ticks and lands in 29–30 ticks (0.48–0.50 seconds) on these jumps.

## Laptop endurance

Tested `ButterPeak-0.1.0.love` (20,617 bytes, SHA-256 `6b57bed1a93926c8079d8c036d5606ac12b518590ea192da4f3339ddb68204a4`) with LuaJIT 2.1.1795877850 and SDL2 2.32.76. The package has 14 game modules. They paint 83 non-overlapping regions into one 4 MiB texture.

The [endurance run](tests/endurance.lua) alternates D-pad and stick runs on the ordinary and shortcut routes. It renders every tick, including the smile, and excludes the ending and menus from the active-play count. The frame meter is enabled for half the climbs. Timings cover virtual input, update, software draw and offscreen present with no display synchronization. The Lua memory figures exclude the native SDL buffers. Peak process RSS comes from `/usr/bin/time -l`.

The final run completed 120 climbs and replays, with 108,180 active ticks (30.05 simulated minutes) and 118,380 total rendered frames in 166.72 seconds. All measured frames finished within 16.67 ms on this host. The endurance run repeats the same four screens. The checklist's 30 minutes of distinct play remains unverified.

| Scene | Frames | Median ms | p95 ms | p99 ms | Worst ms |
|---|---:|---:|---:|---:|---:|
| Climbing | 101,880 | 1.391 | 1.482 | 1.569 | 5.740 |
| Strawberry burst | 6,300 | 1.395 | 1.485 | 1.554 | 3.915 |
| Summit and smile | 10,200 | 1.425 | 1.522 | 1.649 | 3.157 |

Peak RSS was 48.2 MiB. Collected Lua memory went from 1,313 KiB after startup to 299 KiB after releasing the timing samples. The busiest frame submitted 71 textured quads to SDL. The number of GPU draw calls and frame delivery on the handheld remain unknown.

## Seven-game sync

Run `/bin/zsh tests/sync-knulli.sh` from the repository root with the [native prerequisites](../handheld/native/NATIVE.md). The suite copies the selected sources into a temporary directory, substitutes local fixtures for mount discovery and sign-in, and uses a disposable Ports folder. The laptop run verified all ten cached ARM64 packages against the committed pins. It built the three native games and four LÖVE archives without downloading or launching an engine.

A fresh default apply installed 25 files including seven gameplay PNGs and wrote the gamelist last. Butter Peak alone installed four. The six-to-seven upgrade preserved saves, artwork, favorites, play history and the existing `<screenshot>` field. The suite also checked preview, no-op repeat, standalone source updates, interrupted installation, invalid packages and failure before mount discovery. The installed `<image>` uses `./images/butterpeak-gameplay-608897a132d4ffec.png`.

A separate upgrade check created a six-game install with the sync script and gamelist helper from `bcd68f2b`. It added 13 save fixtures across those six games, custom art, a log and an unrelated launcher. Preview left the tree intact. Apply added only the Butter Peak program, launcher, picture and a backup of the old list, then updated the list. All other files kept their bytes, inodes and modification times. Both the default and single-game repeat left the entire tree unchanged. Removing Butter Peak's `main.lua` in the disposable source copy stopped the default build before mount discovery.

## Still to verify

- **LÖVE and hardware** — The supplied Mac runtime archive matched the expected SHA-256 but failed strict whole-bundle signature validation. It was never executed. The actual LÖVE engine, PortMaster environment, handheld renderer, speaker output and physical controller remain untested.
- **On the RG40XX H** — Record firmware and renderer, confirm the Ports picture and offline launch, repeat the input routes and check actual button letters. Use **Start → X → Start** to show FPS, mean frame time and longest delivered play frame. Toggle off and on to reset. Measure pacing and button-to-display latency separately for running, fast falls, pickups and the summit burst. Check drift, suspend, return to Ports, backup, update, relaunch and removal. A 30-minute human play session and child usability still need assessment.
- **Transfer** — Real SMB authentication, filesystem behavior and the EmulationStation refresh remain untested. No live share or device was accessed.
