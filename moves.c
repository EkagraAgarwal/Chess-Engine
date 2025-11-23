// helper file
// contains valid moves for each piece
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "chess.h"
#include "helper.h"
#include "board.h"

// Bitboard constants
#define FILE_A 0x0101010101010101ULL
#define FILE_H 0x8080808080808080ULL
#define RANK_1 0x00000000000000FFULL
#define RANK_8 0xFF00000000000000ULL

uint64_t knight_move_table[64] = {
    0x0000000000020400ULL,
    0x0000000000050800ULL,
    0x00000000000a1100ULL,
    0x0000000000142200ULL,
    0x0000000000284400ULL,
    0x0000000000508800ULL,
    0x0000000000a01000ULL,
    0x0000000000402000ULL,
    0x0000000002040004ULL,
    0x0000000005080008ULL,
    0x000000000a110011ULL,
    0x0000000014220022ULL,
    0x0000000028440044ULL,
    0x0000000050880088ULL,
    0x00000000a0100010ULL,
    0x0000000040200020ULL,
    0x0000000204000402ULL,
    0x0000000508000805ULL,
    0x0000000a1100110aULL,
    0x0000001422002214ULL,
    0x0000002844004428ULL,
    0x0000005088008850ULL,
    0x000000a0100010a0ULL,
    0x0000004020002040ULL,
    0x0000020400040200ULL,
    0x0000050800080500ULL,
    0x00000a1100110a00ULL,
    0x0000142200221400ULL,
    0x0000284400442800ULL,
    0x0000508800885000ULL,
    0x0000a0100010a000ULL,
    0x0000402000204000ULL,
    0x0002040004020000ULL,
    0x0005080008050000ULL,
    0x000a1100110a0000ULL,
    0x0014220022140000ULL,
    0x0028440044280000ULL,
    0x0050880088500000ULL,
    0x00a0100010a00000ULL,
    0x0040200020400000ULL,
    0x0204000402000000ULL,
    0x0508000805000000ULL,
    0x0a1100110a000000ULL,
    0x1422002214000000ULL,
    0x2844004428000000ULL,
    0x5088008850000000ULL,
    0xa0100010a0000000ULL,
    0x4020002040000000ULL,
    0x0400040200000000ULL,
    0x0800080500000000ULL,
    0x1100110a00000000ULL,
    0x2200221400000000ULL,
    0x4400442800000000ULL,
    0x8800885000000000ULL,
    0x100010a000000000ULL,
    0x2000204000000000ULL,
    0x0004020000000000ULL,
    0x0008050000000000ULL,
    0x00110a0000000000ULL,
    0x0022140000000000ULL,
    0x0044280000000000ULL,
    0x0088500000000000ULL,
    0x0010a00000000000ULL,
    0x0020400000000000ULL};

// Helper functions to get occupied squares - optimized with inline
static inline uint64_t get_white_pieces(board *b)
{
    return b->Wrooks | b->Wknights | b->Wbishops | b->Wqueens | b->Wking | b->Wpawns;
}

static inline uint64_t get_black_pieces(board *b)
{
    return b->Brooks | b->Bknights | b->Bbishops | b->Bqueens | b->Bking | b->Bpawns;
}

static inline uint64_t get_all_pieces(board *b)
{
    return get_white_pieces(b) | get_black_pieces(b);
}

// Non-static versions for external linkage
uint64_t get_white_pieces_ext(board *b) { return get_white_pieces(b); }
uint64_t get_black_pieces_ext(board *b) { return get_black_pieces(b); }

// Count trailing zeros (position of least significant bit)
static inline int ctz(uint64_t x)
{
    if (x == 0)
        return 64; // Handle zero case
    return __builtin_ctzll(x);
}

// Pop least significant bit
static inline uint64_t pop_lsb(uint64_t *x)
{
    *x &= *x - 1;
    return *x;
}

// Knight move generation
uint64_t knight_attacks(int square)
{
    return knight_move_table[square];
}

// King move generation
uint64_t king_attacks(int square)
{
    uint64_t bb = 1ULL << square;
    uint64_t attacks = 0;

    attacks |= (bb << 8);           // Up
    attacks |= (bb >> 8);           // Down
    attacks |= (bb << 1) & ~FILE_A; // Right
    attacks |= (bb >> 1) & ~FILE_H; // Left
    attacks |= (bb << 9) & ~FILE_A; // Up-right
    attacks |= (bb << 7) & ~FILE_H; // Up-left
    attacks |= (bb >> 7) & ~FILE_A; // Down-right
    attacks |= (bb >> 9) & ~FILE_H; // Down-left

    return attacks;
}

// Pawn move generation (white)
uint64_t white_pawn_moves(int square, uint64_t occupied)
{
    uint64_t bb = 1ULL << square;
    uint64_t moves = 0;

    // Single push
    uint64_t single_push = (bb << 8) & ~occupied;
    moves |= single_push;

    // Double push (from rank 2)
    if (square >= 8 && square <= 15)
    { // Rank 2
        moves |= (single_push << 8) & ~occupied;
    }

    return moves;
}

uint64_t white_pawn_attacks(int square)
{
    uint64_t bb = 1ULL << square;
    uint64_t attacks = 0;

    attacks |= (bb << 7) & ~FILE_H; // Attack left
    attacks |= (bb << 9) & ~FILE_A; // Attack right

    return attacks;
}

// Pawn move generation (black)
uint64_t black_pawn_moves(int square, uint64_t occupied)
{
    uint64_t bb = 1ULL << square;
    uint64_t moves = 0;

    // Single push
    uint64_t single_push = (bb >> 8) & ~occupied;
    moves |= single_push;

    // Double push (from rank 7)
    if (square >= 48 && square <= 55)
    { // Rank 7
        moves |= (single_push >> 8) & ~occupied;
    }

    return moves;
}

uint64_t black_pawn_attacks(int square)
{
    uint64_t bb = 1ULL << square;
    uint64_t attacks = 0;

    attacks |= (bb >> 7) & ~FILE_A; // Attack right
    attacks |= (bb >> 9) & ~FILE_H; // Attack left

    return attacks;
}

// Sliding piece move generation (rooks, bishops, queens) - FIXED
uint64_t ray_attacks(int square, uint64_t occupied, int direction)
{
    uint64_t attacks = 0;
    int sq = square;

    while (1)
    {
        sq += direction;

        if (sq < 0 || sq > 63)
            break;

        // Check for wrapping around files
        if (abs((sq & 7) - ((sq - direction) & 7)) > 1)
            break;

        uint64_t sq_bb = 1ULL << sq;
        attacks |= sq_bb;

        if (occupied & sq_bb)
            break; // Blocked
    }

    return attacks;
}

uint64_t rook_attacks(int square, uint64_t occupied)
{
    uint64_t attacks = 0;
    attacks |= ray_attacks(square, occupied, 8);  // North
    attacks |= ray_attacks(square, occupied, -8); // South
    attacks |= ray_attacks(square, occupied, 1);  // East
    attacks |= ray_attacks(square, occupied, -1); // West
    return attacks;
}

uint64_t bishop_attacks(int square, uint64_t occupied)
{
    uint64_t attacks = 0;
    attacks |= ray_attacks(square, occupied, 9);  // NE
    attacks |= ray_attacks(square, occupied, 7);  // NW
    attacks |= ray_attacks(square, occupied, -7); // SE
    attacks |= ray_attacks(square, occupied, -9); // SW
    return attacks;
}

uint64_t queen_attacks(int square, uint64_t occupied)
{
    return rook_attacks(square, occupied) | bishop_attacks(square, occupied);
}

// Generate all pseudo-legal moves for a piece type
void generate_piece_moves(board *b, uint64_t piece_bb, uint64_t friendly, uint64_t enemy,
                          void (*attack_func)(int, uint64_t, Move *, int *), Move *moves, int *move_count)
{
    uint64_t occupied = friendly | enemy;
    uint64_t pieces = piece_bb;

    while (pieces)
    {
        int from = ctz(pieces);
        attack_func(from, occupied, moves, move_count);
        pop_lsb(&pieces);
    }
}

// Check if a square is attacked by the opponent - OPTIMIZED
int is_square_attacked(board *b, int square, int by_color)
{
    if (square < 0 || square > 63)
        return 0; // Safety check

    if (by_color == 0)
    { // Check if white attacks this square
        // Pawn attacks (most common, check first)
        if (black_pawn_attacks(square) & b->Wpawns)
            return 1;

        // Knight attacks
        if (knight_attacks(square) & b->Wknights)
            return 1;

        // King attacks (quick check)
        if (king_attacks(square) & b->Wking)
            return 1;

        // Sliding pieces (more expensive, do last)
        uint64_t occupied = get_all_pieces(b);

        // Bishop/Queen diagonal attacks
        if (bishop_attacks(square, occupied) & (b->Wbishops | b->Wqueens))
            return 1;

        // Rook/Queen straight attacks
        if (rook_attacks(square, occupied) & (b->Wrooks | b->Wqueens))
            return 1;
    }
    else
    { // Check if black attacks this square
        // Pawn attacks
        if (white_pawn_attacks(square) & b->Bpawns)
            return 1;

        // Knight attacks
        if (knight_attacks(square) & b->Bknights)
            return 1;

        // King attacks
        if (king_attacks(square) & b->Bking)
            return 1;

        // Sliding pieces
        uint64_t occupied = get_all_pieces(b);

        // Bishop/Queen diagonal attacks
        if (bishop_attacks(square, occupied) & (b->Bbishops | b->Bqueens))
            return 1;

        // Rook/Queen straight attacks
        if (rook_attacks(square, occupied) & (b->Brooks | b->Bqueens))
            return 1;
    }

    return 0;
}

void generate_castle_moves(board *b, Move *moves, int *move_count)
{
    uint64_t occupied = get_all_pieces(b);
    if (b->turn == 0)
    { // white
        // kingside
        if ((b->castle_rights & 0x1) && !(occupied & (1ULL << 5)) && !(occupied & (1ULL << 6)))
        {
            if (!is_square_attacked(b, 4, 1) && !is_square_attacked(b, 5, 1) && !is_square_attacked(b, 6, 1))
            {
                moves[*move_count] = (Move){4, 6, -1, -1, WK, 0, 1};
                (*move_count)++;
            }
        }
        // queenside
        if ((b->castle_rights & 0x2) && !(occupied & (1ULL << 1)) && !(occupied & (1ULL << 2)) && !(occupied & (1ULL << 3)))
        {
            if (!is_square_attacked(b, 4, 1) && !is_square_attacked(b, 3, 1) && !is_square_attacked(b, 2, 1))
            {
                moves[*move_count] = (Move){4, 2, -1, -1, WK, 0, 1};
                (*move_count)++;
            }
        }
    }
    else
    { // black
        // kingside
        if ((b->castle_rights & 0x4) && !(occupied & (1ULL << 61)) && !(occupied & (1ULL << 62)))
        {
            if (!is_square_attacked(b, 60, 0) && !is_square_attacked(b, 61, 0) && !is_square_attacked(b, 62, 0))
            {
                moves[*move_count] = (Move){60, 62, -1, -1, BK, 0, 1};
                (*move_count)++;
            }
        }
        // queenside
        if ((b->castle_rights & 0x8) && !(occupied & (1ULL << 57)) && !(occupied & (1ULL << 58)) && !(occupied & (1ULL << 59)))
        {
            if (!is_square_attacked(b, 60, 0) && !is_square_attacked(b, 59, 0) && !is_square_attacked(b, 58, 0))
            {
                moves[*move_count] = (Move){60, 58, -1, -1, BK, 0, 1};
                (*move_count)++;
            }
        }
    }
}

void generate_en_passant_moves(board *b, Move *moves, int *move_count)
{
    if (b->en_passant_square == -1)
        return;

    uint64_t pawns = (b->turn == 0) ? b->Wpawns : b->Bpawns;
    // Fix: Use correct pawn attacks based on turn
    uint64_t potential_attackers = (b->turn == 0) ? black_pawn_attacks(b->en_passant_square) : white_pawn_attacks(b->en_passant_square);
    potential_attackers &= pawns;

    while (potential_attackers)
    {
        int from = ctz(potential_attackers);
        moves[*move_count] = (Move){from, b->en_passant_square, -1, (b->turn == 0) ? BP : WP, (b->turn == 0) ? WP : BP, 1, 0};
        (*move_count)++;
        pop_lsb(&potential_attackers);
    }
}

// Main move generation function
int generate_moves(board *b, Move *moves)
{
    int move_count = 0;
    uint64_t occupied = get_all_pieces(b);

    if (b->turn == 0)
    { // White to move
        uint64_t friendly = get_white_pieces(b);
        uint64_t enemy = get_black_pieces(b);

        // Pawns
        uint64_t pawns = b->Wpawns;
        while (pawns)
        {
            int from = ctz(pawns);
            uint64_t push_moves = white_pawn_moves(from, occupied);
            uint64_t captures = white_pawn_attacks(from) & enemy;

            uint64_t all_moves = push_moves | captures;
            while (all_moves)
            {
                int to = ctz(all_moves);
                int captured_piece = -1;
                if (captures & (1ULL << to))
                {
                    if ((1ULL << to) & b->Bpawns)
                        captured_piece = BP;
                    else if ((1ULL << to) & b->Bknights)
                        captured_piece = BN;
                    else if ((1ULL << to) & b->Bbishops)
                        captured_piece = BB;
                    else if ((1ULL << to) & b->Brooks)
                        captured_piece = BR;
                    else if ((1ULL << to) & b->Bqueens)
                        captured_piece = BQ;
                }

                if (to >= 56)
                { // Promotion
                    moves[move_count++] = (Move){from, to, WQ, captured_piece, WP, 0, 0};
                    moves[move_count++] = (Move){from, to, WR, captured_piece, WP, 0, 0};
                    moves[move_count++] = (Move){from, to, WB, captured_piece, WP, 0, 0};
                    moves[move_count++] = (Move){from, to, WN, captured_piece, WP, 0, 0};
                }
                else
                {
                    moves[move_count++] = (Move){from, to, -1, captured_piece, WP, 0, 0};
                }
                pop_lsb(&all_moves);
            }
            pop_lsb(&pawns);
        }

        uint64_t knights = b->Wknights;
        while (knights)
        {
            int from = ctz(knights);
            uint64_t attacks = knight_attacks(from) & ~friendly;
            while (attacks)
            {
                int to = ctz(attacks);
                int captured_piece = -1;
                if (enemy & (1ULL << to))
                {
                    if ((1ULL << to) & b->Bpawns)
                        captured_piece = BP;
                    else if ((1ULL << to) & b->Bknights)
                        captured_piece = BN;
                    else if ((1ULL << to) & b->Bbishops)
                        captured_piece = BB;
                    else if ((1ULL << to) & b->Brooks)
                        captured_piece = BR;
                    else if ((1ULL << to) & b->Bqueens)
                        captured_piece = BQ;
                }
                moves[move_count++] = (Move){from, to, -1, captured_piece, WN, 0, 0};
                pop_lsb(&attacks);
            }
            pop_lsb(&knights);
        }

        uint64_t bishops = b->Wbishops;
        while (bishops)
        {
            int from = ctz(bishops);
            uint64_t attacks = bishop_attacks(from, occupied) & ~friendly;
            while (attacks)
            {
                int to = ctz(attacks);
                int captured_piece = -1;
                if (enemy & (1ULL << to))
                {
                    if ((1ULL << to) & b->Bpawns)
                        captured_piece = BP;
                    else if ((1ULL << to) & b->Bknights)
                        captured_piece = BN;
                    else if ((1ULL << to) & b->Bbishops)
                        captured_piece = BB;
                    else if ((1ULL << to) & b->Brooks)
                        captured_piece = BR;
                    else if ((1ULL << to) & b->Bqueens)
                        captured_piece = BQ;
                }
                moves[move_count++] = (Move){from, to, -1, captured_piece, WB, 0, 0};
                pop_lsb(&attacks);
            }
            pop_lsb(&bishops);
        }

        uint64_t rooks = b->Wrooks;
        while (rooks)
        {
            int from = ctz(rooks);
            uint64_t attacks = rook_attacks(from, occupied) & ~friendly;
            while (attacks)
            {
                int to = ctz(attacks);
                int captured_piece = -1;
                if (enemy & (1ULL << to))
                {
                    if ((1ULL << to) & b->Bpawns)
                        captured_piece = BP;
                    else if ((1ULL << to) & b->Bknights)
                        captured_piece = BN;
                    else if ((1ULL << to) & b->Bbishops)
                        captured_piece = BB;
                    else if ((1ULL << to) & b->Brooks)
                        captured_piece = BR;
                    else if ((1ULL << to) & b->Bqueens)
                        captured_piece = BQ;
                }
                moves[move_count++] = (Move){from, to, -1, captured_piece, WR, 0, 0};
                pop_lsb(&attacks);
            }
            pop_lsb(&rooks);
        }

        uint64_t queens = b->Wqueens;
        while (queens)
        {
            int from = ctz(queens);
            uint64_t attacks = queen_attacks(from, occupied) & ~friendly;
            while (attacks)
            {
                int to = ctz(attacks);
                int captured_piece = -1;
                if (enemy & (1ULL << to))
                {
                    if ((1ULL << to) & b->Bpawns)
                        captured_piece = BP;
                    else if ((1ULL << to) & b->Bknights)
                        captured_piece = BN;
                    else if ((1ULL << to) & b->Bbishops)
                        captured_piece = BB;
                    else if ((1ULL << to) & b->Brooks)
                        captured_piece = BR;
                    else if ((1ULL << to) & b->Bqueens)
                        captured_piece = BQ;
                }
                moves[move_count++] = (Move){from, to, -1, captured_piece, WQ, 0, 0};
                pop_lsb(&attacks);
            }
            pop_lsb(&queens);
        }

        // King
        int king_sq = ctz(b->Wking);
        uint64_t attacks = king_attacks(king_sq) & ~friendly;
        while (attacks)
        {
            int to = ctz(attacks);
            int captured_piece = -1;
            if (enemy & (1ULL << to))
            {
                if ((1ULL << to) & b->Bpawns)
                    captured_piece = BP;
                else if ((1ULL << to) & b->Bknights)
                    captured_piece = BN;
                else if ((1ULL << to) & b->Bbishops)
                    captured_piece = BB;
                else if ((1ULL << to) & b->Brooks)
                    captured_piece = BR;
                else if ((1ULL << to) & b->Bqueens)
                    captured_piece = BQ;
            }
            moves[move_count++] = (Move){king_sq, to, -1, captured_piece, WK, 0, 0};
            pop_lsb(&attacks);
        }

        generate_castle_moves(b, moves, &move_count);
        generate_en_passant_moves(b, moves, &move_count);
    }
    else
    { // Black to move
        uint64_t friendly = get_black_pieces(b);
        uint64_t enemy = get_white_pieces(b);

        // Pawns
        uint64_t pawns = b->Bpawns;
        while (pawns)
        {
            int from = ctz(pawns);
            uint64_t push_moves = black_pawn_moves(from, occupied);
            uint64_t captures = black_pawn_attacks(from) & enemy;

            uint64_t all_moves = push_moves | captures;
            while (all_moves)
            {
                int to = ctz(all_moves);
                int captured_piece = -1;
                if (captures & (1ULL << to))
                {
                    if ((1ULL << to) & b->Wpawns)
                        captured_piece = WP;
                    else if ((1ULL << to) & b->Wknights)
                        captured_piece = WN;
                    else if ((1ULL << to) & b->Wbishops)
                        captured_piece = WB;
                    else if ((1ULL << to) & b->Wrooks)
                        captured_piece = WR;
                    else if ((1ULL << to) & b->Wqueens)
                        captured_piece = WQ;
                }

                if (to <= 7)
                { // Promotion
                    moves[move_count++] = (Move){from, to, BQ, captured_piece, BP, 0, 0};
                    moves[move_count++] = (Move){from, to, BR, captured_piece, BP, 0, 0};
                    moves[move_count++] = (Move){from, to, BB, captured_piece, BP, 0, 0};
                    moves[move_count++] = (Move){from, to, BN, captured_piece, BP, 0, 0};
                }
                else
                {
                    moves[move_count++] = (Move){from, to, -1, captured_piece, BP, 0, 0};
                }
                pop_lsb(&all_moves);
            }
            pop_lsb(&pawns);
        }

        uint64_t knights = b->Bknights;
        while (knights)
        {
            int from = ctz(knights);
            uint64_t attacks = knight_attacks(from) & ~friendly;
            while (attacks)
            {
                int to = ctz(attacks);
                int captured_piece = -1;
                if (enemy & (1ULL << to))
                {
                    if ((1ULL << to) & b->Wpawns)
                        captured_piece = WP;
                    else if ((1ULL << to) & b->Wknights)
                        captured_piece = WN;
                    else if ((1ULL << to) & b->Wbishops)
                        captured_piece = WB;
                    else if ((1ULL << to) & b->Wrooks)
                        captured_piece = WR;
                    else if ((1ULL << to) & b->Wqueens)
                        captured_piece = WQ;
                }
                moves[move_count++] = (Move){from, to, -1, captured_piece, BN, 0, 0};
                pop_lsb(&attacks);
            }
            pop_lsb(&knights);
        }

        uint64_t bishops = b->Bbishops;
        while (bishops)
        {
            int from = ctz(bishops);
            uint64_t attacks = bishop_attacks(from, occupied) & ~friendly;
            while (attacks)
            {
                int to = ctz(attacks);
                int captured_piece = -1;
                if (enemy & (1ULL << to))
                {
                    if ((1ULL << to) & b->Wpawns)
                        captured_piece = WP;
                    else if ((1ULL << to) & b->Wknights)
                        captured_piece = WN;
                    else if ((1ULL << to) & b->Wbishops)
                        captured_piece = WB;
                    else if ((1ULL << to) & b->Wrooks)
                        captured_piece = WR;
                    else if ((1ULL << to) & b->Wqueens)
                        captured_piece = WQ;
                }
                moves[move_count++] = (Move){from, to, -1, captured_piece, BB, 0, 0};
                pop_lsb(&attacks);
            }
            pop_lsb(&bishops);
        }

        uint64_t rooks = b->Brooks;
        while (rooks)
        {
            int from = ctz(rooks);
            uint64_t attacks = rook_attacks(from, occupied) & ~friendly;
            while (attacks)
            {
                int to = ctz(attacks);
                int captured_piece = -1;
                if (enemy & (1ULL << to))
                {
                    if ((1ULL << to) & b->Wpawns)
                        captured_piece = WP;
                    else if ((1ULL << to) & b->Wknights)
                        captured_piece = WN;
                    else if ((1ULL << to) & b->Wbishops)
                        captured_piece = WB;
                    else if ((1ULL << to) & b->Wrooks)
                        captured_piece = WR;
                    else if ((1ULL << to) & b->Wqueens)
                        captured_piece = WQ;
                }
                moves[move_count++] = (Move){from, to, -1, captured_piece, BR, 0, 0};
                pop_lsb(&attacks);
            }
            pop_lsb(&rooks);
        }

        uint64_t queens = b->Bqueens;
        while (queens)
        {
            int from = ctz(queens);
            uint64_t attacks = queen_attacks(from, occupied) & ~friendly;
            while (attacks)
            {
                int to = ctz(attacks);
                int captured_piece = -1;
                if (enemy & (1ULL << to))
                {
                    if ((1ULL << to) & b->Wpawns)
                        captured_piece = WP;
                    else if ((1ULL << to) & b->Wknights)
                        captured_piece = WN;
                    else if ((1ULL << to) & b->Wbishops)
                        captured_piece = WB;
                    else if ((1ULL << to) & b->Wrooks)
                        captured_piece = WR;
                    else if ((1ULL << to) & b->Wqueens)
                        captured_piece = WQ;
                }
                moves[move_count++] = (Move){from, to, -1, captured_piece, BQ, 0, 0};
                pop_lsb(&attacks);
            }
            pop_lsb(&queens);
        }

        // King
        int king_sq = ctz(b->Bking);
        uint64_t attacks = king_attacks(king_sq) & ~friendly;
        while (attacks)
        {
            int to = ctz(attacks);
            int captured_piece = -1;
            if (enemy & (1ULL << to))
            {
                if ((1ULL << to) & b->Wpawns)
                    captured_piece = WP;
                else if ((1ULL << to) & b->Wknights)
                    captured_piece = WN;
                else if ((1ULL << to) & b->Wbishops)
                    captured_piece = WB;
                else if ((1ULL << to) & b->Wrooks)
                    captured_piece = WR;
                else if ((1ULL << to) & b->Wqueens)
                    captured_piece = WQ;
            }
            moves[move_count++] = (Move){king_sq, to, -1, captured_piece, BK, 0, 0};
            pop_lsb(&attacks);
        }

        generate_castle_moves(b, moves, &move_count);
        generate_en_passant_moves(b, moves, &move_count);
    }

    return move_count;
}

// Make a move on the board (doesn't check legality)
void make_move(board *b, Move *move)
{
    // Save board state in move for unmake
    move->castle_rights = b->castle_rights;
    move->en_passant_square = b->en_passant_square;
    move->prev_hash = b->hash; // Save hash
    move->captured_piece = -1;
    move->moving_piece = -1;

    // Update hash: side to move
    b->hash ^= zobrist_side;

    // Update hash: castling rights (remove old)
    b->hash ^= zobrist_castle[b->castle_rights];

    // Update hash: en passant (remove old)
    if (b->en_passant_square != -1)
    {
        b->hash ^= zobrist_enpassant[b->en_passant_square];
    }

    uint64_t from_bb = 1ULL << move->from;
    uint64_t to_bb = 1ULL << move->to;

    if (b->turn == 0)
    { // White
        if (from_bb & b->Wpawns)
            move->moving_piece = WP;
        else if (from_bb & b->Wknights)
            move->moving_piece = WN;
        else if (from_bb & b->Wbishops)
            move->moving_piece = WB;
        else if (from_bb & b->Wrooks)
            move->moving_piece = WR;
        else if (from_bb & b->Wqueens)
            move->moving_piece = WQ;
        else if (from_bb & b->Wking)
            move->moving_piece = WK;
    }
    else
    { // Black
        if (from_bb & b->Bpawns)
            move->moving_piece = BP;
        else if (from_bb & b->Bknights)
            move->moving_piece = BN;
        else if (from_bb & b->Bbishops)
            move->moving_piece = BB;
        else if (from_bb & b->Brooks)
            move->moving_piece = BR;
        else if (from_bb & b->Bqueens)
            move->moving_piece = BQ;
        else if (from_bb & b->Bking)
            move->moving_piece = BK;
    }

    // Update hash: remove moving piece from source
    b->hash ^= zobrist_table[move->moving_piece][move->from];

    if (b->turn == 0)
    { // White
        if (to_bb & get_black_pieces(b))
        {
            if (to_bb & b->Bpawns)
                move->captured_piece = BP;
            else if (to_bb & b->Bknights)
                move->captured_piece = BN;
            else if (to_bb & b->Bbishops)
                move->captured_piece = BB;
            else if (to_bb & b->Brooks)
                move->captured_piece = BR;
            else if (to_bb & b->Bqueens)
                move->captured_piece = BQ;
        }

        uint64_t not_to = ~to_bb;
        b->Bpawns &= not_to;
        b->Bknights &= not_to;
        b->Bbishops &= not_to;
        b->Brooks &= not_to;
        b->Bqueens &= not_to;

        uint64_t not_from = ~from_bb;

        if (move->moving_piece == WP)
        {
            if (move->is_en_passant)
            {
                b->Bpawns &= ~(1ULL << (move->to - 8));
                move->captured_piece = BP;
            }
            b->Wpawns &= not_from;
            if (move->promotion != -1)
            {
                switch (move->promotion)
                {
                case WQ:
                    b->Wqueens |= to_bb;
                    break;
                case WR:
                    b->Wrooks |= to_bb;
                    break;
                case WB:
                    b->Wbishops |= to_bb;
                    break;
                case WN:
                    b->Wknights |= to_bb;
                    break;
                }
            }
            else
            {
                b->Wpawns |= to_bb;
            }
            if ((move->to - move->from) == 16)
            {
                b->en_passant_square = move->from + 8;
            }
            else
            {
                b->en_passant_square = -1;
            }
        }
        else if (move->moving_piece == WN)
        {
            b->Wknights = (b->Wknights & not_from) | to_bb;
            b->en_passant_square = -1;
        }
        else if (move->moving_piece == WB)
        {
            b->Wbishops = (b->Wbishops & not_from) | to_bb;
            b->en_passant_square = -1;
        }
        else if (move->moving_piece == WR)
        {
            b->Wrooks = (b->Wrooks & not_from) | to_bb;
            b->en_passant_square = -1;
        }
        else if (move->moving_piece == WQ)
        {
            b->Wqueens = (b->Wqueens & not_from) | to_bb;
            b->en_passant_square = -1;
        }
        else if (move->moving_piece == WK)
        {
            if (move->is_castling)
            {
                if (move->to == 6)
                { // kingside
                    b->Wrooks = (b->Wrooks & ~(1ULL << 7)) | (1ULL << 5);
                    // Hash update for rook
                    b->hash ^= zobrist_table[WR][7];
                    b->hash ^= zobrist_table[WR][5];
                }
                else
                { // queenside
                    b->Wrooks = (b->Wrooks & ~(1ULL << 0)) | (1ULL << 3);
                    // Hash update for rook
                    b->hash ^= zobrist_table[WR][0];
                    b->hash ^= zobrist_table[WR][3];
                }
            }
            b->Wking = to_bb;
            b->castle_rights &= ~0x3;
            b->en_passant_square = -1;
        }

        if (move->captured_piece != -1)
        {
            if (to_bb & (1ULL << 63))
                b->castle_rights &= ~0x4;
            if (to_bb & (1ULL << 56))
                b->castle_rights &= ~0x8;
        }
    }
    else
    { // Black
        if (to_bb & get_white_pieces(b))
        {
            if (to_bb & b->Wpawns)
                move->captured_piece = WP;
            else if (to_bb & b->Wknights)
                move->captured_piece = WN;
            else if (to_bb & b->Wbishops)
                move->captured_piece = WB;
            else if (to_bb & b->Wrooks)
                move->captured_piece = WR;
            else if (to_bb & b->Wqueens)
                move->captured_piece = WQ;
        }

        uint64_t not_to = ~to_bb;
        b->Wpawns &= not_to;
        b->Wknights &= not_to;
        b->Wbishops &= not_to;
        b->Wrooks &= not_to;
        b->Wqueens &= not_to;

        uint64_t not_from = ~from_bb;

        if (move->moving_piece == BP)
        {
            if (move->is_en_passant)
            {
                b->Wpawns &= ~(1ULL << (move->to + 8));
                move->captured_piece = WP;
            }
            b->Bpawns &= not_from;
            if (move->promotion != -1)
            {
                switch (move->promotion)
                {
                case BQ:
                    b->Bqueens |= to_bb;
                    break;
                case BR:
                    b->Brooks |= to_bb;
                    break;
                case BB:
                    b->Bbishops |= to_bb;
                    break;
                case BN:
                    b->Bknights |= to_bb;
                    break;
                }
            }
            else
            {
                b->Bpawns |= to_bb;
            }
            if ((move->to - move->from) == -16)
            {
                b->en_passant_square = move->from - 8;
            }
            else
            {
                b->en_passant_square = -1;
            }
        }
        else if (move->moving_piece == BN)
        {
            b->Bknights = (b->Bknights & not_from) | to_bb;
            b->en_passant_square = -1;
        }
        else if (move->moving_piece == BB)
        {
            b->Bbishops = (b->Bbishops & not_from) | to_bb;
            b->en_passant_square = -1;
        }
        else if (move->moving_piece == BR)
        {
            b->Brooks = (b->Brooks & not_from) | to_bb;
            b->en_passant_square = -1;
        }
        else if (move->moving_piece == BQ)
        {
            b->Bqueens = (b->Bqueens & not_from) | to_bb;
            b->en_passant_square = -1;
        }
        else if (move->moving_piece == BK)
        {
            if (move->is_castling)
            {
                if (move->to == 62)
                { // kingside
                    b->Brooks = (b->Brooks & ~(1ULL << 63)) | (1ULL << 61);
                    // Hash update for rook
                    b->hash ^= zobrist_table[BR][63];
                    b->hash ^= zobrist_table[BR][61];
                }
                else
                { // queenside
                    b->Brooks = (b->Brooks & ~(1ULL << 56)) | (1ULL << 59);
                    // Hash update for rook
                    b->hash ^= zobrist_table[BR][56];
                    b->hash ^= zobrist_table[BR][59];
                }
            }
            b->Bking = to_bb;
            b->castle_rights &= ~0xC;
            b->en_passant_square = -1;
        }

        if (move->captured_piece != -1)
        {
            if (to_bb & (1ULL << 7))
                b->castle_rights &= ~0x1;
            if (to_bb & (1ULL << 0))
                b->castle_rights &= ~0x2;
        }
    }

    // Update hash: remove captured piece
    if (move->captured_piece != -1)
    {
        int cap_sq = move->to;
        if (move->is_en_passant)
        {
            cap_sq = (b->turn == 0) ? (move->to - 8) : (move->to + 8);
        }
        b->hash ^= zobrist_table[move->captured_piece][cap_sq];
    }

    // Update hash: add moving piece to dest (or promoted piece)
    if (move->promotion != -1)
    {
        b->hash ^= zobrist_table[move->promotion][move->to];
    }
    else
    {
        b->hash ^= zobrist_table[move->moving_piece][move->to];
    }

    // Update hash: castling rights (add new)
    b->hash ^= zobrist_castle[b->castle_rights];

    // Update hash: en passant (add new)
    if (b->en_passant_square != -1)
    {
        b->hash ^= zobrist_enpassant[b->en_passant_square];
    }

    b->turn = !b->turn;
}

// Unmake a move (used for move legality checking)
void unmake_move(board *b, const Move *move)
{
    b->turn = !b->turn;

    uint64_t from_bb = 1ULL << move->from;
    uint64_t to_bb = 1ULL << move->to;

    if (b->turn == 0)
    { // Undoing a white move
        if (move->promotion != -1)
        {
            b->Wpawns |= from_bb;
            switch (move->promotion)
            {
            case WQ:
                b->Wqueens &= ~to_bb;
                break;
            case WR:
                b->Wrooks &= ~to_bb;
                break;
            case WB:
                b->Wbishops &= ~to_bb;
                break;
            case WN:
                b->Wknights &= ~to_bb;
                break;
            }
        }
        else
        {
            if (move->moving_piece != -1)
            {
                uint64_t *bb_ptr = NULL;
                switch (move->moving_piece)
                {
                case WP:
                    bb_ptr = &b->Wpawns;
                    break;
                case WN:
                    bb_ptr = &b->Wknights;
                    break;
                case WB:
                    bb_ptr = &b->Wbishops;
                    break;
                case WR:
                    bb_ptr = &b->Wrooks;
                    break;
                case WQ:
                    bb_ptr = &b->Wqueens;
                    break;
                case WK:
                    bb_ptr = &b->Wking;
                    break;
                }
                *bb_ptr = (*bb_ptr & ~to_bb) | from_bb;
            }
        }

        if (move->is_castling)
        {
            if (move->to == 6)
            { // kingside
                b->Wrooks = (b->Wrooks & ~(1ULL << 5)) | (1ULL << 7);
            }
            else
            { // queenside
                b->Wrooks = (b->Wrooks & ~(1ULL << 3)) | (1ULL << 0);
            }
        }

        if (move->captured_piece != -1)
        {
            uint64_t *bb_ptr = NULL;
            switch (move->captured_piece)
            {
            case BP:
                bb_ptr = &b->Bpawns;
                break;
            case BN:
                bb_ptr = &b->Bknights;
                break;
            case BB:
                bb_ptr = &b->Bbishops;
                break;
            case BR:
                bb_ptr = &b->Brooks;
                break;
            case BQ:
                bb_ptr = &b->Bqueens;
                break;
            }
            if (move->is_en_passant)
            {
                *bb_ptr |= (1ULL << (move->to - 8));
            }
            else
            {
                *bb_ptr |= to_bb;
            }
        }
    }
    else
    { // Undoing a black move
        if (move->promotion != -1)
        {
            b->Bpawns |= from_bb;
            switch (move->promotion)
            {
            case BQ:
                b->Bqueens &= ~to_bb;
                break;
            case BR:
                b->Brooks &= ~to_bb;
                break;
            case BB:
                b->Bbishops &= ~to_bb;
                break;
            case BN:
                b->Bknights &= ~to_bb;
                break;
            }
        }
        else
        {
            if (move->moving_piece != -1)
            {
                uint64_t *bb_ptr = NULL;
                switch (move->moving_piece)
                {
                case BP:
                    bb_ptr = &b->Bpawns;
                    break;
                case BN:
                    bb_ptr = &b->Bknights;
                    break;
                case BB:
                    bb_ptr = &b->Bbishops;
                    break;
                case BR:
                    bb_ptr = &b->Brooks;
                    break;
                case BQ:
                    bb_ptr = &b->Bqueens;
                    break;
                case BK:
                    bb_ptr = &b->Bking;
                    break;
                }
                *bb_ptr = (*bb_ptr & ~to_bb) | from_bb;
            }
        }

        if (move->is_castling)
        {
            if (move->to == 62)
            { // kingside
                b->Brooks = (b->Brooks & ~(1ULL << 61)) | (1ULL << 63);
            }
            else
            { // queenside
                b->Brooks = (b->Brooks & ~(1ULL << 59)) | (1ULL << 56);
            }
        }

        if (move->captured_piece != -1)
        {
            uint64_t *bb_ptr = NULL;
            switch (move->captured_piece)
            {
            case WP:
                bb_ptr = &b->Wpawns;
                break;
            case WN:
                bb_ptr = &b->Wknights;
                break;
            case WB:
                bb_ptr = &b->Wbishops;
                break;
            case WR:
                bb_ptr = &b->Wrooks;
                break;
            case WQ:
                bb_ptr = &b->Wqueens;
                break;
            }
            if (move->is_en_passant)
            {
                *bb_ptr |= (1ULL << (move->to + 8));
            }
            else
            {
                *bb_ptr |= to_bb;
            }
        }
    }

    // Restore board state from move
    b->castle_rights = move->castle_rights;
    b->en_passant_square = move->en_passant_square;
    b->hash = move->prev_hash;
}

// Check if the current player's king is in check
int is_in_check(board *b)
{
    int king_sq;
    int opponent_color;

    if (b->turn == 0)
    { // White's turn, check if white king is in check
        king_sq = ctz(b->Wking);
        opponent_color = 1; // Black attacks
    }
    else
    { // Black's turn, check if black king is in check
        king_sq = ctz(b->Bking);
        opponent_color = 0; // White attacks
    }

    return is_square_attacked(b, king_sq, opponent_color);
}

// Check if a move is legal (doesn't leave king in check)
int is_legal_move(board *b, Move *move)
{
    board temp = *b;

    // Check if this move would capture the opponent's king (illegal)
    uint64_t to_bb = 1ULL << move->to;
    if (b->turn == 0)
    {
        // White's turn - check if capturing black king
        if (to_bb & temp.Bking)
        {
            return 0; // Cannot capture king
        }
    }
    else
    {
        // Black's turn - check if capturing white king
        if (to_bb & temp.Wking)
        {
            return 0; // Cannot capture king
        }
    }

    make_move(&temp, move);

    // After making the move, check if our king is in check
    // IMPORTANT: make_move flips the turn, so temp.turn is now the OPPONENT's turn
    // We need to check OUR king (the side that just moved)
    int king_sq;
    int opponent_color;

    if (temp.turn == 0)
    { // Turn is now white, so BLACK just moved - check black king
        king_sq = ctz(temp.Bking);
        opponent_color = 0; // Check if white attacks black king
    }
    else
    { // Turn is now black, so WHITE just moved - check white king
        king_sq = ctz(temp.Wking);
        opponent_color = 1; // Check if black attacks white king
    }

    return !is_square_attacked(&temp, king_sq, opponent_color);
}

// Generate all legal moves
int generate_legal_moves(board *b, Move *moves)
{
    Move pseudo_moves[256]; // Maximum possible moves in a position
    int pseudo_count = generate_moves(b, pseudo_moves);

    int legal_count = 0;
    for (int i = 0; i < pseudo_count; i++)
    {
        if (is_legal_move(b, &pseudo_moves[i]))
        {
            moves[legal_count++] = pseudo_moves[i];
        }
    }

    return legal_count;
}

uint64_t pawn_attacks(int square, int color)
{
    if (color == 0)
    { // white
        return white_pawn_attacks(square);
    }
    else
    { // black
        return black_pawn_attacks(square);
    }
}