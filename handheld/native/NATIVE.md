# RG40XX H native games on KNULLI

[Sync](../../SYNC.md) builds the selected games automatically. To build all four native ports locally without connecting, run this from the repository root on the Mac. Append `pocketdigger`, `monstergarden`, `boomcaves` or `siltwake` to build just one.

```sh
bash handheld/native/build.sh
```

Requires Apple Clang and Clang++ (tested with 21), `ld.lld` on PATH (tested with Homebrew LLD 23), and macOS Bash, curl, shasum and tar. The first run downloads about 11 MiB from [Debian's Bookworm snapshot](https://snapshot.debian.org/archive/debian/20260712T000000Z/). Each build checks the [pinned SHA-256 values](arm64.sha256) before extracting ARM64 headers and link libraries under ignored `build/knulli-native/`. No package scripts, containers or system installs are needed.

The output is in `build/knulli/ports/`. Each folder contains `SDL3-LICENSE.txt` and the executable below. Launchers are written last. See [transfer instructions](../../SYNC.md) and [controls and backups](../../ANBERNIC.md).

| Launcher | Executable | Save location inside the game folder |
|---|---|---|
| Pocket Digger.sh | `pocketdigger/pocketdigger.aarch64` | `conf/` via `POCKET_SAVE_DIR` |
| Monster Garden.sh | `monstergarden/monstergarden.aarch64` | `conf/Library/Application Support/Monster Garden/` via a private `HOME` |
| Boom Caves.sh | `boomcaves/boomcaves.aarch64` | `conf/` via `BOOM_CAVES_SAVE` |
| Siltwake.sh | `siltwake/siltwake.aarch64` | `conf/siltwake-v4-0.sav` and `conf/siltwake-v4-1.sav` via `XDG_DATA_HOME` (v3 import only) |

## Compatibility

The [H700 board](https://github.com/knulli-cfw/knulli-linux/blob/knulli-main/configs/knulli-h700.board) uses Mali fbdev. Its [kernel](https://github.com/knulli-cfw/knulli-linux/blob/knulli-main/board/allwinner/h700/linux-sunxi64-legacy.config) enables evdev and disables DRM, so KMSDRM cannot drive this display. A [build-only adapter](SDL3/SDL.h) maps the games' SDL3 calls to KNULLI's patched SDL2 with GLES, evdev and ALSA. The Mac builds keep SDL3.

[KNULLI's shell launcher](https://github.com/knulli-cfw/knulli-linux/blob/knulli-main/package/system/knulli-configgen/configgen/configgen/generators/sh/shGenerator.py) supplies SDL controller mappings. If the built-in GUID is absent, the launchers add [PortMaster's ANBERNIC-keys mapping](https://github.com/PortsMaster/PortMaster-GUI/blob/main/PortMaster/knulli/gamecontrollerdb.txt) for this process only. The D-pad uses hat 0. No PortMaster setup helper runs.

The AArch64 binaries use `/lib/ld-linux-aarch64.so.1` and system SDL2. Monster Garden needs glibc 2.35+ for `hypotf`. The others need 2.34+. Boom Caves also needs libgcc_s and libstdc++ with GLIBCXX_3.4.29. For the original three games, all required imports resolved against the [Scarab 20260511 RG40XX H image](https://github.com/knulli-cfw/knulli-linux/releases/tag/20260511).

Mac tests used SDL2 2.32.8, a virtual controller and dummy audio/video. SDL2 has millisecond timers and cannot report presentation failures through `SDL_RenderPresent`. Other firmware builds, actual display, sound, physical controls and return to Ports remain unverified.
