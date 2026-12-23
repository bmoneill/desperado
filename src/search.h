#ifndef DESPERADO_SEARCH_H
#define DESPERADO_SEARCH_H

#include "position.h"

#include <stdint.h>

/** No line is searched further than this many plies from the root */
#define MAX_PLY 128

/**
 * The score for giving checkmate. A mate that is `n` plies away scores `MATE_SCORE - n`, so that
 * faster mates are better, and being mated in `n` plies scores `-(MATE_SCORE - n)`.
 */
#define MATE_SCORE 31000

typedef struct {
    int depth; // Plies to search, at least 1
} SearchLimits;

typedef struct {
    Move     best_move; // 0 if there are no legal moves
    int      score; // In centipawns from the side to move's perspective, or a mate score
    uint64_t nodes; // Positions visited
} SearchResult;

/**
 * Finds the best move for the side to move.
 *
 * Draws by repetition, the fifty-move rule and insufficient material are not detected.
 */
SearchResult search_position(const Position* position, const SearchLimits* limits);

#endif
