# Cairn Key

Choose a hero, cross six bridges and take the Cairn King’s key to the chest.

![A warrior steps sideways across the Cairn King’s marked charge lane](screenshots/gameplay.png)

| Action | RG40XX H | Keyboard |
| --- | --- | --- |
| Choose a hero | D-pad or left stick ← → | ← → or A / D |
| Move | D-pad or left stick | Arrows or WASD |
| Confirm, attack, open or retry | A (east) | C or Space |
| Dodge or go back | B (south) | Z |
| Pause or resume | Start | Enter or Escape |
| Exit | Hold M and tap Start, or Start → ↑ → A | Enter → ↑ → Space |

You can hold a direction as you choose a hero, resume or retry. Release **A** after confirming, then tap or hold it to attack the closest foe while moving. The first crab waits for your first move, dodge or attack.

You stay in the middle of the screen, even on bridges. Your hero looks where you move and keeps aiming at the nearest foe. Watch for red arrows at the edges when foes fall out of view.

- **Warrior** swings a sword in a wide arc. Close in and catch two foes with one slash.
- **Archer** fires fast, straight arrows. Keep moving and let enemies chase you. Arrows can miss a moving target.
- **Mage** fires a glowing bolt at medium range. It bursts on the first foe it hits and hurts nearby foes too. Let them bunch up before you cast.

Tap **B** to dodge in the direction you’re moving or the last direction you walked. The dash protects you. Watch the bar below the double arrow refill.

## Through the ruins

1. At **Breakwater**, slash or shoot the crab. Leave the red circle before it snaps. Follow the gold arrow between the torches to **Pine Watch** and fight a pair.
2. At **Tide Shrine**, step across the squid’s line before it shoots. At **Ram Gate**, watch the chevrons. Move sideways once the ram locks its path.
3. At **Old Keep** and **Twin Spires**, circle mixed groups. Clearing a court restores one missing heart and opens the way north.
4. In **King’s Court**, dodge the striped charge lane or leave the slam circle. Strike when you see the gold star. The shield blocks every weapon, even a bolt already in the air when the shield rises. Follow the key and press **A** beside the chest to win.

Each launch starts at hero choice. After defeat, release **A** and tap it again to retry the same court with full hearts and the same hero. After victory, **Again** returns to hero choice. Exiting ends the run. The game leaves earlier quest and digging files untouched.

## Local checks

Cairn Key 0.3.0 uses selector `cairnkey`, Godot 4.1.3 GL Compatibility for FRT and Godot 4.7.2 for web export. The voxel scenery, actors and icons are original procedural art. There are no audio assets.

Run from the repository root with a disposable home and Dummy audio supplied by the wrapper.

```sh
for version in 4.1.3 4.7.2; do
  for mode in check pack; do
    GODOT="$HOME/.local/bin/godot-$version" sh cairn-key/tests/run.sh "$mode"
  done
done
```

The checks drive all three classes through defeat, retry, both boss attacks, victory and replay. They check camera centering, eight-way facing, held controls, bolt travel, shield timing, splash damage, dodge immunity, pause, exit and preservation of old files. Physical controls, performance and return to Ports still need a handheld test.
