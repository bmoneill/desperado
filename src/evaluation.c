#include "evaluation.h"

#include "attacks.h"

// The material values and piece-square tables are those of PeSTO, by Ronald Friederich:
// https://www.chessprogramming.org/PeSTO%27s_Evaluation_Function

// How much each piece counts towards the middlegame, indexed by Piece
static const int PHASE_WEIGHTS[6] = { 0, 1, 1, 2, 4, 0 };

// The phase of the starting position. 0 is a pure endgame.
#define MAX_PHASE 24

// Indexed by Piece
static const int MIDDLEGAME_VALUES[6] = { 82, 337, 365, 477, 1025, 0 };
static const int ENDGAME_VALUES[6]    = { 94, 281, 297, 512, 936, 0 };

// The bonus for each piece on each square, indexed by Piece and then square. The tables are laid out
// as white sees the board, so they start at a8 and not at a1 like the squares of a Position.
// clang-format off
static const int MIDDLEGAME_BONUSES[6][64] = {
    { // Pawn
           0,    0,    0,    0,    0,    0,    0,    0,
          98,  134,   61,   95,   68,  126,   34,  -11,
          -6,    7,   26,   31,   65,   56,   25,  -20,
         -14,   13,    6,   21,   23,   12,   17,  -23,
         -27,   -2,   -5,   12,   17,    6,   10,  -25,
         -26,   -4,   -4,  -10,    3,    3,   33,  -12,
         -35,   -1,  -20,  -23,  -15,   24,   38,  -22,
           0,    0,    0,    0,    0,    0,    0,    0,
    },
    { // Knight
        -167,  -89,  -34,  -49,   61,  -97,  -15, -107,
         -73,  -41,   72,   36,   23,   62,    7,  -17,
         -47,   60,   37,   65,   84,  129,   73,   44,
          -9,   17,   19,   53,   37,   69,   18,   22,
         -13,    4,   16,   13,   28,   19,   21,   -8,
         -23,   -9,   12,   10,   19,   17,   25,  -16,
         -29,  -53,  -12,   -3,   -1,   18,  -14,  -19,
        -105,  -21,  -58,  -33,  -17,  -28,  -19,  -23,
    },
    { // Bishop
         -29,    4,  -82,  -37,  -25,  -42,    7,   -8,
         -26,   16,  -18,  -13,   30,   59,   18,  -47,
         -16,   37,   43,   40,   35,   50,   37,   -2,
          -4,    5,   19,   50,   37,   37,    7,   -2,
          -6,   13,   13,   26,   34,   12,   10,    4,
           0,   15,   15,   15,   14,   27,   18,   10,
           4,   15,   16,    0,    7,   21,   33,    1,
         -33,   -3,  -14,  -21,  -13,  -12,  -39,  -21,
    },
    { // Rook
          32,   42,   32,   51,   63,    9,   31,   43,
          27,   32,   58,   62,   80,   67,   26,   44,
          -5,   19,   26,   36,   17,   45,   61,   16,
         -24,  -11,    7,   26,   24,   35,   -8,  -20,
         -36,  -26,  -12,   -1,    9,   -7,    6,  -23,
         -45,  -25,  -16,  -17,    3,    0,   -5,  -33,
         -44,  -16,  -20,   -9,   -1,   11,   -6,  -71,
         -19,  -13,    1,   17,   16,    7,  -37,  -26,
    },
    { // Queen
         -28,    0,   29,   12,   59,   44,   43,   45,
         -24,  -39,   -5,    1,  -16,   57,   28,   54,
         -13,  -17,    7,    8,   29,   56,   47,   57,
         -27,  -27,  -16,  -16,   -1,   17,   -2,    1,
          -9,  -26,   -9,  -10,   -2,   -4,    3,   -3,
         -14,    2,  -11,   -2,   -5,    2,   14,    5,
         -35,   -8,   11,    2,    8,   15,   -3,    1,
          -1,  -18,   -9,   10,  -15,  -25,  -31,  -50,
    },
    { // King
         -65,   23,   16,  -15,  -56,  -34,    2,   13,
          29,   -1,  -20,   -7,   -8,   -4,  -38,  -29,
          -9,   24,    2,  -16,  -20,    6,   22,  -22,
         -17,  -20,  -12,  -27,  -30,  -25,  -14,  -36,
         -49,   -1,  -27,  -39,  -46,  -44,  -33,  -51,
         -14,  -14,  -22,  -46,  -44,  -30,  -15,  -27,
           1,    7,   -8,  -64,  -43,  -16,    9,    8,
         -15,   36,   12,  -54,    8,  -28,   24,   14,
    },
};

static const int ENDGAME_BONUSES[6][64] = {
    { // Pawn
           0,    0,    0,    0,    0,    0,    0,    0,
         178,  173,  158,  134,  147,  132,  165,  187,
          94,  100,   85,   67,   56,   53,   82,   84,
          32,   24,   13,    5,   -2,    4,   17,   17,
          13,    9,   -3,   -7,   -7,   -8,    3,   -1,
           4,    7,   -6,    1,    0,   -5,   -1,   -8,
          13,    8,    8,   10,   13,    0,    2,   -7,
           0,    0,    0,    0,    0,    0,    0,    0,
    },
    { // Knight
         -58,  -38,  -13,  -28,  -31,  -27,  -63,  -99,
         -25,   -8,  -25,   -2,   -9,  -25,  -24,  -52,
         -24,  -20,   10,    9,   -1,   -9,  -19,  -41,
         -17,    3,   22,   22,   22,   11,    8,  -18,
         -18,   -6,   16,   25,   16,   17,    4,  -18,
         -23,   -3,   -1,   15,   10,   -3,  -20,  -22,
         -42,  -20,  -10,   -5,   -2,  -20,  -23,  -44,
         -29,  -51,  -23,  -15,  -22,  -18,  -50,  -64,
    },
    { // Bishop
         -14,  -21,  -11,   -8,   -7,   -9,  -17,  -24,
          -8,   -4,    7,  -12,   -3,  -13,   -4,  -14,
           2,   -8,    0,   -1,   -2,    6,    0,    4,
          -3,    9,   12,    9,   14,   10,    3,    2,
          -6,    3,   13,   19,    7,   10,   -3,   -9,
         -12,   -3,    8,   10,   13,    3,   -7,  -15,
         -14,  -18,   -7,   -1,    4,   -9,  -15,  -27,
         -23,   -9,  -23,   -5,   -9,  -16,   -5,  -17,
    },
    { // Rook
          13,   10,   18,   15,   12,   12,    8,    5,
          11,   13,   13,   11,   -3,    3,    8,    3,
           7,    7,    7,    5,    4,   -3,   -5,   -3,
           4,    3,   13,    1,    2,    1,   -1,    2,
           3,    5,    8,    4,   -5,   -6,   -8,  -11,
          -4,    0,   -5,   -1,   -7,  -12,   -8,  -16,
          -6,   -6,    0,    2,   -9,   -9,  -11,   -3,
          -9,    2,    3,   -1,   -5,  -13,    4,  -20,
    },
    { // Queen
          -9,   22,   22,   27,   27,   19,   10,   20,
         -17,   20,   32,   41,   58,   25,   30,    0,
         -20,    6,    9,   49,   47,   35,   19,    9,
           3,   22,   24,   45,   57,   40,   57,   36,
         -18,   28,   19,   47,   31,   34,   39,   23,
         -16,  -27,   15,    6,    9,   17,   10,    5,
         -22,  -23,  -30,  -16,  -16,  -23,  -36,  -32,
         -33,  -28,  -22,  -43,   -5,  -32,  -20,  -41,
    },
    { // King
         -74,  -35,  -18,  -18,  -11,   15,    4,  -17,
         -12,   17,   14,   17,   17,   38,   23,   11,
          10,   17,   23,   15,   20,   45,   44,   13,
          -8,   22,   24,   27,   26,   33,   26,    3,
         -18,   -4,   21,   24,   27,   23,    9,  -11,
         -19,   -3,   11,   21,   23,   16,    7,   -9,
         -27,  -11,    4,   13,   14,    4,   -5,  -17,
         -53,  -34,  -21,  -11,  -28,  -14,  -24,  -43,
    },
};
// clang-format on

// Everything below is on top of the tables, in centipawns. Unlike those, the values are guesses that
// were only tested as a whole.

// A score for the middlegame and one for the endgame
typedef struct {
    int middlegame;
    int endgame;
} Score;

static const Score BISHOP_PAIR    = { 25, 45 };
static const Score ISOLATED_PAWN  = { -8, -10 };
static const Score DOUBLED_PAWN   = { -5, -15 };
static const Score OPEN_FILE_ROOK = { 20, 8 }; // No pawns on the file
static const Score HALF_OPEN_ROOK = { 10, 5 }; // No pawns of its own color
static const Score SHIELDING_PAWN = { 10, 0 }; // Right in front of the king
static const Score FAR_SHIELDING  = { 5, 0 }; // One square further

// Indexed by how many ranks the pawn has advanced from its own back rank
static const Score PASSED_PAWN[8]
    = { { 0, 0 }, { 0, 5 }, { 0, 8 }, { 5, 18 }, { 12, 35 }, { 25, 55 }, { 40, 60 }, { 0, 0 } };

// For each square a piece can safely go to, more or less than the usual number. Indexed by Piece.
static const Score MOBILITY[6] = { { 0, 0 }, { 4, 4 }, { 4, 4 }, { 2, 4 }, { 1, 2 }, { 0, 0 } };
static const int   USUAL_MOBILITY[6] = { 0, 4, 6, 7, 13, 0 };

// How dangerous it is when a piece attacks a square next to the king. Indexed by Piece.
static const int KING_ATTACK_WEIGHTS[6] = { 0, 2, 2, 3, 5, 0 };
#define MAX_KING_DANGER 300

#define A_FILE 0x0101010101010101ULL
#define H_FILE 0x8080808080808080ULL

static void add_score(Score* total, Score score, int count) {
    total->middlegame += score.middlegame * count;
    total->endgame += score.endgame * count;
}

// The files next to that of every square in `squares`, on the same rank
static uint64_t neighbors(uint64_t squares) {
    return ((squares & ~A_FILE) >> 1) | ((squares & ~H_FILE) << 1);
}

// The squares in front of those in `squares`, as `color` sees it
static uint64_t in_front(Color color, uint64_t squares) {
    return color == WHITE ? squares << 8 : squares >> 8;
}

// The squares in front of those in `squares`, up to the end of the board
static uint64_t all_in_front(Color color, uint64_t squares) {
    uint64_t filled = in_front(color, squares);
    for (int i = 0; i < 6; i++) {
        filled |= in_front(color, filled);
    }
    return filled;
}

static Score evaluate_pawns(const Position* position, Color color) {
    Score    total     = { 0, 0 };
    Color    opponent  = (color == WHITE) ? BLACK : WHITE;
    uint64_t pawns     = BITBOARD(position, color, PAWN);
    uint64_t enemies   = BITBOARD(position, opponent, PAWN);
    uint64_t remaining = pawns;

    while (remaining != 0) {
        int      square = __builtin_ctzll(remaining);
        uint64_t pawn   = 1ULL << square;
        uint64_t file   = A_FILE << (square % 8);
        uint64_t path   = all_in_front(color, pawn);
        remaining &= remaining - 1;

        if ((pawns & neighbors(file)) == 0) {
            add_score(&total, ISOLATED_PAWN, 1);
        }
        if (pawns & path) {
            add_score(&total, DOUBLED_PAWN, 1);
        } else if ((enemies & (path | neighbors(path))) == 0) {
            int rank = color == WHITE ? square / 8 : 7 - square / 8;
            add_score(&total, PASSED_PAWN[rank], 1);
        }
    }
    return total;
}

// Mobility, attacks on the enemy king, and what is specific to each piece except pawns
static Score evaluate_pieces(const Position* position, Color color) {
    Score    total    = { 0, 0 };
    Color    opponent = (color == WHITE) ? BLACK : WHITE;
    uint64_t own      = 0;
    uint64_t enemies  = 0;
    for (Piece piece = PAWN; piece <= KING; piece++) {
        own |= BITBOARD(position, color, piece);
        enemies |= BITBOARD(position, opponent, piece);
    }

    uint64_t own_pawns   = BITBOARD(position, color, PAWN);
    uint64_t enemy_pawns = BITBOARD(position, opponent, PAWN);
    uint64_t occupied    = own | enemies;
    uint64_t safe        = ~(own | in_front(opponent, neighbors(enemy_pawns)));

    uint64_t enemy_king  = BITBOARD(position, opponent, KING);
    uint64_t king_zone   = 0;
    if (enemy_king != 0) {
        king_zone = king_attacks((uint64_t) __builtin_ctzll(enemy_king)) | enemy_king;
    }
    int attackers = 0;
    int danger    = 0;

    for (Piece piece = KNIGHT; piece <= QUEEN; piece++) {
        uint64_t remaining = BITBOARD(position, color, piece);
        while (remaining != 0) {
            uint64_t square  = (uint64_t) __builtin_ctzll(remaining);
            uint64_t attacks = 0;
            remaining &= remaining - 1;

            if (piece == KNIGHT) {
                attacks = knight_attacks(square);
            }
            if (piece == BISHOP || piece == QUEEN) {
                attacks |= bishop_attacks(square, occupied);
            }
            if (piece == ROOK || piece == QUEEN) {
                attacks |= rook_attacks(square, occupied);
            }

            add_score(&total,
                      MOBILITY[piece],
                      __builtin_popcountll(attacks & safe) - USUAL_MOBILITY[piece]);
            if (attacks & king_zone) {
                attackers++;
                danger += KING_ATTACK_WEIGHTS[piece] * __builtin_popcountll(attacks & king_zone);
            }
            if (piece == ROOK && (own_pawns & (A_FILE << (square % 8))) == 0) {
                bool open = (enemy_pawns & (A_FILE << (square % 8))) == 0;
                add_score(&total, open ? OPEN_FILE_ROOK : HALF_OPEN_ROOK, 1);
            }
        }
    }

    if (attackers >= 2) { // One piece does not get far alone
        danger = danger * danger / 4;
        total.middlegame += danger < MAX_KING_DANGER ? danger : MAX_KING_DANGER;
    }
    if (__builtin_popcountll(BITBOARD(position, color, BISHOP)) >= 2) {
        add_score(&total, BISHOP_PAIR, 1);
    }

    uint64_t shield = in_front(color, BITBOARD(position, color, KING));
    shield |= neighbors(shield);
    add_score(&total, SHIELDING_PAWN, __builtin_popcountll(own_pawns & shield));
    add_score(&total, FAR_SHIELDING, __builtin_popcountll(own_pawns & in_front(color, shield)));
    return total;
}

int evaluate(const Position* position) {
    // Both scores are from white's perspective
    int middlegame = 0;
    int endgame    = 0;
    int phase      = 0;

    for (Color color = WHITE; color < VACANT; color++) {
        int sign = (color == WHITE) ? 1 : -1;
        // Flips a square's rank, to look it up in the tables from white's side of the board. The
        // tables already start at black's side, so black's squares are used as they are.
        int flip = (color == WHITE) ? 56 : 0;

        for (Piece piece = PAWN; piece <= KING; piece++) {
            uint64_t remaining = BITBOARD(position, color, piece);
            while (remaining != 0) {
                int square = __builtin_ctzll(remaining) ^ flip;
                remaining &= remaining - 1; // Clear the lowest set bit

                middlegame += sign * (MIDDLEGAME_VALUES[piece] + MIDDLEGAME_BONUSES[piece][square]);
                endgame += sign * (ENDGAME_VALUES[piece] + ENDGAME_BONUSES[piece][square]);
                phase += PHASE_WEIGHTS[piece];
            }
        }

        Score pawns  = evaluate_pawns(position, color);
        Score pieces = evaluate_pieces(position, color);
        middlegame += sign * (pawns.middlegame + pieces.middlegame);
        endgame += sign * (pawns.endgame + pieces.endgame);
    }

    if (phase > MAX_PHASE) { // Possible after promotions
        phase = MAX_PHASE;
    }

    // Division rounds towards zero, so mirrored positions get the same score. A shift would not.
    int score = (middlegame * phase + endgame * (MAX_PHASE - phase)) / MAX_PHASE;
    return (SIDE_TO_MOVE(position) == WHITE) ? score : -score;
}
