// main engine function with minimax algorithm implementation
//
// MOVE ORDERING OPTIMIZATIONS:
// 1. MVV-LVA (Most Valuable Victim - Least Valuable Attacker):
//    Prioritizes captures of valuable pieces with less valuable pieces
//    e.g., QxP (Queen takes Pawn) is searched before PxQ (Pawn takes Queen)
//
// 2. Killer Moves: Stores quiet moves that caused beta-cutoffs at each ply
//    Two killer moves are maintained per depth level
//
// 3. History Heuristic: Accumulates scores for quiet moves that work well
//    across the search tree
//
#include <stdio.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "evaluation.h"
#include "moves.h"

// Transposition Table Configuration
#define TT_SIZE 1048576 // 1M entries (2^20)
#define TT_MASK (TT_SIZE - 1)

// Node types for transposition table
#define TT_EXACT 0
#define TT_ALPHA 1
#define TT_BETA 2
#define MATE_SCORE 1000000

typedef struct
{
    uint64_t hash;
    int depth;
    int score;
    int node_type;
    Move best_move;
} TTEntry;

// Global transposition table
TTEntry *transposition_table = NULL;

// Search statistics
uint64_t tt_hits = 0;
uint64_t nodes_searched = 0;

// Killer moves - two per ply
#define MAX_PLY 64
Move killer_moves[MAX_PLY][2];
// History heuristic: [color][from][to] accumulated scores for quiet moves
static int history_heuristic[2][64][64];

// Initialize killer moves
void init_killer_moves()
{
    for (int i = 0; i < MAX_PLY; i++)
    {
        killer_moves[i][0].from = -1;
        killer_moves[i][0].to = -1;
        killer_moves[i][1].from = -1;
        killer_moves[i][1].to = -1;
    }
}

// Store a killer move
void store_killer(Move move, int ply)
{
    if (ply >= MAX_PLY)
        return;

    // Don't store duplicates
    if (move.from == killer_moves[ply][0].from && move.to == killer_moves[ply][0].to)
        return;

    // Shift and store
    killer_moves[ply][1] = killer_moves[ply][0];
    killer_moves[ply][0] = move;
}

// Initialize transposition table
void init_transposition_table()
{
    if (transposition_table == NULL)
    {
        transposition_table = (TTEntry *)calloc(TT_SIZE, sizeof(TTEntry));
        // Reset history heuristic on first init
        for (int c = 0; c < 2; ++c)
            for (int f = 0; f < 64; ++f)
                for (int t = 0; t < 64; ++t)
                    history_heuristic[c][f][t] = 0;
    }
}

// Clear transposition table
void clear_transposition_table()
{
    if (transposition_table != NULL)
    {
        memset(transposition_table, 0, TT_SIZE * sizeof(TTEntry));
    }
}

// Free transposition table
void free_transposition_table()
{
    if (transposition_table != NULL)
    {
        free(transposition_table);
        transposition_table = NULL;
    }
}

// Get search statistics
uint64_t get_nodes_searched()
{
    return nodes_searched;
}

uint64_t get_tt_hits()
{
    return tt_hits;
}

// Probe transposition table
int probe_tt(uint64_t hash, int depth, int alpha, int beta, int *score, Move *best_move)
{
    TTEntry *entry = &transposition_table[hash & TT_MASK];

    if (entry->hash == hash)
    {
        *best_move = entry->best_move; // Always return best move for ordering

        if (entry->depth >= depth)
        {
            tt_hits++; // Track TT hits

            if (entry->node_type == TT_EXACT)
            {
                *score = entry->score;
                return 1;
            }
            else if (entry->node_type == TT_ALPHA && entry->score <= alpha)
            {
                *score = alpha;
                return 1;
            }
            else if (entry->node_type == TT_BETA && entry->score >= beta)
            {
                *score = beta;
                return 1;
            }
        }
    }
    return 0;
}

// Store in transposition table
void store_tt(uint64_t hash, int depth, int score, int node_type, Move best_move)
{
    TTEntry *entry = &transposition_table[hash & TT_MASK];

    // Replace if deeper search or same position
    if (entry->hash != hash || entry->depth <= depth)
    {
        entry->hash = hash;
        entry->depth = depth;
        entry->score = score;
        entry->node_type = node_type;
        entry->best_move = best_move;
    }
}

// Piece type enumeration for MVV-LVA
#define PAWN_TYPE 0
#define KNIGHT_TYPE 1
#define BISHOP_TYPE 2
#define ROOK_TYPE 3
#define QUEEN_TYPE 4
#define KING_TYPE 5

// MVV-LVA table: [victim][attacker]
// Higher score = better capture. Format: victim_value * 6 + (5 - attacker_value)
// This ensures QxP (4*6 + 5) = 29 scores higher than PxQ (0*6 + 0) = 0
static const int mvv_lva_scores[6][6] = {
    // Victim = Pawn (value 0)
    {5, 4, 3, 2, 1, 0}, // Attacker: P, N, B, R, Q, K
    // Victim = Knight (value 1)
    {11, 10, 9, 8, 7, 6},
    // Victim = Bishop (value 2)
    {17, 16, 15, 14, 13, 12},
    // Victim = Rook (value 3)
    {23, 22, 21, 20, 19, 18},
    // Victim = Queen (value 4)
    {29, 28, 27, 26, 25, 24},
    // Victim = King (value 5) - shouldn't happen in normal play
    {35, 34, 33, 32, 31, 30}};

// Get piece type for MVV-LVA (0=Pawn, 1=Knight, 2=Bishop, 3=Rook, 4=Queen, 5=King)
static inline int get_piece_type(board *b, int square)
{
    uint64_t mask = 1ULL << square;

    if (b->Wpawns & mask || b->Bpawns & mask)
        return PAWN_TYPE;
    if (b->Wknights & mask || b->Bknights & mask)
        return KNIGHT_TYPE;
    if (b->Wbishops & mask || b->Bbishops & mask)
        return BISHOP_TYPE;
    if (b->Wrooks & mask || b->Brooks & mask)
        return ROOK_TYPE;
    if (b->Wqueens & mask || b->Bqueens & mask)
        return QUEEN_TYPE;
    if (b->Wking & mask || b->Bking & mask)
        return KING_TYPE;

    return -1; // Empty square
}

// Get piece value for move ordering
static inline int get_piece_value(board *b, int square)
{
    uint64_t mask = 1ULL << square;

    // Check most valuable pieces first for captures (better for MVV-LVA)
    if (b->Wqueens & mask || b->Bqueens & mask)
        return 900;
    if (b->Wrooks & mask || b->Brooks & mask)
        return 500;
    if (b->Wbishops & mask || b->Bbishops & mask)
        return 320;
    if (b->Wknights & mask || b->Bknights & mask)
        return 310;
    if (b->Wpawns & mask || b->Bpawns & mask)
        return 100;
    if (b->Wking & mask || b->Bking & mask)
        return 10000;

    return 0;
}

// MVV-LVA (Most Valuable Victim - Least Valuable Attacker) - OPTIMIZED
// Scores captures so that capturing valuable pieces with less valuable pieces
// gets higher priority (e.g., QxP scores higher than PxQ)
static inline int move_value(board *b, Move move)
{
    uint64_t to_mask = 1ULL << move.to;

    // Quick check if it's a capture by checking if destination has opponent piece
    uint64_t opponent_pieces = (b->turn == 0) ? get_black_pieces(b) : get_white_pieces(b);

    if (to_mask & opponent_pieces)
    {
        // It's a capture - use MVV-LVA table
        int victim_type = get_piece_type(b, move.to);
        int attacker_type = get_piece_type(b, move.from);

        if (victim_type >= 0 && attacker_type >= 0)
        {
            // Base score for captures: 10000 + MVV-LVA score
            // This ensures all captures score higher than killer moves
            return 10000 + mvv_lva_scores[victim_type][attacker_type];
        }
    }

    return 0; // Non-capture
}

// Get material delta for a move
static inline int get_material_delta(board *b, Move move)
{
    uint64_t to_mask = 1ULL << move.to;
    uint64_t opponent_pieces = (b->turn == 0) ? get_black_pieces(b) : get_white_pieces(b);

    if (to_mask & opponent_pieces)
    {
        int victim_value = get_piece_value(b, move.to);
        int attacker_value = get_piece_value(b, move.from);
        return victim_value - attacker_value;
    }
    return 0;
}

// Sort moves for better alpha-beta pruning
// Move ordering priority:
// 1. TT (hash) move (1000000+)
// 2. Good captures via MVV-LVA (10000-10035)
// 3. Killer moves (9000-9001)
// 4. History heuristic for quiet moves (0-history_score)
void sort_moves(board *b, Move *moves, int num_moves, Move tt_move, int ply)
{
    int scores[256];

    // Score all moves
    for (int i = 0; i < num_moves; i++)
    {
        if (moves[i].from == tt_move.from && moves[i].to == tt_move.to)
        {
            scores[i] = 1000000; // TT move first
        }
        else
        {
            int base = move_value(b, moves[i]); // MVV-LVA for captures (10000+ or 0)

            if (base == 0) // Not a capture, check for killer moves
            {
                if (ply < MAX_PLY && moves[i].from == killer_moves[ply][0].from && moves[i].to == killer_moves[ply][0].to)
                {
                    scores[i] = 9001; // First killer move
                }
                else if (ply < MAX_PLY && moves[i].from == killer_moves[ply][1].from && moves[i].to == killer_moves[ply][1].to)
                {
                    scores[i] = 9000; // Second killer move
                }
                else
                {
                    // Quiet move: use history heuristic
                    scores[i] = history_heuristic[b->turn][moves[i].from][moves[i].to];
                }
            }
            else
            {
                // Capture: MVV-LVA score already applied
                scores[i] = base;
            }
        }
    }

    // Simple selection sort (good enough for small move lists)
    for (int i = 0; i < num_moves - 1; i++)
    {
        int best_idx = i;
        for (int j = i + 1; j < num_moves; j++)
        {
            if (scores[j] > scores[best_idx])
            {
                best_idx = j;
            }
        }
        if (best_idx != i)
        {
            // Swap moves
            Move temp_move = moves[i];
            moves[i] = moves[best_idx];
            moves[best_idx] = temp_move;

            // Swap scores
            int temp_score = scores[i];
            scores[i] = scores[best_idx];
            scores[best_idx] = temp_score;
        }
    }
}

// Enhanced quiescence search - search captures and checks to avoid horizon effect
int quiescence(board *b, int alpha, int beta, int qply)
{
    nodes_searched++; // Track nodes

    // Limit quiescence depth to prevent infinite search
    if (qply > 8)
    {
        return evaluate_board(b);
    }

    int in_check = is_in_check(b);
    int stand_pat = evaluate_board(b);

    if (!in_check)
    {
        if (b->turn == 0)
        { // White's turn (maximizing)
            // Delta pruning
            if (stand_pat + 320 < alpha)
                return alpha;
            if (stand_pat >= beta)
                return beta;
            if (stand_pat > alpha)
                alpha = stand_pat;
        }
        else
        { // Black's turn (minimizing)
            // Delta pruning
            if (stand_pat - 320 > beta)
                return beta;
            if (stand_pat <= alpha)
                return alpha;
            if (stand_pat < beta)
                beta = stand_pat;
        }
    }

    Move legal_moves[256];
    int num_legal_moves = generate_legal_moves(b, legal_moves);

    if (in_check && num_legal_moves == 0)
    {
        return (b->turn == 0) ? (-MATE_SCORE + qply) : (MATE_SCORE - qply); // Checkmate
    }
    if (!in_check && num_legal_moves == 0)
    {
        return 0; // Stalemate
    }

    // Sort moves (captures will be first)
    Move tt_dummy = {-1, -1};
    sort_moves(b, legal_moves, num_legal_moves, tt_dummy, 0);

    // Pre-compute opponent pieces for capture detection
    uint64_t opponent_pieces = (b->turn == 0) ? get_black_pieces(b) : get_white_pieces(b);

    for (int i = 0; i < num_legal_moves; i++)
    {
        // Quick capture check using bitboards
        int is_capture = ((1ULL << legal_moves[i].to) & opponent_pieces) != 0 || legal_moves[i].is_en_passant;

        // Only check for checks if not a capture and not in check
        int gives_check = 0;
        if (!in_check && !is_capture)
        {
            board next_board = *b;
            make_move(&next_board, &legal_moves[i]);
            gives_check = is_in_check(&next_board);
        }

        // Only search captures and checks (unless we're in check, then search all)
        if (!in_check && !is_capture && !gives_check)
        {
            continue; // Skip quiet moves in quiescence
        }

        // Make move for search
        board next_board = *b;
        make_move(&next_board, &legal_moves[i]);

        int score = quiescence(&next_board, alpha, beta, qply + 1);

        if (b->turn == 0)
        { // White's turn
            if (score > alpha)
            {
                alpha = score;
            }
            if (alpha >= beta)
            {
                return beta;
            }
        }
        else
        { // Black's turn
            if (score < beta)
            {
                beta = score;
            }
            if (alpha >= beta)
            {
                return alpha;
            }
        }
    }

    if (b->turn == 0)
    {
        return alpha;
    }
    else
    {
        return beta;
    }
}

int minimax(board *b, int depth, int alpha, int beta, int maximizing_player, int ply)
{
    nodes_searched++; // Track nodes

    int original_alpha = alpha;
    Move tt_best_move = {-1, -1};
    int tt_score;

    // Probe transposition table
    if (probe_tt(b->hash, depth, alpha, beta, &tt_score, &tt_best_move))
    {
        return tt_score;
    }

    if (depth == 0)
    {
        // Use enhanced quiescence search instead of static eval
        return quiescence(b, alpha, beta, 0);
    }

    // NULL MOVE PRUNING: If we can "pass" and still beat beta, opponent has no threat
    // Don't use when: in check, depth too low, or in endgame (zugzwang risk)
    int in_check = is_in_check(b);
    int piece_count = __builtin_popcountll(get_white_pieces(b)) + __builtin_popcountll(get_black_pieces(b));

    if (!in_check && depth >= 3 && piece_count > 6) // Not endgame
    {
        // Make null move: just flip the turn
        board null_board = *b;
        null_board.turn = !null_board.turn;
        // XOR hash with side-to-move key to update it properly
        extern uint64_t zobrist_side;
        null_board.hash ^= zobrist_side;

        // Search with reduced depth (R=2)
        int null_score = -minimax(&null_board, depth - 1 - 2, -beta, -beta + 1, !maximizing_player, ply + 1);

        if (null_score >= beta)
        {
            return beta; // Beta cutoff - opponent can't exploit this position
        }
    }

    // FUTILITY PRUNING
    // Prune quiet moves at low depth if static eval is far below alpha
    int futility_pruning = 0;
    if (depth <= 2 && !in_check && alpha < MATE_SCORE - 100 && beta < MATE_SCORE - 100)
    {
        int static_eval = evaluate_board(b);
        int margin = 150 * depth; // Margin: 150 for depth 1, 300 for depth 2
        if (static_eval + margin <= alpha)
        {
            futility_pruning = 1;
        }
    }

    Move legal_moves[256];
    int num_legal_moves = generate_legal_moves(b, legal_moves);

    if (num_legal_moves == 0)
    {
        if (in_check)
        {
            // Checkmate - prefer faster mates
            return (maximizing_player) ? (-MATE_SCORE + ply) : (MATE_SCORE - ply);
        }
        else
        {
            return 0; // Stalemate
        }
    }

    // Sort moves for better pruning
    sort_moves(b, legal_moves, num_legal_moves, tt_best_move, ply);

    Move best_move = legal_moves[0];

    // Pre-compute opponent pieces for capture detection
    uint64_t opponent_pieces = (b->turn == 0) ? get_black_pieces(b) : get_white_pieces(b);

    if (maximizing_player)
    {
        int max_eval = INT_MIN;
        for (int i = 0; i < num_legal_moves; i++)
        {
            board next_board = *b;
            make_move(&next_board, &legal_moves[i]);

            int eval;
            int is_capture = ((1ULL << legal_moves[i].to) & opponent_pieces) != 0 || legal_moves[i].is_en_passant;
            int gives_check = is_in_check(&next_board);

            // Futility Pruning
            if (futility_pruning && !is_capture && !gives_check)
            {
                continue;
            }

            // LATE MOVE PRUNING (LMP): skip very late quiet moves at shallow depth
            if (!in_check && depth <= 3 && i >= 8 && !is_capture && !gives_check)
            {
                continue;
            }

            // LATE MOVE REDUCTIONS (LMR)
            // Reduce search depth for moves after the first few, unless they're tactical
            int reduction = 0;
            if (depth >= 3 && i >= 4 && !in_check && !is_capture && !gives_check)
            {
                reduction = 1; // Reduce by 1 ply for quiet late moves
                if (i >= 8)
                    reduction = 2; // Reduce more for very late moves
            }

            // Principal Variation Search (PVS) with LMR
            if (reduction > 0)
            {
                // Reduced search first
                eval = minimax(&next_board, depth - 1 - reduction, alpha, beta, 0, ply + 1);
                // If promising, re-search at full depth
                if (eval > alpha)
                {
                    eval = minimax(&next_board, depth - 1, alpha, beta, 0, ply + 1);
                }
            }
            else if (i == 0)
            {
                // Full window for the first (PV) move
                eval = minimax(&next_board, depth - 1, alpha, beta, 0, ply + 1);
            }
            else
            {
                // Null-window search for non-PV moves
                eval = minimax(&next_board, depth - 1, alpha, alpha + 1, 0, ply + 1);
                if (eval > alpha && eval < beta)
                {
                    // Re-search with full window only if it improves alpha
                    eval = minimax(&next_board, depth - 1, alpha, beta, 0, ply + 1);
                }
            }

            if (eval > max_eval)
            {
                max_eval = eval;
                best_move = legal_moves[i];
            }
            alpha = (alpha > eval) ? alpha : eval;
            if (beta <= alpha)
            {
                // Store killer move if it's not a capture
                if (!is_capture)
                {
                    store_killer(legal_moves[i], ply);
                    // Update history heuristic for quiet beta-cutoff move
                    if (ply < MAX_PLY)
                        history_heuristic[b->turn][legal_moves[i].from][legal_moves[i].to] += depth * depth;
                }
                break;
            }
        }

        // Store in transposition table
        int node_type = (max_eval <= original_alpha) ? TT_ALPHA : (max_eval >= beta) ? TT_BETA
                                                                                     : TT_EXACT;
        store_tt(b->hash, depth, max_eval, node_type, best_move);

        return max_eval;
    }
    else
    {
        int min_eval = INT_MAX;
        for (int i = 0; i < num_legal_moves; i++)
        {
            board next_board = *b;
            make_move(&next_board, &legal_moves[i]);

            int eval;
            int is_capture = ((1ULL << legal_moves[i].to) & opponent_pieces) != 0 || legal_moves[i].is_en_passant;
            int gives_check = is_in_check(&next_board);

            // Futility Pruning
            if (futility_pruning && !is_capture && !gives_check)
            {
                continue;
            }

            // LATE MOVE PRUNING (LMP)
            if (!in_check && depth <= 3 && i >= 8 && !is_capture && !gives_check)
            {
                continue;
            }

            // LATE MOVE REDUCTIONS (LMR)
            // Reduce search depth for moves after the first few, unless they're tactical
            int reduction = 0;
            if (depth >= 3 && i >= 4 && !in_check && !is_capture && !gives_check)
            {
                reduction = 1; // Reduce by 1 ply for quiet late moves
                if (i >= 8)
                    reduction = 2; // Reduce more for very late moves
            }

            // PVS with LMR for minimizing side
            if (reduction > 0)
            {
                eval = minimax(&next_board, depth - 1 - reduction, alpha, beta, 1, ply + 1);
                if (eval < beta)
                {
                    eval = minimax(&next_board, depth - 1, alpha, beta, 1, ply + 1);
                }
            }
            else if (i == 0)
            {
                eval = minimax(&next_board, depth - 1, alpha, beta, 1, ply + 1);
            }
            else
            {
                eval = minimax(&next_board, depth - 1, beta - 1, beta, 1, ply + 1);
                if (eval > alpha && eval < beta)
                {
                    eval = minimax(&next_board, depth - 1, alpha, beta, 1, ply + 1);
                }
            }

            if (eval < min_eval)
            {
                min_eval = eval;
                best_move = legal_moves[i];
            }
            beta = (beta < eval) ? beta : eval;
            if (beta <= alpha)
            {
                // Store killer move if it's not a capture
                if (!is_capture)
                {
                    store_killer(legal_moves[i], ply);
                    if (ply < MAX_PLY)
                        history_heuristic[b->turn][legal_moves[i].from][legal_moves[i].to] += depth * depth;
                }
                break;
            }
        }

        // Store in transposition table
        int node_type = (min_eval <= original_alpha) ? TT_ALPHA : (min_eval >= beta) ? TT_BETA
                                                                                     : TT_EXACT;
        store_tt(b->hash, depth, min_eval, node_type, best_move);

        return min_eval;
    }
}

Move find_best_move(board *b, int depth, int color, int *best_score)
{
    // Initialize transposition table if not already done
    if (transposition_table == NULL)
    {
        init_transposition_table();
        init_killer_moves(); // Only init killers once, with TT
    }

    // Reset search statistics for this move
    tt_hits = 0;
    nodes_searched = 0;

    Move best_move;
    int best_value = 0;

    Move legal_moves[256];
    int num_legal_moves = generate_legal_moves(b, legal_moves);

    // ITERATIVE DEEPENING: Search depth 1, 2, 3, ..., up to target depth
    // Each iteration improves move ordering for the next iteration
    for (int current_depth = 1; current_depth <= depth; current_depth++)
    {
        best_value = (color == 0) ? INT_MIN : INT_MAX;

        // Check TT for a hint about the best move from previous iteration
        Move tt_hint = {-1, -1};
        int tt_score;
        probe_tt(b->hash, 0, INT_MIN, INT_MAX, &tt_score, &tt_hint);

        // Sort moves - TT move from previous iteration goes first
        sort_moves(b, legal_moves, num_legal_moves, tt_hint, 0);

        for (int i = 0; i < num_legal_moves; i++)
        {
            board next_board = *b;
            make_move(&next_board, &legal_moves[i]);
            // After making move, evaluate from the new position's perspective
            // next_board.turn has flipped: if it's now white's turn (0), white maximizes (1)
            // if it's now black's turn (1), black minimizes (0)
            int move_value = minimax(&next_board, current_depth - 1, INT_MIN, INT_MAX, (next_board.turn == 0) ? 1 : 0, 1);

            if (color == 0)
            { // White (maximizing player)
                if (move_value > best_value)
                {
                    best_value = move_value;
                    best_move = legal_moves[i];
                }
            }
            else
            { // Black (minimizing player)
                if (move_value < best_value)
                {
                    best_value = move_value;
                    best_move = legal_moves[i];
                }
            }
        }

        // Store best move at this depth in TT for next iteration
        int node_type = TT_EXACT;
        store_tt(b->hash, current_depth, best_value, node_type, best_move);
    }

    *best_score = best_value;
    return best_move;
}