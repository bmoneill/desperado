#ifndef DESPERADO_ATTACKS_H
#define DESPERADO_ATTACKS_H

/**
 * @file
 * The squares that a piece attacks, as bitboards looked up in tables that are filled in when the
 * library is loaded. They include squares with pieces of either color.
 */

#include "position.h"

/** The up to 8 squares that a knight on `square` attacks */
uint64_t knight_attacks(uint64_t square);

/** The squares next to `square`. Castling does not attack anything, so it is not included. */
uint64_t king_attacks(uint64_t square);

/** The squares that a pawn of `color` captures on, not those that it moves to */
uint64_t pawn_attacks(Color color, uint64_t square);

/**
 * The squares that a bishop attacks, up to and including the first piece in each direction. `occupied`
 * has the squares of all pieces, which block the way.
 */
uint64_t bishop_attacks(uint64_t square, uint64_t occupied);

/** Like bishop_attacks, for a rook. A queen attacks as both. */
uint64_t rook_attacks(uint64_t square, uint64_t occupied);

#endif
