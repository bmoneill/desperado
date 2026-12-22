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

void test_pawn_first_push_valid_no_promotion(void) {
    BITBOARD(position, WHITE, PAWN) = 1ULL << SQUARE('a', 2);
    BITBOARD(position, BLACK, PAWN) = 1ULL << SQUARE('a', 7);

    Move moves[10];
    int  move_count = 0;

    int  a[8]       = { 0,
                        SQUARE('a', 1),
                        SQUARE('a', 2),
                        SQUARE('a', 3),
                        SQUARE('a', 4),
                        SQUARE('a', 5),
                        SQUARE('a', 6),
                        SQUARE('a', 7) };

    pawn_moves(position, WHITE, 8, moves, &move_count);
    TEST_ASSERT_EQUAL_INT(2, move_count);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(a[2], a[3], 0, 0), moves[0]);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(a[2], a[4], 0, DOUBLE_PAWN_PUSH_FLAG), moves[1]);

    move_count = 0;
    pawn_moves(position, BLACK, 48, moves, &move_count);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(a[7], a[6], 0, 0), moves[0]);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(a[7], a[5], 0, DOUBLE_PAWN_PUSH_FLAG), moves[1]);
}

void test_pawn_first_push_blocked_white(void) {
    BITBOARD(position, WHITE, PAWN) = 1ULL << SQUARE('a', 2);
    BITBOARD(position, BLACK, PAWN) = 1ULL << SQUARE('a', 3);

    Move moves[10];
    int  move_count = 0;

    pawn_moves(position, WHITE, SQUARE('a', 2), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(0, move_count);
}

void test_pawn_first_push_blocked_black(void) {
    BITBOARD(position, BLACK, PAWN) = 1ULL << SQUARE('a', 7);
    BITBOARD(position, WHITE, PAWN) = 1ULL << SQUARE('a', 6);

    Move moves[10];
    int  move_count = 0;

    pawn_moves(position, BLACK, SQUARE('a', 7), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(0, move_count);
}

void test_pawn_first_push_blocked_double_white(void) {
    BITBOARD(position, WHITE, PAWN) = 1ULL << SQUARE('a', 2);
    BITBOARD(position, BLACK, PAWN) = 1ULL << SQUARE('a', 4);

    Move moves[10];
    int  move_count = 0;

    pawn_moves(position, WHITE, SQUARE('a', 2), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(1, move_count);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(SQUARE('a', 2), SQUARE('a', 3), 0, 0), moves[0]);
}

void test_pawn_first_push_blocked_double_black(void) {
    BITBOARD(position, BLACK, PAWN) = 1ULL << SQUARE('a', 7);
    BITBOARD(position, WHITE, PAWN) = 1ULL << SQUARE('a', 5);

    Move moves[10];
    int  move_count = 0;

    pawn_moves(position, BLACK, SQUARE('a', 7), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(1, move_count);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(SQUARE('a', 7), SQUARE('a', 6), 0, 0), moves[0]);
}

void test_pawn_single_push_valid_no_promotion(void) {
    BITBOARD(position, WHITE, PAWN) = 1ULL << SQUARE('a', 3);
    BITBOARD(position, BLACK, PAWN) = 1ULL << SQUARE('a', 6);

    Move moves[10];
    int  move_count = 0;

    pawn_moves(position, WHITE, SQUARE('a', 3), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(1, move_count);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(SQUARE('a', 3), SQUARE('a', 4), 0, 0), moves[0]);

    move_count = 0;
    pawn_moves(position, BLACK, SQUARE('a', 6), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(1, move_count);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(SQUARE('a', 6), SQUARE('a', 5), 0, 0), moves[0]);
}

void test_pawn_single_push_blocked_white(void) {
    BITBOARD(position, WHITE, PAWN) = 1ULL << SQUARE('a', 3);
    BITBOARD(position, BLACK, PAWN) = 1ULL << SQUARE('a', 4);

    Move moves[10];
    int  move_count = 0;

    pawn_moves(position, WHITE, SQUARE('a', 3), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(0, move_count);
}

void test_pawn_single_push_blocked_black(void) {
    BITBOARD(position, BLACK, PAWN) = 1ULL << SQUARE('a', 6);
    BITBOARD(position, WHITE, PAWN) = 1ULL << SQUARE('a', 5);

    Move moves[10];
    int  move_count = 0;

    pawn_moves(position, BLACK, SQUARE('a', 6), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(0, move_count);
}

void test_pawn_capture_valid_no_promotion_white(void) {
    BITBOARD(position, WHITE, PAWN) = 1ULL << SQUARE('b', 5);
    BITBOARD(position, BLACK, PAWN) = 1ULL << SQUARE('a', 6);
    BITBOARD(position, BLACK, PAWN) |= 1ULL << SQUARE('b', 6); // Block the forward move

    Move moves[10];
    int  move_count = 0;

    pawn_moves(position, WHITE, SQUARE('b', 5), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(1, move_count);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(SQUARE('b', 5), SQUARE('a', 6), 0, CAPTURE_FLAG), moves[0]);
}

void test_pawn_capture_valid_no_promotion_black(void) {
    BITBOARD(position, BLACK, PAWN) = 1ULL << SQUARE('b', 5);
    BITBOARD(position, WHITE, PAWN) = 1ULL << SQUARE('a', 4);
    BITBOARD(position, WHITE, PAWN) |= 1ULL << SQUARE('b', 4); // Block the forward move

    Move moves[10];
    int  move_count = 0;

    pawn_moves(position, BLACK, SQUARE('b', 5), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(1, move_count);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(SQUARE('b', 5), SQUARE('a', 4), 0, CAPTURE_FLAG), moves[0]);
}

void test_pawn_promotion_white(void) {
    BITBOARD(position, WHITE, PAWN) = 1ULL << SQUARE('a', 7);

    Move moves[10];
    int  move_count = 0;

    pawn_moves(position, WHITE, SQUARE('a', 7), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(4, move_count);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(SQUARE('a', 7), SQUARE('a', 8), KNIGHT, PROMOTION_FLAG),
                             moves[0]);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(SQUARE('a', 7), SQUARE('a', 8), BISHOP, PROMOTION_FLAG),
                             moves[1]);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(SQUARE('a', 7), SQUARE('a', 8), ROOK, PROMOTION_FLAG),
                             moves[2]);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(SQUARE('a', 7), SQUARE('a', 8), QUEEN, PROMOTION_FLAG),
                             moves[3]);
}

void test_pawn_promotion_black(void) {
    BITBOARD(position, BLACK, PAWN) = 1ULL << SQUARE('a', 2);

    Move moves[10];
    int  move_count = 0;

    pawn_moves(position, BLACK, SQUARE('a', 2), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(4, move_count);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(SQUARE('a', 2), SQUARE('a', 1), KNIGHT, PROMOTION_FLAG),
                             moves[0]);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(SQUARE('a', 2), SQUARE('a', 1), BISHOP, PROMOTION_FLAG),
                             moves[1]);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(SQUARE('a', 2), SQUARE('a', 1), ROOK, PROMOTION_FLAG),
                             moves[2]);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(SQUARE('a', 2), SQUARE('a', 1), QUEEN, PROMOTION_FLAG),
                             moves[3]);
}

void test_pawn_capture_promotion_white(void) {
    BITBOARD(position, WHITE, PAWN)   = 1ULL << SQUARE('b', 7);
    BITBOARD(position, BLACK, PAWN)   = 1ULL << SQUARE('a', 8);
    BITBOARD(position, BLACK, KNIGHT) = 1ULL << SQUARE('b', 8); // Block the forward move

    Move moves[10];
    int  move_count = 0;

    pawn_moves(position, WHITE, SQUARE('b', 7), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(4, move_count);
    TEST_ASSERT_EQUAL_UINT32(
        BUILD_MOVE(SQUARE('b', 7), SQUARE('a', 8), KNIGHT, PROMOTION_FLAG | CAPTURE_FLAG),
        moves[0]);
    TEST_ASSERT_EQUAL_UINT32(
        BUILD_MOVE(SQUARE('b', 7), SQUARE('a', 8), BISHOP, PROMOTION_FLAG | CAPTURE_FLAG),
        moves[1]);
    TEST_ASSERT_EQUAL_UINT32(
        BUILD_MOVE(SQUARE('b', 7), SQUARE('a', 8), ROOK, PROMOTION_FLAG | CAPTURE_FLAG),
        moves[2]);
    TEST_ASSERT_EQUAL_UINT32(
        BUILD_MOVE(SQUARE('b', 7), SQUARE('a', 8), QUEEN, PROMOTION_FLAG | CAPTURE_FLAG),
        moves[3]);
}

void test_pawn_capture_promotion_black(void) {
    BITBOARD(position, BLACK, PAWN)   = 1ULL << SQUARE('b', 2);
    BITBOARD(position, WHITE, PAWN)   = 1ULL << SQUARE('a', 1);
    BITBOARD(position, WHITE, KNIGHT) = 1ULL << SQUARE('b', 1); // Block the forward move

    Move moves[10];
    int  move_count = 0;

    pawn_moves(position, BLACK, SQUARE('b', 2), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(4, move_count);
    TEST_ASSERT_EQUAL_UINT32(
        BUILD_MOVE(SQUARE('b', 2), SQUARE('a', 1), KNIGHT, PROMOTION_FLAG | CAPTURE_FLAG),
        moves[0]);
    TEST_ASSERT_EQUAL_UINT32(
        BUILD_MOVE(SQUARE('b', 2), SQUARE('a', 1), BISHOP, PROMOTION_FLAG | CAPTURE_FLAG),
        moves[1]);
    TEST_ASSERT_EQUAL_UINT32(
        BUILD_MOVE(SQUARE('b', 2), SQUARE('a', 1), ROOK, PROMOTION_FLAG | CAPTURE_FLAG),
        moves[2]);
    TEST_ASSERT_EQUAL_UINT32(
        BUILD_MOVE(SQUARE('b', 2), SQUARE('a', 1), QUEEN, PROMOTION_FLAG | CAPTURE_FLAG),
        moves[3]);
}

void test_en_passant_white(void) {
    BITBOARD(position, WHITE, PAWN) = 1ULL << SQUARE('b', 5);
    BITBOARD(position, BLACK, PAWN) = 1ULL << SQUARE('a', 5);
    BITBOARD(position, BLACK, PAWN) |= 1ULL << SQUARE('b', 6); // Block the forward move
    position->state_flags = 1 << 5; // En passant available
    position->state_flags |= 1 << 4; // 6th rank
    // File 'a' (0) requires no additional bits

    Move moves[10];
    int  move_count = 0;

    pawn_moves(position, WHITE, SQUARE('b', 5), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(1, move_count);
    TEST_ASSERT_EQUAL_UINT32(
        BUILD_MOVE(SQUARE('b', 5), SQUARE('a', 6), 0, EN_PASSANT_FLAG | CAPTURE_FLAG),
        moves[0]);
}

void test_en_passant_black(void) {
    BITBOARD(position, BLACK, PAWN) = 1ULL << SQUARE('b', 4);
    BITBOARD(position, WHITE, PAWN) = 1ULL << SQUARE('a', 4);
    BITBOARD(position, BLACK, PAWN) |= 1ULL << SQUARE('b', 3); // Block the forward move
    position->state_flags = 1 << 5; // En passant available
    // Rank and file require no additional bits

    Move moves[10];
    int  move_count = 0;

    pawn_moves(position, BLACK, SQUARE('b', 4), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(1, move_count);
    TEST_ASSERT_EQUAL_UINT32(
        BUILD_MOVE(SQUARE('b', 4), SQUARE('a', 3), 0, EN_PASSANT_FLAG | CAPTURE_FLAG),
        moves[0]);
}

// Checks the raw bits against the layout documented in position.h, rather than using BUILD_MOVE
// to build the expected value, so that an encoding mistake can't hide on both sides.
void test_pawn_promotion_encoding(void) {
    BITBOARD(position, WHITE, PAWN) = 1ULL << SQUARE('a', 7);

    Move moves[10];
    int  move_count = 0;

    pawn_moves(position, WHITE, SQUARE('a', 7), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(4, move_count);
    TEST_ASSERT_EQUAL_INT(0, (moves[0] >> 12) & 0x3); // Knight
    TEST_ASSERT_EQUAL_INT(1, (moves[1] >> 12) & 0x3); // Bishop
    TEST_ASSERT_EQUAL_INT(2, (moves[2] >> 12) & 0x3); // Rook
    TEST_ASSERT_EQUAL_INT(3, (moves[3] >> 12) & 0x3); // Queen
}

void test_pawn_push_leaves_promotion_bits_clear(void) {
    BITBOARD(position, WHITE, PAWN) = 1ULL << SQUARE('a', 3);

    Move moves[10];
    int  move_count = 0;

    pawn_moves(position, WHITE, SQUARE('a', 3), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(1, move_count);
    TEST_ASSERT_EQUAL_INT(0, (moves[0] >> 12) & 0x3);
}
