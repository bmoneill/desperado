#ifndef DESPERADO_POSITION_H
#define DESPERADO_POSITION_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    WHITE,
    BLACK,
    VACANT,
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
    uint64_t bitboards[2][6]; // [color][piece]
    bool     castling_rights[2][2]; // [color][kingside/queenside]
    uint64_t
        en_passant_square; // >63 if no en passant square. Represents the square that can be captured en passant.
} Position;

#define SQUARE(rank, file) ((file - 1) * 8 + (rank - 'a')) // human-readable to 0-63 square index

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
