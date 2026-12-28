# Bellforge 0.2.0 release checks

Follow the [new game checklist](../NEW-GAME-CHECKLIST.md). Use disposable saves and browser profiles. Mute each test process before launch.

## Guardian contact and fire rows

- [x] Tested contact during recovery and warnings, simultaneous damage, killing blows, roll protection and sword reach on all three guardians.
- [x] On 256 seeds per descent, the old corner vents intersected zero mandatory center paths. Rows now cross 2,030 of 2,286 legs in Moss Foundry, 3,781 of 3,865 in Crystal Works and 5,031 of 5,202 in Ember Furnace. Walked and rolled across every row during active fire. Checked warning time, landing and cooldown.
- [x] Four D-pad and four stick runs reached the ending, with 15–33 retries. The guardian player now rolls to avoid contact as well as responding to alternating warnings. All 80 seeds per guardian passed.

## Earlier four-heart update

- [x] Ran `bash bellforge/tests/proof.sh 4096` across 12,288 maps. Four D-pad runs and four stick runs reached the ending with 12–18 retries per run. Each saved and reloaded on all three descents.
- [x] Checked one heart lost per hit, one heart restored per newly cleared fight, no repeat recovery, wounded chest choices, repeated roll contact, dodge timing, stacking through nine gifts, BF1 conversion and mixed-slot recovery.
- [x] Over 80 seeds per guardian, the player collected every chest and attempted every other dodge. Mean hits rose from 2.21 to 2.96 to 3.67. Mean patterns rose from 5.1 to 6.3 to 7.3. First attempts averaged 11.6, 13.4 and 15.0 seconds, including 0, 1 and 2 defeats respectively. All three failed encounters succeeded when the player tried to dodge every attack.
- [x] Played the web cartridge in Chromium with `--mute-audio` and disposable storage. Checked keyboard and pad controls, save, reload, reset, exit, old saves, both gift rows, all three choices, depleted hearts, the pause map and ringing a bell. Captured [gameplay](screenshots/gameplay.png) directly from the 640×480 canvas.
- [x] Rechecked pause, defeat, retry and the separate up and down arrows in muted Chromium. Captured the handheld artwork with simulated A/B controls and verified that keyboard input restores C/Z in the browser.
- [x] Built 0.2.0 twice with identical output and verified the 12 modules in each handheld and web cartridge. On a disposable simulated share, checked a fresh install and an upgrade from the original 0.1.0 build. Confirmed artwork and stock description updates, preservation of a custom description, both save slots and the old cartridge, and a repeat apply with no changes.

## Earlier gameplay checks

- [x] Reproduced the save failure on focus loss, unannounced vent damage, diagonal menu step, blocked return gate and accidental gift and ending choices. Added regression checks for each, including a reload after backtracking and confirmation before starting over.
- [x] Checked that an idle knight stays at the guardian gate, the ring prompt waits for the bell to be usable, and a new wave starts without showing the previous flames.
- [x] Ran the Bellforge Chromium test muted with current Lua loaded directly into the browser filesystem. Checked keyboard and pad actions, pause, mute, reload, reset and exit. On a 390×844 touch viewport, lower-left selected Retry Descent and upper-left selected Save and Exit.
- [x] Used a disposable mount and the previous cartridge to check preview, install, image, repeat apply and save retention. Verified that the current sources reject that stale cartridge before mount discovery.

## Earlier local checks before gameplay fixes

- [x] Built twice with `/bin/bash bellforge/packaging/portmaster/build.sh`. Both cartridges matched byte for byte. The executable launcher passed Bash syntax checks and the cartridge contained exactly the 12 source modules.
- [x] Ran the [game checks](tests/proof.lua) against the unpacked cartridge. They exercised 12,288 generated maps and finished four runs each with simulated D-pad and left-stick input. Each run covered all three bells, guardian fights, room recovery and the ending. The checks also covered reconnects, drift, damaged slots, interrupted saves and failed writes.
- [x] Verified nine fresh installs, repeat installs, eight-to-nine upgrades, changed sources, failed builds and preservation of both Bellforge slots with disposable mounts in the [sync tests](../tests/sync-knulli.sh). The run excluded cases that change file permissions.
- [x] Captured [640×480 gameplay](screenshots/gameplay.png) directly from a muted Chromium session in Moss Foundry. The arcade and simulated Ports install use the same image. Checked the title, action prompts and pause menu at native size.
- [x] Ran `python3 web/arcade.py test --browser chromium` with muted output. All nine games and eight publication checks passed. Rebuilt and repeated Bellforge checks during initial integration. A separate 62-second browser run reached room two, reloaded and resumed combat with keyboard, D-pad and left stick in separate profiles.

## Still to verify

- [ ] Check 30 minutes of varied active play with a player. The latest automated runs took about 14–17 simulated minutes each. Check that the game is understandable with words hidden and sound off.
- [ ] Repeat the full arcade and sync suites including executable-permission faults.
- [ ] On an RG40XX H, verify both controls, offline launch, suspend, resume, return to Ports, backup and removal. Record firmware, renderer, FPS, frame times, stalls and input latency for movement, combat and the busiest guardian encounter.
