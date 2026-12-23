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

// Returns the score of `position` from the side to move's perspective. It is exact if it is between
// `alpha` and `beta`, and otherwise only a bound.
static int negamax(Search* search, Position* position, int depth, int ply, int alpha, int beta) {
    search->nodes++;

    Move moves[MAX_MOVES];
    int  count = generate_legal_moves(position, moves);
    if (count == 0) {
        return is_in_check(position, SIDE_TO_MOVE(position)) ? -(MATE_SCORE - ply) : 0;
    }
    if (depth <= 0 || ply >= MAX_PLY) {
        return evaluate(position);
    }

    int best_score = -SCORE_BOUND;
    for (int i = 0; i < count; i++) {
        Position next = *position;
        execute_move(&next, moves[i]);
        int score = -negamax(search, &next, depth - 1, ply + 1, -beta, -alpha);

        if (score > best_score) {
            best_score = score;
            if (ply == 0) {
                search->best_move = moves[i];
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
