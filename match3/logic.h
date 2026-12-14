/*
 * logic.h: match-3 rules, independent of InkView (testable on the host).
 *
 * Board of BW x BH cells. Each cell holds a gem type (0..ntypes-1) and an
 * optional special:
 *   SP_ROW   - clears its whole row when it is cleared   (made by 4 in a row, horizontal)
 *   SP_COL   - clears its whole column                   (made by 4 in a row, vertical)
 *   SP_BOMB  - clears the 3x3 area around it             (made by an L or T shape)
 *   SP_STAR  - colour bomb, no type; swapping it with a
 *              gem clears every gem of that type          (made by 5 in a row)
 */
#ifndef MATCH3_LOGIC_H
#define MATCH3_LOGIC_H

#define BW 8
#define BH 9
#define MAXTYPES 6

enum { SP_NONE, SP_ROW, SP_COL, SP_BOMB, SP_STAR };

typedef struct {
    signed char t;      /* gem type, -1 = empty (or SP_STAR) */
    signed char s;      /* special */
} Cell;

typedef struct {
    Cell c[BH][BW];
    int ntypes;
    int level;
    int score;
    int target;
    int moves_left;
    int moves_total;
    unsigned rng;
    /* internal: state of the swap being resolved */
    int pending, swx[2], swy[2];
    unsigned char force[BH][BW];
} Game;

typedef unsigned char Mask[BH][BW];

void lg_start_level(Game *g, int level, unsigned seed);

int  lg_adjacent(int x1, int y1, int x2, int y2);

/*
 * Attempt to swap two adjacent cells. Returns 0 if the swap does not
 * produce anything (board unchanged). Otherwise the cells are swapped,
 * a move is used, and the caller then runs lg_phase() with first=1
 * until it returns 0, calling lg_gravity() after every phase.
 */
int  lg_swap(Game *g, int x1, int y1, int x2, int y2);

/*
 * One clearing phase. Marks the cleared cells in *cleared, applies score
 * and creates specials. Returns number of cells cleared (0 = stable).
 * cascade starts at 1 and should be incremented by the caller.
 */
int  lg_phase(Game *g, int cascade, Mask cleared);

/* Drop gems down and fill the holes from the top. */
void lg_gravity(Game *g);

/* Is there at least one productive move? If so and hint != NULL, store it. */
int  lg_find_move(const Game *g, int hint[4]);

/* Shuffle the gems until there are no ready matches and a move exists. */
void lg_shuffle(Game *g);

int  lg_level_won(const Game *g);
int  lg_level_lost(const Game *g);
int  lg_stars(const Game *g);

#endif
