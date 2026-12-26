# Playing and checking Boom Caves

## Finding a route

The atlas shows unlocked rooms in pink, rescues in blue, all-star clears in mint and all-star clears within par in gold. Each row is a chapter. Move up or down to scroll. A rescue unlocks the following room immediately.

| Chapter | Try this |
|---|---|
| 1–2 · Moss Lanterns and Honey Vault | Follow the blast through a wall, try a high drop and aim for a blossom between targets. |
| 3–4 · Frost Bells and Skipstone Bay | Overlap blasts to break ice, then use moss to climb under a shelf. |
| 5–6 · Echo Reef and Sunroot | Light linked pearls from a reachable pocket. In Crooked Path, try a high bank over the stone lip. |
| 7 · Spring Caps | Make a real rebound before hitting a chevron. Try banking into the relay itself. |
| 8 · Chime Steps | Plan the order of the numbered groups. In Downbeat, hit the first puff and send the next two waves down the line. |
| 9 · Sky Loom | Use a blue column to reach a distant bolt. Look for intersections that split the blast. |
| 10 · Switchbacks | Compare a floor skip with a high arc. Choose which obstacles to leave in place as banks. |
| 11 · Twin Falls | Two chevrons need two actual bounces. Try the floor, then the side of a nest. |
| 12 · Tide Clocks | Decide when to spend a one-use pearl so its wave arrives after the next group wakes. |
| 13 · Split Peaks | A double bank can carry through both branches of a relay. Check which ledge lets you reach the fork. |
| 14 · Morning Star | Mix the routes. In All Together, a pearl can feed a column and then a row. |

If a useful relay fires too soon, press Z to undo. If you need a hint, open Field Notes or enable Chain Assist. In the source copy, `tests/gold.txt` contains one solution per room using degrees, displayed power and bounce count. Stay for stars if you rescue the last puff early.

## Automated routes and timing

Of these four routes, only the one with optional return visits exceeds 30 minutes of aim inputs. The fixed solutions earn all 168 golds in one pass with **16:27.2 of aim inputs**. These measurements describe automated controls. They cannot predict human solving time or establish a minimum playtime.

| Route | Result | Aim steps | Aim time | Flight and chains |
|---|---|---:|---:|---:|
| Direct gold, calculated from fixed solutions | 168 golds in 920 tosses | 4,936 | 16:27.2 | Excluded from calculation |
| Sprint, accelerated with instant finish | 168 first clears, 74 golds | 3,570 | 11:54.0 | 0:27.8 |
| Normal first clears, paced | 168 first clears, 100 golds | 5,086 | 16:57.2 | 15:47.1 |
| Rescue and optional mastery, instant finish | 66 golds on first clears and 102 on return visits | 9,551 | 31:50.2 | 0:47.6 |

One aim step is a 5° angle change, one power level or one forward bounce selection. The automation uses a separate tap every 12 frames at 60 Hz, or five steps per second. Holding a direction in the game moves once on press, repeats on the 15th update and then every five updates. This can be faster. Bounce selection takes individual presses. The aim column excludes throws, menu navigation, the command to stay for stars, idle time and resolution.

**Direct gold** starts each chamber at 45°, power 8 and zero bounces. For each target in `tests/gold.txt`, count the absolute angle change divided by five, the absolute power change and the forward steps through 0 → 1 → 2 → 0. Keep the last settings between tosses. This gives 2,336 angle steps, 1,993 power steps and 607 bounce steps. Stay for stars when necessary before continuing.

**First clears** stop at the first rescue clear of each room. The 1.1.0 paced run took 32:44.3 including skippable flight and chains. The separate sprint favored nearby settings and took 12:21.8 of simulated active play including the brief resolution before instant finish. The 1.1.2 accelerated checks matched the earlier routes room by room.

**Optional mastery** starts a separate campaign. It prioritizes freeing puffs, then clearing terrain and triggering relays, then shorter flights. It uses the fixed solution if that plan stalls or exceeds par. Its first clears take 6,934 aim steps (23:06.8). After the ending, the automated player selects only rooms missing gold in the Atlas. Collecting all stars within par adds 2,617 counted steps (8:43.4), including 60 star hunts. The count excludes 507 steps (1:41.4) across 92 repeated board changes. The same gold awards apply with Chain Assist on or off.

## Reproducing the checks

- `sh scripts/check.sh` exercises denied checkpoint and metadata access in an isolated folder, short reads, corrupt backups, save retry and confirmed discard, sound, keyboard and injected pad events, pause, restart, undo, hunting, bank inheritance, numbered groups and branching waves. It checks the 17 angles, 14 speeds and three bounce settings on every fresh board. It also checks layout uniqueness, target conservation and fixed all-star solutions through the animated game. A separate search substitutes a different first impact at least eight pixels away and tests the rest of the route. Par is an award threshold. These checks do not prove an optimal solution or cover every possible history.
- `sh scripts/play.sh short` loads Daybreak alone and runs its fixed gold route at 60 Hz. This isolated rendering check does not contribute to any campaign time.
- `sh scripts/play.sh fast` plays the campaign without wall-clock pacing. `sh scripts/play.sh realtime` plays the same route at 60 Hz against a monotonic clock. Both start fresh, stop each room at its first rescue clear and advance normally through the ending. The planner searches legal inputs before the clock starts and takes the fixed solution when it uses fewer throws.
- `sh scripts/play.sh sprint` separately favors nearby aim settings and presses toss again to finish immediately. It reports simulated seconds without pacing and has no minimum time.
- `sh scripts/play.sh mastery-fast` simulates the rescue and mastery route. `sh scripts/play.sh mastery` paces the same inputs at 60 Hz. Both check every toss changes the board and reload all 168 golds after exiting. For each chamber, the test records the tiles before and after each toss. If the optional route repeats that pair, it excludes the adjustment time even if the aim differed. Use the `combined` line for the net totals. The final frame report includes all repeated setup.
- `sh scripts/relocate.sh` builds from a fresh source copy under a path with spaces. It verifies the extracted archive with networking denied, checks the bundled SDL load and runs the regressions and fast campaign.

The players use SDL events, game updates, saves, the software canvas, texture presentation and audio mixer. Each aim adjustment uses 12 frames. There is no added preview hold. Active frames cover these adjustments and throw resolution only. Loading, menus, victory screens and idle frames contribute nothing. The normal paced run checks both active frames and elapsed active seconds against 1,800 seconds. Mastery reports aim frames converted to seconds and elapsed aim time separately.

Reports separate update and draw times from frame intervals. A slow-frame entry records the frame, room, preceding interval, input, update, drawing and any screenshot taken. Drawing includes PNG capture when requested. The interactive loop caps elapsed time per cycle at 100 ms. The test clock catches up to its schedule. Dummy-driver observations cannot establish visible frame pacing, human completion time or physical controller behavior.

## Portability and credits

The 320×240 pixel canvas is letterboxed at 640×480. SDL3 handles video, events, audio, timing and save-directory discovery. There is no tested handheld binary. A port would need checks for firmware, supported libraries, input mapping, save location, suspend and audio.

Game code, chambers, lettering, sprites, scenery, icon and synthesized effects were created for this project. No third-party artwork, fonts, recordings or music are bundled.

Simple DirectMedia Layer (SDL3) is the sole bundled third-party runtime. Its zlib license and version are in the app’s Resources directory as SDL3-LICENSE.txt and SDL3-VERSION.txt. The build adjusts its install name and local signature. Upstream is https://www.libsdl.org/ .
