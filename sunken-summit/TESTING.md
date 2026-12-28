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
| Ruins | 16,590 | 15,915 | 16,720 | 16,262 |
| Frost | 24,211 | 23,896 | 26,008 | 26,096 |
| Ember | 16,693 | 16,518 | 19,802 | 19,654 |

The reverse-order run lights all three beacons with no strawberries before replaying each climb with all 12. It checks the harbor signals, the boat’s arrival and the saved lights. Replays retain the lights. A separate controller run confirmed the boat reached home with zero pickups in all six climb orders. Tests also cover a missed third strawberry, relaunch, damaged records, unwritable saves and explicit unsaved exit.

## Jump timing

Run the [timing trials](tests/timing.lua) alone from the repository root with LuaJIT. The second command repeats them with the original layout and the same physics.

```sh
(
  cd sunken-summit || exit 1
  export SDL_AUDIODRIVER=dummy ALSOFT_DRIVERS=null LUA_PATH='game/?.lua;tests/?.lua;;'
  luajit -joff tests/timing.lua
  git show b7cdaf6:sunken-summit/game/ruins.lua |
    luajit -joff -e 'package.loaded.ruins=dofile()' tests/timing.lua --baseline
)
```

Start at rest in the center of each ledge in calm weather. Try each run-up from 0 to 32 ticks until the hunter leaves the visible top. Hold jump and steer toward the target’s center every tick. A miss means the first landing falls outside the target’s visible top. At a star, also check that releasing for five ticks secures the pickup. Main jumps exclude shore, stars, skips and the final beacon.

| Climb | Main misses / attempts | Out to strawberries | Back to path | Short runs on main path |
|---|---:|---:|---:|---:|
| Ruins at `b7cdaf6` | 415/4,526 (9.17%) | 85/152 (55.92%) | 12/84 (14.29%) | 125/1,104 (11.32%) |
| Ruins now | 243/4,742 (5.12%) | 85/152 (55.92%) | 12/84 (14.29%) | 52/1,104 (4.71%) |
| Frost, both | 560/4,359 (12.85%) | 108/156 (69.23%) | 35/84 (41.67%) | 178/1,083 (16.44%) |
| Ember, both | 829/3,901 (21.25%) | 120/156 (76.92%) | 47/84 (55.95%) | 243/1,083 (22.44%) |

For each jump, find the longest run of consecutive successful delays. The tightest jump has the smallest such window. Entries show takeoff → landing IDs and ticks at 60 Hz. Ties use the first jump in route order.

| Climb | Main | Out | Back |
|---|---|---|---|
| Ruins at `b7cdaf6` | 72 → 73 (3) | 110 → 112 (3) | 112 → 113 (2) |
| Ruins now | 43 → 44 (7) | 110 → 112 (3) | 112 → 113 (2) |
| Frost, both | 255 → 256 (2) | 15 → 17 (4) | 17 → 18 (4) |
| Ember, both | 93 → 94 (3) | 15 → 17 (3) | 17 → 18 (3) |

Wider ledges allow more takeoff attempts. For an equal sample per main jump, **short runs** try 2, 4 and 6 ticks, steer every other tick and aim three pixels short. Leaving either visible top counts as a miss. These scripted rates measure timing tolerance. They exclude gusts, approach speed from earlier jumps, recovery after falls and human reaction time.

Ruins keeps every saved position from `b7cdaf6` and doubles the time before each cracked stone falls. Main landings average 46.0 pixels wide, up from 43.4. The first ten screens had 2.93% main misses and the last ten had 6.50%. Jumps 43 → 44, 72 → 73 and 157 → 158 tied at seven ticks. The test checks for 5–7% main misses, at least seven consecutive successful timings per main jump and no more than three main jumps in a row with a short-run miss.

The three climbs share row templates and movement code. Only Ruins adjusts its built stones. Against `b7cdaf6`, Frost and Ember each matched all 376 ledges and every simulation tick on the four complete climbs above.

## Recovery

At 30 and 60 Hz the controller tests brake in the air and release four ticks before landing on ice. The hunter keeps sliding after pause and resume, stops, then jumps straight up without drifting. In separate full-speed D-pad trials, releasing on touchdown carried the hunter off the first ice ledge after 36.75–47.62 pixels, compared with a 5.2-pixel stop on the matching Ruins stone.

[Ledge checks](tests/ledges.lua) sampled 197,346 Ruins, 146,790 Frost and 125,028 Ember walk-offs from above. None reached a star. Repeating Frost with each gust direction at departure blocked another 293,580 attempts. Standing jumps from the visible edge reached all 24 harder stars before the spacing changes and none afterward. Coasting through a running landing earns no credit. Turning on touchdown counts.

Short jumps and overshoots land on permanent banks 40 pixels below launch on Frost and 120 on Ember. The tests climb back, pick the strawberry and return on every harder fork. In separate 30 and 60 Hz runs on both harder climbs, the hunter skipped strawberry 3, dropped from stone 82 to 79 and reloaded. Autosave kept the two strawberries on 79 while sliding on 81, then saved three on 81 after braking and on 82 after the return. The tests also check the seam at Frost’s third launch, vertical shortcuts, ice braking, wind warnings, plank tilt, collapsing stones and long falls.

## Still to verify

On an RG40XX H running KNULLI, check actual frame pacing, controller mapping, readability, sound, save and exit, and human comfort with repeated late jumps. The simulated share test covers launcher updates and repeat sync without a device.
