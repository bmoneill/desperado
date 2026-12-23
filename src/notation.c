#include "notation.h"

#include "movement.h"

#include <string.h>

void move_to_text(Move move, char text[MOVE_TEXT_SIZE]) {
    int from = (int) (move & 0x3F);
    int to   = (int) ((move >> 6) & 0x3F);

    text[0]  = (char) ('a' + from % 8);
    text[1]  = (char) ('1' + from / 8);
    text[2]  = (char) ('a' + to % 8);
    text[3]  = (char) ('1' + to / 8);
    // In the order of the promotion bits: knight, bishop, rook, queen
    text[4] = (move & PROMOTION_FLAG) ? "nbrq"[(move >> 12) & 0x03] : '\0';
    text[5] = '\0';
}

Move move_from_text(const Position* position, const char* text) {
    Move moves[MAX_MOVES];
    int  count = generate_legal_moves(position, moves);

    for (int i = 0; i < count; i++) {
        char candidate[MOVE_TEXT_SIZE];
        move_to_text(moves[i], candidate);
        if (strcmp(candidate, text) == 0) {
            return moves[i];
        }
    }

    return 0;
}
