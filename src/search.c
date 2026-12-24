#include "search.h"

#include "attacks.h"
#include "clock.h"
#include "evaluation.h"
#include "movement.h"

#include <limits.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

// Higher than any score. INT_MAX would not work as well, since -INT_MIN overflows.
#define SCORE_BOUND 32000

// The clock and should_stop are checked once in this many nodes
#define CHECK_INTERVAL 1024

// Depth 1 may visit this many nodes whatever the limits are, so that every move gets a first look. That
// takes a few milliseconds. Ordinary positions need far less, but many queens can take millions.
#define MIN_NODES 10000

#define HELPER_STACK_SIZE (8 * 1024 * 1024)

// Priorities for move ordering, from first to last: the best move from an earlier search, captures and
// promotions, killer moves, and the rest by their history
#define FIRST_MOVE_PRIORITY INT_MAX
#define CAPTURE_PRIORITY    (1 << 20)
#define KILLER_PRIORITY     (1 << 19)
#define MAX_HISTORY         (1 << 14)

// Losing captures come after all quiet moves
#define LOSING_CAPTURE_PRIORITY (-(1 << 20))

// Half the width of the window around the previous score that a new depth starts with
#define ASPIRATION_MARGIN 30

typedef struct {
    uint64_t nodes;
    uint64_t node_limit; // 0 if there is none
    uint64_t min_nodes; // No limit applies before this many
    bool     stopped; // Once this is set, the scores are meaningless and the search has to unwind
    Move     first_move; // Searched first at the root
    int      root_depth; // The depth being searched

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
} Search;

// What the main search and its helpers tell each other, other than through the table
typedef struct {
    bool     stop;
    uint64_t nodes; // About how many the helpers have visited
} Shared;

// A search on another thread. Only what it leaves in the table matters.
typedef struct {
    pthread_t thread;
    int       index;
    Position  root;
    Search    search;
} Helper;

static bool has_passed(const Search* search, uint64_t limit_ms) {
    return limit_ms != 0 && clock_ms() - search->start_ms >= limit_ms;
}

static bool asked_to_stop(const Search* search) {
    return search->limits->should_stop != NULL
           && search->limits->should_stop(search->limits->context);
}

// Counts a node, and returns whether to stop searching
static bool visit_node(Search* search) {
    if (search->nodes < search->min_nodes) {
        search->nodes++;
    } else if (search->node_limit != 0 && search->nodes >= search->node_limit) {
        search->stopped = true;
    } else if (search->nodes % CHECK_INTERVAL == 0
               && (has_passed(search, search->limits->time_ms) || asked_to_stop(search))) {
        search->stopped = true;
    } else {
        search->nodes++;
    }
    return search->stopped;
}

// Whether `move` loses material if both sides keep capturing on its target square, each time with their
// least valuable piece and only as long as it pays off
static bool is_losing_capture(const Position* position, Move move) {
    static const int VALUES[6] = { 100, 320, 330, 500, 900, 20000 };

    if (move & (EN_PASSANT_FLAG | PROMOTION_FLAG)) {
        return false; // Pawns capture for free or even gain something
    }

    Color    side     = SIDE_TO_MOVE(position);
    Color    opponent = (side == WHITE) ? BLACK : WHITE;
    uint64_t from     = move & 0x3F;
    uint64_t to       = (move >> 6) & 0x3F;
    int      attacker = VALUES[piece_at(position, from, side)];
    int      victim   = (move & CAPTURE_FLAG) ? VALUES[piece_at(position, to, opponent)] : 0;
    if (attacker <= victim) {
        return false;
    }

    uint64_t occupied = 0;
    for (int i = 0; i < 12; i++) {
        occupied |= position->bitboards[i];
    }
    occupied &= ~(1ULL << from);

    // gains[i] is what the side making the ith capture has won, if the exchange stops after it
    int gains[32];
    int count = 0;
    gains[0]  = victim;
    side      = opponent;
    while (count < 31) {
        uint64_t attackers = attackers_of(position, side, to, occupied) & occupied;
        if (attackers == 0) {
            break;
        }

        Piece piece = PAWN;
        while ((BITBOARD(position, side, piece) & attackers) == 0) {
            piece++;
        }
        if (piece == KING) {
            // The king may not capture a defended piece
            Color other = (side == WHITE) ? BLACK : WHITE;
            if (attackers_of(position, other, to, occupied) & occupied) {
                break;
            }
        }

        count++;
        gains[count]        = attacker - gains[count - 1];
        attacker            = VALUES[piece];
        uint64_t candidates = BITBOARD(position, side, piece) & attackers;
        occupied &= ~(candidates & -candidates); // May uncover another attacker behind it
        side = (side == WHITE) ? BLACK : WHITE;
    }

    // Each side only captures if that is better than leaving it
    for (; count > 0; count--) {
        if (-gains[count] < gains[count - 1]) {
            gains[count - 1] = -gains[count];
        }
    }
    return gains[0] < 0;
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
        if (is_losing_capture(position, move)) {
            return priority - CAPTURE_PRIORITY + LOSING_CAPTURE_PRIORITY;
        }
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

static int evaluate_position(const Search* search, const Position* position) {
    int score = evaluate(position);
    int noise = search->limits->noise;
    if (noise > 0) {
        // The same position is always misjudged in the same way, like a person would. The multiplier
        // mixes the key with the seed.
        uint64_t random = (position->key ^ search->limits->noise_seed) * 0x9E3779B97F4A7C15ULL;
        score += (int) ((random >> 32) % (2 * (uint64_t) noise + 1)) - noise;
    }
    return score;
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

// The key leaves out the halfmove clock, so a score may only be shared through the table if the
// search behind it is unlikely to reach a fifty-move draw. Extensions can at most about double `depth`.
static bool is_clock_safe(const Position* position, int depth) {
    return position->halfmove_clock < FIFTY_MOVE_PLIES - 20
           && position->halfmove_clock + 2 * depth < FIFTY_MOVE_PLIES;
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

// Whether the game is drawn in `position`. Checkmate takes precedence over the fifty-move rule.
static bool is_draw(const Search* search, const Position* position, int ply, bool in_check) {
    if (is_repetition(search, position, ply) || is_insufficient_material(position)) {
        return true;
    }
    if (position->halfmove_clock < FIFTY_MOVE_PLIES) {
        return false;
    }
    Move moves[MAX_MOVES];
    return !in_check || generate_legal_moves(position, moves) > 0;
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

    bool in_check                          = is_in_check(position, SIDE_TO_MOVE(position));
    search->keys[search->root_index + ply] = position->key;
    if (ply > 0 && is_draw(search, position, ply, in_check)) {
        return 0;
    }

    if (ply >= MAX_PLY) {
        return evaluate_position(search, position);
    }

    Move moves[MAX_MOVES];
    int  count;
    int  best_score;
    if (in_check) {
        // No reply may be good, so there is no score to fall back on
        count      = generate_legal_moves(position, moves);
        best_score = -(MATE_SCORE - ply);
    } else {
        // The side to move does not have to capture, so it gets at least about this much
        best_score = evaluate_position(search, position);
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
        Move move = pick_move(moves, priorities, count, i);
        if (!in_check && !search->limits->full_width && priorities[i] < 0) {
            break; // Only losing captures are left
        }

        Position next = *position;
        execute_move(&next, move);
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

// Whether the side to move has more than pawns, without which zugzwang is common
static bool has_pieces(const Position* position) {
    Color to_move = SIDE_TO_MOVE(position);
    return (BITBOARD(position, to_move, KNIGHT) | BITBOARD(position, to_move, BISHOP)
            | BITBOARD(position, to_move, ROOK) | BITBOARD(position, to_move, QUEEN))
           != 0;
}

// How many plies less to search the `index`th move, as with good move ordering it is unlikely to be
// the best one
static int late_move_reduction(int depth, int index) {
    int depth_log = 31 - __builtin_clz((unsigned) depth);
    int index_log = 31 - __builtin_clz((unsigned) index + 1);
    return depth_log * index_log / 3;
}

// Removes the moves that the limits do not allow at the root, and returns how many are left
static int restrict_moves(const SearchLimits* limits, Move* moves, int count) {
    int kept = 0;
    for (int i = 0; i < count; i++) {
        for (int j = 0; j < limits->root_move_count; j++) {
            if (moves[i] == limits->root_moves[j]) {
                moves[kept++] = moves[i];
                break;
            }
        }
    }
    return kept;
}

// Whether the side to move, which is not in check, has no legal move. Listing the moves is slow, so
// first look for a pawn or knight that is not in line with its king, and so cannot be pinned.
static bool is_stalemated(const Position* position) {
    Color    to_move = SIDE_TO_MOVE(position);
    uint64_t king    = BITBOARD(position, to_move, KING);
    uint64_t own = 0, occupied = 0;
    for (int i = 0; i < 12; i++) {
        occupied |= position->bitboards[i];
    }
    for (Piece piece = PAWN; piece <= KING; piece++) {
        own |= BITBOARD(position, to_move, piece);
    }

    if (king != 0) {
        uint64_t square = (uint64_t) __builtin_ctzll(king);
        uint64_t lines  = bishop_attacks(square, 0) | rook_attacks(square, 0);
        uint64_t pawns  = BITBOARD(position, to_move, PAWN) & ~lines;
        uint64_t pushes = (to_move == WHITE) ? pawns << 8 : pawns >> 8;
        if ((pushes & ~occupied) != 0) {
            return false;
        }
        uint64_t knights = BITBOARD(position, to_move, KNIGHT) & ~lines;
        while (knights != 0) {
            if ((knight_attacks((uint64_t) __builtin_ctzll(knights)) & ~own) != 0) {
                return false;
            }
            knights &= knights - 1;
        }
    }
    return is_stalemate(position, to_move);
}

// Returns the score of `position` from the side to move's perspective. It is exact if it is between
// `alpha` and `beta`, and otherwise only a bound.
static int negamax(Search*   search,
                   Position* position,
                   int       depth,
                   int       ply,
                   int       alpha,
                   int       beta,
                   bool      after_null_move) {
    search->pv_length[ply]                 = 0;
    search->keys[search->root_index + ply] = position->key;
    bool in_check                          = is_in_check(position, SIDE_TO_MOVE(position));
    if (ply > 0 && is_draw(search, position, ply, in_check)) {
        visit_node(search); // Counts it, within the node limit
        return 0;
    }

    // Search a ply deeper in check. There are few replies, and it is too early to judge the position.
    bool full_width = search->limits->full_width;
    if (in_check && !full_width && ply < 2 * search->root_depth) {
        depth++;
    }

    if (depth <= 0 || ply >= MAX_PLY) {
        return quiescence(search, position, ply, alpha, beta);
    }

    if (visit_node(search)) {
        return 0;
    }

    // Most nodes are only searched to show that they are no better than what is already known, with
    // an empty window. The others are on what may become the best line.
    bool                may_be_best_line = beta - alpha > 1;
    TranspositionTable* table            = search->limits->table;
    Move                first_move       = (ply == 0) ? search->first_move : 0;
    TableEntry          entry;
    if (table != NULL && table_probe(table, position->key, &entry)) {
        if (first_move == 0) {
            first_move = entry.move;
        }
        int score = score_from_table(entry.score, ply);
        if (!may_be_best_line && entry.depth >= depth && is_clock_safe(position, entry.depth)
            && is_cutoff(&entry, score, alpha, beta)) {
            return score;
        }
    }

    // The shortcuts would overlook a fifty-move draw that is close, so they are left out then
    if (!may_be_best_line && !in_check && !full_width && abs(beta) < MATE_SCORE - MAX_PLY
        && is_clock_safe(position, depth)) {
        int estimate = evaluate_position(search, position);

        // So far ahead that the opponent will not catch up in a few plies
        if (depth <= 6 && estimate - 80 * depth >= beta && !is_stalemated(position)) {
            return estimate;
        }

        // If passing the turn is good enough, then a real move is too
        if (depth >= 3 && estimate >= beta && !after_null_move && has_pieces(position)) {
            Position next = *position;
            execute_null_move(&next);
            int score
                = -negamax(search, &next, depth - 4 - depth / 6, ply + 1, -beta, -beta + 1, true);
            if (search->stopped) {
                return 0;
            }
            if (score >= beta && !is_stalemated(position)) {
                return score < MATE_SCORE - MAX_PLY ? score : beta; // Not a proven mate
            }
        }
    }

    Move moves[MAX_MOVES];
    int  count = generate_legal_moves(position, moves);
    if (count == 0) {
        return in_check ? -(MATE_SCORE - ply) : 0;
    }
    bool restricted = ply == 0 && search->limits->root_move_count > 0;
    if (restricted) {
        count = restrict_moves(search->limits, moves, count);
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
        if (ply == 0 && i == 0) {
            // Something to play if the search is stopped before it is done with any move
            search->pv[0][0]     = move;
            search->pv_length[0] = 1;
        }

        int score;
        if (i == 0) {
            score = -negamax(search, &next, depth - 1, ply + 1, -beta, -alpha, false);
        } else {
            // Only check whether the move is better than the best one so far, first with a reduced
            // depth if it is unlikely to be, and search it properly if so
            int reduction = 0;
            if (!full_width && depth >= 3 && i >= 3 && !in_check && priorities[i] < KILLER_PRIORITY
                && !is_in_check(&next, SIDE_TO_MOVE(&next))) {
                reduction = late_move_reduction(depth, i);
                if (may_be_best_line && reduction > 0) {
                    reduction--;
                }
            }
            score = -negamax(search,
                             &next,
                             depth - 1 - reduction,
                             ply + 1,
                             -alpha - 1,
                             -alpha,
                             false);
            if (reduction > 0 && score > alpha && !search->stopped) {
                score = -negamax(search, &next, depth - 1, ply + 1, -alpha - 1, -alpha, false);
            }
            if (score > alpha && score < beta && !search->stopped) {
                score = -negamax(search, &next, depth - 1, ply + 1, -beta, -alpha, false);
            }
        }
        if (search->stopped) {
            return 0;
        }

        if (score > best_score) {
            best_score = score;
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

    // The score of a restricted root is not the score of the position
    if (table != NULL && !restricted) {
        entry.move  = best_move;
        entry.score = score_to_table(best_score, ply);
        entry.depth = is_clock_safe(position, depth) ? depth : 0; // 0 keeps only the move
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

// Searches the root to `depth`, starting with a narrow window around the score of the previous depth
static int search_root(Search* search, Position* root, int depth, int previous_score) {
    int margin = ASPIRATION_MARGIN;
    int alpha  = -SCORE_BOUND;
    int beta   = SCORE_BOUND;
    if (depth >= 4 && abs(previous_score) < MATE_SCORE - MAX_PLY) {
        alpha = previous_score - margin;
        beta  = previous_score + margin;
    }

    search->root_depth = depth;
    while (true) {
        int score = negamax(search, root, depth, 0, alpha, beta, false);
        if (search->stopped || (score > alpha && score < beta)) {
            return score;
        }

        // The score is only a bound, so widen the window on that side
        margin *= 4;
        bool give_up = margin > 1000;
        if (score <= alpha) {
            alpha = give_up ? -SCORE_BOUND : score - margin;
        } else {
            beta = give_up ? SCORE_BOUND : score + margin;
        }
    }
}

// Searches one ply deeper at a time from `first_depth` on. `shared` is NULL for helpers.
static SearchResult deepen(Search* search, Position* root, int first_depth, const Shared* shared) {
    const SearchLimits* limits    = search->limits;
    SearchResult        result    = { 0 };
    int                 max_depth = limits->depth;
    if (max_depth <= 0 || max_depth > MAX_PLY) {
        max_depth = MAX_PLY;
    }

    // A drawn position still gets a best move, as the game may go on until a player claims the draw
    search->keys[search->root_index] = root->key;
    bool drawn         = is_draw(search, root, 0, is_in_check(root, SIDE_TO_MOVE(root)));
    int  score         = 0; // Of the last depth, to aim the next one

    search->node_limit = limits->nodes;
    for (int depth = first_depth; depth <= max_depth; depth++) {
        search->min_nodes  = (depth == 1) ? MIN_NODES : 0;
        search->first_move = result.best_move;
        // A short search may never reach a check inside the tree, so also check between depths
        if (depth > 1
            && (has_passed(search, limits->time_ms) || has_passed(search, limits->soft_time_ms)
                || asked_to_stop(search))) {
            break;
        }
        score = search_root(search, root, depth, score);
        if (search->stopped) {
            // Not every move was searched, so keep the result of the previous depth. If there is none,
            // the best move so far has to do.
            if (result.depth == 0 && search->pv_length[0] > 0) {
                result.best_move = search->pv[0][0];
                result.pv_length = search->pv_length[0];
                memcpy(result.pv, search->pv[0], sizeof(result.pv));
            }
            break;
        }

        result.best_move = search->pv_length[0] > 0 ? search->pv[0][0] : 0;
        result.score     = drawn && result.best_move != 0 ? 0 : score;
        result.depth     = depth;
        result.nodes     = search->nodes;
        if (shared != NULL) {
            result.nodes += __atomic_load_n(&shared->nodes, __ATOMIC_RELAXED);
        }
        result.pv_length = search->pv_length[0];
        memcpy(result.pv, search->pv[0], sizeof(result.pv));
        if (limits->on_depth != NULL) {
            limits->on_depth(&result, clock_ms() - search->start_ms, limits->context);
        }

        if (result.best_move == 0) {
            break; // The game is over
        }
        // No faster mate than one within `depth` plies is likely to be found by looking further
        if (abs(score) >= MATE_SCORE - depth) {
            break;
        }
    }

    result.nodes = search->nodes;
    return result;
}

static void prepare(Search* search, const SearchLimits* limits) {
    search->limits    = limits;
    search->start_ms  = clock_ms();

    int history_count = limits->history_count;
    if (history_count > MAX_KEY_HISTORY) {
        history_count = MAX_KEY_HISTORY;
    }
    if (history_count > 0) {
        memcpy(search->keys,
               limits->history + limits->history_count - history_count,
               (size_t) history_count * sizeof(uint64_t));
    }
    search->root_index = history_count;
}

// The should_stop of helpers, which is called once in CHECK_INTERVAL nodes
static bool should_helper_stop(void* context) {
    Shared* shared = context;
    __atomic_fetch_add(&shared->nodes, CHECK_INTERVAL, __ATOMIC_RELAXED);
    return __atomic_load_n(&shared->stop, __ATOMIC_RELAXED);
}

static void* run_helper(void* argument) {
    Helper* helper = argument;
    // Half of the helpers are a ply ahead, so that they do not all do the same
    deepen(&helper->search, &helper->root, 1 + helper->index % 2, NULL);
    return NULL;
}

// Returns NULL if the thread could not be started, which is not a problem for the others
static Helper* start_helper(const Position* root, const SearchLimits* limits, int index) {
    Helper* helper = calloc(1, sizeof(Helper));
    if (helper == NULL) {
        return NULL;
    }
    helper->root  = *root;
    helper->index = index;
    prepare(&helper->search, limits);

    // The default size is too small for a deep search on some systems
    pthread_attr_t attributes;
    pthread_attr_init(&attributes);
    pthread_attr_setstacksize(&attributes, HELPER_STACK_SIZE);
    int error = pthread_create(&helper->thread, &attributes, run_helper, helper);
    pthread_attr_destroy(&attributes);
    if (error != 0) {
        free(helper);
        return NULL;
    }
    return helper;
}

SearchResult search_position(const Position* position, const SearchLimits* limits) {
    Search   search = { 0 };
    Position root   = *position;
    prepare(&search, limits);
    if (limits->table != NULL) {
        table_new_search(limits->table);
    }

    int helper_count = limits->threads - 1;
    if (limits->table == NULL || limits->nodes != 0 || helper_count < 0) {
        helper_count = 0;
    } else if (helper_count > MAX_THREADS - 1) {
        helper_count = MAX_THREADS - 1;
    }

    // Helpers go on until the main search is done, whatever its limits are
    Shared       shared           = { 0 };
    SearchLimits helper_limits    = { 0 };
    helper_limits.should_stop     = should_helper_stop;
    helper_limits.context         = &shared;
    helper_limits.table           = limits->table;
    helper_limits.history         = limits->history;
    helper_limits.history_count   = limits->history_count;
    helper_limits.full_width      = limits->full_width;
    helper_limits.root_moves      = limits->root_moves;
    helper_limits.root_move_count = limits->root_move_count;
    helper_limits.noise           = limits->noise;
    helper_limits.noise_seed      = limits->noise_seed;

    Helper* helpers[MAX_THREADS];
    for (int i = 0; i < helper_count; i++) {
        helpers[i] = start_helper(&root, &helper_limits, i + 1);
    }

    SearchResult result = deepen(&search, &root, 1, &shared);

    __atomic_store_n(&shared.stop, true, __ATOMIC_RELAXED);
    for (int i = 0; i < helper_count; i++) {
        if (helpers[i] != NULL) {
            pthread_join(helpers[i]->thread, NULL);
            result.nodes += helpers[i]->search.nodes;
            free(helpers[i]);
        }
    }
    return result;
}
