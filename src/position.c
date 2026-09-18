#include "position.h"

#define SQUARE_EMPTY(position, square)                                                             \
    (((((position)->white_pawns | (position)->white_knights | (position)->white_bishops            \
        | (position)->white_rooks | (position)->white_queens | (position)->white_king              \
        | (position)->black_pawns | (position)->black_knights | (position)->black_bishops          \
        | (position)->black_rooks | (position)->black_queens | (position)->black_king))            \
      & (1ULL << (square)))                                                                        \
     == 0)

#define SQUARE_OCCUPIED_BY(position, square, color)                                                \
    (((color) == WHITE)                                                                            \
         ? ((((position)->white_pawns | (position)->white_knights | (position)->white_bishops      \
              | (position)->white_rooks | (position)->white_queens | (position)->white_king))      \
            & (1ULL << (square)))                                                                  \
         : ((((position)->black_pawns | (position)->black_knights | (position)->black_bishops      \
              | (position)->black_rooks | (position)->black_queens | (position)->black_king))      \
            & (1ULL << (square))))

#define WHITE_PIECE_AT(position, square)                                                           \
    (((position)->white_pawns & (1ULL << (square)))     ? PAWN                                     \
     : ((position)->white_knights & (1ULL << (square))) ? KNIGHT                                   \
     : ((position)->white_bishops & (1ULL << (square))) ? BISHOP                                   \
     : ((position)->white_rooks & (1ULL << (square)))   ? ROOK                                     \
     : ((position)->white_queens & (1ULL << (square)))  ? QUEEN                                    \
     : ((position)->white_king & (1ULL << (square)))    ? KING                                     \
                                                        : -1)
#define BLACK_PIECE_AT(position, square)                                                           \
    (((position)->black_pawns & (1ULL << (square)))     ? PAWN                                     \
     : ((position)->black_knights & (1ULL << (square))) ? KNIGHT                                   \
     : ((position)->black_bishops & (1ULL << (square))) ? BISHOP                                   \
     : ((position)->black_rooks & (1ULL << (square)))   ? ROOK                                     \
     : ((position)->black_queens & (1ULL << (square)))  ? QUEEN                                    \
     : ((position)->black_king & (1ULL << (square)))    ? KING                                     \
                                                        : -1)

// Assumes square is occupied
#define PIECE_AT(position, square)                                                                 \
    ((SQUARE_OCCUPIED_BY(position, square, WHITE)) ? WHITE_PIECE_AT(position, square)              \
                                                   : BLACK_PIECE_AT(position, square))

Move* generate_legal_moves(Position* position, Color to_move) {
    Move* moves = malloc(sizeof(Move) * 256); // Maximum of 256 legal moves

    for (int i = 0; i < 64; i++) {
        uint64_t from_square = i;
        if (SQUARE_EMPTY(position, from_square)
            || !SQUARE_OCCUPIED_BY(position, from_square, to_move)) {
            continue;
        }

        Piece piece = PIECE_AT(position, from_square);

        switch (piece) {}
    }
}

Move* generate_pawn_moves(Position* position, Color to_move) {
    Move*    moves      = malloc(sizeof(Move) * 16); // Maximum of 16 pawn moves
    int      move_count = 0;

    uint64_t pawns      = (to_move == WHITE) ? position->white_pawns : position->black_pawns;
    for (int i = 0; i < 64; i++) {
        if (pawns & (1ULL << i)) {
            if (to_move == WHITE && i < 56) {
                // Move forward one square
            }
        }
    }
}
