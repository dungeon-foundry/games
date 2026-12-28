# Pocket Digger

Dig through 20 small caves as a mole and bring 51 little rabbits home before your digs run out. [How to play and back up your progress](PLAY.md)

![A mole can open a forked carrot to reach two rabbits.](screenshots/gameplay.png)

| Back home | Picnic |
|---|---|
| ![Mama Rabbit hugs her baby in the burrow.](screenshots/reunion.png) | ![The family shares carrots with the mole.](screenshots/picnic.png) |

## Standalone build

Run these commands from this directory on Apple silicon with Clang, SDL 3.4+ and pkg-config.

```sh
sh build.sh
build/pocket
sh package.sh
sh tests/unpack.sh
```

The versioned Mac app and ZIP land in `dist/`. Packaging includes the [MIT License](LICENSE), SDL and its separate notice, and uses a local ad hoc signature. For other targets see the [arcade](../web/README.md) and [ARM64 port](../handheld/native/NATIVE.md). Keep the launcher and game folder names unchanged across upgrades.

## Checks

```sh
sh tests/check.sh
sh tests/routes.sh
sh tests/run.sh
sh tests/realtime.sh
```

The first two use temporary save folders and SDL dummy drivers. They cover input, failures, recovery, dig costs, losses and retries, and independently computed distances at the moment of connection. [budgets.py](tests/budgets.py) proves the fewest digs for each cave with and without its flower. It fails if a flower route no longer fits the limit. The second check then loses, retries and wins every cave both ways with those routes. The third plays through every cave with SDL keys, writes screenshots and records the input stream in `evidence/`. The last replays that stream at 60 Hz with the packaged executable. Its timings measure the host with dummy drivers. Physical controller, audio, display and performance still need a handheld test. Run `sh tests/source-copy.sh` for a clean build and extraction check in a path containing spaces.

## How it works

The cave layouts in [sites.h](src/sites.h) fit the whole 640×480 view. Movement opens soil or a connected carrot. A breadth-first search from the mother gives each newly connected rabbit a shortest route through open tiles. Each rabbit keeps that route even if the mole digs another shortcut. The game never looks through soil for the player.

Each cave’s dig limit sits below its layout. The first caves leave a few digs to spare after the flower. From cave 14 the limit is exactly the fewest digs for a rescue with the flower. Digs left come from the saved tunnels, so the save format did not change in 2.1.

The saves contain the current cave, dug cells, occupied beds, flowers and preferences. Keep cave order and cell positions stable for this save version. The browser uses `pixel-arcade/2/pocket-digger`. Version 1 of the arcade save key stays available to earlier builds.
