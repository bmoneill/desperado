#include "hash.h"

#include "movement.h"

// Offsets that keep the random numbers for different things apart. The pieces use 0 to 767.
#define CASTLING_INDEX   768
#define EN_PASSANT_INDEX 784
#define BLACK_INDEX      792

// The `index`th output of SplitMix64. This is cheap enough to not need a table of the numbers.
static uint64_t random_number(uint64_t index) {
    uint64_t x = (index + 1) * 0x9E3779B97F4A7C15ULL;
    x          = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x          = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

uint64_t hash_piece(Color color, Piece piece, uint64_t square) {
    return random_number(((uint64_t) color * 6 + (uint64_t) piece) * 64 + square);
}

static bool can_capture_en_passant(const Position* position) {
    if (!(position->state_flags & EN_PASSANT_AVAILABLE_FLAG)) {
        return false;
    }

    // The capturing pawn is next to the one that was pushed two squares
    Color    to_move   = SIDE_TO_MOVE(position);
    int      file      = (int) (position->state_flags & EN_PASSANT_FILE_MASK);
    uint64_t rank      = (to_move == WHITE) ? 4 : 3;
    uint64_t neighbors = 0;
    if (file > 0) {
        neighbors |= 1ULL << (rank * 8 + file - 1);
    }
    if (file < 7) {
        neighbors |= 1ULL << (rank * 8 + file + 1);
    }

    // Only count the capture if it would not leave the king in check. execute_move cannot be used to
    // find out, as it calls back into hashing.
    uint64_t target    = 1ULL << (((to_move == WHITE) ? 5 : 2) * 8 + file);
    uint64_t pushed    = 1ULL << (rank * 8 + file);
    Color    opponent  = (to_move == WHITE) ? BLACK : WHITE;
    uint64_t capturers = BITBOARD(position, to_move, PAWN) & neighbors;
    while (capturers != 0) {
        Position next = *position;
        BITBOARD(&next, to_move, PAWN) ^= (capturers & -capturers) | target;
        BITBOARD(&next, opponent, PAWN) &= ~pushed;
        if (!is_in_check(&next, to_move)) {
            return true;
        }
        capturers &= capturers - 1;
    }
    return false;
}

uint64_t hash_state(const Position* position) {
    // The four castling right bits, as a number from 0 to 15
    uint32_t castling_rights = (position->state_flags / WHITE_KINGSIDE_RIGHT_FLAG) & 0xF;
    uint64_t key             = random_number(CASTLING_INDEX + castling_rights);
    if (can_capture_en_passant(position)) {
        key ^= random_number(EN_PASSANT_INDEX + (position->state_flags & EN_PASSANT_FILE_MASK));
    }
    if (SIDE_TO_MOVE(position) == BLACK) {
        key ^= random_number(BLACK_INDEX);
    }
    return key;
}

uint64_t hash_position(const Position* position) {
    uint64_t key = hash_state(position);
    for (Color color = WHITE; color < VACANT; color++) {
        for (Piece piece = PAWN; piece <= KING; piece++) {
            uint64_t remaining = BITBOARD(position, color, piece);
            while (remaining != 0) {
                key ^= hash_piece(color, piece, (uint64_t) __builtin_ctzll(remaining));
                remaining &= remaining - 1;
            }
        }
    }
    return key;
}
