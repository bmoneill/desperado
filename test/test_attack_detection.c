#include "unity.h"

#include "movement.h"

#include <string.h>

Position* position;
Position  p;

void      setUp(void) {
    position = &p;
    memset(position, 0, sizeof(Position));
}

void        tearDown(void) {}

static void put(Color color, Piece piece, uint64_t square) {
    BITBOARD(position, color, piece) |= 1ULL << square;
}

void test_every_piece_is_visible_on_the_board(void) {
    for (int color = WHITE; color <= BLACK; color++) {
        for (int piece = PAWN; piece <= KING; piece++) {
            setUp();
            put((Color) color, (Piece) piece, SQUARE('e', 4));
            TEST_ASSERT_EQUAL_INT(color, square_occupied_by(position, SQUARE('e', 4)));
            TEST_ASSERT_EQUAL_INT(piece, piece_at(position, SQUARE('e', 4), (Color) color));
            TEST_ASSERT_FALSE(is_square_empty(position, SQUARE('e', 4)));
            TEST_ASSERT_TRUE(is_square_empty(position, SQUARE('e', 5)));
        }
    }
}

void test_each_piece_type_attacks_square(void) {
    put(WHITE, PAWN, SQUARE('d', 3));
    TEST_ASSERT_EQUAL_INT(1, is_square_attacked(position, WHITE, SQUARE('e', 4)));
    put(WHITE, KNIGHT, SQUARE('f', 6));
    TEST_ASSERT_EQUAL_INT(2, is_square_attacked(position, WHITE, SQUARE('e', 4)));
    put(WHITE, BISHOP, SQUARE('b', 7));
    TEST_ASSERT_EQUAL_INT(3, is_square_attacked(position, WHITE, SQUARE('e', 4)));
    put(WHITE, ROOK, SQUARE('e', 8));
    TEST_ASSERT_EQUAL_INT(4, is_square_attacked(position, WHITE, SQUARE('e', 4)));
    put(WHITE, QUEEN, SQUARE('a', 4));
    TEST_ASSERT_EQUAL_INT(5, is_square_attacked(position, WHITE, SQUARE('e', 4)));
    put(WHITE, KING, SQUARE('f', 3));
    TEST_ASSERT_EQUAL_INT(6, is_square_attacked(position, WHITE, SQUARE('e', 4)));

    TEST_ASSERT_EQUAL_INT(0, is_square_attacked(position, BLACK, SQUARE('e', 4)));
}

void test_pawns_only_attack_forward(void) {
    put(WHITE, PAWN, SQUARE('d', 5));
    put(BLACK, PAWN, SQUARE('d', 3));
    TEST_ASSERT_EQUAL_INT(0, is_square_attacked(position, WHITE, SQUARE('e', 4)));
    TEST_ASSERT_EQUAL_INT(0, is_square_attacked(position, BLACK, SQUARE('e', 4)));
    TEST_ASSERT_EQUAL_INT(1, is_square_attacked(position, WHITE, SQUARE('e', 6)));
    TEST_ASSERT_EQUAL_INT(1, is_square_attacked(position, BLACK, SQUARE('e', 2)));
}

void test_king_blocks_sliding_attack(void) {
    put(BLACK, ROOK, SQUARE('a', 4));
    put(WHITE, KING, SQUARE('c', 4));
    TEST_ASSERT_EQUAL_INT(1, is_square_attacked(position, BLACK, SQUARE('c', 4)));
    TEST_ASSERT_EQUAL_INT(0, is_square_attacked(position, BLACK, SQUARE('e', 4)));
}

void test_in_check_from_opponent(void) {
    put(WHITE, KING, SQUARE('e', 1));
    put(BLACK, KING, SQUARE('g', 8));
    put(BLACK, ROOK, SQUARE('e', 8));
    TEST_ASSERT_TRUE(is_in_check(position, WHITE));
    TEST_ASSERT_FALSE(is_in_check(position, BLACK));
}

void test_in_check_black_king_on_last_square(void) {
    put(BLACK, KING, SQUARE('h', 8));
    put(WHITE, BISHOP, SQUARE('a', 1));
    TEST_ASSERT_TRUE(is_in_check(position, BLACK));
}

void test_not_in_check_when_attack_is_blocked(void) {
    put(WHITE, KING, SQUARE('e', 1));
    put(WHITE, PAWN, SQUARE('e', 2));
    put(BLACK, ROOK, SQUARE('e', 8));
    TEST_ASSERT_FALSE(is_in_check(position, WHITE));
}

void test_not_in_check_from_own_pieces(void) {
    put(WHITE, KING, SQUARE('e', 1));
    put(WHITE, ROOK, SQUARE('a', 8));
    put(WHITE, ROOK, SQUARE('e', 8));
    TEST_ASSERT_FALSE(is_in_check(position, WHITE));
}

void test_not_in_check_without_a_king(void) {
    put(BLACK, ROOK, SQUARE('a', 8));
    TEST_ASSERT_FALSE(is_in_check(position, WHITE));
}
