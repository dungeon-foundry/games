# Bellforge

Wake three sleeping bells with your bell sword. Find treasure, roll past danger and defeat the guardian of each descent.

![The bell knight in the moss foundry](screenshots/gameplay.png)

## Play

| Action | Printed button | Keyboard |
|---|---|---|
| Move or choose | D-pad or left stick | Arrows or WASD |
| Slash (hold to repeat), pick or ring | A | C, Enter or Space |
| Roll or go back | B | Z |
| Chime | X | R |
| Pause or resume | Start | Esc |
| Mute or unmute | Select | M |

**Hold A** and steer toward a foe. Red dots and rings show where the next attack will land. Roll through it with **B**. The thin purple bar shows when you can roll again. Sword hits fill the chime. When it says **Ready**, press **X** to knock foes away and clear nearby shots.

Clear every wave to open the gates and heal up to two hearts. Walk through an arrow. The white frame on the map is you. Teal rooms are clear, gold rooms have chests and the red room holds the guardian. **Start** shows a bigger map. Release the D-pad or center the stick between menu choices. A diagonal moves the cursor once.

Slash a chest, move up or down to highlight a gift, then press **A** to take it. A long sword reaches farther and hits harder. Two Hearts raises your health limit. Loud Chime charges faster and hits harder. Gifts stack and travel with you to the next descent.

1. In the **Moss Foundry**, roll across the Warden's path and strike when the shield drops.
2. In the flooded **Crystal Works**, weave through the Siren's fan of shots.
3. In the **Ember Furnace**, dodge the Anvil's slam and watch for falling sparks.

Once a guardian falls you can walk back through the open gate for missed gifts. The guardian stays defeated. To move on, release **A**, stand near the bell in the middle and tap **A** again. Wake all three to win. Move up or down to choose what to do next. Starting over takes a second confirmation.

**Try Room** gives you full hearts after a defeat. **Retry Descent** keeps earlier bells and gifts, and restarts the current floor with the same layout. **New Run** creates a fresh route and replaces the previous expedition.

## Launch

- On the RG40XX H, use the [handheld guide](../ANBERNIC.md) and [sync guide](../SYNC.md) with selector `bellforge`. The [builder](packaging/portmaster/build.sh) produces `Bellforge.sh` beside `bellforge/Bellforge-0.1.0.love`. Open **Ports → Bellforge** on KNULLI with PortMaster LÖVE 11.5.
- On desktop, run `love bellforge/game` from the repository root with LÖVE 11.5.
- For the local [Dungeon Arcade](../web/README.md), run `python3 web/arcade.py preview` and choose Bellforge.

## Saves and recovery

**Start → ↑ → A** saves and exits from play. Choose **Continue** on relaunch. Checkpoints track the seed, room entrance, cleared rooms, gifts, entry hearts and chime, bells and mute setting. An unfinished fight restarts at its first wave. A cleared room stays cleared. The ending remains available until you begin another run.

Quit before backing up or restoring both `bell0.sav` and `bell1.sav` together. The handheld directory is `roms/ports/bellforge/conf/love/bellforge/forge/`. On macOS use `~/Library/Application Support/LOVE/bellforge/forge/`. In the browser, saves stay in local storage for that site.

Each save rotates to the other slot via a temporary file. The newest valid record loads. An unreadable, damaged or unknown slot blocks writes to protect both files. **Save !** means a checkpoint could not be written. **Cancel** returns to the game. Check space and write access before retrying. For a damaged slot, preserve the folder, restore a known good backup with the game closed and relaunch. **Leave Unsaved** discards changes since the last successful save.

For removal after backup, remove only `Bellforge.sh`, `bellforge/` and this game's Ports entry and image. Keep the shared runtime and other games intact.

## Source and verification

The game uses a 320×240 canvas doubled to 640×480 with nearest sampling. [Pixel primitives and type](game/pixel.lua) and the rotating checkpoint pattern come from Crate Quay. The [actors](game/actors.lua), [environments](game/scenery.lua) and [synthesized effects](game/sound.lua) run entirely offline. There is no music. The cartridge contains `actors combat conf game input main pixel rooms save scenery sound view` (all .lua).

Run the silent LuaJIT checks from the repository root.

```sh
bash bellforge/tests/proof.sh 4096
```

The optional argument sets the map seed count per descent. A separate [guardian check](tests/guardians.lua) compares attacks and damage over 80 seeds, collecting gifts and dodging every other attack. The [suite](tests/proof.lua) checks connectivity, variety, spawn clearance, difficulty, guardian patterns, dodge timing, keyboard aliases and persistence failures. It drives the LÖVE input callbacks through four complete runs each with the D-pad and stick, including retries, mute, pause, disconnect, save, exit and reload. The shell sets process-local audio suppression before launch. The simulation uses disposable saves, a stub display and no audio module.

Automated play time does not measure a child's play time or hardware performance. See the [release checks](RELEASE.md) for the remaining human and device tests, including the 30-minute playthrough and frame pacing.
