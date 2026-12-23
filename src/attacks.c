#include "attacks.h"

// Bishop and rook attacks use magic bitboards: https://www.chessprogramming.org/Magic_Bitboards
//
// Only the pieces on the squares in `mask` can get in the way of a slider. Multiplying them by
// `magic` moves them into the top bits, which gives an index into the attacks from that square.
typedef struct {
    uint64_t        mask;
    uint64_t        magic;
    const uint64_t* attacks;
    int             shift;
} Magic;

// Found by trial and error. For every square, no two arrangements of pieces with different attacks
// get the same index.
// clang-format off
static const uint64_t ROOK_MAGICS[64] = {
    0x0080068051E04000ULL, 0x0040001000402000ULL, 0x0080100020008008ULL, 0x4E000A0010208440ULL,
    0x4200040802002010ULL, 0x0100010008020400ULL, 0x9080608019000600ULL, 0x8100020080204100ULL,
    0x4103800480400020ULL, 0x8015004004802100ULL, 0x000200108A002040ULL, 0x0801000821001000ULL,
    0x0015000500080070ULL, 0x0120800400800200ULL, 0x0109000432001100ULL, 0x020080055B000080ULL,
    0x0080004000402002ULL, 0x5260848020004008ULL, 0x2402020014402080ULL, 0x3000808010000802ULL,
    0x0304018004810800ULL, 0x0000808004000200ULL, 0x0002040001500248ULL, 0x0012020000408401ULL,
    0x8440008080004020ULL, 0x0804200840100040ULL, 0x0820008080201000ULL, 0x2080100100082100ULL,
    0x0001000500100800ULL, 0x00A1000900028400ULL, 0x0100100400C80102ULL, 0x000001120000A044ULL,
    0x800080C004800620ULL, 0x4040081000202000ULL, 0x0D08802008801000ULL, 0x1000800800801004ULL,
    0x1004000801010010ULL, 0x0402800400800200ULL, 0x0004080204008110ULL, 0x0000404082000401ULL,
    0x00C0118861408000ULL, 0x1100220081020048ULL, 0x09A0430420050010ULL, 0x0000082200420010ULL,
    0x2110080004008080ULL, 0x2004201040680104ULL, 0x1106001451820008ULL, 0x0002224104820014ULL,
    0x00800C8044210500ULL, 0x02A0200040100040ULL, 0x040100A0001E4100ULL, 0x00204023108A0200ULL,
    0x2400080080040080ULL, 0x1289008400020900ULL, 0x0002088250010400ULL, 0x0001006084010200ULL,
    0x0001023480002141ULL, 0x0006400021810015ULL, 0x8400100840200101ULL, 0x40003000A1000825ULL,
    0x1002011008200402ULL, 0x100D000400080201ULL, 0x0020048806102904ULL, 0x8401000020804201ULL,
};

static const uint64_t BISHOP_MAGICS[64] = {
    0x4C40240122060016ULL, 0x8048110404004A80ULL, 0x8004440410414020ULL, 0x021C410060405000ULL,
    0x80CD1040D0480812ULL, 0x0002021104000082ULL, 0x08440082A8200001ULL, 0x00202A0800841002ULL,
    0x0200C40810842088ULL, 0x60C0081000C08901ULL, 0x00A3D0040042510CULL, 0x1C00110400808541ULL,
    0x0400820211084005ULL, 0x0000008860080800ULL, 0x002002020202C000ULL, 0x0400344E08040A81ULL,
    0x812800102098A080ULL, 0x00202010823A2040ULL, 0x4086400800830201ULL, 0x5008012A22004000ULL,
    0x0004801C00A00000ULL, 0x0000400200505400ULL, 0x0480408401080820ULL, 0x8000400029082824ULL,
    0x0008880804501000ULL, 0x0001600048084100ULL, 0x0108220624040400ULL, 0x0008080000820002ULL,
    0xC804040010410041ULL, 0x01080A0040208400ULL, 0x2018030480A88800ULL, 0x4040410020410810ULL,
    0x1108044010100210ULL, 0x084A100400029800ULL, 0x0801080100820C00ULL, 0x8010400808108200ULL,
    0x0084008400020500ULL, 0x0002004200290481ULL, 0x0010150200032090ULL, 0x8404042220404102ULL,
    0x0302080308004008ULL, 0x1200420820000408ULL, 0x0802002024200800ULL, 0x4020824208000084ULL,
    0x000002020C008200ULL, 0x2C40208081000882ULL, 0x2082223441000401ULL, 0x8804080081101020ULL,
    0x4401011002220808ULL, 0x81020C4202100000ULL, 0x4005004404040308ULL, 0x0820400C42020001ULL,
    0x0020206421820010ULL, 0x0150401001424008ULL, 0x02A20242020C0608ULL, 0x5020110109011200ULL,
    0x2050840108410401ULL, 0x0100090880842108ULL, 0x220008960142187AULL, 0x1111028880208820ULL,
    0x4400200042028200ULL, 0x4400010802084206ULL, 0x0000400242040100ULL, 0x0002201104010944ULL,
};
// clang-format on

// The number of arrangements of pieces in the way, summed over all squares
#define ROOK_TABLE_SIZE   102400
#define BISHOP_TABLE_SIZE 5248

static uint64_t  rook_table[ROOK_TABLE_SIZE];
static uint64_t  bishop_table[BISHOP_TABLE_SIZE];
static Magic     rook_lookup[64];
static Magic     bishop_lookup[64];
static uint64_t  knight_table[64];
static uint64_t  king_table[64];
static uint64_t  pawn_table[2][64];

static const int ROOK_STEPS[4][2]   = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
static const int BISHOP_STEPS[4][2] = { { 1, 1 }, { 1, -1 }, { -1, -1 }, { -1, 1 } };

// The square `ranks` up and `files` to the right as a bitboard, which is empty off the board
static uint64_t offset_square(int square, int ranks, int files) {
    int rank = square / 8 + ranks;
    int file = square % 8 + files;
    return (rank < 0 || rank > 7 || file < 0 || file > 7) ? 0 : 1ULL << (rank * 8 + file);
}

// Walks along the rays from `square`, up to and including the first piece on each
static uint64_t slide(int square, uint64_t occupied, const int steps[4][2]) {
    uint64_t attacks = 0;
    for (int dir = 0; dir < 4; dir++) {
        for (int i = 1; i < 8; i++) {
            uint64_t target = offset_square(square, i * steps[dir][0], i * steps[dir][1]);
            attacks |= target;
            if (target == 0 || (target & occupied)) {
                break;
            }
        }
    }
    return attacks;
}

// Like slide on an empty board, but without the last square of each ray. A piece there does not
// block anything.
static uint64_t slide_mask(int square, const int steps[4][2]) {
    uint64_t mask = 0;
    for (int dir = 0; dir < 4; dir++) {
        for (int i = 1; offset_square(square, (i + 1) * steps[dir][0], (i + 1) * steps[dir][1]);
             i++) {
            mask |= offset_square(square, i * steps[dir][0], i * steps[dir][1]);
        }
    }
    return mask;
}

static void
fill_magics(Magic lookup[64], const uint64_t magics[64], const int steps[4][2], uint64_t* table) {
    for (int square = 0; square < 64; square++) {
        Magic* entry   = &lookup[square];
        entry->mask    = slide_mask(square, steps);
        entry->magic   = magics[square];
        entry->shift   = 64 - __builtin_popcountll(entry->mask);
        entry->attacks = table;

        // Go through every subset of the mask
        uint64_t occupied = 0;
        do {
            table[(occupied * entry->magic) >> entry->shift] = slide(square, occupied, steps);
            occupied = (occupied - entry->mask) & entry->mask;
        } while (occupied != 0);
        table += 1ULL << (64 - entry->shift);
    }
}

// Runs when the program starts, or when the shared library is loaded
__attribute__((constructor)) static void fill_tables(void) {
    fill_magics(rook_lookup, ROOK_MAGICS, ROOK_STEPS, rook_table);
    fill_magics(bishop_lookup, BISHOP_MAGICS, BISHOP_STEPS, bishop_table);

    for (int square = 0; square < 64; square++) {
        for (int ranks = -2; ranks <= 2; ranks++) {
            for (int files = -2; files <= 2; files++) {
                int distance = ranks * ranks + files * files;
                if (distance == 5) {
                    knight_table[square] |= offset_square(square, ranks, files);
                } else if (distance == 1 || distance == 2) {
                    king_table[square] |= offset_square(square, ranks, files);
                }
            }
        }
        pawn_table[WHITE][square] = offset_square(square, 1, -1) | offset_square(square, 1, 1);
        pawn_table[BLACK][square] = offset_square(square, -1, -1) | offset_square(square, -1, 1);
    }
}

static uint64_t look_up(const Magic* entry, uint64_t occupied) {
    return entry->attacks[((occupied & entry->mask) * entry->magic) >> entry->shift];
}

uint64_t knight_attacks(uint64_t square) { return knight_table[square]; }

uint64_t king_attacks(uint64_t square) { return king_table[square]; }

uint64_t pawn_attacks(Color color, uint64_t square) { return pawn_table[color][square]; }

uint64_t bishop_attacks(uint64_t square, uint64_t occupied) {
    return look_up(&bishop_lookup[square], occupied);
}

uint64_t rook_attacks(uint64_t square, uint64_t occupied) {
    return look_up(&rook_lookup[square], occupied);
}
