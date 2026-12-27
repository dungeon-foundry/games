# Sunken Summit verification

Sunken Summit 0.4.0 targets KNULLI with PortMaster on an RG40XX H. The [game checklist](../NEW-GAME-CHECKLIST.md) distinguishes local tests from device verification. All numbers below are from an Apple silicon laptop.

## Reproduce

From the repository root, use LuaJIT and SDL2 with virtual gamepad support. The default library path is `/opt/homebrew/lib/libSDL2.dylib`. Set `SDL2_LIB` to an existing local SDL2 library if needed.

```sh
/bin/bash butter-peak/tests/check.sh
/bin/bash butter-peak/tests/check.sh --endurance
```

The [check script](tests/check.sh) builds the package twice and runs its extracted Lua sources with JIT disabled. The [SDL2 host](tests/desktop.lua) supplies virtual controller events, a dummy audio queue and a 640×480 software renderer. It runs in a disposable home and never launches a Mac LÖVE bundle. The game archive excludes the test host.

The ordinary check compares the two controls' frames byte for byte and exports PNGs under `butter-peak/build/frames/`, including `room1.png` through `room60.png`. On the main route the test stops on landing 380 to capture `approach.png`. It reads the 640×480 composite and checks the bright top across stones 380–382. Before the draw-order fix this failed on 381. The test also checks the hunter’s headlamp in the rendered `apex.png` frame at the top of the final jump. The victory picture shows the sun and berry ring with the approach stones hidden. Use `--capture` to refresh the five source pictures.

## Three climbs

The [SDL sessions](tests/session.lua) start in the chooser. Each control drives all three climbs from shore using direction and jump, checks the pickup on each landing and rejoins permanent ground. These are simulation ticks at 60 Hz. The Frost driver waits out warnings on stable ground.

| Climb | 0 berries | 12 berries | Successful screen 45 takeoff ticks |
|---|---:|---:|---:|
| Sunken Ruins | 15,986 | 14,728 | 8 |
| Frost Ridge | 24,072 | 23,050 | 7 |
| Ember Chasm | 16,486 | 15,524 | 6 |

The [ledge checks](tests/ledges.lua) vary the run from rest at the preceding center before holding toward the narrow target at y=3661. Snow warns for 60 ticks before each 60-tick gust. The first plank visibly tips at tick 8 instead of 15 and moves the hunter downhill at tick 30 instead of 60. Later planks start sliding at 21 and 15 ticks. Cracked stones break after 75 ticks on screen 10 and 45 ticks thereafter, then rebuild in 120 ticks.

### Ice landings

Jump from the center of landing 2, hold jump and start steering right on tick 10. Release on landing 3 (tick 42, 1.53 artwork pixels right of center). Stone stops in 5 ticks over 5.2 pixels. Previously the first ice stopped in 30 ticks over 37.7 pixels. Now the hunter slips off in 18 ticks over 43.43 pixels. The regression also tries releasing 3 and 6 ticks early, braking and jumping back at the lip on Frost 3 and 33 and Ember 29.

A separate full-jump sweep started at the preceding center for every ice ledge. Run toward the target for 1–10 ticks before jumping or delay steering by 0–22 ticks after takeoff. Keep landings within 4 pixels of center with speed at least 1.65 pixels per tick. The counts include repeated trajectories.

| Release | Slipped off before | Slipped off now | Stayed after 5 ticks of countersteering |
|---|---:|---:|---:|
| On landing | 173/199 | 199/199 | 199/199 |
| 3 ticks early | 89/197 | 197/197 | 197/197 |
| 6 ticks early | 0/203 | 203/203 | 203/203 |

### Berry recovery

For the lantern fork, collect the first two berries, bypass the third, walk left off 82 and turn back to 79. From rest at x=169.56, steer a full jump toward x=259. Previously landing at x=247.735 canceled the four-frame check. Even at x=258.995 the counter stayed at 02/12. The same landing now gives 03/12 immediately. The SDL sessions also reload the miss before jumping, then check the award after switching and relaunching. The arcade tests exercise the same fork from an old BP3 checkpoint with keyboard and virtual D-pad.

The original 12 forks now admit 142 successful takeoff delays in the sweep below, up from 81. No walk-off reached a berry in 221,358 Ruins, 194,001 Frost or 189,921 Ember departures. An additional sweep starting in each gust direction blocked 388,002 Frost departures. These are sampled trajectories. At every harder fork, a short tap and a late overshoot both reach a permanent bank, 40 pixels below launch on Frost and 120 on Ember. Each retry climbs back, collects and returns.

## Historical 0.4.0 landings

The [ledge checks](tests/ledges.lua) run the packaged simulation at 60 ticks per second. To reproduce the old airborne pickup on 0.3.0, start at rest at the center of landing 15. Run left for two ticks, jump holding for nine ticks and reverse after 39 jump ticks. Berry 1 registers in the air on tick 42 without landing on 17. For a drop, walk left off 19 from its center, release on leaving the stone and coast. No jump is needed. The old collision awarded berries on both kinds of approach at all 12 forks.

That climb used one widened stone and eleven new sections of stone as cover. Each original main stone retains its previous landing area. The new sections follow the altar in save order and share the vertical collision index. An earlier layout still allowed two running drops. From rest on 113 at x=159, holding right caught 112 at x=249.30 on tick 38. From 144 at x=162 it caught 143 at x=247 on tick 36. Both let the hunter step to the star and hop in place. Raising the fourth and fifth berry stones by three and one pixels leaves the hunter 8.545 pixels below the top at those same ticks, beyond the four-pixel lip catch.

The packaged test starts at every playable integer x on each platform up to 260 pixels higher, including the four pixels of support past either edge. It tests rest and starting velocities of ±1.2 and ±2.65 pixels per tick in both input directions. It holds direction or reverses immediately or after four more ticks in the air. From the center, safe edge and visible edge it also coasts or reverses after 0–50 ticks. None of the 221,358 departures touched a berry ledge. Separate vertical drops start 120 pixels up. A one-off sweep extended the full delay range to all these integer positions and speeds with zero catches in 5,736,684 departures. Counts include repeated trajectories. These checks do not exhaust subpixel positions or arbitrary steering.

A successful landing keeps the center of the feet within three pixels of the star for four frames. The test varies the run from the launch center and steers a full jump toward the star. Successful takeoff counts by fork were 11, 10, 14, 3, 7, 5, 9, 5, 3, 4, 5 and 5. The [route driver](tests/route.lua) runs the climb from shore with and without berries. Each collection checks the takeoff, award and return to permanent ground. The D-pad and stick runs reached the altar in 15,986 ticks on the ordinary path and 14,728 ticks with all berries.

Cracked stones appear on screens 10, 15, 26, 34, 45 and 55. Tests cover a late departure, standing through collapse, the first catch, return after 120 play ticks, repeated contact, pause, replay and a long fall. Focused crossing tests place the falling hunter just above the missing surface to check reassembly. Checkpoints use permanent landings. Save checks include the old berry positions and a fresh countdown on old cracked-stone saves.

Local checks used offscreen SDL2 with dummy audio and Chromium launched with `--mute-audio` in disposable profiles. The browser replays used a stepped animation clock and keyboard or virtual D-pad input. Playback, physical controls, human difficulty and handheld performance remain unverified.

## Historical 0.3.0 route checks

The test drives the entire route using only direction and jump input. D-pad and stick both reached the altar via all 370 main jumps without collecting fruit, and via the shortcut route with 12 berries. Both controls allowed an uninterrupted fall from the final stone to shore in 2,593 ticks. The recovery test bypasses berry 1, falls back below it, exits in midair, reloads the miss, collects the berry and rejoins the climb. It checks a mixed tracker on Pause, reloads a 1/12 finish and verifies replay clears the marks.

| Measure | 709ce98 | 0.3.0 |
|---|---:|---:|
| Main landings from rest at the preceding center | 370/370 | 355/370 |
| Berry landings with pickup from rest at the fork center | 12/12 | 0/12 |
| Mean horizontal distance to a berry stone, logical pixels | 81.6 | 115.2 |
| Berry stone width, logical pixels | 36 | 16 |
| Mandatory narrow stones per ten screens | 0 throughout | 0, 1, 2, 3, 4, 5 |

For the comparison above, start at the middle of the launch surface with zero velocity. Jump immediately with the [route driver’s](tests/route.lua) normal hold and airborne steering. Test both branches from the same takeoff. The first three mandatory narrow stones are 24 logical pixels wide. The remaining twelve are 16 pixels wide.

[Physics checks](tests/physics.lua) also compare stationary takeoffs while holding jump and the direction toward each target. From the center, **0/15 narrow stones and 0/12 berry stones** were reached. From the facing edge, **15/15 and 12/12** were reached, including every pickup. Each has at least five successful moving takeoff ticks.

On screen 51, the 121-pixel crossing rises 48 pixels. Starting at the leaf center and holding left, full jumps after **10–17 ticks** landed. At ten ticks the hunter passed 2.575 pixels below the top, then caught the lip on the next tick. A stationary jump from the left edge also landed.

The offscreen endurance run drew 112,095 frames over 31 simulated minutes with six climbs and replays. The busiest frame used 83 quads. Muted Chromium loaded the gallery and game in disposable profiles. In a separate one-off Chromium check, keyboard input recovered a missed berry from an SDL checkpoint and the pickup survived reload. A local upgrade from 709ce98 switched the launcher and Ports art, retained the earlier package and saves and made no changes on repeat. Handheld performance and human difficulty still need playtesting.

## Historical results before the mixed-input fix

### Climb and fall

The [input driver](tests/route.lua) sends only directions and jump presses and releases. Starting on the shore, the [session test](tests/session.lua) ran the following on each of the D-pad and left stick.

| Route | Jumps | Active ticks | Time | Berries |
|---|---:|---:|---:|---:|
| Every main landing | 370 | 15,952 | 265.87 s | 0 |
| Skips and forks | 349 | 14,779 | 246.32 s | 12 |

The original four-screen script took 17.38 seconds. The new ordinary climb takes about 15.3 times as long. These are continuous scripted runs. The world spans 14,400 logical pixels, with 14,160 pixels of camera travel. The ordinary route includes all 60 screens without wall kicks. A separate local run also finished with takeoffs 21 pixels inside the edge and another with eight ticks of jump hold after the two teaching hops.

A jump to the right from the last stone missed the altar. The fall reached the shore after 2,593 active ticks (43.22 s) with no intermediate landing. The test pauses at terminal velocity, checks the frozen state, resumes, checks camera bounds and jumps again on landing. A separate physics test reverses direction after falling about 20 screens and jumps from the recovered ledge.

- **Movement** — The player reaches full speed in nine ticks and brakes in five. Short, intermediate and full jumps rose 25.6, 43.6 and 60 logical pixels. Tested late and early presses, releases, air reversal, slide, kick, near misses and direct pickups at all 12 forks.
- **Controls** — Checked the rendered A/B/X/Y positions and glyphs, instant taps, 52% engagement, 32% release, idle and active drift, D-pad takeover, both axis orders during diagonal rolls, focus loss and replacement of a controller while buttons were down. A muted, caption-free test completed the climb, replay and exit. Holding B through victory did not restart.
- **Saves** — Checked the center and both safe edges of 383 landings, midair exit, relaunch, completed runs, mute, retry, discard, damaged records and unknown versions. The 0.1.0 game from the base revision wrote 84 BP1 records covering the centers and both safe edges of all 28 old landings. The new reader restored each one, including berries, mute and completed climbs. The new BP2 format keeps the original slot names.
- **Packaging** — Verified identical clean builds, source contents, failed rebuild with stale output, launcher syntax and mapping precedence, log and save retention, XML and matching gameplay image. The disposable sync suite covered a 0.1.0 launcher and module inventory, switching payload before launcher, the exact old description and custom text. Also checked no-op repeats, managed and custom pictures, interrupted installs and XML failures. The local run omitted fixtures that change executable permissions. Separate disposable installs covered a fresh install and upgrades from the original 0.1.0 and pre-rename 0.2.0 packages. Each upgrade kept one entry, both saves, favorites and play counts. The stock title changed to Sunken Summit and custom names survived. Verified repeat sync and restoration from backup.

### Web

Local testing used a cached love.js 11.5 runtime with matching host sources and Playwright Chromium 161.0.8219.4 on loopback. The 32-file public allowlist, archive metadata and leaked-path checks passed. The compiler and shared web engine were not rebuilt. Local Chromium retests used `--mute-audio` from launch in disposable profiles. The mixed-save check verifies that a new BP2 slot retains the two collected berries and the original BP1 backup stays byte-identical.

The arcade kept one card and the same game URL. In a disposable profile the pre-rename cartridge reached ledge 20 with one berry and sound off. After reloading Sunken Summit on the same origin, Save + Exit advanced BP2 sequence 153 to 154. The new record kept ledge 20, x = 169, berry mask 1 and mute enabled. The previous record remained in the other slot. At 640×480 the 308×28 title lettering matched pixel for pixel on the shore and in Pause across SDL and Chromium.

In disposable profiles, Arrow and Space events reached the summit with 12 berries and a separate run fell from landing 382 to 1 and jumped again. A standard virtual gamepad completed the ordinary climb separately with D-pad and stick. These replays used the browser animation clock stepped at 60 Hz with inputs between ticks. No game state was injected for the climbs. Wall-clock tests covered Space, pause, reload, sound, quota exhaustion, retry, damaged data and upgrade of a BP1 save. A 360-interval sample during movement averaged 60.0 animation callbacks per second with median 16.7 ms, p95 17.5 ms, p99 17.9 ms and maximum 18.3 ms. Display latency requires a device test.

### Laptop endurance

The [endurance check](tests/endurance.lua) includes a full drop and alternates controllers and routes. Each measured frame includes input, update, software draw and offscreen present without display synchronization. The 4 MiB texture contains 106 non-overlapping sprites. Scanning every integer height found at most six candidate ledges per collision scan and 15 per drawing scan using a conservative 130-pixel margin above the screen.

The pre-polish build rendered 112,347 frames in 76.05 seconds, including 111,837 active ticks (31.07 simulated minutes), six wins and a climb followed by a full drop.

| Scene | Frames | Median ms | p95 ms | p99 ms | Worst ms |
|---|---:|---:|---:|---:|---:|
| Climb | 108,798 | 0.586 | 1.317 | 1.414 | 10.405 |
| Berry burst | 504 | 0.580 | 0.675 | 0.734 | 0.795 |
| Summit | 510 | 0.612 | 0.680 | 0.739 | 0.796 |
| Terminal fall | 2,535 | 0.570 | 1.316 | 1.395 | 2.428 |

Peak process RSS was 48.9 MiB. Collected Lua memory went from 1,383 to 376 KiB. The busiest frame submitted 67 textured quads against a test limit of 96.

No frame exceeded 16.67 ms in this run. The earlier 114.575 ms outlier did not reproduce and its cause remains unknown. No game timing change was made.

| Pre-polish cartridge | Bytes | SHA-256 |
|---|---:|---|
| ButterPeak-0.2.0.love | 23,326 | `2e5d2e03c06c75dddb911c6375d2ef9b978fa7609c75e3ab73727e1e25d80748` |
| butter-peak.love (web) | 22,105 | `8de7b09746387836b026eb39350f5a29a1baa59a3098429ed43c0514f10b6e38` |

## Historical 0.2.0 packages after the mixed-input fix

| Cartridge | Bytes | SHA-256 |
|---|---:|---|
| ButterPeak-0.2.0.love | 23,394 | `2dad2d1a8b7e5ed2068ab28ffaf19835d7c2db735ddc2366ddcefc4e293b4eb4` |
| butter-peak.love (web) | 22,171 | `9e9008c4e6efaa16e7e943016de92f10f27d4c95f606c6026532cd356ca67b38` |

- **KNULLI archive** — In offscreen SDL2, holding Right Arrow with either D-pad Right or D kept movement active until both inputs were released, in either order. The ordinary checks also covered focus and controller changes, both 60-screen routes with D-pad and stick, all 12 berries, the full fall, save recovery, replay, matching frames and packaging. The laptop endurance run was not repeated.
- **Web** — The rebuilt arcade passed static checks. Muted Chromium checks covered the title and URL, movement, reload, BP1 migration and backup recovery, blocked saves, quota exhaustion and exit. The browser climbs, full fall and frame timing sample were not repeated.

## Still to verify

- **RG40XX H performance and device verification are untested.** Record firmware and renderer, confirm the Ports picture and offline launch, and check physical button labels, drift, speakers, suspend, relaunch, backups and return to Ports. Use **Start → X → Start** to show FPS and frame times. Measure slow frames and button-to-display latency during climbing, falls, pickups and the summit.
- **Playtesting** still needs a child playing with sound off and a 30-minute human session. The endurance run repeats routes and cannot establish how long a new player will spend on distinct challenges.
- No live share, device or native Mac LÖVE bundle was used. Firefox and WebKit were not exercised in this pass.
