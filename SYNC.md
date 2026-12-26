# Sync games to KNULLI from a Mac

Quit the games and [back up saves](ANBERNIC.md#backups-and-removal). From the repository root, build the [three native games](handheld/native/NATIVE.md) and [Tiny Dungeon](ANBERNIC.md#prepare-tiny-dungeon-on-the-mac) into `build/knulli/ports/`.

```sh
bash handheld/native/build.sh
./tiny-dungeon/packaging/portmaster/build.sh
```

In Finder press ⌘K and connect to `smb://KNULLI/share`. Use the mounted **share root** with its existing `roms/ports/` folder. Preview first, then apply if the list looks right.

```sh
./sync-knulli.sh "/Volumes/share"
./sync-knulli.sh --apply "/Volumes/share"
```

Both commands expect all four builds. To sync one, append `pocketdigger`, `monstergarden`, `boomcaves` or `tinydungeon` to both commands. For example, `./sync-knulli.sh --apply "/Volumes/share" tinydungeon` installs just Tiny Dungeon.

Sync verifies changed files before replacing them individually, launchers last. Saves, configuration, logs, runtimes and other ports stay in place.

**If interrupted**, reconnect and preview again. Sync can add a missing launcher when the program and any required SDL notice match the build byte for byte. Back up and inspect any unrecognized pair before moving it aside.

**Missing execute permission?** Rebuild if the error names a local build file. A staged failure stops before any replacements. An installed file may already have been renamed. Use a transfer that preserves executable bits for the affected game, then preview again. Sync never runs `chmod`. Avoid recursive permission changes.

**Check on the handheld.** SMB can show synthetic permissions on the Mac. Eject the share in Finder and launch each synced game from **Ports** on the RG40XX H to confirm it runs. If needed, use **Start → Game Settings → Update Gamelists**.
