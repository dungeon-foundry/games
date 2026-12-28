# Bellforge

Wake three sleeping bells with your bell sword. Find treasure, roll past danger and defeat the guardian of each descent.

![The bell knight in the moss foundry](screenshots/gameplay.png)

## Play

| Action | Printed button | Keyboard |
|---|---|---|
| Move or choose | D-pad or left stick | Arrows or WASD |
| Slash (hold to repeat), pick or ring | A | C, Enter or Space |
| Roll or go back | B | Z |
| Pause or resume | Start | Esc |
| Mute or unmute | Select | M |

You start with **four hearts**. Each hit costs one. Count the swords and rolling circles at the top to see how hard each move hits.

- **Hold A** and steer toward a foe. Your sword starts at two damage. A guardian’s body costs one heart on contact, even between attacks. Hit from the edge of your swing.
- **Tap B** to dodge when you see dots, rings or an exclamation mark. Roll through enemies to deal one damage to each, once per roll. The bar beside **Roll** fills until you can roll again.

After the first room, watch for rows of grates across your path. Rings and **!** warn that the whole row is about to flare. Roll straight across from just outside the rings or wait for the flames to die. Rows keep cycling after the gates open.

Finish the last wave to open the gates and recover **one heart**, up to your limit. This works once per fight, including guardians. Returning to a cleared room gives no hearts. Follow the arrows. The white frame shows your room. Look for filled rooms you have cleared, chests on side paths and the guardian at the end. **Start** shows a bigger map.

Slash a chest. Release the D-pad or center the stick, then move up or down and press **A** to choose. A diagonal moves once. Each chest shows two of these gifts. The arrow shows what changes.

| Gift | What you gain |
|---|---|
| Sword | One more damage per sword hit |
| Heart | One more heart, already full |
| Roll | One more damage per enemy you roll through |

Only the heart gift adds health. If you have one of four hearts, you now have two of five. The other gifts leave you at one of four. All gifts stack across the two, three and four chests on successive descents.

1. In the **Moss Foundry**, roll across the Warden's path and strike when the shield drops.
2. In the flooded **Crystal Works**, weave through the Siren's fan of shots.
3. In the **Ember Furnace**, dodge the Anvil's slam and watch for falling sparks.

Once a guardian falls you can walk back through the open gate for missed gifts. The guardian stays defeated. To move on, release **A**, stand near the bell in the middle and tap **A** again. Wake all three to win. Move up or down to choose what to do next. Starting over takes a second confirmation.

Each new descent starts with full hearts, including all heart gifts you brought along.

- **Try Room** refills your hearts after defeat and restarts the fight. You keep all gifts.
- **Retry Descent** restarts this floor with full hearts and the same layout. You keep earlier bells and gifts but lose gifts from this floor.
- **New Run** replaces the expedition with a fresh route and four hearts.

## Launch

- On the RG40XX H, use the [handheld guide](../ANBERNIC.md) and [sync guide](../SYNC.md) with selector `bellforge`. The [builder](packaging/portmaster/build.sh) produces `Bellforge.sh` beside `bellforge/Bellforge-0.2.0.love`. Open **Ports → Bellforge** on KNULLI with PortMaster LÖVE 11.5.
- On desktop, run `love bellforge/game` from the repository root with LÖVE 11.5. The native game shows handheld letters even with a keyboard. For **A** use **C**, **Enter** or **Space**. For **B** use **Z**. The browser switches prompts with your input.
- For the local [Dungeon Arcade](../web/README.md), run `python3 web/arcade.py preview` and choose Bellforge.

## Saves and recovery

**Start → ↑ → A** saves and exits from play. Choose **Continue** on relaunch. Checkpoints track the seed, room entrance, cleared rooms, gifts, entry hearts, bells and mute setting. An unfinished fight restarts at its first wave. A cleared room stays cleared. The ending remains available until you begin another run.

**Older saves.** Bellforge 0.2.0 checks BF1 records from 0.1.0 before converting them in memory. It keeps the route, cleared rooms, bells, settings and gift IDs. Each old 2 becomes a sword upgrade, 3 a single heart and 4 a roll upgrade. The old meter is discarded. Entry hearts halve, rounded up, so one stays one and nine becomes five. The next checkpoint writes BF2 to the alternate slot. Both versions can coexist. Back up both slots before upgrading and avoid opening BF2 saves with older builds.

Quit before backing up or restoring both `bell0.sav` and `bell1.sav` together. The handheld directory is `roms/ports/bellforge/conf/love/bellforge/forge/`. On macOS use `~/Library/Application Support/LOVE/bellforge/forge/`. In the browser, saves stay in local storage for that site.

Each save rotates to the other slot via a temporary file. The newest valid record loads. An unreadable, damaged or unknown slot blocks writes to protect both files. **Save !** means a checkpoint could not be written. **Cancel** returns to the game. Check space and write access before retrying. For a damaged slot, preserve the folder, restore a known good backup with the game closed and relaunch. **Leave Unsaved** discards changes since the last successful save.

For removal after backup, remove only `Bellforge.sh`, `bellforge/` and this game's Ports entry and image. Keep the shared runtime and other games intact.

## Source and verification

The game uses a 320×240 canvas doubled to 640×480 with nearest sampling. [Pixel primitives and type](game/pixel.lua) and the rotating checkpoint pattern come from Crate Quay. The [actors](game/actors.lua), [environments](game/scenery.lua) and [synthesized effects](game/sound.lua) run entirely offline. There is no music. The cartridge contains `actors combat conf game input main pixel rooms save scenery sound view` (all .lua).

Run the silent LuaJIT checks from the repository root.

```sh
bash bellforge/tests/proof.sh 4096
```

The optional argument sets the map seed count per descent. A separate [guardian check](tests/guardians.lua) compares attacks and damage over 80 seeds, collecting gifts and rolling away from contact and attempting to dodge every other attack. It counts first-attempt defeats and repeats those fights with a dodge on every tell. The [suite](tests/proof.lua) checks connectivity, variety, spawn clearance, difficulty, guardian contact and patterns, timed walks and rolls through fire rows, damage, one-time healing, gift effects, BF1 migration, keyboard aliases and persistence failures. It drives the LÖVE input callbacks through four complete runs each with the D-pad and stick, including retries, mute, pause, disconnect, save, exit and reload. The shell sets process-local audio suppression before launch. The simulation uses disposable saves, a stub display and no audio module.

Automated play time does not measure a child's play time or hardware performance. See the [release checks](RELEASE.md) for the remaining human and device tests, including the 30-minute playthrough and frame pacing.
