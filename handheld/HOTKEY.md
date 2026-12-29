# Save and exit on the RG40XX H

Hold **M** (Menu), press **Start**, then release both. This requests the game’s regular exit, saving where supported. Start by itself keeps its usual action. Select and the keyboard M key retain their own functions.

If a save fails, stay in the game. A second chord must never choose an unsaved exit. Cancel any discard prompt and check available space. If reading a slot failed, preserve the complete save folder and resolve the read problem before reopening. A read lock can last for the entire session.

## What comes back

| Game | Checkpoint after relaunch |
| --- | --- |
| Bellforge | Room entrance, entry hearts, seed, cleared rooms, gifts, bells and sound. An unfinished fight restarts at wave one. |
| Boom Caves | Settled board, aim, undo history, records and options. A toss or chain in progress rewinds to the pre-toss board. |
| Cairn Key | Hero choice every time. Exit ends the run and preserves earlier files. |
| Crate Quay | Room, board, successful steps, undo history, best stars and result. |
| Duck & Cover | Stage selection, clears, stars, hat, rivals, records and sound. Stages and arcade rounds restart. |
| Monster Garden | Current wave at full hearts, goal progress at its checkpoint, powers, unlocks, medals and options. A pending seed choice or ending returns. |
| Pocket Digger | Cave, position, tunnels, occupied beds, flowers, picnic and settings. Digs left and runs to beds are reconstructed. |
| Quiver Deep | Stage start, map seed, equipped bow, claimed reward and victory. An unconfirmed bow stays unclaimed. |
| Siltwake | The excavated cave, water, diver, gems, pump contents, settlement, engines and ascent. |
| Sprout Spout | Bed, pipes, tray, cursor, best stars, Mix progress, records and sound. A winning pour restarts and a bloom stays won. Undo history is session-only. |
| Sunken Summit | Per-climb safe landing, strawberries, progress, lit beacon and sound. Closing the climb chooser leaves all climbs untouched. |
| Tiny Dungeon | Room entrance with entry health, gear, world progress, secrets, stars and settings. A rescue leads to the next chest or final dawn. |

Pocket Digger and Monster Garden only flush pending changes. An unchanged session may exit without rotating a slot. Siltwake stores the material grid and campaign state. No game takes a live memory snapshot.

## Input path

[KNULLI's shortcut guide](https://knulli.org/play/hotkey-shortcuts/) describes holding Function first. Its [RG40XX-H profile](https://github.com/knulli-cfw/knulli-linux/blob/knulli-main/package/emulationstation/knulli-emulationstation/controllers/es_input.cfg#L5347-L5369), [SDL generator](https://github.com/knulli-cfw/knulli-linux/blob/knulli-main/package/system/knulli-configgen/configgen/configgen/controller.py) and [PortMaster's ANBERNIC-keys entry](https://github.com/PortsMaster/PortMaster-GUI/blob/main/PortMaster/knulli/gamecontrollerdb.txt) agree for GUID `19000000010000000100000000010000`.

| Printed control | Linux event code | SDL button index | SDL controller | LÖVE joystick index |
| --- | ---: | ---: | --- | ---: |
| M | 312 | 11 | guide | 12 |
| Start | 311 | 10 | start | 11 |
| Select | 310 | 9 | back | 10 |

The [KNULLI shell generator](https://github.com/knulli-cfw/knulli-linux/blob/knulli-main/package/system/knulli-configgen/configgen/configgen/generators/sh/shGenerator.py) declares Alt+F4 for exit. The [PortMaster generator](https://github.com/PortsMaster/PortMaster-GUI/blob/main/PortMaster/knulli/shGenerator.py) only supplies mappings. Neither guarantees an orderly save or consumes the game's Start input. No launcher kills the game or grabs input.

[SDL2](https://github.com/libsdl-org/SDL/blob/release-2.26.5/src/joystick/SDL_gamecontroller.c#L2959-L2978) can delay Guide release for 250 ms. The [native adapter](native/SDL3/SDL.h) and six standalone LÖVE hosts follow the joystick edges of the mapped Guide button on the same controller as Start. [LÖVE 11.5](https://github.com/love2d/love/blob/11.5/src/modules/event/sdl/Event.cpp#L481-L535) reports one-based raw indices alongside the mapped gamepad events. The chord becomes SDL_QUIT or love.event.quit() before Start reaches play or a menu. The normal close handler can veto it.

[The FRT adapter](https://github.com/Cebion/frt/blob/master/sdl2_adapter.h) disables joystick delivery. The [Godot launcher](godot/launcher.sh) uses the existing mapper to send F8 and Enter. In [the pinned gptokeyb](https://github.com/PortsMaster/gptokeyb/blob/2026.02.28-2318/src/keyboard.cpp#L630-L740), mapping-only mode needs a HOTKEY override to emit Guide on press. For the stock single-pad mapping, the helper alone receives button 11 through its unused right-stick-click channel to bypass the SDL delay. The physical stick click is unbound there. Other mappings use Guide directly and may retain the delay. [FRT translates both keys](https://github.com/Cebion/frt/blob/master/sdl2_godot_map_4.h) and [reports repeats with echo false](https://github.com/Cebion/frt/blob/master/frt_godot4.cc#L524-L536). The mapper merges controllers into one keyboard.

## Verification

Run `/bin/bash tests/hotkey/run.sh` from the repository root with LuaJIT, SDL2, pkg-config and Clang available. It builds local packages, checks the generated mappings, exercises the native ports with a virtual SDL controller and runs the unpacked LÖVE callbacks with stubbed graphics and no audio. It uses disposable save roots and dummy drivers. Separate Godot tests cover [Quiver Deep](../quiver-deep/tests/hotkey.gd) and [Cairn Key](../cairn-key/#local-checks).

On hardware, use backed-up test progress and record firmware and mapper versions.

1. Check the built-in controller in KNULLI. If available, use a read-only event viewer without grabbing the device. Match the three press and release pairs above and the generated SDL mapping. Check the actual mapping again after any custom remap.
2. In each game, try Start alone, then tap and release M immediately before Start. Both should act like ordinary Start. Verify Select's existing behavior and that clicking the right stick plus Start cannot trigger save and exit.
3. From play, pause, a chooser and a reward screen, hold M then press Start. Try fast taps and a long hold. Expect a single return to Ports, no pause flash, sound change, selection or reward acceptance. Relaunch and compare with the table.
4. Check the in-game save and exit separately. Use the disposable tests for simulated write failures and unreadable slots. Never damage a player's files to provoke an error.
