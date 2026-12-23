#include "protocol.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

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

void send_line(const char* format, ...) {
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
