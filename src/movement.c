#include "movement.h"

#include "attacks.h"
#include "hash.h"

#include <stdbool.h>

// The castling rights lost when a piece moves from, or is captured on, `square`
static uint32_t lost_castling_rights(uint64_t square) {
    switch (square) {
    case 0: // a1
        return WHITE_QUEENSIDE_RIGHT_FLAG;
    case 4: // e1
        return WHITE_KINGSIDE_RIGHT_FLAG | WHITE_QUEENSIDE_RIGHT_FLAG;
    case 7: // h1
        return WHITE_KINGSIDE_RIGHT_FLAG;
    case 56: // a8
        return BLACK_QUEENSIDE_RIGHT_FLAG;
    case 60: // e8
        return BLACK_KINGSIDE_RIGHT_FLAG | BLACK_QUEENSIDE_RIGHT_FLAG;
    case 63: // h8
        return BLACK_KINGSIDE_RIGHT_FLAG;
    default:
        return 0;
    }
}

// Adds the castling moves of a king on `from_square`, which move it two squares towards the rook
static void castling_moves(
    const Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count) {
    // can_castle assumes the king is on its home square, so only ask it about a king that is there
    uint64_t home_square = (to_move == WHITE) ? SQUARE('e', 1) : SQUARE('e', 8);
    if (from_square != home_square) {
        return;
    }

    if (can_castle(position, to_move, true)) {
        moves[(*move_count)++] = BUILD_MOVE(from_square, from_square + 2, 0, KINGSIDE_CASTLE_FLAG);
    }
    if (can_castle(position, to_move, false)) {
        moves[(*move_count)++] = BUILD_MOVE(from_square, from_square - 2, 0, QUEENSIDE_CASTLE_FLAG);
    }
}

// ===============================
// Primary functions
// ===============================

// The squares of every piece of `color`
static uint64_t pieces_of(const Position* position, Color color) {
    return BITBOARD(position, color, PAWN) | BITBOARD(position, color, KNIGHT)
           | BITBOARD(position, color, BISHOP) | BITBOARD(position, color, ROOK)
           | BITBOARD(position, color, QUEEN) | BITBOARD(position, color, KING);
}

uint64_t
attackers_of(const Position* position, Color attacker, uint64_t square, uint64_t occupied) {
    Color    opponent = (attacker == WHITE) ? BLACK : WHITE;
    uint64_t queens   = BITBOARD(position, attacker, QUEEN);

    // A pawn on `square` would attack the squares that enemy pawns attack it from
    return (pawn_attacks(opponent, square) & BITBOARD(position, attacker, PAWN))
           | (knight_attacks(square) & BITBOARD(position, attacker, KNIGHT))
           | (king_attacks(square) & BITBOARD(position, attacker, KING))
           | (bishop_attacks(square, occupied) & (BITBOARD(position, attacker, BISHOP) | queens))
           | (rook_attacks(square, occupied) & (BITBOARD(position, attacker, ROOK) | queens));
}

// Adds a move from `from_square` to each square in `targets`, some of which are in `enemies`
static void
add_moves(uint64_t from_square, uint64_t targets, uint64_t enemies, Move* moves, int* move_count) {
    while (targets != 0) {
        uint64_t to_square = (uint64_t) __builtin_ctzll(targets);
        uint32_t flags     = ((enemies >> to_square) & 1) ? CAPTURE_FLAG : 0;
        targets &= targets - 1; // Clear the lowest set bit
        moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, 0, flags);
    }
}

// Writes the legal moves for the side to move, or only those that are captures or promotions
static int generate_moves(const Position* position, Move moves[MAX_MOVES], bool only_captures) {
    Color    to_move  = SIDE_TO_MOVE(position);
    Color    opponent = (to_move == WHITE) ? BLACK : WHITE;
    uint64_t own      = pieces_of(position, to_move);
    uint64_t enemies  = pieces_of(position, opponent);
    uint64_t occupied = own | enemies;
    uint64_t allowed  = only_captures ? enemies : ~own;
    int      count    = 0;

    for (Piece piece = PAWN; piece <= KING; piece++) {
        uint64_t remaining = BITBOARD(position, to_move, piece);
        while (remaining != 0) {
            uint64_t square  = (uint64_t) __builtin_ctzll(remaining);
            uint64_t targets = 0;
            remaining &= remaining - 1;

            switch (piece) {
            case PAWN:
                pawn_moves(position, to_move, square, moves, &count);
                break;
            case KNIGHT:
                targets = knight_attacks(square);
                break;
            case BISHOP:
                targets = bishop_attacks(square, occupied);
                break;
            case ROOK:
                targets = rook_attacks(square, occupied);
                break;
            case QUEEN:
                targets = bishop_attacks(square, occupied) | rook_attacks(square, occupied);
                break;
            case KING:
                targets = king_attacks(square);
                break;
            }
            add_moves(square, targets & allowed, enemies, moves, &count);
            if (piece == KING && !only_captures) {
                castling_moves(position, to_move, square, moves, &count);
            }
        }
    }

    // Unless the king is in check, moving a piece that does not shield it from anything is safe. The
    // exceptions are the king itself, and en passant, which empties two squares.
    uint64_t king    = BITBOARD(position, to_move, KING);
    uint64_t suspect = king;
    if (king != 0) {
        uint64_t square = (uint64_t) __builtin_ctzll(king);
        if (attackers_of(position, opponent, square, occupied) != 0) {
            suspect = own;
        } else {
            suspect |= own & (bishop_attacks(square, occupied) | rook_attacks(square, occupied));
        }
    }

    int legal = 0;
    for (int i = 0; i < count; i++) {
        if (only_captures && !(moves[i] & (CAPTURE_FLAG | PROMOTION_FLAG))) {
            continue;
        }

        if (((suspect >> (moves[i] & 0x3F)) & 1) || (moves[i] & EN_PASSANT_FLAG)) {
            Position next = *position;
            execute_move(&next, moves[i]);
            if (is_in_check(&next, to_move)) {
                continue;
            }
        }
        moves[legal++] = moves[i];
    }

    return legal;
}

int generate_legal_moves(const Position* position, Move moves[MAX_MOVES]) {
    return generate_moves(position, moves, false);
}

int generate_legal_captures(const Position* position, Move moves[MAX_MOVES]) {
    return generate_moves(position, moves, true);
}

void execute_move(Position* position, Move move) {
    Color    to_move  = SIDE_TO_MOVE(position);
    Color    opponent = (to_move == WHITE) ? BLACK : WHITE;
    uint64_t from     = move & 0x3F;
    uint64_t to       = (move >> 6) & 0x3F;
    Piece    piece    = piece_at(position, from, to_move);

    position->key ^= hash_state(position);

    // An en passant capture takes the pawn behind the target square
    uint64_t capture_square = to;
    if (move & EN_PASSANT_FLAG) {
        capture_square = (to_move == WHITE) ? to - 8 : to + 8;
    }

    bool capture = false;
    for (Piece captured = PAWN; captured <= KING; captured++) {
        if (BITBOARD(position, opponent, captured) & (1ULL << capture_square)) {
            BITBOARD(position, opponent, captured) &= ~(1ULL << capture_square);
            position->key ^= hash_piece(opponent, captured, capture_square);
            capture = true;
        }
    }

    Piece placed = piece;
    if (move & PROMOTION_FLAG) {
        placed = (Piece) (((move >> 12) & 0x03) + KNIGHT);
    }
    BITBOARD(position, to_move, piece) &= ~(1ULL << from);
    BITBOARD(position, to_move, placed) |= 1ULL << to;
    position->key ^= hash_piece(to_move, piece, from) ^ hash_piece(to_move, placed, to);

    // Castling also moves the rook, to the square the king passed over
    if (move & (KINGSIDE_CASTLE_FLAG | QUEENSIDE_CASTLE_FLAG)) {
        bool     kingside  = (move & KINGSIDE_CASTLE_FLAG) != 0;
        uint64_t rook_from = kingside ? from + 3 : from - 4;
        uint64_t rook_to   = kingside ? from + 1 : from - 1;
        BITBOARD(position, to_move, ROOK) ^= (1ULL << rook_from) | (1ULL << rook_to);
        position->key ^= hash_piece(to_move, ROOK, rook_from) ^ hash_piece(to_move, ROOK, rook_to);
    }

    position->state_flags &= ~lost_castling_rights(from);
    position->state_flags &= ~lost_castling_rights(to);

    position->state_flags &= ~(uint32_t) (EN_PASSANT_FILE_MASK | EN_PASSANT_SIXTH_RANK_FLAG
                                          | EN_PASSANT_AVAILABLE_FLAG);
    if (move & DOUBLE_PAWN_PUSH_FLAG) {
        position->state_flags |= EN_PASSANT_AVAILABLE_FLAG | (uint32_t) (from % 8);
        if (to_move == BLACK) {
            position->state_flags |= EN_PASSANT_SIXTH_RANK_FLAG;
        }
    }

    if (piece == PAWN || capture) {
        position->halfmove_clock = 0;
    } else {
        position->halfmove_clock++;
    }
    if (to_move == BLACK) {
        position->fullmove_number++;
    }
    position->state_flags ^= BLACK_TO_MOVE_FLAG;
    position->key ^= hash_state(position);
}

void execute_null_move(Position* position) {
    position->key ^= hash_state(position);
    position->state_flags &= ~(uint32_t) (EN_PASSANT_FILE_MASK | EN_PASSANT_SIXTH_RANK_FLAG
                                          | EN_PASSANT_AVAILABLE_FLAG);
    position->state_flags ^= BLACK_TO_MOVE_FLAG;
    position->key ^= hash_state(position);
    position->halfmove_clock = 0;
}

// ===============================
// Piece-specific move generation
// ===============================

void bishop_moves(
    const Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count) {
    uint64_t own     = pieces_of(position, to_move);
    uint64_t enemies = pieces_of(position, (to_move == WHITE) ? BLACK : WHITE);
    add_moves(from_square,
              bishop_attacks(from_square, own | enemies) & ~own,
              enemies,
              moves,
              move_count);
}

void king_moves(
    const Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count) {
    uint64_t own     = pieces_of(position, to_move);
    uint64_t enemies = pieces_of(position, (to_move == WHITE) ? BLACK : WHITE);
    add_moves(from_square, king_attacks(from_square) & ~own, enemies, moves, move_count);
    castling_moves(position, to_move, from_square, moves, move_count);
}

void knight_moves(
    const Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count) {
    uint64_t own     = pieces_of(position, to_move);
    uint64_t enemies = pieces_of(position, (to_move == WHITE) ? BLACK : WHITE);
    add_moves(from_square, knight_attacks(from_square) & ~own, enemies, moves, move_count);
}

void pawn_moves(
    const Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count) {
    Color opponent = (to_move == WHITE) ? BLACK : WHITE;

    // White pawns move up the board (+8 per rank), black pawns move down (-8 per rank).
    int direction = (to_move == WHITE) ? 8 : -8;

    // Rank (0-indexed) pawns of this color start on, and the rank they promote on.
    uint64_t start_rank     = (to_move == WHITE) ? 1 : 6;
    uint64_t promotion_rank = (to_move == WHITE) ? 7 : 0;

    int      file           = (int) (from_square % 8);
    uint64_t to_square      = from_square + direction;

    if (is_square_empty(position, to_square)) {
        if (to_square / 8 == promotion_rank) {
            // Add promotion moves
            moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, KNIGHT, PROMOTION_FLAG);
            moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, BISHOP, PROMOTION_FLAG);
            moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, ROOK, PROMOTION_FLAG);
            moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, QUEEN, PROMOTION_FLAG);
        } else {
            moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, 0, 0);
        }

        if (from_square / 8 == start_rank) {
            // This block is only relevant if the pawn can move one square forward
            uint64_t to_square_double = from_square + 2 * direction;
            if (is_square_empty(position, to_square_double)) {
                moves[(*move_count)++]
                    = BUILD_MOVE(from_square, to_square_double, 0, DOUBLE_PAWN_PUSH_FLAG);
            }
        }
    }

    // Captures
    for (int capture_offset = -1; capture_offset <= 1; capture_offset += 2) {
        int capture_file = file + capture_offset;
        if (capture_file < 0 || capture_file > 7) { // Off the edge of the board
            continue;
        }

        uint64_t capture_square = to_square + capture_offset;
        if (is_square_empty(position, capture_square)
            || square_occupied_by(position, capture_square) != opponent) {
            continue;
        }

        if (capture_square / 8 == promotion_rank) {
            // Add promotion moves
            moves[(*move_count)++]
                = BUILD_MOVE(from_square, capture_square, KNIGHT, PROMOTION_FLAG | CAPTURE_FLAG);
            moves[(*move_count)++]
                = BUILD_MOVE(from_square, capture_square, BISHOP, PROMOTION_FLAG | CAPTURE_FLAG);
            moves[(*move_count)++]
                = BUILD_MOVE(from_square, capture_square, ROOK, PROMOTION_FLAG | CAPTURE_FLAG);
            moves[(*move_count)++]
                = BUILD_MOVE(from_square, capture_square, QUEEN, PROMOTION_FLAG | CAPTURE_FLAG);
        } else {
            moves[(*move_count)++] = BUILD_MOVE(from_square, capture_square, 0, CAPTURE_FLAG);
        }
    }

    // En passant
    if ((position->state_flags & (1 << 5))) {
        // Bits 0-3 encode the en passant file, bit 4 selects the rank (0 = 3rd rank, 1 = 6th rank).
        int      ep_file   = position->state_flags & 0xF;
        int      ep_rank   = (position->state_flags & (1 << 4)) ? 5 : 2;
        uint64_t ep_square = (uint64_t) (ep_rank * 8 + ep_file);

        // The en passant target square must be one of this pawn's two diagonal capture squares.
        if ((file - 1 >= 0 && ep_square == to_square - 1)
            || (file + 1 <= 7 && ep_square == to_square + 1)) {
            moves[(*move_count)++]
                = BUILD_MOVE(from_square, ep_square, 0, EN_PASSANT_FLAG | CAPTURE_FLAG);
        }
    }
}

void queen_moves(
    const Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count) {
    uint64_t own     = pieces_of(position, to_move);
    uint64_t enemies = pieces_of(position, (to_move == WHITE) ? BLACK : WHITE);
    add_moves(
        from_square,
        (bishop_attacks(from_square, own | enemies) | rook_attacks(from_square, own | enemies))
            & ~own,
        enemies,
        moves,
        move_count);
}

void rook_moves(
    const Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count) {
    uint64_t own     = pieces_of(position, to_move);
    uint64_t enemies = pieces_of(position, (to_move == WHITE) ? BLACK : WHITE);
    add_moves(from_square,
              rook_attacks(from_square, own | enemies) & ~own,
              enemies,
              moves,
              move_count);
}

// ===============================
// Helpers
// ===============================

bool can_castle(const Position* position, Color to_move, bool kingside) {
    Color opponent = (to_move == WHITE) ? BLACK : WHITE;

    // Castling rights are bits 6-9: white kingside, white queenside, black kingside, black queenside
    int right_bit = 6 + (to_move == WHITE ? 0 : 2) + (kingside ? 0 : 1);
    if (!(position->state_flags & (1 << right_bit))) {
        return false;
    }

    uint64_t king_square = (to_move == WHITE) ? SQUARE('e', 1) : SQUARE('e', 8);
    uint64_t rook_square = kingside ? king_square + 3 : king_square - 4;
    if (!(BITBOARD(position, to_move, KING) & (1ULL << king_square))
        || !(BITBOARD(position, to_move, ROOK) & (1ULL << rook_square))) {
        return false;
    }

    // Every square between the king and the rook must be empty
    int      step = kingside ? 1 : -1;
    uint64_t low  = kingside ? king_square : rook_square;
    uint64_t high = kingside ? rook_square : king_square;
    for (uint64_t square = low + 1; square < high; square++) {
        if (!is_square_empty(position, square)) {
            return false;
        }
    }

    // The king may not castle out of, through or into check
    for (int i = 0; i <= 2; i++) {
        if (is_square_attacked(position, opponent, king_square + i * step)) {
            return false;
        }
    }

    return true;
}

bool is_in_check(const Position* position, Color to_move) {
    uint64_t king = BITBOARD(position, to_move, KING);
    return king != 0
           && is_square_attacked(position,
                                 (to_move == WHITE) ? BLACK : WHITE,
                                 (uint64_t) __builtin_ctzll(king));
}

static bool has_no_legal_moves(const Position* position) {
    Move moves[MAX_MOVES];
    return generate_legal_moves(position, moves) == 0;
}

bool is_checkmate(const Position* position, Color to_move) {
    return to_move == SIDE_TO_MOVE(position) && is_in_check(position, to_move)
           && has_no_legal_moves(position);
}

bool is_stalemate(const Position* position, Color to_move) {
    return to_move == SIDE_TO_MOVE(position) && !is_in_check(position, to_move)
           && has_no_legal_moves(position);
}

bool is_insufficient_material(const Position* position) {
    const uint64_t light_squares = 0x55AA55AA55AA55AAULL;

    uint64_t       knights       = 0;
    uint64_t       bishops       = 0;
    for (Color color = WHITE; color < VACANT; color++) {
        if (BITBOARD(position, color, PAWN) | BITBOARD(position, color, ROOK)
            | BITBOARD(position, color, QUEEN)) {
            return false;
        }
        knights |= BITBOARD(position, color, KNIGHT);
        bishops |= BITBOARD(position, color, BISHOP);
    }

    if (knights != 0) {
        return bishops == 0 && (knights & (knights - 1)) == 0;
    }
    return (bishops & light_squares) == 0 || (bishops & ~light_squares) == 0;
}

int is_square_attacked(const Position* position, Color attacker, uint64_t square) {
    uint64_t occupied = pieces_of(position, WHITE) | pieces_of(position, BLACK);
    return __builtin_popcountll(attackers_of(position, attacker, square, occupied));
}

bool is_square_empty(const Position* position, uint64_t square) {
    return square_occupied_by(position, square) == VACANT;
}

Piece piece_at(const Position* position, uint64_t square, Color color) {
    for (Piece piece = PAWN; piece <= KING; piece++) {
        if (BITBOARD(position, color, piece) & (1ULL << square)) {
            return piece;
        }
    }

    return -1; // Invalid piece
}

Color square_occupied_by(const Position* position, uint64_t square) {
    if ((pieces_of(position, WHITE) >> square) & 1) {
        return WHITE;
    }
    return ((pieces_of(position, BLACK) >> square) & 1) ? BLACK : VACANT;
}
