<a id="pixel-arcade"></a>

# Dungeon Arcade

From the repository root, run `python3 web/arcade.py preview` and open
[the local arcade](http://127.0.0.1:8432/). Use `--port 0` for a free port.
The server binds to loopback and serves only the public build. Use the same
host and port to keep playing with the same browser saves.

The build supports Apple silicon macOS and x86-64 Linux. It needs Python
3.11+, Node 24 with npm, CMake, Make, curl and tar with xz support. The
first run downloads the compiler and pinned sources under `web/build/`.
No installed LÖVE app, remote compiler or cross-origin isolation is needed.

- `python3 web/arcade.py build` creates and checks `web/dist/`.
- `python3 web/arcade.py test` rebuilds and tests Chromium, Firefox and WebKit
  in disposable profiles. Add `--browser chromium` for the CI gate. Playwright
  downloads the browser engines locally. Linux needs their system libraries.

## Play and saves

Use arrows and Enter in the gallery, or a standard controller's D-pad, left
stick and bottom button.

In games, use **WASD** or **← ↑ ↓ →** to move or aim. The highlighted
half of each mouse icon shows which button to press on the game screen.
**Space** jumps in Monster Garden and Sunken Summit. Use **Z** to shoot in
Monster Garden or place in Sprout Spout, and **Space** or **Enter** to
toss in Boom Caves. In Tiny Dungeon, press either **Shift** key or **X**
to dash or go back.

In Bellforge, hold **C**, **Space**, **Enter** or left-click to slash. **Z** or right-click rolls, **R** sends a chime, **Esc** pauses and **M** toggles sound. Confirming **Reset save** clears both Bellforge checkpoints and its settings in this browser.

In Crate Quay, **Z** or **Undo** takes back a step. **R** restarts, **Esc** pauses and **Enter** picks or advances. The confirmed **Reset save** clears only Crate Quay in this browser.

In Sprout Spout, press **Z** or left-click to fit the first bend. Water flows automatically when the pipes reach the pot. **X** or right-click turns a pipe. **Y** tests a route or skips a pour. After a bloom, **B** returns to editing and **Z** advances. Press **Y** to replay a connected route.

In Tiny Dungeon, walk through each fifth exit to save and advance automatically. After the last beacon, dawn persists until you choose **Play Again → Start Again**. Stars and secrets carry over.

Slide one thumb around the touch
D-pad for diagonals and return to the center to stop. A key press or tap
enables sound when the browser requires it.

Each game keeps its own checksummed, rotating checkpoints. The browser
loads them before the first game tick and saves them to local storage
when the game commits a file. If storage fills up, make space and retry
before leaving. The game can load a valid backup even when a damaged
record blocks writes. Reload a stale tab to use the newer save. Changing
tabs pauses play. Clearing site data removes the saves. There is no cloud sync.

## What ships

The three SDL games use Emscripten 7.0.5 and its hash-checked SDL3 port.
The other six share a single-threaded love.js build of LÖVE 11.5 with
SDL2, Lua 5.1 and Web Audio. Tiny Dungeon uses the LÖVE pixel and sample
APIs on the web. The handheld runtime keeps LuaJIT and its original labels.
The games generate their sound effects directly. No music is added.

`toolchain.py` pins the SDK and source archives with SHA-256. The public
`notices.txt` combines `credits.txt` with licenses from those sources. The
additional font notice comes from LÖVE's embedded Vera font. The PhysicsFS
notice is from 3.2.0 and the love.js notice is from the
[upstream port](https://github.com/Davidobot/love.js/tree/c4f04e185033a7c9fbefa9be3bec88c41a90421b).

Review the explicit file lists in `arcade.py` when adding content. All
published files are downloadable, including the playable Lua scripts
inside each `.love` archive. The build drops screenshot metadata and
excludes private source trees, toolchains, tests, launchers and debug maps.

## Delivery

Pushes to `pixel/web-arcade` run the build and Chromium checks only.
On `main`, the same checks gate a separately queued publish job. It uses
the exact artifact ID from the successful build, without a checkout.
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
at `games.amanda.sk`. Cloudflare provisions DNS and TLS. Both workers.dev and
version URLs are disabled.
