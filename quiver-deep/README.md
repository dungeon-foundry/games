# Quiver Deep

Find every crystal and hunt the Ash Dragon across nine stages. Tap **A** to shoot the ringed foe. Wait for the warning to lock, then dodge with **B**. Each region has two islands to explore and a boss arena. Retry starts the same stage with your bow.

![The archer dashes out of the Thorn Stag’s charge lane in Mosswood](screenshots/gameplay.png)

## Play

For the handheld, follow the [KNULLI sync guide](../ANBERNIC.md#quiver-deep). The first clearing waits for you to move, shoot or dodge. The button diagrams show the printed positions on the handheld.

From the repository root, run `godot --audio-driver Dummy --path quiver-deep/game`. The project uses Godot 4.1.3, GL Compatibility and a 320×240 viewport scaled to 640×480. All sprites and stonework are drawn from original GDScript data. The camera rounds the world offset once and keeps the archer at (160, 120), even at the edges.

| Action | RG40XX H | Keyboard |
| --- | --- | --- |
| Move or choose | D-pad or left stick | Arrows or WASD |
| Shoot once or confirm | A (east) | C or left click |
| Dodge or go back | B (south) | Z |
| Retry or play again | Release A, then tap A | Release C, then tap C |
| Pause or resume | Start | Escape or Enter |
| Exit | Hold M and tap Start, or Start → ↑ → A | Escape → ↑ → C |

In the [browser](../web/#play-and-saves), **Space** also shoots and confirms. Right click dodges or goes back. On a controller use the right face button to shoot and the bottom one to dodge, whatever the letters say.

**Shoot while retreating.** Try walking left as the first slime approaches from the right. Tap **A** to fire at it behind you. The thin ring marks the nearest enemy on screen within 160 pixels with a clear line of sight. With no ring, you shoot in the last direction you moved. Walls stop arrows. Each tap fires once. You can queue one shot during reload. Holding the button never repeats.

**Dodge.** Tap **B** to dash up to 55.2 pixels in the direction you’re moving or last moved. The mint trail follows a 0.16-second dash. Protection lasts 0.24 seconds from the tap. Watch the meter above the action. The speed icon returns after 0.75 seconds.

## Nine stages

**Clear the fight and collect every crystal.** Walk over crystals to pick them up. The crystal counter shows how many you’ve found out of the total for this map. Larger islands can hold more crystals. Each boss arena has two. The target counter shows how many foes are left to defeat. Summoned slimes don’t count.

**Explore the dark gaps on the map.** The gold dot is you. Follow winding trails between clearings and loop back to familiar ground if a group chases you. The map remembers the ground you’ve seen. Crystals and the arch appear only after you spot them. Collected crystals disappear from the map.

**Check the lock.** Walk up to a locked arch to see what’s missing. Finish the fight, open the [bow chest](#choose-a-bow) if there is one and find any remaining crystals. Walk through the glowing arch to continue.

| Region | First fight | Second fight | Boss arena |
| --- | --- | --- | --- |
| Mosswood | **1** · Defeat 3 slimes. Back away as you shoot. | **2** · Defeat 5 foes. Sidestep when a wolf crouches. | **3** · Thorn Stag |
| Frost Keep | **4** · Defeat 7 foes. Circle the knight’s shield as it advances. | **5** · Defeat 9. When an archer glows gold, sidestep or duck behind a wall. | **6** · Frost Warden |
| Ember Rift | **7** · Defeat 11. Stop the summoner before it calls more slimes. | **8** · Defeat 14. Draw the mixed patrols apart. | **9** · Ash Dragon |

**Thorn Stag.** Watch the antlers and the charge line. Step sideways once the line locks. When the stag hits the wall, turn the opening into several shots. In the second phase, step out of the stamp circle under your feet.

**Frost Warden.** Find the break in the ice barrier and line up with it. If you’re too far away, dodge straight through the moving ice. In the second phase, watch all four walls for the next sweep.

**Ash Dragon.** Leave the marked circles before they erupt. When the ring spreads, take the opening or dodge toward the dragon through the ring. In the second phase the circles grow, the ring moves faster and its safe lane turns vertical.

Follow the nine stops at the top of the screen. Each crest marks a boss. Avoid the attack without losing a heart to expose the boss. Shoot while the stars circle its head. The pattern changes at half health.

Stage 9 ends as soon as you’ve beaten the dragon and collected every crystal. You can finish collecting after the fight. Release **A** during the celebration. When the replay prompt appears, tap **A** for a fresh run from Mosswood with the starting bow.

## Choose a bow

Open a chest on stages **1, 3, 5, 6 and 8** before you leave. The first slime takes four hits with your starting bow. Defeat two more slimes and look just south of where you started. Later chests appear near the arch after you clear the fight. Walk up to the chest to open it.

![Three bow cards show their stars, power, speed and special effects](screenshots/bows.png)

Combat stops with no card selected. Release movement and fire. Tap **←** or **→** or tilt the stick to move the triangle. Watch the practice dummy below the cards. Let go of the direction and tap **A** to review. Tap **B** to go back or release and tap **A** again to confirm. On a keyboard use **C** to pick and confirm, **Z** to go back. Keeping the checked bow also takes two taps and uses the chest.

The first card offers Frost or Needle. The second offers Echo or Ember. One hits harder and the other shoots faster. Compare stars for tier, arrows for power, chevrons for speed and the bottom row for effect strength. Both new bows meet the same minimums for that stage. Your current bow keeps its stats.

| Chest stage | Stars | Minimum power | Minimum speed | Effect strength |
| --- | ---: | ---: | ---: | ---: |
| 1 | 1 | 1 | 1 | 1 |
| 3 | 2 | 1 | 1 | 2 |
| 5 | 2 | 1 | 2 | 2 |
| 6 | 3 | 1 | 2 | 2 |
| 8 | 3 | 2 | 2 | 3 |

- **Frost** slows an ordinary foe on the first hit. Against a boss it extends a recovery window.
- **Needle** pierces extra enemies. Line them up along a path.
- **Echo** turns once toward you. Step sideways to catch another foe on the way back. A second hit on the same enemy deals reduced damage.
- **Ember** burns three times at 0.4-second intervals. Hitting again refreshes the burn without stacking it. Give the fire time to work while you dodge.

**Comparing damage.** Add stars and arrows, then double the sum for impact. One, two or three chevrons mean 0.44, 0.32 or 0.25 seconds between shots. For example, a one-star Ember with one arrow, two chevrons and one flame deals 4 on impact. With every shot landing as soon as it reloads, that’s about 12.5 damage per second plus 2.5 from the ongoing burn. A single shot followed by a dodge can still deal all 7 damage if the fire runs its course.

## Saves and recovery

You start each stage with **three hearts**, including on retry or resume. You keep your chosen bow and the same layout. Enemies, crystals and exploration reset. A chest you already claimed stays spent. Checkpoints from the previous nine-stage campaign keep your stage and bow, though the new trails can change the layout.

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

We counted actual pickups on seeds 0–255 for each of the nine stages in `5ca1b61` and this build. Islands went from 16,218 to 11,424 crystals (10–12 to 7–8 per island in this sample). Boss arenas went from 2,304 to 1,536 (3 to 2 each). Together that’s 18,522 to 12,960, down 30.03%. The count is `ceil(sqrt(walkable tiles) / 7.3)`. The original placement order keeps the first crystal visible and patrols in the same places.

On seed 7, a single open-floor dash traveled 48 pixels before and 55.2 now (+15%), both straight and diagonally at 60 and 20 steps per second. A one-tile wall stopped the dash even with a 0.2-second update. With three starting hearts (down from five), the starter bow simulation still finished the three bosses in 10, 15 and 28 attacks without losing a heart, walking or dashing.

From the repository root with Godot 4.1.3 on PATH, run the following in order.

```sh
cd quiver-deep/game
godot --headless --audio-driver Dummy --script ../tests/maps.gd
godot --headless --audio-driver Dummy --script ../tests/combat.gd
godot --headless --audio-driver Dummy --script ../tests/bows.gd
godot --headless --audio-driver Dummy --script ../tests/campaign.gd
godot --headless --audio-driver Dummy --script ../tests/save.gd
godot --headless --audio-driver Dummy --fixed-fps 60 --script ../tests/hotkey.gd
godot --headless --audio-driver Dummy --fixed-fps 60 --script ../tests/render.gd
```

The checks cover map routes, targeting, enemy behavior, dodging, bow progression, boss fights, checkpoints and keyboard and controller input. For browser controls and touch tests, see the [arcade checks](../web/README.md).
