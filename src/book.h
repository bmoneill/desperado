#ifndef DESPERADO_BOOK_H
#define DESPERADO_BOOK_H

/**
 * @file
 * A small opening book, which is part of the library rather than read from a file.
 */

#include "position.h"

/**
 * Picks a move from a small built-in book of common openings.
 *
 * @param position the position to look up. Its move counters do not matter.
 * @param random any number, which decides between the moves if there are several.
 * @return the move, or 0 if `position` is not in the book.
 */
Move find_book_move(const Position* position, uint64_t random);

#endif
