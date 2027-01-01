<a id="pixel-arcade"></a>

# Dungeon Arcade

From the repository root, run `python3 web/arcade.py preview` and open
[the local arcade](http://127.0.0.1:8432/). Use `--port 0` for a free port.
The server binds to loopback and serves only the public build. Use the same
host and port to keep playing with the same browser saves.

The build supports Apple silicon macOS and x86-64 Linux. It needs Python
3.11+, Node 24 with npm, Perl, CMake, Make, curl, unzip and tar with xz support. The
first run downloads the compiler, sources, Godot editor and export templates
under `web/build/`. No installed game engine or cross-origin isolation is needed.

- `python3 web/arcade.py build` creates and checks `web/dist/`.
- `python3 web/arcade.py test` rebuilds and tests Chromium, Firefox and WebKit
  in disposable profiles. Add `--browser chromium` for the CI gate. Playwright
  downloads the browser engines locally. Linux needs their system libraries.

## Play and saves

Top Picks lists Sunken Summit, Duck & Cover, Bellforge, Quiver Deep and Siltwake. Other Games lists the remaining seven. Use arrows to choose a game and **Enter** or **Space** to play. On a
standard controller, use the D-pad or left stick and the bottom button.
Press **Space** to confirm a menu choice, including resume, retry and gifts.

In games, use **WASD** or **← ↑ ↓ →** to move or aim. The highlighted
half of each mouse icon shows which button to press on the game screen.
**Space** jumps in Monster Garden and Sunken Summit. Use **Z** to shoot in
Monster Garden. To keep jump taps from skipping seed cards, the ending or its
map, release **Space** for half a second or press **Z** to confirm immediately.
Moving to a seed or map location also makes the next **Space** press immediate.
Use **Space** or **Enter** to toss in Boom Caves. In Tiny Dungeon, press either
**Shift** key or **X** to dash or go back.

In [Siltwake](../siltwake/), press **G** or **Select** to enter or leave Build. Move the cursor with the D-pad or arrows. **L / R** or the shoulders choose a picture. **Space / C** or **A** places or toggles a gate. **Z** or **B** removes a piece. In play the pickaxe removes any piece. Build replaces the ground and liquids in a 9×9 square. Choose the sprout one step left from Stone to lay ordinary Dirt. Spouts, wheels and drains keep working while you explore. The compact grid starts a fresh cave in separate v12 slots. The previous build can still open your untouched v11 cave.

Aim and swim with the arrows or WASD. Hold **R** to aim in place. **Space**, **C** or left click mines or confirms. **Z** or right click boosts or cancels. Tap **X** to cycle clockwise. Hold X, aim and release X to select. Release without aiming to cancel. Clockwise from the top, the wheel shows Fire, Lava, Water, Earth, Oil, Sand, Frost and Gas. Hold **Y** or **V** to spray and steer with a direction. Aim Earth at solid ground to build, even underwater. On the touch or desktop pad use **A** to mine, **B** to boost, **Y** to spray, **X** to cycle or hold and drag to choose and **R1** to aim. On a controller use the left face button to spray, the top button to switch and the right shoulder to aim. Pause for labeled controls. **Esc → ↑ → Space** saves and exits. Reopening resumes your cave. To replace it, pause, choose **New World**, move right to **Replace** and confirm.

In Bellforge, hold **C**, **Space**, **Enter** or left-click to slash. **Z** or right-click rolls through foes and hot grates. Keep a sword’s reach from guardians to avoid contact damage. **Esc** pauses and **M** toggles sound. Confirming **Reset save** clears both Bellforge checkpoints and its settings in this browser.

In Crate Quay, **Z** or **Undo** takes back a step. **R** restarts, **Esc** pauses and **Enter** picks or advances. The confirmed **Reset save** clears only Crate Quay in this browser.

In Quiver Deep, clear each fight and collect every crystal across nine stages.
Explore to reveal crystals and the arch on the map. Each boss arena has two crystals.
Tap **C**, **Space**, left click or the right face button once per shot.
The ring marks the nearest visible foe in range, even while you run away.
Use **Z**, right click or the bottom button to dodge or go back in menus.
**Esc**, **Enter** or Start pauses and resumes. On touch screens, **A** shoots
and **B** dodges.

Open the [bow chest](../quiver-deep/#choose-a-bow) on stages 1, 3, 5, 6 and 8.
Release movement and fire. Use **← →** to choose, then tap **C** or **Space**
to review. Tap again to confirm or press **Z** to go back. The checked card
keeps your bow. After defeat, release and tap **C** or **Space** to retry with your gear.
After victory, wait for the replay prompt before starting over.

In [Cairn Key](../cairn-key/), choose Warrior, Archer or Mage with **← →**.
Tap **Space**, **C**, left click or the right face button to confirm. Release,
then hold to attack the nearest foe while moving. The Mage’s glowing bolt
bursts on contact. Look for red arrows pointing to foes and gold arrows
pointing to the next bridge. Use **Z**, right click or the bottom button to dodge
or go back. On touch screens use **A** to attack and **B** to dodge.
**Enter** pauses. **Enter → ↑ → Space** exits. Retry the current court
after defeat. Each launch starts fresh and leaves older saves alone.

Quiver Deep stores checkpoints in IndexedDB. Use one tab for Quiver Deep.
To finish saving use **Esc → ↑ → C** and wait for the gallery before closing the tab.
Reopen to resume at the stage entrance.
If browser storage is unavailable, you can still play for this session.

In Sprout Spout, press **Space**, **Z** or left-click to fit the first bend. Water flows automatically when the pipes reach the pot. **X** or right-click turns a pipe. **Y** tests a route or skips a pour. After a bloom, press **Space** again or **Z** to advance, or **B** to return to editing. Press **Y** to replay a connected route.

In Tiny Dungeon, walk through each fifth exit to save and advance automatically. After the last beacon, dawn persists until you choose **Play Again → Start Again**. Stars and secrets carry over.

Slide one thumb around the touch
D-pad for diagonals and return to the center to stop. A key press or tap
enables sound when the browser requires it.

Cairn Key is session-only. The ten games using local storage
keep their own checksummed, rotating checkpoints. The browser
loads them before the first game tick and saves them to local storage
when the game commits a file. If storage fills up, make space and retry
before leaving. The game can load a valid backup even when a damaged
record blocks writes. Reload a stale tab to use the newer save. Changing
tabs pauses play. Clearing site data removes the saves. There is no cloud sync.

## What ships

The four SDL games use Emscripten 7.0.5 and its hash-checked SDL3 port.
Six games share a single-threaded love.js build of LÖVE 11.5 with
SDL2, Lua 5.1 and Web Audio. Tiny Dungeon uses the LÖVE pixel and sample
APIs on the web. The handheld runtime keeps LuaJIT and its original labels.
The games generate their sound effects directly. No music is added.

`godot.py` pins Godot 4.7.2, its matching single-threaded web template
and engine notices by SHA-256. It exports separate packs from disposable copies
of Quiver Deep and Cairn Key with the same arcade input adapter. Only these
two games load the shared engine. It needs WebGL 2 and uses the browser's DecompressionStream to load a 9.6 MiB gzip asset
within the [Workers file limit](https://developers.cloudflare.com/workers/platform/limits/#static-assets).

`toolchain.py` pins the SDK and source archives with SHA-256. The public
`notices.txt` combines `credits.txt`, the [Games license](../LICENSE) and
licenses from those sources. The additional font notice comes from LÖVE's
embedded Vera font. The PhysicsFS
notice is from 3.2.0 and the love.js notice is from the
[upstream port](https://github.com/Davidobot/love.js/tree/c4f04e185033a7c9fbefa9be3bec88c41a90421b).

Review the explicit file lists in `arcade.py` and `godot.py` when adding content.
All published files are downloadable, including the Lua scripts in each
`.love` archive and GDScript in each `.pck`. The build drops screenshot metadata and
excludes private source trees, toolchains, tests, launchers and debug maps.

## Delivery

Pushes to `pixel/web-arcade` run the build and Chromium checks only.
On `main`, the same checks gate a separately queued publish job. Only pushes
by the designated owner to the original repository can upload and publish a
build. Only that owner can publish on a rerun. The publish job uses the exact
artifact ID from the successful build, without a checkout.
Only `dist/` is served. Its sibling `publish/` supplies the locked Wrangler
CLI and static config. If the artifact has expired, rerun the full build.

The final step receives the token and checks the current `main` SHA before
publishing. Superseded runs skip deployment. To roll back, revert on
`main` through the normal review process.

GitHub Actions needs the repository variable `CLOUDFLARE_ACCOUNT_ID` and
the secret `CLOUDFLARE_API_TOKEN`. Follow Cloudflare's
[Workers permissions](https://developers.cloudflare.com/workers/authorization/workers/)
for first creation and subsequent updates, with Workers Routes Write limited
to the target zone. The `pixel-arcade` Worker uses
[a custom domain](https://developers.cloudflare.com/workers/configuration/routing/custom-domains/)
at `games.klacan.sk`. Cloudflare provisions DNS and TLS. Both workers.dev and
version URLs are disabled.
