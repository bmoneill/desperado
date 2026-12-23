#include "unity.h"

#include "fen.h"
#include "hash.h"
#include "movement.h"
#include "notation.h"

#include <string.h>

void            setUp(void) {}

void            tearDown(void) {}

static Position play(const char* fen, const char* moves) {
    Position position;
    char     copy[256];
    TEST_ASSERT_TRUE_MESSAGE(position_from_fen(&position, fen), fen);
    strcpy(copy, moves);
    for (char* text = strtok(copy, " "); text != NULL; text = strtok(NULL, " ")) {
        Move move = move_from_text(&position, text);
        TEST_ASSERT_NOT_EQUAL_MESSAGE(0, move, text);
        execute_move(&position, move);
    }
    return position;
}

static void check_keys(const Position* position, int depth) {
    TEST_ASSERT_EQUAL_HEX64(hash_position(position), position->key);
    if (depth == 0) {
        return;
    }

    Move moves[MAX_MOVES];
    int  count = generate_legal_moves(position, moves);
    for (int i = 0; i < count; i++) {
        Position next = *position;
        execute_move(&next, moves[i]);
        check_keys(&next, depth - 1);
    }
}

void test_moves_update_the_key(void) {
    // Between them these have every kind of move
    const char* fens[] = { START_FEN,
                           "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
                           "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
                           "1n2k3/P7/8/8/8/8/8/4K3 w - - 0 1" };
    for (size_t i = 0; i < sizeof(fens) / sizeof(fens[0]); i++) {
        Position position = play(fens[i], "");
        check_keys(&position, 3);
    }
}

void test_transpositions_have_the_same_key(void) {
    Position a = play(START_FEN, "g1f3 g8f6 b1c3");
    Position b = play(START_FEN, "b1c3 g8f6 g1f3");
    TEST_ASSERT_EQUAL_HEX64(a.key, b.key);
}

void test_side_to_move_and_castling_rights_change_the_key(void) {
    Position base     = play("4k3/8/8/8/8/8/8/4K2R w K - 0 1", "");
    Position black    = play("4k3/8/8/8/8/8/8/4K2R b K - 0 1", "");
    Position no_right = play("4k3/8/8/8/8/8/8/4K2R w - - 0 1", "");
    TEST_ASSERT_NOT_EQUAL(0, base.key ^ black.key);
    TEST_ASSERT_NOT_EQUAL(0, base.key ^ no_right.key);
}

void test_en_passant_only_counts_if_a_pawn_can_capture(void) {
    Position useless = play("4k3/8/8/8/4P3/8/8/4K3 b - e3 0 1", "");
    Position without = play("4k3/8/8/8/4P3/8/8/4K3 b - - 0 1", "");
    TEST_ASSERT_EQUAL_HEX64(without.key, useless.key);

    Position useful = play("4k3/8/8/8/3pP3/8/8/4K3 b - e3 0 1", "");
    without         = play("4k3/8/8/8/3pP3/8/8/4K3 b - - 0 1", "");
    TEST_ASSERT_NOT_EQUAL(0, without.key ^ useful.key);
}

void test_en_passant_does_not_count_if_it_exposes_the_king(void) {
    // The pawn on e5 is pinned by the rook, so it cannot take d6
    Position pinned  = play("k3r3/8/8/3pP3/8/8/8/4K3 w - d6 0 1", "");
    Position without = play("k3r3/8/8/3pP3/8/8/8/4K3 w - - 0 1", "");
    TEST_ASSERT_EQUAL_HEX64(without.key, pinned.key);
}
