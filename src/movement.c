#include "movement.h"

#include "hash.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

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

// ===============================
// Primary functions
// ===============================

// Writes the legal moves that have at least one of the flags in `required_flags`, or all legal moves
// if it is 0
static int
generate_moves(const Position* position, Move moves[MAX_MOVES], uint32_t required_flags) {
    // Indexed by Piece
    static void (*const GENERATORS[])(Position*, Color, uint64_t, Move*, int*)
        = { pawn_moves, knight_moves, bishop_moves, rook_moves, queen_moves, king_moves };

    Color    to_move = SIDE_TO_MOVE(position);
    Position scratch = *position;
    int      count   = 0;

    for (Piece piece = PAWN; piece <= KING; piece++) {
        for (uint64_t square = 0; square < 64; square++) {
            if (BITBOARD(position, to_move, piece) & (1ULL << square)) {
                GENERATORS[piece](&scratch, to_move, square, moves, &count);
            }
        }
    }

    // Keep only the moves that do not leave the mover's king in check
    int legal = 0;
    for (int i = 0; i < count; i++) {
        if (required_flags != 0 && !(moves[i] & required_flags)) {
            continue; // Skip the legality check, which is the slow part
        }

        Position next = *position;
        execute_move(&next, moves[i]);
        if (!is_in_check(&next, to_move)) {
            moves[legal++] = moves[i];
        }
    }

    return legal;
}

int generate_legal_moves(const Position* position, Move moves[MAX_MOVES]) {
    return generate_moves(position, moves, 0);
}

int generate_legal_captures(const Position* position, Move moves[MAX_MOVES]) {
    return generate_moves(position, moves, CAPTURE_FLAG | PROMOTION_FLAG);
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

// ===============================
// Piece-specific move generation
// ===============================

void bishop_moves(
    Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count) {
    Color opponent      = (to_move == WHITE) ? BLACK : WHITE;

    int   from_rank     = (int) (from_square / 8);
    int   from_file     = (int) (from_square % 8);

    int   rank_steps[4] = { 1, 1, -1, -1 };
    int   file_steps[4] = { 1, -1, -1, 1 };

    for (int dir = 0; dir < 4; dir++) {
        for (int i = 1; i < 8; i++) {
            int rank = from_rank + i * rank_steps[dir];
            int file = from_file + i * file_steps[dir];
            if (rank < 0 || rank > 7 || file < 0 || file > 7) {
                break; // Off the edge of the board
            }

            int to_square = rank * 8 + file;
            if (square_occupied_by(position, to_square) == to_move) {
                break;
            } else if (square_occupied_by(position, to_square) == opponent) {
                moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, 0, CAPTURE_FLAG);
                break;
            } else {
                moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, 0, 0);
            }
        }
    }
}

void king_moves(
    Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count) {
    Color opponent       = (to_move == WHITE) ? BLACK : WHITE;

    int   from_rank      = (int) (from_square / 8);
    int   from_file      = (int) (from_square % 8);

    int   rank_deltas[8] = { 1, 1, 1, 0, 0, -1, -1, -1 };
    int   file_deltas[8] = { -1, 0, 1, -1, 1, -1, 0, 1 };

    for (int i = 0; i < 8; i++) {
        int rank = from_rank + rank_deltas[i];
        int file = from_file + file_deltas[i];
        if (rank < 0 || rank > 7 || file < 0 || file > 7) {
            continue; // Off the edge of the board
        }

        uint64_t to_square = (uint64_t) (rank * 8 + file);
        if (square_occupied_by(position, to_square) == to_move) {
            continue;
        } else if (square_occupied_by(position, to_square) == opponent) {
            moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, 0, CAPTURE_FLAG);
        } else {
            moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, 0, 0);
        }
    }

    // Castling: the king moves two squares towards the rook. can_castle assumes the king is on its
    // home square, so only ask it about a king that is there.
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

void knight_moves(
    Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count) {
    Color opponent       = (to_move == WHITE) ? BLACK : WHITE;

    int   from_rank      = (int) (from_square / 8);
    int   from_file      = (int) (from_square % 8);

    int   rank_deltas[8] = { 2, 2, 1, 1, -2, -2, -1, -1 };
    int   file_deltas[8] = { 1, -1, 2, -2, 1, -1, 2, -2 };

    for (int i = 0; i < 8; i++) {
        int rank = from_rank + rank_deltas[i];
        int file = from_file + file_deltas[i];
        if (rank < 0 || rank > 7 || file < 0 || file > 7) {
            continue; // Off the edge of the board
        }

        uint64_t to_square = (uint64_t) (rank * 8 + file);
        if (square_occupied_by(position, to_square) == to_move) {
            continue;
        } else if (square_occupied_by(position, to_square) == opponent) {
            moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, 0, CAPTURE_FLAG);
        } else {
            moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, 0, 0);
        }
    }
}

void pawn_moves(
    Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count) {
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
    Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count) {
    Color opponent      = (to_move == WHITE) ? BLACK : WHITE;

    int   from_rank     = (int) (from_square / 8);
    int   from_file     = (int) (from_square % 8);

    int   rank_steps[8] = { 1, -1, 0, 0, 1, 1, -1, -1 };
    int   file_steps[8] = { 0, 0, 1, -1, 1, -1, -1, 1 };

    for (int dir = 0; dir < 8; dir++) {
        for (int i = 1; i < 8; i++) {
            int rank = from_rank + i * rank_steps[dir];
            int file = from_file + i * file_steps[dir];
            if (rank < 0 || rank > 7 || file < 0 || file > 7) {
                break; // Off the edge of the board
            }

            int to_square = rank * 8 + file;
            if (square_occupied_by(position, to_square) == to_move) {
                break;
            } else if (square_occupied_by(position, to_square) == opponent) {
                moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, 0, CAPTURE_FLAG);
                break;
            } else {
                moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, 0, 0);
            }
        }
    }
}

void rook_moves(
    Position* position, Color to_move, uint64_t from_square, Move* moves, int* move_count) {
    Color opponent      = (to_move == WHITE) ? BLACK : WHITE;

    int   from_rank     = (int) (from_square / 8);
    int   from_file     = (int) (from_square % 8);

    int   rank_steps[4] = { 1, -1, 0, 0 };
    int   file_steps[4] = { 0, 0, 1, -1 };

    for (int dir = 0; dir < 4; dir++) {
        for (int i = 1; i < 8; i++) {
            int rank = from_rank + i * rank_steps[dir];
            int file = from_file + i * file_steps[dir];
            if (rank < 0 || rank > 7 || file < 0 || file > 7) {
                break; // Off the edge of the board
            }

            int to_square = rank * 8 + file;
            if (square_occupied_by(position, to_square) == to_move) {
                break;
            } else if (square_occupied_by(position, to_square) == opponent) {
                moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, 0, CAPTURE_FLAG);
                break;
            } else {
                moves[(*move_count)++] = BUILD_MOVE(from_square, to_square, 0, 0);
            }
        }
    }
}

// ===============================
// Helpers
// ===============================

bool can_castle(Position* position, Color to_move, bool kingside) {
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

bool is_in_check(Position* position, Color to_move) {
    Color    opponent = (to_move == WHITE) ? BLACK : WHITE;
    uint64_t king     = BITBOARD(position, to_move, KING);

    for (uint64_t square = 0; square < 64; square++) {
        if (king & (1ULL << square)) {
            return is_square_attacked(position, opponent, square) > 0;
        }
    }

    return false; // No king on the board
}

static bool has_no_legal_moves(const Position* position) {
    Move moves[MAX_MOVES];
    return generate_legal_moves(position, moves) == 0;
}

bool is_checkmate(Position* position, Color to_move) {
    return to_move == SIDE_TO_MOVE(position) && is_in_check(position, to_move)
           && has_no_legal_moves(position);
}

bool is_stalemate(Position* position, Color to_move) {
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

int is_square_attacked(Position* position, Color attacker, uint64_t square) {
    int count = 0;

    int rank  = (int) (square / 8);
    int file  = (int) (square % 8);

    // Pawn attacks: a white pawn attacks diagonally "up" the board, so to find white pawns
    // attacking this square we look one rank "down" (and vice-versa for black).
    int pawn_rank_offset = (attacker == WHITE) ? -1 : 1;
    for (int file_offset = -1; file_offset <= 1; file_offset += 2) {
        int pawn_rank = rank + pawn_rank_offset;
        int pawn_file = file + file_offset;
        if (pawn_rank < 0 || pawn_rank > 7 || pawn_file < 0 || pawn_file > 7) {
            continue;
        }

        uint64_t pawn_square = (uint64_t) (pawn_rank * 8 + pawn_file);
        if (BITBOARD(position, attacker, PAWN) & (1ULL << pawn_square)) {
            count++;
        }
    }

    // Knight attacks
    int knight_rank_deltas[8] = { 2, 2, 1, 1, -2, -2, -1, -1 };
    int knight_file_deltas[8] = { 1, -1, 2, -2, 1, -1, 2, -2 };
    for (int i = 0; i < 8; i++) {
        int knight_rank = rank + knight_rank_deltas[i];
        int knight_file = file + knight_file_deltas[i];
        if (knight_rank < 0 || knight_rank > 7 || knight_file < 0 || knight_file > 7) {
            continue;
        }

        uint64_t knight_square = (uint64_t) (knight_rank * 8 + knight_file);
        if (BITBOARD(position, attacker, KNIGHT) & (1ULL << knight_square)) {
            count++;
        }
    }

    // King attacks
    for (int rank_offset = -1; rank_offset <= 1; rank_offset++) {
        for (int file_offset = -1; file_offset <= 1; file_offset++) {
            if (rank_offset == 0 && file_offset == 0) {
                continue;
            }

            int king_rank = rank + rank_offset;
            int king_file = file + file_offset;
            if (king_rank < 0 || king_rank > 7 || king_file < 0 || king_file > 7) {
                continue;
            }

            uint64_t king_square = (uint64_t) (king_rank * 8 + king_file);
            if (BITBOARD(position, attacker, KING) & (1ULL << king_square)) {
                count++;
            }
        }
    }

    // Diagonal sliding attacks (bishop/queen)
    int diag_rank_steps[4] = { 1, 1, -1, -1 };
    int diag_file_steps[4] = { 1, -1, -1, 1 };
    for (int dir = 0; dir < 4; dir++) {
        for (int i = 1; i < 8; i++) {
            int slide_rank = rank + i * diag_rank_steps[dir];
            int slide_file = file + i * diag_file_steps[dir];
            if (slide_rank < 0 || slide_rank > 7 || slide_file < 0 || slide_file > 7) {
                break;
            }

            uint64_t slide_square = (uint64_t) (slide_rank * 8 + slide_file);
            Color    occupant     = square_occupied_by(position, slide_square);
            if (occupant == VACANT) {
                continue;
            }

            if (occupant == attacker) {
                Piece piece = piece_at(position, slide_square, attacker);
                if (piece == BISHOP || piece == QUEEN) {
                    count++;
                }
            }

            break; // First piece along the ray blocks anything further, regardless of color.
        }
    }

    // Orthogonal sliding attacks (rook/queen)
    int ortho_rank_steps[4] = { 1, -1, 0, 0 };
    int ortho_file_steps[4] = { 0, 0, 1, -1 };
    for (int dir = 0; dir < 4; dir++) {
        for (int i = 1; i < 8; i++) {
            int slide_rank = rank + i * ortho_rank_steps[dir];
            int slide_file = file + i * ortho_file_steps[dir];
            if (slide_rank < 0 || slide_rank > 7 || slide_file < 0 || slide_file > 7) {
                break;
            }

            uint64_t slide_square = (uint64_t) (slide_rank * 8 + slide_file);
            Color    occupant     = square_occupied_by(position, slide_square);
            if (occupant == VACANT) {
                continue;
            }

            if (occupant == attacker) {
                Piece piece = piece_at(position, slide_square, attacker);
                if (piece == ROOK || piece == QUEEN) {
                    count++;
                }
            }

            break; // First piece along the ray blocks anything further, regardless of color.
        }
    }

    return count;
}

bool is_square_empty(Position* position, uint64_t square) {
    return square_occupied_by(position, square) == VACANT;
}

Piece piece_at(Position* position, uint64_t square, Color color) {
    for (Piece piece = PAWN; piece <= KING; piece++) {
        if (BITBOARD(position, color, piece) & (1ULL << square)) {
            return piece;
        }
    }

    return -1; // Invalid piece
}

Color square_occupied_by(Position* position, uint64_t square) {
    for (Color color = WHITE; color < VACANT; color++) {
        for (Piece piece = PAWN; piece <= KING; piece++) {
            if (BITBOARD(position, color, piece) & (1ULL << square)) {
                return color;
            }
        }
    }

    return VACANT;
}
