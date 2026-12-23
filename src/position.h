#ifndef DESPERADO_POSITION_H
#define DESPERADO_POSITION_H

#include <stdbool.h>
#include <stdint.h>

#define BITBOARD(p, color, piece) (p->bitboards[(color) *6 + (piece)])
#define SQUARE(rank, file)        ((file - 1) * 8 + (rank - 'a')) // human-readable to 0-63 square index

typedef enum {
    WHITE  = 0,
    BLACK  = 1,
    VACANT = 2,
} Color;

typedef enum {
    PAWN   = 0,
    KNIGHT = 1,
    BISHOP = 2,
    ROOK   = 3,
    QUEEN  = 4,
    KING   = 5,
} Piece;

typedef struct {
    uint64_t bitboards[12]; // (color * 6) + piece

    // Bits 0-3: En passant file
    // Bit 4: En passant rank (0 = 3rd rank, 1 = 6th rank).
    // Bit 5: En passant available
    // Bits 6-9: castling rights (bit 6 = white kingside, bit 7 = white queenside, bit 8 = black kingside, bit 9 = black queenside)
    // Bit 10: side to move (0 = white, 1 = black)
    // Bits 11-31: reserved for future use
    uint32_t state_flags;

    uint16_t halfmove_clock; // Plies since the last capture or pawn move
    uint16_t fullmove_number; // Starts at 1 and increases after each black move

    uint64_t key; // Hash of the above except for the counters, see hash.h
} Position;

#define EN_PASSANT_FILE_MASK       0xF
#define EN_PASSANT_SIXTH_RANK_FLAG (1 << 4)
#define EN_PASSANT_AVAILABLE_FLAG  (1 << 5)
#define WHITE_KINGSIDE_RIGHT_FLAG  (1 << 6)
#define WHITE_QUEENSIDE_RIGHT_FLAG (1 << 7)
#define BLACK_KINGSIDE_RIGHT_FLAG  (1 << 8)
#define BLACK_QUEENSIDE_RIGHT_FLAG (1 << 9)
#define BLACK_TO_MOVE_FLAG         (1 << 10)
#define SIDE_TO_MOVE(p)            (((p)->state_flags & BLACK_TO_MOVE_FLAG) ? BLACK : WHITE)

/**
 * Moves are represented as 32-bit integers, with the following layout:
 * Bits 0-5: from square (0-63)
 * Bits 6-11: to square (0-63)
 * Bits 12-13: promotion piece (00 = knight, 01 = bishop, 10 = rook, 11 = queen) (if promotion)
 * Bits 14-21: flags
 *  - Bit 14: capture (1 if the move is a capture)
 *  - Bit 15: en passant
 *  - Bit 16: kingside castling
 *  - Bit 17: queenside castling
 *  - Bit 18: promotion
 *  - Bit 19: double pawn push
 *  - Bit 20: check
 *  - Bit 21: checkmate
 */
typedef uint32_t Move;

#define CAPTURE_FLAG          (1 << 14)
#define EN_PASSANT_FLAG       (1 << 15)
#define KINGSIDE_CASTLE_FLAG  (1 << 16)
#define QUEENSIDE_CASTLE_FLAG (1 << 17)
#define PROMOTION_FLAG        (1 << 18)
#define DOUBLE_PAWN_PUSH_FLAG (1 << 19)
#define CHECK_FLAG            (1 << 20)
#define CHECKMATE_FLAG        (1 << 21)

#endif
