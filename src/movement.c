#include "movement.h"

#include <stdbool.h>
#include <stdio.h>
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

void bishop_moves(
    Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count) {
    Color opponent      = (to_move == WHITE) ? BLACK : WHITE;

    int   from_rank     = (int) (from_square / 8);
    int   from_file     = (int) (from_square % 8);

    int   rank_steps[4] = { 1, 1, -1, -1 };
    int   file_steps[4] = { 1, -1, -1, 1 };

    for (int dir = 0; dir < 4; dir++) {
        for (int i = 1; i < 8; i++) {
            int rank = from_rank + i * rank_steps[dir];
            int file = from_file + i * file_steps[dir];
            if (rank < 0 || rank > 7 || file < 0 || file > 7) {
                break; // Off the edge of the board
            }

            int to_square = rank * 8 + file;
            if (square_occupied_by(position, to_square) == to_move) {
                break;
            } else if (square_occupied_by(position, to_square) == opponent) {
                moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, 0, CAPTURE_FLAG);
                break;
            } else {
                moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, 0, 0);
            }
        }
    }
}

void knight_moves(
    Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count) {
    Color opponent       = (to_move == WHITE) ? BLACK : WHITE;

    int   from_rank      = (int) (from_square / 8);
    int   from_file      = (int) (from_square % 8);

    int   rank_deltas[8] = { 2, 2, 1, 1, -2, -2, -1, -1 };
    int   file_deltas[8] = { 1, -1, 2, -2, 1, -1, 2, -2 };

    for (int i = 0; i < 8; i++) {
        int rank = from_rank + rank_deltas[i];
        int file = from_file + file_deltas[i];
        if (rank < 0 || rank > 7 || file < 0 || file > 7) {
            continue; // Off the edge of the board
        }

        uint64_t to_square = (uint64_t) (rank * 8 + file);
        if (square_occupied_by(position, to_square) == to_move) {
            continue;
        } else if (square_occupied_by(position, to_square) == opponent) {
            moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, 0, CAPTURE_FLAG);
        } else {
            moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, 0, 0);
        }
    }
}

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
    if ((position->state_flags & (1 << 5))) {
        // Bits 0-3 encode the en passant file, bit 4 selects the rank (0 = 3rd rank, 1 = 6th rank).
        int      ep_file   = position->state_flags & 0xF;
        int      ep_rank   = (position->state_flags & (1 << 4)) ? 5 : 2;
        uint64_t ep_square = (uint64_t) (ep_rank * 8 + ep_file);

        // The en passant target square must be one of this pawn's two diagonal capture squares.
        if ((file - 1 >= 0 && ep_square == to_square - 1)
            || (file + 1 <= 7 && ep_square == to_square + 1)) {
            moves[(*move_count)++]
                = BUILD_MOVE(from_square, ep_square, 0, EN_PASSANT_FLAG | CAPTURE_FLAG);
        }
    }
}

void queen_moves(
    Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count) {
    Color opponent      = (to_move == WHITE) ? BLACK : WHITE;

    int   from_rank     = (int) (from_square / 8);
    int   from_file     = (int) (from_square % 8);

    int   rank_steps[8] = { 1, -1, 0, 0, 1, 1, -1, -1 };
    int   file_steps[8] = { 0, 0, 1, -1, 1, -1, -1, 1 };

    for (int dir = 0; dir < 8; dir++) {
        for (int i = 1; i < 8; i++) {
            int rank = from_rank + i * rank_steps[dir];
            int file = from_file + i * file_steps[dir];
            if (rank < 0 || rank > 7 || file < 0 || file > 7) {
                break; // Off the edge of the board
            }

            int to_square = rank * 8 + file;
            if (square_occupied_by(position, to_square) == to_move) {
                break;
            } else if (square_occupied_by(position, to_square) == opponent) {
                moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, 0, CAPTURE_FLAG);
                break;
            } else {
                moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, 0, 0);
            }
        }
    }
}

void rook_moves(
    Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count) {
    Color opponent      = (to_move == WHITE) ? BLACK : WHITE;

    int   from_rank     = (int) (from_square / 8);
    int   from_file     = (int) (from_square % 8);

    int   rank_steps[4] = { 1, -1, 0, 0 };
    int   file_steps[4] = { 0, 0, 1, -1 };

    for (int dir = 0; dir < 4; dir++) {
        for (int i = 1; i < 8; i++) {
            int rank = from_rank + i * rank_steps[dir];
            int file = from_file + i * file_steps[dir];
            if (rank < 0 || rank > 7 || file < 0 || file > 7) {
                break; // Off the edge of the board
            }

            int to_square = rank * 8 + file;
            if (square_occupied_by(position, to_square) == to_move) {
                break;
            } else if (square_occupied_by(position, to_square) == opponent) {
                moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, 0, CAPTURE_FLAG);
                break;
            } else {
                moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, 0, 0);
            }
        }
    }
}

// ===============================
// Helpers
// ===============================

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
