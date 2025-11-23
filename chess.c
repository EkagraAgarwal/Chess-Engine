// Modify this file
// You may add more files if you want
// USE THE PROVIDED FUNCTIONS TO RECEIVE AND SEND MOVES (OTHERWISE YOU MAY TIME OUT)
#include "chess.h"
#include "files.h"
#include "helper.h"

#include "board.h"
#include "engine.h"
#include "moves.h"
#include "opening_book.h"
#include "board_utils.h"

#define DEFAULT_SEARCH_DEPTH 6

void white()
{
    init_zobrist();             // Initialize Zobrist hashing
    init_transposition_table(); // Initialize transposition table

    board b;
    init_board(&b);
    int time_me = 300000; // Start with 5 minutes

    while (1)
    {
        int depth = DEFAULT_SEARCH_DEPTH;

        // Try to get move from opening book first
        Move best_move;
        int best_score;
        int from_book = get_book_move(&b, &best_move);

        if (!from_book)
        {
            // Not in book, use engine
            best_move = find_best_move(&b, depth, 0, &best_score);
        }

        move_t best_move_str;
        move_to_string(&b, best_move, best_move_str);
        make_move(&b, &best_move);
        send_move(best_move_str);

        move_t opponent_move_str;
        int time_opp;
        if (get_move(opponent_move_str, &time_me, &time_opp) == -1)
        {
            break; // Game over
        }

        // Parse and validate opponent move
        Move opponent_move;
        opponent_move.from = square_from_string(opponent_move_str);
        opponent_move.to = square_from_string(opponent_move_str + 2);

        // Find the legal move that matches from/to
        Move legal_moves[256];
        int num_legal = generate_legal_moves(&b, legal_moves);
        Move *matched_move = NULL;
        for (int i = 0; i < num_legal; i++)
        {
            if (legal_moves[i].from == opponent_move.from && legal_moves[i].to == opponent_move.to)
            {
                matched_move = &legal_moves[i];
                break;
            }
        }

        if (matched_move)
        {
            make_move(&b, matched_move);
        }
        else
        {
            // Fallback: use opponent_move if no match (shouldn't happen in valid games)
            opponent_move.promotion = -1;
            opponent_move.is_en_passant = 0;
            opponent_move.is_castling = 0;
            make_move(&b, &opponent_move);
        }
    }
}

void black()
{
    init_zobrist();             // Initialize Zobrist hashing
    init_transposition_table(); // Initialize transposition table

    board b;
    init_board(&b);
    move_t opponent_move_str;
    int time_me, time_opp;
    get_move(opponent_move_str, &time_me, &time_opp);

    // Parse and validate first opponent move
    Move opponent_move;
    opponent_move.from = square_from_string(opponent_move_str);
    opponent_move.to = square_from_string(opponent_move_str + 2);

    Move legal_moves[256];
    int num_legal = generate_legal_moves(&b, legal_moves);
    Move *matched_move = NULL;
    for (int i = 0; i < num_legal; i++)
    {
        if (legal_moves[i].from == opponent_move.from && legal_moves[i].to == opponent_move.to)
        {
            matched_move = &legal_moves[i];
            break;
        }
    }

    if (matched_move)
    {
        make_move(&b, matched_move);
    }
    else
    {
        opponent_move.promotion = -1;
        opponent_move.is_en_passant = 0;
        opponent_move.is_castling = 0;
        make_move(&b, &opponent_move);
    }

    while (1)
    {
        int depth = DEFAULT_SEARCH_DEPTH;

        // Try to get move from opening book first
        Move best_move;
        int best_score;
        int from_book = get_book_move(&b, &best_move);

        if (!from_book)
        {
            // Not in book, use engine
            best_move = find_best_move(&b, depth, 1, &best_score);
        }

        move_t best_move_str;
        move_to_string(&b, best_move, best_move_str);
        make_move(&b, &best_move);
        send_move(best_move_str);

        if (get_move(opponent_move_str, &time_me, &time_opp) == -1)
        {
            break; // Game over
        }

        // Parse and validate opponent move
        opponent_move.from = square_from_string(opponent_move_str);
        opponent_move.to = square_from_string(opponent_move_str + 2);

        num_legal = generate_legal_moves(&b, legal_moves);
        matched_move = NULL;
        for (int i = 0; i < num_legal; i++)
        {
            if (legal_moves[i].from == opponent_move.from && legal_moves[i].to == opponent_move.to)
            {
                matched_move = &legal_moves[i];
                break;
            }
        }

        if (matched_move)
        {
            make_move(&b, matched_move);
        }
        else
        {
            opponent_move.promotion = -1;
            opponent_move.is_en_passant = 0;
            opponent_move.is_castling = 0;
            make_move(&b, &opponent_move);
        }
    }
}
