#include "search.h"

#include "evaluation.h"
#include "movement.h"

#include <limits.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <time.h>
#endif

// Higher than any score. INT_MAX would not work as well, since -INT_MIN overflows.
#define SCORE_BOUND 32000

// The clock and should_stop are checked once in this many nodes
#define CHECK_INTERVAL 1024

// Priorities for move ordering, from first to last: the best move from an earlier search, captures and
// promotions, killer moves, and the rest by their history
#define FIRST_MOVE_PRIORITY INT_MAX
#define CAPTURE_PRIORITY    (1 << 20)
#define KILLER_PRIORITY     (1 << 19)
#define MAX_HISTORY         (1 << 14)

typedef struct {
    uint64_t nodes;
    uint64_t node_limit; // 0 if there is none
    bool     stopped; // Once this is set, the scores are meaningless and the search has to unwind
    Move     first_move; // Searched first at the root
    Move     best_move; // At the root

    // The best line found from each ply on. Row `ply` is only valid up to pv_length[ply].
    Move pv[MAX_PLY + 1][MAX_PLY];
    int  pv_length[MAX_PLY + 1];

    // Keys of the positions in the game, followed by those on the way to the current node
    uint64_t keys[MAX_KEY_HISTORY + MAX_PLY + 1];
    int      root_index; // Of the root's key

    // Quiet moves that were too good for the opponent to allow in other positions at the same ply
    Move killers[MAX_PLY][2];
    // How often quiet moves were that good anywhere, by side, from square and to square
    int                 history[2][64][64];

    const SearchLimits* limits;
    uint64_t            start_ms;
    bool                interruptible; // False during depth 1
} Search;

// Milliseconds from an arbitrary point, unaffected by changes to the system time
static uint64_t now_ms(void) {
#ifdef _WIN32
    return (uint64_t) GetTickCount64();
#else
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (uint64_t) now.tv_sec * 1000 + (uint64_t) now.tv_nsec / 1000000;
#endif
}

static bool has_passed(const Search* search, uint64_t limit_ms) {
    return limit_ms != 0 && now_ms() - search->start_ms >= limit_ms;
}

static bool asked_to_stop(const Search* search) {
    return search->limits->should_stop != NULL
           && search->limits->should_stop(search->limits->context);
}

// Counts a node, and returns whether to stop searching
static bool visit_node(Search* search) {
    if (search->node_limit != 0 && search->nodes >= search->node_limit) {
        search->stopped = true;
    } else if (search->interruptible && search->nodes % CHECK_INTERVAL == 0
               && (has_passed(search, search->limits->time_ms) || asked_to_stop(search))) {
        search->stopped = true;
    } else {
        search->nodes++;
    }
    return search->stopped;
}

// Guesses how good `move` is, to decide which moves to search first
static int move_priority(const Search* search, const Position* position, Move move, int ply) {
    Color    to_move  = SIDE_TO_MOVE(position);
    Color    opponent = (to_move == WHITE) ? BLACK : WHITE;
    uint64_t from     = move & 0x3F;
    uint64_t to       = (move >> 6) & 0x3F;
    int      priority = CAPTURE_PRIORITY;

    if (!(move & (CAPTURE_FLAG | PROMOTION_FLAG))) {
        if (move == search->killers[ply][0]) {
            return KILLER_PRIORITY + 1;
        }
        if (move == search->killers[ply][1]) {
            return KILLER_PRIORITY;
        }
        return search->history[to_move][from][to];
    }

    if (move & CAPTURE_FLAG) {
        // Most valuable victim first, and among those the least valuable attacker. The target
        // square of an en passant capture is empty.
        Piece victim   = (move & EN_PASSANT_FLAG) ? PAWN : piece_at(position, to, opponent);
        Piece attacker = piece_at(position, from, to_move);
        priority += 10 * ((int) victim + 1) - (int) attacker;
    }
    if (move & PROMOTION_FLAG) {
        // A queen is worth as much as capturing one, and the others less
        priority += 10 * ((int) ((move >> 12) & 0x03) + KNIGHT + 1);
    }

    return priority;
}

static void prioritize_moves(const Search*   search,
                             const Position* position,
                             const Move*     moves,
                             int*            priorities,
                             int             count,
                             int             ply,
                             Move            first_move) {
    for (int i = 0; i < count; i++) {
        priorities[i] = moves[i] == first_move ? FIRST_MOVE_PRIORITY
                                               : move_priority(search, position, moves[i], ply);
    }
}

// Moves the history of a move towards MAX_HISTORY, or -MAX_HISTORY if `bonus` is negative
static void update_history(Search* search, Color to_move, Move move, int bonus) {
    int* history = &search->history[to_move][move & 0x3F][(move >> 6) & 0x3F];
    *history += bonus - *history * abs(bonus) / MAX_HISTORY;
}

// Learns from a quiet move that caused a cutoff, and from the quiet moves searched before it
static void reward_quiet_move(Search*     search,
                              Color       to_move,
                              Move        move,
                              const Move* tried,
                              int         tried_count,
                              int         depth,
                              int         ply) {
    if (search->killers[ply][0] != move) {
        search->killers[ply][1] = search->killers[ply][0];
        search->killers[ply][0] = move;
    }

    int bonus = depth < 32 ? depth * depth : 1024;
    update_history(search, to_move, move, bonus);
    for (int i = 0; i < tried_count; i++) {
        if (!(tried[i] & (CAPTURE_FLAG | PROMOTION_FLAG))) {
            update_history(search, to_move, tried[i], -bonus);
        }
    }
}

// Swaps the move with the highest priority from `index` on into `index`, and returns it. Pruning
// usually leaves most moves unsearched, so this is cheaper than sorting them all.
static Move pick_move(Move* moves, int* priorities, int count, int index) {
    int best = index;
    for (int i = index + 1; i < count; i++) {
        if (priorities[i] > priorities[best]) {
            best = i;
        }
    }

    Move move         = moves[best];
    int  priority     = priorities[best];
    moves[best]       = moves[index];
    priorities[best]  = priorities[index];
    moves[index]      = move;
    priorities[index] = priority;
    return move;
}

// Mate scores count from the root, but the same position may be reached at a different distance from
// it. So in the table they count from the position itself.
static int score_to_table(int score, int ply) {
    if (score >= MATE_SCORE - MAX_PLY) {
        return score + ply;
    }
    return score <= -(MATE_SCORE - MAX_PLY) ? score - ply : score;
}

static int score_from_table(int score, int ply) {
    if (score >= MATE_SCORE - MAX_PLY) {
        return score - ply;
    }
    return score <= -(MATE_SCORE - MAX_PLY) ? score + ply : score;
}

// Whether the score in `entry` settles a search with this window
static bool is_cutoff(const TableEntry* entry, int score, int alpha, int beta) {
    return entry->bound == BOUND_EXACT || (entry->bound == BOUND_LOWER && score >= beta)
           || (entry->bound == BOUND_UPPER && score <= alpha);
}

// Whether `position` repeats one from the current line, or occurs for the third time in the game. The
// first repetition in a line is enough, since what led to it once can be done again.
static bool is_repetition(const Search* search, const Position* position, int ply) {
    int current     = search->root_index + ply;
    int oldest      = current - position->halfmove_clock;
    int occurrences = 0;
    for (int i = current - 4; i >= 0 && i >= oldest; i -= 2) {
        if (search->keys[i] == position->key) {
            occurrences++;
            if (i >= search->root_index || occurrences == 2) {
                return true;
            }
        }
    }
    return false;
}

// Makes the best line at `ply` start with `move`, followed by the best line of the next ply
static void update_pv(Search* search, int ply, Move move) {
    int length = search->pv_length[ply + 1];
    if (length > MAX_PLY - 1) {
        length = MAX_PLY - 1;
    }
    search->pv[ply][0] = move;
    memcpy(&search->pv[ply][1], search->pv[ply + 1], (size_t) length * sizeof(Move));
    search->pv_length[ply] = length + 1;
}

// Like negamax, but only follows captures, promotions and replies to check, until the position is
// quiet enough to evaluate. Stalemate is not detected here.
static int quiescence(Search* search, Position* position, int ply, int alpha, int beta) {
    if (visit_node(search)) {
        return 0;
    }

    if (is_insufficient_material(position)) {
        return 0;
    }

    if (ply >= MAX_PLY) {
        return evaluate(position);
    }

    Move moves[MAX_MOVES];
    int  count;
    int  best_score;
    if (is_in_check(position, SIDE_TO_MOVE(position))) {
        // No reply may be good, so there is no score to fall back on
        count      = generate_legal_moves(position, moves);
        best_score = -(MATE_SCORE - ply);
    } else {
        // The side to move does not have to capture, so it gets at least about this much
        best_score = evaluate(position);
        if (best_score >= beta) {
            return best_score;
        }
        if (best_score > alpha) {
            alpha = best_score;
        }
        count = generate_legal_captures(position, moves);
    }

    int priorities[MAX_MOVES];
    prioritize_moves(search, position, moves, priorities, count, ply, 0);

    for (int i = 0; i < count; i++) {
        Position next = *position;
        execute_move(&next, pick_move(moves, priorities, count, i));
        int score = -quiescence(search, &next, ply + 1, -beta, -alpha);
        if (search->stopped) {
            return 0;
        }

        if (score > best_score) {
            best_score = score;
        }
        if (score > alpha) {
            alpha = score;
        }
        if (alpha >= beta) {
            break;
        }
    }

    return best_score;
}

// Returns the score of `position` from the side to move's perspective. It is exact if it is between
// `alpha` and `beta`, and otherwise only a bound.
static int negamax(Search* search, Position* position, int depth, int ply, int alpha, int beta) {
    search->pv_length[ply]                 = 0;
    search->keys[search->root_index + ply] = position->key;
    if (ply > 0 && (is_repetition(search, position, ply) || is_insufficient_material(position))) {
        search->nodes++;
        return 0;
    }
    if (depth <= 0 || ply >= MAX_PLY) {
        return quiescence(search, position, ply, alpha, beta);
    }

    if (visit_node(search)) {
        return 0;
    }

    TranspositionTable* table      = search->limits->table;
    Move                first_move = (ply == 0) ? search->first_move : 0;
    TableEntry          entry;
    if (table != NULL && table_probe(table, position->key, &entry)) {
        if (first_move == 0) {
            first_move = entry.move;
        }
        // The key leaves out the halfmove clock, so do not trust scores close to a fifty-move draw
        int score = score_from_table(entry.score, ply);
        if (ply > 0 && entry.depth >= depth && position->halfmove_clock < FIFTY_MOVE_PLIES - 20
            && is_cutoff(&entry, score, alpha, beta)) {
            return score;
        }
    }

    Move moves[MAX_MOVES];
    int  count = generate_legal_moves(position, moves);
    if (count == 0) {
        return is_in_check(position, SIDE_TO_MOVE(position)) ? -(MATE_SCORE - ply) : 0;
    }
    if (ply > 0 && position->halfmove_clock >= FIFTY_MOVE_PLIES) {
        return 0; // Checkmate takes precedence
    }

    int priorities[MAX_MOVES];
    prioritize_moves(search, position, moves, priorities, count, ply, first_move);

    int  original_alpha = alpha;
    int  best_score     = -SCORE_BOUND;
    Move best_move      = 0;
    for (int i = 0; i < count; i++) {
        Move     move = pick_move(moves, priorities, count, i);
        Position next = *position;
        execute_move(&next, move);
        int score = -negamax(search, &next, depth - 1, ply + 1, -beta, -alpha);
        if (search->stopped) {
            return 0;
        }

        if (score > best_score) {
            best_score = score;
            if (ply == 0) {
                search->best_move = move;
            }
        }
        if (score > alpha) {
            alpha     = score;
            best_move = move;
            update_pv(search, ply, move);
        }
        if (alpha >= beta) {
            // pick_move has put the moves that were already searched in front
            if (!(move & (CAPTURE_FLAG | PROMOTION_FLAG))) {
                reward_quiet_move(search, SIDE_TO_MOVE(position), move, moves, i, depth, ply);
            }
            break; // The opponent has a better option earlier, and will not allow this position
        }
    }

    if (table != NULL) {
        entry.move  = best_move;
        entry.score = score_to_table(best_score, ply);
        entry.depth = depth;
        entry.bound = BOUND_EXACT;
        if (best_score >= beta) {
            entry.bound = BOUND_LOWER;
        } else if (best_score <= original_alpha) {
            entry.bound = BOUND_UPPER;
        }
        table_store(table, position->key, &entry);
    }

    return best_score;
}

SearchResult search_position(const Position* position, const SearchLimits* limits) {
    Search       search = { 0 };
    SearchResult result = { 0 };
    Position     root   = *position;

    search.limits       = limits;
    search.start_ms     = now_ms();

    int history_count   = limits->history_count;
    if (history_count > MAX_KEY_HISTORY) {
        history_count = MAX_KEY_HISTORY;
    }
    if (history_count > 0) {
        memcpy(search.keys,
               limits->history + limits->history_count - history_count,
               (size_t) history_count * sizeof(uint64_t));
    }
    search.root_index = history_count;

    if (limits->table != NULL) {
        table_new_search(limits->table);
    }

    int max_depth = limits->depth;
    if (max_depth <= 0 || max_depth > MAX_PLY) {
        max_depth = MAX_PLY;
    }

    for (int depth = 1; depth <= max_depth; depth++) {
        // Without a limit for depth 1, there is always a move to return
        search.node_limit = (depth == 1) ? 0 : limits->nodes;
        search.first_move = result.best_move;
        // A short search may never reach a check inside the tree, so also check between depths
        search.interruptible = depth > 1;
        if (search.interruptible
            && (has_passed(&search, limits->time_ms) || has_passed(&search, limits->soft_time_ms)
                || asked_to_stop(&search))) {
            break;
        }
        int score = negamax(&search, &root, depth, 0, -SCORE_BOUND, SCORE_BOUND);
        if (search.stopped) {
            break; // Not every move was searched, so keep the result of the previous depth
        }

        result.best_move = search.best_move;
        result.score     = score;
        result.depth     = depth;
        result.nodes     = search.nodes;
        result.pv_length = search.pv_length[0];
        memcpy(result.pv, search.pv[0], sizeof(result.pv));
        if (limits->on_depth != NULL) {
            limits->on_depth(&result, now_ms() - search.start_ms, limits->context);
        }

        if (result.best_move == 0) {
            break; // The game is over
        }
        // Every line was searched this far, so a mate within `depth` plies is the fastest one
        if (abs(score) >= MATE_SCORE - depth) {
            break;
        }
    }

    result.nodes = search.nodes;
    return result;
}
