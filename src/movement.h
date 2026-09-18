#ifndef DESPERADO_MOVEMENT_H
#define DESPERADO_MOVEMENT_H

#include "position.h"

#include <stdbool.h>

Move* generate_legal_moves(Position* position, Color to_move, int* move_count);

// Generate all potential moves for a given piece at a given square,
// ignores checks and pins, but considers captures and promotions
void pawn_moves(
    Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count);
void knight_moves(
    Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count);
void bishop_moves(
    Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count);
void rook_moves(
    Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count);
void queen_moves(
    Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count);
void king_moves(
    Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count);

Position* execute_move(Position* position, Move move);

// Considers castling rights and whether the king is in or moves through check to castle
bool  can_castle(Position* position, Color to_move, bool kingside);

bool  is_square_attacked(Position* position, Color to_move, uint64_t square);
bool  is_in_check(Position* position, Color to_move);
bool  is_checkmate(Position* position, Color to_move);
bool  is_square_empty(Position* position, uint64_t square);

Color square_occupied_by(Position* position, uint64_t square);
Piece piece_at(Position* position, uint64_t square, Color color);

#endif
