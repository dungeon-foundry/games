# Cairn Key

Win the island key and open the chest. The first crab waits until you move or press an action button. It starts within reach. Tap **A** three times, letting each swing finish.

![A golden sword sweep hits the crowned stone guardian](screenshots/gameplay.png)

| Action | RG40XX H | Keyboard |
| --- | --- | --- |
| Move in screen directions or choose | D-pad or left stick | Arrows or WASD |
| Swing, open, confirm, retry or play again | A (east) | C or Space |
| Dodge or go back | B (south) | Z |
| Shoot | X (north) | X |
| Pause or resume | Start | Enter or Escape |
| Save and exit | Hold M and tap Start, or Start → ↑ → A | Enter → ↑ → C |

Tap once for each action. The sword sweeps toward the nearest foe and can hit two at once. Each hit restores one of your three arrows. A shot flies straight toward the nearest foe’s position at the moment you tap. A moving target can escape.

Dodge in the direction you’re moving or the last direction you walked. You’re safe during the dash. Wait for the bar under the double chevron to refill before dodging again.

## The island

1. Step outside the crab’s red circle before it snaps.
2. Another crab joins a purple squid. Step across the squid’s warning line to avoid its shot. Clear both foes to **double your sword damage**.
3. The Cairn King charges along the striped lane. Dodge sideways and strike while he rests. Get outside the big circle before his slam.
4. Follow the key to the chest at the top. Tap **A** beside it, then tap again at the replay arrow for a new adventure.

## Saves and recovery

The game saves on first launch, after each encounter, when you open the chest, on replay and on normal exit. **Retry and resume restart the current encounter** with five hearts and three arrows. Enemies also start fresh. The stronger sword stays for the boss, the unlocked chest stays ready, and a completed adventure reopens at replay.

The port translates physical M and Start to F8 and Enter. The keyboard letter M has no special meaning. On the [web](../web/#play-and-saves), use the menu to exit and wait for the gallery before closing the tab.

Keep both `quest0.sav` and `quest1.sav` together. The game checks `quest.tmp` before replacing one slot. Only the two numbered files are checkpoints. Each contains the SHA-256 digest of the JSON payload, a newline and the payload. The payload has a sequence number `seq` and a `run` with `version` 2 and `stage` 0–4 for crab, squid and crab, king, unlocked chest and victory. The digging files `cairn-1.sav`, `cairn-2.sav` and `cairn.tmp` stay untouched.

- On KNULLI, back up `roms/ports/cairnkey/conf/godot/app_userdata/Cairn Key/` after quitting.
- On macOS, the folder is `~/Library/Application Support/Godot/app_userdata/Cairn Key/`.
- In the browser, the game's IndexedDB directory is `/userfs/godot/app_userdata/Cairn Key/`. Use one tab. Blocked storage allows session play only.

A crossed-out disk means the game could not save. A failed shortcut keeps you in the game. Save & exit retries. Choose Exit anyway only if you can lose the latest changes. If a slot is damaged, the game loads the other valid checkpoint and protects both files. Quit, keep a copy of the damaged folder and restore a known-good pair.

## Local checks

Cairn Key v0.2.0 uses selector `cairnkey`, Godot 4.1.3 GL Compatibility for FRT and Godot 4.7.2 for web export. The 640×480 island, actors and icons are original procedural art. The game has no audio assets.

Run from the repository root on the Mac mini. The wrapper uses a disposable home and Dummy audio for every launch. Graphical checks use offscreen OpenGL. Captures go in ignored `cairn-key/tests/work/`, outside the game.

```sh
for version in 4.1.3 4.7.2; do
  for mode in check pack render profile; do
    GODOT="$HOME/.local/bin/godot-$version" sh cairn-key/tests/run.sh "$mode"
  done
done
```

The checks inject keyboard, D-pad, stick and face-button input through victory and replay. They cover damage, dodge immunity, warnings, retry, checkpoint reload, legacy file preservation, damaged and blocked saves, held keys, focus loss and duplicate exits. The profile samples offscreen frame intervals for movement, the two-foe encounter and the boss. Handheld performance, physical controls and return to Ports still need device verification.
