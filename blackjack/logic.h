/*
 * logic.h: Black Jack rules, no InkView.
 * 6 decks, dealer stands on soft 17, Black Jack pays 3:2,
 * double on the first two cards, one split, no insurance.
 */
#ifndef BJ_LOGIC_H
#define BJ_LOGIC_H

#define DECKS 6
#define SHOE (52 * DECKS)
#define MAXC 12

enum { ST_BET, ST_PLAY, ST_DONE };
enum { R_NONE, R_WIN, R_LOSE, R_PUSH, R_BJ };

typedef struct { int c[MAXC], n, bet, doubled, done, result, from_split; } Hand;

typedef struct {
    int shoe[SHOE], pos;
    unsigned rng;
    int bank, bet;
    int state;
    Hand dealer;
    Hand hand[2];
    int nhands, active;
    int hands_played, hands_won, best_bank, blackjacks;
} BJ;

int  bj_value(const Hand *h, int *soft);
int  bj_is_blackjack(const Hand *h);
void bj_init(BJ *g, unsigned seed);
int  bj_deal(BJ *g);                 /* start a round with g->bet; 0 if not possible */
int  bj_can_double(const BJ *g);
int  bj_can_split(const BJ *g);
void bj_hit(BJ *g);
void bj_stand(BJ *g);
void bj_double(BJ *g);
void bj_split(BJ *g);
int  bj_card_value(int card);

#endif
