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

void test_queen_moves_center_of_board(void) {
    BITBOARD(position, WHITE, QUEEN) = 1ULL << SQUARE('d', 4);

    Move moves[32];
    int  move_count = 0;

    queen_moves(position, WHITE, SQUARE('d', 4), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(27, move_count);

    int expected_squares[27] = { // Straight (rook-like)
                                 SQUARE('d', 1),
                                 SQUARE('d', 2),
                                 SQUARE('d', 3),
                                 SQUARE('d', 5),
                                 SQUARE('d', 6),
                                 SQUARE('d', 7),
                                 SQUARE('d', 8),
                                 SQUARE('a', 4),
                                 SQUARE('b', 4),
                                 SQUARE('c', 4),
                                 SQUARE('e', 4),
                                 SQUARE('f', 4),
                                 SQUARE('g', 4),
                                 SQUARE('h', 4),
                                 // Diagonal (bishop-like)
                                 SQUARE('c', 5),
                                 SQUARE('b', 6),
                                 SQUARE('a', 7),
                                 SQUARE('e', 5),
                                 SQUARE('f', 6),
                                 SQUARE('g', 7),
                                 SQUARE('h', 8),
                                 SQUARE('c', 3),
                                 SQUARE('b', 2),
                                 SQUARE('a', 1),
                                 SQUARE('e', 3),
                                 SQUARE('f', 2),
                                 SQUARE('g', 1)
    };

    for (int i = 0; i < move_count; i++) {
        int to_square   = (moves[i] >> 6) & 0x3F;
        int is_expected = in_arr(expected_squares, 27, to_square);
        TEST_ASSERT_EQUAL_INT_MESSAGE(1, is_expected, "Queen move is not in the expected squares");
    }
}

void test_queen_moves_edge_of_board(void) {
    BITBOARD(position, WHITE, QUEEN) = 1ULL << SQUARE('a', 1);

    Move moves[32];
    int  move_count = 0;

    queen_moves(position, WHITE, SQUARE('a', 1), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(21, move_count);

    int expected_squares[21] = { // Straight (rook-like)
                                 SQUARE('a', 2),
                                 SQUARE('a', 3),
                                 SQUARE('a', 4),
                                 SQUARE('a', 5),
                                 SQUARE('a', 6),
                                 SQUARE('a', 7),
                                 SQUARE('a', 8),
                                 SQUARE('b', 1),
                                 SQUARE('c', 1),
                                 SQUARE('d', 1),
                                 SQUARE('e', 1),
                                 SQUARE('f', 1),
                                 SQUARE('g', 1),
                                 SQUARE('h', 1),
                                 // Diagonal (bishop-like)
                                 SQUARE('b', 2),
                                 SQUARE('c', 3),
                                 SQUARE('d', 4),
                                 SQUARE('e', 5),
                                 SQUARE('f', 6),
                                 SQUARE('g', 7),
                                 SQUARE('h', 8)
    };

    for (int i = 0; i < move_count; i++) {
        int to_square   = (moves[i] >> 6) & 0x3F;
        int is_expected = in_arr(expected_squares, 21, to_square);
        TEST_ASSERT_EQUAL_INT_MESSAGE(1, is_expected, "Queen move is not in the expected squares");
    }
}

void test_queen_moves_blocked_by_own_piece(void) {
    BITBOARD(position, WHITE, QUEEN) = 1ULL << SQUARE('d', 4);
    BITBOARD(position, WHITE, PAWN)  = 1ULL << SQUARE('d', 6);
    BITBOARD(position, WHITE, PAWN) |= 1ULL << SQUARE('f', 6);

    Move moves[32];
    int  move_count = 0;

    queen_moves(position, WHITE, SQUARE('d', 4), moves, &move_count);

    for (int i = 0; i < move_count; i++) {
        int to_square = (moves[i] >> 6) & 0x3F;
        TEST_ASSERT_NOT_EQUAL_INT_MESSAGE(SQUARE('d', 6),
                                          to_square,
                                          "Queen should not move onto its own piece");
        TEST_ASSERT_NOT_EQUAL_INT_MESSAGE(SQUARE('d', 7),
                                          to_square,
                                          "Queen should not move past its own piece");
        TEST_ASSERT_NOT_EQUAL_INT_MESSAGE(SQUARE('d', 8),
                                          to_square,
                                          "Queen should not move past its own piece");
        TEST_ASSERT_NOT_EQUAL_INT_MESSAGE(SQUARE('f', 6),
                                          to_square,
                                          "Queen should not move onto its own piece");
        TEST_ASSERT_NOT_EQUAL_INT_MESSAGE(SQUARE('g', 7),
                                          to_square,
                                          "Queen should not move past its own piece");
        TEST_ASSERT_NOT_EQUAL_INT_MESSAGE(SQUARE('h', 8),
                                          to_square,
                                          "Queen should not move past its own piece");
    }
}

void test_queen_moves_captures_opponent_piece(void) {
    BITBOARD(position, WHITE, QUEEN) = 1ULL << SQUARE('d', 4);
    BITBOARD(position, BLACK, PAWN)  = 1ULL << SQUARE('d', 6);

    Move moves[32];
    int  move_count = 0;

    queen_moves(position, WHITE, SQUARE('d', 4), moves, &move_count);

    int capture_found = 0;
    for (int i = 0; i < move_count; i++) {
        int to_square = (moves[i] >> 6) & 0x3F;
        if (to_square == SQUARE('d', 6)) {
            TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(SQUARE('d', 4), SQUARE('d', 6), 0, CAPTURE_FLAG),
                                     moves[i]);
            capture_found = 1;
        }

        TEST_ASSERT_NOT_EQUAL_INT_MESSAGE(SQUARE('d', 7),
                                          to_square,
                                          "Queen should not move past a captured piece");
        TEST_ASSERT_NOT_EQUAL_INT_MESSAGE(SQUARE('d', 8),
                                          to_square,
                                          "Queen should not move past a captured piece");
    }
    TEST_ASSERT_TRUE_MESSAGE(capture_found, "Expected a capture move onto the blocking piece");
}
