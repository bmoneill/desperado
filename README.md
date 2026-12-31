<div align="center">
    <h1><b>desperado</b></h1>
    <h4>A Chess engine</h4>
    <a href="https://github.com/bmoneill/desperado/actions/workflows/ci-linux.yml"><img src="https://github.com/bmoneill/desperado/actions/workflows/ci-linux.yml/badge.svg?branch=main" alt="Linux CI status" /></a>
    <a href="https://github.com/bmoneill/desperado/actions/workflows/ci-macos.yml"><img src="https://github.com/bmoneill/desperado/actions/workflows/ci-macos.yml/badge.svg?branch=main" alt="macOS CI status" /></a>
    <a href="https://github.com/bmoneill/desperado/actions/workflows/ci-windows.yml"><img src="https://github.com/bmoneill/desperado/actions/workflows/ci-windows.yml/badge.svg?branch=main" alt="Windows CI status" /></a>
    <a href="https://coveralls.io/github/bmoneill/desperado?branch=main"><img src="https://coveralls.io/repos/github/bmoneill/desperado/badge.svg?branch=main" alt="Coverage status" /></a>
    <a href="https://bmoneill.github.io/desperado"><img src="https://github.com/bmoneill/desperado/actions/workflows/doxygen.yml/badge.svg?branch=main" alt="Doxygen status" /></a>
    <a href="https://github.com/bmoneill/desperado/actions/workflows/clang-format.yml"><img src="https://github.com/bmoneill/desperado/actions/workflows/clang-format.yml/badge.svg?branch=main" alt="clang-format status" /></a>
</div>

## Table of Contents

- [Overview](#overview)
- [Features](#features)
- [Building](#building)
- [License](#license)

<a name="overview"></a>
## Overview

desperado is a chess engine written in C. It runs on Linux, macOS and Windows, and CI tests it on
all three. You can play against it in the terminal or through a chess GUI.

Its strength has not been measured against rated players or engines, so it has no Elo rating. It can
also play weaker on purpose, on an approximate scale from 800 to 2400.

<a name="features"></a>
## Features

- A chess engine library with legal move generation, evaluation and alpha-beta search
- A terminal mode, to play without a GUI
- Adjustable strength, pondering, multi-threaded search and a small opening book
- A command line engine for chess GUIs that speak [UCI](https://www.chessprogramming.org/UCI), such
  as Cute Chess, Arena and En Croissant, or the
  [Chess Engine Communication Protocol](https://www.gnu.org/software/xboard/engine-intf.html), such
  as XBoard and WinBoard

<a name="building"></a>
## Building

### Prerequisites

- A C99 compiler
- [CMake](https://cmake.org) 3.20 or later
- WSL or [MinGW](https://www.mingw-w64.org) (Windows only)

### Building and Installing

```shell
# build library and tools
cmake -S . -B build
cmake --build build

# install library and tools
cmake --install build
```

The build is optimized by default. Configure with `-DCMAKE_BUILD_TYPE=Debug` for a debug build, or
with `-DWERROR=ON` to treat compiler warnings as errors, as CI does.

### Playing

The build writes the engine to `build/src/desperado`. Play against it in the terminal with:

```shell
build/src/desperado play
```

It prints the board after each move and waits at the `>` prompt:

```text
> level 1200
Level set.
> e2e4
I play c7c5.

  8  r n b q k b n r
  7  p p . p p p p p
  6  . . . . . . . .
  5  . . p . . . . .
  4  . . . . P . . .
  3  . . . . . . . .
  2  P P P P . P P P
  1  R N B Q K B N R

     a b c d e f g h
```

Type a move as the squares it goes from and to, such as `e2e4`, or `e7e8q` to promote. Castle by
moving the king, such as `e1g1`. The other commands are:

- `new [white | black]`: start a new game, with the color you want
- `level [ELO | max]`: set its strength, from 800 to 2400, or `max` for full strength, the default
- `undo`: take back your last move
- `board`: show the board
- `fen`: show the position in Forsyth-Edwards Notation
- `help`: list the commands
- `quit`

You can also add it to a chess GUI as a UCI engine, or run it with XBoard:

```shell
xboard -fcp "$PWD/build/src/desperado"
```

To play a weaker opponent in a GUI, set the UCI options `UCI_LimitStrength` to `true` and `UCI_Elo`
to a value from 800 to 2400. The scale is approximate. Other options set the memory (`Hash`), the
number of threads (`Threads`) and whether to use the opening book (`OwnBook`).

### Testing

The tests need Ruby, which generates the test runners, and the Unity submodule:

```shell
git submodule update --init
cmake -S . -B build -DTEST=ON
cmake --build build
ctest --test-dir build --verbose
```

With `-DTEST=ON`, the build also has what `tools/match.rb` needs to play matches between two UCI
engines, such as two versions of desperado:

```shell
ruby tools/match.rb --referee build/tools/referee --games 200 --time 5+0.05 new/desperado old/desperado
```

<a name="license"></a>
## License

Copyright (c) 2026 Ben O'Neill <ben@oneill.sh>. This work is released under
the terms of the MIT License. See
[LICENSE](https://github.com/bmoneill/desperado/blob/main/LICENSE) for the license terms.
