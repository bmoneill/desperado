#include "unity.h"

#include "transposition.h"
#include <stdint.h>

static TranspositionTable* table;

void                       setUp(void) {
    table = table_create(1);
    TEST_ASSERT_NOT_NULL(table);
}

void              tearDown(void) { table_destroy(table); }

static TableEntry make_entry(Move move, int score, int depth, Bound bound) {
    TableEntry entry = { move, score, depth, bound };
    return entry;
}

static void store(uint64_t key, TableEntry entry) { table_store(table, key, &entry); }

void        test_entries_are_returned_unchanged(void) {
    const TableEntry entries[] = {
        { 0x3FFFFF, 31000, 128, BOUND_EXACT },
        { 0, -31000, 0, BOUND_UPPER },
        { 0x1234, 0, 1, BOUND_LOWER },
    };
    for (uint64_t i = 0; i < 3; i++) {
        table_store(table, 1000 + i, &entries[i]);
    }
    for (uint64_t i = 0; i < 3; i++) {
        TableEntry found;
        TEST_ASSERT_TRUE(table_probe(table, 1000 + i, &found));
        TEST_ASSERT_EQUAL_HEX32(entries[i].move, found.move);
        TEST_ASSERT_EQUAL_INT(entries[i].score, found.score);
        TEST_ASSERT_EQUAL_INT(entries[i].depth, found.depth);
        TEST_ASSERT_EQUAL_INT(entries[i].bound, found.bound);
    }
}

void test_unknown_positions_are_not_found(void) {
    TableEntry found;
    TEST_ASSERT_FALSE(table_probe(table, 42, &found));
    store(42, make_entry(1, 2, 3, BOUND_EXACT));
    TEST_ASSERT_FALSE(table_probe(table, 42 | (1ULL << 63), &found)); // In the same bucket
    table_clear(table);
    TEST_ASSERT_FALSE(table_probe(table, 42, &found));
}

void test_known_move_is_kept(void) {
    TableEntry found;
    store(42, make_entry(7, 2, 3, BOUND_EXACT));
    store(42, make_entry(0, 5, 4, BOUND_UPPER));
    TEST_ASSERT_TRUE(table_probe(table, 42, &found));
    TEST_ASSERT_EQUAL_HEX32(7, found.move);
    TEST_ASSERT_EQUAL_INT(5, found.score);
}

void test_shallow_and_old_entries_are_replaced_first(void) {
    TableEntry found;
    // Keys that only differ in the top bits share a bucket, which has room for four
    for (uint64_t i = 0; i < 4; i++) {
        store(i << 60, make_entry(1, 0, 10 + (int) i, BOUND_EXACT));
    }
    store(4ULL << 60, make_entry(1, 0, 1, BOUND_EXACT));
    TEST_ASSERT_FALSE(table_probe(table, 0, &found));
    TEST_ASSERT_TRUE(table_probe(table, 1ULL << 60, &found));

    // Now everything is old, except for a new entry that is shallower than the old ones
    table_new_search(table);
    store(5ULL << 60, make_entry(1, 0, 0, BOUND_EXACT));
    store(6ULL << 60, make_entry(1, 0, 0, BOUND_EXACT));
    TEST_ASSERT_TRUE(table_probe(table, 5ULL << 60, &found));
    TEST_ASSERT_TRUE(table_probe(table, 6ULL << 60, &found));
}

void test_rejects_sizes_that_do_not_fit_in_size_t(void) {
    TEST_ASSERT_NULL(table_create(SIZE_MAX / (1024 * 1024) + 1));
}
