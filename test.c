#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "chess.h"
#include "helper.h"
#include "board.h"
#include "engine.h"
#include "moves.h"
#include "board_utils.h"

#define MAX_PLY 64

// Function prototypes
void board_from_fen(board *b, char *fen);
void get_pv(board *b, Move *pv_line, int *pv_length, int max_depth);
uint64_t compute_hash(board *b);

void board_from_fen(board *b, char *fen)
{
    // Clear all bitboards to zero
    b->Wpawns = 0;
    b->Wknights = 0;
    b->Wbishops = 0;
    b->Wrooks = 0;
    b->Wqueens = 0;
    b->Wking = 0;
    b->Bpawns = 0;
    b->Bknights = 0;
    b->Bbishops = 0;
    b->Brooks = 0;
    b->Bqueens = 0;
    b->Bking = 0;

    int rank = 7;
    int file = 0;
    char *p = fen;

    // Piece placement
    while (*p != ' ')
    {
        if (*p == '/')
        {
            rank--;
            file = 0;
        }
        else if (isdigit(*p))
        {
            file += *p - '0';
        }
        else
        {
            int square = rank * 8 + file;
            uint64_t mask = 1ULL << square;
            switch (*p)
            {
            case 'P':
                b->Wpawns |= mask;
                break;
            case 'N':
                b->Wknights |= mask;
                break;
            case 'B':
                b->Wbishops |= mask;
                break;
            case 'R':
                b->Wrooks |= mask;
                break;
            case 'Q':
                b->Wqueens |= mask;
                break;
            case 'K':
                b->Wking |= mask;
                break;
            case 'p':
                b->Bpawns |= mask;
                break;
            case 'n':
                b->Bknights |= mask;
                break;
            case 'b':
                b->Bbishops |= mask;
                break;
            case 'r':
                b->Brooks |= mask;
                break;
            case 'q':
                b->Bqueens |= mask;
                break;
            case 'k':
                b->Bking |= mask;
                break;
            }
            file++;
        }
        p++;
    }

    p++; // Skip space

    // Active color
    b->turn = (*p == 'w') ? 0 : 1;
    p += 2;

    // Castling rights
    b->castle_rights = 0;
    while (*p != ' ')
    {
        switch (*p)
        {
        case 'K':
            b->castle_rights |= 1;
            break;
        case 'Q':
            b->castle_rights |= 2;
            break;
        case 'k':
            b->castle_rights |= 4;
            break;
        case 'q':
            b->castle_rights |= 8;
            break;
        }
        p++;
    }

    p++; // Skip space

    // En passant
    if (*p != '-')
    {
        b->en_passant_square = square_from_string(p);
    }
    else
    {
        b->en_passant_square = -1;
    }

    // The rest of the FEN string (halfmove and fullmove clock) is not used by the engine's board struct.

    b->hash = compute_hash(b);
}

void get_pv(board *b, Move *pv_line, int *pv_length, int max_depth)
{
    *pv_length = 0;
    board temp = *b;

    // Track visited positions to avoid loops
    uint64_t visited_hashes[MAX_PLY];
    int num_visited = 0;

    for (int i = 0; i < max_depth && i < MAX_PLY; i++)
    {
        // Check for repetition
        int is_repetition = 0;
        for (int j = 0; j < num_visited; j++)
        {
            if (visited_hashes[j] == temp.hash)
            {
                is_repetition = 1;
                break;
            }
        }
        if (is_repetition)
            break;

        visited_hashes[num_visited++] = temp.hash;

        // Directly access TT entry instead of using probe_tt
        // probe_tt has depth and alpha-beta requirements that may filter out valid moves
        TTEntry *entry = &transposition_table[temp.hash & TT_MASK];

        // Check if we have a valid TT entry for this position
        if (entry->hash == temp.hash && entry->best_move.from >= 0 &&
            entry->best_move.from <= 63 && entry->best_move.to >= 0 &&
            entry->best_move.to <= 63)
        {
            // Verify this is a legal move
            Move legal_moves[256];
            int num_legal = generate_legal_moves(&temp, legal_moves);
            int is_legal = 0;

            for (int j = 0; j < num_legal; j++)
            {
                if (legal_moves[j].from == entry->best_move.from &&
                    legal_moves[j].to == entry->best_move.to)
                {
                    // Use the complete move information from legal moves
                    pv_line[*pv_length] = legal_moves[j];
                    (*pv_length)++;
                    make_move(&temp, &legal_moves[j]);
                    is_legal = 1;
                    break;
                }
            }

            if (!is_legal)
                break;
        }
        else
        {
            break;
        }
    }
}

int main(void)
{
    char fen[256];
    int depth;

    printf("Enter FEN string: ");
    if (fgets(fen, sizeof(fen), stdin) == NULL)
    {
        fprintf(stderr, "Error reading FEN string.\n");
        return 1;
    }
    fen[strcspn(fen, "\n")] = 0; // Remove trailing newline

    printf("Enter search depth: ");
    if (scanf("%d", &depth) != 1)
    {
        fprintf(stderr, "Error reading search depth.\n");
        return 1;
    }
    // Clear the input buffer after scanf
    while (getchar() != '\n')
        ;

    if (depth <= 0)
    {
        printf("Depth must be a positive integer.\n");
        return 1;
    }

    // Initialize all the necessary components
    init_zobrist();
    init_transposition_table();
    init_killer_moves();

    board b;
    board_from_fen(&b, fen);

    printf("Board setup from FEN:\n");
    print_board(&b);
    printf("\n");

    printf("Searching to depth %d...\n", depth);
    fflush(stdout);

    Move best_move;
    int best_score;

    // Start timing
    clock_t start_time = clock();

    // Find the best move (find_best_move already does iterative deepening internally)
    best_move = find_best_move(&b, depth, b.turn, &best_score);

    // End timing
    clock_t end_time = clock();
    double time_spent = ((double)(end_time - start_time)) / CLOCKS_PER_SEC;

    printf("Search complete. Best score: %d\n", best_score);
    printf("Time taken: %.3f seconds\n", time_spent);
    printf("Nodes searched: %lu\n", (unsigned long)get_nodes_searched());
    printf("TT hits: %lu\n", (unsigned long)get_tt_hits());
    if (time_spent > 0.0)
    {
        printf("Nodes per second: %.0f\n", get_nodes_searched() / time_spent);
    }
    fflush(stdout);

    // Get the principal variation
    Move pv_line[MAX_PLY];
    int pv_length = 0;
    get_pv(&b, pv_line, &pv_length, depth);

    // Print the best move and the principal variation
    move_t best_move_str;
    move_to_string(&b, best_move, best_move_str);
    printf("Best move: %.5s\n", best_move_str);
    printf("Evaluation score: %d\n\n", best_score);

    printf("\nPrincipal Variation (Best Line - %d moves):\n", pv_length);
    printf("=================================\n\n");

    if (pv_length == 0)
    {
        printf("No principal variation found in transposition table.\n");
    }
    else
    {
        printf("Starting position:\n");
        board temp_board = b; // Use a temporary board for printing the PV
        print_board(&temp_board);
        printf("\n");

        for (int i = 0; i < pv_length; i++)
        {
            move_t move_str;
            move_to_string(&temp_board, pv_line[i], move_str);
            printf("Move %d: %s plays %.5s\n", i + 1, (temp_board.turn == 0) ? "White" : "Black", move_str);
            make_move(&temp_board, &pv_line[i]);
            printf("Board after move:\n");
            print_board(&temp_board);
            printf("\n");
        }
    }

    free_transposition_table();

    return 0;
}