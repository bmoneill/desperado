#ifndef DESPERADO_PROTOCOL_H
#define DESPERADO_PROTOCOL_H

#include "notation.h"
#include "search.h"

#include <stdint.h>

/** What the UCI and XBoard front ends have in common */

/** Time set aside for a move to reach the GUI */
#define OVERHEAD_MS 50

/** Megabytes for the transposition table */
#define DEFAULT_TABLE_MB 16
#define MAX_TABLE_MB     65536

/**
 * Replaces `*table` with an empty one of `megabytes`. If there is not enough memory, a smaller one is
 * made instead, or `*table` is set to NULL, which search accepts.
 */
void resize_table(TranspositionTable** table, long megabytes);

/** The range of strengths that limit_strength supports */
#define MIN_ELO 800
#define MAX_ELO 2400

/**
 * Makes a search play at about `elo`, by limiting the nodes and misjudging positions. The scale is a
 * rough guess, and only the differences between levels were measured.
 */
void limit_strength(SearchLimits* limits, int elo, uint64_t seed);

/** A number that differs each time that the program starts */
uint64_t make_seed(void);

/**
 * Writes one line to standard output, and flushes it so that the GUI sees it at once.
 */
void send_line(const char* format, ...);

/** A buffer of this size holds any line written by pv_to_text, including the terminator */
#define PV_TEXT_SIZE (MAX_PLY * MOVE_TEXT_SIZE + 1)

/**
 * Writes the best line of `result` in coordinate notation, with a space before each move.
 */
void pv_to_text(const SearchResult* result, char text[PV_TEXT_SIZE]);

/**
 * Decides how long to think about the next move.
 *
 * @param time_left_ms what is left on the engine's clock.
 * @param increment_ms added to the clock after each move.
 * @param moves_left moves until more time is added, or 0 if the time is for the whole game.
 * @return the milliseconds to think for, which is never 0, as that means no limit to search.
 */
uint64_t allot_time_ms(long time_left_ms, long increment_ms, long moves_left);

#endif
