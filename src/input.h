#ifndef DESPERADO_INPUT_H
#define DESPERADO_INPUT_H

#include <stdbool.h>
#include <stddef.h>

/**
 * Room for a line and its terminator. UCI sends every move of the game in one line, and the longest
 * game that the seventy-five-move rule allows has less than 17700 moves by both sides, of 5 or 6
 * characters each. The rest of a longer line is discarded, see input_was_cut.
 */
#define INPUT_LINE_SIZE (128 * 1024)

/**
 * Line input from standard input that can be checked without blocking, so that the engine can react
 * to commands while it is searching. stdio must not be used to read standard input alongside this.
 */

/**
 * Removes the next line, without its line ending, and writes it to `line`. Blocks until there is
 * one.
 *
 * @return false at the end of the input.
 */
bool input_read_line(char line[INPUT_LINE_SIZE]);

/**
 * Like input_read_line, but leaves the line buffered.
 */
bool input_wait_for_line(char line[INPUT_LINE_SIZE]);

/**
 * Whether the end of the input was reached. There may still be buffered lines.
 */
bool input_has_ended(void);

/**
 * Buffers whatever input has arrived, without blocking.
 */
void input_poll(void);

/**
 * Writes the `index`th buffered line to `line`, leaving it buffered.
 *
 * @return false if there are not that many complete lines.
 */
bool input_peek_line(int index, char line[INPUT_LINE_SIZE]);

/** Discards the `index`th buffered line */
void input_remove_line(int index);

/**
 * Whether `line`, from one of the functions above, is only the start of a line that was too long.
 */
bool input_was_cut(const char* line);

#endif
