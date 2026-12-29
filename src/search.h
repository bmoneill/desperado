#ifndef DESPERADO_SEARCH_H
#define DESPERADO_SEARCH_H

/**
 * @file
 * Finding the best move.
 */

#include "position.h"
#include "transposition.h"

#include <stdbool.h>
#include <stdint.h>

/** No line is searched further than this many plies from the root */
#define MAX_PLY 128

/** No more than this many of the most recent positions in the game are checked for repetitions */
#define MAX_KEY_HISTORY 256

/** The most threads that a search uses, including the one that called it */
#define MAX_THREADS 256

/** The halfmove clock at which the game is drawn by the fifty-move rule */
#define FIFTY_MOVE_PLIES 100

/**
 * The score for giving checkmate. A mate that is `n` plies away scores `MATE_SCORE - n`, so that
 * faster mates are better, and being mated in `n` plies scores `-(MATE_SCORE - n)`.
 */
#define MATE_SCORE 31000

/** What a search has found */
typedef struct {
    Move best_move; /**< 0 if there are no legal moves */
    int  score; /**< In centipawns from the side to move's perspective, or a mate score */

    /**
     * The last depth that was completed, which `best_move` and `score` are from. 0 if not even depth 1
     * was, in which case `best_move` is the best of the moves that were searched, and `score` is 0.
     */
    int      depth;
    uint64_t nodes; /**< Positions visited by all threads. Only approximate in `on_depth`. */
    Move     pv[MAX_PLY]; /**< The best line, starting with `best_move` */
    int      pv_length; /**< How many moves of `pv` are valid, which may be fewer than `depth` */
} SearchResult;

/**
 * When to stop searching. A limit of 0 is no limit, but at least one of depth, nodes, time_ms,
 * soft_time_ms and should_stop should be set. The other limits only cut depth 1 short if it takes more
 * than 10000 nodes, which is rare. Either way there is a best move, if there is a legal one.
 */
typedef struct {
    int      depth; /**< Plies to search before only following captures, at most MAX_PLY */
    uint64_t nodes; /**< Positions to visit */
    uint64_t time_ms; /**< Milliseconds to search for */
    uint64_t soft_time_ms; /**< Milliseconds after which no further depth is started */

    /**
     * Play worse on purpose: every evaluation is off by up to this many centipawns. By how much
     * depends on the position and `noise_seed`.
     */
    int      noise;
    uint64_t noise_seed; /**< Any number. The same one gives the same misjudgments. */

    /**
     * Only consider these moves for the side to move, which must be legal. All moves are considered if
     * `root_move_count` is 0.
     */
    const Move* root_moves;
    int         root_move_count; /**< Length of `root_moves` */

    /**
     * Search every line to the full depth, without the shortcuts that rarely miss something. This is
     * much slower, and only useful for testing.
     */
    bool full_width;

    /**
     * Keys of the positions that came before in the game, oldest first, to recognize repetitions.
     * Only those since the last capture or pawn move matter. May be NULL if `history_count` is 0.
     */
    const uint64_t* history;
    int             history_count; /**< Length of `history`, without the position to search */

    /**
     * Search on this many threads, which share what they find through the table. 0 is the same as 1.
     * Without a table or with a limit on nodes, only one is used.
     */
    int threads;

    /** Speeds up the search, and the next ones if it is reused. May be NULL. */
    TranspositionTable* table;

    /**
     * Called every so often during the search, which stops if it returns true. May be NULL. Like
     * `on_depth`, it is only called on the thread that called search_position.
     */
    bool (*should_stop)(void* context);

    /**
     * Called after each completed depth, with the time since the search started. May be NULL. `result`
     * is only valid during the call.
     */
    void (*on_depth)(const SearchResult* result, uint64_t elapsed_ms, void* context);
    void* context; /**< Passed to `should_stop` and `on_depth` */
} SearchLimits;

/**
 * Finds the best move for the side to move, by searching one ply deeper at a time until a limit is
 * reached or the fastest forced mate is found.
 *
 * Draws by repetition, the fifty-move rule and insufficient material score 0. There is still a best
 * move if `position` itself is such a draw, as the game may go on until a player claims it.
 *
 * Blocks until the search is over, and needs up to about half a megabyte of stack. Searches may run at
 * the same time on different threads, but not with the same table.
 */
SearchResult search_position(const Position* position, const SearchLimits* limits);

#endif
