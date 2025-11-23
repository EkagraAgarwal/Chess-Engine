#ifndef __BOARD_UTILS_H__
#define __BOARD_UTILS_H__

#include "helper.h"
#include "chess.h"

int square_from_string(char *s);
void move_to_string(board *b, Move move, move_t str);
void print_board(board *b);

#endif
