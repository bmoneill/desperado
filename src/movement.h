#ifndef DESPERADO_MOVEMENT_H
#define DESPERADO_MOVEMENT_H

#include "position.h"

#include <stdbool.h>

// Note: `flags` is expected to already be composed of the *_FLAG constants (CAPTURE_FLAG,
// EN_PASSANT_FLAG, etc., defined in position.h), which are pre-shifted to their final bit
// positions (14-21) per the Move layout documented there.
//
// `promotion_piece` is a Piece (KNIGHT to QUEEN), or 0 if the move is not a promotion. It is stored
// as an offset from KNIGHT, so decode it with `((move >> 12) & 0x03) + KNIGHT`.
#define BUILD_MOVE(from_square, to_square, promotion_piece, flags)                                 \
    (((from_square) &0x3F) | (((to_square) &0x3F) << 6)                                            \
     | ((((promotion_piece) != 0 ? (promotion_piece) -KNIGHT : 0) & 0x03) << 12)                   \
     | ((flags) &0x3FC000))

/** An array of this size holds the moves of any position */
#define MAX_MOVES 256

/**
 * Writes every legal move for the side to move to `moves`.
 *
 * @return the number of moves written, which is 0 for checkmate and stalemate.
 */
int generate_legal_moves(const Position* position, Move moves[MAX_MOVES]);

/**
 * Writes the legal moves that are captures or promotions to `moves`, in the same order as
 * generate_legal_moves.
 *
 * @return the number of moves written. Unlike with generate_legal_moves, 0 does not mean that the
 *         game is over.
 */
int generate_legal_captures(const Position* position, Move moves[MAX_MOVES]);

// Generate all potential moves for a given piece at a given square,
// ignores checks and pins, but considers captures and promotions.
// The exception is castling, which king_moves only generates when can_castle allows it
void bishop_moves(
    const Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count);
void king_moves(
    const Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count);
void knight_moves(
    const Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count);
void pawn_moves(
    const Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count);
void queen_moves(
    const Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count);
void rook_moves(
    const Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count);

/**
 * Applies `move` to `position` for the side to move.
 *
 * `move` must be pseudo-legal in `position`, as produced by the *_moves functions; it is not
 * checked, and it may leave the mover's king in check. There is no undo, so copy the position first
 * if you need the old one.
 */
void execute_move(Position* position, Move move);

/**
 * Passes the turn without moving, which is not legal in chess but useful in search. The halfmove
 * clock restarts, so that positions before and after are not compared for repetitions.
 */
void execute_null_move(Position* position);

/**
 * Finds the pieces of `attacker` that attack `square`, if the squares in `occupied` are the ones that
 * have pieces on them.
 */
uint64_t attackers_of(const Position* position, Color attacker, uint64_t square, uint64_t occupied);

// Considers castling rights and whether the king is in or moves through check to castle
bool can_castle(const Position* position, Color to_move, bool kingside);

int  is_square_attacked(const Position* position, Color attacker, uint64_t square);
bool is_in_check(const Position* position, Color to_move);
// Both are false unless it is `to_move`'s turn
bool is_checkmate(const Position* position, Color to_move);
bool is_stalemate(const Position* position, Color to_move);
/**
 * Whether neither side has enough pieces to ever give checkmate: no more than a single knight or
 * bishop, or only bishops that all stand on squares of the same color.
 */
bool  is_insufficient_material(const Position* position);
bool  is_square_empty(const Position* position, uint64_t square);

Color square_occupied_by(const Position* position, uint64_t square);
Piece piece_at(const Position* position, uint64_t square, Color color);

#endif
