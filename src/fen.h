#ifndef DESPERADO_FEN_H
#define DESPERADO_FEN_H

/**
 * @file
 * Reading and writing positions in Forsyth-Edwards Notation:
 * https://www.chessprogramming.org/Forsyth-Edwards_Notation
 */

#include "position.h"

#include <stdbool.h>
#include <stddef.h>

/** FEN of the standard starting position */
#define START_FEN "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"

/** A buffer of this size holds any FEN written by position_to_fen, including the terminator */
#define FEN_BUFFER_SIZE 100

/**
 * Sets `position` from a FEN string.
 *
 * All six fields are required, separated by single spaces. The string is rejected if it is
 * malformed or describes an impossible position:
 *  - each side needs exactly one king, and no more pieces than promotion allows
 *  - no pawns on the first or last rank
 *  - the side that just moved may not be in check
 *  - a castling right needs the king and that rook on their home squares
 *  - an en passant square must be consistent with the pawn having just moved two squares
 *
 * @return true on success. On failure `position` is left unchanged.
 */
bool position_from_fen(Position* position, const char* fen);

/**
 * Writes `position` to `buffer` as a FEN string. A fullmove number of 0 is written as 1.
 *
 * @return true on success, false if `size` is too small, in which case `buffer` is left unchanged.
 */
bool position_to_fen(const Position* position, char* buffer, size_t size);

#endif
