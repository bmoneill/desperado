#include "unity.h"

#include "evaluation.h"
#include "fen.h"

void       setUp(void) {}

void       tearDown(void) {}

static int score(const char* fen) {
    Position position;
    TEST_ASSERT_TRUE_MESSAGE(position_from_fen(&position, fen), fen);
    return evaluate(&position);
}

// Swaps the colors of the pieces, flips the board top to bottom and passes the move
static Position mirror(const Position* position) {
    Position mirrored = *position;
    for (int i = 0; i < 12; i++) {
        uint64_t flipped = 0;
        for (int square = 0; square < 64; square++) {
            if (position->bitboards[i] & (1ULL << square)) {
                flipped |= 1ULL << (square ^ 56);
            }
        }
        mirrored.bitboards[(i + 6) % 12] = flipped;
    }
    mirrored.state_flags ^= BLACK_TO_MOVE_FLAG;
    return mirrored;
}

void test_starting_position_is_equal(void) { TEST_ASSERT_EQUAL_INT(0, score(START_FEN)); }

void test_mirrored_position_has_the_same_score(void) {
    const char* fens[] = {
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
        "r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 2 3",
        "4k3/8/8/8/3N4/8/8/4K3 b - - 0 1",
    };

    for (size_t i = 0; i < sizeof(fens) / sizeof(fens[0]); i++) {
        Position position;
        TEST_ASSERT_TRUE(position_from_fen(&position, fens[i]));
        Position mirrored = mirror(&position);
        TEST_ASSERT_NOT_EQUAL(0, evaluate(&position));
        TEST_ASSERT_EQUAL_INT_MESSAGE(evaluate(&position), evaluate(&mirrored), fens[i]);
    }
}

void test_score_is_from_the_side_to_moves_perspective(void) {
    int white = score("4k3/8/8/8/8/8/8/R3K3 w - - 0 1");
    int black = score("4k3/8/8/8/8/8/8/R3K3 b - - 0 1");
    TEST_ASSERT_GREATER_THAN_INT(0, white);
    TEST_ASSERT_EQUAL_INT(-white, black);
}

void test_an_extra_piece_is_better_for_its_owner(void) {
    // The starting position without one of black's pieces, and then without one of white's
    const char* white_ahead[] = {
        "rnbqkbnr/ppp1pppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
        "r1bqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
        "rn1qkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
        "1nbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQk - 0 1",
        "rnb1kbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
    };
    const char* black_ahead[] = {
        "rnbqkbnr/pppppppp/8/8/8/8/PPP1PPPP/RNBQKBNR w KQkq - 0 1",
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/R1BQKBNR w KQkq - 0 1",
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RN1QKBNR w KQkq - 0 1",
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/1NBQKBNR w Kkq - 0 1",
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNB1KBNR w KQkq - 0 1",
    };

    for (int i = 0; i < 5; i++) {
        TEST_ASSERT_GREATER_THAN_INT_MESSAGE(0, score(white_ahead[i]), white_ahead[i]);
        TEST_ASSERT_LESS_THAN_INT_MESSAGE(0, score(black_ahead[i]), black_ahead[i]);
    }
}

// The next three would fail if the tables were read upside down or by the wrong piece

void test_knight_prefers_the_center(void) {
    TEST_ASSERT_GREATER_THAN_INT(score("4k3/8/8/8/8/8/8/N3K3 w - - 0 1"),
                                 score("4k3/8/8/8/3N4/8/8/4K3 w - - 0 1"));
}

void test_pawn_prefers_to_be_near_promotion(void) {
    TEST_ASSERT_GREATER_THAN_INT(score("7k/8/8/8/8/8/P7/4K3 w - - 0 1"),
                                 score("7k/P7/8/8/8/8/8/4K3 w - - 0 1"));
    TEST_ASSERT_GREATER_THAN_INT(score("4k3/p7/8/8/8/8/8/7K b - - 0 1"),
                                 score("4k3/8/8/8/8/8/p7/7K b - - 0 1"));
}

void test_king_hides_in_the_middlegame_and_centralizes_in_the_endgame(void) {
    TEST_ASSERT_GREATER_THAN_INT(score("rnbq1rk1/pppppppp/8/8/3K4/8/PPPPPPPP/RNBQ1R2 w - - 0 1"),
                                 score("rnbq1rk1/pppppppp/8/8/8/8/PPPPPPPP/RNBQ1RK1 w - - 0 1"));
    TEST_ASSERT_GREATER_THAN_INT(score("6k1/5ppp/8/8/8/8/5PPP/6K1 w - - 0 1"),
                                 score("6k1/5ppp/8/8/3K4/8/5PPP/8 w - - 0 1"));
}

void test_bishop_pair_is_worth_more_than_two_bishops(void) {
    int both   = score("4k3/pppp4/8/8/8/8/PPPP4/2B1KB2 w - - 0 1");
    int first  = score("4k3/pppp4/8/8/8/8/PPPP4/2B1K3 w - - 0 1");
    int second = score("4k3/pppp4/8/8/8/8/PPPP4/4KB2 w - - 0 1");
    TEST_ASSERT_GREATER_THAN_INT(first + second, both);
}

void test_pawn_structure(void) {
    // Isolated and doubled on the a-file, instead of side by side
    TEST_ASSERT_GREATER_THAN_INT(score("4k3/8/8/8/8/P7/P7/4K3 w - - 0 1"),
                                 score("4k3/8/8/8/8/P7/1P6/4K3 w - - 0 1"));
    // The black pawn only stops the white one if it is close enough
    TEST_ASSERT_GREATER_THAN_INT(
        score("4k3/6p1/8/5P2/8/8/8/4K3 w - - 0 1") - score("4k3/6p1/8/8/8/8/8/4K3 w - - 0 1"),
        score("4k3/p7/8/5P2/8/8/8/4K3 w - - 0 1") - score("4k3/p7/8/8/8/8/8/4K3 w - - 0 1"));
}

void test_rook_prefers_an_open_file(void) {
    TEST_ASSERT_GREATER_THAN_INT(score("4k3/pppp4/8/8/8/8/PPPP4/3RK3 w - - 0 1"),
                                 score("4k3/pppp4/8/8/8/8/PPPP4/4KR2 w - - 0 1"));
}

void test_pawns_protect_the_king(void) {
    // The same pawns, but too far up to be of use
    TEST_ASSERT_GREATER_THAN_INT(score("rnbq1rk1/pppppppp/8/8/5PPP/8/PPPPP3/RNBQ1RK1 w - - 0 1"),
                                 score("rnbq1rk1/pppppppp/8/8/8/8/PPPPPPPP/RNBQ1RK1 w - - 0 1"));
}

void test_extra_queens_do_not_exceed_the_middlegame(void) {
    // Six queens are already a full middlegame, so with a seventh a king move is worth the same
    // (it stands where the king is not in its way, which would affect its mobility)
    int six_queens
        = score("7k/8/8/8/8/8/QQQQQQ2/6K1 b - - 0 1") - score("7k/8/8/8/8/8/QQQQQQ2/4K3 b - - 0 1");
    int seven_queens = score("7k/8/8/8/8/Q7/QQQQQQ2/6K1 b - - 0 1")
                       - score("7k/8/8/8/8/Q7/QQQQQQ2/4K3 b - - 0 1");
    TEST_ASSERT_NOT_EQUAL(0, six_queens);
    TEST_ASSERT_EQUAL_INT(six_queens, seven_queens);
}
