#ifndef __BOARD_H__
#define __BOARD_H__

#include "helper.h"

extern uint64_t zobrist_table[12][64];
extern uint64_t zobrist_castle[16];
extern uint64_t zobrist_enpassant[64];
extern uint64_t zobrist_side;

void init_zobrist();
uint64_t compute_hash(board *b);
void init_board(board *b);

#endif