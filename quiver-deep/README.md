# Quiver Deep

Tap to shoot the ringed foe, dodge across attack lines and walk through the glowing arch to reach a new dungeon. The gold dot on the map is you. The mint dot marks the arch. The map shifts to the bottom right when it would cover the targeting ring. Each floor restores five hearts and rolls a new island. Kite across the meadows, circle flooded ruins for cover and use the bends in the cliffs to break sightlines. Losing all hearts ends the run. Play is offline and session-only.

![The archer fires at the ringed knight near flooded ruins, with a wolf and skeleton archer nearby](screenshots/gameplay.png)

## Play

For the handheld, follow the [KNULLI sync guide](../ANBERNIC.md#quiver-deep). The first clearing waits for you to move, shoot or dodge. The button diagrams show the printed positions on the handheld.

From the repository root, run `godot --audio-driver Dummy --path quiver-deep/game`. The project uses Godot 4.1.3, GL Compatibility and a 320×240 viewport scaled to 640×480. All sprites and stonework are drawn from original GDScript data. The camera rounds the world offset once and keeps the archer at (160, 120), even at the edges.

| Action | RG40XX H | Keyboard |
| --- | --- | --- |
| Move or choose | D-pad or left stick | Arrows or WASD |
| Shoot once or confirm | A (east) | C or left click |
| Dodge or back out of pause | B (south) | Z |
| Retry after defeat | ← or → then A | ← or → then C |
| Pause or resume | Start | Escape or Enter |
| Exit | Start → ↑ → A | Escape → ↑ → C |

In the [browser](../web/#play-and-saves), **Space** also shoots and confirms. Right click dodges or backs out of pause. On a controller use the right face button to shoot and the bottom one to dodge, whatever the letters say.

**Shoot while retreating.** Try walking left as the first slime approaches from the right. Tap **A** to fire at it behind you. The white ring marks the nearest enemy on screen within 160 pixels with a clear line of sight. With no ring, you shoot in the last direction you moved. Walls stop arrows. Each tap fires once. You can queue one shot during reload. Holding the button never repeats.

**Dodge.** Tap **B** to dash up to 48 pixels in the direction you’re moving or last moved. The mint trail follows a 0.16-second dash. Protection lasts 0.24 seconds from the tap. Watch the meter above the action. The speed icon returns after 0.75 seconds.

## Meet the enemies

Each of the first five floors starts with one new foe alone in a clearing. Farther out, you’ll meet combinations of the enemies introduced so far. The pink bar above each one shows its remaining health.

| Floor | First foe | What to try |
| --- | --- | --- |
| 1 | Slime | Back away and shoot as it follows. |
| 2 | Wolf | When it crouches, cross the warning line before the charge. |
| 3 | Shield knight | Circle the gold shield while the knight marches straight ahead. Shoot from the side or behind. |
| 4 | Skeleton archer | Step out of the marked path or put a wall between you and the arrow. |
| 5 | Summoner | Watch for circling sparks. Defeat it before it calls up to two extra slimes. |

## Choose a bow

Stand still and tap **A** twice to defeat the first slime. The first kill on a chest floor reveals a sparkling chest at the orange square on the map. Summoned slimes don’t count. Walk 160 pixels from the start in that direction, off the route to the arch. Step within 14 pixels to open it. If it appears underfoot, step out and back in.

Every chest is optional. Bypass it and the next floor can offer one. Take any card, including the checked bow, and the next floor has no chest. There is at most one per floor.

![Frost highlighted on the left with Echo and Needle offered alongside](screenshots/bows.png)

Combat stops with no card selected. Release movement and fire. Tap **←** or **→** or tilt the stick to move the triangle. Watch the practice dummy below the cards. Press **A** on the handheld or **C** on the keyboard to take the highlighted bow. Release before firing again.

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

Your bow keeps its tier until you replace it. New bows and foes reach the final tier on floor 5. A three-arrow bow at the current tier drops a slime in one direct hit.

| Floor | Stars on offers | Impact by arrow count | Slime HP | Wolf HP | Knight HP | Archer HP | Summoner HP |
| --- | ---: | --- | ---: | ---: | ---: | ---: | ---: |
| 1–2 | 1 | 4 / 6 / 8 | 8 | 12 | — | — | — |
| 3–4 | 2 | 6 / 8 / 10 | 10 | 14 | 18 | 12 | — |
| 5+ | 3 | 8 / 10 / 12 | 12 | 16 | 20 | 14 | 18 |

The bottom row shows one effect.

- **Frost** slows movement and attacks to 40% speed on the first Frost hit per enemy. Further hits cannot extend it.
- **Needle** hits each enemy once, then continues through the next targets.
- **Echo** hits one enemy going out. After 0.8 seconds or at a wall, it turns once toward your position. Sidestep before the turn to line up another group, or stand still to hit the same enemy again. It can hit each enemy once per leg. Walls stop the return.
- **Ember** burns three times at 0.4-second intervals. Another hit refreshes the three ticks without stacking damage or delaying the next tick.

## Historical browser sample

The previous release’s benchmark ran in muted headless Chromium 161 on macOS with a 640×480 canvas. These numbers describe that older build.

| Enemies | Mean FPS | P95 ms | Over 33.3 ms |
| ---: | ---: | ---: | ---: |
| 5 | 60.0 | 16.80 | 0% |
| 48 | 60.0 | 18.00 | 0% |

These numbers measure engine render cadence. Display refresh, browser scheduling and background throttling can cap it. They cannot establish display tearing, input latency or handheld speed. Compare runs on the same device with the game in the foreground. Native frame times on this layout and handheld performance remain unverified.

[PortMaster lists FRT 4.1.3 for aarch64](https://portmaster.games/installation/runtimes/). Its [Godot 4 build configuration](https://github.com/Cebion/frt/blob/master/detect_godot4.py) supports GLES3. The [handheld launcher](../ANBERNIC.md#quiver-deep) translates pad input to keys. Check the actual mapping, performance and exit on hardware before treating the port as verified.

## Reproduce the checks

From the repository root with Godot 4.1.3 on PATH, run the following in order.

```sh
cd quiver-deep/game
godot --audio-driver Dummy --headless --script ../tests/maps.gd
godot --audio-driver Dummy --headless --script ../tests/combat.gd
godot --audio-driver Dummy --headless --script ../tests/bows.gd
godot --audio-driver Dummy --headless --fixed-fps 60 --script ../tests/render.gd
```

The checks cover map routes, targeting, enemy behavior, dodging, bow progression and keyboard and controller input. For browser controls and touch tests, see the [arcade checks](../web/README.md).
