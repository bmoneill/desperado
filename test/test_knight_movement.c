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

void test_knight_moves_center_of_board(void) {
    BITBOARD(position, WHITE, KNIGHT) = 1ULL << SQUARE('d', 4);

    Move moves[10];
    int  move_count = 0;

    knight_moves(position, WHITE, SQUARE('d', 4), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(8, move_count);

    int expected_squares[8] = { SQUARE('c', 6), SQUARE('e', 6), SQUARE('b', 5), SQUARE('f', 5),
                                SQUARE('b', 3), SQUARE('f', 3), SQUARE('c', 2), SQUARE('e', 2) };

    for (int i = 0; i < move_count; i++) {
        int to_square = (moves[i] >> 6) & 0x3F;
        TEST_ASSERT_TRUE_MESSAGE(
            to_square == expected_squares[0] || to_square == expected_squares[1]
                || to_square == expected_squares[2] || to_square == expected_squares[3]
                || to_square == expected_squares[4] || to_square == expected_squares[5]
                || to_square == expected_squares[6] || to_square == expected_squares[7],
            "Knight move is not in the expected squares");
    }
}

void test_knight_moves_edge_of_board(void) {
    BITBOARD(position, WHITE, KNIGHT) = 1ULL << SQUARE('a', 5);

    Move moves[10];
    int  move_count = 0;

    knight_moves(position, WHITE, SQUARE('a', 5), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(4, move_count);

    int expected_squares[4] = { SQUARE('b', 7), SQUARE('c', 6), SQUARE('c', 4), SQUARE('b', 3) };

    for (int i = 0; i < move_count; i++) {
        int to_square = (moves[i] >> 6) & 0x3F;
        TEST_ASSERT_TRUE_MESSAGE(
            to_square == expected_squares[0] || to_square == expected_squares[1]
                || to_square == expected_squares[2] || to_square == expected_squares[3],
            "Knight move is not in the expected squares");
    }
}
