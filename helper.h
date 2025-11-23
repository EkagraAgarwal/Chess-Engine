#ifndef __HELPER_H__
#define __HELPER_H__

#include <stdint.h>

enum
{
    A1,
    B1,
    C1,
    D1,
    E1,
    F1,
    G1,
    H1,
    A2,
    B2,
    C2,
    D2,
    E2,
    F2,
    G2,
    H2,
    A3,
    B3,
    C3,
    D3,
    E3,
    F3,
    G3,
    H3,
    A4,
    B4,
    C4,
    D4,
    E4,
    F4,
    G4,
    H4,
    A5,
    B5,
    C5,
    D5,
    E5,
    F5,
    G5,
    H5,
    A6,
    B6,
    C6,
    D6,
    E6,
    F6,
    G6,
    H6,
    A7,
    B7,
    C7,
    D7,
    E7,
    F7,
    G7,
    H7,
    A8,
    B8,
    C8,
    D8,
    E8,
    F8,
    G8,
    H8
};

enum piece_type
{
    WP,
    WN,
    WB,
    WR,
    WQ,
    WK,
    BP,
    BN,
    BB,
    BR,
    BQ,
    BK
};

typedef struct
{
    int from;              // Source square (0-63)
    int to;                // Destination square (0-63)
    int promotion;         // Piece type for promotion, or -1
    int captured_piece;    // Piece type of captured piece, or -1
    int moving_piece;      // Piece type of the moving piece
    int is_en_passant;     // 1 if en passant, 0 otherwise
    int is_castling;       // 1 if castling, 0 otherwise
    uint8_t castle_rights; // Castling rights before the move
    int en_passant_square; // En passant square before the move
    uint64_t prev_hash;    // Hash before the move
} Move;

typedef struct
{
    int turn; // 0 for white, 1 for black

    // White pieces
    uint64_t Wrooks;
    uint64_t Wknights;
    uint64_t Wbishops;
    uint64_t Wqueens;
    uint64_t Wking;
    uint64_t Wpawns;

    // Black pieces
    uint64_t Brooks;
    uint64_t Bknights;
    uint64_t Bbishops;
    uint64_t Bqueens;
    uint64_t Bking;
    uint64_t Bpawns;

    // Castling rights (consider using bit flags instead)
    uint8_t castle_rights; // bit 0: W kingside, bit 1: W queenside, bit 2: B kingside, bit 3: B queenside

    // En passant target square (if any)
    int en_passant_square; // -1 if none, otherwise 0-63

    uint64_t hash; // Zobrist hash

} board;

#endif