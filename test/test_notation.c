#include "fen.h"
#include "movement.h"
#include "notation.h"
#include "unity.h"

static Position position;

void            setUp(void) { TEST_ASSERT_TRUE(position_from_fen(&position, START_FEN)); }

void            tearDown(void) {}

static void     assert_round_trip(const char* text) {
    Move move = move_from_text(&position, text);
    TEST_ASSERT_NOT_EQUAL_UINT32(0, move);

    char written[MOVE_TEXT_SIZE];
    move_to_text(move, written);
    TEST_ASSERT_EQUAL_STRING(text, written);
}

void test_round_trips_a_quiet_move(void) { assert_round_trip("e2e4"); }

void test_round_trips_castling(void) {
    TEST_ASSERT_TRUE(position_from_fen(&position, "r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1"));
    assert_round_trip("e1g1");
    assert_round_trip("e1c1");
}

void test_round_trips_every_promotion(void) {
    TEST_ASSERT_TRUE(position_from_fen(&position, "4k3/P7/8/8/8/8/8/4K3 w - - 0 1"));
    assert_round_trip("a7a8q");
    assert_round_trip("a7a8r");
    assert_round_trip("a7a8b");
    assert_round_trip("a7a8n");
}

void test_rejects_illegal_and_malformed_moves(void) {
    TEST_ASSERT_EQUAL_UINT32(0, move_from_text(&position, "e2e5"));
    TEST_ASSERT_EQUAL_UINT32(0, move_from_text(&position, "e2e4q"));
    TEST_ASSERT_EQUAL_UINT32(0, move_from_text(&position, "e2"));
    TEST_ASSERT_EQUAL_UINT32(0, move_from_text(&position, ""));
}
