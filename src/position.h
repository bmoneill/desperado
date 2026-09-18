#ifndef DESPERADO_POSITION_H
#define DESPERADO_POSITION_H

#include <stdint.h>

typedef enum {
    WHITE,
    BLACK,
} Color;

typedef enum {
    PAWN,
    KNIGHT,
    BISHOP,
    ROOK,
    QUEEN,
    KING,
} Piece;

typedef struct {
    uint64_t white_pawns;
    uint64_t white_knights;
    uint64_t white_bishops;
    uint64_t white_rooks;
    uint64_t white_queens;
    uint64_t white_king;
    uint64_t black_pawns;
    uint64_t black_knights;
    uint64_t black_bishops;
    uint64_t black_rooks;
    uint64_t black_queens;
    uint64_t black_king;
} Position;

/**
 * Moves are represented as 16-bit integers, with the following layout:
 * Bits 0-5: from square (0-63)
 * Bits 6-11: to square (0-63)
 * Bits 12-13: promotion piece (00 = knight, 01 = bishop, 10 = rook, 11 = queen) (if promotion)
 * Bits 14-19: flags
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

#endif
