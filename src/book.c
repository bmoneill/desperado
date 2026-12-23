#include "book.h"

#include "fen.h"
#include "movement.h"
#include "notation.h"

#include <string.h>

// Common openings, as moves from the starting position. The more lines a move is in, the more often
// it is played.
// clang-format off
static const char* const LINES[] = {
    "e2e4 e7e5 g1f3 b8c6 f1b5 a7a6",
    "e2e4 e7e5 g1f3 b8c6 f1c4 f8c5",
    "e2e4 e7e5 g1f3 b8c6 f1c4 g8f6",
    "e2e4 e7e5 g1f3 b8c6 d2d4 e5d4",
    "e2e4 e7e5 g1f3 b8c6 b1c3 g8f6",
    "e2e4 e7e5 g1f3 g8f6 f3e5 d7d6",
    "e2e4 e7e5 b1c3 g8f6 f2f4 d7d5",
    "e2e4 e7e5 f2f4 e5f4 g1f3 g7g5",
    "e2e4 c7c5 g1f3 d7d6 d2d4 c5d4",
    "e2e4 c7c5 g1f3 b8c6 d2d4 c5d4",
    "e2e4 c7c5 g1f3 e7e6 d2d4 c5d4",
    "e2e4 c7c5 c2c3 g8f6 e4e5 f6d5",
    "e2e4 c7c5 b1c3 b8c6 g2g3 g7g6",
    "e2e4 e7e6 d2d4 d7d5 b1c3 f8b4",
    "e2e4 e7e6 d2d4 d7d5 b1d2 g8f6",
    "e2e4 e7e6 d2d4 d7d5 e4e5 c7c5",
    "e2e4 c7c6 d2d4 d7d5 b1c3 d5e4",
    "e2e4 c7c6 d2d4 d7d5 e4e5 c8f5",
    "e2e4 c7c6 d2d4 d7d5 e4d5 c6d5",
    "e2e4 d7d5 e4d5 d8d5 b1c3 d5a5",
    "e2e4 d7d6 d2d4 g8f6 b1c3 g7g6",
    "e2e4 g7g6 d2d4 f8g7 b1c3 d7d6",
    "e2e4 g8f6 e4e5 f6d5 d2d4 d7d6",
    "d2d4 d7d5 c2c4 e7e6 b1c3 g8f6",
    "d2d4 d7d5 c2c4 c7c6 g1f3 g8f6",
    "d2d4 d7d5 c2c4 d5c4 g1f3 g8f6",
    "d2d4 d7d5 g1f3 g8f6 c1f4 c7c5",
    "d2d4 g8f6 c2c4 e7e6 b1c3 f8b4",
    "d2d4 g8f6 c2c4 e7e6 g1f3 b7b6",
    "d2d4 g8f6 c2c4 e7e6 g2g3 d7d5",
    "d2d4 g8f6 c2c4 g7g6 b1c3 f8g7",
    "d2d4 g8f6 c2c4 g7g6 b1c3 d7d5",
    "d2d4 g8f6 c2c4 c7c5 d4d5 e7e6",
    "d2d4 g8f6 c1g5 e7e6 e2e4 h7h6",
    "d2d4 f7f5 g2g3 g8f6 f1g2 e7e6",
    "c2c4 e7e5 b1c3 g8f6 g1f3 b8c6",
    "c2c4 c7c5 g1f3 g8f6 b1c3 b8c6",
    "c2c4 g8f6 b1c3 e7e6 e2e4 d7d5",
    "g1f3 d7d5 g2g3 g8f6 f1g2 c7c6",
    "b2b3 e7e5 c1b2 b8c6 e2e3 d7d5",
};
// clang-format on

#define LINE_COUNT (sizeof(LINES) / sizeof(LINES[0]))

Move find_book_move(const Position* position, uint64_t random) {
    Move candidates[LINE_COUNT];
    int  count = 0;

    for (size_t i = 0; i < LINE_COUNT; i++) {
        Position current;
        position_from_fen(&current, START_FEN);

        // Comparing positions rather than moves also finds those reached in a different order
        for (const char* text = LINES[i]; text != NULL; text = strchr(text, ' ')) {
            char name[MOVE_TEXT_SIZE] = "";
            text += strspn(text, " ");
            memcpy(name, text, strcspn(text, " "));
            Move move = move_from_text(&current, name);
            if (current.key == position->key) {
                candidates[count++] = move;
                break;
            }
            execute_move(&current, move);
        }
    }

    return count > 0 ? candidates[random % (uint64_t) count] : 0;
}
