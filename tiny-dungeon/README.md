# Tiny Dungeon 1.2.0

**Play on Apple silicon with macOS 26 or later.** Open `dist/Tiny Dungeon 1.2.0.app` or unzip `dist/TinyDungeon-1.2.0-mac-arm64.zip` first. The app includes its runtimes and runs offline. It is locally ad hoc signed. A quarantined copy may need additional signing.

**Hold B on the RG40XX H or Z on the Mac keyboard to cut the vines.** Walk into the glowing arch, then the gold chest. Choose Moon Disc for return hits or Sun Blade for wide, quick cuts. Hold attack to auto-aim and repeat. Watch your feet when red stripes flash. Dashing through a hit avoids damage and immediately refills the mint dash meter.

| Action | RG40XX H printed button | Mac keyboard | SDL gamepad |
|---|---|---|---|
| Move or select | D-pad or left stick | Arrows or WASD | D-pad or left stick |
| Hit or confirm | **B** | Z or Space | A |
| Dash or go back | **A** | Either Shift key or X | B |
| Pause or resume | Start | Enter or Esc | Start |
| Toggle sound | Select | M | Back |

Center the stick between choices. The handheld diagrams show **X** above, **Y** to the left, **A** to the right and **B** below. X and Y have no actions in Tiny Dungeon. **Swap A/B** in pause exchanges both actions and their prompts. Keyboard A always moves left.

**Walk onto the gold key** after the last enemy falls. The arch turns mint as soon as you touch the key. If it drops at your feet, the door opens right away. Walk into the arch to continue.

![Gold key above its pickup ring in Fern Hollow](screenshots/key.png)

Losing all hearts restarts the room with extra help. **Retry Room** restores full health and ends the current no-hit attempt. Cancel is selected first. Use the curved arrow to back out.

**Walk through the fifth exit to continue.** The game saves the next world, shows who you rescued, then takes you to the next chest automatically. Nothing attacks until you choose a weapon. Pause to check your world number or save and exit, even during the celebration.

After 12 friends, light 12 beacons to bring the sun back to Star Harbor. Dawn stays on screen across launches. Choose **Play Again → Start Again** to return to Fern Hollow with your stars, secrets and settings. The [field guide](FIELD.md) covers the day rescue, night finale, optional challenges and provisional handheld checks.

## Saves and removal

**Older apps share the same save folder and can overwrite newer progress.** Use one version at a time and back up your saves before switching. Version 1.2.0 reads existing TD1 saves from `~/Library/Application Support/Tiny Dungeon/`.

Older camp saves resume at the first uncleared world or at dawn after all 24. Active rooms resume in place, including during a replay.

**Save + Exit** and window close both try to save. Reloading starts the room over with the hearts you had at entry, including the one-time charm bonus. Enemies and the room key reset together. Damage still counts against a flawless run. Shrine healing is temporary until you clear the room. A spent shield stays spent. Room one includes the weapon choice again. Older checkpoints use the health recorded at the time.

If either file cannot be read, the game protects both files for that session. Restore read access and reopen the game to recover the latest checkpoint. Any progress made while saves are locked will be lost on exit. For ordinary write failures, cancel and retry or explicitly exit without saving.

Quit before backing up the whole folder. The game loads the newest valid one of two alternating files. If both are damaged it starts fresh. Restore a backup before playing further. Move the folder aside to reset. Delete the app to uninstall and remove the save folder separately to erase progress.

## From source

Use this folder alone. Bring `game/`, `packaging/`, `tests/`, `build.sh`, [LICENSE](LICENSE) and the guides. Generated `dist/`, `build/` and `evidence/` are ignored.

Build on arm64 macOS 26 with Apple developer tools and the system commands clang, install_name_tool, vtool, lipo, plutil, codesign, perl, iconutil, sips, zip and unzip. The tested runtime set is **LuaJIT 2.1.1795877850, sdl2-compat 2.32.76 and SDL3 3.4.22**. All three native dependencies target macOS 26.0. The build checks LuaJIT and both SDL package version files. Notices correspond to those versions.

The build looks under the prefix inferred from LuaJIT on PATH. Export `PREFIX` for another matching layout with `bin/luajit`, `lib/libSDL2.dylib`, `lib/libSDL3.dylib` and the two `lib/pkgconfig/` files. It expects the tested SDL compatibility library's relative search path. No network, package manager or install step runs.

```sh
./build.sh
./tests/check.sh full
```

The build produces the app, Mac ZIP and provisional LÖVE payload. Checks extract the ZIP, use isolated saves, verify signatures and library loading, compare notices and game files, and exercise both normal play and saving failures. Omit `full` to skip the accelerated campaign. See [source and license notes](SOURCES.md) and [renderer checks and measurements](PERFORMANCE.md).

For real-time automated play, allow about 32 minutes. The driver uses dummy audio and video. Its log, 640×480 captures and isolated saves stay under the printed run folder. Use a fresh directory for each run. Change `real` to `alternate` for an accelerated run with different equipment and less precise dodges, or to `walk` to clear all 120 rooms without dashing.

```sh
run="$(mktemp -d "$PWD/build/realtime.XXXXXX")"
echo "$run"
./tests/run real "$run" > "$run/run.log"
tail -22 "$run/run.log"
```
