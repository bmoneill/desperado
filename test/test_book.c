#include "unity.h"

#include "book.h"
#include "fen.h"
#include "movement.h"

void       setUp(void) {}

void       tearDown(void) {}

static int follow(const Position* position, int ply) {
    // Try enough numbers to get every move
    Move tried[MAX_MOVES];
    int  count   = 0;
    int  deepest = ply;
    for (uint64_t random = 0; random < 40; random++) {
        Move move = find_book_move(position, random);
        if (move == 0) {
            return ply;
        }

        bool known = false;
        for (int i = 0; i < count; i++) {
            known = known || tried[i] == move;
        }
        if (known) {
            continue;
        }
        tried[count++] = move;

        Move moves[MAX_MOVES];
        int  legal_count = generate_legal_moves(position, moves);
        bool legal       = false;
        for (int i = 0; i < legal_count; i++) {
            legal = legal || moves[i] == move;
        }
        TEST_ASSERT_TRUE(legal);

        Position next = *position;
        execute_move(&next, move);
        int depth = follow(&next, ply + 1);
        deepest   = depth > deepest ? depth : deepest;
    }
    return deepest;
}

void test_book_moves_are_legal(void) {
    Position position;
    TEST_ASSERT_TRUE(position_from_fen(&position, START_FEN));
    TEST_ASSERT_GREATER_OR_EQUAL_INT(6, follow(&position, 0));
}

void test_unknown_position_has_no_book_move(void) {
    Position position;
    TEST_ASSERT_TRUE(position_from_fen(&position, "4k3/8/8/8/8/8/4P3/4K3 w - - 0 1"));
    TEST_ASSERT_EQUAL_HEX32(0, find_book_move(&position, 0));
}
