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
- [Benchmarks](#benchmarks)
- [License](#license)

<a name="overview"></a>
## Overview

desperado is a chess engine written in C. It runs on Linux, macOS and Windows, and CI tests it on
all three. You can play against it in the terminal or through a chess GUI.

In fast games against a strength-limited Stockfish it scores around 2600 to 2800 on Stockfish's
`UCI_Elo` scale (see [Benchmarks](#benchmarks)). It has no official rating. It can also play weaker on
purpose, on an approximate scale from 800 to 2400.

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

<a name="benchmarks"></a>
## Benchmarks

Measured on December 31, 2026 at commit `318bba1`, with a release build on an Apple A18 Pro (6 cores).
Other programs were running on the machine, so expect some noise, especially in the speeds.

### Strength against Stockfish

80 games per level against Stockfish 19 with `UCI_LimitStrength`, played by `tools/match.rb` at 10
seconds plus 0.1 seconds per move, two games at a time. Both engines had 1 thread and 64 MB of hash.
desperado's opening book was off; the games start from `tools/openings.txt`, each opening once with
each color.

| Stockfish `UCI_Elo` | Won | Drawn | Lost | Score | Elo difference (95% interval) |
|--------------------:|----:|------:|-----:|------:|------------------------------:|
| 2400                |  56 |     5 |   19 | 73.1% |          +173 (+98 to +268)   |
| 2700                |  41 |    14 |   25 | 60.0% |           +70 (+2 to +144)    |
| 3000                |   8 |    22 |   50 | 23.8% |          -202 (-282 to -138)  |

The three levels imply ratings of about 2570, 2770 and 2800. Treat these as a rough guide:
Stockfish's scale is calibrated at a much longer time control (120 seconds plus 1 second per move),
and it is not the same as a rating from a rating list.

The 2400 and 2700 matches allowed 50 ms of overtime, the default. The 3000 match allowed 500 ms,
because an earlier attempt stopped when Stockfish overran its clock on the busy machine.

To run a match, build the engine without the tests, since `-DTEST=ON` adds coverage instrumentation,
and take the referee from a second build:

```shell
git submodule update --init
cmake -S . -B build
cmake --build build
cmake -S . -B build-test -DTEST=ON
cmake --build build-test --target referee
ruby tools/match.rb --referee build-test/tools/referee --games 80 --time 10+0.1 --concurrency 2 \
    --option1 OwnBook=false --option1 Hash=64 --option2 Hash=64 \
    --option2 UCI_LimitStrength=true --option2 UCI_Elo=2700 \
    build/src/desperado "$(command -v stockfish)"
```

### Search speed

Nodes per second reported over UCI after `go movetime 10000`, with the default hash size and the
opening book off. The search may stop before the 10 seconds are up. Each range covers two runs.

| Position   | 1 thread      | 2 threads     | 6 threads       |
|------------|--------------:|--------------:|----------------:|
| Start      | 3.9–4.0 M     | 5.8–6.5 M     | 11.3–12.2 M     |
| Kiwipete   | 3.1–3.7 M     | 3.6–5.5 M     | 9.8–11.3 M      |
| Endgame    | 4.7–5.2 M     | 6.8–7.3 M     | 13.2–16.1 M     |

### Perft speed

[Perft](https://www.chessprogramming.org/Perft) counts the positions reachable in a number of moves,
which measures move generation. `tools/perft.c` runs on one thread, without a hash table, and counts
the moves at the last depth without playing them. The figures are the best of ten runs, and every
count matched the [published one](https://www.chessprogramming.org/Perft_Results). Speed varied a lot
between runs on this machine, with the slowest about 40% below the best.

| Position              | Depth | Positions   | Positions per second |
|-----------------------|------:|------------:|---------------------:|
| Start                 |     6 | 119,060,324 |                 86 M |
| Kiwipete              |     5 | 193,690,690 |                 90 M |
| Endgame (position 3)  |     7 | 178,633,661 |                 57 M |

To run it, use a build without the tests:

```shell
cmake -S . -B build
cmake --build build --target perft
build/tools/perft
```

`build/tools/perft DEPTH [FEN]` counts a position of your choice.

<a name="license"></a>
## License

Copyright (c) 2026 Ben O'Neill <ben@oneill.sh>. This work is released under
the terms of the MIT License. See
[LICENSE](https://github.com/bmoneill/desperado/blob/main/LICENSE) for the license terms.
