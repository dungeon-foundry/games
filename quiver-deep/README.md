# Quiver Deep

Hunt the Ash Dragon across nine stages. Tap **A** to shoot the ringed foe. Wait for the warning to lock, then dodge with **B**. Each region has two open fights on newly generated islands and a boss in its own arena. Retry starts the same stage with your bow.

![The archer dashes out of the Thorn Stag’s charge lane in Mosswood](screenshots/gameplay.png)

## Play

For the handheld, follow the [KNULLI sync guide](../ANBERNIC.md#quiver-deep). The first clearing waits for you to move, shoot or dodge. The button diagrams show the printed positions on the handheld.

From the repository root, run `godot --audio-driver Dummy --path quiver-deep/game`. The project uses Godot 4.1.3, GL Compatibility and a 320×240 viewport scaled to 640×480. All sprites and stonework are drawn from original GDScript data. The camera rounds the world offset once and keeps the archer at (160, 120), even at the edges.

| Action | RG40XX H | Keyboard |
| --- | --- | --- |
| Move or choose | D-pad or left stick | Arrows or WASD |
| Shoot once or confirm | A (east) | C or left click |
| Dodge or back out of pause | B (south) | Z |
| Retry or play again | Release A, then tap A | Release C, then tap C |
| Pause or resume | Start | Escape or Enter |
| Exit | Start → ↑ → A | Escape → ↑ → C |

In the [browser](../web/#play-and-saves), **Space** also shoots and confirms. Right click dodges or backs out of pause. On a controller use the right face button to shoot and the bottom one to dodge, whatever the letters say.

**Shoot while retreating.** Try walking left as the first slime approaches from the right. Tap **A** to fire at it behind you. The white ring marks the nearest enemy on screen within 160 pixels with a clear line of sight. With no ring, you shoot in the last direction you moved. Walls stop arrows. Each tap fires once. You can queue one shot during reload. Holding the button never repeats.

**Dodge.** Tap **B** to dash up to 48 pixels in the direction you’re moving or last moved. The mint trail follows a 0.16-second dash. Protection lasts 0.24 seconds from the tap. Watch the meter above the action. The speed icon returns after 0.75 seconds.

## Nine stages

In the open fights, defeat enough enemies to light the arch, then walk through. Summoned slimes don’t count. The gold dot on the map is you. The mint marker shows the exit and an orange square marks a chest.

| Region | First fight | Second fight | Boss arena |
| --- | --- | --- | --- |
| Mosswood | **1** · Defeat 3 slimes. Back away as you shoot. | **2** · Defeat 5 foes. Sidestep when a wolf crouches. | **3** · Thorn Stag |
| Frost Keep | **4** · Defeat 7 foes. Circle the knight’s shield as it advances. | **5** · Defeat 9. Use a wall to stop an archer’s shot. | **6** · Frost Warden |
| Ember Rift | **7** · Defeat 11. Stop the summoner before it calls more slimes. | **8** · Defeat 14. Draw the mixed patrols apart. | **9** · Ash Dragon |

**Thorn Stag.** Watch the antlers and the charge line. Step sideways once the line locks. When the stag hits the wall, turn the opening into several shots. In the second phase, back away from its stamp.

**Frost Warden.** Find the break in the ice barrier and line up with it. If you’re too far away, dodge straight through the moving ice. Watch for a change of direction in the second phase.

**Ash Dragon.** Leave the marked circles before they erupt. When the ring spreads, take the wide opening or dodge toward the dragon through the ring. In the second phase the circles grow and the ring moves faster.

Follow the nine stops at the top of the screen. Each crest marks a boss. Avoid the attack without losing a heart to expose the boss. Shoot while the stars circle its head. The pattern changes at half health. Defeating the dragon ends the campaign. Release **A** during the celebration. When the replay prompt appears, tap **A** for a fresh run from Mosswood with the starting bow.

## Choose a bow

Look for chests only on stages **1, 3, 5, 6 and 8**. Two taps defeat the first slime. Find two more red dots on the map and defeat those slimes to reveal the first chest. Follow the orange square back toward the starting meadow. Later chests appear near the exit after you clear the fight. You can skip any chest.

![Echo highlighted between the checked Frost bow and Ember](screenshots/bows.png)

Combat stops with no card selected. Release movement and fire. Tap **←** or **→** or tilt the stick to move the triangle. Watch the practice dummy below the cards. Press **A** on the handheld or **C** on the keyboard to take the highlighted bow. Release before firing again.

The checked card keeps your bow. The other two offer different effects. Compare the stars for tier, arrows for impact, chevrons for speed and the bottom row for the effect. A heavier shot can cost you firing speed. The five chests offer bows with 1, 2, 2, 3 and 3 stars respectively. Only the last chest offers three pips in a stat.

- **Frost** slows an ordinary foe on the first hit. Against a boss it extends a recovery window.
- **Needle** pierces extra enemies. Line them up along a path.
- **Echo** turns once toward you. Step sideways to catch another foe on the way back. A second hit on the same enemy deals reduced damage.
- **Ember** burns three times at 0.4-second intervals. Hitting again refreshes the burn without stacking it. Give the fire time to work while you dodge.

**Comparing damage.** Add stars and arrows, then double the sum for impact. One, two or three chevrons mean 0.44, 0.32 or 0.25 seconds between shots. For example, a one-star Ember with one arrow, two chevrons and one flame deals 4 on impact. With every shot landing as soon as it reloads, that’s about 12.5 damage per second plus 2.5 from the ongoing burn. A single shot followed by a dodge can still deal all 7 damage if the fire runs its course.

## Saves and recovery

Resume at the start of your stage with your chosen bow. The map stays the same. Enemies and hearts reset, and a chest you already claimed stays spent.

Godot keeps two checkpoints in `user://`, named `quiver-1.sav` and `quiver-2.sav`. Quit before copying both to a backup. The temporary file `quiver.tmp` is never a checkpoint.

- On [KNULLI](../ANBERNIC.md#backups-and-removal), back up `roms/ports/quiverdeep/conf/`.
- On macOS, back up `~/Library/Application Support/Godot/app_userdata/Quiver Deep/`.
- In the [browser](../web/#play-and-saves), use one tab and quit to the gallery before closing it. Saves stay in that browser on that site. If storage is blocked, play lasts for the session.

A crossed-out disk means the checkpoint didn’t save. Choosing Quit retries the write. Confirm Quit anyway only if you’re willing to lose unsaved progress.

If one slot is damaged, the game can read the other and protects both from further writes. Quit, keep a copy of the damaged folder and restore a known-good pair before continuing.

## Historical browser sample

An earlier benchmark ran in muted headless Chromium 161 on macOS with a 640×480 canvas. These numbers describe that older build.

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
godot --headless --audio-driver Dummy --script ../tests/maps.gd
godot --headless --audio-driver Dummy --script ../tests/combat.gd
godot --headless --audio-driver Dummy --script ../tests/bows.gd
godot --headless --audio-driver Dummy --script ../tests/campaign.gd
godot --headless --audio-driver Dummy --script ../tests/save.gd
godot --headless --audio-driver Dummy --fixed-fps 60 --script ../tests/render.gd
```

The checks cover map routes, targeting, enemy behavior, dodging, bow progression, boss fights, checkpoints and keyboard and controller input. For browser controls and touch tests, see the [arcade checks](../web/README.md).
