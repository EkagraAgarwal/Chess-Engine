#include <stdint.h>
#include <stdlib.h>
#include "helper.h"

// Zobrist hashing tables
uint64_t zobrist_table[12][64];
uint64_t zobrist_castle[16];
uint64_t zobrist_enpassant[64];
uint64_t zobrist_side;

// Simple pseudo-random number generator for Zobrist initialization
static uint64_t random_uint64()
{
    static uint64_t seed = 1070372ULL;
    seed ^= seed >> 12;
    seed ^= seed << 25;
    seed ^= seed >> 27;
    return seed * 2685821657736338717ULL;
}

void init_zobrist()
{
    // Initialize piece-square keys
    for (int piece = 0; piece < 12; piece++)
    {
        for (int square = 0; square < 64; square++)
        {
            zobrist_table[piece][square] = random_uint64();
        }
    }

    // Initialize castling rights keys
    for (int i = 0; i < 16; i++)
    {
        zobrist_castle[i] = random_uint64();
    }

    // Initialize en passant keys
    for (int i = 0; i < 64; i++)
    {
        zobrist_enpassant[i] = random_uint64();
    }

    // Initialize side to move key
    zobrist_side = random_uint64();
}

uint64_t compute_hash(board *b)
{
    uint64_t hash = 0;

    // Hash all pieces
    uint64_t pieces[12] = {
        b->Wpawns, b->Wknights, b->Wbishops, b->Wrooks, b->Wqueens, b->Wking,
        b->Bpawns, b->Bknights, b->Bbishops, b->Brooks, b->Bqueens, b->Bking};

    for (int piece_type = 0; piece_type < 12; piece_type++)
    {
        uint64_t bb = pieces[piece_type];
        while (bb)
        {
            int square = __builtin_ctzll(bb);
            hash ^= zobrist_table[piece_type][square];
            bb &= bb - 1;
        }
    }

    // Hash castling rights
    hash ^= zobrist_castle[b->castle_rights];

    // Hash en passant square
    if (b->en_passant_square != -1)
    {
        hash ^= zobrist_enpassant[b->en_passant_square];
    }

    // Hash side to move
    if (b->turn == 1)
    {
        hash ^= zobrist_side;
    }

    return hash;
}

void init_board(board *b)
{
    b->turn = 0; // White to move

    // White pieces
    b->Wpawns = 0x000000000000FF00ULL;
    b->Wknights = 0x0000000000000042ULL;
    b->Wbishops = 0x0000000000000024ULL;
    b->Wrooks = 0x0000000000000081ULL;
    b->Wqueens = 0x0000000000000008ULL;
    b->Wking = 0x0000000000000010ULL;

    // Black pieces
    b->Bpawns = 0x00FF000000000000ULL;
    b->Bknights = 0x4200000000000000ULL;
    b->Bbishops = 0x2400000000000000ULL;
    b->Brooks = 0x8100000000000000ULL;
    b->Bqueens = 0x0800000000000000ULL;
    b->Bking = 0x1000000000000000ULL;

    b->castle_rights = 0xF; // All castling rights
    b->en_passant_square = -1;

    // Compute initial hash
    b->hash = compute_hash(b);
}