# Sudoku Advance

A Sudoku game for the Game Boy Advance, written in C with [devkitARM](https://devkitpro.org) and [libtonc](https://github.com/devkitPro/libtonc).

| Title | Game type | In game | Options | Night palette |
|---|---|---|---|---|
| ![title](docs/screenshots/title.png) | ![mode](docs/screenshots/mode.png) | ![game](docs/screenshots/game.png) | ![options](docs/screenshots/options.png) | ![night](docs/screenshots/game_night.png) |

## Features

- **Start** → pick the game type:
  - level: Easy / Medium / Hard
  - errors: no limit, or game over after the max number of errors
  - background music: A-Type / B-Type / C-Type / Off (the tune previews while you choose)
- **Options**:
  - board color palette: Classic, DMG, Ocean, Night
  - max errors: 1–9 (default 3)
- 8 puzzles per level, each with a single solution. Every game shuffles the puzzle with transforms that keep that single solution: digit relabeling, row and column swaps inside a band, band swaps and transpose. This makes each game practically unique.
- A wrong number stays on the board in red and counts as an error.

## Controls

| Button | Action |
|---|---|
| D-Pad | Move cursor / navigate menus |
| L / R | Previous / next digit |
| A | Place digit / confirm |
| B | Erase cell / back |
| Start | Pause (Resume / Quit) |

## Toolchain setup

You need either Docker or a native devkitPro install.

**Option A: Docker (no install needed)**

```bash
docker pull devkitpro/devkitarm
```

**Option B: native devkitPro**

Install `dkp-pacman` by following the [devkitPro guide](https://devkitpro.org/wiki/Getting_Started), then:

```bash
sudo dkp-pacman -S gba-dev
```

Open a new shell (or `source /etc/profile.d/devkit-env.sh`) so that `DEVKITPRO` and `DEVKITARM` are set.

## Build

With Docker:

```bash
docker run --rm -u $(id -u):$(id -g) -v $PWD:/src -w /src devkitpro/devkitarm make
```

With native devkitPro:

```bash
make
```

The output is `sudoku.gba`. Run it in an emulator such as [mGBA](https://mgba.io), or on real hardware with a flash cart. To clean up, run `make clean`.

## Screenshots

`tools/screenshots.sh` runs the ROM headless on libmgba inside Docker. It replays the button presses in `tools/screenshot/plan.txt` and writes PNGs to `docs/screenshots/`. Build the ROM first, then run:

```bash
./tools/screenshots.sh
```

`plan.txt` holds one entry per line: `<frame> <KEY>` taps a button (A, B, SELECT, START, RIGHT, LEFT, UP, DOWN, R, L). `<frame> <name>` saves `<name>.png`.

## Tests and puzzle data

The grid logic in `source/sudoku.c` does not depend on the GBA, so you can test it on the host. The test checks that every puzzle has exactly one solution and that shuffled boards stay valid:

```bash
gcc -I source tools/test_sudoku.c source/sudoku.c -o /tmp/test_sudoku && /tmp/test_sudoku
```

To regenerate the puzzles (seeded, so the output is reproducible):

```bash
python3 tools/gen_puzzles.py > source/puzzles.h
```

## Project layout

```
source/main.c        menus, rendering (Mode 3 bitmap), input, game loop, PSG music
source/sudoku.c/.h   puzzle loading and shuffling (platform-independent)
source/puzzles.h     generated puzzles {puzzle, solution} per level
tools/               puzzle generator, host test, screenshot harness
```
