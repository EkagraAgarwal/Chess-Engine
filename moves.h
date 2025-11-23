#ifndef __MOVES_H__
#define __MOVES_H__

#include "helper.h"

extern uint64_t knight_move_table[64];
uint64_t get_white_pieces_ext(board *b);
uint64_t get_black_pieces_ext(board *b);
#define get_white_pieces get_white_pieces_ext
#define get_black_pieces get_black_pieces_ext
int generate_legal_moves(board *b, Move *moves);
void make_move(board *b, Move *move);
void unmake_move(board *b, const Move *move);
int is_in_check(board *b);
uint64_t king_attacks(int square);
uint64_t knight_attacks(int square);
uint64_t bishop_attacks(int square, uint64_t occupied);
uint64_t rook_attacks(int square, uint64_t occupied);
uint64_t queen_attacks(int square, uint64_t occupied);
int is_square_attacked(board *b, int square, int by_color);
uint64_t pawn_attacks(int square, int color);

#endif