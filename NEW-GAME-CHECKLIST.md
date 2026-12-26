# New game checklist

Start with the [Anbernic RG40XX H](ANBERNIC.md). Use one copy of this list per game.

## Make it fun on the handheld

- [ ] Describe the goal in one sentence. Let a new player try the main action and see a result in the first few seconds.
- [ ] Give the player at least 30 fun minutes of active play. Play through new challenges, choices and a satisfying finish. Exclude menus, waiting and repeated grinding.
- [ ] Teach through play. Make mistakes easy to understand and retries quick. Check that a new player can recover without help.
- [ ] Target KNULLI on the H700, 64-bit ARM Linux. Choose the [native SDL2 build](handheld/native/NATIVE.md) or a verified PortMaster runtime such as [Tiny Dungeon's LÖVE setup](ANBERNIC.md#tiny-dungeon-runtime-details). Check frame pacing, memory and sound.
- [ ] Make every action and menu work on the D-pad and face buttons. Check diagonals, held buttons, confirm, back, Start to pause, mute and save and quit. Show physical button positions. Avoid keyboard, mouse and touch requirements.
- [ ] Check the full 640×480 screen at handheld size. Keep text readable, edges visible and cues clear without sound or color alone.
- [ ] Use original or licensed assets and include notices. Start, play, save and finish offline with no account, downloads or first-run setup in the game.

## Save and package

- [ ] Pick a stable title and unique folder ID. Document the checkpoint, settings and recovery paths under the game's own `conf/`. Test a fresh start, save and quit, relaunch, a damaged save, a failed write and an upgrade with existing progress.
- [ ] Build into `build/knulli/ports/`. Place `Title.sh` beside `id/`. Use relative paths, the right runtime and executable permissions. Check exit back to Ports and keep shared settings untouched.
- [ ] Build from clean sources and run the game tests. Check the ARM executable or archive contents, launcher syntax and licenses. Test the Mac build separately if provided.
- [ ] Register the title, selector, exact program path, launcher and required files in the builder and [sync script](sync-knulli.sh). Include the game in the default build and support building it alone. Match the source folder, such as `tiny-dungeon`, to the title. Keep saves, logs and runtimes out of the transfer.
- [ ] Capture actual gameplay at 640×480 as `screenshots/gameplay.png` in the game folder. Add a short, child-friendly description and accurate genre to [the gamelist helper](handheld/gamelist.pl). Verify the title, player count and credit. Omit unknown details.
- [ ] Update the [README](README.md), game guide, [controls and backups](ANBERNIC.md) and [sync guide](SYNC.md) with commands, screenshots and removal steps.

## Check new installs and updates

- [ ] Extend and run `/bin/zsh tests/sync-knulli.sh` with disposable mounts. Test direct `--apply` from clean sources, changed sources and a failed build with old output. Failures must stop before mount discovery. Check the default `smb://knulli/share`, optional mounted path, wrong host, cancellation and ambiguous mounts.
- [ ] Preview all games and one selector. Confirm only selected games build locally and preview never writes to the share. Apply and check exactly one `./Title.sh` entry. Compare the PNG at `<image>` with the gameplay capture. Leave any `<screenshot>` field untouched. Repeat and expect byte-identical builds and no changes on the share.
- [ ] Upgrade an original image and a user replacement with the same filename as its predecessor. Only the original should switch to the new picture. Check backup recovery, favorites, play history, unrelated ports and saves.
- [ ] Test refusal of truncated PNGs, malformed XML, duplicate entries, unsafe links and concurrent edits.
- [ ] Review the diff and test results. Remove unrelated changes and generated files. Record which checks still need real hardware.

## Verify on the device

- [ ] Back up saves, the Ports list and artwork. Follow [the refresh and sync steps](SYNC.md). Check the destination in `./sync-knulli.sh id` before using `./sync-knulli.sh --apply id`. Replace `id` with the selector.
- [ ] On an RG40XX H, verify the Ports picture and description, launch offline, play for 30 minutes, check controls, pause, suspend and resume, save and exit, then relaunch after a normal restart. Record the firmware and results.
- [ ] Try an upgrade and [removal](ANBERNIC.md#backups-and-removal) with a backup. Confirm that saves restore and other games, artwork and shared runtimes still work.
