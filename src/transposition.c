#include "transposition.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// Entries that a position can be stored in
#define BUCKET_SIZE 4

// Entries are packed into 64 bits:
// Bits 0-21: move, of which bits 20 and 21 are not in use
// Bits 22-37: score, plus 32768
// Bits 38-45: depth
// Bits 46-47: bound
// Bits 48-55: the search it is from
//
// `check` is the key combined with `data`. Several threads may use the table without locks, and if
// one reads an entry while another is writing it, the two will not match.
typedef struct {
    uint64_t check;
    uint64_t data;
} Slot;

struct TranspositionTable {
    Slot*   slots;
    size_t  bucket_count; // A power of two
    uint8_t generation; // Of the current search
};

static uint64_t load(const uint64_t* value) { return __atomic_load_n(value, __ATOMIC_RELAXED); }

static void     store(uint64_t* value, uint64_t new_value) {
    __atomic_store_n(value, new_value, __ATOMIC_RELAXED);
}

static int     depth_of(uint64_t data) { return (int) ((data >> 38) & 0xFF); }

static uint8_t generation_of(uint64_t data) { return (uint8_t) (data >> 48); }

static Slot*   find_bucket(const TranspositionTable* table, uint64_t key) {
    return &table->slots[(key & (table->bucket_count - 1)) * BUCKET_SIZE];
}

TranspositionTable* table_create(size_t megabytes) {
    if (megabytes > SIZE_MAX / (1024 * 1024)) {
        return NULL; // The number of bytes does not fit in size_t, as can happen on 32-bit systems
    }

    size_t available    = (megabytes > 0 ? megabytes : 1) * 1024 * 1024;
    size_t bucket_count = 1;
    // Divides rather than multiplies, which could overflow
    while (bucket_count <= available / (2 * BUCKET_SIZE * sizeof(Slot))) {
        bucket_count *= 2;
    }

    TranspositionTable* table = malloc(sizeof(TranspositionTable));
    if (table == NULL) {
        return NULL;
    }
    table->slots        = calloc(bucket_count * BUCKET_SIZE, sizeof(Slot));
    table->bucket_count = bucket_count;
    table->generation   = 0;
    if (table->slots == NULL) {
        free(table);
        return NULL;
    }
    return table;
}

void table_destroy(TranspositionTable* table) {
    if (table != NULL) {
        free(table->slots);
        free(table);
    }
}

void table_clear(TranspositionTable* table) {
    memset(table->slots, 0, table->bucket_count * BUCKET_SIZE * sizeof(Slot));
    table->generation = 0;
}

void table_new_search(TranspositionTable* table) { table->generation++; }

bool table_probe(const TranspositionTable* table, uint64_t key, TableEntry* entry) {
    const Slot* bucket = find_bucket(table, key);
    for (int i = 0; i < BUCKET_SIZE; i++) {
        uint64_t data = load(&bucket[i].data);
        if (data != 0 && (load(&bucket[i].check) ^ data) == key) {
            entry->move  = (Move) (data & 0x3FFFFF);
            entry->score = (int) ((data >> 22) & 0xFFFF) - 32768;
            entry->depth = depth_of(data);
            entry->bound = (Bound) ((data >> 46) & 0x3);
            return true;
        }
    }
    return false;
}

void table_store(TranspositionTable* table, uint64_t key, const TableEntry* entry) {
    Slot* bucket     = find_bucket(table, key);
    Slot* target     = bucket;
    int   best_value = 0;
    Move  move       = entry->move;

    for (int i = 0; i < BUCKET_SIZE; i++) {
        uint64_t data = load(&bucket[i].data);
        if (data != 0 && (load(&bucket[i].check) ^ data) == key) {
            target = &bucket[i];
            if (move == 0) {
                move = (Move) (data & 0x3FFFFF); // Better than nothing
            }
            break;
        }

        // Replace the entry that took the least work, but any from an earlier search before that
        int value = data == 0 ? -1 : depth_of(data) + 1;
        if (data != 0 && generation_of(data) == table->generation) {
            value += 256;
        }
        if (i == 0 || value < best_value) {
            target     = &bucket[i];
            best_value = value;
        }
    }

    uint64_t data = (uint64_t) move | ((uint64_t) (entry->score + 32768) << 22)
                    | ((uint64_t) entry->depth << 38) | ((uint64_t) entry->bound << 46)
                    | ((uint64_t) table->generation << 48);
    store(&target->check, key ^ data);
    store(&target->data, data);
}

int table_usage(const TranspositionTable* table) {
    int used = 0;
    for (int i = 0; i < 1000; i++) { // Even the smallest table has more than this
        uint64_t data = load(&table->slots[i].data);
        used += data != 0 && generation_of(data) == table->generation;
    }
    return used;
}
