#include "fen.h"
#include "movement.h"
#include "notation.h"

#include <stdio.h>
#include <string.h>

// Judges games for match.rb. Each line of input is a list of moves from the starting position, in
// coordinate notation. The reply is one of:
//   "ongoing white" or "ongoing black", with the side to move
//   "illegal MOVE"
//   the result and the reason, such as "1-0 checkmate"

#define LINE_SIZE 65536
#define MAX_KEYS  (LINE_SIZE / 5)

static void judge(char* line) {
    static uint64_t keys[MAX_KEYS];
    int             count = 0;
    Position        position;
    position_from_fen(&position, START_FEN);

    for (char* text = strtok(line, " \r\n"); text != NULL; text = strtok(NULL, " \r\n")) {
        Move move = move_from_text(&position, text);
        if (move == 0) {
            printf("illegal %s\n", text);
            return;
        }
        keys[count++] = position.key;
        execute_move(&position, move);
    }

    int occurrences = 1;
    for (int i = 0; i < count; i++) {
        occurrences += keys[i] == position.key;
    }

    Color to_move = SIDE_TO_MOVE(&position);
    if (is_checkmate(&position, to_move)) {
        puts(to_move == WHITE ? "0-1 checkmate" : "1-0 checkmate");
    } else if (is_stalemate(&position, to_move)) {
        puts("1/2-1/2 stalemate");
    } else if (is_insufficient_material(&position)) {
        puts("1/2-1/2 insufficient material");
    } else if (occurrences >= 3) {
        puts("1/2-1/2 repetition");
    } else if (position.halfmove_clock >= 100) {
        puts("1/2-1/2 fifty-move rule");
    } else {
        puts(to_move == WHITE ? "ongoing white" : "ongoing black");
    }
}

int main(void) {
    static char line[LINE_SIZE];
    while (fgets(line, sizeof(line), stdin) != NULL) {
        judge(line);
        fflush(stdout);
    }
    return 0;
}
