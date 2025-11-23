#ifndef __ENGINE_H__
#define __ENGINE_H__

#include "helper.h"
#include <stdint.h>

#define TT_SIZE 1048576 // 1M entries (2^20)
#define TT_MASK (TT_SIZE - 1)

typedef struct
{
    uint64_t hash;
    int depth;
    int score;
    int node_type;
    Move best_move;
} TTEntry;

extern TTEntry *transposition_table;

Move find_best_move(board *b, int depth, int color, int *best_score);

// Transposition table management
void init_transposition_table();
void clear_transposition_table();
void free_transposition_table();
int probe_tt(uint64_t hash, int depth, int alpha, int beta, int *score, Move *best_move);
void init_killer_moves();

// Search statistics
uint64_t get_nodes_searched();
uint64_t get_tt_hits();

#endif