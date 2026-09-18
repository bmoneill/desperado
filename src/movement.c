#include "movement.h"

#include <stdbool.h>
#include <stdlib.h>

// ===============================
// Primary functions
// ===============================

Move* generate_legal_moves(Position* position, Color to_move, int* move_count) {
    // TODO
    return NULL;
}

Position* execute_move(Position* position, Move move) {
    // TODO
    return NULL;
}

// ===============================
// Piece-specific move generation
// ===============================

void pawn_moves(
    Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count) {
    Color opponent = (to_move == WHITE) ? BLACK : WHITE;

    // White pawns move up the board (+8 per rank), black pawns move down (-8 per rank).
    int direction = (to_move == WHITE) ? 8 : -8;

    // Rank (0-indexed) pawns of this color start on, and the rank they promote on.
    uint64_t start_rank     = (to_move == WHITE) ? 1 : 6;
    uint64_t promotion_rank = (to_move == WHITE) ? 7 : 0;

    int      file           = (int) (from_square % 8);
    uint64_t to_square      = from_square + direction;

    if (is_square_empty(position, to_square)) {
        if (to_square / 8 == promotion_rank) {
            // Add promotion moves
            moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, KNIGHT, PROMOTION_FLAG);
            moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, BISHOP, PROMOTION_FLAG);
            moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, ROOK, PROMOTION_FLAG);
            moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, QUEEN, PROMOTION_FLAG);
        } else {
            moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, 0, 0);
        }

        if (from_square / 8 == start_rank) {
            // This block is only relevant if the pawn can move one square forward
            uint64_t to_square_double = from_square + 2 * direction;
            if (is_square_empty(position, to_square_double)) {
                moves[(*move_count)++]
                    = BUILD_MOVE(from_square, to_square_double, 0, DOUBLE_PAWN_PUSH_FLAG);
            }
        }
    }

    // Captures
    for (int capture_offset = -1; capture_offset <= 1; capture_offset += 2) {
        int capture_file = file + capture_offset;
        if (capture_file < 0 || capture_file > 7) { // Off the edge of the board
            continue;
        }

        uint64_t capture_square = to_square + capture_offset;
        if (is_square_empty(position, capture_square)
            || square_occupied_by(position, capture_square) != opponent) {
            continue;
        }

        if (capture_square / 8 == promotion_rank) {
            // Add promotion moves
            moves[(*move_count)++]
                = BUILD_MOVE(from_square, capture_square, KNIGHT, PROMOTION_FLAG | CAPTURE_FLAG);
            moves[(*move_count)++]
                = BUILD_MOVE(from_square, capture_square, BISHOP, PROMOTION_FLAG | CAPTURE_FLAG);
            moves[(*move_count)++]
                = BUILD_MOVE(from_square, capture_square, ROOK, PROMOTION_FLAG | CAPTURE_FLAG);
            moves[(*move_count)++]
                = BUILD_MOVE(from_square, capture_square, QUEEN, PROMOTION_FLAG | CAPTURE_FLAG);
        } else {
            moves[(*move_count)++] = BUILD_MOVE(from_square, capture_square, 0, CAPTURE_FLAG);
        }
    }

    // En passant
    if ((position->flags & (1 << 16)) == 0) {
        return; // No en passant available
    }

    // Bits 0-15 encode the en passant target square (the square the capturing pawn lands on).
    // Bit N (0-7) is file N on the 4th rank, bit N (8-15) is file (N - 8) on the 6th rank.
    uint32_t ep_bits = position->flags & 0xFFFF;
    int      ep_bit  = -1;
    for (int i = 0; i < 16; i++) {
        if (ep_bits & (1u << i)) {
            ep_bit = i;
            break;
        }
    }

    if (ep_bit < 0) {
        return; // No en passant square encoded
    }

    int      ep_rank   = (ep_bit < 8) ? 3 : 5;
    int      ep_file   = (ep_bit < 8) ? ep_bit : ep_bit - 8;
    uint64_t ep_square = (uint64_t) (ep_rank * 8 + ep_file);

    // The en passant target square must be one of this pawn's two diagonal capture squares.
    if ((file - 1 >= 0 && ep_square == to_square - 1)
        || (file + 1 <= 7 && ep_square == to_square + 1)) {
        moves[(*move_count)++]
            = BUILD_MOVE(from_square, ep_square, 0, EN_PASSANT_FLAG | CAPTURE_FLAG);
    }
}

// ===============================
// Helpers
// =============================

bool is_in_check(Position* position, Color to_move) {
    return is_square_attacked(position, to_move, BITBOARD(position, to_move, KING));
}

bool is_square_attacked(Position* position, Color to_move, uint64_t square) {
    // TODO
    return false;
}

bool is_square_empty(Position* position, uint64_t square) {
    return square_occupied_by(position, square) == VACANT;
}

Piece piece_at(Position* position, uint64_t square, Color color) {
    for (Piece piece = PAWN; piece < KING; piece++) {
        if (BITBOARD(position, color, piece) & (1ULL << square)) {
            return piece;
        }
    }

    return -1; // Invalid piece
}

Color square_occupied_by(Position* position, uint64_t square) {
    for (Color color = WHITE; color < VACANT; color++) {
        for (Piece piece = PAWN; piece < KING; piece++) {
            if (BITBOARD(position, color, piece) & (1ULL << square)) {
                return color;
            }
        }
    }

    return VACANT;
}
