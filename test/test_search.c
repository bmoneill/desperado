#include "unity.h"

#include "evaluation.h"
#include "fen.h"
#include "movement.h"
#include "notation.h"
#include "search.h"

#define MATE_IN_TWO "kbK5/pp6/1P6/8/8/8/8/R7 w - - 0 1"
#define KIWIPETE    "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1"
#define ENDGAME     "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1"

static Position     position;

void                setUp(void) {}

void                tearDown(void) {}

static SearchResult search(const char* fen, int depth) {
    TEST_ASSERT_TRUE_MESSAGE(position_from_fen(&position, fen), fen);
    SearchLimits limits = { 0 };
    limits.depth        = depth;
    return search_position(&position, &limits);
}

static void check_move(uint64_t from, uint64_t to, Move move) {
    TEST_ASSERT_EQUAL_INT(from, move & 0x3F);
    TEST_ASSERT_EQUAL_INT(to, (move >> 6) & 0x3F);
}

void test_finds_mate_in_one(void) {
    for (int depth = 1; depth <= 3; depth++) {
        SearchResult result = search("6k1/5ppp/8/8/8/8/8/R3K3 w - - 0 1", depth);
        check_move(SQUARE('a', 1), SQUARE('a', 8), result.best_move);
        TEST_ASSERT_EQUAL_INT(MATE_SCORE - 1, result.score);
    }
}

void test_finds_mate_in_one_as_black(void) {
    SearchResult result = search("r3k3/8/8/8/8/8/5PPP/6K1 b - - 0 1", 2);
    check_move(SQUARE('a', 8), SQUARE('a', 1), result.best_move);
    TEST_ASSERT_EQUAL_INT(MATE_SCORE - 1, result.score);
}

void test_finds_mate_in_two(void) {
    SearchResult result = search(MATE_IN_TWO, 3);
    check_move(SQUARE('a', 1), SQUARE('a', 6), result.best_move);
    TEST_ASSERT_EQUAL_INT(MATE_SCORE - 3, result.score);
}

void test_being_mated_is_a_negative_mate_score(void) {
    // The mate in two after its first move
    SearchResult result = search("kbK5/pp6/RP6/8/8/8/8/8 b - - 1 1", 3);
    TEST_ASSERT_EQUAL_INT(-(MATE_SCORE - 2), result.score);
    TEST_ASSERT_NOT_EQUAL(0, result.best_move);
}

void test_checkmated_side_has_no_move(void) {
    SearchResult result = search("R5k1/5ppp/8/8/8/8/8/4K3 b - - 0 1", 3);
    TEST_ASSERT_EQUAL_HEX32(0, result.best_move);
    TEST_ASSERT_EQUAL_INT(-MATE_SCORE, result.score);
}

void test_stalemated_side_has_no_move(void) {
    SearchResult result = search("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1", 3);
    TEST_ASSERT_EQUAL_HEX32(0, result.best_move);
    TEST_ASSERT_EQUAL_INT(0, result.score);
}

void test_avoids_stalemating_when_winning(void) {
    // Qf7 is stalemate, and Qf8 is mate
    SearchResult result = search("7k/8/6K1/8/8/8/8/5Q2 w - - 0 1", 2);
    check_move(SQUARE('f', 1), SQUARE('f', 8), result.best_move);
    TEST_ASSERT_EQUAL_INT(MATE_SCORE - 1, result.score);
}

void test_losing_side_goes_for_stalemate(void) {
    // White is behind, and taking the queen saves the game even though it ends it at once
    SearchResult result = search("7k/7P/6K1/8/8/8/8/5q1R w - - 0 1", 2);
    check_move(SQUARE('h', 1), SQUARE('f', 1), result.best_move);
    TEST_ASSERT_EQUAL_INT(0, result.score);
}

void test_wins_a_hanging_queen(void) {
    for (int depth = 1; depth <= 3; depth++) {
        SearchResult result = search("4k3/8/8/3q4/8/8/8/3RK3 w - - 0 1", depth);
        check_move(SQUARE('d', 1), SQUARE('d', 5), result.best_move);
        TEST_ASSERT_GREATER_THAN_INT(300, result.score);
    }
}

void test_draws_by_insufficient_material(void) {
    // The only move leaves two lone kings
    SearchResult result = search("7k/8/8/8/8/8/1q6/K7 w - - 0 1", 3);
    TEST_ASSERT_EQUAL_INT(0, result.score);
    TEST_ASSERT_NOT_EQUAL(0, result.best_move);
}

void test_fifty_move_rule(void) {
    // White is a queen up, but there is no time left to use it, unless the last move is mate
    TEST_ASSERT_EQUAL_INT(0, search("7k/8/8/8/8/8/Q7/K7 w - - 99 80", 3).score);
    TEST_ASSERT_GREATER_THAN_INT(500, search("7k/8/8/8/8/8/Q7/K7 w - - 10 80", 3).score);
    TEST_ASSERT_EQUAL_INT(MATE_SCORE - 1, search("7k/8/6K1/8/8/8/8/5Q2 w - - 99 80", 3).score);
}

void test_goes_for_perpetual_check(void) {
    // White is far behind, but the queen can check on e8 and h5 forever
    SearchResult result = search("6k1/6p1/8/7Q/8/8/1qrr2PP/7K w - - 0 1", 5);
    TEST_ASSERT_EQUAL_INT(0, result.score);
}

void test_third_occurrence_in_the_game_is_a_draw(void) {
    // Kb1 would bring about a position that has already occurred twice
    TEST_ASSERT_TRUE(position_from_fen(&position, "7k/8/8/8/8/8/Q7/1K6 b - - 20 80"));
    uint64_t repeated = position.key;
    TEST_ASSERT_TRUE(position_from_fen(&position, "7k/8/8/8/8/8/Q7/K7 w - - 19 80"));

    uint64_t     history[8] = { 0, repeated, 0, 0, 0, repeated, 0, 0 };
    SearchLimits limits     = { 0 };
    limits.depth            = 1;
    limits.history          = history;
    limits.history_count    = 8;
    SearchResult result     = search_position(&position, &limits);
    TEST_ASSERT_GREATER_THAN_INT(500, result.score);
    TEST_ASSERT_NOT_EQUAL(SQUARE('b', 1), (result.best_move >> 6) & 0x3F);
}

void test_position_is_left_unchanged(void) {
    char fen[FEN_BUFFER_SIZE];
    search(KIWIPETE, 2);
    TEST_ASSERT_TRUE(position_to_fen(&position, fen, sizeof(fen)));
    TEST_ASSERT_EQUAL_STRING(KIWIPETE, fen);
}

void test_does_not_take_a_defended_pawn_with_the_queen(void) {
    // Stopping right after the capture would look like winning a pawn
    SearchResult result = search("4k3/8/2p5/3p4/8/8/8/3QK3 w - - 0 1", 1);
    TEST_ASSERT_NOT_EQUAL(SQUARE('d', 5), (result.best_move >> 6) & 0x3F);
}

void test_takes_with_the_promoting_pawn(void) {
    SearchResult result = search("1r2k3/P7/8/8/8/8/8/4K3 w - - 0 1", 1);
    check_move(SQUARE('a', 7), SQUARE('b', 8), result.best_move);
    TEST_ASSERT_EQUAL_INT(QUEEN, ((result.best_move >> 12) & 0x03) + KNIGHT);
}

void test_captures_do_not_explode(void) {
    // Without move ordering, this takes millions of nodes
    TEST_ASSERT_LESS_THAN_UINT64(50000, search(KIWIPETE, 1).nodes);
}

void test_stops_at_the_node_limit(void) {
    TEST_ASSERT_TRUE(position_from_fen(&position, START_FEN));
    for (uint64_t nodes = 100; nodes <= 100000; nodes *= 10) {
        SearchLimits limits = { 0 };
        limits.nodes        = nodes;
        SearchResult result = search_position(&position, &limits);
        TEST_ASSERT_LESS_OR_EQUAL_UINT64(nodes, result.nodes);
        TEST_ASSERT_GREATER_THAN_INT(0, result.depth);

        // The unfinished depth must not have affected the result
        SearchResult completed = search(START_FEN, result.depth);
        TEST_ASSERT_EQUAL_INT(result.depth, completed.depth);
        TEST_ASSERT_EQUAL_HEX32(completed.best_move, result.best_move);
        TEST_ASSERT_EQUAL_INT(completed.score, result.score);
    }
}

void test_has_a_move_even_with_a_tiny_node_limit(void) {
    TEST_ASSERT_TRUE(position_from_fen(&position, KIWIPETE));
    SearchLimits limits = { 0 };
    limits.nodes        = 1;
    SearchResult result = search_position(&position, &limits);
    TEST_ASSERT_EQUAL_INT(1, result.depth);
    TEST_ASSERT_NOT_EQUAL(0, result.best_move);
}

void test_stops_once_the_fastest_mate_is_found(void) {
    SearchResult result = search(MATE_IN_TWO, 0); // No limit
    TEST_ASSERT_EQUAL_INT(MATE_SCORE - 3, result.score);
    TEST_ASSERT_EQUAL_INT(3, result.depth);
}

static int reference_quiescence(Position* node, int ply) {
    Move moves[MAX_MOVES];
    int  count;
    int  best_score;
    if (is_in_check(node, SIDE_TO_MOVE(node))) {
        count      = generate_legal_moves(node, moves);
        best_score = -(MATE_SCORE - ply);
    } else {
        count      = generate_legal_captures(node, moves);
        best_score = evaluate(node);
    }

    for (int i = 0; i < count; i++) {
        Position next = *node;
        execute_move(&next, moves[i]);
        int score = -reference_quiescence(&next, ply + 1);
        if (score > best_score) {
            best_score = score;
        }
    }
    return best_score;
}

// The same search, but without skipping any moves
static int reference(Position* node, int depth, int ply) {
    if (depth == 0) {
        return reference_quiescence(node, ply);
    }

    Move moves[MAX_MOVES];
    int  count = generate_legal_moves(node, moves);
    if (count == 0) {
        return is_in_check(node, SIDE_TO_MOVE(node)) ? -(MATE_SCORE - ply) : 0;
    }
    int best_score = -MATE_SCORE;
    for (int i = 0; i < count; i++) {
        Position next = *node;
        execute_move(&next, moves[i]);
        int score = -reference(&next, depth - 1, ply + 1);
        if (score > best_score) {
            best_score = score;
        }
    }
    return best_score;
}

void test_pruning_does_not_change_the_score(void) {
    // Without pruning, the captures from the starting position explode at depth 3
    const struct {
        const char* fen;
        int         max_depth;
    } cases[] = { { START_FEN, 2 }, { ENDGAME, 3 }, { MATE_IN_TWO, 3 } };

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        for (int depth = 1; depth <= cases[i].max_depth; depth++) {
            TEST_ASSERT_TRUE_MESSAGE(position_from_fen(&position, cases[i].fen), cases[i].fen);
            SearchLimits limits = { 0 };
            limits.depth        = depth;
            limits.full_width   = true;
            int score           = search_position(&position, &limits).score;
            TEST_ASSERT_EQUAL_INT_MESSAGE(reference(&position, depth, 0), score, cases[i].fen);
        }
    }
}

void test_table_does_not_change_mates_and_saves_nodes(void) {
    TranspositionTable* table = table_create(1);
    TEST_ASSERT_NOT_NULL(table);

    TEST_ASSERT_TRUE(position_from_fen(&position, MATE_IN_TWO));
    SearchLimits limits = { 0 };
    limits.depth        = 5;
    limits.table        = table;
    for (int i = 0; i < 2; i++) { // The second time with what is left from the first
        SearchResult result = search_position(&position, &limits);
        check_move(SQUARE('a', 1), SQUARE('a', 6), result.best_move);
        TEST_ASSERT_EQUAL_INT(MATE_SCORE - 3, result.score);
    }

    // This endgame is full of transpositions
    SearchResult without = search("8/k7/3p4/p2P1p2/P2P1P2/8/8/K7 w - - 0 1", 9);
    limits.depth         = 9;
    SearchResult with    = search_position(&position, &limits);
    TEST_ASSERT_EQUAL_INT(9, with.depth);
    TEST_ASSERT_LESS_THAN_UINT64(without.nodes / 2, with.nodes);

    table_destroy(table);
}

void test_losing_captures_do_not_hide_winning_ones(void) {
    // The rook on d8 is defended once and attacked twice, so the exchange wins a rook
    SearchResult result = search("3r2k1/5ppp/8/8/8/8/3R1PPP/3R2K1 w - - 0 1", 1);
    check_move(SQUARE('d', 2), SQUARE('d', 8), result.best_move);
}

void test_wins_by_zugzwang(void) {
    // Black's king steps aside, and white's has to leave the pawn's path
    TEST_ASSERT_GREATER_THAN_INT(500, search("8/8/8/8/8/3k4/3p4/3K4 b - - 0 1", 8).score);
}

void test_noise_depends_on_the_seed(void) {
    TEST_ASSERT_TRUE(position_from_fen(&position, START_FEN));
    SearchLimits limits = { 0 };
    limits.depth        = 1;
    limits.noise        = 200;
    int first           = search_position(&position, &limits).score;
    TEST_ASSERT_EQUAL_INT(first, search_position(&position, &limits).score);

    bool differs = false;
    for (limits.noise_seed = 1; limits.noise_seed < 10; limits.noise_seed++) {
        differs = differs || search_position(&position, &limits).score != first;
    }
    TEST_ASSERT_TRUE(differs);

    // It does not hide a mate
    TEST_ASSERT_TRUE(position_from_fen(&position, "6k1/5ppp/8/8/8/8/8/R3K3 w - - 0 1"));
    TEST_ASSERT_EQUAL_INT(MATE_SCORE - 1, search_position(&position, &limits).score);
}

void test_several_threads_find_the_same_mate(void) {
    TranspositionTable* table = table_create(1);
    TEST_ASSERT_NOT_NULL(table);
    TEST_ASSERT_TRUE(position_from_fen(&position, MATE_IN_TWO));

    SearchLimits limits = { 0 };
    limits.depth        = 6;
    limits.table        = table;
    limits.threads      = 4;
    for (int i = 0; i < 20; i++) {
        table_clear(table);
        SearchResult result = search_position(&position, &limits);
        check_move(SQUARE('a', 1), SQUARE('a', 6), result.best_move);
        TEST_ASSERT_EQUAL_INT(MATE_SCORE - 3, result.score);
    }
    table_destroy(table);
}

static bool stop_at_once(void* context) { return true; }

void        test_being_asked_to_stop_still_returns_a_move(void) {
    TEST_ASSERT_TRUE(position_from_fen(&position, KIWIPETE));
    SearchLimits limits = { 0 };
    limits.should_stop  = stop_at_once;
    SearchResult result = search_position(&position, &limits);
    TEST_ASSERT_EQUAL_INT(1, result.depth);
    TEST_ASSERT_NOT_EQUAL(0, result.best_move);
}

// Captures alone would take more than a million nodes here
#define MANY_QUEENS "3r4/P4knb/Q1n4p/4Pr2/1bpP2p1/2B1Rp2/B2KNNp1/q5QR w - - 0 66"

static void check_cut_short(const SearchLimits* limits) {
    TEST_ASSERT_TRUE(position_from_fen(&position, MANY_QUEENS));
    SearchResult result = search_position(&position, limits);
    TEST_ASSERT_LESS_THAN_UINT64(200000, result.nodes);
    TEST_ASSERT_EQUAL_INT(0, result.depth);

    Move moves[MAX_MOVES];
    int  count = generate_legal_moves(&position, moves);
    bool found = false;
    for (int i = 0; i < count; i++) {
        found = found || moves[i] == result.best_move;
    }
    TEST_ASSERT_TRUE(found);
    TEST_ASSERT_GREATER_THAN_INT(0, result.pv_length);
    TEST_ASSERT_EQUAL_UINT32(result.best_move, result.pv[0]);
}

void test_limits_apply_to_depth_1(void) {
    SearchLimits nodes = { 0 };
    nodes.nodes        = 100;
    check_cut_short(&nodes);

    SearchLimits time = { 0 };
    time.time_ms      = 1;
    check_cut_short(&time);

    SearchLimits stop = { 0 };
    stop.should_stop  = stop_at_once;
    check_cut_short(&stop);
}

void test_stops_when_out_of_time(void) {
    TEST_ASSERT_TRUE(position_from_fen(&position, KIWIPETE));
    SearchLimits limits = { 0 };
    limits.time_ms      = 100;
    SearchResult result = search_position(&position, &limits); // Would not return without a limit
    TEST_ASSERT_NOT_EQUAL(0, result.best_move);
}

static void record_depth(const SearchResult* result, uint64_t elapsed_ms, void* context) {
    int* reported = context;
    TEST_ASSERT_EQUAL_INT(*reported + 1, result->depth);
    *reported = result->depth;
}

void test_reports_each_completed_depth(void) {
    TEST_ASSERT_TRUE(position_from_fen(&position, START_FEN));
    int          reported = 0;
    SearchLimits limits   = { 0 };
    limits.depth          = 3;
    limits.on_depth       = record_depth;
    limits.context        = &reported;
    search_position(&position, &limits);
    TEST_ASSERT_EQUAL_INT(3, reported);
}

void test_fifty_move_rule_at_shallow_depths(void) {
    TEST_ASSERT_EQUAL_INT(0, search("7k/8/8/8/8/8/Q7/K7 w - - 99 80", 1).score);
}

void test_drawn_root_scores_zero_but_has_a_move(void) {
    SearchResult result = search("7k/8/8/8/8/8/Q7/K7 w - - 100 80", 3);
    TEST_ASSERT_EQUAL_INT(0, result.score);
    TEST_ASSERT_NOT_EQUAL(0, result.best_move);
}

void test_only_searches_the_allowed_root_moves(void) {
    TEST_ASSERT_TRUE(position_from_fen(&position, START_FEN));
    Move         allowed   = move_from_text(&position, "a2a3");
    SearchLimits limits    = { 0 };
    limits.depth           = 3;
    limits.root_moves      = &allowed;
    limits.root_move_count = 1;
    TEST_ASSERT_EQUAL_UINT32(allowed, search_position(&position, &limits).best_move);
}

void test_draws_do_not_exceed_the_node_limit(void) {
    // Every move reaches the fifty-move rule, so the tree below the root is only drawn leaves
    TEST_ASSERT_TRUE(position_from_fen(&position, "7k/8/8/8/8/8/Q7/K7 w - - 99 80"));
    SearchLimits limits = { 0 };
    limits.depth        = 1;
    uint64_t first      = search_position(&position, &limits).nodes;

    limits.depth        = 4;
    limits.nodes        = first + 3;
    TEST_ASSERT_EQUAL_UINT64(limits.nodes, search_position(&position, &limits).nodes);
}
