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

void test_captures_are_the_legal_captures_and_promotions(void) {
    const char* fens[] = {
        START_FEN,
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
        "1n2k3/P7/8/8/8/8/8/4K3 w - - 0 1", // Promotions with and without a capture
        "4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 2", // En passant
        "4k3/8/8/K2pP2r/8/8/8/8 w - d6 0 2", // En passant that would expose the king
        "4r1k1/8/8/8/8/8/4B3/4K3 w - - 0 1", // Pinned piece
    };

    for (size_t i = 0; i < sizeof(fens) / sizeof(fens[0]); i++) {
        int  count = generate(fens[i]);
        Move captures[MAX_MOVES];
        int  capture_count = generate_legal_captures(&position, captures);

        int  expected      = 0;
        for (int j = 0; j < count; j++) {
            if (moves[j] & (CAPTURE_FLAG | PROMOTION_FLAG)) {
                TEST_ASSERT_LESS_THAN_INT_MESSAGE(capture_count, expected, fens[i]);
                TEST_ASSERT_EQUAL_HEX32_MESSAGE(moves[j], captures[expected], fens[i]);
                expected++;
            }
        }
        TEST_ASSERT_EQUAL_INT_MESSAGE(expected, capture_count, fens[i]);
    }
}

static void check_game_end(const char* fen, bool checkmate, bool stalemate) {
    TEST_ASSERT_TRUE(position_from_fen(&position, fen));
    Color to_move = SIDE_TO_MOVE(&position);
    TEST_ASSERT_EQUAL(checkmate, is_checkmate(&position, to_move));
    TEST_ASSERT_EQUAL(stalemate, is_stalemate(&position, to_move));
}

void test_back_rank_mate_is_checkmate(void) {
    check_game_end("R5k1/5ppp/8/8/8/8/8/4K3 b - - 0 1", true, false);
}

void test_white_can_be_checkmated(void) {
    check_game_end("rnb1kbnr/pppp1ppp/8/4p3/6Pq/5P2/PPPPP2P/RNBQKBNR w KQkq - 1 3", true, false);
}

void test_cornered_king_not_in_check_is_stalemate(void) {
    check_game_end("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1", false, true);
}

void test_check_with_an_escape_is_neither(void) {
    check_game_end("4r1k1/8/8/8/8/8/R7/4K3 w - - 0 1", false, false);
}

void test_starting_position_is_neither(void) { check_game_end(START_FEN, false, false); }

void test_insufficient_material(void) {
    const char* insufficient[] = {
        "4k3/8/8/8/8/8/8/4K3 w - - 0 1",
        "4k3/8/8/8/8/8/8/4KN2 w - - 0 1",
        "4kb2/8/8/8/8/8/8/4K3 w - - 0 1",
        "4kb2/8/8/8/8/8/8/2B1K3 w - - 0 1", // Both on dark squares
    };
    for (size_t i = 0; i < sizeof(insufficient) / sizeof(insufficient[0]); i++) {
        TEST_ASSERT_TRUE(position_from_fen(&position, insufficient[i]));
        TEST_ASSERT_TRUE_MESSAGE(is_insufficient_material(&position), insufficient[i]);
    }

    const char* sufficient[] = {
        "4k3/8/8/8/8/8/4P3/4K3 w - - 0 1",  "4k3/8/8/8/8/8/8/4KR2 w - - 0 1",
        "4k3/8/8/8/8/8/8/4KNN1 w - - 0 1",  "4kn2/8/8/8/8/8/8/4KN2 w - - 0 1",
        "4kb2/8/8/8/8/8/8/4KB2 w - - 0 1", // On different colors
        "4k3/8/8/8/8/8/8/2B1KN2 w - - 0 1",
    };
    for (size_t i = 0; i < sizeof(sufficient) / sizeof(sufficient[0]); i++) {
        TEST_ASSERT_TRUE(position_from_fen(&position, sufficient[i]));
        TEST_ASSERT_FALSE_MESSAGE(is_insufficient_material(&position), sufficient[i]);
    }
}

void test_side_not_to_move_is_neither(void) {
    TEST_ASSERT_TRUE(position_from_fen(&position, "R5k1/5ppp/8/8/8/8/8/4K3 b - - 0 1"));
    TEST_ASSERT_FALSE(is_checkmate(&position, WHITE));
    TEST_ASSERT_FALSE(is_stalemate(&position, WHITE));
}
