#ifndef DESPERADO_POSITION_H
#define DESPERADO_POSITION_H

/**
 * @file
 * The position, the moves and the numbers that stand for them, which every other header builds on.
 *
 * Squares are numbered from 0 to 63 along the ranks: a1 is 0, h1 is 7, a2 is 8 and h8 is 63. A
 * bitboard is a set of squares, in which bit `n` stands for square `n`.
 */

#include <stdbool.h>
#include <stdint.h>

/**
 * The bitboard of one Piece of one Color in the Position that `p` points to. It can be assigned to,
 * but then `key` has to be updated as well.
 */
#define BITBOARD(p, color, piece) ((p)->bitboards[(color) *6 + (piece)])

/** The number of a square from its file, 'a' to 'h', and its rank, 1 to 8, as in ``SQUARE('e', 4)`` */
#define SQUARE(file, rank) (((rank) -1) * 8 + ((file) - 'a'))

/** A side, or what is on a square */
typedef enum {
    WHITE  = 0, /**< Moves up the board, to higher squares */
    BLACK  = 1, /**< Moves down the board, to lower squares */
    VACANT = 2, /**< No piece. Only square_occupied_by returns this, and no function accepts it. */
} Color;

/** A kind of piece, of either color */
typedef enum {
    PAWN   = 0, /**< P in FEN */
    KNIGHT = 1, /**< N in FEN. The promotion bits of a Move count from here. */
    BISHOP = 2, /**< B in FEN */
    ROOK   = 3, /**< R in FEN */
    QUEEN  = 4, /**< Q in FEN */
    KING   = 5, /**< K in FEN */
} Piece;

/**
 * A position, with everything that FEN describes. It has no pointers, so assigning it makes a full
 * copy.
 *
 * It does not include the positions before it, which are needed to recognize repetitions. See
 * SearchLimits for how to pass those to a search.
 */
typedef struct {
    uint64_t bitboards[12]; /**< Where the pieces are, indexed by `(color * 6) + piece` */

    /**
     * What else decides which moves are legal:
     * - Bits 0-3: en passant file
     * - Bit 4: en passant rank (0 = 3rd rank, 1 = 6th rank)
     * - Bit 5: en passant available
     * - Bits 6-9: castling rights (bit 6 = white kingside, bit 7 = white queenside, bit 8 = black
     *   kingside, bit 9 = black queenside)
     * - Bit 10: side to move (0 = white, 1 = black)
     * - Bits 11-31: reserved for future use
     */
    uint32_t state_flags;

    uint16_t halfmove_clock; /**< Plies since the last capture or pawn move */
    uint16_t fullmove_number; /**< Starts at 1 and increases after each black move */

    uint64_t key; /**< Hash of the above except for the counters, see hash.h */
} Position;

/** The bits of `state_flags` with the file of the en passant square, from 0 (a) to 7 (h) */
#define EN_PASSANT_FILE_MASK 0xF

/** Set if the en passant square is on the 6th rank, behind a black pawn, rather than on the 3rd */
#define EN_PASSANT_SIXTH_RANK_FLAG (1 << 4)

/**
 * Set if the last move was a double pawn push, even if no pawn can capture en passant. The other en
 * passant bits only mean something if it is.
 */
#define EN_PASSANT_AVAILABLE_FLAG (1 << 5)

/**
 * White's right to castle with the h1 rook, which is set until the king or that rook moves, or the
 * rook is captured. As with the other rights, castling may still not be possible at the moment, which
 * can_castle checks.
 */
#define WHITE_KINGSIDE_RIGHT_FLAG  (1 << 6)
#define WHITE_QUEENSIDE_RIGHT_FLAG (1 << 7) /**< White's right to castle with the a1 rook */
#define BLACK_KINGSIDE_RIGHT_FLAG  (1 << 8) /**< Black's right to castle with the h8 rook */
#define BLACK_QUEENSIDE_RIGHT_FLAG (1 << 9) /**< Black's right to castle with the a8 rook */

#define BLACK_TO_MOVE_FLAG (1 << 10) /**< Set if it is black's turn */

/** The Color whose turn it is in the Position that `p` points to */
#define SIDE_TO_MOVE(p) (((p)->state_flags & BLACK_TO_MOVE_FLAG) ? BLACK : WHITE)

/**
 * Moves are represented as 32-bit integers, with the following layout:
 * - Bits 0-5: from square (0-63)
 * - Bits 6-11: to square (0-63)
 * - Bits 12-13: promotion piece (00 = knight, 01 = bishop, 10 = rook, 11 = queen) (if promotion)
 * - Bits 14-19: flags
 *   - Bit 14: capture (1 if the move is a capture)
 *   - Bit 15: en passant
 *   - Bit 16: kingside castling
 *   - Bit 17: queenside castling
 *   - Bit 18: promotion
 *   - Bit 19: double pawn push
 * - Bits 20-31: always 0
 *
 * No real move is 0, so that stands for the lack of one.
 */
typedef uint32_t Move;

#define CAPTURE_FLAG          (1 << 14) /**< The move is a capture, including en passant */
#define EN_PASSANT_FLAG       (1 << 15) /**< The captured pawn is not on the to square, but behind it */
#define KINGSIDE_CASTLE_FLAG  (1 << 16) /**< The from and to squares are those of the king */
#define QUEENSIDE_CASTLE_FLAG (1 << 17) /**< The from and to squares are those of the king */
#define PROMOTION_FLAG        (1 << 18) /**< The promotion bits are valid */
#define DOUBLE_PAWN_PUSH_FLAG (1 << 19) /**< The move makes en passant available */

#endif
