#include "unity.h"

#include "attacks.h"

void setUp(void) {}

void tearDown(void) {}

// Walks along the rays square by square, to compare with the tables
static uint64_t slide(int square, uint64_t occupied, int first_dir) {
    // Rook directions, then bishop directions
    const int rank_steps[8] = { 1, -1, 0, 0, 1, 1, -1, -1 };
    const int file_steps[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };

    uint64_t  attacks       = 0;
    for (int dir = first_dir; dir < first_dir + 4; dir++) {
        int rank = square / 8 + rank_steps[dir];
        int file = square % 8 + file_steps[dir];
        while (rank >= 0 && rank <= 7 && file >= 0 && file <= 7) {
            uint64_t target = 1ULL << (rank * 8 + file);
            attacks |= target;
            if (occupied & target) {
                break;
            }
            rank += rank_steps[dir];
            file += file_steps[dir];
        }
    }
    return attacks;
}

void test_slider_attacks_match_walking_the_rays(void) {
    uint64_t occupied = 0x123456789ABCDEFULL;
    for (int i = 0; i < 20000; i++) {
        // Xorshift, so that the boards are the same on every run
        occupied ^= occupied << 13;
        occupied ^= occupied >> 7;
        occupied ^= occupied << 17;
        uint64_t board = (i % 2 == 0) ? occupied : occupied & (occupied >> 20);
        for (int square = 0; square < 64; square++) {
            uint64_t rook   = rook_attacks((uint64_t) square, board);
            uint64_t bishop = bishop_attacks((uint64_t) square, board);
            // Unity's assertions are slow, so only use them on failure
            if (rook != slide(square, board, 0) || bishop != slide(square, board, 4)) {
                TEST_ASSERT_EQUAL_HEX64(slide(square, board, 0), rook);
                TEST_ASSERT_EQUAL_HEX64(slide(square, board, 4), bishop);
            }
        }
    }
}

void test_attacks_do_not_wrap_around_the_board(void) {
    TEST_ASSERT_EQUAL_HEX64((1ULL << SQUARE('b', 3)) | (1ULL << SQUARE('c', 2)),
                            knight_attacks(SQUARE('a', 1)));
    TEST_ASSERT_EQUAL_HEX64((1ULL << SQUARE('g', 8)) | (1ULL << SQUARE('g', 7))
                                | (1ULL << SQUARE('h', 7)),
                            king_attacks(SQUARE('h', 8)));
    TEST_ASSERT_EQUAL_HEX64(1ULL << SQUARE('b', 3), pawn_attacks(WHITE, SQUARE('a', 2)));
    TEST_ASSERT_EQUAL_HEX64(1ULL << SQUARE('g', 6), pawn_attacks(BLACK, SQUARE('h', 7)));
}
