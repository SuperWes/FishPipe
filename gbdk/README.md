# Fish Pipe — GBDK port

This directory contains the native Game Boy version of Fish Pipe. It is a
parallel rewrite in C using GBDK-2020; the original GB Studio project remains
available at the repository root as a reference.

## Current gameplay

The title screen has a three-item menu. Up and Down move the animated fish
cursor, and A or Start selects Arcade, Rescue, or Scores:

- **Arcade** is the existing endless score mode. Its top-five
  leaderboard is saved to cartridge SRAM; Rescue bonuses never enter it.
- **Rescue** opens a cursor menu with New Game, Continue, and Overtime. It uses
  the same Up/Down and A/Start controls as the title; unavailable choices are
  labeled `LOCKED` and skipped by the cursor. Complete five exact marked
  inlet-to-outlet repairs in each of five areas:
  Coral Nursery, Kelp Forest, Old Reef, Deep Trench, and Heart Pump. Each
  restored area saves the next checkpoint, awards 1,000 points, and advances
  the story; the fifth restores the reef and permanently unlocks Overtime.
  Continue restarts the latest unlocked area on a clean board rather than
  restoring a run in progress. Overtime unlocks after the campaign has been
  completed.
- New Game and Continue arrive at a graphical Reef Route map before the area
  briefing. Coral, kelp, a trench, old ruins, and the heart pump form five
  illustrated landmarks along one conduit. The animated fish marks the current
  location, repaired areas regain their phase color and sparkle, and locked
  areas are desaturated and padlocked. Each area transition returns to the
  map, and the completed route leads into the ending. The landmark silhouettes
  and status icons keep it readable on monochrome hardware.
- A fresh Rescue save begins with a four-part, playable Training Dive. It uses
  deterministic boards to teach moving and rotating a pipe, firing through a
  left-to-right route, matching both contract markers, recognizing a failed
  flush, and clearing adjacent junk. B skips training; after it has been
  completed or skipped, its checksummed save flag prevents it from interrupting
  later New Games. Existing saves with unlocked areas remain compatible.
- Each Rescue area has its own Game Boy Color palette, junk frequency, and
  starting pressure. The original monochrome rendering is retained on DMG
  hardware. Exact repairs build a streak worth 100, 200, 300, and so on,
  capped at 1,000 points per repair. A failed flush breaks the repair streak;
  ordinary connections and harmless misses do not. Dive Ended shows the
  current area, repairs, longest route, and best streak without modifying the
  Arcade leaderboard.
- **Scores** opens the saved Arcade top-five leaderboard.

- The board is four columns by six rows: wider than the original layout, but
  still compact enough to read at a glance on the Game Boy screen.
- The original purple, orange, green, and blue palettes are restored on Game
  Boy Color hardware, with a four-shade fallback on the original Game Boy.
- The seaweed at both title-screen corners sways slowly with its original
  two-frame animation over a clean background.
- A random pipe or junk piece falls continuously. Left and right select its
  column.
- Fall speed increases across six levels as pieces land, so the pressure keeps
  rising even when flush penalties reduce the score. The current level is
  shown in the HUD.
- The HUD previews the next pipe, so placements can be planned instead of
  being purely reactive.
- B rotates a falling pipe. Junk cannot rotate.
- A pipe rests briefly before locking, so it can still be moved or rotated at
  the bottom of its fall.
- Select toggles the NEXT preview during a run without changing the board.
- B consistently returns to the preceding menu or map from Rescue, briefings,
  results, Scores, and the Reef Route. It does nothing on the title screen,
  where A or Start confirms the cursor.
- Start pauses and resumes every active gameplay state, including bubble and
  route-clear animations. The pause HUD doubles as a compact control reminder.
  The saved top score is displayed on the title.
- Each round marks a random inlet in one of the lower five rows with a short
  pipe at the left edge and a different outlet in the lower five rows with a
  two-pipe run that continues off the right edge. The top row stays clear of
  contract markers.
- Up and down move the fish between all six rows. Any continuous route that
  enters from the left and exits through the right is a valid connection.
- A fires a bubble across the fish's current row. A shot that touches nothing
  is a harmless miss. A bubble that strikes the outside of a piece or exits a
  route through the top, bottom, or left triggers a failed flush.
- Each bubble starts small, grows once after fifteen frames, and travels at a
  consistent two pixels per frame. While it crosses a settled pipe, background
  priority makes the bubble appear to travel inside the pipe instead of over
  its face.
- The falling pipe keeps descending during a shot and can still be moved or
  rotated while the bubble travels.
- A failed flush clears every traversed pipe plus the blocking piece it
  struck, then compacts the affected columns. Consecutive flushes cost 50,
  150, 300, then 500 points each. The live score can fall as low as -1000;
  `FLUSH n` remains visible in the HUD. A miss neither advances nor resets
  this streak.
- Temporary HUD messages distinguish `ROUTE`, `RESTORED`, and `BAD PIPE`
  outcomes before showing their score or penalty, making the board reaction
  explicit without slowing play.
- Every valid left-to-right connection flashes, scores, clears its pipe path
  plus any orthogonally adjacent junk, and resets the flush streak. Completing
  both marked endpoints instead clears the entire settled board and rolls new
  endpoint markers.
- Connections score `length * length * 20`. Matching either marked endpoint
  adds 150 points plus 10 per connected pipe; matching both doubles that
  endpoint bonus. The quadratic base favors longer planned routes, while the
  markers remain valuable targets rather than hard requirements.
- Junk is a seventh, non-connecting piece in the queue. It occupies stack
  space, blocks bubbles, and is removed with everything else when a connection
  clears the board. It averages 15 percent of drops and never appears twice
  in succession.
- Filling a column to the overflow line ends the game.
- Arcade's game-over screen ranks the five best scores, using completed
  contracts as a tiebreaker. The table is stored in battery-backed cartridge
  SRAM and persists across power cycles in hardware and compatible emulators.

Settled pipes and junk are rendered into background tiles. Only the fish,
active piece, and bubble consume hardware sprites, avoiding the Game Boy's
per-scanline sprite limit as the board fills.

## Build

Install GBDK-2020 4.5.0 or newer, then run:

```sh
GBDK_HOME=/absolute/path/to/gbdk make
```

The ROM is written to `build/fish-pipe.gb`.

The cartridge header is CGB-compatible rather than CGB-exclusive: the same
ROM runs in full color on a Game Boy Color and in monochrome on DMG hardware.
For emulator testing of the true monochrome hardware path, build a temporary
DMG-only-header ROM with:

```sh
GBDK_HOME=/absolute/path/to/gbdk make rom-dmg-test
```

Run the platform-independent board and gameplay-rule tests with:

```sh
make test
```

The checked-in files under `generated/` are produced from the existing PNGs
under `../assets`. `make` regenerates them with GBDK's `png2asset` whenever a
source image changes.

## Code layout

- `src/board.c`: board state, rotation, bounded route tracing, clearing, and
  compaction. It has no Game Boy dependencies and is host-testable.
- `src/rules.c`: chain scoring, Rescue bonuses, flush penalties, and drop-based
  difficulty.
- `src/scores.c`: top-five ranking plus versioned, checksummed save-data
  encoding and validation.
- `src/campaign.c`: independent, versioned Rescue checkpoint and training save
  data, banked to preserve fixed-ROM space.
- `src/story_content.c`: banked Rescue and tutorial text, guided-board setup,
  Reef Route rendering, HUD presentation, and the five GBC color schemes.
- `src/main.c`: hardware setup, rendering, controls, falling-piece timing,
  bubble animation, scoring, and screen states.
- `tests/`: regression tests for board behavior, gameplay rules, score saves,
  and campaign saves.
- `generated/`: tilemaps, tiles, and metasprites converted from the original
  Fish Pipe artwork and the graphical Reef Route map.
