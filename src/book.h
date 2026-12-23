#ifndef DESPERADO_BOOK_H
#define DESPERADO_BOOK_H

#include "position.h"

/**
 * Picks a move from a small built-in book of common openings.
 *
 * @param random any number, which decides between the moves if there are several.
 * @return the move, or 0 if `position` is not in the book.
 */
Move find_book_move(const Position* position, uint64_t random);

#endif
