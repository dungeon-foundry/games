# Designing for beginning readers

Design for young players on a small retro handheld. A player should be able to point to the goal, try a move and see what changed with the sound off and the words covered. Short labels can help a reader name something they already recognize.

## Teach through play

- **Show the goal.** Show the object on the first screen, then repeat its shape in the world and progress display. In [Bellforge](bellforge/), three bells introduce the quest. A bell appears after each guardian. A button above it invites the player to ring it.
- **Show the action.** Pair the printed button with a picture of the move. Give the player a safe first attempt. If the result is hard to guess, loop a short demonstration. In [Sprout Spout](sprout-spout/), a pale bend marks the gap. Pressing A fits the pipe and sends water to the flower.
- **Show the choice.** Reuse the same pictures on pickups, in the menu and during play. Bellforge shows current swords, hearts or rolls, an arrow and one extra icon. Leave wounds visible. Let the player point first and confirm separately so the last attack cannot spend the reward.
- **Make mistakes legible.** Mark an incoming hit before it lands. Show the lost heart and give time to react. Bellforge restores one missing heart the first time a fight is cleared. Of the three gifts, only the heart adds a filled heart. A new floor or either retry refills health. Use distinct pictures for retrying the room, restarting the floor and leaving.

## Teach one enemy at a time

[Quiver Deep](quiver-deep/) introduces the slime and wolf in open clearings before the first boss. A player can try backing away from a slime while tapping **A**. The bright ring stays on the slime, and each hit shortens its health bar. The next stage gives the player room to spot a crouching wolf and dodge across its charge with **B**. A trail shows the dodge and a meter fills before the speed icon returns. The Thorn Stag tests the same move. Its charge locks onto a line, then a collision with the wall gives the player time to shoot.

Give each new threat a different answer. Circle the knight’s shield, put stone between the archer and the player, then interrupt the summoner by defeating it before more slimes arrive. Check that the warning lines, shield and targeting ring remain distinct when those enemies appear together.

## Let players find their way

Put a crystal in sight at the start of [Quiver Deep](quiver-deep/#nine-stages). Repeat its shape beside the count. Spread the rest across reachable ground and scale the count to the walkable area. Link broad clearings with winding paths and loops so the archer can back away, circle a group and return along another path. Leave room to dodge in boss arenas.

Keep unknown ground distinct from explored walls and paths. Reveal crystals and the arch only when seen. Keep their markers on return trips and erase a crystal as soon as it’s collected. At a locked arch, show the missing objective with its icon. Let players decide where to look without an exit arrow.

At a chest, wait for fresh input. Let the player review a bow, go back and change their mind, even when keeping the current bow. Check that holding fire can neither spend the reward nor shoot on return.

## Compare combat changes

Compared with the first nine-stage campaign, slime, wolf, knight, archer and summoner base health rose from 8, 12, 16, 10 and 14 to 16, 24, 32, 20 and 28. Each region after Mosswood adds 4 health instead of 2. Summoned slimes follow the same rule.

The starter bow deals 4 damage per unblocked hit. The attack counts below come from each build’s [campaign test](quiver-deep/tests/campaign.gd) movement pattern at 60 steps per second. The archer fires three times a second and starts moving a quarter second after each warning. Both runs finished each fight with all five hearts. A player’s timing and bow choice can change how many attacks they face.

| Boss | Health before → now | Starter hits before → now | Attacks faced before → now |
| --- | ---: | ---: | ---: |
| Thorn Stag | 56 → 168 | 14 → 42 | 3 → 10 |
| Frost Warden | 100 → 300 | 25 → 75 | 5 → 15 |
| Ash Dragon | 184 → 552 | 46 → 138 | 9 → 28 |

## Handheld legibility check

- [ ] Inspect a real frame at the game's native resolution and at handheld size. For Bellforge, check 320×240 and the doubled 640×480 image.
- [ ] Cover the words and mute sound. Can a new player start, move, use each action, find the goal, choose, retry and leave?
- [ ] Check in grayscale. Use outlines, shapes, movement and a pointer to distinguish hazards, empty slots and the selected option.
- [ ] Compare the first room with the busiest fight and the fullest counters. Check spacing, contrast, screen edges and moving backgrounds.
- [ ] Try both the D-pad and stick. Match each prompt and handheld screenshot to the printed buttons. Check desktop keyboard controls separately. Verify that held inputs cannot accept a new choice.

Use the [new game checklist](NEW-GAME-CHECKLIST.md) for the full playthrough and device checks.
