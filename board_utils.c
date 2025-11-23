#include "board_utils.h"
#include "chess.h"
#include <stdio.h>

int square_from_string(char *s)
{
    return (s[0] - 'a') + (s[1] - '1') * 8;
}

void move_to_string(board *b, Move move, move_t str)
{
    str[0] = (move.from % 8) + 'a';
    str[1] = (move.from / 8) + '1';
    str[2] = (move.to % 8) + 'a';
    str[3] = (move.to / 8) + '1';

    if (move.promotion != -1)
    {
        switch (move.promotion)
        {
        case WQ:
        case BQ:
            str[4] = 'q';
            break;
        case WR:
        case BR:
            str[4] = 'r';
            break;
        case WB:
        case BB:
            str[4] = 'b';
            break;
        case WN:
        case BN:
            str[4] = 'n';
            break;
        default:
            str[4] = 'x'; // Should not happen
            break;
        }
    }
    else
    {
        // Normal move - add 'x' as required by protocol
        str[4] = 'x';
    }
    // No null terminator needed - move_t is exactly 5 chars
}

void print_board(board *b)
{
    for (int rank = 7; rank >= 0; rank--)
    {
        for (int file = 0; file < 8; file++)
        {
            int square = rank * 8 + file;
            char piece = '.';

            uint64_t mask = 1ULL << square;

            if (b->Wrooks & mask)
                piece = 'R';
            else if (b->Wknights & mask)
                piece = 'N';
            else if (b->Wbishops & mask)
                piece = 'B';
            else if (b->Wqueens & mask)
                piece = 'Q';
            else if (b->Wking & mask)
                piece = 'K';
            else if (b->Wpawns & mask)
                piece = 'P';
            else if (b->Brooks & mask)
                piece = 'r';
            else if (b->Bknights & mask)
                piece = 'n';
            else if (b->Bbishops & mask)
                piece = 'b';
            else if (b->Bqueens & mask)
                piece = 'q';
            else if (b->Bking & mask)
                piece = 'k';
            else if (b->Bpawns & mask)
                piece = 'p';

            printf("%c ", piece);
        }
        printf("\n");
    }
}
