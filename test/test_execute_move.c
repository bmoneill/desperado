#include "unity.h"

#include "fen.h"
#include "movement.h"

#include <stdio.h>

#define CASTLING_FEN "r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1"

void setUp(void) {}

void tearDown(void) {}

// Plays `move` from `before` and checks that the result is `after`
static void check_move(const char* before, Move move, const char* after) {
    Position position;
    char     fen[FEN_BUFFER_SIZE];

    TEST_ASSERT_TRUE(position_from_fen(&position, before));
    execute_move(&position, move);
    TEST_ASSERT_TRUE(position_to_fen(&position, fen, sizeof(fen)));
    TEST_ASSERT_EQUAL_STRING(after, fen);
}

void test_quiet_move_updates_clocks_and_side_to_move(void) {
    check_move("4k3/8/8/8/8/8/8/1N2K3 w - - 7 20",
               BUILD_MOVE(SQUARE('b', 1), SQUARE('c', 3), 0, 0),
               "4k3/8/8/8/8/2N5/8/4K3 b - - 8 20");
}

void test_black_move_increments_the_fullmove_number(void) {
    check_move("1n2k3/8/8/8/8/8/8/4K3 b - - 7 20",
               BUILD_MOVE(SQUARE('b', 8), SQUARE('c', 6), 0, 0),
               "4k3/8/2n5/8/8/8/8/4K3 w - - 8 21");
}

void test_capture_removes_the_piece_and_resets_the_halfmove_clock(void) {
    check_move("4k3/8/8/3r4/8/8/8/3QK3 w - - 7 20",
               BUILD_MOVE(SQUARE('d', 1), SQUARE('d', 5), 0, CAPTURE_FLAG),
               "4k3/8/8/3Q4/8/8/8/4K3 b - - 0 20");
}

void test_pawn_push_resets_the_halfmove_clock(void) {
    check_move("4k3/8/8/8/8/4P3/8/4K3 w - - 7 20",
               BUILD_MOVE(SQUARE('e', 3), SQUARE('e', 4), 0, 0),
               "4k3/8/8/8/4P3/8/8/4K3 b - - 0 20");
}

void test_double_push_sets_the_en_passant_square(void) {
    check_move("4k3/8/8/8/8/8/4P3/4K3 w - - 0 1",
               BUILD_MOVE(SQUARE('e', 2), SQUARE('e', 4), 0, DOUBLE_PAWN_PUSH_FLAG),
               "4k3/8/8/8/4P3/8/8/4K3 b - e3 0 1");
    check_move("4k3/3p4/8/8/8/8/8/4K3 b - - 0 1",
               BUILD_MOVE(SQUARE('d', 7), SQUARE('d', 5), 0, DOUBLE_PAWN_PUSH_FLAG),
               "4k3/8/8/3p4/8/8/8/4K3 w - d6 0 2");
}

void test_other_moves_clear_the_en_passant_square(void) {
    check_move("4k3/8/8/3p4/8/8/8/4K3 w - d6 0 2",
               BUILD_MOVE(SQUARE('e', 1), SQUARE('e', 2), 0, 0),
               "4k3/8/8/3p4/8/8/4K3/8 b - - 1 2");
}

void test_en_passant_captures(void) {
    check_move("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 2",
               BUILD_MOVE(SQUARE('e', 5), SQUARE('d', 6), 0, EN_PASSANT_FLAG | CAPTURE_FLAG),
               "4k3/8/3P4/8/8/8/8/4K3 b - - 0 2");
    check_move("4k3/8/8/8/3Pp3/8/8/4K3 b - d3 0 2",
               BUILD_MOVE(SQUARE('e', 4), SQUARE('d', 3), 0, EN_PASSANT_FLAG | CAPTURE_FLAG),
               "4k3/8/8/8/8/3p4/8/4K3 w - - 0 3");
}

void test_promotions(void) {
    const char* pieces = "NBRQ";
    char        after[FEN_BUFFER_SIZE];

    for (int i = 0; i < 4; i++) {
        Piece piece = (Piece) (KNIGHT + i);

        snprintf(after, sizeof(after), "%cr2k3/8/8/8/8/8/8/4K3 b - - 0 1", pieces[i]);
        check_move("1r2k3/P7/8/8/8/8/8/4K3 w - - 3 1",
                   BUILD_MOVE(SQUARE('a', 7), SQUARE('a', 8), piece, PROMOTION_FLAG),
                   after);

        snprintf(after, sizeof(after), "1%c2k3/8/8/8/8/8/8/4K3 b - - 0 1", pieces[i]);
        check_move("1r2k3/P7/8/8/8/8/8/4K3 w - - 3 1",
                   BUILD_MOVE(SQUARE('a', 7), SQUARE('b', 8), piece, PROMOTION_FLAG | CAPTURE_FLAG),
                   after);
    }
}

void test_black_promotion(void) {
    check_move("4k3/8/8/8/8/8/p7/4K3 b - - 0 1",
               BUILD_MOVE(SQUARE('a', 2), SQUARE('a', 1), QUEEN, PROMOTION_FLAG),
               "4k3/8/8/8/8/8/8/q3K3 w - - 0 2");
}

void test_castling_moves_the_rook(void) {
    check_move(CASTLING_FEN,
               BUILD_MOVE(SQUARE('e', 1), SQUARE('g', 1), 0, KINGSIDE_CASTLE_FLAG),
               "r3k2r/8/8/8/8/8/8/R4RK1 b kq - 1 1");
    check_move(CASTLING_FEN,
               BUILD_MOVE(SQUARE('e', 1), SQUARE('c', 1), 0, QUEENSIDE_CASTLE_FLAG),
               "r3k2r/8/8/8/8/8/8/2KR3R b kq - 1 1");
    check_move("r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1",
               BUILD_MOVE(SQUARE('e', 8), SQUARE('g', 8), 0, KINGSIDE_CASTLE_FLAG),
               "r4rk1/8/8/8/8/8/8/R3K2R w KQ - 1 2");
    check_move("r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1",
               BUILD_MOVE(SQUARE('e', 8), SQUARE('c', 8), 0, QUEENSIDE_CASTLE_FLAG),
               "2kr3r/8/8/8/8/8/8/R3K2R w KQ - 1 2");
}

void test_king_move_loses_both_castling_rights(void) {
    check_move(CASTLING_FEN,
               BUILD_MOVE(SQUARE('e', 1), SQUARE('e', 2), 0, 0),
               "r3k2r/8/8/8/8/8/4K3/R6R b kq - 1 1");
}

void test_rook_move_loses_that_castling_right(void) {
    check_move(CASTLING_FEN,
               BUILD_MOVE(SQUARE('h', 1), SQUARE('g', 1), 0, 0),
               "r3k2r/8/8/8/8/8/8/R3K1R1 b Qkq - 1 1");
    check_move(CASTLING_FEN,
               BUILD_MOVE(SQUARE('a', 1), SQUARE('b', 1), 0, 0),
               "r3k2r/8/8/8/8/8/8/1R2K2R b Kkq - 1 1");
}

void test_rook_capturing_rook_loses_both_castling_rights(void) {
    check_move(CASTLING_FEN,
               BUILD_MOVE(SQUARE('h', 1), SQUARE('h', 8), 0, CAPTURE_FLAG),
               "r3k2R/8/8/8/8/8/8/R3K3 b Qq - 0 1");
    check_move(CASTLING_FEN,
               BUILD_MOVE(SQUARE('a', 1), SQUARE('a', 8), 0, CAPTURE_FLAG),
               "R3k2r/8/8/8/8/8/8/4K2R b Kk - 0 1");
}
