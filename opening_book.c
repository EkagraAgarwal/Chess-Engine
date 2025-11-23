// Runtime-built opening book based on move-line sequences.
// We derive position hashes using the engine's current Zobrist implementation,
// so it remains in sync even if Zobrist keys change.

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "opening_book.h"
#include "helper.h"
#include "moves.h"
#include "board.h"

typedef struct
{
    uint64_t hash; // Position hash
    Move move;     // Book move from this position
} BookEntry;

// A small set of popular lines (coordinate notation)
// Each line is from the starting position; we build all prefixes.
static const char *const italian_game[] = {"e2e4", "e7e5", "g1f3", "b8c6", "f1c4", "f8c5", "c2c3", "g8f6", NULL};
static const char *const ruy_lopez[] = {"e2e4", "e7e5", "g1f3", "b8c6", "f1b5", "a7a6", "b5a4", "g8f6", "e1g1", NULL};
static const char *const sicilian_najdorf[] = {"e2e4", "c7c5", "g1f3", "d7d6", "d2d4", "c5d4", "f3d4", "g8f6", "b1c3", "a7a6", NULL};
static const char *const sicilian_dragon[] = {"e2e4", "c7c5", "g1f3", "d7d6", "d2d4", "c5d4", "f3d4", "g8f6", "b1c3", "g7g6", NULL};
static const char *const queens_gambit_declined[] = {"d2d4", "d7d5", "c2c4", "e7e6", "b1c3", "g8f6", "c1g5", "f8e7", NULL};
static const char *const queens_gambit_accepted[] = {"d2d4", "d7d5", "c2c4", "d5c4", "g1f3", "g8f6", "e2e3", NULL};
static const char *const king_indian_defense[] = {"d2d4", "g8f6", "c2c4", "g7g6", "b1c3", "f8g7", "e2e4", "d7d6", NULL};
static const char *const english_opening[] = {"c2c4", "e7e5", "b1c3", "g8f6", "g1f3", "b8c6", NULL};
static const char *const french_defense[] = {"e2e4", "e7e6", "d2d4", "d7d5", "b1c3", "g8f6", NULL};
static const char *const caro_kann[] = {"e2e4", "c7c6", "d2d4", "d7d5", "b1c3", "d5e4", "c3e4", "c8f5", NULL};
static const char *const scandinavian[] = {"e2e4", "d7d5", "e4d5", "d8d5", "b1c3", "d5a5", NULL};
static const char *const pirc_defense[] = {"e2e4", "d7d6", "d2d4", "g8f6", "b1c3", "g7g6", NULL};
static const char *const nimzo_indian[] = {"d2d4", "g8f6", "c2c4", "e7e6", "b1c3", "f8b4", "e2e3", "O-O", NULL};
static const char *const queens_indian[] = {"d2d4", "g8f6", "c2c4", "e7e6", "g1f3", "b7b6", "g2g3", "c8b7", NULL};
static const char *const grunfeld[] = {"d2d4", "g8f6", "c2c4", "g7g6", "b1c3", "d7d5", "c4d5", "f6d5", "e2e4", "d5c3", "b2c3", "f8g7", NULL};
static const char *const slav_defense[] = {"d2d4", "d7d5", "c2c4", "c7c6", "g1f3", "g8f6", "b1c3", "d5c4", NULL};
static const char *const semi_slav[] = {"d2d4", "d7d5", "c2c4", "c7c6", "g1f3", "g8f6", "b1c3", "e7e6", NULL};
static const char *const catalan[] = {"d2d4", "g8f6", "c2c4", "e7e6", "g1f3", "d7d5", "g2g3", "f8e7", "f1g2", "O-O", NULL};
static const char *const london_system[] = {"d2d4", "d7d5", "g1f3", "g8f6", "c1f4", "c7c5", "e2e3", "b8c6", NULL};
static const char *const reti_opening[] = {"g1f3", "d7d5", "c2c4", "d5c4", "e2e3", "g8f6", "f1c4", NULL};
static const char *const kings_gambit[] = {"e2e4", "e7e5", "f2f4", "e5f4", "g1f3", "g7g5", NULL};
static const char *const vienna_game[] = {"e2e4", "e7e5", "b1c3", "g8f6", "f2f4", "d7d5", NULL};
static const char *const scotch_game[] = {"e2e4", "e7e5", "g1f3", "b8c6", "d2d4", "e5d4", "f3d4", "g8f6", NULL};
static const char *const philidor_defense[] = {"e2e4", "e7e5", "g1f3", "d7d6", "d2d4", "e5d4", "f3d4", "g8f6", "b1c3", NULL};
static const char *const petrov_defense[] = {"e2e4", "e7e5", "g1f3", "g8f6", "f3e5", "d7d6", "e5f3", "f6e4", "d2d4", NULL};

static const char *const *const book_lines[] = {
    italian_game, ruy_lopez, sicilian_najdorf, sicilian_dragon,
    queens_gambit_declined, queens_gambit_accepted, king_indian_defense,
    english_opening, french_defense, caro_kann, scandinavian, pirc_defense,
    nimzo_indian, queens_indian, grunfeld, slav_defense, semi_slav,
    catalan, london_system, reti_opening, kings_gambit, vienna_game,
    scotch_game, philidor_defense, petrov_defense, NULL};

// Storage for built entries
static BookEntry book_entries[4096];
static int book_size = 0;
static int book_built = 0;

// Helper: parse coordinate like "e2" to square index 0..63
static int sq_from2(const char *s)
{
    if (!s || s[0] < 'a' || s[0] > 'h' || s[1] < '1' || s[1] > '8')
        return -1;
    return (s[0] - 'a') + (s[1] - '1') * 8;
}

// Helper: given board and a coordinate move like "e2e4", find the fully-specified legal move
static int find_legal_move(board *b, const char *mv, Move *out)
{
    int from = sq_from2(mv);
    int to = sq_from2(mv + 2);
    if (from < 0 || to < 0)
        return 0;

    Move legal[256];
    int n = generate_legal_moves(b, legal);
    for (int i = 0; i < n; ++i)
    {
        if (legal[i].from == from && legal[i].to == to)
        {
            *out = legal[i]; // includes flags (EP, castle, promo)
            return 1;
        }
    }
    return 0;
}

// Insert mapping if not already present
static void add_entry(uint64_t hash, const Move *m)
{
    for (int i = 0; i < book_size; ++i)
    {
        if (book_entries[i].hash == hash && book_entries[i].move.from == m->from && book_entries[i].move.to == m->to)
            return; // duplicate
    }
    if (book_size < (int)(sizeof(book_entries) / sizeof(book_entries[0])))
    {
        book_entries[book_size].hash = hash;
        book_entries[book_size].move = *m;
        book_size++;
    }
}

static void build_book_once()
{
    if (book_built)
        return;
    book_built = 1;

    // Seed random number generator with current time for variety
    srand(time(NULL));

    for (int li = 0; book_lines[li] != NULL; ++li)
    {
        const char *const *line = book_lines[li];

        board b;
        init_board(&b); // start position; assumes init_zobrist called in main

        for (int mi = 0; line[mi] != NULL; ++mi)
        {
            // Map current position -> next move
            Move m;
            if (!find_legal_move(&b, line[mi], &m))
            {
                break; // this line invalid under current rules; skip remainder
            }

            add_entry(b.hash, &m);

            // Play move to advance position for next prefix
            make_move(&b, &m);
        }
    }
}

// Get opening book move; return 1 if found
int get_book_move(board *b, Move *book_move)
{
    if (!book_built)
        build_book_once();

    uint64_t h = b->hash;

    // Collect all candidate moves for this position
    int idxs[16];
    int cnt = 0;
    for (int i = 0; i < book_size && cnt < 16; ++i)
    {
        if (book_entries[i].hash == h)
        {
            idxs[cnt++] = i;
        }
    }
    if (cnt == 0)
        return 0;

    // Choose one at random (uniform). Could weight later by line popularity.
    int pick = idxs[rand() % cnt];
    *book_move = book_entries[pick].move;
    return 1;
}
