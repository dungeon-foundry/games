# Sync games to KNULLI from a Mac

Sync uses macOS tools including zsh, `shasum`, `xmllint` and the system Perl with `XML::Parser` and `Digest::SHA`. Building the three native games also needs Apple Clang, `ld.lld` and the [pinned packages](handheld/native/NATIVE.md) downloaded on the first build. Tiny Dungeon uses [PortMaster's LÖVE runtime](ANBERNIC.md#tiny-dungeon-runtime-details) on the handheld.

## Build and transfer

1. From this folder, build the [native games](handheld/native/NATIVE.md) and [Tiny Dungeon](ANBERNIC.md#prepare-tiny-dungeon-on-the-mac). Keep each game's `screenshots/gameplay.png` in the project. Sync checks the 640×480 PNG header and final `IEND` chunk before connecting.

   ```sh
   bash handheld/native/build.sh
   ./tiny-dungeon/packaging/portmaster/build.sh
   ```

2. Save and quit. Let scraping finish. On the handheld, use **Start → Game Settings → Update Gamelists** to save pending edits. Leave the menu idle. Playing, changing favorites, scraping or restarting during sync can overwrite external changes.
3. **Preview** with `./sync-knulli.sh`. It finds **`smb://knulli/share`** or asks macOS to connect. Sign in if prompted. Preview leaves files untouched. An empty Ports folder shows 16 additions for all four games (11 program files including launchers and notices, four PNGs and one `gamelist.xml`). An unchanged install reports `Already up to date.`
4. Check the printed destination. [Back up saves](ANBERNIC.md#backups-and-removal), `roms/ports/gamelist.xml` and any custom artwork. **Apply** only if the list looks right.

   ```sh
   ./sync-knulli.sh --apply
   ```

5. Eject the share in Finder. **Update Gamelists again before playing.** In **Ports**, check each title, description and screenshot. Launch, save, quit and relaunch. Check favorites and artwork after the next normal restart. With Art Book Next, select **Image** under **User Interface Settings → Theme Configuration → Game Artwork** if needed.

**One game** — Only the selected build is required. Append `pocketdigger`, `monstergarden`, `boomcaves` or `tinydungeon` to both commands. For example, run `./sync-knulli.sh tinydungeon` then `./sync-knulli.sh --apply tinydungeon`.

**Multiple mounts** — Give the exact mounted root before the optional game, for example `./sync-knulli.sh "/Volumes/share-1" tinydungeon`. Use the same path with `--apply`. Sync verifies the SMB host, share and existing `roms/ports/` directory. A folder name alone never qualifies. If the connection fails, use Finder → ⌘K with the address above and preview again.

## What changes

Sync verifies transfers before installing game files, screenshots and then launchers. It merges `roms/ports/gamelist.xml` last, matching the launcher path (for example `./Tiny Dungeon.sh`). It fills missing fields with the title, description, genre, one player and a credit to the game's contributors.

KNULLI uses `<image>` for the gameplay PNG under `./images/`. Sync leaves any existing `<screenshot>` field untouched. It updates a reference to an older sync PNG for the same game if the file is missing or still matches the 16-character SHA-256 prefix in its filename. Custom paths and replacement pictures stay selected. Sync keeps earlier files and stops on symlinks (even dangling ones) or access errors.

Sync preserves other ports, nonempty user fields, favorites, play history, custom data, saves, logs, configuration and runtimes. To test offline after building all four games, run `/bin/zsh tests/sync-knulli.sh`. It uses temporary folders and simulates both mount discovery and sign-in.

## Recovery

- **Interrupted or changed during sync** — Reconnect and preview again. Files are replaced individually. Sync can add a missing launcher when the program and required SDL notice match the build. Back up and inspect any unrecognized pair before moving it aside.
- **Gamelist problem** — Before replacing an existing list by same-volume rename, sync saves a verified copy beside it as `gamelist.xml.sync-knulli-*.bak` and prints its name. Keep the current list too. With the menu idle, compare the two and recover only missing entries if newer edits exist. Otherwise copy the known-good backup back as `gamelist.xml`. Refresh again. Never delete the shared list to fix one game.
- **Sync refuses the list** — Check for invalid UTF-8 XML, duplicate launcher paths, symlinks or conflicting artwork. If only `system/configs/emulationstation/gamelists/ports/gamelist.xml` exists, back it up and copy it to `roms/ports/` before previewing. A new empty list would hide it.
- **Missing execute permission** — Rebuild a local file or use a transfer that preserves executable bits. A staged failure stops before replacements. An installed file may already have moved. SMB can show synthetic permissions, so check the game on the handheld. Avoid recursive permission changes.

## KNULLI references

The [RG40XX H](https://knulli.org/devices/anbernic/rg40xx-h/) uses EmulationStation. See [Ports and refresh](https://knulli.org/systems/portmaster/), [artwork and themes](https://knulli.org/play/scraping/), [launcher extensions](https://github.com/knulli-cfw/knulli-linux/blob/20260511/package/emulationstation/knulli-es-system/es_systems.yml#L2509-L2526) and [relative paths](https://github.com/knulli-cfw/batocera-emulationstation/blob/4041b56a714265de81de8165b34fbd10f313a891/GAMELISTS.md#reference).

The [Scarab frontend](https://github.com/knulli-cfw/knulli-linux/blob/20260511/package/emulationstation/knulli-emulationstation/knulli-emulationstation.mk#L6-L8) defines the [metadata fields](https://github.com/knulli-cfw/batocera-emulationstation/blob/4041b56a714265de81de8165b34fbd10f313a891/es-app/src/MetaData.cpp#L28-L95) and [list locations](https://github.com/knulli-cfw/batocera-emulationstation/blob/4041b56a714265de81de8165b34fbd10f313a891/es-app/src/SystemData.cpp#L1311-L1327). [Save Metadata on Exit is on by default](https://github.com/knulli-cfw/batocera-emulationstation/blob/4041b56a714265de81de8165b34fbd10f313a891/es-core/src/Settings.cpp#L179). On [reload](https://github.com/knulli-cfw/batocera-emulationstation/blob/4041b56a714265de81de8165b34fbd10f313a891/es-app/src/SystemData.cpp#L799-L803) or [exit](https://github.com/knulli-cfw/batocera-emulationstation/blob/4041b56a714265de81de8165b34fbd10f313a891/es-app/src/SystemData.cpp#L1223-L1238), it can [rewrite changed entries from memory](https://github.com/knulli-cfw/batocera-emulationstation/blob/4041b56a714265de81de8165b34fbd10f313a891/es-app/src/Gamelist.cpp#L352-L458). Sync checks for changes before replacement but cannot lock the frontend.

[Handheld guide](ANBERNIC.md) · [New game checklist](NEW-GAME-CHECKLIST.md) · [Games](README.md)
