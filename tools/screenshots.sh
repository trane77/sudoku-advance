#!/bin/sh
# Run sudoku.gba headless in mGBA, replay tools/screenshot/plan.txt, write PNGs to docs/screenshots/.
set -e
cd "$(dirname "$0")/.."
[ -f sudoku.gba ] || { echo "sudoku.gba not found: build it first" >&2; exit 1; }
docker build -q -t gba-sudoku-shots tools/screenshot >/dev/null
mkdir -p docs/screenshots
docker run --rm -u "$(id -u):$(id -g)" -e HOME=/tmp -v "$PWD:/w" -w /w gba-sudoku-shots \
    shot sudoku.gba tools/screenshot/plan.txt docs/screenshots >/dev/null  # libmgba logs to stdout
ls docs/screenshots
