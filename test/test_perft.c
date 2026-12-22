#include "unity.h"

#include "fen.h"
#include "movement.h"

// Perft counts the positions reachable in exactly `depth` moves. The expected values are the
// published ones: https://www.chessprogramming.org/Perft_Results
#define MAX_DEPTH 4

void            setUp(void) {}

void            tearDown(void) {}

static uint32_t perft(const Position* position, int depth) {
    Move moves[MAX_MOVES];
    int  count = generate_legal_moves(position, moves);
    if (depth == 1) {
        return (uint32_t) count;
    }

    uint32_t nodes = 0;
    for (int i = 0; i < count; i++) {
        Position next = *position;
        execute_move(&next, moves[i]);
        nodes += perft(&next, depth - 1);
    }
    return nodes;
}

static void check_perft(const char* fen, const uint32_t expected[MAX_DEPTH]) {
    Position position;
    TEST_ASSERT_TRUE(position_from_fen(&position, fen));

    for (int depth = 1; depth <= MAX_DEPTH; depth++) {
        TEST_ASSERT_EQUAL_UINT32(expected[depth - 1], perft(&position, depth));
    }
}

void test_perft_starting_position(void) {
    const uint32_t expected[MAX_DEPTH] = { 20, 400, 8902, 197281 };
    check_perft(START_FEN, expected);
}

void test_perft_kiwipete(void) {
    const uint32_t expected[MAX_DEPTH] = { 48, 2039, 97862, 4085603 };
    check_perft("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", expected);
}

void test_perft_endgame(void) {
    const uint32_t expected[MAX_DEPTH] = { 14, 191, 2812, 43238 };
    check_perft("8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", expected);
}
