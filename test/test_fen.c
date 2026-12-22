#include "unity.h"

#include "fen.h"
#include "movement.h"

#include <string.h>

Position    p;

void        setUp(void) { memset(&p, 0, sizeof(Position)); }

void        tearDown(void) {}

static void assert_round_trip(const char* fen) {
    char buffer[FEN_BUFFER_SIZE];

    TEST_ASSERT_TRUE_MESSAGE(position_from_fen(&p, fen), fen);
    TEST_ASSERT_TRUE_MESSAGE(position_to_fen(&p, buffer, sizeof(buffer)), fen);
    TEST_ASSERT_EQUAL_STRING(fen, buffer);
}

static void assert_rejected(const char* fen) {
    Position before;
    memset(&p, 0xA5, sizeof(Position));
    before = p;

    TEST_ASSERT_FALSE_MESSAGE(position_from_fen(&p, fen), fen);
    TEST_ASSERT_EQUAL_MEMORY_MESSAGE(&before, &p, sizeof(Position), fen);
}

void test_start_position(void) {
    TEST_ASSERT_TRUE(position_from_fen(&p, START_FEN));

    TEST_ASSERT_EQUAL_HEX64(0x000000000000FF00ULL, p.bitboards[WHITE * 6 + PAWN]);
    TEST_ASSERT_EQUAL_HEX64(0x00FF000000000000ULL, p.bitboards[BLACK * 6 + PAWN]);
    TEST_ASSERT_EQUAL_HEX64(1ULL << SQUARE('e', 1), p.bitboards[WHITE * 6 + KING]);
    TEST_ASSERT_EQUAL_HEX64(1ULL << SQUARE('d', 8), p.bitboards[BLACK * 6 + QUEEN]);
    TEST_ASSERT_EQUAL_HEX32(0x3C0, p.state_flags);
    TEST_ASSERT_EQUAL_UINT16(0, p.halfmove_clock);
    TEST_ASSERT_EQUAL_UINT16(1, p.fullmove_number);
}

void test_en_passant_square_is_stored(void) {
    TEST_ASSERT_TRUE(
        position_from_fen(&p, "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1"));
    // Available, 3rd rank, e-file, black to move
    TEST_ASSERT_EQUAL_HEX32(0x3C0 | BLACK_TO_MOVE_FLAG | EN_PASSANT_AVAILABLE_FLAG | 4,
                            p.state_flags);
}

void test_valid_positions_round_trip(void) {
    assert_round_trip(START_FEN);
    assert_round_trip("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
    assert_round_trip("8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1");
    assert_round_trip("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1");
    assert_round_trip("rnbqkbnr/pp1ppppp/8/2p5/4P3/8/PPPP1PPP/RNBQKBNR w KQkq c6 0 2");
    assert_round_trip("r3k2r/8/8/8/8/8/8/R3K2R b Kq - 99 65535");
    // The side to move may be in check
    assert_round_trip("4k3/8/8/8/8/8/4r3/4K3 w - - 0 1");
    // Nine queens, all but one from promotion
    assert_round_trip("QQQQk3/QQQQ4/8/8/8/8/8/Q3K3 b - - 0 1");
}

void test_malformed_strings_are_rejected(void) {
    assert_rejected("");
    assert_rejected("4k3/8/8/8/8/8/8/4K3 w - -");
    assert_rejected("4k3/8/8/8/8/8/8/4K3 w - - 0");
    assert_rejected("4k3/8/8/8/8/8/8/4K3 w - - 0 1 ");
    assert_rejected(" 4k3/8/8/8/8/8/8/4K3 w - - 0 1");
    assert_rejected("4k3/8/8/8/8/8/8/4K3  w - - 0 1");
    assert_rejected("4k3/8/8/8/8/8/4K3 w - - 0 1");
    assert_rejected("4k3/8/8/8/8/8/8/8/4K3 w - - 0 1");
    assert_rejected("4k3/7/8/8/8/8/8/4K3 w - - 0 1");
    assert_rejected("4k3/9/8/8/8/8/8/4K3 w - - 0 1");
    assert_rejected("4k3/44/8/8/8/8/8/4K3 w - - 0 1");
    assert_rejected("4k3/8p/8/8/8/8/8/4K3 w - - 0 1");
    assert_rejected("4k3/pppppppp1/8/8/8/8/8/4K3 w - - 0 1");
    assert_rejected("4k3/7x/8/8/8/8/8/4K3 w - - 0 1");
    assert_rejected("4k3/8/8/8/8/8/8/4K3 x - - 0 1");
    assert_rejected("4k3/8/8/8/8/8/8/4K3 w  - 0 1");
    assert_rejected("r3k2r/8/8/8/8/8/8/R3K2R w QK - 0 1");
    assert_rejected("r3k2r/8/8/8/8/8/8/R3K2R w KK - 0 1");
    assert_rejected("4k3/8/8/8/8/8/8/4K3 w - e4 0 1");
    assert_rejected("4k3/8/8/8/8/8/8/4K3 w - i6 0 1");
    assert_rejected("4k3/8/8/8/8/8/8/4K3 w - - -1 1");
    assert_rejected("4k3/8/8/8/8/8/8/4K3 w - - 0 0");
    assert_rejected("4k3/8/8/8/8/8/8/4K3 w - - 65536 1");
    assert_rejected("4k3/8/8/8/8/8/8/4K3 w - - 0 99999999999999999999");
    assert_rejected("4k3/8/8/8/8/8/8/4K3 w - - 0 1x");
}

void test_impossible_material_is_rejected(void) {
    assert_rejected("8/8/8/8/8/8/8/4K3 w - - 0 1");
    assert_rejected("4k3/8/8/8/8/8/8/8 w - - 0 1");
    assert_rejected("4k3/8/8/8/8/8/8/3KK3 w - - 0 1");
    assert_rejected("4k2P/8/8/8/8/8/8/4K3 w - - 0 1");
    assert_rejected("4k3/8/8/8/8/8/8/p3K3 w - - 0 1");
    assert_rejected("4k3/8/8/8/8/P7/PPPPPPPP/4K3 w - - 0 1");
    // Three knights and eight pawns
    assert_rejected("4k3/8/8/8/8/8/PPPPPPPP/NNN1K3 w - - 0 1");
}

void test_side_that_just_moved_may_not_be_in_check(void) {
    assert_rejected("4k3/8/8/8/8/8/4r3/4K3 b - - 0 1");
    // Adjacent kings
    assert_rejected("8/8/8/8/8/8/4k3/4K3 w - - 0 1");
}

void test_castling_rights_need_king_and_rook_at_home(void) {
    assert_rejected("4k3/8/8/8/8/8/8/4K3 w K - 0 1");
    assert_rejected("4k3/8/8/8/8/8/8/R2K3R w K - 0 1");
    assert_rejected("4k3/8/8/8/8/8/8/4K2R w Q - 0 1");
    assert_rejected("4k3/8/8/8/8/8/8/4K2r w K - 0 1");
    assert_rejected("4k3/8/8/8/8/8/8/4K3 w k - 0 1");
}

void test_inconsistent_en_passant_is_rejected(void) {
    // No pawn to capture
    assert_rejected("4k3/8/8/8/8/8/8/4K3 b - e3 0 1");
    // Wrong rank for the side to move
    assert_rejected("4k3/8/8/8/4P3/8/8/4K3 w - e3 0 1");
    // Target square occupied
    assert_rejected("4k3/8/8/8/4P3/4N3/8/4K3 b - e3 0 1");
    // Starting square still occupied
    assert_rejected("4k3/8/8/8/4P3/8/4P3/4K3 b - e3 0 1");
}

void test_zeroed_counters_are_written_as_a_valid_fen(void) {
    char buffer[FEN_BUFFER_SIZE];

    TEST_ASSERT_TRUE(position_to_fen(&p, buffer, sizeof(buffer)));
    TEST_ASSERT_EQUAL_STRING("8/8/8/8/8/8/8/8 w - - 0 1", buffer);
}

void test_writing_needs_a_large_enough_buffer(void) {
    char buffer[FEN_BUFFER_SIZE] = "unchanged";
    TEST_ASSERT_TRUE(position_from_fen(&p, START_FEN));

    TEST_ASSERT_FALSE(position_to_fen(&p, buffer, strlen(START_FEN)));
    TEST_ASSERT_EQUAL_STRING("unchanged", buffer);
    TEST_ASSERT_TRUE(position_to_fen(&p, buffer, strlen(START_FEN) + 1));
    TEST_ASSERT_EQUAL_STRING(START_FEN, buffer);
}
