# Sprout Spout 1.0.2 checks

Checked against `709ce98` with disposable profiles, saves and simulated mounts. Browser output was suppressed at launch. No device, real share or native LÖVE runtime was used.

- The 20 [package checks](tests/check.sh) ran under LuaJIT with a launcher stub. They include both routes on 108 beds and 96 remixes, hints through three stars, automatic placement, rotation and undo, manual tests and skips, pause, retry and save recovery. A connected bed left via Back reopens in edit mode. A pending replay still pours even with a previous score.
- The [renderer test](tests/flow.lua) inspected draw commands. A separate local LuaJIT sweep checked a missing, misaligned and correct last pipe on all 50,662 routes. Each completed route started and bloomed once. The packaged entry point ran both campaign replays and fresh-process restores with simulated graphics, input and audio.
- The web build and eight publication checks passed. A local harness ran the Sprout portion of [play.mjs](../web/tests/play.mjs) in Chromium. After Back and reload, a manual replay saved a pending pour and bloomed after a second reload. A separate browser run covered an invalid bend, retry during a pour and Back → save and quit → reopen without another pour. Other browser engines and the full arcade playthrough were not run.
- All six guide images came from fixed-time Chromium captures with simulated handheld labels. Beds 9 and 96 used temporary connected SS1 saves. The [frame checks](tests/frames.sh) ran on fresh browser captures. They compare prompt and pipe regions, check the tip before and after a frozen pause, and verify settled water twice. Negative fixtures included the old GO footer, missing frames and swapped scenes. A separate draw check found no overlap between the REPLAY highlight and START or the pause icon. The optional [native replay](tests/engine.sh) uses the same checks with ImageMagick 7. Its native captures and hardware timings remain unverified.
- The [sync suite](../tests/sync-knulli.sh) passed on simulated mounts in round 1. The focused upgrade from `709ce98` ran again in round 2. It preserved both SS1 slots and the old archive, selected the new image and made no changes on repeat. The connected 1.0.1 checkpoint poured and bloomed on load.

| File | SHA-256 |
|---|---|
| `SproutSpout-1.0.2.love` | `3d6bd929bfe46394cd6ffcdb36a168c636c9cf15e8113e07563427fb827a51ce` |
| `web/dist/sprout-spout.love` | `ffb4a54a0ddf0ce25f09a295f6faa3f6a80e0b7fb9017e06fb7f5a1b4cbca785` |
| `Sprout Spout.sh` | `45f0d57148924ebc9b1c357aef6400a58f2949e2a3067c721e889720153d1c74` |

## Historical checks on 1.0.1

**Desktop prototype on base `1d23f5f`.** The RG40XX H and real SMB shares remain untested. All saves and sync destinations used here were disposable.

**Runtime warning.** The LÖVE 11.5 macOS ZIP used for earlier engine tests had SHA-256 `6795bb3a1656af6a2fdfe741e150787b481886d3a280327a261a3fdded586913`. Apple's offline strict signature check of the extracted bundle, including nested code and all architectures, failed with `errSecCSUnsigned` (−67062). Do not use that copy. The earlier Mac engine results came from that unverified runtime. The game package excludes the Mac runtime and its ZIP.

### Reproducible checks

Run from the repository root on a Mac. The [game tests](tests/check.sh) use standalone LuaJIT and a shell stub for the launcher. The [sync tests](../tests/sync-knulli.sh) use the [native build tools and pinned packages](../handheld/native/NATIVE.md). Neither suite launches LÖVE.

```sh
./sprout-spout/tests/check.sh
/bin/zsh -f tests/sync-knulli.sh
```

All 18 game test groups passed with standalone LuaJIT 2.1.1795877850. The [builder](packaging/portmaster/build.sh) exported a launcher and an archive containing exactly 16 Lua files matching the game source. A clean copy in a path containing spaces and a rebuild after changing source timestamps produced identical bytes. Both saves survived the update. A missing source left the old export intact.

| File | SHA-256 |
|---|---|
| `SproutSpout-1.0.1.love` | `1d679f089166bad3c0063311609066dffad764ec7be9bc1997b4642d6d4357cf` |
| `web/dist/sprout-spout.love` | `fd288e3323601fbdaea9bc4bcf40de393c4baefb96d626624028c5558e26e3f8` |
| `Sprout Spout.sh` | `66b3d28fff30f0f96bdcd056af69e06bd8273dd8a959172fc2af444366f37bd5` |
| `screenshots/gameplay.png` | `4a4e573517577593b602242b0c255de32b39f00b4a27b073a0808fad1a0fe50c` |

### Water flow

The [rendering test](tests/flow.lua) observes draw commands from the packaged game on bed 72. It checks the preview, eight positions per pipe over 34 pipes, the end of the pour and the bloom. All six pipe shapes carry water in both directions. Each pipe has two ends.

On bed 96’s long route, 138 updates at 64 Hz put the tip a quarter of the way through pipe 18. The white glint must appear over the star and the star must be visible again 12 frames later. The test also checks the inside edge halfway through the first bend on bed 1. These beds use 24 and 46 logical pixels per tile, respectively.

The [guide](README.md) uses five 640×480 web captures with simulated handheld button labels. The controls picture is unchanged from 1.0.0. The gallery and Ports use bed 9.

The [web build](../web/README.md) passed all eight publication tests. In Chromium, fixed time steps showed the dots giving way to bubbles, the water filling around a bend and the bubbles disappearing at the bloom. Two paused frames a second apart matched byte for byte. Checks also covered resume, the first leak and skipping a pour. With all 37 spaces filled in bed 72, the pour reached bloom in 65 simulated steps at 15 Hz. The WebGL counter peaked at ten draw calls per frame during that pour. This checks rendering work only. Handheld frame times remain unmeasured.

All 26 sync test groups passed. A separate simulated upgrade from the base checkout replaced the launcher and selected the new gameplay image. Both save files and the 1.0.0 archive stayed byte-identical. Repeating the sync made no changes.

### How much garden?

An independent grid search found 50,662 inlet-to-pot paths in 108 beds and 96 remixes. Every layout has two stars off **all** shortest paths. Both the direct route and a longer route through both stars work with the actual tray. The pilot also completed both remix cycles, broke its streak and kept its record. Following just the suggested target and button reached both blooms in all 108 beds.

| Campaign run | Cursor moves | Placements and turns | Pours | Stars |
|---|---:|---:|---:|---:|
| Quick | 1,253 | 2,714 | 108 | 108 |
| Both detour stars | 2,020 | 5,783 | 108 | 324 |

At an assumed two moves or edits per second, the quick route's 3,967 actions budget **33 min 3.5 s** before pours and menus. This is a calculation from the current package. The pilot knows the solutions. A child's play time and enjoyment still need observation.

### Controls and saves

- Checked quick taps, diagonals, shared held directions, centering, pause mid-pour, undo, leaks, map, retry, mute and exit. The first pour took 11, 21 and 42 frames at 15, 30 and 60 Hz. The simulated launcher retained supplied mappings and selected the generated database or common process-local fallback when needed.
- A shallow stick roll from `(0, .56)` through `(.47, .30)` and back previously advanced Pause twice. Both event orders now give one step. Only a stick that engaged needs both axes within ±.32 on a frame to rearm. Opposing D-pad directions must all release. A forced save failure during a roll kept **Retry** selected.
- With `leftx = .4`, two D-pad down taps from Pause selected the third row, and D-pad presses moved the cursor in play. The [regression tests](tests/controls.lua) also check D-pad takeover after stick use, repeat, release and a fresh stick gesture after centering.
- The [save checks](tests/saves.lua) covered a new game, edit, win, mid-pour exit, four kinds of damaged checkpoint, both slots damaged, newer format, read failure, failed write, interrupted rename, retry, cancellation and explicit exit without saving.

## Historical checks on 1.0.0 without LÖVE

- A scratch LuaJIT harness called the unpacked game's entry points with simulated input, graphics and audio. It completed 108 beds and entered Mix with the D-pad and again with the stick, sound muted and only A/B/X/Y lettering enabled. The muted run requested zero sounds. Both runs recovered from an interrupted save on Retry. Fresh processes restored Mix, all scores, streak, record and mute. Disconnect and focus loss paused play.
- The 1.0.0 guide used six earlier engine captures. Independent checks verified exact file matches, PNG checksums, 640×480 dimensions and uniform 2×2 pixel blocks. The harness compared 178,933 opaque logical pixels from gameplay drawing commands with the six images and found zero mismatches. It excluded background scenery, translucent overlays and scaled sprite sampling. The root gallery and Ports image use bed 9.
- A seeded trial filled 100 variations of each layout with a mix of random pipes and partial routes. Hints converged on all 20,400 boards. All 18,785 leaks selected an editable tile.
- A second pilot reopened the save midway through each layout, after the bloom and after advancing. All 612 reloads preserved the tiles, tray, cursor, progress and records, including a 96-round Mix streak. Both checkpoint files stayed below 1 KiB.
- A sweep of 3,072 stick rolls in the unpacked archive covered Pause, Retry, changing beds, save failure and both map axes. It varied signs, callback order, whether a frame elapsed before the roll and how close the stick came to center. Each gave one menu step, then allowed a fresh step after centering.
- All 240 D-pad handoffs passed across both stick axes, both signs and five drift values from .321 to .519. The sweep varied idle drift, drift after a board move and drift after a menu move, then checked taps, long holds and release.
- With all 37 spaces filled in bed 72, the longest 34-pipe pour took 65, 130 and 259 simulated frames at 15, 30 and 60 Hz. On an M4 Pro, 10,000 turn/undo pairs at the last pipe took 0.058 s of LuaJIT CPU time. The 95th percentiles were 10 and 11 µs respectively, including tracing and one update. This excludes rendering, audio and storage.

### Delivery

The root tests passed 24 groups with all ten cached ARM64 inputs verified. A fresh six-game apply installed 22 files and wrote the gamelist last. Sprout alone installed four. The five-to-six upgrade preserved old payloads, saves, favorites, history and custom screenshot fields. Repeat applies made no changes. The test suite also rejected swapped archives, missing builds, bad images, unsafe links, duplicate paths and concurrent edits.

An independent upgrade started with the five-game script and sources from `142699c` on a simulated mount. The old script installed 19 files. The new one added the launcher, archive and PNG, backed up the list and updated its XML. The other five games and their test saves and logs matched byte for byte. A second apply reported no changes.

## Historical observations from the unverified macOS bundle

The [engine replay](tests/engine/main.lua), virtual SDL tests, screenshots, desktop frame times and both paced runs all used the Mac bundle identified above. They need a separately verified runtime for confirmation. No further engine runs were started after the signature warning.

The virtual SDL pad completed the campaign and entered Mix with the D-pad and separately with the stick. The muted run suppressed words and requested zero sounds. The other run used a null audio backend. A separate mapping check used a virtual device identifier and omitted the Linux platform filter. Raw buttons 3, 4, 6 and 5 mapped to physical A, B, X and Y respectively. Start, Select, eight D-pad directions, neutral and four stick axes also matched.

### Paced runs on earlier game packages

The [paced check](tests/engine/pace.lua) used the quick route, two moves or edits per second and 60 ticks per second against a wall clock, without rendering. Both runs used builds from before the menu centering and drift fixes. There was no wall-clock run on the current package.

| Earlier game SHA-256 prefix | Elapsed including pours and advances | 60 Hz ticks | Slowest logic update |
|---|---:|---:|---:|
| `ab98a94a6a49ace8` | 37 min 9.17 s | 133,750 | 6.869 ms |
| `bb18dfd6c1007ca6` | 37 min 9.17 s | 133,750 | 10.021 ms |

### Desktop timing from the unverified bundle

Apple M4 Pro, LÖVE 11.5, OpenGL 4.1 Metal, 640×480, vsync off. The test samples update, drawing and presentation with the engine clock. Bed 72 has all 37 usable squares filled and a longest possible winning route of 34 wet pipes. Times below include presentation, in milliseconds.

| Scene | Frames | Median | 95th percentile | Slowest |
|---|---:|---:|---:|---:|
| Opening | 360 | 0.553 | 4.445 | 15.814 |
| Paused | 360 | 0.135 | 0.464 | 4.256 |
| Full bed | 360 | 0.465 | 2.942 | 3.572 |
| Pour | 258 | 0.434 | 2.930 | 3.418 |
| Bloom | 90 | 0.400 | 2.957 | 5.030 |
| Bed picker | 360 | 0.139 | 0.222 | 3.848 |

The first draw took 9.623 ms before presentation. Earlier runs had isolated opening peaks over the 16.667 ms budget for 60 Hz, up to 19.692 ms. Play used at most nine draw calls and an unchanged menu used one. At the end LÖVE reported four canvases and 770,560 texture bytes. This sample excludes physical input latency and does not predict handheld FPS.

## Still to check in person

Follow the [device checklist](../NEW-GAME-CHECKLIST.md#verify-on-the-device) on a backed-up RG40XX H. Check the Ports image and offline launch, physical controls, audio, suspend, return to Ports, restart, backup restore, upgrade and removal. Measure FPS, frame intervals, stalls and button-to-screen latency during movement, the packed bed and its bloom. Observe an early reader trying the first bend, leak, detour and replay with sound off.
