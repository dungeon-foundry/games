# Sunken Summit verification

Run from the repository root with LuaJIT and SDL2. Set `SDL2_LIB` if SDL2 is outside the default Homebrew path.

```sh
SDL_AUDIODRIVER=dummy ALSOFT_DRIVERS=null /bin/bash sunken-summit/tests/check.sh
```

The check builds twice, verifies the extracted cartridge, runs an offscreen SDL host with disposable saves and compares 640×480 D-pad and stick frames. Use `--capture` to refresh the six source pictures and `--endurance` for a longer rendering run.

## Harbor views

Compare `build/frames/harbor1.png`, `harbor2.png` and `harbor3.png` for Ruins, Frost and Ember. The tests sample the old seam at row 121, the sea color and the rock beneath the pines and basalt. Climb until the harbor leaves the screen, then drop back down. Check for continuous slopes, support beneath the side ledges and an unobstructed village. At the summit, check the signals and returning boat against the same shore.

## Complete climbs

[Controller sessions](tests/session.lua) start at shore and use only movement, jump and release. [The driver](tests/route.lua) checks visible takeoffs, touchdowns, pickups and returns. These are elapsed simulation ticks, with 60 ticks per second. At 30 Hz each input lasts two ticks. Frost waits out gusts on stable ground.

| Climb | 60 Hz empty | 60 Hz all 12 | 30 Hz empty | 30 Hz all 12 |
|---|---:|---:|---:|---:|
| Ruins | 16,463 | 15,796 | 16,788 | 16,296 |
| Frost | 24,211 | 23,896 | 26,008 | 26,096 |
| Ember | 16,693 | 16,518 | 19,802 | 19,654 |

The reverse-order run lights all three beacons with no fireflies before replaying each climb with all 12. It checks the harbor signals, the boat’s arrival and the saved lights. Replays retain the lights. A separate controller run confirmed the boat reached home with zero rescues in all six climb orders. Tests also cover a missed third firefly, relaunch, damaged records, unwritable saves and explicit unsaved exit.

## Jump timing

[Timing trials](tests/timing.lua) start from rest at each stone’s center in calm weather. Run toward the target for 0–32 ticks, hold jump and steer toward center. Count only visible launches and landings. At a star, release for five ticks and require secure footing and credit. Main steps exclude stars, shore and the final beacon. Skips reach the step beyond the next one.

| Climb | Main successful delays | Immediate jumps | Skips | Out to stars | Back |
|---|---:|---:|---:|---:|---:|
| Ruins | 5,080 → 4,111 | 353 → 269 | 57 → 34 | 87 → 67 | 72 → 72 |
| Frost | 4,976 → 3,799 | 347 → 235 | 36 → 13 | 82 → 48 | 83 → 49 |
| Ember | 4,836 → 3,072 | 346 → 125 | 34 → 3 | 55 → 36 | 70 → 37 |

Frost has four consecutive outbound ticks and Ember three (67 and 50 ms). Returns have at least four and three respectively. Every Ember main step has at least three consecutive timings. The 16-pixel star accepts the entire top. The return stone is 32 pixels wide on Frost and 16 on Ember.

For less precise inputs, try 2, 4 and 6 ticks of run-up and steer every other tick toward a point three pixels short. Count a failure if either end leaves the visible top. Ruins missed 125 of 1,104 attempts, Frost 178 of 1,083 and Ember 243 of 1,083. The longest sequence of steps with at least one failure was 5, 5 and 13 respectively. Before the final Ember redesign it was 5, with 213 misses, 236 immediate jumps and 13 skips. These are scripted comparisons, not human success rates.

## Recovery

At 30 and 60 Hz the controller tests brake in the air and release four ticks before landing on ice. The hunter keeps sliding after pause and resume, stops, then jumps straight up without drifting. In separate full-speed D-pad trials, releasing on touchdown carried the hunter off the first ice ledge after 36.75–47.62 pixels, compared with a 5.2-pixel stop on the matching Ruins stone.

[Ledge checks](tests/ledges.lua) sampled 194,796 Ruins, 146,790 Frost and 125,028 Ember walk-offs from above. None reached a star. Repeating Frost with each gust direction at departure blocked another 293,580 attempts. Standing jumps from the visible edge reached all 24 harder stars before the spacing changes and none afterward. Coasting through a running landing earns no credit. Turning on touchdown counts.

Short jumps and overshoots land on permanent banks 40 pixels below launch on Frost and 120 on Ember. The tests climb back, rescue the firefly and return on every harder fork. In separate 30 and 60 Hz runs on both harder climbs, the hunter skipped firefly 3, dropped from stone 82 to 79 and reloaded. Autosave kept the two rescues on 79 while sliding on 81, then saved three on 81 after braking and on 82 after the return. The tests also check the seam at Frost’s third launch, vertical shortcuts, ice braking, wind warnings, plank tilt, collapsing stones and long falls.

## Still to verify

On an RG40XX H running KNULLI, check actual frame pacing, controller mapping, readability, sound, save and exit, and human comfort with repeated late jumps. The simulated share test covers launcher updates and repeat sync without a device.
