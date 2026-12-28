# Cairn Key

Dig up three gems on a tiny island and open the chest. The first sparkle is already within reach. Tap **A** to dig, then tap it again to fill the hole. You keep the gem.

Follow the other two sparkles. The white rim and yellow pointers show where your shovel will land. Walk close to a sparkle from any side to aim at it. When all three diamonds light up, the lock pops open. Walk up to the chest and tap **A**. Release the button and tap again when the replay arrow appears.

| Action | RG40XX H | Keyboard |
| --- | --- | --- |
| Move or choose | D-pad or left stick | Arrows or WASD |
| Dig, fill, open or confirm | A (east) | C or Space |
| Back | B (south) | Z |
| Menu or resume | Start | Enter or Escape |
| Save and exit | Hold M and tap Start, or Start → ↑ → A | Enter → ↑ → C |

The port translates physical M and Start to F8 and Enter. The letter M on a keyboard has no special meaning. On the [web](../web/#play-and-saves), exit through the menu and wait for the gallery before closing the tab.

## Saves and recovery

The game remembers your position, facing, holes, gems and chest. It saves after a dig or fill, after you stop walking, when you win or replay, and on exit. Reopening a completed hunt shows the replay choice.

Keep both `cairn-1.sav` and `cairn-2.sav` together. The game checks the temporary `cairn.tmp` before replacing one slot. Only the two numbered files are checkpoints.

- On KNULLI, back up `roms/ports/cairnkey/conf/godot/app_userdata/Cairn Key/` after quitting.
- On macOS, the folder is `~/Library/Application Support/Godot/app_userdata/Cairn Key/`.
- In the browser, each title has its own Godot `user://` directory in IndexedDB. Use one tab. Blocked storage allows session play only.

A crossed-out disk means the game could not save. Save & exit retries. Choose Exit anyway only if you can lose the latest changes. A failed shortcut keeps you in the game. If a slot is damaged, the game loads the other valid checkpoint and protects both files. Quit, keep a copy of the damaged folder and restore a known-good pair.

## Optional speed trial

Choose Start → ↓ → A. **Walk** and **Dig** follow the same route. Each pass warms up for two seconds and measures twelve seconds. Dig changes a block twice a second, alternating cuts and fills. Press **B** or **Start** to return to the menu at any time. The trial uses a separate set of holes and leaves the hunt untouched.

Results show average FPS and the 95th percentile and peak frame times in milliseconds. **Build** measures only the 24 mesh updates. **Edit frame** includes the surrounding frame. A missed schedule or incorrect draw or edit count invalidates the run. Desktop results do not measure handheld performance or input latency.

## Local checks

Cairn Key v0.1.0 uses selector `cairnkey`, Godot 4.1.3 GL Compatibility for the FRT path and Godot 4.7.2 for web export. The 640×480 island, explorer and icons are original procedural art. The game has no audio assets.

Run from the repository root on the Mac mini. The wrapper uses a disposable home and Dummy audio for every run. The two graphical checks use offscreen OpenGL and put captures in ignored `cairn-key/tests/work/`, outside the game.

```sh
sh cairn-key/tests/run.sh check
GODOT="$HOME/.local/bin/godot-4.7.2" sh cairn-key/tests/run.sh check
sh cairn-key/tests/run.sh render
sh cairn-key/tests/run.sh trial
```

The checks inject keyboard, D-pad, stick and face-button input, play through the chest and replay, reload a saved scene, exercise damaged and blocked saves, and test held keys, focus loss and duplicate exits. The trial check also runs both timed passes. Hardware controls, performance and exit to Ports still need device verification.
