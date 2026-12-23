#include "protocol.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

// What limit_strength does at MIN_ELO
#define MIN_ELO_NODES     100
#define MIN_ELO_NOISE     400
#define NODE_DOUBLING_ELO 300

// A guess at how much longer the game will last
#define EXPECTED_MOVES_LEFT 30

void resize_table(TranspositionTable** table, long megabytes) {
    if (megabytes < 1) {
        megabytes = 1;
    } else if (megabytes > MAX_TABLE_MB) {
        megabytes = MAX_TABLE_MB;
    }

    // Free the old table first, as there may not be room for both
    table_destroy(*table);
    *table = NULL;
    while (*table == NULL && megabytes > 0) {
        *table = table_create((size_t) megabytes);
        megabytes /= 2;
    }
}

void limit_strength(SearchLimits* limits, int elo, uint64_t seed) {
    if (elo < MIN_ELO) {
        elo = MIN_ELO;
    } else if (elo > MAX_ELO) {
        elo = MAX_ELO;
    }

    // Twice the nodes for every NODE_DOUBLING_ELO, interpolated in between
    int      above = elo - MIN_ELO;
    uint64_t nodes = (uint64_t) MIN_ELO_NODES << (above / NODE_DOUBLING_ELO);
    nodes += nodes * (uint64_t) (above % NODE_DOUBLING_ELO) / NODE_DOUBLING_ELO;
    if (limits->nodes == 0 || nodes < limits->nodes) {
        limits->nodes = nodes;
    }
    // Squared, since a little noise already matters a lot at the higher levels
    int below          = MAX_ELO - elo;
    int range          = MAX_ELO - MIN_ELO;
    limits->noise      = MIN_ELO_NOISE * below / range * below / range;
    limits->noise_seed = seed;
}

uint64_t make_seed(void) { return ((uint64_t) time(NULL) * 0x9E3779B97F4A7C15ULL) >> 16; }

void     send_line(const char* format, ...) {
    va_list arguments;
    va_start(arguments, format);
    vprintf(format, arguments);
    va_end(arguments);
    putchar('\n');
    fflush(stdout);
}

void pv_to_text(const SearchResult* result, char text[PV_TEXT_SIZE]) {
    text[0] = '\0';
    for (int i = 0; i < result->pv_length; i++) {
        *text++ = ' ';
        move_to_text(result->pv[i], text);
        text += strlen(text);
    }
}

uint64_t allot_time_ms(long time_left_ms, long increment_ms, long moves_left) {
    if (moves_left <= 0) {
        moves_left = EXPECTED_MOVES_LEFT;
    }

    long budget = time_left_ms / moves_left + increment_ms * 3 / 4;
    long usable = time_left_ms - OVERHEAD_MS;
    if (budget > usable) {
        budget = usable;
    }
    return budget > 1 ? (uint64_t) budget : 1;
}
