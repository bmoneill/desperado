#include "unity.h"

#include "fen.h"
#include "movement.h"

static Position position;
static Move     moves[MAX_MOVES];

void            setUp(void) {}

void            tearDown(void) {}

static int      generate(const char* fen) {
    TEST_ASSERT_TRUE(position_from_fen(&position, fen));
    return generate_legal_moves(&position, moves);
}

static bool has_move(int count, Move move) {
    for (int i = 0; i < count; i++) {
        if (moves[i] == move) {
            return true;
        }
    }
    return false;
}

void test_starting_position_has_twenty_moves(void) {
    TEST_ASSERT_EQUAL_INT(20, generate(START_FEN));
}

void test_only_the_side_to_move_gets_moves(void) {
    int count = generate("4k3/8/8/8/8/8/8/4K3 b - - 0 1");
    TEST_ASSERT_EQUAL_INT(5, count);
    for (int i = 0; i < count; i++) {
        TEST_ASSERT_EQUAL_INT(SQUARE('e', 8), moves[i] & 0x3F);
    }
}

void test_position_is_left_unchanged(void) {
    char fen[FEN_BUFFER_SIZE];

    generate(START_FEN);
    TEST_ASSERT_TRUE(position_to_fen(&position, fen, sizeof(fen)));
    TEST_ASSERT_EQUAL_STRING(START_FEN, fen);
}

void test_pinned_piece_may_not_leave_the_pin(void) {
    int count = generate("4r1k1/8/8/8/8/8/4B3/4K3 w - - 0 1");
    for (int i = 0; i < count; i++) {
        TEST_ASSERT_NOT_EQUAL(SQUARE('e', 2), moves[i] & 0x3F);
    }
}

void test_check_must_be_answered(void) {
    // The king can step aside, or the rook can block on e2
    int count = generate("4r1k1/8/8/8/8/8/R7/4K3 w - - 0 1");
    TEST_ASSERT_EQUAL_INT(5, count);
    TEST_ASSERT_TRUE(has_move(count, BUILD_MOVE(SQUARE('a', 2), SQUARE('e', 2), 0, 0)));
}

void test_en_passant_may_not_expose_the_king(void) {
    // Taking on d6 would remove both pawns from the fifth rank
    int count = generate("4k3/8/8/K2pP2r/8/8/8/8 w - d6 0 2");
    TEST_ASSERT_FALSE(
        has_move(count,
                 BUILD_MOVE(SQUARE('e', 5), SQUARE('d', 6), 0, EN_PASSANT_FLAG | CAPTURE_FLAG)));
}

void test_checkmate_has_no_moves(void) {
    TEST_ASSERT_EQUAL_INT(0, generate("R5k1/5ppp/8/8/8/8/8/4K3 b - - 0 1"));
}

void test_stalemate_has_no_moves(void) {
    TEST_ASSERT_EQUAL_INT(0, generate("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1"));
}
