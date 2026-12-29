#include "xboard.h"

#include "fen.h"
#include "input.h"
#include "movement.h"
#include "notation.h"
#include "protocol.h"
#include "search.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Positions kept for "undo" and "remove". Older ones are forgotten in very long games.
#define HISTORY_SIZE 1024

// Thinking time when the GUI has not set a time control
#define DEFAULT_MOVE_MS 5000

typedef struct {
    Position            position;
    bool                position_rejected; // The last "setboard" was invalid, and is not `position`
    Position            history[HISTORY_SIZE]; // Positions before each move that was played
    int                 history_count;

    TranspositionTable* table;
    int                 threads; // From "cores"

    Color               engine_color; // VACANT in force mode, when the engine plays neither side
    bool                post; // Whether to report thinking
    bool                quit;

    int                 depth_limit; // From "sd", 0 if there is none
    long                move_seconds; // From "st", 0 if there is none
    long                moves_per_session; // From "level", 0 if the time is for the whole game
    long                increment_ms; // From "level"
    long                time_left_ms; // From "level" and "time", -1 if unknown
    int                 session_start; // The ply_number from which moves count towards the session

    bool                move_now; // Set by "?" during a search
    bool                abandoned; // The search's move is not wanted anymore
} Engine;

// Numbers the positions of a game, by the moves of both sides
static int ply_number(const Position* position) {
    return 2 * position->fullmove_number + (SIDE_TO_MOVE(position) == BLACK);
}

static void set_position(Engine* engine, const Position* position) {
    engine->position          = *position;
    engine->position_rejected = false;
    engine->history_count     = 0;
    engine->session_start     = ply_number(position); // The move number may come from a FEN
}

// Until the next valid position, there is none to play in
static void reject_position(Engine* engine) {
    engine->position_rejected = true;
    engine->history_count     = 0; // Undoing moves would lead back to before the position
}

static void new_game(Engine* engine) {
    Position start;
    position_from_fen(&start, START_FEN);
    set_position(engine, &start);
    if (engine->table != NULL) {
        table_clear(engine->table);
    }
    engine->engine_color = BLACK;
    engine->depth_limit  = 0;
    engine->time_left_ms = -1;
}

static void play_move(Engine* engine, Move move) {
    if (engine->history_count == HISTORY_SIZE) {
        memmove(engine->history, engine->history + 1, (HISTORY_SIZE - 1) * sizeof(Position));
        engine->history_count--;
    }
    engine->history[engine->history_count++] = engine->position;
    execute_move(&engine->position, move);
}

static void undo_move(Engine* engine) {
    if (engine->history_count > 0) {
        engine->position = engine->history[--engine->history_count];
    }
}

// Tells the GUI if the game has ended, and returns whether it has
static bool report_result(Engine* engine) {
    Color to_move = SIDE_TO_MOVE(&engine->position);
    if (is_checkmate(&engine->position, to_move)) {
        send_line(to_move == WHITE ? "0-1 {Black mates}" : "1-0 {White mates}");
        return true;
    }
    if (is_stalemate(&engine->position, to_move)) {
        send_line("1/2-1/2 {Stalemate}");
        return true;
    }
    if (is_insufficient_material(&engine->position)) {
        send_line("1/2-1/2 {Insufficient material}");
        return true;
    }
    if (engine->position.halfmove_clock >= FIFTY_MOVE_PLIES) {
        send_line("1/2-1/2 {Fifty-move rule}");
        return true;
    }

    int occurrences = 1;
    for (int i = 0; i < engine->history_count; i++) {
        occurrences += engine->history[i].key == engine->position.key;
    }
    if (occurrences >= 3) {
        send_line("1/2-1/2 {Draw by repetition}");
        return true;
    }
    return false;
}

// How long to think about the next move, as limits to search
static void set_time_limits(const Engine* engine, SearchLimits* limits) {
    if (engine->move_seconds > 0) {
        limits->time_ms = (uint64_t) (engine->move_seconds * 1000 - OVERHEAD_MS);
    } else if (engine->time_left_ms >= 0) {
        long moves_left = 0;
        if (engine->moves_per_session > 0) {
            // By the side to move. Undoing moves can lead back to before the start.
            int  plies  = ply_number(&engine->position) - engine->session_start;
            long played = plies > 0 ? plies / 2 : 0;
            moves_left  = engine->moves_per_session - played % engine->moves_per_session;
        }
        limits->time_ms = allot_time_ms(engine->time_left_ms, engine->increment_ms, moves_left);
        limits->soft_time_ms = limits->time_ms / 2;
    } else {
        limits->time_ms = DEFAULT_MOVE_MS;
    }
}

// Reacts to the commands that cannot wait for the search to finish. The rest stay buffered.
static bool should_stop(void* context) {
    Engine* engine = context;
    char    line[INPUT_LINE_SIZE];

    input_poll();
    for (int i = 0; input_peek_line(i, line); i++) {
        if (strcmp(line, "?") == 0) {
            input_remove_line(i--);
            engine->move_now = true;
        } else if (strcmp(line, "quit") == 0 || strcmp(line, "new") == 0
                   || strcmp(line, "force") == 0 || strncmp(line, "result", 6) == 0) {
            engine->abandoned = true;
        }
    }

    return engine->move_now || engine->abandoned;
}

// Reports thinking in the "ply score time nodes pv" format, with the time in centiseconds
static void report_depth(const SearchResult* result, uint64_t elapsed_ms, void* context) {
    const Engine* engine = context;
    if (!engine->post || result->best_move == 0) {
        return;
    }

    int score = result->score;
    if (abs(score) >= MATE_SCORE - MAX_PLY) {
        // XBoard shows 100000 + n as mate in n moves
        int moves = (MATE_SCORE - abs(score) + 1) / 2;
        score     = score > 0 ? 100000 + moves : -100000 - moves;
    }

    char line[PV_TEXT_SIZE];
    pv_to_text(result, line);
    send_line("%d %d %llu %llu%s",
              result->depth,
              score,
              (unsigned long long) (elapsed_ms / 10),
              (unsigned long long) result->nodes,
              line);
}

// Makes the engine's move if it is its turn
static void think(Engine* engine) {
    if (engine->engine_color != SIDE_TO_MOVE(&engine->position) || report_result(engine)) {
        return;
    }

    uint64_t keys[HISTORY_SIZE];
    for (int i = 0; i < engine->history_count; i++) {
        keys[i] = engine->history[i].key;
    }

    SearchLimits limits  = { 0 };
    limits.table         = engine->table;
    limits.threads       = engine->threads;
    limits.history       = keys;
    limits.history_count = engine->history_count;
    limits.depth         = engine->depth_limit;
    limits.should_stop   = should_stop;
    limits.on_depth      = report_depth;
    limits.context       = engine;
    set_time_limits(engine, &limits);

    engine->move_now    = false;
    engine->abandoned   = false;
    SearchResult result = search_position(&engine->position, &limits);
    should_stop(engine); // A short search may not have looked at the input
    if (engine->abandoned) {
        return;
    }

    char move[MOVE_TEXT_SIZE];
    move_to_text(result.best_move, move);
    play_move(engine, result.best_move);
    send_line("move %s", move);
    report_result(engine);
}

static void user_move(Engine* engine, const char* text) {
    Move move = engine->position_rejected ? 0 : move_from_text(&engine->position, text);
    if (move == 0) {
        send_line("Illegal move: %s", text);
        return;
    }

    play_move(engine, move);
    if (engine->engine_color == VACANT) {
        return; // In force mode the GUI keeps track of the result
    }
    think(engine);
}

// Parses "level MPS BASE INC", where BASE is minutes or minutes:seconds, and INC is seconds
static void set_level(Engine* engine, const char* arguments) {
    long   moves_per_session;
    char   base[32];
    double increment;
    if (sscanf(arguments, "%ld %31s %lf", &moves_per_session, base, &increment) != 3) {
        send_line("Error (bad arguments): level %s", arguments);
        return;
    }

    long minutes = 0;
    long seconds = 0;
    sscanf(base, "%ld:%ld", &minutes, &seconds);

    engine->moves_per_session = moves_per_session;
    engine->time_left_ms      = (minutes * 60 + seconds) * 1000;
    engine->increment_ms      = (long) (increment * 1000);
    engine->move_seconds      = 0;
    engine->session_start     = ply_number(&engine->position);
}

// Whether `command` is one that needs no response from this engine
static bool is_ignored(const char* command) {
    static const char* const IGNORED[]
        = { "xboard", "accepted", "rejected", "random", "hard",  "easy",  "computer", "name",
            "rating", "otim",     "draw",     "?",      "white", "black", "ics",      "." };

    for (size_t i = 0; i < sizeof(IGNORED) / sizeof(IGNORED[0]); i++) {
        if (strcmp(command, IGNORED[i]) == 0) {
            return true;
        }
    }
    return false;
}

static void handle_line(Engine* engine, const char* line) {
    char command[32] = "";
    int  consumed    = 0;
    if (sscanf(line, "%31s %n", command, &consumed) < 1) {
        return; // A blank line
    }
    const char* arguments = line + consumed;

    if (is_ignored(command)) {
        return;
    } else if (strcmp(command, "protover") == 0) {
        send_line("feature myname=\"desperado %s\" variants=\"normal\"", DESPERADO_VERSION);
        send_line(
            "feature ping=1 setboard=1 playother=1 usermove=1 time=1 draw=0 sigint=0 sigterm=0 "
            "san=0 colors=0 analyze=0 memory=1 smp=1 done=1");
    } else if (strcmp(command, "new") == 0) {
        new_game(engine);
    } else if (strcmp(command, "quit") == 0) {
        engine->quit = true;
    } else if (strcmp(command, "force") == 0 || strcmp(command, "result") == 0) {
        engine->engine_color = VACANT;
    } else if (engine->position_rejected
               && (strcmp(command, "go") == 0 || strcmp(command, "playother") == 0)) {
        send_line("Error (illegal position): %s", command); // It is not known whose turn it is
    } else if (strcmp(command, "go") == 0) {
        engine->engine_color = SIDE_TO_MOVE(&engine->position);
        think(engine);
    } else if (strcmp(command, "playother") == 0) {
        engine->engine_color = SIDE_TO_MOVE(&engine->position) == WHITE ? BLACK : WHITE;
    } else if (strcmp(command, "usermove") == 0) {
        user_move(engine, arguments);
    } else if (strcmp(command, "ping") == 0) {
        send_line("pong %s", arguments);
    } else if (strcmp(command, "setboard") == 0) {
        Position position;
        if (position_from_fen(&position, arguments)) {
            set_position(engine, &position);
        } else {
            reject_position(engine);
            send_line("tellusererror Illegal position");
        }
    } else if (strcmp(command, "undo") == 0) {
        undo_move(engine);
    } else if (strcmp(command, "remove") == 0) {
        undo_move(engine);
        undo_move(engine);
    } else if (strcmp(command, "level") == 0) {
        set_level(engine, arguments);
    } else if (strcmp(command, "st") == 0) {
        engine->move_seconds = strtol(arguments, NULL, 10);
    } else if (strcmp(command, "sd") == 0) {
        engine->depth_limit = (int) strtol(arguments, NULL, 10);
    } else if (strcmp(command, "time") == 0) {
        long centiseconds    = strtol(arguments, NULL, 10);
        engine->time_left_ms = centiseconds > 0 ? centiseconds * 10 : 0; // Negative if overdue
    } else if (strcmp(command, "memory") == 0) {
        resize_table(&engine->table, strtol(arguments, NULL, 10));
    } else if (strcmp(command, "cores") == 0) {
        engine->threads = (int) strtol(arguments, NULL, 10);
    } else if (strcmp(command, "post") == 0) {
        engine->post = true;
    } else if (strcmp(command, "nopost") == 0) {
        engine->post = false;
    } else if (move_from_text(&engine->position, command) != 0) {
        user_move(engine, command); // Protocol version 1 sends moves without "usermove"
    } else {
        send_line("Error (unknown command): %s", command);
    }
}

void xboard_run(void) {
    static Engine engine; // Too large for the stack
    resize_table(&engine.table, DEFAULT_TABLE_MB);
    new_game(&engine);

    char line[INPUT_LINE_SIZE];
    while (!engine.quit && input_read_line(line)) {
        handle_line(&engine, line);
    }
    table_destroy(engine.table);
}
