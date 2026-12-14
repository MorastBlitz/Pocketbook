/*
 * logic.h: Klondike rules, independent of InkView (so it can be tested
 * on the build host).
 */
#ifndef SOLITAIRE_LOGIC_H
#define SOLITAIRE_LOGIC_H

#define NCARDS 52

/* card = suit * 13 + rank; suit 0 spades, 1 hearts, 2 diamonds, 3 clubs;
 * rank 0 = ace ... 12 = king */
#define SUIT(c) ((c) / 13)
#define RANK(c) ((c) % 13)
#define IS_RED(c) (SUIT(c) == 1 || SUIT(c) == 2)

typedef struct {
    int stock[NCARDS], ns;          /* top = stock[ns-1], all face down */
    int waste[NCARDS], nw;          /* top = waste[nw-1], face up */
    int found[4][13], nf[4];        /* foundation f holds suit f */
    int tab[7][NCARDS], nt[7];      /* tableau columns, top = last */
    int down[7];                    /* number of face-down cards in column */
    int draw3;                      /* 1 = draw three cards */
    int moves;
} Game;

/* Where a card is picked from / dropped to. */
enum { P_NONE, P_STOCK, P_WASTE, P_FOUND, P_TAB };
typedef struct { int type, n, idx; } Pos;   /* n = column/foundation, idx = card index */

void game_deal(Game *g, int draw3, unsigned seed);
int  game_won(const Game *g);

/* Draw from the stock (or recycle the waste). Returns 1 if anything changed. */
int  game_stock(Game *g);

/* Move the card(s) at src to dst (dst.type P_FOUND or P_TAB, dst.n set).
 * Returns 1 on success. Flips the newly exposed tableau card. */
int  game_move(Game *g, Pos src, Pos dst);

/* Best automatic destination for the card(s) at src: foundation first,
 * then a non-empty tableau column, then an empty one. Returns 1 and sets
 * *dst if a legal move exists. */
int  game_auto_target(const Game *g, Pos src, Pos *dst);

/* Move every card that can go to a foundation. Returns number moved. */
int  game_auto_found(Game *g);

/* Is src a legal thing to pick up? */
int  game_can_pick(const Game *g, Pos src);

#endif
