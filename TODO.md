# TODO

What desperado needs to become a chess engine you can play against. Milestones 1-4 are the shortest
path to a full game in a chess GUI; milestone 5 makes it a better opponent. Each milestone builds on
the ones before it.

Already done: bitboard position, pseudo-legal moves for every piece (including castling, en passant
and promotion), attack and check detection, side to move.

## 1. Complete the rules

- [x] **Starting position and FEN**: parse and write FEN strings, rejecting invalid ones.
- [x] **Move counters**: add the halfmove clock and fullmove number to `Position` (FEN and the
      fifty-move rule need them).
- [ ] **`execute_move`** (currently a stub)
  - [ ] Move the piece and remove any captured piece
  - [ ] Handle en passant captures, promotions and the rook's move when castling
  - [ ] Set the en passant square after a double push, and clear it after every other move
  - [ ] Clear castling rights when a king or rook moves, or a rook is captured
  - [ ] Update the move counters and switch the side to move
  - [ ] Decide how moves are undone: copy the position, or add an `undo_move`. The current
        `Position*` return type leaves it unclear who owns the result.
- [ ] **`generate_legal_moves`** (currently a stub): collect the moves of every piece and drop those
      that leave the king in check. Have the caller pass in the array (256 moves is always enough) so
      that search does not allocate memory at every node.
- [ ] **Checkmate and stalemate**: `is_checkmate` is declared but not defined; stalemate has no
      function yet.
- [ ] **Perft tests**: count the positions reachable at each depth and compare with known values.
      This is the best check that all of the above is right.

  | Position | FEN | Depth 1 | Depth 2 | Depth 3 | Depth 4 |
  | --- | --- | --- | --- | --- | --- |
  | Start | `rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1` | 20 | 400 | 8,902 | 197,281 |
  | Kiwipete | `r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1` | 48 | 2,039 | 97,862 | 4,085,603 |
  | Endgame | `8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1` | 14 | 191 | 2,812 | 43,238 |

## 2. Choose a move

- [ ] **Evaluation**: material plus piece-square tables, scored from the side to move's perspective.
- [ ] **Search**: negamax with alpha-beta pruning.
- [ ] **Mate scores**: prefer faster mates, and score stalemate as a draw.
- [ ] **Quiescence search**: keep searching captures at the end of a line, so that the engine does not
      stop in the middle of an exchange and misjudge it.
- [ ] **Move ordering**: try captures first, most valuable victim by least valuable attacker.
- [ ] **Iterative deepening**: search one ply deeper at a time, so there is always a best move ready
      when time runs out.
- [ ] **Search tests**: find mate in one and mate in two, and win a hanging piece.

## 3. Play through a chess GUI (UCI)

[UCI](https://www.chessprogramming.org/UCI) lets existing GUIs such as Cute Chess, Arena and En
Croissant provide the board, so desperado does not need its own.

- [ ] **Build an executable**: CMake only builds the library, and `src/main.c` (which prints "Hi") is
      not compiled. Add an executable target and install it.
- [ ] **Move notation**: convert between `Move` and UCI text such as `e2e4` and `e7e8q`, matching
      input against the legal moves.
- [ ] **UCI loop**: `uci`, `isready`, `ucinewgame`, `position`, `go`, `stop` and `quit`. Flush output
      after every reply.
- [ ] **Time management**: support `go depth`, `movetime`, `wtime`/`btime`, `winc`/`binc` and
      `infinite`.
- [ ] **Interruptible search**: respond to `stop` and `isready` while searching, on Linux, macOS and
      Windows.
- [ ] **Search info**: report depth, score, nodes, time and best line with `info`.

## 4. Finish games correctly

- [ ] **Position hashing**: Zobrist keys, updated as moves are made.
- [ ] **Draw by repetition**: keep the history of positions from the game and the current search line.
- [ ] **Other draws**: fifty-move rule and insufficient material.
- [ ] **Full-game test**: play desperado against itself in CI and check for illegal moves, crashes
      and losses on time.

## 5. Play better

- [ ] **Transposition table**, with a UCI `Hash` option for its size.
- [ ] **Better move ordering**: transposition table move, killer moves and history heuristic.
- [ ] **Faster move generation**: precomputed knight and king attacks, magic bitboards for sliding
      pieces, and iterating over set bits rather than all 64 squares.
- [ ] **Search improvements**: principal variation search, check extensions, null-move pruning and
      late move reductions.
- [ ] **Richer evaluation**: king safety, pawn structure, mobility, bishop pair, and separate
      middlegame and endgame scores.
- [ ] **Strength testing**: matches between versions, to confirm each change is an improvement.
- [ ] **Difficulty setting**: UCI `UCI_LimitStrength` and `UCI_Elo`, so that people can beat it.

## Optional

- [ ] Terminal mode: print the board and play by typing moves, without a GUI
- [ ] Opening book
- [ ] Endgame tablebases (Syzygy)
- [ ] Pondering (thinking on the opponent's time)
- [ ] Multi-threaded search
- [ ] Lichess bot
