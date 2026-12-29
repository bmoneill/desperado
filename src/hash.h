#ifndef DESPERADO_HASH_H
#define DESPERADO_HASH_H

/**
 * @file
 * Zobrist hashing: a position's key combines a random number for each piece on each square, the
 * castling rights, the en passant file and the side to move. Positions with the same key are almost
 * certainly the same as far as repetition is concerned.
 *
 * The numbers are combined with exclusive or, so combining one again removes it. They are the same
 * each time that the program runs.
 */

#include "position.h"

/** The number to combine for a piece on a square */
uint64_t hash_piece(Color color, Piece piece, uint64_t square);

/**
 * The number to combine for everything but the pieces. En passant only counts if a pawn can legally
 * capture, as otherwise the position does not differ from the same one without it.
 */
uint64_t hash_state(const Position* position);

/**
 * Calculates the key of `position` from scratch. position_from_fen and execute_move already keep
 * `position->key` up to date, so this is only needed after changing a position by hand.
 */
uint64_t hash_position(const Position* position);

#endif
