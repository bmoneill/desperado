#include "unity.h"

#include "movement.h"

#include <string.h>

Position* position;
Position  p;

void      setUp(void) {
    position = &p;
    memset(position, 0, sizeof(Position));
}

void tearDown(void) {}

void test_white_moves_first_in_a_zeroed_position(void) {
    TEST_ASSERT_EQUAL_INT(WHITE, SIDE_TO_MOVE(position));
}

void test_side_to_move_is_independent_of_other_state(void) {
    // En passant and castling state, bits 0-9
    position->state_flags = 0x3FF;
    TEST_ASSERT_EQUAL_INT(WHITE, SIDE_TO_MOVE(position));

    position->state_flags ^= BLACK_TO_MOVE_FLAG;
    TEST_ASSERT_EQUAL_INT(BLACK, SIDE_TO_MOVE(position));
    TEST_ASSERT_EQUAL_HEX32(0x3FF, position->state_flags & ~BLACK_TO_MOVE_FLAG);
}

void test_square_counts_from_a1_along_the_ranks(void) {
    TEST_ASSERT_EQUAL_INT(0, SQUARE('a', 1));
    TEST_ASSERT_EQUAL_INT(7, SQUARE('h', 1));
    TEST_ASSERT_EQUAL_INT(8, SQUARE('a', 2));
    TEST_ASSERT_EQUAL_INT(63, SQUARE('h', 8));
}

void test_macros_accept_any_expression(void) {
    bool     black = true;
    Position positions[2];
    memset(positions, 0, sizeof(positions));

    TEST_ASSERT_EQUAL_INT(62, SQUARE(black ? 'g' : 'b', black ? 8 : 1));
    TEST_ASSERT_EQUAL_INT(20, 2 * SQUARE('a' + 2, 1 + 1));

    BITBOARD(positions + 1, black ? BLACK : WHITE, black ? KING : PAWN) = 1;
    TEST_ASSERT_EQUAL_UINT64(1, positions[1].bitboards[BLACK * 6 + KING]);

    positions[1].state_flags = BLACK_TO_MOVE_FLAG;
    TEST_ASSERT_EQUAL_INT(BLACK, SIDE_TO_MOVE(positions + 1));

    Move move = BUILD_MOVE(52, 40 | 4, black ? QUEEN : 0, black ? PROMOTION_FLAG : 0);
    TEST_ASSERT_EQUAL_HEX32(52 | (44 << 6) | (3 << 12) | PROMOTION_FLAG, move);
}
