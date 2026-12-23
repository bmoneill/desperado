#ifndef DESPERADO_TRANSPOSITION_H
#define DESPERADO_TRANSPOSITION_H

#include "position.h"

#include <stdbool.h>
#include <stddef.h>

/**
 * Remembers the results of searching positions, which often come up again through a different order
 * of moves or in the next iteration of the search.
 */
typedef struct TranspositionTable TranspositionTable;

/** How the stored score relates to the real one */
typedef enum {
    BOUND_NONE  = 0,
    BOUND_LOWER = 1, // The score is at least this
    BOUND_UPPER = 2, // The score is at most this
    BOUND_EXACT = 3,
} Bound;

typedef struct {
    Move  move; // The best move, or 0 if it is not known
    int   score; // Between -32768 and 32767. Mates are counted from this position, not the root.
    int   depth; // Plies that were searched, up to 255
    Bound bound;
} TableEntry;

/**
 * Creates an empty table of at most `megabytes`, and at least 1 MB.
 *
 * @return NULL if there is not enough memory. Free the table with table_destroy.
 */
TranspositionTable* table_create(size_t megabytes);

void                table_destroy(TranspositionTable* table);

/** Forgets everything, such as for a new game */
void table_clear(TranspositionTable* table);

/** Makes entries from before this call be replaced first */
void table_new_search(TranspositionTable* table);

/**
 * Looks up the position with the given key.
 *
 * @return false if it is not in the table, in which case `entry` is left unchanged.
 */
bool table_probe(const TranspositionTable* table, uint64_t key, TableEntry* entry);

/** Remembers `entry`, possibly in place of a less valuable one */
void table_store(TranspositionTable* table, uint64_t key, const TableEntry* entry);

/** How full the table is with entries from the current search, from 0 to 1000 */
int table_usage(const TranspositionTable* table);

#endif
