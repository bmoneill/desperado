#include "fen.h"

#include "hash.h"

#include "movement.h"

#include <stdio.h>
#include <string.h>

// Indexed by (color * 6) + piece, like Position.bitboards
static const char PIECE_CHARS[] = "PNBRQKpnbrqk";

// In FEN order, which is also the order of the castling right bits
static const char CASTLING_CHARS[] = "KQkq";

// ===============================
// Parsing
// ===============================

// Each parse_* function reads one field, advancing `*fen` past it

static bool parse_placement(const char** fen, Position* position) {
    const char* c              = *fen;
    int         rank           = 7;
    int         file           = 0;
    bool        previous_digit = false;

    for (; *c != '\0' && *c != ' '; c++) {
        if (*c == '/') {
            if (file != 8 || rank == 0) {
                return false;
            }
            rank--;
            file           = 0;
            previous_digit = false;
        } else if (*c >= '1' && *c <= '8') {
            file += *c - '0';
            if (previous_digit || file > 8) {
                return false;
            }
            previous_digit = true;
        } else {
            const char* piece = strchr(PIECE_CHARS, *c);
            if (piece == NULL || file > 7) {
                return false;
            }
            position->bitboards[piece - PIECE_CHARS] |= 1ULL << (rank * 8 + file);
            file++;
            previous_digit = false;
        }
    }

    *fen = c;
    return rank == 0 && file == 8;
}

static bool parse_side_to_move(const char** fen, Position* position) {
    if (**fen == 'b') {
        position->state_flags |= BLACK_TO_MOVE_FLAG;
    } else if (**fen != 'w') {
        return false;
    }

    (*fen)++;
    return true;
}

static bool parse_castling_rights(const char** fen, Position* position) {
    const char* c = *fen;

    if (*c == '-') {
        *fen = c + 1;
        return true;
    }

    // Matching in order rejects duplicates and misordered rights
    for (int i = 0; i < 4; i++) {
        if (*c == CASTLING_CHARS[i]) {
            position->state_flags |= (uint32_t) WHITE_KINGSIDE_RIGHT_FLAG << i;
            c++;
        }
    }

    bool any = c != *fen;
    *fen     = c;
    return any;
}

static bool parse_en_passant(const char** fen, Position* position) {
    const char* c = *fen;

    if (*c == '-') {
        *fen = c + 1;
        return true;
    }

    if (c[0] < 'a' || c[0] > 'h' || (c[1] != '3' && c[1] != '6')) {
        return false;
    }

    position->state_flags |= EN_PASSANT_AVAILABLE_FLAG | (uint32_t) (c[0] - 'a');
    if (c[1] == '6') {
        position->state_flags |= EN_PASSANT_SIXTH_RANK_FLAG;
    }

    *fen = c + 2;
    return true;
}

static bool parse_counter(const char** fen, uint16_t* counter) {
    const char* c     = *fen;
    uint32_t    value = 0;

    for (; *c >= '0' && *c <= '9'; c++) {
        value = value * 10 + (uint32_t) (*c - '0');
        if (value > UINT16_MAX) {
            return false;
        }
    }

    bool any = c != *fen;
    *fen     = c;
    *counter = (uint16_t) value;
    return any;
}

static bool parse_space(const char** fen) {
    if (**fen != ' ') {
        return false;
    }

    (*fen)++;
    return true;
}

// ===============================
// Validation
// ===============================

static int count_bits(uint64_t bitboard) {
    int count = 0;
    for (; bitboard != 0; bitboard &= bitboard - 1) {
        count++;
    }
    return count;
}

static bool has_piece(const Position* position, Color color, Piece piece, int square) {
    return (BITBOARD(position, color, piece) & (1ULL << square)) != 0;
}

static bool has_valid_material(const Position* position, Color color) {
    // How many of each piece a side starts with, from PAWN to KING
    static const int INITIAL[6] = { 8, 2, 2, 2, 1, 1 };

    int              pawns      = count_bits(BITBOARD(position, color, PAWN));
    int              promoted   = 0;
    for (int piece = KNIGHT; piece <= QUEEN; piece++) {
        int extra = count_bits(BITBOARD(position, color, piece)) - INITIAL[piece];
        promoted += extra > 0 ? extra : 0;
    }

    // Every piece beyond the initial set took a pawn to make
    return count_bits(BITBOARD(position, color, KING)) == 1 && pawns + promoted <= 8;
}

static bool has_valid_castling_rights(const Position* position) {
    for (int i = 0; i < 4; i++) {
        if (!(position->state_flags & ((uint32_t) WHITE_KINGSIDE_RIGHT_FLAG << i))) {
            continue;
        }

        Color color = i < 2 ? WHITE : BLACK;
        int   home  = color == WHITE ? 0 : 56; // The a-file square of the back rank
        int   rook  = home + (i % 2 == 0 ? 7 : 0);
        if (!has_piece(position, color, KING, home + 4)
            || !has_piece(position, color, ROOK, rook)) {
            return false;
        }
    }

    return true;
}

static bool has_valid_en_passant(Position* position) {
    if (!(position->state_flags & EN_PASSANT_AVAILABLE_FLAG)) {
        return true;
    }

    // The pawn that just double pushed belongs to the side not to move
    Color mover = SIDE_TO_MOVE(position) == WHITE ? BLACK : WHITE;
    int   rank  = (position->state_flags & EN_PASSANT_SIXTH_RANK_FLAG) ? 5 : 2;
    if (rank != (mover == WHITE ? 2 : 5)) {
        return false;
    }

    int file      = (int) (position->state_flags & EN_PASSANT_FILE_MASK);
    int target    = rank * 8 + file;
    int direction = mover == WHITE ? 8 : -8;

    return is_square_empty(position, target) && is_square_empty(position, target - direction)
           && has_piece(position, mover, PAWN, target + direction);
}

static bool is_valid_position(Position* position) {
    const uint64_t back_ranks = 0xFF000000000000FFULL;
    if ((BITBOARD(position, WHITE, PAWN) | BITBOARD(position, BLACK, PAWN)) & back_ranks) {
        return false;
    }

    Color opponent = SIDE_TO_MOVE(position) == WHITE ? BLACK : WHITE;

    return has_valid_material(position, WHITE) && has_valid_material(position, BLACK)
           && has_valid_castling_rights(position) && has_valid_en_passant(position)
           && !is_in_check(position, opponent);
}

// ===============================
// Primary functions
// ===============================

bool position_from_fen(Position* position, const char* fen) {
    Position parsed;
    memset(&parsed, 0, sizeof(Position));

    bool well_formed = parse_placement(&fen, &parsed) && parse_space(&fen)
                       && parse_side_to_move(&fen, &parsed) && parse_space(&fen)
                       && parse_castling_rights(&fen, &parsed) && parse_space(&fen)
                       && parse_en_passant(&fen, &parsed) && parse_space(&fen)
                       && parse_counter(&fen, &parsed.halfmove_clock) && parse_space(&fen)
                       && parse_counter(&fen, &parsed.fullmove_number) && *fen == '\0';

    if (!well_formed || parsed.fullmove_number == 0 || !is_valid_position(&parsed)) {
        return false;
    }

    parsed.key = hash_position(&parsed);
    *position  = parsed;
    return true;
}

bool position_to_fen(const Position* position, char* buffer, size_t size) {
    char   fen[FEN_BUFFER_SIZE];
    size_t length = 0;

    for (int rank = 7; rank >= 0; rank--) {
        int empty = 0;
        for (int file = 0; file < 8; file++) {
            uint64_t square = 1ULL << (rank * 8 + file);
            char     piece  = '\0';
            for (int i = 0; i < 12; i++) {
                if (position->bitboards[i] & square) {
                    piece = PIECE_CHARS[i];
                    break;
                }
            }

            if (piece == '\0') {
                empty++;
                continue;
            }

            if (empty > 0) {
                fen[length++] = (char) ('0' + empty);
                empty         = 0;
            }
            fen[length++] = piece;
        }

        if (empty > 0) {
            fen[length++] = (char) ('0' + empty);
        }
        if (rank > 0) {
            fen[length++] = '/';
        }
    }

    fen[length++]         = ' ';
    fen[length++]         = SIDE_TO_MOVE(position) == WHITE ? 'w' : 'b';
    fen[length++]         = ' ';

    size_t castling_start = length;
    for (int i = 0; i < 4; i++) {
        if (position->state_flags & ((uint32_t) WHITE_KINGSIDE_RIGHT_FLAG << i)) {
            fen[length++] = CASTLING_CHARS[i];
        }
    }
    if (length == castling_start) {
        fen[length++] = '-';
    }
    fen[length++] = ' ';

    if (position->state_flags & EN_PASSANT_AVAILABLE_FLAG) {
        fen[length++] = (char) ('a' + (position->state_flags & EN_PASSANT_FILE_MASK));
        fen[length++] = (position->state_flags & EN_PASSANT_SIXTH_RANK_FLAG) ? '6' : '3';
    } else {
        fen[length++] = '-';
    }

    unsigned fullmove = position->fullmove_number > 0 ? position->fullmove_number : 1;
    length += (size_t) snprintf(fen + length,
                                sizeof(fen) - length,
                                " %u %u",
                                (unsigned) position->halfmove_clock,
                                fullmove);

    if (length + 1 > size) {
        return false;
    }

    memcpy(buffer, fen, length + 1);
    return true;
}
