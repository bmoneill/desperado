#include "unity.h"

#include "movement.h"
#include "util.c"

#include <string.h>

Position* position;
Position  p;

void      setUp(void) {
    position = &p;
    memset(position, 0, sizeof(Position));
}

void tearDown(void) {}

void test_bishop_moves_center_of_board(void) {
    BITBOARD(position, WHITE, BISHOP) = 1ULL << SQUARE('d', 4);

    Move moves[16];
    int  move_count = 0;

    bishop_moves(position, WHITE, SQUARE('d', 4), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(13, move_count);

    int expected_squares[13]
        = { SQUARE('c', 5), SQUARE('b', 6), SQUARE('a', 7), SQUARE('e', 5), SQUARE('f', 6),
            SQUARE('g', 7), SQUARE('h', 8), SQUARE('c', 3), SQUARE('b', 2), SQUARE('a', 1),
            SQUARE('e', 3), SQUARE('f', 2), SQUARE('g', 1) };

    for (int i = 0; i < move_count; i++) {
        int to_square   = (moves[i] >> 6) & 0x3F;
        int is_expected = in_arr(expected_squares, 13, to_square);
        {
            TEST_ASSERT_EQUAL_INT_MESSAGE(1,
                                          is_expected,
                                          "Knight move is not in the expected squares");
        }
    }
}
