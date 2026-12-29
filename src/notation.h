#ifndef DESPERADO_NOTATION_H
#define DESPERADO_NOTATION_H

/**
 * @file
 * Moves as text, in the coordinate notation that UCI and XBoard use.
 */

#include "position.h"

/** A buffer of this size holds any move written by move_to_text, including the terminator */
#define MOVE_TEXT_SIZE 6

/**
 * Writes `move` in coordinate notation, such as "e2e4", "e1g1" (castling) or "e7e8q" (promotion).
 */
void move_to_text(Move move, char text[MOVE_TEXT_SIZE]);

/**
 * Finds the legal move in `position` that `text` names in coordinate notation. It has to be written
 * just as move_to_text does, so a promotion needs the lowercase letter of its piece.
 *
 * @return the move, or 0 if `text` does not name a legal move.
 */
Move move_from_text(const Position* position, const char* text);

#endif
