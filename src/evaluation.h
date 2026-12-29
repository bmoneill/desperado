#ifndef DESPERADO_EVALUATION_H
#define DESPERADO_EVALUATION_H

/**
 * @file
 * Scoring a position without searching.
 */

#include "position.h"

/**
 * Estimates who is better from the material, where the pieces stand, the pawn structure, how
 * freely the pieces move and how safe the kings are, without looking ahead.
 *
 * Checkmate, stalemate and other draws are not detected; search has to handle those.
 *
 * @return the score in centipawns from the side to move's perspective: positive if that side is
 *         better, negative if it is worse.
 */
int evaluate(const Position* position);

#endif
