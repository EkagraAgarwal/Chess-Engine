#include <stdint.h>
#include "chess.h"
#include "helper.h"
#include "moves.h"

// Evaluation constants
#define PAWN_VALUE 100
#define KNIGHT_VALUE 320
#define BISHOP_VALUE 330
#define ROOK_VALUE 500
#define QUEEN_VALUE 900

// Piece-Square Tables (as a starting point, I will use the existing ones, but split into MG and EG)

// Pawn PSTs
const int pawn_pst_mg[64] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    50, 50, 50, 50, 50, 50, 50, 50,
    10, 10, 20, 30, 30, 20, 10, 10,
    5, 5, 10, 25, 25, 10, 5, 5,
    0, 0, 0, 20, 20, 0, 0, 0,
    5, -5, -10, 0, 0, -10, -5, 5,
    5, 10, 10, -20, -20, 10, 10, 5,
    0, 0, 0, 0, 0, 0, 0, 0};

const int pawn_pst_eg[64] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    80, 80, 80, 80, 80, 80, 80, 80,
    50, 50, 50, 50, 50, 50, 50, 50,
    30, 30, 30, 30, 30, 30, 30, 30,
    20, 20, 20, 20, 20, 20, 20, 20,
    10, 10, 10, 10, 10, 10, 10, 10,
    10, 10, 10, 10, 10, 10, 10, 10,
    0, 0, 0, 0, 0, 0, 0, 0};

// Knight PSTs
const int knight_pst_mg[64] = {
    -50, -40, -30, -30, -30, -30, -40, -50,
    -40, -20, 0, 0, 0, 0, -20, -40,
    -30, 0, 10, 15, 15, 10, 0, -30,
    -30, 5, 15, 20, 20, 15, 5, -30,
    -30, 0, 15, 20, 20, 15, 0, -30,
    -30, 5, 10, 15, 15, 10, 5, -30,
    -40, -20, 0, 5, 5, 0, -20, -40,
    -50, -40, -30, -30, -30, -30, -40, -50};

const int knight_pst_eg[64] = {
    -50, -40, -30, -30, -30, -30, -40, -50,
    -40, -20, 0, 5, 5, 0, -20, -40,
    -30, 0, 10, 15, 15, 10, 0, -30,
    -30, 5, 15, 20, 20, 15, 5, -30,
    -30, 0, 15, 20, 20, 15, 0, -30,
    -30, 5, 10, 15, 15, 10, 5, -30,
    -40, -20, 0, 0, 0, 0, -20, -40,
    -50, -40, -30, -30, -30, -30, -40, -50};

// Bishop PSTs
const int bishop_pst_mg[64] = {
    -20, -10, -10, -10, -10, -10, -10, -20,
    -10, 0, 0, 0, 0, 0, 0, -10,
    -10, 0, 5, 10, 10, 5, 0, -10,
    -10, 5, 5, 10, 10, 5, 5, -10,
    -10, 0, 10, 10, 10, 10, 0, -10,
    -10, 10, 10, 10, 10, 10, 10, -10,
    -10, 5, 0, 0, 0, 0, 5, -10,
    -20, -10, -10, -10, -10, -10, -10, -20};

const int bishop_pst_eg[64] = {
    -20, -10, -10, -10, -10, -10, -10, -20,
    -10, 0, 0, 0, 0, 0, 0, -10,
    -10, 0, 5, 10, 10, 5, 0, -10,
    -10, 5, 5, 10, 10, 5, 5, -10,
    -10, 0, 10, 10, 10, 10, 0, -10,
    -10, 10, 10, 10, 10, 10, 10, -10,
    -10, 5, 0, 0, 0, 0, 5, -10,
    -20, -10, -10, -10, -10, -10, -10, -20};

// Rook PSTs
const int rook_pst_mg[64] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    5, 10, 10, 10, 10, 10, 10, 5,
    -5, 0, 0, 0, 0, 0, 0, -5,
    -5, 0, 0, 0, 0, 0, 0, -5,
    -5, 0, 0, 0, 0, 0, 0, -5,
    -5, 0, 0, 0, 0, 0, 0, -5,
    -5, 0, 0, 0, 0, 0, 0, -5,
    0, 0, 0, 5, 5, 0, 0, 0};

const int rook_pst_eg[64] = {
    -10, -5, 0, 0, 0, 0, -5, -10,
    -10, -5, 0, 0, 0, 0, -5, -10,
    -10, -5, 0, 0, 0, 0, -5, -10,
    -10, -5, 0, 0, 0, 0, -5, -10,
    -10, -5, 0, 0, 0, 0, -5, -10,
    -10, -5, 0, 0, 0, 0, -5, -10,
    10, 10, 10, 10, 10, 10, 10, 10,
    10, 10, 10, 10, 10, 10, 10, 10};

// Queen PSTs
const int queen_pst_mg[64] = {
    -20, -10, -10, -5, -5, -10, -10, -20,
    -10, 0, 0, 0, 0, 0, 0, -10,
    -10, 0, 5, 5, 5, 5, 0, -10,
    -5, 0, 5, 5, 5, 5, 0, -5,
    0, 0, 5, 5, 5, 5, 0, -5,
    -10, 5, 5, 5, 5, 5, 0, -10,
    -10, 0, 5, 0, 0, 0, 0, -10,
    -20, -10, -10, -5, -5, -10, -10, -20};

const int queen_pst_eg[64] = {
    -20, -10, -10, -5, -5, -10, -10, -20,
    -10, 0, 0, 0, 0, 0, 0, -10,
    -10, 0, 5, 5, 5, 5, 0, -10,
    -5, 0, 5, 5, 5, 5, 0, -5,
    0, 0, 5, 5, 5, 5, 0, -5,
    -10, 5, 5, 5, 5, 5, 0, -10,
    -10, 0, 5, 0, 0, 0, 0, -10,
    -20, -10, -10, -5, -5, -10, -10, -20};

// King PSTs
const int king_pst_mg[64] = {
    -30, -40, -40, -50, -50, -40, -40, -30,
    -30, -40, -40, -50, -50, -40, -40, -30,
    -30, -40, -40, -50, -50, -40, -40, -30,
    -30, -40, -40, -50, -50, -40, -40, -30,
    -20, -30, -30, -40, -40, -30, -30, -20,
    -10, -20, -20, -20, -20, -20, -20, -10,
    20, 20, 0, 0, 0, 0, 20, 20,
    20, 30, 10, 0, 0, 10, 30, 20};

const int king_pst_eg[64] = {
    -50, -40, -30, -20, -20, -30, -40, -50,
    -30, -20, -10, 0, 0, -10, -20, -30,
    -30, -10, 20, 30, 30, 20, -10, -30,
    -30, -10, 30, 40, 40, 30, -10, -30,
    -30, -10, 30, 40, 40, 30, -10, -30,
    -30, -10, 20, 30, 30, 20, -10, -30,
    -30, -30, 0, 0, 0, 0, -30, -30,
    -50, -30, -30, -30, -30, -30, -30, -50};

// Helper to get piece score from PST
int get_pst_score(uint64_t piece_bb, const int pst[64], int color)
{
    int score = 0;
    while (piece_bb)
    {
        int square = __builtin_ctzll(piece_bb);
        score += (color == 0) ? pst[square] : pst[63 - square];
        piece_bb &= piece_bb - 1;
    }
    return score;
}

// Game phase calculation
#define MAX_GAME_PHASE 24
int calculate_game_phase(board *b)
{
    int phase = 0;
    phase += __builtin_popcountll(b->Wknights | b->Bknights) * 1;
    phase += __builtin_popcountll(b->Wbishops | b->Bbishops) * 1;
    phase += __builtin_popcountll(b->Wrooks | b->Brooks) * 2;
    phase += __builtin_popcountll(b->Wqueens | b->Bqueens) * 4;
    return (phase > MAX_GAME_PHASE) ? MAX_GAME_PHASE : phase;
}

int calculate_game_phase(board *b);
int evaluate_pawn_structure(uint64_t pawns, int color);
int evaluate_passed_pawns(uint64_t my_pawns, uint64_t opp_pawns, int color);
int evaluate_king_safety(board *b, int color);
int evaluate_mobility(board *b, int color);
int evaluate_bishop_pair(board *b, int color);
int evaluate_rooks(board *b, int color);
int evaluate_development(board *b, int color, int game_phase);
int evaluate_center_control(board *b, int color);
int evaluate_early_queen_penalty(board *b, int color, int game_phase);

int evaluate_board(board *b)
{
    int mg_score = 0;
    int eg_score = 0;

    // Calculate game phase first
    int game_phase = calculate_game_phase(b);

    // Material score
    mg_score += (__builtin_popcountll(b->Wpawns) - __builtin_popcountll(b->Bpawns)) * PAWN_VALUE;
    mg_score += (__builtin_popcountll(b->Wknights) - __builtin_popcountll(b->Bknights)) * KNIGHT_VALUE;
    mg_score += (__builtin_popcountll(b->Wbishops) - __builtin_popcountll(b->Bbishops)) * BISHOP_VALUE;
    mg_score += (__builtin_popcountll(b->Wrooks) - __builtin_popcountll(b->Brooks)) * ROOK_VALUE;
    mg_score += (__builtin_popcountll(b->Wqueens) - __builtin_popcountll(b->Bqueens)) * QUEEN_VALUE;

    eg_score = mg_score; // Material score is the same in MG and EG

    // PSQT score
    mg_score += get_pst_score(b->Wpawns, pawn_pst_mg, 0) - get_pst_score(b->Bpawns, pawn_pst_mg, 1);
    eg_score += get_pst_score(b->Wpawns, pawn_pst_eg, 0) - get_pst_score(b->Bpawns, pawn_pst_eg, 1);
    mg_score += get_pst_score(b->Wknights, knight_pst_mg, 0) - get_pst_score(b->Bknights, knight_pst_mg, 1);
    eg_score += get_pst_score(b->Wknights, knight_pst_eg, 0) - get_pst_score(b->Bknights, knight_pst_eg, 1);
    mg_score += get_pst_score(b->Wbishops, bishop_pst_mg, 0) - get_pst_score(b->Bbishops, bishop_pst_mg, 1);
    eg_score += get_pst_score(b->Wbishops, bishop_pst_eg, 0) - get_pst_score(b->Bbishops, bishop_pst_eg, 1);
    mg_score += get_pst_score(b->Wrooks, rook_pst_mg, 0) - get_pst_score(b->Brooks, rook_pst_mg, 1);
    eg_score += get_pst_score(b->Wrooks, rook_pst_eg, 0) - get_pst_score(b->Brooks, rook_pst_eg, 1);
    mg_score += get_pst_score(b->Wqueens, queen_pst_mg, 0) - get_pst_score(b->Bqueens, queen_pst_mg, 1);
    eg_score += get_pst_score(b->Wqueens, queen_pst_eg, 0) - get_pst_score(b->Bqueens, queen_pst_eg, 1);
    mg_score += get_pst_score(b->Wking, king_pst_mg, 0) - get_pst_score(b->Bking, king_pst_mg, 1);
    eg_score += get_pst_score(b->Wking, king_pst_eg, 0) - get_pst_score(b->Bking, king_pst_eg, 1);

    // Pawn structure
    int pawn_score = evaluate_pawn_structure(b->Wpawns, 0) - evaluate_pawn_structure(b->Bpawns, 1);
    mg_score += pawn_score;
    eg_score += pawn_score;

    // Passed pawns
    mg_score += evaluate_passed_pawns(b->Wpawns, b->Bpawns, 0) - evaluate_passed_pawns(b->Bpawns, b->Wpawns, 1);
    eg_score += (evaluate_passed_pawns(b->Wpawns, b->Bpawns, 0) - evaluate_passed_pawns(b->Bpawns, b->Wpawns, 1)) * 2; // Passed pawns are more valuable in the endgame

    // King safety
    mg_score += evaluate_king_safety(b, 0) - evaluate_king_safety(b, 1);
    // In the endgame, king activity is more important, which is handled by the king PST.

    // Mobility
    mg_score += evaluate_mobility(b, 0) - evaluate_mobility(b, 1);
    eg_score += evaluate_mobility(b, 0) - evaluate_mobility(b, 1);

    // Bishop pair
    mg_score += evaluate_bishop_pair(b, 0) - evaluate_bishop_pair(b, 1);
    eg_score += evaluate_bishop_pair(b, 0) - evaluate_bishop_pair(b, 1);

    // Rooks on open files
    mg_score += evaluate_rooks(b, 0) - evaluate_rooks(b, 1);
    eg_score += evaluate_rooks(b, 0) - evaluate_rooks(b, 1);

    // Early game specific evaluations (only in opening/early middlegame)
    // game_phase is HIGH (near 24) in opening, LOW (near 0) in endgame
    if (game_phase >= MAX_GAME_PHASE / 2)
    {
        // Development bonus/penalty
        mg_score += evaluate_development(b, 0, game_phase) - evaluate_development(b, 1, game_phase);

        // Center control
        mg_score += evaluate_center_control(b, 0) - evaluate_center_control(b, 1);

        // Early queen move penalty
        mg_score += evaluate_early_queen_penalty(b, 0, game_phase) - evaluate_early_queen_penalty(b, 1, game_phase);
    } // Interpolate based on game phase
    int final_score = (mg_score * game_phase + eg_score * (MAX_GAME_PHASE - game_phase)) / MAX_GAME_PHASE;

    return final_score;
} // Pawn structure evaluation
#define ISOLATED_PAWN_PENALTY -10
#define DOUBLED_PAWN_PENALTY -10

int evaluate_pawn_structure(uint64_t pawns, int color)
{
    int score = 0;
    // Doubled pawns
    for (int i = 0; i < 8; i++)
    {
        int count = __builtin_popcountll(pawns & (0x0101010101010101ULL << i));
        if (count > 1)
        {
            score += DOUBLED_PAWN_PENALTY * (count - 1);
        }
    }
    // Isolated pawns
    for (int i = 0; i < 8; i++)
    {
        if (pawns & (0x0101010101010101ULL << i))
        {
            uint64_t adjacent_files = 0;
            if (i > 0)
                adjacent_files |= (0x0101010101010101ULL << (i - 1));
            if (i < 7)
                adjacent_files |= (0x0101010101010101ULL << (i + 1));
            if ((pawns & adjacent_files) == 0)
            {
                score += ISOLATED_PAWN_PENALTY;
            }
        }
    }
    return score;
}

// Passed pawn evaluation
#define PASSED_PAWN_BONUS 20
int evaluate_passed_pawns(uint64_t my_pawns, uint64_t opp_pawns, int color)
{
    int score = 0;
    uint64_t temp_pawns = my_pawns;
    while (temp_pawns)
    {
        int square = __builtin_ctzll(temp_pawns);
        int rank = square / 8;
        int file = square % 8;
        uint64_t ahead_mask = 0;
        if (color == 0)
        { // White
            for (int r = rank + 1; r < 8; r++)
                ahead_mask |= (0xFFULL << (r * 8));
        }
        else
        { // Black
            for (int r = rank - 1; r >= 0; r--)
                ahead_mask |= (0xFFULL << (r * 8));
        }
        uint64_t blocking_files = (0x0101010101010101ULL << file);
        if (file > 0)
            blocking_files |= (0x0101010101010101ULL << (file - 1));
        if (file < 7)
            blocking_files |= (0x0101010101010101ULL << (file + 1));

        if ((opp_pawns & blocking_files & ahead_mask) == 0)
        {
            score += PASSED_PAWN_BONUS * ((color == 0) ? rank : (7 - rank));
        }
        temp_pawns &= temp_pawns - 1;
    }
    return score;
}

// King safety evaluation
#define KING_ATTACK_WEIGHT 2
#define KING_SHIELD_BONUS 5
int evaluate_king_safety(board *b, int color)
{
    int score = 0;
    uint64_t king_bb = (color == 0) ? b->Wking : b->Bking;
    int king_sq = __builtin_ctzll(king_bb);

    // Attacks on king zone
    uint64_t king_zone = king_attacks(king_sq);
    uint64_t temp_zone = king_zone;
    while (temp_zone)
    {
        int sq = __builtin_ctzll(temp_zone);
        if (is_square_attacked(b, sq, !color))
        {
            score -= KING_ATTACK_WEIGHT;
        }
        temp_zone &= temp_zone - 1;
    }

    // Pawn shield
    uint64_t pawns = (color == 0) ? b->Wpawns : b->Bpawns;
    score += __builtin_popcountll(pawns & king_zone) * KING_SHIELD_BONUS;

    return score;
}

// Mobility evaluation
#define MOBILITY_BONUS 1
int evaluate_mobility(board *b, int color)
{
    int score = 0;
    Move moves[256];
    int num_moves = generate_legal_moves(b, moves);
    if (b->turn == color)
    {
        score += num_moves * MOBILITY_BONUS;
    }
    return score;
}

// Bishop pair bonus
#define BISHOP_PAIR_BONUS 50
int evaluate_bishop_pair(board *b, int color)
{
    if (color == 0)
    {
        if (__builtin_popcountll(b->Wbishops) >= 2)
            return BISHOP_PAIR_BONUS;
    }
    else
    {
        if (__builtin_popcountll(b->Bbishops) >= 2)
            return BISHOP_PAIR_BONUS;
    }
    return 0;
}

// Rooks on open files
#define ROOK_OPEN_FILE_BONUS 10
#define ROOK_SEMI_OPEN_FILE_BONUS 5
int evaluate_rooks(board *b, int color)
{
    int score = 0;
    uint64_t rooks = (color == 0) ? b->Wrooks : b->Brooks;
    uint64_t my_pawns = (color == 0) ? b->Wpawns : b->Bpawns;
    uint64_t opp_pawns = (color == 0) ? b->Bpawns : b->Wpawns;
    while (rooks)
    {
        int sq = __builtin_ctzll(rooks);
        int file = sq % 8;
        uint64_t file_mask = 0x0101010101010101ULL << file;
        if ((my_pawns & file_mask) == 0)
        {
            if ((opp_pawns & file_mask) == 0)
            {
                score += ROOK_OPEN_FILE_BONUS;
            }
            else
            {
                score += ROOK_SEMI_OPEN_FILE_BONUS;
            }
        }
        rooks &= rooks - 1;
    }
    return score;
}

// Development evaluation - encourage getting pieces off starting squares
#define CASTLED_BONUS 60
#define KNIGHT_DEVELOPED_BONUS 15
#define BISHOP_DEVELOPED_BONUS 15
#define UNDEVELOPED_PENALTY -20

int evaluate_development(board *b, int color, int game_phase)
{
    int score = 0;

    // Castling bonus (very important in early game)
    if (color == 0)
    {
        // White has castled if king is on G1 or C1
        uint64_t king = b->Wking;
        if (king & (1ULL << G1))
        { // Kingside castle
            score += CASTLED_BONUS;
        }
        else if (king & (1ULL << C1))
        { // Queenside castle
            score += CASTLED_BONUS;
        }
        else
        {
            // Penalty for not castling when castling rights are lost
            if ((b->castle_rights & 0x3) == 0)
            { // Lost both castling rights without castling
                score += UNDEVELOPED_PENALTY;
            }
        }
    }
    else
    {
        // Black has castled if king is on G8 or C8
        uint64_t king = b->Bking;
        if (king & (1ULL << G8))
        { // Kingside castle
            score += CASTLED_BONUS;
        }
        else if (king & (1ULL << C8))
        { // Queenside castle
            score += CASTLED_BONUS;
        }
        else
        {
            // Penalty for not castling when castling rights are lost
            if ((b->castle_rights & 0xC) == 0)
            { // Lost both castling rights without castling
                score += UNDEVELOPED_PENALTY;
            }
        }
    }

    // Knights developed (not on starting squares)
    if (color == 0)
    {
        uint64_t knights = b->Wknights;
        uint64_t starting_squares = (1ULL << B1) | (1ULL << G1);
        if ((knights & starting_squares) != knights)
        {
            // At least one knight developed
            score += KNIGHT_DEVELOPED_BONUS * __builtin_popcountll(knights & ~starting_squares);
        }
    }
    else
    {
        uint64_t knights = b->Bknights;
        uint64_t starting_squares = (1ULL << B8) | (1ULL << G8);
        if ((knights & starting_squares) != knights)
        {
            score += KNIGHT_DEVELOPED_BONUS * __builtin_popcountll(knights & ~starting_squares);
        }
    }

    // Bishops developed (not on starting squares)
    if (color == 0)
    {
        uint64_t bishops = b->Wbishops;
        uint64_t starting_squares = (1ULL << C1) | (1ULL << F1);
        if ((bishops & starting_squares) != bishops)
        {
            score += BISHOP_DEVELOPED_BONUS * __builtin_popcountll(bishops & ~starting_squares);
        }
    }
    else
    {
        uint64_t bishops = b->Bbishops;
        uint64_t starting_squares = (1ULL << C8) | (1ULL << F8);
        if ((bishops & starting_squares) != bishops)
        {
            score += BISHOP_DEVELOPED_BONUS * __builtin_popcountll(bishops & ~starting_squares);
        }
    }

    return score;
}

// Center control evaluation - reward controlling e4, d4, e5, d5
#define CENTER_PAWN_BONUS 25
#define CENTER_CONTROL_BONUS 5

int evaluate_center_control(board *b, int color)
{
    int score = 0;

    // Center squares: d4, e4, d5, e5
    uint64_t center_squares = (1ULL << D4) | (1ULL << E4) | (1ULL << D5) | (1ULL << E5);

    // Bonus for pawns in center
    uint64_t pawns = (color == 0) ? b->Wpawns : b->Bpawns;
    score += __builtin_popcountll(pawns & center_squares) * CENTER_PAWN_BONUS;

    // Bonus for pieces controlling center
    // Check knights
    uint64_t knights = (color == 0) ? b->Wknights : b->Bknights;
    uint64_t temp_knights = knights;
    while (temp_knights)
    {
        int sq = __builtin_ctzll(temp_knights);
        uint64_t attacks = knight_attacks(sq);
        score += __builtin_popcountll(attacks & center_squares) * CENTER_CONTROL_BONUS;
        temp_knights &= temp_knights - 1;
    }

    // Check bishops
    uint64_t bishops = (color == 0) ? b->Wbishops : b->Bbishops;
    uint64_t all_pieces = b->Wpawns | b->Wknights | b->Wbishops | b->Wrooks | b->Wqueens | b->Wking |
                          b->Bpawns | b->Bknights | b->Bbishops | b->Brooks | b->Bqueens | b->Bking;
    uint64_t temp_bishops = bishops;
    while (temp_bishops)
    {
        int sq = __builtin_ctzll(temp_bishops);
        uint64_t attacks = bishop_attacks(sq, all_pieces);
        score += __builtin_popcountll(attacks & center_squares) * CENTER_CONTROL_BONUS;
        temp_bishops &= temp_bishops - 1;
    }

    return score;
}

// Early queen move penalty - discourage moving queen before developing minor pieces
#define EARLY_QUEEN_PENALTY -30

int evaluate_early_queen_penalty(board *b, int color, int game_phase)
{
    int score = 0;

    // Only apply in early game (when game_phase is high, meaning many pieces on board)
    // game_phase is HIGH (near 24) in opening, decreases to 0 in endgame
    if (game_phase < 16)
        return 0; // Already in middlegame/endgame, don't penalize

    if (color == 0)
    {
        uint64_t queen = b->Wqueens;
        uint64_t starting_square = (1ULL << D1);

        // If queen has moved from starting position
        if (queen && !(queen & starting_square))
        {
            // Check if minor pieces are still on starting squares
            uint64_t knights = b->Wknights;
            uint64_t bishops = b->Wbishops;
            uint64_t knight_start = (1ULL << B1) | (1ULL << G1);
            uint64_t bishop_start = (1ULL << C1) | (1ULL << F1);

            int undeveloped_pieces = __builtin_popcountll(knights & knight_start) +
                                     __builtin_popcountll(bishops & bishop_start);

            // Apply penalty for each undeveloped piece
            score += EARLY_QUEEN_PENALTY * undeveloped_pieces;
        }
    }
    else
    {
        uint64_t queen = b->Bqueens;
        uint64_t starting_square = (1ULL << D8);

        // If queen has moved from starting position
        if (queen && !(queen & starting_square))
        {
            // Check if minor pieces are still on starting squares
            uint64_t knights = b->Bknights;
            uint64_t bishops = b->Bbishops;
            uint64_t knight_start = (1ULL << B8) | (1ULL << G8);
            uint64_t bishop_start = (1ULL << C8) | (1ULL << F8);

            int undeveloped_pieces = __builtin_popcountll(knights & knight_start) +
                                     __builtin_popcountll(bishops & bishop_start);

            // Apply penalty for each undeveloped piece
            score += EARLY_QUEEN_PENALTY * undeveloped_pieces;
        }
    }

    return score;
}
