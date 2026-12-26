# Tiny Dungeon on LÖVE 11.5

The target is 60 updates per second and smooth 640×480 play on the RG40XX H. All numbers here are laptop measurements. The device, firmware, GLES driver, physical controls and speaker output remain untested.

## Results

Times are **p50 / p95 in milliseconds**, including the final icons and prompts. Each cell covers 720 measured frames. The original idle draw spent 6.69 ms median converting 76,800 pixels to RGBA and 1.66 ms drawing the scene in a separate instrumented pass. The revised path draws a cached room and a sprite batch. A paused frame can reuse both.

| Scene and first replay tick | Draw before | Draw after | Update after | Total before | Total after |
|---|---:|---:|---:|---:|---:|
| Opening, idle · 61 | 8.457 / 8.830 | 0.103 / 0.136 | 0.0033 / 0.0067 | 8.705 / 11.814 | 0.287 / 3.622 |
| Pause, untouched · 61 | 9.566 / 9.879 | 0.014 / 0.028 | 0.0009 / 0.0022 | 9.845 / 13.001 | 0.175 / 0.637 |
| Fern Hollow 1/1 · 254 | 7.697 / 8.018 | 0.080 / 0.121 | 0.0068 / 0.0182 | 8.209 / 9.135 | 0.274 / 3.581 |
| Star Harbor 12/3, moving · 49442 | 8.080 / 8.637 | 0.103 / 0.150 | 0.0087 / 0.0206 | 8.410 / 9.354 | 0.298 / 3.658 |
| Star Harbor 12/4, 7 foes · 50600 | 7.931 / 8.380 | 0.099 / 0.142 | 0.0083 / 0.0211 | 8.249 / 8.935 | 0.290 / 3.659 |
| Salt Bazaar 6/5, 47 warnings · 24243 | 8.435 / 8.969 | 0.123 / 0.173 | 0.0080 / 0.0230 | 8.690 / 12.060 | 0.325 / 3.769 |
| Moon Market 18/2, 39 warnings · 78714 | 7.973 / 8.595 | 0.096 / 0.141 | 0.0080 / 0.0220 | 8.338 / 9.417 | 0.292 / 3.604 |
| Last Eclipse 24/1 · 113569 | 8.146 / 8.916 | 0.110 / 0.154 | 0.0072 / 0.0211 | 8.438 / 10.237 | 0.294 / 3.592 |
| Eclipse Moth 24/5 · 118328 | 8.226 / 8.969 | 0.120 / 0.177 | 0.0064 / 0.0183 | 8.508 / 11.097 | 0.309 / 3.546 |

- The boss update was 0.0106 / 0.0272 ms before. With default vsync, its total changed from 16.600 / 16.897 to 8.281 / 9.551 ms. Desktop presentation still fluctuated. In the unsynced passes 13 of 6,480 revised totals exceeded 16.67 ms, against 5 before. The revised maximum was 21.56 ms, with a maximum draw time of 2.62 ms. These measurements cannot establish handheld frame pacing.
- In separate 360-frame count runs per scene, `love.graphics.getStats()` reported one image and one draw before. Afterward it reported one image, one Canvas and two steady draws with zero shader or canvas switches. A room change used three draws and two canvas switches. Texture replacement fell from 995,328,000 bytes across 3,240 frames to 467,060 bytes on 111 frames. These are subimage uploads, excluding startup texture creation and vertex traffic.
- Disabling only the shared icon calls in a test pass changed median draw time by at most 0.007 ms across the nine scenes. In the boss window the icons added six sprites at the median. Draw was 0.121 / 0.159 ms without those icons and 0.123 / 0.173 with them.
- There is a memory cost. LÖVE texture memory grew from 307,200 to 4,501,504 bytes. Across 18 processes per build the median peak resident size grew from 100.1 to 109.2 MiB and the median peak macOS footprint from 246.4 to 278.8 MiB (`/usr/bin/time -l`). Post-collection Lua memory fell from 1,168 to 638 KiB. Median cold draw fell from 18.31 to 6.44 ms.
- The 245×245 ring's first draw took 0.817 ms with prewarming disabled and 0.179 ms with it enabled. The warm median was 0.109 ms. The 195×195 ring took 0.454, 0.173 and 0.100 ms respectively. These are median results across three fresh launches per variant, with 60 warm frames per phase. The test-only variant skipped the two ring warm-ups.

## Campaign and visual checks

- One continuous LÖVE run rendered all 118,758 ticks of the 24 routes. It encountered all 36 warning variants naturally, including three phases each of the radius 97 and 122 rings. The atlas held 232 quads covering 446,548 of 1,048,576 pixels. Its rows reserved 856 of 1,024 lines. The largest moving batch used 930 sprites. The slowest of 144 room changes took 1.34 ms to draw. The separate renderer fixture below reached 441,833 pixels before deliberately exhausting capacity.
- The original game rejected a key 0.96 pixels from the player's feet while three seals remained. The revised game takes the key immediately. A key-first replay collected 74 keys before the seals, including all four seal types. Of 13 keys picked up on their drop tick, four still needed seals. Both routes through the campaign cleared 120 rooms and 13 boss wards. Cold reloads and retries reset keys with the room.
- A 200 ms frame between two 1/120 s updates advanced six ticks in the original host. The revised host advanced 13 ticks and covered the same 19.76 pixels with a held stick as the smooth run. Catch-up is bounded at 250 ms for suspend gaps.
- Before the icon changes, 200 renderer-only captures matched the original. With the new UI, 470 captured 640×480 frames matched the CPU drawing path pixel for pixel using the same state and portable prompts. These included button swaps, healing, the four-heart threshold, and screens with text suppressed. The muted campaign made zero audio requests. Child usability remains untested.

## Run the renderer regression

From the Games repository root on Apple silicon, with the official LÖVE 11.5 macOS archive in `build/duck-tools/`, run the following in Bash. It builds the ten-file port in an isolated ignored directory and uses a private home directory. The test mounts that archive, exercises all 24 routes in one process, draws active bosses and all 36 warning variants, checks both printed button layouts and hides text with sound muted on the second pass. It also forces a full atlas. It uses render fixtures and never writes a campaign save.

```bash
set -eu
mkdir -p tiny-dungeon/build
work=$(mktemp -d "$PWD/tiny-dungeon/build/render.XXXXXX")
mkdir -p "$work/tiny-dungeon" "$work/home" "$work/tmp"
export TMPDIR="$work/tmp" COPYFILE_DISABLE=1
cp -R tiny-dungeon/game tiny-dungeon/packaging "$work/tiny-dungeon/"
(unset KNULLI_BUILD_PORTS; cd "$work"; bash tiny-dungeon/packaging/portmaster/build.sh)
zip=build/duck-tools/love-11.5-macos.zip
echo "6795bb3a1656af6a2fdfe741e150787b481886d3a280327a261a3fdded586913  $zip" | shasum -a 256 -c -
unzip -q "$zip" -d "$work/engine"
env -i HOME="$work/home" CFFIXED_USER_HOME="$work/home" TMPDIR="$work/tmp" \
  PATH=/usr/bin:/bin ALSOFT_DRIVERS=null SDL_AUDIODRIVER=dummy \
  SDL_JOYSTICK_HIDAPI=0 SDL_JOYSTICK_MFI=0 SDL_JOYSTICK_IOKIT=0 \
  "$work/engine/love.app/Contents/MacOS/love" "$PWD/tiny-dungeon/tests/render" \
  "$work/build/knulli/ports/tinydungeon/TinyDungeon-1.1.1-provisional.love"
```

Expect two `PASS 24 routes` lines and `PASS full atlas draws uncached sprites`. To test an existing package, use the same last command with its absolute path as the final argument.

## Laptop method

- The LÖVE 11.5 macOS archive matched the official GitHub release asset by SHA-256. LÖVE reported Apple M4 Pro, OpenGL 4.1 Metal 90.5 and arm64 LuaJIT 2.1.1700008891 with JIT off. A native LuaJIT or mock rendering loop misses this runtime cost. The launcher's installed PortMaster runtime may behave differently.
- The comparison used the original `9600e70` and revised PortMaster archives. A private LÖVE harness mounted each ZIP, ran its entry point and locked the window at 640×480 to avoid desktop resizing. It used null audio, seed 53 and normal gamepad callbacks. An input pilot earned the TD1 checkpoints from the prologue. No test hooks, saves or extra modules ship in the archive.
- Scan the original run for enemy count, simultaneous warnings and the sum of warning diameters in pixels. Replay identical recorded D-pad, stick, attack and dash inputs from the same room-entry saves. Include the busiest 360-tick windows by warning rows, the largest bursts, seven simultaneous enemies and the final boss. Check position, health, time, hazards, effects, foes, seals, movement, swing, ward and wave each tick.
- Each measured run used a fresh process, one cold draw, unmeasured input lead-in, 30 warm-up frames and 360 measured frames. Pool two runs per build per scene. Advance one fixed tick per frame. Use `love.timer.getTime()` around update, draw through `flushBatch()`, and present separately. Total adds these three intervals. Event pumping, input dispatch, clearing and stats collection are outside those intervals. Draw measures CPU submission time. GPU work may finish later.
- Vsync was off only in the throughput harness. The game keeps LÖVE's default. Separate passes used default vsync, counted actual `Image:replacePixels` calls and sprite counts, suppressed just the shared icons, or captured frames. No screenshot readback ran during timings.

## On-device check

1. Confirm the installed PortMaster runtime is LÖVE 11.5. Check the newest `Tiny Dungeon renderer` line in `tinydungeon/log.txt` for the API, version, vendor and GPU. A renderer such as llvmpipe indicates software rendering. The launcher sources `love_11.5/love.txt` and runs `LOVE_RUN`. It sets no software-rendering flag or vsync override. The installed runtime and driver still matter.
2. Press **Start**, tap **R1** and resume. Check idle, movement, a crowded fight and a boss with rings. Watch the counter, input timing, audio and first attack of each type. The counter starts off and toggles the same way. Nothing is sent outside the game.
3. Check both movement sources and Swap A/B. Collect a key before finishing the seals and check the lock, arrows and door. Save, exit and reload. The room restarts with its enemies, seals and key reset together. See the [field guide](FIELD.md) for the controls.
