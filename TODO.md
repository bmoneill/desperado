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
- [x] **`execute_move`**
  - [x] Move the piece and remove any captured piece
  - [x] Handle en passant captures, promotions and the rook's move when castling
  - [x] Set the en passant square after a double push, and clear it after every other move
  - [x] Clear castling rights when a king or rook moves, or a rook is captured
  - [x] Update the move counters and switch the side to move
  - [x] Decide how moves are undone: copy the position before making a move.
- [x] **`generate_legal_moves`**: collect the moves of every piece and drop those
      that leave the king in check. Have the caller pass in the array (256 moves is always enough) so
      that search does not allocate memory at every node.
- [x] **Checkmate and stalemate**: `is_checkmate` and `is_stalemate`.
- [x] **Perft tests**: count the positions reachable at each depth and compare with known values.
      This is the best check that all of the above is right.

  | Position | FEN | Depth 1 | Depth 2 | Depth 3 | Depth 4 |
  | --- | --- | --- | --- | --- | --- |
  | Start | `rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1` | 20 | 400 | 8,902 | 197,281 |
  | Kiwipete | `r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1` | 48 | 2,039 | 97,862 | 4,085,603 |
  | Endgame | `8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1` | 14 | 191 | 2,812 | 43,238 |

## 2. Choose a move

- [x] **Evaluation**: material plus piece-square tables, with separate middlegame and endgame scores,
      from the side to move's perspective.
- [x] **Search**: negamax with alpha-beta pruning.
- [x] **Mate scores**: prefer faster mates, and score stalemate as a draw.
- [x] **Quiescence search**: keep searching captures at the end of a line, so that the engine does not
      stop in the middle of an exchange and misjudge it.
- [x] **Move ordering**: try captures first, most valuable victim by least valuable attacker.
- [x] **Iterative deepening**: search one ply deeper at a time, so there is always a best move ready
      when time runs out.
- [x] **Search tests**: find mate in one and mate in two, and win a hanging piece.

## 3. Play through a chess GUI (UCI)

[UCI](https://www.chessprogramming.org/UCI) lets existing GUIs such as Cute Chess, Arena and En
Croissant provide the board, so desperado does not need its own.

- [x] **Build an executable**: CMake builds and installs `desperado`, which speaks the XBoard
      protocol, including its time controls, thinking output and "move now".
- [x] **Move notation**: convert between `Move` and UCI text such as `e2e4` and `e7e8q`, matching
      input against the legal moves.
- [x] **UCI loop**: `uci`, `isready`, `ucinewgame`, `position`, `go`, `stop` and `quit`. Flush output
      after every reply.
- [x] **Time management**: support `go depth`, `movetime`, `wtime`/`btime`, `winc`/`binc` and
      `infinite`.
- [x] **Interruptible search**: respond to `stop` and `isready` while searching, on Linux, macOS and
      Windows.
- [x] **Search info**: report depth, score, nodes, time and best line with `info`.

## 4. Finish games correctly

- [x] **Position hashing**: Zobrist keys, updated as moves are made.
- [x] **Draw by repetition**: keep the history of positions from the game and the current search line.
- [x] **Other draws**: fifty-move rule and insufficient material.
- [x] **Full-game test**: play desperado against itself in CI and check for illegal moves, crashes
      and losses on time.

## 5. Play better

- [x] **Transposition table**, with a UCI `Hash` option for its size.
- [x] **Better move ordering**: transposition table move, killer moves and history heuristic.
- [x] **Faster move generation**: precomputed knight and king attacks, magic bitboards for sliding
      pieces, and iterating over set bits rather than all 64 squares.
- [x] **Search improvements**: principal variation search, check extensions, null-move pruning and
      late move reductions.
- [x] **Richer evaluation**: king safety, pawn structure, mobility and bishop pair.
- [x] **Strength testing**: matches between versions, to confirm each change is an improvement.
- [x] **Difficulty setting**: UCI `UCI_LimitStrength` and `UCI_Elo`, so that people can beat it.

## Optional

- [x] Terminal mode: print the board and play by typing moves, without a GUI
- [x] Opening book
- [x] Pondering (thinking on the opponent's time)
- [x] Multi-threaded search

Ideas for later are in the issue tracker:
[Syzygy endgame tablebases](https://github.com/bmoneill/desperado/issues/11) and
[a Lichess bot](https://github.com/bmoneill/desperado/issues/12).
