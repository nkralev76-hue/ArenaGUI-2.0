# ArenaGUI 2.0

A modern, dark, arena-style chess GUI written from scratch in C++20 with Qt 6 —
plus a complete built-in UCI engine (`ArenaEngine 2.0`).

Modelled on the classic *Arena* GUI concept: engine management, engine
tournaments, human vs. engine play, and full analysis support.

![ArenaGUI](docs/screenshot.png)

## Features

**Play**
- Human vs. human, human vs. engine, engine vs. engine
- Click-click and drag-and-drop moving, legal-move dots, last-move highlight,
  check highlight, promotion picker
- Chess clocks with configurable base time and increment, flag detection
- Resign, draw, undo, board flip, arbitrary start positions (FEN)
- Material odds, as in Arena: either side can start without a pawn, knight,
  bishop, rook or queen (castling rights are adjusted when a rook is removed)
- Move list with click-to-navigate, animated moves, optional sound

**Engines**
- UCI engine manager: add/remove engines, per-engine hash, threads, skill level,
  command-line arguments, working directory, own-book switch, live UCI handshake
  test, engine log
- Full UCI option editor: reads the engine's advertised option list and offers a
  typed editor per option (spin box with min/max, true/false for check options,
  list for combo options, free text for string options); values are stored per
  engine and sent at handshake (unsupported options are never sent)
- Per-side engine selection, analysis engine with 1–6 MultiPV lines and PV arrows
- Global Syzygy tablebases path (*Engine → Syzygy tablebases path…*), applied
  automatically to engines that support `SyzygyPath`
- Robust process handling: handshake timeout, crash detection, stall watchdog,
  graceful shutdown
- Built-in `ArenaEngine 2.0` registered automatically (UCI, hash tables, MultiPV,
  skill levels, own book)

**Tournaments**
- Round-robin or gauntlet, multiple cycles, colour swapping, opening variety
- Time control, resign/draw adjudication thresholds, move limit
- Live standings table, Elo performance numbers, standings export, PGN archive
- Automatic recovery from illegal moves, crashes and stalls

**Analysis & data**
- Evaluation bar, MultiPV table (depth/nodes/nps), first-move and PV arrows
- Hint button (engine backed)
- PGN load/save/export (including tags, FEN setups, results), FEN copy/paste
- Engine I/O log

**Look & feel**
- Six board themes, three UI styles, piece-size control, animated moves
- Coordinate, legal-move and blindfold toggles, persistent geometry, docks and settings

## Keyboard shortcuts

| Action | Shortcut |
| --- | --- |
| New game | `Ctrl+N` |
| Undo | `Ctrl+Z` |
| Flip board | `Ctrl+F` |
| Analysis mode | `F4` |
| Hint | `H` |
| Copy / paste FEN | `Ctrl+Shift+C` / `Ctrl+Shift+V` |
| Load / save PGN | `Ctrl+Shift+O` / `Ctrl+S` |
| Tournament | `Ctrl+T` |
| Escape | clear selection and arrows |

Right-drag on the board draws analysis arrows; right-click clears them.

## Building (Windows, MSYS2 / mingw-w64)

```bash
pacman -S --needed mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake \
    mingw-w64-x86_64-ninja mingw-w64-x86_64-qt6-base \
    mingw-w64-x86_64-qt6-svg mingw-w64-x86_64-qt6-multimedia

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

`ArenaGUI.exe` is written to `build/`, the engine is deployed next to it and
`windeployqt` copies the required Qt runtime. Start `build/ArenaGUI.exe`.

Embedded self-checks:

```bash
./build/arena_perft.exe          # move-generator perft suite
./build/ArenaGUI.exe --selftest  # GUI smoke test (clicks, promotion, PGN, analysis)
./build/ArenaGUI.exe --tourtest  # headless engine-vs-engine tournament run
```

## Project layout

```
core/    board representation (0x88), legal move generation, FEN/SAN, Zobrist
engine/  ArenaEngine: UCI front-end, PVS search, TT, tapered evaluation, book
gui/     Qt 6 application: window, board widget, engine/tournament controllers
tests/   perft suite
```

## The built-in engine

`ArenaEngine 2.0` is a full UCI engine: iterative deepening PVS,
transposition table, null-move pruning, late-move reductions, killer/history
ordering, quiescence search, tapered evaluation with piece-square tables,
material, mobility, pawn-structure, passed-pawn, rook-file and king-shelter
terms, opening book, MultiPV analysis, skill levels and clock-aware time
management. It passes the standard perft suite exactly.

## Notes

- Engines are stored in `%APPDATA%/ArenaGUI/engines.json`; the bundled engine is
  re-registered automatically if it is removed.
- Any UCI engine (Stockfish, Lc0, …) can be added through *Engine → Engine
  manager*.
- Tournament PGN files and standings are plain text, so results can be fed into
  rating tools.
