#include "unity.h"

#include "movement.h"

#include <string.h>

#define ALL_CASTLING_RIGHTS 0x3C0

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

static bool has_move(Move* moves, int move_count, Move move) {
    for (int i = 0; i < move_count; i++) {
        if (moves[i] == move) {
            return true;
        }
    }
    return false;
}

// Both kings and all four rooks on their home squares, with every castling right
static void set_up_castling(void) {
    for (int color = WHITE; color <= BLACK; color++) {
        int rank = (color == WHITE) ? 1 : 8;
        put((Color) color, KING, SQUARE('e', rank));
        put((Color) color, ROOK, SQUARE('a', rank));
        put((Color) color, ROOK, SQUARE('h', rank));
    }
    position->state_flags = ALL_CASTLING_RIGHTS;
}

void test_king_moves_center_of_board(void) {
    put(WHITE, KING, SQUARE('d', 4));

    Move moves[10];
    int  move_count = 0;

    king_moves(position, WHITE, SQUARE('d', 4), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(8, move_count);

    int expected[8] = { SQUARE('c', 3), SQUARE('d', 3), SQUARE('e', 3), SQUARE('c', 4),
                        SQUARE('e', 4), SQUARE('c', 5), SQUARE('d', 5), SQUARE('e', 5) };
    for (int i = 0; i < 8; i++) {
        TEST_ASSERT_TRUE(
            has_move(moves, move_count, BUILD_MOVE(SQUARE('d', 4), expected[i], 0, 0)));
    }
}

void test_king_moves_do_not_wrap_around_the_board(void) {
    put(WHITE, KING, SQUARE('h', 4));

    Move moves[10];
    int  move_count = 0;

    king_moves(position, WHITE, SQUARE('h', 4), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(5, move_count);
}

void test_king_captures_opponents_but_not_own_pieces(void) {
    put(BLACK, KING, SQUARE('a', 8));
    put(BLACK, PAWN, SQUARE('a', 7));
    put(WHITE, KNIGHT, SQUARE('b', 8));

    Move moves[10];
    int  move_count = 0;

    king_moves(position, BLACK, SQUARE('a', 8), moves, &move_count);
    TEST_ASSERT_EQUAL_INT(2, move_count);
    TEST_ASSERT_TRUE(
        has_move(moves, move_count, BUILD_MOVE(SQUARE('a', 8), SQUARE('b', 8), 0, CAPTURE_FLAG)));
    TEST_ASSERT_TRUE(has_move(moves, move_count, BUILD_MOVE(SQUARE('a', 8), SQUARE('b', 7), 0, 0)));
}

void test_king_can_castle_both_ways(void) {
    set_up_castling();

    for (int color = WHITE; color <= BLACK; color++) {
        int  rank = (color == WHITE) ? 1 : 8;
        Move moves[10];
        int  move_count = 0;

        king_moves(position, (Color) color, SQUARE('e', rank), moves, &move_count);
        TEST_ASSERT_EQUAL_INT(7, move_count);
        TEST_ASSERT_TRUE(
            has_move(moves,
                     move_count,
                     BUILD_MOVE(SQUARE('e', rank), SQUARE('g', rank), 0, KINGSIDE_CASTLE_FLAG)));
        TEST_ASSERT_TRUE(
            has_move(moves,
                     move_count,
                     BUILD_MOVE(SQUARE('e', rank), SQUARE('c', rank), 0, QUEENSIDE_CASTLE_FLAG)));
    }
}

void test_each_castling_right_is_separate(void) {
    set_up_castling();

    for (int i = 0; i < 4; i++) {
        position->state_flags = 1 << (6 + i);
        TEST_ASSERT_EQUAL(i == 0, can_castle(position, WHITE, true));
        TEST_ASSERT_EQUAL(i == 1, can_castle(position, WHITE, false));
        TEST_ASSERT_EQUAL(i == 2, can_castle(position, BLACK, true));
        TEST_ASSERT_EQUAL(i == 3, can_castle(position, BLACK, false));
    }
}

void test_cannot_castle_without_the_rook(void) {
    put(WHITE, KING, SQUARE('e', 1));
    position->state_flags = ALL_CASTLING_RIGHTS;
    TEST_ASSERT_FALSE(can_castle(position, WHITE, true));
    TEST_ASSERT_FALSE(can_castle(position, WHITE, false));
}

void test_cannot_castle_through_pieces(void) {
    set_up_castling();
    put(WHITE, BISHOP, SQUARE('f', 1));
    put(BLACK, KNIGHT, SQUARE('b', 1));
    TEST_ASSERT_FALSE(can_castle(position, WHITE, true));
    TEST_ASSERT_FALSE(can_castle(position, WHITE, false));
}

void test_cannot_castle_out_of_check(void) {
    set_up_castling();
    put(BLACK, ROOK, SQUARE('e', 4));
    TEST_ASSERT_FALSE(can_castle(position, WHITE, true));
    TEST_ASSERT_FALSE(can_castle(position, WHITE, false));
}

void test_cannot_castle_through_or_into_check(void) {
    set_up_castling();
    put(BLACK, ROOK, SQUARE('f', 4)); // Attacks f1, which the king passes through
    put(BLACK, ROOK, SQUARE('c', 4)); // Attacks c1, where the king would land
    TEST_ASSERT_FALSE(can_castle(position, WHITE, true));
    TEST_ASSERT_FALSE(can_castle(position, WHITE, false));
}

void test_can_castle_queenside_when_only_b_file_is_attacked(void) {
    set_up_castling();
    put(BLACK, ROOK, SQUARE('b', 4)); // The rook passes b1, the king does not
    TEST_ASSERT_TRUE(can_castle(position, WHITE, false));
}
