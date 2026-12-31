#include "clock.h"
#include "fen.h"
#include "movement.h"

#include <stdio.h>
#include <stdlib.h>

// Times move generation by counting the positions reachable in a number of moves (perft).
//   perft             runs the benchmark positions and checks their counts
//   perft DEPTH [FEN] counts one position, the starting position by default

#define MAX_DEPTH 20

typedef struct {
    const char* name;
    const char* fen;
    int         depth;
    uint64_t    expected; // From https://www.chessprogramming.org/Perft_Results
} Benchmark;

static const Benchmark benchmarks[] = {
    { "Start", START_FEN, 6, 119060324 },
    { "Kiwipete",
      "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
      5,
      193690690 },
    { "Endgame", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 7, 178633661 },
};

static uint64_t perft(const Position* position, int depth) {
    Move moves[MAX_MOVES];
    int  count = generate_legal_moves(position, moves);
    if (depth == 1) {
        return (uint64_t) count;
    }

    uint64_t nodes = 0;
    for (int i = 0; i < count; i++) {
        Position next = *position;
        execute_move(&next, moves[i]);
        nodes += perft(&next, depth - 1);
    }
    return nodes;
}

// Prints the count and speed for one position, and returns the count
static uint64_t run(const char* name, const Position* position, int depth) {
    uint64_t start   = clock_ms();
    uint64_t nodes   = perft(position, depth);
    uint64_t elapsed = clock_ms() - start;

    printf("%-8s depth %d: %llu positions in %llu ms",
           name,
           depth,
           (unsigned long long) nodes,
           (unsigned long long) elapsed);
    if (elapsed > 0) {
        printf(", %.1f million per second", (double) nodes / (double) elapsed / 1000.0);
    }
    printf("\n");
    fflush(stdout);
    return nodes;
}

int main(int argc, char** argv) {
    Position position;

    if (argc > 1) {
        char* end;
        long  depth = strtol(argv[1], &end, 10);
        if (argc > 3 || *end != '\0' || depth < 1 || depth > MAX_DEPTH
            || !position_from_fen(&position, argc > 2 ? argv[2] : START_FEN)) {
            fprintf(stderr, "usage: perft [DEPTH [FEN]], with a depth from 1 to %d\n", MAX_DEPTH);
            return 1;
        }
        run("Position", &position, (int) depth);
        return 0;
    }

    int status = 0;
    for (size_t i = 0; i < sizeof(benchmarks) / sizeof(benchmarks[0]); i++) {
        const Benchmark* benchmark = &benchmarks[i];
        if (!position_from_fen(&position, benchmark->fen)
            || run(benchmark->name, &position, benchmark->depth) != benchmark->expected) {
            fprintf(stderr, "%s: wrong count\n", benchmark->name);
            status = 1;
        }
    }
    return status;
}
