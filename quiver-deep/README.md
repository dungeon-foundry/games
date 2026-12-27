# Quiver Deep

Point your bow, hold fire, dodge the red attack lines and walk through the glowing arch to reach a new dungeon. The gold dot on the map is you. The mint dot marks the arch. Each floor restores five hearts and rolls a new island. Kite across the meadows, circle flooded ruins for cover and use the bends in the cliffs to break sightlines. Losing all hearts ends the run. Play is offline and session-only.

![The archer fires past an amethyst shrine with a skull and slimes in pursuit](screenshots/gameplay.png)

## Play

For the handheld, follow the [one-time PortMaster setup](../ANBERNIC.md#quiver-deep). The first clearing waits for movement or fire. The button diagrams show the printed positions on the handheld.

From the repository root, run `godot --audio-driver Dummy --path quiver-deep/game`. The project uses Godot 4.1.3, GL Compatibility and a 320×240 viewport scaled to 640×480. All sprites and stonework are drawn from original GDScript data. The camera rounds the world offset once and keeps the archer at (160, 120), even at the edges.

| Action | RG40XX H | Keyboard |
| --- | --- | --- |
| Move, aim or choose | D-pad or left stick | Arrows or WASD |
| Fire continuously or confirm | A (east) | C |
| Retry after defeat | ← or → then A | ← or → then C |
| Pause or resume | Start | Enter |
| Back, cancel benchmark or open pause | B (south) | B or Escape |
| Start or cancel benchmark | X (north) | T |
| Exit | Start → ↑ → A | Enter → ↑ → C |

On desktop, left click also acts as C. Press fire while moving to aim along your movement, or stand still to use the last direction you faced. **Hold fire** to keep shooting that way as you backpedal or strafe. Release to turn. Try walking right, holding fire and walking left. The D-pad gives eight directions. A native analog stick can aim between them. The handheld helper translates stick movement to eight keyboard directions.

Each shot aims at the nearest visible enemy within 15° of your bow. Ties favor the first to spawn. With no target in that cone, you shoot straight ahead. The bow keeps your heading. Each arrow flies straight, with one turn on Echo's return trip. Walls block shots in both directions.

Pink slimes lunge, bats close in quickly and skulls fire orbs. A gold warning and a red line show where the next attack will go. Step aside once the line appears. Foes can give chase from 240 pixels away and pursue to 336, but need a visible warning to launch an attack. You move at 100 pixels per second and arrows travel at 240, up to 360 pixels. The pink bar over each enemy tracks its remaining health.

## Choose a bow

Stand still at the start and hold fire to hit the bat on the right twice. The first kill reveals a sparkling chest at the orange square on the map. Walk 160 pixels from the start in that direction, off the route to the arch. Step within 14 pixels to open it. If it appears underfoot, step out and back in.

Every chest is optional. Bypass it and the next floor can offer one. Take any card, including the checked bow, and the next floor has no chest. There is at most one per floor.

![Frost highlighted on the left with Echo and Needle offered alongside](screenshots/bows.png)

Combat stops with no card selected. Release movement and fire. Tap **←** or **→** or tilt the stick to move the triangle. Watch the practice dummy below the cards. Press **A** on the handheld or **C** on the keyboard to take the highlighted bow. Release before firing again. In the browser, **Space** also confirms cards, pause choices, benchmark results and retry. It does nothing during combat.

The checkmark on the left marks your current bow. Pick it to keep it. The two other bows always differ from each other and yours. Each chest gives one choice. Your bow travels between floors. A new run starts with Frost.

Read each card from top to bottom. The three rows share six icons. Stars show the bow’s tier. Add the stars and arrows, then double that total for impact damage. One offer always has three arrows.

| Row | One | Two | Three |
| --- | ---: | ---: | ---: |
| Arrows · tier 1 impact | 4 | 6 | 8 |
| Chevrons · seconds between shots | 0.44 | 0.32 | 0.22 |
| Frost · seconds slowed | 0.6 | 1.2 | 1.8 |
| Needle · extra enemies pierced | 1 | 2 | 3 |
| Echo · targets on return | 1 | 2 | 3 |
| Ember · damage per tick | 1 | 2 | 3 |

Your bow keeps its tier until you replace it. New bows and foes reach the final tier on floor 5. A three-arrow bow at the current tier drops a bat in one direct hit. Keeping your starter is viable even at the cap, where its four damage takes three, four or five hits.

| Floor | Stars on offers | Impact by arrow count | Bat HP | Skull HP | Slime HP |
| --- | ---: | --- | ---: | ---: | ---: |
| 1–2 | 1 | 4 / 6 / 8 | 8 | 12 | 16 |
| 3–4 | 2 | 6 / 8 / 10 | 10 | 14 | 18 |
| 5+ | 3 | 8 / 10 / 12 | 12 | 16 | 20 |

The bottom row shows one effect.

- **Frost** slows movement and attacks to 40% speed on the first Frost hit per enemy. Further hits cannot extend it.
- **Needle** hits each enemy once, then continues through the next targets.
- **Echo** hits one enemy going out. After 0.8 seconds or at a wall, it turns once toward your position. Sidestep before the turn to line up another group, or stand still to hit the same enemy again. It can hit each enemy once per leg. Walls stop the return.
- **Ember** burns three times at 0.4-second intervals. Another hit refreshes the three ticks without stacking damage or delaying the next tick.

## Benchmark

Choose **Start → Benchmark → A** or press **T**. The game holds your current run in memory. Both passes use seed 713, the starter Frost bow, the same chest-free arena and the same scrolling figure-eight path. The bow follows the path and the center shot uses the same 15° assist as play. Enemies use their usual attacks and respawn on defeat. The archer is invulnerable.

| Pass | Live enemies | Fire pattern at 60 simulation steps/s |
| --- | ---: | --- |
| Normal | 5 | One aimed arrow every 14 steps |
| Stress | 48 | Five arrows in a fan every 5 steps |

Each pass warms up for 3 seconds, then samples 10 seconds. The game times consecutive Godot `frame_post_draw` signals with a monotonic clock. FPS is the interval count divided by elapsed seconds. P95 is the nearest-rank 95th percentile in milliseconds. Slow frames are the percentage strictly over 33.3 ms. Storage is capped at 65,536 intervals per pass. The results stay on screen. Press **B** or **Escape** at any point to return. The benchmark writes no files and sends no telemetry.

### Browser sample

Muted headless Chromium 161 on macOS, 640×480 canvas, both passes measured from the in-game results screen after sampling.

| Enemies | Mean FPS | P95 ms | Over 33.3 ms |
| ---: | ---: | ---: | ---: |
| 5 | 60.0 | 16.80 | 0% |
| 48 | 60.0 | 18.00 | 0% |

These numbers measure engine render cadence. Display refresh, browser scheduling and background throttling can cap it. They cannot establish display tearing, input latency or handheld speed. Compare runs on the same device with the game in the foreground. Native frame times on this layout and handheld performance remain unverified.

[PortMaster lists FRT 4.1.3 for aarch64](https://portmaster.games/installation/runtimes/). Its [Godot 4 build configuration](https://github.com/Cebion/frt/blob/master/detect_godot4.py) supports GLES3. The [handheld launcher](../ANBERNIC.md#quiver-deep) translates pad input to keys. Check the actual mapping, performance and exit on hardware before treating the port as verified.

## Reproduce the checks

From the repository root with a Godot 4 executable on PATH, run the following in order. The headless controls check stops before frame timing. To measure rendering, run the in-game benchmark on the target device.

```sh
cd quiver-deep/game
godot --audio-driver Dummy --headless --script ../tests/maps.gd
godot --audio-driver Dummy --headless --script ../tests/combat.gd
godot --audio-driver Dummy --headless --script ../tests/bows.gd
godot --audio-driver Dummy --headless --fixed-fps 60 --script ../tests/render.gd
```

The tests flood-fill 256 seeds and check wide routes to the arch and chest, loops around ruins, enemy access, blocked shots, ±15° boundaries and a 200-pixel retreat. On every third tile along each axis, 47.8% of open samples fit a clear 112×112 square. Of four 160-pixel diagonals (±128, ±96) per sample, 61.3% were unobstructed. The previous room layouts scored 13.3% and 9.6% with the same sampling.

The bow tests earn 768 chests, exercise 28 builds and verify tier breakpoints. The controls check injects keyboard and controller events, including rapid fire taps at the chest and retry screens. It checks camera centering, floor changes, death, retry, pause and benchmark entry. With a graphical display, omit `--headless --fixed-fps 60` on the last command to also check rendered frames, frozen results and return to play.
