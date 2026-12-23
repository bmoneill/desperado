#ifndef DESPERADO_INPUT_H
#define DESPERADO_INPUT_H

#include <stdbool.h>
#include <stddef.h>

/** Longer lines are discarded. UCI sends every move of the game in one line. */
#define INPUT_LINE_SIZE 16384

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

#endif
