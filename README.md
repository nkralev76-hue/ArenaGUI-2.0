# ArenaGUI 2.0

Chess GUI application built with C++ and Qt 6.

## Features

- Play and analyze chess games with UCI engines
- Full Chess960 (Fischer Random) support, including 960 castling in the engine
  protocol, notation and board play
- EPD test suite runner (supports `bm`/`am` checks, including UCI move format)
- Opening books: PGN book and Polyglot `.bin` book (load/clear from Engine menu)
- Game/position tools and engine management

## Build

The project uses CMake and Qt 6.

Example (MSYS2/MinGW64 environment, Ninja):

```bash
export PATH=/mingw64/bin:$PATH
mkdir -p build && cd build
cmake .. -G Ninja
ninja -j4
```

Adjust paths and generator according to your local Qt6/MSYS2 or other toolchain setup.

## License

This project is licensed under the **GNU GPL v3.0**. See [LICENSE](LICENSE).
