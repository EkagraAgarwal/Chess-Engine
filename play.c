#include <stdio.h>
#include <string.h>
#include <time.h>
#include "chess.h"
#include "helper.h"
#include "board.h"
#include "engine.h"
#include "moves.h"
#include "evaluation.h"
#include "opening_book.h"

#define DEFAULT_SEARCH_DEPTH 5

// Function to print the board (for debugging)
void print_board_play(board *b)
{
    printf("  a b c d e f g h\n");
    printf(" +-----------------\n");
    for (int rank = 7; rank >= 0; rank--)
    {
        printf("%d| ", rank + 1);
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
        printf("|\n");
    }
    printf(" +-----------------\n");
}

int square_from_string_play(char *s)
{
    if (strlen(s) < 2)
        return -1;
    if (s[0] < 'a' || s[0] > 'h' || s[1] < '1' || s[1] > '8')
        return -1;
    return (s[0] - 'a') + (s[1] - '1') * 8;
}

void move_to_string_play(Move move, move_t str)
{
    str[0] = (move.from % 8) + 'a';
    str[1] = (move.from / 8) + '1';
    str[2] = (move.to % 8) + 'a';
    str[3] = (move.to / 8) + '1';
    str[4] = '\0';
}

int main(int argc, char const *argv[])
{
    init_zobrist();             // Initialize Zobrist hashing
    init_transposition_table(); // Initialize transposition table

    board b;
    init_board(&b);
    int player_color = 0; // 0 for white, 1 for black
    int moves_played = 0;

    printf("Do you want to play as (w)hite or (b)lack? ");
    char color_choice;
    scanf(" %c", &color_choice);

    if (color_choice == 'b' || color_choice == 'B')
    {
        player_color = 1;
    }

    while (1)
    {
        print_board_play(&b);
        printf("Evaluation: %d\n", evaluate_board(&b));

        // Check for game end conditions
        Move legal_moves_check[256];
        int legal_count_check = generate_legal_moves(&b, legal_moves_check);

        if (legal_count_check == 0)
        {
            if (is_in_check(&b))
            {
                // Checkmate
                if (b.turn == 0)
                {
                    printf("\n*** CHECKMATE! Black wins! ***\n");
                }
                else
                {
                    printf("\n*** CHECKMATE! White wins! ***\n");
                }
            }
            else
            {
                // Stalemate
                printf("\n*** STALEMATE! Game is a draw. ***\n");
            }
            break;
        }

        if (b.turn == player_color)
        {
            // Player's turn
            char move_str[5];
            printf("Enter your move (e.g. e2e4): ");
            scanf("%s", move_str);

            Move player_move;
            player_move.from = square_from_string_play(move_str);
            player_move.to = square_from_string_play(move_str + 2);

            // Basic validation
            if (player_move.from == -1 || player_move.to == -1)
            {
                printf("Invalid move format. Try again.\n");
                continue;
            }

            // Check if move is legal
            Move legal_moves[256];
            int legal_count = generate_legal_moves(&b, legal_moves);
            int is_legal = 0;
            Move *legal_move = NULL;
            for (int i = 0; i < legal_count; i++)
            {
                if (legal_moves[i].from == player_move.from && legal_moves[i].to == player_move.to)
                {
                    is_legal = 1;
                    legal_move = &legal_moves[i];
                    break;
                }
            }

            if (!is_legal)
            {
                printf("Illegal move! Try again.\n");
                if (is_in_check(&b))
                {
                    printf("(Your king is in check!)\n");
                }
                continue;
            }

            make_move(&b, legal_move);
            moves_played++;
        }
        else
        {
            // Engine's turn - use fixed depth
            int depth = DEFAULT_SEARCH_DEPTH; // Fixed depth for consistent play

            printf("Engine is thinking... (depth=%d)\n", depth);
            clock_t start = clock();

            // Try to get move from opening book first
            Move best_move;
            int from_book = get_book_move(&b, &best_move);

            int best_score;
            if (from_book)
            {
                printf("(Using opening book)\n");
            }
            else
            {
                // Not in book, use engine search
                best_move = find_best_move(&b, depth, b.turn, &best_score);
            }

            clock_t end = clock();
            double time_spent = (double)(end - start) / CLOCKS_PER_SEC;

            // Get search statistics
            uint64_t nodes = get_nodes_searched();
            uint64_t tt_hits = get_tt_hits();
            double nps = (time_spent > 0) ? (nodes / time_spent) : 0;
            double tt_hit_rate = (nodes > 0) ? (100.0 * tt_hits / nodes) : 0;

            char best_move_str[5];
            move_to_string_play(best_move, best_move_str);
            printf("Engine's move: %s (eval: %d) (%.2fs, depth %d)\n", best_move_str, best_score, time_spent, depth);
            printf("  Stats: %llu nodes, %.0f NPS, %llu TT hits (%.1f%%)\n",
                   (unsigned long long)nodes, nps, (unsigned long long)tt_hits, tt_hit_rate);

            make_move(&b, &best_move);
            moves_played++;
        }
    }

    return 0;
}