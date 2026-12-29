# Sync games to KNULLI from a Mac

From the project root, `./sync-knulli.sh --apply` builds all twelve games. It includes [missing Godot dependencies](#quiver-deep-dependencies) by default. Omit `--apply` to preview. Both commands build the selected games in a fresh temporary folder, verify the files and 640×480 gameplay PNGs, then refresh `build/knulli/ports/` before looking for the share. A failed or incomplete build stops sync and leaves the previous export intact. Use `./sync-knulli.sh --help` to see the syntax without building or connecting.

Sync uses macOS tools including zsh, `shasum`, `xmllint` and the system Perl with `XML::Parser`, `Digest::SHA` and `Digest::MD5`. The [native games](handheld/native/NATIVE.md) also need Apple Clang, Clang++ and `ld.lld` on `PATH`. The first native build downloads about 11 MiB of pinned Debian packages. Later builds recheck and reuse those downloads. Selecting [Tiny Dungeon](ANBERNIC.md#prepare-tiny-dungeon-on-the-mac), [Duck & Cover](ANBERNIC.md#duck--cover), [Sprout Spout](ANBERNIC.md#sprout-spout), [Crate Quay](ANBERNIC.md#crate-quay), [Bellforge](ANBERNIC.md#bellforge) or [Sunken Summit](ANBERNIC.md#sunken-summit) alone needs only built-in Mac tools. All six use [PortMaster's LÖVE runtime](ANBERNIC.md#tiny-dungeon-runtime-details) on the handheld.

## Build and transfer

1. Save and quit. Let scraping finish. On the handheld, use **Start → Game Settings → Update Gamelists** to save pending edits. Leave the menu idle. Playing, changing favorites, scraping or restarting during sync can overwrite external changes.
2. **Preview** with `./sync-knulli.sh`. After building locally, it finds **`smb://knulli/share`** or asks macOS to connect. Sign in if prompted. Preview never writes to the share. An empty Ports folder shows 41 additions for twelve games (28 program files including launchers and notices, twelve PNGs and one `gamelist.xml`), plus up to two shared Godot dependencies outside Ports. An unchanged install reports `Already up to date.`
3. Check the printed destination. [Back up saves](ANBERNIC.md#backups-and-removal), `roms/ports/gamelist.xml` and any custom artwork. **Apply** only if the list looks right.

   ```sh
   ./sync-knulli.sh --apply
   ```

4. Eject the share in Finder. **Update Gamelists again before playing.** In **Ports**, check each title, description and screenshot. Launch, save where supported, quit and relaunch. Check favorites and artwork after the next normal restart. With Art Book Next, select **Image** under **User Interface Settings → Theme Configuration → Game Artwork** if needed.

**One game** — Append a selector to either command. For example, preview with `./sync-knulli.sh quiverdeep`. After checking the destination and backup, run `./sync-knulli.sh --apply quiverdeep`. For the [M + Start shortcut](ANBERNIC.md#quick-controller-check) across games, run a full sync. Some programs change under the same filename. Sync preserves each game’s `conf/` folder.

| Selector | Launcher under `roms/ports/` | Program |
|---|---|---|
| `pocketdigger` | `Pocket Digger.sh` | `pocketdigger/pocketdigger.aarch64` |
| `monstergarden` | `Monster Garden.sh` | `monstergarden/monstergarden.aarch64` |
| `boomcaves` | `Boom Caves.sh` | `boomcaves/boomcaves.aarch64` |
| `siltwake` | `Siltwake.sh` | `siltwake/siltwake.aarch64` |
| `tinydungeon` | `Tiny Dungeon.sh` | `tinydungeon/TinyDungeon-1.2.0-provisional.love` |
| `duckandcover` | `Duck & Cover.sh` | `duckandcover/DuckAndCover-1.0.2.love` |
| `sproutspout` | `Sprout Spout.sh` | `sproutspout/SproutSpout-1.0.2.love` |
| `cratequay` | `Crate Quay.sh` | `cratequay/CrateQuay-0.1.2.love` |
| `bellforge` | `Bellforge.sh` | `bellforge/Bellforge-0.2.0.love` |
| `sunken-summit` | `Sunken Summit.sh` | `sunken-summit/SunkenSummit-1.0.0.love` |
| `quiverdeep` | `Quiver Deep.sh` | `quiverdeep/QuiverDeep-<SHA-256>.pck` |
| `cairnkey` | `Cairn Key.sh` | `cairnkey/CairnKey-<SHA-256>.pck` |

<a id="quiver-deep-dependencies"></a>

### Shared Godot dependencies

A full apply or a single-game apply with `quiverdeep` or `cairnkey` adds missing [gptokeyb and FRT 4.1.3](ANBERNIC.md#quiver-deep) under `system/.local/share/PortMaster/` once for both games. Sync checks an existing helper for execute permission, the ARM64 Linux loader and a `/dev/uinput` reference. It requires the exact FRT image. It never replaces existing dependencies, changes their permissions or runs either on the Mac.

Preview, other selectors and ready installs make no runtime requests. Apply checks SHA-256 in `~/Library/Caches/knulli-sync/` and downloads absent files with macOS `curl` from pinned HTTPS URLs (about 22.4 MiB total). A verified cache works offline. If a cache file fails verification, inspect it and move it aside before retrying. Check symlinks, permissions and damaged files on the handheld separately.

If a prerequisite fails inspection or a download fails, a full sync warns and skips both Godot games, their artwork and their menu entries. An explicit `quiverdeep` or `cairnkey` request stops before writing to the share. A transfer failure stops sync before publishing the game. Preview and retry to complete any partial pair. Earlier game installs stay in place.

The Mac uses system Perl to pack the text sources without launching Godot. The pack’s SHA-256 identifies the build. Sync recognizes the digging release of Cairn Key and earlier Quiver Deep releases by their exact launcher templates and verifies each installed pack against its launcher hash. It adds the new pack before switching launchers and keeps the old pack. A damaged pack or modified launcher stops the upgrade. Sync updates stock menu descriptions and preserves custom text. Back up [both Quiver Deep checkpoints and older Cairn Key files](ANBERNIC.md#backups-and-removal). Cairn Key now starts fresh. Sync leaves `quiverdeep/conf/` and `cairnkey/conf/` alone.

### Other games and mounts

For [Siltwake](siltwake/), preview with `./sync-knulli.sh siltwake` and apply with `./sync-knulli.sh --apply siltwake`. Back up both expedition slots under `siltwake/conf/`. Sync leaves them alone. See [safe removal](siltwake/#saves-and-removal).

The [Duck & Cover](duck-and-cover/) launcher has a literal ampersand in its filename. Its XML path is `./Duck &amp; Cover.sh`. Preview with `./sync-knulli.sh duckandcover` and apply with `./sync-knulli.sh --apply duckandcover`. For an existing 1.0.0 or 1.0.1 pair, sync verifies the old archive, installs 1.0.2 and updates the launcher. The old archive and the entire `duckandcover/conf/` folder stay in place.

For **Sprout Spout**, `./sync-knulli.sh --apply sproutspout` upgrades a verified 1.0.0 or 1.0.1 pair to 1.0.2. It keeps the old archive and both saves in `sproutspout/conf/`.

For **Crate Quay**, sync verifies the 0.1.0 or 0.1.1 pair and installs 0.1.2 before switching the launcher. The old archive and both saves in `cratequay/conf/` stay in place.

For **Bellforge**, sync checks the 0.1.0 pair, installs 0.2.0 and switches the launcher. It updates the stock description and artwork while keeping custom entries, the old cartridge and both saves in `bellforge/conf/`. Back up both slots first. For rollback, restore the old launcher and its matching [BF1 saves](bellforge/#saves-and-recovery) together.

**Multiple mounts** — Give the exact mounted root before the optional game, for example `./sync-knulli.sh "/Volumes/share-1" tinydungeon`. Use the same path with `--apply`. Sync verifies the SMB host, share and existing `roms/ports/` directory. A folder name alone never qualifies. If the connection fails, use Finder → ⌘K with the address above and preview again.

<a id="pixel-arcade"></a>

## Dungeon Arcade

On the RG40XX H with [KNULLI Scarab 20260511](https://github.com/knulli-cfw/knulli-linux/releases/tag/20260511), set up one [dynamic collection](https://knulli.org/configure/collections/#dynamic-collections). It uses the game family so developer credits can stay as they are.

1. Follow the preview, apply and **Update Gamelists** steps above. Re-sync older installs once to fill in the family. A single-game sync updates only that game.
2. In the full English interface, check **Start → Game Collection Settings → Custom Game Collections** first. Keep any existing **Pixel Arcade** or **Dungeon Arcade** collection to avoid a duplicate. For a new collection, choose **Create New Dynamic Collection** in **Game Collection Settings**, choose **Enter Name** if offered and type **Dungeon Arcade**.
3. In **Edit Dynamic Collection Filters**, open **Systems**. All systems start checked. Choose **Select None**, then check **Ports**. Under **Family**, select only **PIXEL ARCADE (SYNC-KNULLI)**. Leave **Find Games** blank and other filters unset. Choose **Back** to save. If the family is missing, check that a synced game with that family is visible in Ports, refresh and edit the existing filter.
4. Check the titles against Ports. Depending on the theme and **Group Custom Collections**, look under **Collections**. Creation enables the collection. To hide or re-enable it, use **Game Collection Settings → Custom Game Collections**.

After each later sync, use **Start → Game Settings → Update Gamelists** again. EmulationStation reloads the saved filter and includes new titles automatically. Sync never writes collection files or frontend settings. The collection follows the frontend’s [game list](https://github.com/knulli-cfw/batocera-emulationstation/blob/4041b56a714265de81de8165b34fbd10f313a891/es-app/src/Gamelist.cpp#L142-L187). If configured to trust XML alone, it can show stale entries after a launcher is removed.

Sync fills missing or blank `<family>` fields with `Pixel Arcade (sync-knulli)`. This legacy value keeps existing collection filters working. Sync preserves annotated fields and existing values. A different family from a user or scraper excludes that game. Reserve this value for these ports. Any other port with the same family, ignoring case, will match too. If Ports is the only available system, selecting all systems saves no system restriction.

## What changes

Sync verifies transfers before installing game files, screenshots and then launchers. It merges `roms/ports/gamelist.xml` last, matching the launcher path (for example `./Tiny Dungeon.sh`). It fills missing fields with the title, description, genre and one player. It retains the contributor credits for the original four titles and omits unknown developer credits for Duck & Cover, Sprout Spout, Crate Quay, Bellforge, Quiver Deep, Cairn Key and Sunken Summit.

KNULLI uses `<image>` for the gameplay PNG under `./images/`. Sync leaves any existing `<screenshot>` field untouched. It updates a reference to an older sync PNG for the same game if the file is missing or still matches the 16-character SHA-256 prefix in its filename. Custom paths and replacement pictures stay selected. Sync keeps earlier files and stops on symlinks (even dangling ones) or access errors.

**Sunken Summit** uses `Sunken Summit.sh` for fresh installs and upgrades. The normal sync handles the exact 0.1.0 through 0.4.0 launchers and the 1.0.0 launcher previously installed under the old filename. Preview shows the new launcher and a backup. Apply moves the verified previous script to `Sunken Summit.sh.sync-knulli.bak` before installing the new launcher. It updates the existing menu path, stock title, description and artwork while preserving favorites, custom fields and play history. Refresh gamelists and check for one entry in Ports.

The [new save folder](sunken-summit/#saves-and-recovery) starts each climb at 0/12 on first play. Existing progress in either folder stays untouched. If interrupted, keep the launcher backup in place, preview and apply again. If sync reports a custom script, two launchers, a backup collision or conflicting menu paths, back up both launchers and the list before inspecting them. Keep custom copies outside Ports and reconcile duplicate entries without losing history before retrying.

For Pocket Digger, sync replaces the exact previous stock description about gems with the rabbit rescue goal. Custom descriptions stay in place. Keep the whole `pocketdigger/conf/` folder for both adventures.

Sync preserves other ports, nonempty user fields, favorites, play history, custom data, saves, logs, configuration and runtimes. When upgrading Tiny Dungeon from 1.1.1, sync installs the 1.2.0 archive before switching the launcher and leaves the previous archive in place.

To test from a Git checkout, run `/bin/zsh tests/sync-knulli.sh`. It builds from a disposable source copy and simulates mount discovery and sign-in. Keep the release history available locally. The tests build all ten packages from `b7cdaf6` and check the upgrade to twelve games, earlier releases, save preservation and repeat syncs. They can run offline if the pinned packages are already in `build/knulli-native/deb/`.

## Recovery

- **Interrupted or changed during sync** — Reconnect and preview again. Files are replaced individually. Sync can add a missing launcher when the program and required SDL notice match the build. Back up and inspect any unrecognized pair before moving it aside.
- **Unrecognized launcher** — Sync stops before replacing a modified script. Keep a backup of your changes and restore the matching stock launcher and program together before retrying.
- **Gamelist problem** — Before replacing an existing list by same-volume rename, sync saves a verified copy beside it as `gamelist.xml.sync-knulli-*.bak` and prints its name. Keep the current list too. With the menu idle, compare the two and recover only missing entries if newer edits exist. Otherwise copy the known-good backup back as `gamelist.xml`. Refresh again. Never delete the shared list to fix one game.
- **Sync refuses the list** — Check for invalid UTF-8 XML, duplicate launcher paths, symlinks or conflicting artwork. If only `system/configs/emulationstation/gamelists/ports/gamelist.xml` exists, back it up and copy it to `roms/ports/` before previewing. A new empty list would hide it.
- **Missing execute permission** — Rebuild a local file or use a transfer that preserves executable bits. A staged failure stops before replacements. An installed file may already have moved. SMB can show synthetic permissions, so check the game on the handheld. Avoid recursive permission changes.

## KNULLI references

Scarab’s EmulationStation source shows [collection creation and naming](https://github.com/knulli-cfw/batocera-emulationstation/blob/4041b56a714265de81de8165b34fbd10f313a891/es-app/src/guis/GuiCollectionSystemsOptions.cpp#L156-L218), [automatic activation](https://github.com/knulli-cfw/batocera-emulationstation/blob/4041b56a714265de81de8165b34fbd10f313a891/es-app/src/guis/GuiCollectionSystemsOptions.cpp#L438-L496), [filter controls and saving](https://github.com/knulli-cfw/batocera-emulationstation/blob/4041b56a714265de81de8165b34fbd10f313a891/es-app/src/guis/GuiGamelistFilter.cpp#L16-L255), [family indexing](https://github.com/knulli-cfw/batocera-emulationstation/blob/4041b56a714265de81de8165b34fbd10f313a891/es-app/src/FileFilterIndex.cpp#L264-L435), [saved filter format](https://github.com/knulli-cfw/batocera-emulationstation/blob/4041b56a714265de81de8165b34fbd10f313a891/es-app/src/FileFilterIndex.cpp#L1157-L1238) and [how the list is rebuilt](https://github.com/knulli-cfw/batocera-emulationstation/blob/4041b56a714265de81de8165b34fbd10f313a891/es-app/src/CollectionSystemManager.cpp#L1089-L1119).

The [RG40XX H](https://knulli.org/devices/anbernic/rg40xx-h/) uses EmulationStation. See [Ports and refresh](https://knulli.org/systems/portmaster/), [artwork and themes](https://knulli.org/play/scraping/), [launcher extensions](https://github.com/knulli-cfw/knulli-linux/blob/20260511/package/emulationstation/knulli-es-system/es_systems.yml#L2509-L2526) and [relative paths](https://github.com/knulli-cfw/batocera-emulationstation/blob/4041b56a714265de81de8165b34fbd10f313a891/GAMELISTS.md#reference).

The [Scarab frontend](https://github.com/knulli-cfw/knulli-linux/blob/20260511/package/emulationstation/knulli-emulationstation/knulli-emulationstation.mk#L6-L8) defines the [metadata fields](https://github.com/knulli-cfw/batocera-emulationstation/blob/4041b56a714265de81de8165b34fbd10f313a891/es-app/src/MetaData.cpp#L28-L95) and [list locations](https://github.com/knulli-cfw/batocera-emulationstation/blob/4041b56a714265de81de8165b34fbd10f313a891/es-app/src/SystemData.cpp#L1311-L1327). [Save Metadata on Exit is on by default](https://github.com/knulli-cfw/batocera-emulationstation/blob/4041b56a714265de81de8165b34fbd10f313a891/es-core/src/Settings.cpp#L179). On [reload](https://github.com/knulli-cfw/batocera-emulationstation/blob/4041b56a714265de81de8165b34fbd10f313a891/es-app/src/SystemData.cpp#L799-L803) or [exit](https://github.com/knulli-cfw/batocera-emulationstation/blob/4041b56a714265de81de8165b34fbd10f313a891/es-app/src/SystemData.cpp#L1223-L1238), it can [rewrite changed entries from memory](https://github.com/knulli-cfw/batocera-emulationstation/blob/4041b56a714265de81de8165b34fbd10f313a891/es-app/src/Gamelist.cpp#L352-L458). Sync checks for changes before replacement but cannot lock the frontend.

[Handheld guide](ANBERNIC.md) · [New game checklist](NEW-GAME-CHECKLIST.md) · [Games](README.md)
