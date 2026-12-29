#include "uci.h"

#include "book.h"
#include "clock.h"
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

#define DEFAULT_ELO 1500

typedef struct {
    Position            position;
    bool                position_rejected; // The last one sent was invalid, and is not `position`
    uint64_t            history[MAX_KEY_HISTORY]; // Keys of the positions before it
    int                 history_count;
    TranspositionTable* table;
    bool                own_book;
    int                 threads;
    bool                limit_strength;
    int                 elo;
    uint64_t            seed; // Differs between games, so that they are not all alike
    bool                pondering; // Thinking on the opponent's time, until "ponderhit" or "stop"
    uint64_t            ponder_time_ms; // How long to go on after "ponderhit", or 0 for no limit
    uint64_t            deadline_ms; // On the clock of clock_ms, or 0. Set by "ponderhit".
    bool                infinite; // The current search may only end when told to
    bool                stop; // Set by "stop" during a search
    bool                quit;
} Engine;

// If `line` starts with the word `command`, returns what follows it, and otherwise NULL
static const char* match_command(const char* line, const char* command) {
    line += strspn(line, " \t");
    size_t size = strlen(command);
    if (strncmp(line, command, size) != 0 || strchr(" \t", line[size]) == NULL) {
        return NULL; // strchr also finds the terminator
    }
    return line + size + strspn(line + size, " \t");
}

// Reacts to the commands that may arrive during a search. The rest stay buffered.
static bool should_stop(void* context) {
    Engine* engine = context;
    char    line[INPUT_LINE_SIZE];

    input_poll();
    for (int i = 0; !engine->stop && input_peek_line(i, line); i++) {
        if (match_command(line, "isready")) {
            input_remove_line(i--);
            send_line("readyok");
        } else if (match_command(line, "stop")) {
            input_remove_line(i--);
            engine->stop = true;
        } else if (match_command(line, "ponderhit")) {
            input_remove_line(i--);
            if (engine->pondering) {
                engine->pondering = false;
                if (engine->ponder_time_ms != 0) {
                    engine->deadline_ms = clock_ms() + engine->ponder_time_ms;
                }
            }
        } else if (match_command(line, "quit")) {
            engine->stop = true;
        } else if (match_command(line, "go")) {
            break; // What follows is meant for that search
        }
    }

    if (engine->deadline_ms != 0 && clock_ms() >= engine->deadline_ms) {
        return true;
    }

    // Without more input, nothing could end an infinite search
    return engine->stop || ((engine->infinite || engine->pondering) && input_has_ended());
}

// Blocks until the GUI allows a move after an infinite search or pondering that ran out of things to do
static void wait_for_stop(Engine* engine) {
    char line[INPUT_LINE_SIZE];
    while (!should_stop(engine) && (engine->infinite || engine->pondering)
           && input_wait_for_line(line)) {
        if (match_command(line, "go") || match_command(line, "position")) {
            return; // The GUI has moved on without a "stop"
        }
        if (!match_command(line, "isready") && !match_command(line, "stop")
            && !match_command(line, "ponderhit") && !match_command(line, "quit")) {
            input_remove_line(0); // Not something should_stop reacts to
        }
    }
}

static void report_depth(const SearchResult* result, uint64_t elapsed_ms, void* context) {
    const Engine* engine = context;
    char          score[32];
    if (abs(result->score) >= MATE_SCORE - MAX_PLY) {
        // In moves rather than plies, and negative if the engine is being mated
        int moves = (MATE_SCORE - abs(result->score) + 1) / 2;
        snprintf(score, sizeof(score), "mate %d", result->score > 0 ? moves : -moves);
    } else {
        snprintf(score, sizeof(score), "cp %d", result->score);
    }

    char line[PV_TEXT_SIZE];
    pv_to_text(result, line);
    send_line("info depth %d score %s nodes %llu nps %llu hashfull %d time %llu%s%s",
              result->depth,
              score,
              (unsigned long long) result->nodes,
              (unsigned long long) (result->nodes * 1000 / (elapsed_ms > 0 ? elapsed_ms : 1)),
              engine->table != NULL ? table_usage(engine->table) : 0,
              (unsigned long long) elapsed_ms,
              result->pv_length > 0 ? " pv" : "",
              line);
}

// Copies `fen`, and fills in the move counters at the end if they are missing, as some programs leave
// them out. Fields have to be separated by single spaces.
static void complete_fen(const char* fen, char* complete, size_t size) {
    int fields = 1;
    for (const char* c = fen; *c != '\0'; c++) {
        fields += *c == ' ';
    }
    const char* missing = "";
    if (fields == 4) {
        missing = " 0 1";
    } else if (fields == 5) {
        missing = " 1";
    }
    snprintf(complete, size, "%s%s", fen, missing);
}

// Handles "position [startpos | fen FEN] [moves MOVE...]"
static void set_position(Engine* engine, const char* arguments) {
    // Any run of spaces and tabs separates words, but a FEN string is parsed with single spaces
    char   copy[INPUT_LINE_SIZE];
    size_t length = 0;
    for (const char* word = arguments + strspn(arguments, " \t"); *word != '\0';
         word += strspn(word, " \t")) {
        size_t size = strcspn(word, " \t");
        if (length > 0) {
            copy[length++] = ' ';
        }
        memcpy(copy + length, word, size);
        length += size;
        word += size;
    }
    copy[length] = '\0';

    char* moves  = strstr(copy, "moves");
    if (moves != NULL) {
        char* end = moves; // Of the part before the moves
        while (end > copy && strchr(" \t", end[-1]) != NULL) {
            end--;
        }
        *end = '\0';
        moves += strlen("moves");
    }

    Position    position;
    char        complete[INPUT_LINE_SIZE + 4]; // With room for both counters
    const char* fen = match_command(copy, "fen");
    if (fen == NULL && match_command(copy, "startpos")) {
        fen = START_FEN;
    }
    if (fen != NULL) {
        complete_fen(fen, complete, sizeof(complete));
    }
    engine->position_rejected = fen == NULL || !position_from_fen(&position, complete);
    if (engine->position_rejected) {
        send_line("info string Invalid position: %s", copy);
        return;
    }

    engine->history_count = 0;
    for (char* text = moves ? strtok(moves, " \t") : NULL; text != NULL;
         text       = strtok(NULL, " \t")) {
        Move move = move_from_text(&position, text);
        if (move == 0) {
            engine->position_rejected = true; // The GUI has a different position than this one
            send_line("info string Illegal move: %s", text);
            return;
        }

        if (engine->history_count == MAX_KEY_HISTORY) {
            memmove(engine->history, engine->history + 1, (MAX_KEY_HISTORY - 1) * sizeof(uint64_t));
            engine->history_count--;
        }
        engine->history[engine->history_count++] = position.key;
        execute_move(&position, move);
    }
    engine->position = position;
}

// Handles "go" and prints the best move. Unknown arguments are skipped.
static void go(Engine* engine, const char* arguments) {
    long  depth       = 0;
    long  mate        = 0;
    long  nodes       = 0;
    long  move_time   = 0;
    bool  has_limit   = false; // Whether any of these was given
    long  moves_to_go = 0;
    long  time_left[2];
    long  increment[2]     = { 0, 0 };
    bool  has_clock[2]     = { false, false };
    Color to_move          = SIDE_TO_MOVE(&engine->position);

    bool  ponder           = false;

    engine->infinite       = false;
    engine->pondering      = false;
    engine->deadline_ms    = 0;
    engine->ponder_time_ms = 0;
    engine->stop           = false;

    Move root_moves[MAX_MOVES]; // Given by "searchmoves"
    int  root_move_count = 0;
    bool in_search_moves = false;

    char copy[INPUT_LINE_SIZE];
    snprintf(copy, sizeof(copy), "%s", arguments);
    for (char* name = strtok(copy, " \t"); name != NULL; name = strtok(NULL, " \t")) {
        if (strcmp(name, "searchmoves") == 0) {
            in_search_moves = true;
            continue;
        }
        if (in_search_moves) {
            Move move = move_from_text(&engine->position, name);
            if (move != 0) {
                if (root_move_count < MAX_MOVES) {
                    root_moves[root_move_count++] = move;
                }
                continue;
            }
            in_search_moves = false; // The list has ended
        }
        if (strcmp(name, "infinite") == 0) {
            engine->infinite = true;
            continue;
        }
        if (strcmp(name, "ponder") == 0) {
            ponder = true;
            continue;
        }

        long* target = NULL;
        if (strcmp(name, "depth") == 0) {
            target    = &depth;
            has_limit = true;
        } else if (strcmp(name, "mate") == 0) {
            target    = &mate;
            has_limit = true;
        } else if (strcmp(name, "nodes") == 0) {
            target    = &nodes;
            has_limit = true;
        } else if (strcmp(name, "movetime") == 0) {
            target    = &move_time;
            has_limit = true;
        } else if (strcmp(name, "movestogo") == 0) {
            target = &moves_to_go;
        } else if (strcmp(name, "winc") == 0) {
            target = &increment[WHITE];
        } else if (strcmp(name, "binc") == 0) {
            target = &increment[BLACK];
        } else if (strcmp(name, "wtime") == 0) {
            target           = &time_left[WHITE];
            has_clock[WHITE] = true;
        } else if (strcmp(name, "btime") == 0) {
            target           = &time_left[BLACK];
            has_clock[BLACK] = true;
        } else {
            continue;
        }

        char* value = strtok(NULL, " \t");
        *target     = value != NULL ? strtol(value, NULL, 10) : 0;
    }

    SearchLimits limits    = { 0 };
    limits.root_moves      = root_moves;
    limits.root_move_count = root_move_count;
    limits.should_stop     = should_stop;
    limits.on_depth        = report_depth;
    limits.context         = engine;
    limits.table           = engine->table;
    limits.threads         = engine->threads;
    limits.history         = engine->history;
    limits.history_count   = engine->history_count;
    if (!engine->infinite) {
        if (mate > 0) {
            // The opponent does not get to reply to the last of the moves
            long plies = mate <= MAX_PLY / 2 ? 2 * mate - 1 : MAX_PLY;
            depth      = depth > 0 && depth < plies ? depth : plies;
        }
        limits.depth = depth > 0 ? (int) (depth < MAX_PLY ? depth : MAX_PLY) : 0;
        limits.nodes = nodes > 0 ? (uint64_t) nodes : 0;
        if (move_time > 0) {
            // Leave time for the move to reach the GUI, but use at least half of very short times
            long overhead  = move_time / 2 < OVERHEAD_MS ? move_time / 2 : OVERHEAD_MS;
            limits.time_ms = (uint64_t) (move_time - overhead);
        } else if (has_clock[to_move]) {
            limits.time_ms = allot_time_ms(time_left[to_move], increment[to_move], moves_to_go);
            limits.soft_time_ms = limits.time_ms / 2;
        }
        if (limits.depth == 0 && limits.nodes == 0 && limits.time_ms == 0) {
            if (has_limit) {
                limits.depth = 1; // The limit is 0, so search as little as possible
            } else {
                engine->infinite = true; // A plain "go" sets no limit, so it only ends at "stop"
            }
        }

        if (ponder && limits.time_ms != 0) {
            // The clock only starts at "ponderhit". By then the search has a head start, so the time
            // after which it would not start another depth is enough.
            engine->ponder_time_ms
                = limits.soft_time_ms != 0 ? limits.soft_time_ms : limits.time_ms;
            limits.time_ms      = 0;
            limits.soft_time_ms = 0;
        }
        engine->pondering = ponder && !engine->infinite;
    }

    if (engine->limit_strength) {
        limit_strength(&limits, engine->elo, engine->seed);
    }

    if (engine->own_book && !engine->infinite && !engine->pondering && !engine->position_rejected) {
        Move book_move = find_book_move(&engine->position, engine->seed);
        bool allowed   = root_move_count == 0;
        for (int i = 0; i < root_move_count; i++) {
            allowed = allowed || root_moves[i] == book_move;
        }
        if (book_move != 0 && allowed) {
            char text[MOVE_TEXT_SIZE];
            move_to_text(book_move, text);
            send_line("bestmove %s", text);
            return;
        }
    }

    SearchResult result = { 0 };
    if (!engine->position_rejected) { // Otherwise the move would be for the position before it
        result = search_position(&engine->position, &limits);
    }
    if (engine->infinite || engine->pondering) {
        wait_for_stop(engine);
    }

    char move[MOVE_TEXT_SIZE] = "0000"; // There is no legal move, or no valid position
    if (result.best_move != 0) {
        move_to_text(result.best_move, move);
    }
    if (result.pv_length > 1) {
        char reply[MOVE_TEXT_SIZE]; // What the GUI may have the engine ponder on
        move_to_text(result.pv[1], reply);
        send_line("bestmove %s ponder %s", move, reply);
    } else {
        send_line("bestmove %s", move);
    }
}

static void clear_table(Engine* engine) {
    if (engine->table != NULL) {
        table_clear(engine->table);
    }
}

// Handles "setoption name NAME [value VALUE]". Names are not case sensitive.
static void set_option(Engine* engine, const char* arguments) {
    char copy[INPUT_LINE_SIZE];
    snprintf(copy, sizeof(copy), "%s", arguments);
    char* word = strtok(copy, " \t");
    if (word == NULL || strcmp(word, "name") != 0) {
        return;
    }

    // The words of the name, with one space between them
    char   name[64] = "";
    size_t length   = 0;
    while ((word = strtok(NULL, " \t")) != NULL && strcmp(word, "value") != 0) {
        if (length > 0 && length < sizeof(name) - 1) {
            name[length++] = ' ';
        }
        for (; *word != '\0' && length < sizeof(name) - 1; word++) {
            name[length++] = (char) tolower((unsigned char) *word);
        }
        name[length] = '\0';
    }
    const char* value = word != NULL ? strtok(NULL, " \t") : NULL;
    if (value == NULL) {
        value = "";
    }

    if (strcmp(name, "hash") == 0) {
        resize_table(&engine->table, strtol(value, NULL, 10));
    } else if (strcmp(name, "clear hash") == 0) {
        clear_table(engine);
    } else if (strcmp(name, "threads") == 0) {
        engine->threads = (int) strtol(value, NULL, 10);
    } else if (strcmp(name, "ownbook") == 0) {
        engine->own_book = strcmp(value, "true") == 0;
    } else if (strcmp(name, "ponder") == 0) {
        // Only tells whether the GUI may send "go ponder", which always works
    } else if (strcmp(name, "uci_limitstrength") == 0) {
        engine->limit_strength = strcmp(value, "true") == 0;
        clear_table(engine); // The scores in it are from a different level
    } else if (strcmp(name, "uci_elo") == 0) {
        engine->elo = (int) strtol(value, NULL, 10);
        clear_table(engine);
    } else {
        send_line("info string Unknown option: %s", name);
    }
}

static void handle_line(Engine* engine, const char* line) {
    const char* arguments;

    if (match_command(line, "uci")) {
        send_line("id name desperado %s", DESPERADO_VERSION);
        send_line("id author Ben O'Neill");
        send_line("option name Hash type spin default %d min 1 max %d",
                  DEFAULT_TABLE_MB,
                  MAX_TABLE_MB);
        send_line("option name Clear Hash type button");
        send_line("option name Threads type spin default 1 min 1 max %d", MAX_THREADS);
        send_line("option name OwnBook type check default false");
        send_line("option name Ponder type check default false");
        send_line("option name UCI_LimitStrength type check default false");
        send_line("option name UCI_Elo type spin default %d min %d max %d",
                  DEFAULT_ELO,
                  MIN_ELO,
                  MAX_ELO);
        send_line("uciok");
    } else if ((arguments = match_command(line, "setoption")) != NULL) {
        set_option(engine, arguments);
    } else if (match_command(line, "isready")) {
        send_line("readyok");
    } else if (match_command(line, "ucinewgame")) {
        set_position(engine, "startpos");
        clear_table(engine);
        engine->seed++;
    } else if ((arguments = match_command(line, "position")) != NULL) {
        if (input_was_cut(line)) {
            engine->position_rejected = true; // Without all of the moves, it is a different one
            send_line("info string Position is too long");
        } else {
            set_position(engine, arguments);
        }
    } else if ((arguments = match_command(line, "go")) != NULL) {
        go(engine, arguments);
    } else if (match_command(line, "quit")) {
        engine->quit = true;
    }
    // UCI asks engines to ignore everything else
}

void uci_run(void) {
    Engine engine = { 0 };
    position_from_fen(&engine.position, START_FEN);
    resize_table(&engine.table, DEFAULT_TABLE_MB);
    engine.elo  = DEFAULT_ELO;
    engine.seed = make_seed();

    char line[INPUT_LINE_SIZE];
    while (!engine.quit && input_read_line(line)) {
        handle_line(&engine, line);
    }
    table_destroy(engine.table);
}
