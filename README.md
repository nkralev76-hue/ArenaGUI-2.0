# ArenaGUI 3.0.4

ArenaGUI is a chess GUI for Windows, built with C++20 and Qt 6. It combines a
classical Arena-style layout with a built-in UCI engine and tools for engine
testing.

## Download

Prebuilt Windows x64 packages are available on the
[Releases](https://github.com/nkralev76-hue/ArenaGUI-2.0/releases) page.
Download `ArenaGUI-3.0.4-win64.zip`, unpack it anywhere, and run `ArenaGUI.exe`.

## Features

- **Bulgarian interface** — the complete UI is translated, with English and
  automatic system-language selection under *View → Language*.
- Play and analyse chess games with UCI engines, including Chess960 (Fischer
  Random) castling in the engine protocol, notation and board play.
- **Full game analysis** — evaluate every move of a played or loaded game,
  with per-move verdicts, accuracy, average centipawn loss, mistake and
  blunder counts, plus annotated-PGN export or apply (Ctrl+Shift+A).
- **Crash recovery** — the unfinished game is saved automatically; after a
  crash or sudden shutdown, ArenaGUI offers to restore the moves, clocks,
  annotations and engine sides.
- **Tournaments** — round robin or gauntlet, multiple cycles, colour swaps,
  adjudication, opening books and resumable named tournaments.
- **Parallel games** — run up to 32 tournament games at once; the featured game
  drives the board, clocks, captured-pieces panel and live PGN.
- **Live PGN** — `<name>-live.pgn` is rewritten after every move for broadcast
  tools, with a viewer and a Save/Copy dialog.
- **Extended statistics** — performance Elo relative to the field with a 95%
  confidence interval, LOS against the leader, head-to-head matrix and ECO
  opening statistics.
- **Update checker** — checks GitHub once a day and offers the latest Windows
  package.
- EPD test suite runner (`bm`/`am` checks, including UCI move format).
- Opening books: PGN repertoire and Polyglot `.bin` books.
- Engine manager with UCI options, version-aware engine names, and per-engine
  hash, threads, skill and ponder settings.

## Build

The project uses CMake and Qt 6.

Example (MSYS2/MinGW64 environment, Ninja):

```bash
export PATH=/mingw64/bin:$PATH
mkdir -p build && cd build
cmake .. -G Ninja
ninja -j4
```

Adjust paths and generator according to your local Qt6/MSYS2 or other toolchain
setup. The compiled Bulgarian catalog is checked in, so Qt Linguist is not
needed for a normal build. After changing UI strings, regenerate it with:

```bash
cmake --build build --target update_translations
```

## License

This project is licensed under the **GNU GPL v3.0**. See [LICENSE](LICENSE).
