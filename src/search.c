#include "search.h"

#include "evaluation.h"
#include "movement.h"

#include <stdbool.h>

// Higher than any score. INT_MAX would not work as well, since -INT_MIN overflows.
#define SCORE_BOUND 32000

typedef struct {
    uint64_t nodes;
    Move     best_move; // At the root
} Search;

// Guesses how good `move` is, to decide which moves to search first
static int move_priority(Position* position, Move move) {
    Color    to_move  = SIDE_TO_MOVE(position);
    Color    opponent = (to_move == WHITE) ? BLACK : WHITE;
    uint64_t from     = move & 0x3F;
    uint64_t to       = (move >> 6) & 0x3F;
    int      priority = 0;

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

static void prioritize_moves(Position* position, const Move* moves, int* priorities, int count) {
    for (int i = 0; i < count; i++) {
        priorities[i] = move_priority(position, moves[i]);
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

// Like negamax, but only follows captures, promotions and replies to check, until the position is
// quiet enough to evaluate. Stalemate is not detected here.
static int quiescence(Search* search, Position* position, int ply, int alpha, int beta) {
    search->nodes++;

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
    prioritize_moves(position, moves, priorities, count);

    for (int i = 0; i < count; i++) {
        Position next = *position;
        execute_move(&next, pick_move(moves, priorities, count, i));
        int score = -quiescence(search, &next, ply + 1, -beta, -alpha);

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
    if (depth <= 0 || ply >= MAX_PLY) {
        return quiescence(search, position, ply, alpha, beta);
    }

    search->nodes++;

    Move moves[MAX_MOVES];
    int  count = generate_legal_moves(position, moves);
    if (count == 0) {
        return is_in_check(position, SIDE_TO_MOVE(position)) ? -(MATE_SCORE - ply) : 0;
    }

    int priorities[MAX_MOVES];
    prioritize_moves(position, moves, priorities, count);

    int best_score = -SCORE_BOUND;
    for (int i = 0; i < count; i++) {
        Move     move = pick_move(moves, priorities, count, i);
        Position next = *position;
        execute_move(&next, move);
        int score = -negamax(search, &next, depth - 1, ply + 1, -beta, -alpha);

        if (score > best_score) {
            best_score = score;
            if (ply == 0) {
                search->best_move = move;
            }
        }
        if (score > alpha) {
            alpha = score;
        }
        if (alpha >= beta) {
            break; // The opponent has a better option earlier, and will not allow this position
        }
    }

    return best_score;
}

SearchResult search_position(const Position* position, const SearchLimits* limits) {
    Search       search = { 0 };
    Position     root   = *position;

    SearchResult result = { 0 };
    result.score        = negamax(&search, &root, limits->depth, 0, -SCORE_BOUND, SCORE_BOUND);
    result.best_move    = search.best_move;
    result.nodes        = search.nodes;
    return result;
}
