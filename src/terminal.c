#include "terminal.h"

#include "book.h"
#include "fen.h"
#include "input.h"
#include "movement.h"
#include "notation.h"
#include "protocol.h"
#include "search.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Positions kept for "undo" and to recognize repetitions. Older ones are forgotten.
#define HISTORY_SIZE 1024

#define THINKING_MS 2000

typedef struct {
    Position            position;
    Position            history[HISTORY_SIZE]; // Positions before each move that was played
    int                 history_count;
    TranspositionTable* table;
    Color               person;
    int                 elo; // 0 for full strength
    uint64_t            seed;
    bool                quit;
} Game;

static void print_board(const Game* game) {
    const Position* position = &game->position;
    putchar('\n');
    for (int row = 0; row < 8; row++) {
        // The person's side is at the bottom
        int rank = game->person == WHITE ? 7 - row : row;
        printf("  %d ", rank + 1);
        for (int column = 0; column < 8; column++) {
            int      file   = game->person == WHITE ? column : 7 - column;
            uint64_t square = (uint64_t) (rank * 8 + file);
            Color    color  = square_occupied_by(position, square);
            char     symbol = '.';
            if (color != VACANT) {
                symbol = (color == WHITE ? "PNBRQK" : "pnbrqk")[piece_at(position, square, color)];
            }
            printf(" %c", symbol);
        }
        putchar('\n');
    }
    send_line(game->person == WHITE ? "\n     a b c d e f g h\n" : "\n     h g f e d c b a\n");
}

static void play_move(Game* game, Move move) {
    if (game->history_count == HISTORY_SIZE) {
        memmove(game->history, game->history + 1, (HISTORY_SIZE - 1) * sizeof(Position));
        game->history_count--;
    }
    game->history[game->history_count++] = game->position;
    execute_move(&game->position, move);
}

// Returns how the game ended, or NULL if it goes on
static const char* find_result(const Game* game) {
    Color to_move = SIDE_TO_MOVE(&game->position);
    if (is_checkmate(&game->position, to_move)) {
        return to_move == game->person ? "Checkmate. You lost." : "Checkmate. You won!";
    }
    if (is_stalemate(&game->position, to_move)) {
        return "Draw by stalemate.";
    }
    if (is_insufficient_material(&game->position)) {
        return "Draw by insufficient material.";
    }
    if (game->position.halfmove_clock >= FIFTY_MOVE_PLIES) {
        return "Draw by the fifty-move rule.";
    }

    int occurrences = 1;
    for (int i = 0; i < game->history_count; i++) {
        occurrences += game->history[i].key == game->position.key;
    }
    return occurrences >= 3 ? "Draw by repetition." : NULL;
}

static void make_engine_move(Game* game) {
    uint64_t keys[HISTORY_SIZE];
    for (int i = 0; i < game->history_count; i++) {
        keys[i] = game->history[i].key;
    }

    SearchLimits limits  = { 0 };
    limits.time_ms       = THINKING_MS;
    limits.table         = game->table;
    limits.history       = keys;
    limits.history_count = game->history_count;
    if (game->elo != 0) {
        limit_strength(&limits, game->elo, game->seed);
    }

    char move[MOVE_TEXT_SIZE];
    Move best_move = find_book_move(&game->position, game->seed);
    if (best_move == 0) {
        best_move = search_position(&game->position, &limits).best_move;
    }
    move_to_text(best_move, move);
    play_move(game, best_move);
    send_line("I play %s.", move);
}

// Lets the engine move if it is its turn, and then shows the person where things stand
static void continue_game(Game* game) {
    if (find_result(game) == NULL && SIDE_TO_MOVE(&game->position) != game->person) {
        make_engine_move(game);
    }
    print_board(game);

    const char* result = find_result(game);
    if (result != NULL) {
        send_line("%s Type \"new\" to play again.", result);
    } else if (is_in_check(&game->position, game->person)) {
        send_line("You are in check.");
    }
}

static void clear_table(Game* game) {
    if (game->table != NULL) {
        table_clear(game->table);
    }
}

static void new_game(Game* game, Color person) {
    position_from_fen(&game->position, START_FEN);
    game->history_count = 0;
    game->person        = person;
    game->seed++;
    clear_table(game);
}

static void print_help(void) {
    send_line("Type moves as the squares they go from and to, such as e2e4, or e7e8q to promote.\n"
              "Castle by moving the king, such as e1g1. Other commands:\n"
              "  new [white | black]  start a new game, with the color you want\n"
              "  level [ELO | max]    set my strength, from %d to %d\n"
              "  undo                 take back your last move\n"
              "  board                show the board\n"
              "  fen                  show the position in Forsyth-Edwards Notation\n"
              "  quit",
              MIN_ELO,
              MAX_ELO);
}

static void set_level(Game* game, const char* argument) {
    long elo = strtol(argument, NULL, 10);
    if (strcmp(argument, "max") == 0) {
        elo = 0;
    } else if (elo < MIN_ELO || elo > MAX_ELO) {
        send_line("The level goes from %d to %d, or \"max\".", MIN_ELO, MAX_ELO);
        return;
    }
    game->elo = (int) elo;
    clear_table(game); // The scores in it are from a different level
    send_line("Level set.");
}

static void undo(Game* game) {
    // Go back to the last position in which it was the person's turn
    int count = game->history_count;
    do {
        count--;
    } while (count >= 0 && SIDE_TO_MOVE(&game->history[count]) != game->person);

    if (count < 0) {
        send_line("There is nothing to take back.");
        return;
    }
    game->position      = game->history[count];
    game->history_count = count;
    print_board(game);
}

static void handle_line(Game* game, char* line) {
    for (char* c = line; *c != '\0'; c++) {
        *c = (char) tolower((unsigned char) *c);
    }

    const char* command  = strtok(line, " \t");
    const char* argument = strtok(NULL, " \t");
    if (command == NULL) {
        return;
    }
    if (argument == NULL) {
        argument = "";
    }

    if (strcmp(command, "quit") == 0 || strcmp(command, "exit") == 0) {
        game->quit = true;
    } else if (strcmp(command, "help") == 0) {
        print_help();
    } else if (strcmp(command, "new") == 0) {
        Color person = game->person;
        if (argument[0] == 'w') {
            person = WHITE;
        } else if (argument[0] == 'b') {
            person = BLACK;
        }
        new_game(game, person);
        continue_game(game);
    } else if (strcmp(command, "level") == 0) {
        set_level(game, argument);
    } else if (strcmp(command, "undo") == 0) {
        undo(game);
    } else if (strcmp(command, "board") == 0) {
        print_board(game);
    } else if (strcmp(command, "fen") == 0) {
        char fen[FEN_BUFFER_SIZE];
        position_to_fen(&game->position, fen, sizeof(fen));
        send_line("%s", fen);
    } else if (find_result(game) != NULL) {
        send_line("The game is over. Type \"new\" to play again.");
    } else {
        Move move = move_from_text(&game->position, command);
        if (move == 0) {
            send_line("\"%s\" is not a legal move. Type \"help\" for help.", command);
            return;
        }
        play_move(game, move);
        continue_game(game);
    }
}

void terminal_run(void) {
    static Game game; // Too large for the stack
    resize_table(&game.table, DEFAULT_TABLE_MB);
    game.seed = make_seed();
    new_game(&game, WHITE);

    send_line("desperado %s. You play white. Type \"help\" for help.", DESPERADO_VERSION);
    print_board(&game);

    char line[INPUT_LINE_SIZE];
    while (!game.quit) {
        printf("> ");
        fflush(stdout);
        if (!input_read_line(line)) {
            break;
        }
        handle_line(&game, line);
    }
    table_destroy(game.table);
}
