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
