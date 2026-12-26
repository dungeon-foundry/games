# Boom Caves 1.1.2

Extract the Mac ZIP and double-click **Boom Caves.app**. A local build puts it in `dist/`. The Apple silicon executable and bundled SDL library both require **macOS 26.0 or later**. The app runs offline and is signed locally without Apple notarization.

**Press Space for your first rescue.** Follow the dotted arc to the white spark. Free all purple puffs to continue through 168 chambers. Stars are optional. Finding every star within par earns gold. There are no lives or time limits.

| Action | Mac | SDL gamepad position |
|---|---|---|
| Angle / power | Up and Down / Left and Right | D-pad or left stick |
| Toss, select or continue | Space or Return | A / bottom |
| Finish a flying bomb or chain immediately | Press Space again | Press A again |
| Undo a toss or restart / back | Z | B / right |
| Cycle 0, 1, 2 bounces / stay for stars on clear | C | X / left |
| Restart chamber | R | Y / top |
| Pause, Field Notes, Cave Atlas, Chain Assist, save and quit | Esc | Start |
| Toggle sound | M | Back / Select |
| Save and quit directly | Q | Pause menu |

Tilt diagonally to change angle and power together. Use the D-pad or left stick in Pause and the atlas. Center the stick to stop repeating. On the RG40XX H the bottom, right, left and top buttons are printed **B**, **A**, **Y** and **X** respectively.

Hold a direction to repeat. Disconnecting the pad restores keyboard hints and pauses play. Any open dialog stays open. The moss floor springs a bouncing bomb upward. Stone stops flight but a blast crosses it. The first three rooms show the blast radius in gold. For a full preview, turn on **Chain Assist** in Pause. Mint rings show the targets and relays the whole chain will reach. The same records and gold awards apply with assist on or off.

Check **Field Notes** in Pause for the current room hint. A chevron over a puff requires a real rebound. Two require two. Relays inherit the bomb’s rebounds. Free the lowest numbered group first. A later wave of the same chain can free the next group. Blue arrows blast a column and lightning blasts a row.

On a clear, press Z to try another route or C to stay for missing stars. **Pause → End Hunt** returns to the clear screen even after quitting and resuming. Use the Cave Atlas to revisit unlocked chambers. Changing rooms starts the selected puzzle fresh and keeps previous clears.

## Checkpoints

The Mac app uses the Boom Caves folder in Application Support. It alternates checksummed `grotto-a.sav` and `grotto-b.sav` checkpoints after a settled toss, reset, undo, room or preference change and normal exit. Quitting during a toss restores the pre-toss board. Undo retains up to 64 tosses and restarts in this chamber. Use one running copy at a time.

Version 1.1 reads 1.0 saves. A completed Daybreak unlocks Spring Caps. Back up the entire save folder before upgrading if you plan to use 1.0 again. Older versions cannot read new checkpoints.

**SAVING OFF** means a checkpoint could not be read safely or uses an unsupported format. Both files stay protected for this session, even if access returns. You may see an older board or a fresh game. Restore read access and reopen the game, or use the newer version that wrote the save. Z or B lets you play without saving. Progress from that session cannot be merged.

**RECOVER** means a damaged checkpoint was skipped and the backup loaded. **BAD SAVE** means damaged data was found with no valid backup, so play starts fresh. Missing files are normal on a first launch. A successful save after play clears the recovery notice.

**NO SAVE** warns that changes are only in memory. If the final write fails, restore write access and press Space or A to retry. Q and closing the window also retry. Press Z or B to keep playing.

With saving off, Q, closing the window or **Exit Options** opens a confirmation. R or Y opens it from either save warning. To exit without saving, press C or X after the confirmation appears. Z or B cancels and returns to the warning. Press it again to keep playing.

To back up, restore or reset, quit first and copy, replace or move the save folder. To uninstall, remove the app and ZIP. Remove the save folder only if you want to erase progress too.

## Source build on macOS

Copy `src/`, `scripts/`, `tests/`, this README and [NOTES.md](NOTES.md) into a writable folder. Paths with spaces work. No parent build system or downloads are required.

```sh
sh scripts/package.sh
sh scripts/verify.sh
sh scripts/check.sh
sh scripts/play.sh short
sh scripts/play.sh fast
sh scripts/play.sh sprint
sh scripts/play.sh realtime
sh scripts/play.sh mastery-fast
sh scripts/play.sh mastery
```

Build dependencies are Apple Clang with C++17, macOS SDK and command-line tools including iconutil, codesign, otool, install_name_tool, zip and an installed SDL3 development package with libSDL3.0.dylib (3.4+ with PNG support). The scripts use pkg-config by default. To specify an installation, export SDL_PREFIX pointing to the directory containing include/SDL3/ and lib/. Packaging bundles SDL and its license, fixes the loader paths and signs locally. Verification uses unzip, Python 3 and sandbox-exec.

The scripts use `build/` for temporary output, `dist/` for the app and archive, and `evidence/v1.1.2/` for test results. Dummy SDL video and audio keep test sessions off the desktop. Each test uses isolated saves. See [NOTES.md](NOTES.md) for what the checks measure.
