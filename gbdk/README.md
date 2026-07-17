# Fish Pipe — GBDK port

This directory contains the native Game Boy version of Fish Pipe. It is a
parallel rewrite in C using GBDK-2020; the original GB Studio project remains
available at the repository root as a reference.

## Current gameplay

- The original three-column, six-row board is restored.
- The original purple, orange, green, and blue palettes are restored on Game
  Boy Color hardware, with a four-shade fallback on the original Game Boy.
- A random pipe falls continuously. Left and right select its column.
- B rotates the falling pipe.
- A pipe rests briefly before locking, so it can still be moved or rotated at
  the bottom of its fall.
- Select retracts the most recently placed pipe until another pipe lands or a
  bubble is fired.
- Up and down move the fish between all six rows.
- A fires a bubble through the pipe route at the fish's row. An empty-row
  shot crosses the full screen, a broken route pops at its open joint, and a
  route that reaches the far side visibly exits the board.
- Each bubble starts small, grows once after fifteen frames, and travels at a
  consistent two pixels per frame.
- The falling pipe keeps descending during a shot and can still be moved or
  rotated while the bubble travels.
- Every valid connected pipe is traced once, cleared, and scored.
- Clearing a chain of five or more stores one bomb. The next A-shot aimed at
  a row containing pipes uses the bomb to destroy the first pipe it reaches;
  empty-row shots do not waste it.
- Cleared columns compact before play resumes.
- Filling a column to the overflow line ends the game.

Settled pipes are rendered into background tiles. Only the fish, active pipe,
and bubble consume hardware sprites, avoiding the Game Boy's per-scanline
sprite limit as the board fills.

## Build

Install GBDK-2020 4.5.0 or newer, then run:

```sh
GBDK_HOME=/absolute/path/to/gbdk make
```

The ROM is written to `build/fish-pipe.gb`.

The cartridge header is CGB-compatible rather than CGB-exclusive: the same
ROM runs in full color on a Game Boy Color and in monochrome on DMG hardware.

Run the platform-independent board tests with:

```sh
make test
```

The checked-in files under `generated/` are produced from the existing PNGs
under `../assets`. `make` regenerates them with GBDK's `png2asset` whenever a
source image changes.

## Code layout

- `src/board.c`: board state, rotation, bounded route tracing, clearing, and
  compaction. It has no Game Boy dependencies and is host-testable.
- `src/main.c`: hardware setup, rendering, controls, falling-piece timing,
  bubble animation, scoring, and screen states.
- `tests/test_board.c`: regression tests for the core rules.
- `generated/`: tilemaps, tiles, and metasprites converted from the original
  Fish Pipe artwork.
