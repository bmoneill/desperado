#ifndef DESPERADO_ATTACKS_H
#define DESPERADO_ATTACKS_H

#include "position.h"

/**
 * The squares that a piece attacks, as bitboards looked up in tables that are filled in when the
 * library is loaded. They include squares with pieces of either color.
 */

uint64_t knight_attacks(uint64_t square);
uint64_t king_attacks(uint64_t square);

/** The squares that a pawn of `color` captures on, not those that it moves to */
uint64_t pawn_attacks(Color color, uint64_t square);

/** `occupied` has the squares of all pieces, which block the way. A queen attacks as both. */
uint64_t bishop_attacks(uint64_t square, uint64_t occupied);
uint64_t rook_attacks(uint64_t square, uint64_t occupied);

#endif
