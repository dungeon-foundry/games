# Bellforge 0.1.0 release checks

Follow the [new game checklist](../NEW-GAME-CHECKLIST.md). Use disposable saves and browser profiles. Mute each test process before launch.

## After gameplay fixes

- [x] Ran `bash bellforge/tests/proof.sh 4096` on current sources. The suite checked 12,288 maps and completed four runs with each simulated control method. Active simulation totaled 2,631 seconds on D-pad and 2,577 seconds on stick, including retries. Each run saved and reloaded on all three descents.
- [x] Reproduced the save failure on focus loss, unannounced vent damage, diagonal menu step, blocked return gate and accidental gift and ending choices. Added regression checks for each, including a reload after backtracking and confirmation before starting over.
- [x] Checked that an idle knight stays at the guardian gate, the ring prompt waits for the bell to be usable, and a new wave starts without showing the previous flames.
- [x] Simulated all three guardians over 80 seeds with every chest collected, alternating gift choices and an attempted roll on every other attack. Mean hits taken rose from 1.49 to 2.00 to 2.46. Mean fight lengths were 9.8, 12.0 and 13.9 seconds. The check compares attack counts and damage across encounters, without requiring exact times.
- [x] Ran the Bellforge Chromium test muted with current Lua loaded directly into the browser filesystem. Checked keyboard and pad actions, pause, mute, reload, reset and exit. On a 390×844 touch viewport, lower-left selected Retry Descent and upper-left selected Save and Exit.
- [x] Used a disposable mount and the previous cartridge to check preview, install, image, repeat apply and save retention. Verified that the current sources reject that stale cartridge before mount discovery.

## Earlier local checks before gameplay fixes

- [x] Built twice with `/bin/bash bellforge/packaging/portmaster/build.sh`. Both cartridges matched byte for byte. The executable launcher passed Bash syntax checks and the cartridge contained exactly the 12 source modules.
- [x] Ran the [game checks](tests/proof.lua) against the unpacked cartridge. They exercised 12,288 generated maps and finished four runs each with simulated D-pad and left-stick input. Each run covered all three bells, guardian fights, room recovery and the ending. The checks also covered reconnects, drift, damaged slots, interrupted saves and failed writes.
- [x] Verified nine fresh installs, repeat installs, eight-to-nine upgrades, changed sources, failed builds and preservation of both Bellforge slots with disposable mounts in the [sync tests](../tests/sync-knulli.sh). The run excluded cases that change file permissions.
- [x] Captured [640×480 gameplay](screenshots/gameplay.png) directly from a muted Chromium session in Moss Foundry. The arcade and simulated Ports install use the same image. Checked the title, action prompts and pause menu at native size.
- [x] Ran `python3 web/arcade.py test --browser chromium` with muted output. All nine games and eight publication checks passed. Rebuilt and repeated Bellforge checks during initial integration. A separate 62-second browser run reached room two, reloaded and resumed combat with keyboard, D-pad and left stick in separate profiles.

## Still to verify

- [ ] Check 30 minutes of varied active play with a player. Automated runs took about 9–13 simulated minutes each. Check that the game is understandable with words hidden and sound off.
- [ ] Rebuild and recheck the updated handheld and web cartridges. Repeat the full sync suite including executable-permission faults.
- [ ] On an RG40XX H, verify both controls, offline launch, suspend, resume, return to Ports, backup and removal. Record firmware, renderer, FPS, frame times, stalls and input latency for movement, combat and the busiest guardian encounter.
