#ifndef DESPERADO_MOVEMENT_H
#define DESPERADO_MOVEMENT_H

/**
 * @file
 * The rules of the game: generating and executing moves, and recognizing check and the end of the
 * game.
 */

#include "position.h"

#include <stdbool.h>

/**
 * Builds a Move from its parts.
 *
 * `flags` is expected to already be composed of the `*_FLAG` constants (CAPTURE_FLAG,
 * EN_PASSANT_FLAG, etc., defined in position.h), which are pre-shifted to their final bit
 * positions (14-19) per the Move layout documented there.
 *
 * `promotion_piece` is a Piece (KNIGHT to QUEEN), or 0 if the move is not a promotion. It is stored
 * as an offset from KNIGHT, so decode it with `((move >> 12) & 0x03) + KNIGHT`. PROMOTION_FLAG has
 * to be in `flags` too.
 */
#define BUILD_MOVE(from_square, to_square, promotion_piece, flags)                                 \
    (((from_square) &0x3F) | (((to_square) &0x3F) << 6)                                            \
     | ((((promotion_piece) != 0 ? (promotion_piece) -KNIGHT : 0) & 0x03) << 12)                   \
     | ((flags) &0xFC000))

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

/**
 * Adds the moves of a bishop on `from_square` to the end of `moves`, which already has `*move_count`
 * moves, and updates `*move_count`.
 *
 * This and the functions for the other pieces generate all potential moves, considering captures and
 * promotions but ignoring checks and pins. They do not check that there is such a piece of `to_move`
 * on `from_square`. One piece has at most 27 moves.
 */
void bishop_moves(
    const Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count);

/** Like bishop_moves, for a king. Castling is only generated when can_castle allows it. */
void king_moves(
    const Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count);

/** Like bishop_moves, for a knight */
void knight_moves(
    const Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count);

/**
 * Like bishop_moves, for a pawn, which may not be on the last rank. En passant is only right if it is
 * `to_move`'s turn.
 */
void pawn_moves(
    const Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count);

/** Like bishop_moves, for a queen */
void queen_moves(
    const Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count);

/** Like bishop_moves, for a rook. Castling is a move of the king, so it is not included. */
void rook_moves(
    const Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count);

/**
 * Applies `move` to `position` for the side to move.
 *
 * `move` must be pseudo-legal in `position`, as produced by the `*_moves` functions; it is not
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
 *
 * @return the squares of those pieces as a bitboard. It includes pieces that are missing from
 *         `occupied`, which only decides what is in the way.
 */
uint64_t attackers_of(const Position* position, Color attacker, uint64_t square, uint64_t occupied);

/**
 * Whether `to_move` can castle, if it is its turn. Considers castling rights, pieces in the way, and
 * whether the king is in, moves through or ends up in check.
 */
bool can_castle(const Position* position, Color to_move, bool kingside);

/**
 * Counts the pieces of `attacker` that attack `square`, whatever is on it. Pinned pieces count too.
 *
 * @return the number of attackers, which is 0 if the square is not attacked.
 */
int is_square_attacked(const Position* position, Color attacker, uint64_t square);

/** Whether the king of `to_move` is attacked, no matter whose turn it is. False if it has no king. */
bool is_in_check(const Position* position, Color to_move);

/** Whether `to_move` is in check without a legal move. False unless it is `to_move`'s turn. */
bool is_checkmate(const Position* position, Color to_move);

/**
 * Whether `to_move` has no legal move, but is not in check. False unless it is `to_move`'s turn.
 */
bool is_stalemate(const Position* position, Color to_move);

/**
 * Whether neither side has enough pieces to ever give checkmate: no more than a single knight or
 * bishop, or only bishops that all stand on squares of the same color.
 */
bool is_insufficient_material(const Position* position);

/** Whether neither side has a piece on `square` */
bool is_square_empty(const Position* position, uint64_t square);

/** The color of the piece on `square`, or VACANT if there is none */
Color square_occupied_by(const Position* position, uint64_t square);

/**
 * Finds out which piece of `color` is on `square`.
 *
 * @return the piece, or `(Piece) -1` if `color` has none there. That may not be negative, as Piece
 *         can be unsigned.
 */
Piece piece_at(const Position* position, uint64_t square, Color color);

#endif
