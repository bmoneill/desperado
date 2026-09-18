#include "unity.h"

#include "movement.h"
#include "position.h"

#include <string.h>

Position position;

void     setUp(void) {
    memset(&position, 0, sizeof(Position));
    position.en_passant_square = 64;
}
void tearDown(void) {}

void test_pawn_first_push_valid_no_promotion(void) {
    position.bitboards[WHITE][PAWN] = 1ULL << SQUARE('a', 2);
    position.bitboards[BLACK][PAWN] = 1ULL << SQUARE('a', 7);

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

    pawn_moves(&position, WHITE, 8, moves, &move_count);
    TEST_ASSERT_EQUAL_INT(2, move_count);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(a[2], a[3], 0, 0), moves[0]);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(a[2], a[4], 0, DOUBLE_PAWN_PUSH_FLAG), moves[1]);

    move_count = 0;
    pawn_moves(&position, BLACK, 48, moves, &move_count);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(a[7], a[6], 0, 0), moves[0]);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(a[7], a[5], 0, DOUBLE_PAWN_PUSH_FLAG), moves[1]);
}

void test_pawn_first_push_blocked_white(void) {
    position.bitboards[WHITE][PAWN] = 1ULL << SQUARE('a', 2);
    position.bitboards[BLACK][PAWN] = 1ULL << SQUARE('a', 3);

    Move moves[10];
    int  move_count = 0;

    pawn_moves(&position, WHITE, SQUARE('a', 2), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(0, move_count);
}

void test_pawn_first_push_blocked_black(void) {
    position.bitboards[BLACK][PAWN] = 1ULL << SQUARE('a', 7);
    position.bitboards[WHITE][PAWN] = 1ULL << SQUARE('a', 6);

    Move moves[10];
    int  move_count = 0;

    pawn_moves(&position, BLACK, SQUARE('a', 7), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(0, move_count);
}

void test_pawn_first_push_blocked_double_white(void) {
    position.bitboards[WHITE][PAWN] = 1ULL << SQUARE('a', 2);
    position.bitboards[BLACK][PAWN] = 1ULL << SQUARE('a', 4);

    Move moves[10];
    int  move_count = 0;

    pawn_moves(&position, WHITE, SQUARE('a', 2), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(1, move_count);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(SQUARE('a', 2), SQUARE('a', 3), 0, 0), moves[0]);
}

void test_pawn_first_push_blocked_double_black(void) {
    position.bitboards[BLACK][PAWN] = 1ULL << SQUARE('a', 7);
    position.bitboards[WHITE][PAWN] = 1ULL << SQUARE('a', 5);

    Move moves[10];
    int  move_count = 0;

    pawn_moves(&position, BLACK, SQUARE('a', 7), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(1, move_count);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(SQUARE('a', 7), SQUARE('a', 6), 0, 0), moves[0]);
}

void test_pawn_single_push_valid_no_promotion(void) {
    position.bitboards[WHITE][PAWN] = 1ULL << SQUARE('a', 3);
    position.bitboards[BLACK][PAWN] = 1ULL << SQUARE('a', 6);

    Move moves[10];
    int  move_count = 0;

    pawn_moves(&position, WHITE, SQUARE('a', 3), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(1, move_count);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(SQUARE('a', 3), SQUARE('a', 4), 0, 0), moves[0]);

    move_count = 0;
    pawn_moves(&position, BLACK, SQUARE('a', 6), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(1, move_count);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(SQUARE('a', 6), SQUARE('a', 5), 0, 0), moves[0]);
}

void test_pawn_single_push_blocked_white(void) {
    position.bitboards[WHITE][PAWN] = 1ULL << SQUARE('a', 3);
    position.bitboards[BLACK][PAWN] = 1ULL << SQUARE('a', 4);

    Move moves[10];
    int  move_count = 0;

    pawn_moves(&position, WHITE, SQUARE('a', 3), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(0, move_count);
}

void test_pawn_single_push_blocked_black(void) {
    position.bitboards[BLACK][PAWN] = 1ULL << SQUARE('a', 6);
    position.bitboards[WHITE][PAWN] = 1ULL << SQUARE('a', 5);

    Move moves[10];
    int  move_count = 0;

    pawn_moves(&position, BLACK, SQUARE('a', 6), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(0, move_count);
}

void test_pawn_capture_valid_no_promotion_white(void) {
    position.bitboards[WHITE][PAWN] = 1ULL << SQUARE('b', 5);
    position.bitboards[BLACK][PAWN] = 1ULL << SQUARE('a', 6);
    position.bitboards[BLACK][PAWN] |= 1ULL << SQUARE('b', 6); // Block the forward move

    Move moves[10];
    int  move_count = 0;

    pawn_moves(&position, WHITE, SQUARE('b', 5), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(1, move_count);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(SQUARE('b', 5), SQUARE('a', 6), 0, CAPTURE_FLAG), moves[0]);
}

void test_pawn_capture_valid_no_promotion_black(void) {
    position.bitboards[BLACK][PAWN] = 1ULL << SQUARE('b', 5);
    position.bitboards[WHITE][PAWN] = 1ULL << SQUARE('a', 4);
    position.bitboards[WHITE][PAWN] |= 1ULL << SQUARE('b', 4); // Block the forward move

    Move moves[10];
    int  move_count = 0;

    pawn_moves(&position, BLACK, SQUARE('b', 5), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(1, move_count);
    TEST_ASSERT_EQUAL_UINT32(BUILD_MOVE(SQUARE('b', 5), SQUARE('a', 4), 0, CAPTURE_FLAG), moves[0]);
}

void test_pawn_promotion_white(void) {
    position.bitboards[WHITE][PAWN] = 1ULL << SQUARE('a', 7);

    Move moves[10];
    int  move_count = 0;

    pawn_moves(&position, WHITE, SQUARE('a', 7), moves, &move_count);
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
    position.bitboards[BLACK][PAWN] = 1ULL << SQUARE('a', 2);

    Move moves[10];
    int  move_count = 0;

    pawn_moves(&position, BLACK, SQUARE('a', 2), moves, &move_count);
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
    position.bitboards[WHITE][PAWN]   = 1ULL << SQUARE('b', 7);
    position.bitboards[BLACK][PAWN]   = 1ULL << SQUARE('a', 8);
    position.bitboards[BLACK][KNIGHT] = 1ULL << SQUARE('b', 8); // Block the forward move

    Move moves[10];
    int  move_count = 0;

    pawn_moves(&position, WHITE, SQUARE('b', 7), moves, &move_count);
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
    position.bitboards[BLACK][PAWN]   = 1ULL << SQUARE('b', 2);
    position.bitboards[WHITE][PAWN]   = 1ULL << SQUARE('a', 1);
    position.bitboards[WHITE][KNIGHT] = 1ULL << SQUARE('b', 1); // Block the forward move

    Move moves[10];
    int  move_count = 0;

    pawn_moves(&position, BLACK, SQUARE('b', 2), moves, &move_count);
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
    position.bitboards[WHITE][PAWN] = 1ULL << SQUARE('b', 5);
    position.bitboards[BLACK][PAWN] = 1ULL << SQUARE('a', 5);
    position.bitboards[BLACK][PAWN] |= 1ULL << SQUARE('b', 6); // Block the forward move
    position.en_passant_square = SQUARE('a', 5);

    Move moves[10];
    int  move_count = 0;

    pawn_moves(&position, WHITE, SQUARE('b', 5), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(1, move_count);
    TEST_ASSERT_EQUAL_UINT32(
        BUILD_MOVE(SQUARE('b', 5), SQUARE('a', 6), 0, EN_PASSANT_FLAG | CAPTURE_FLAG),
        moves[0]);
}
