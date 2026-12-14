#include <string.h>
#include "logic.h"

static unsigned rnd(BJ *g)
{
    unsigned x = g->rng ? g->rng : 1;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return g->rng = x;
}

static void shuffle(BJ *g)
{
    int i;
    for (i = 0; i < SHOE; i++) g->shoe[i] = i % 52;
    for (i = SHOE - 1; i > 0; i--) {
        int j = (int)(rnd(g) % (unsigned)(i + 1)), t = g->shoe[i];
        g->shoe[i] = g->shoe[j]; g->shoe[j] = t;
    }
    g->pos = 0;
}

static int draw(BJ *g) { return g->shoe[g->pos++]; }

int bj_card_value(int card)
{
    int r = card % 13;
    if (r == 0) return 11;
    if (r >= 9) return 10;
    return r + 1;
}

int bj_value(const Hand *h, int *soft)
{
    int i, v = 0, aces = 0;
    for (i = 0; i < h->n; i++) {
        int cv = bj_card_value(h->c[i]);
        if (cv == 11) aces++;
        v += cv;
    }
    while (v > 21 && aces > 0) { v -= 10; aces--; }
    if (soft) *soft = aces > 0;
    return v;
}

int bj_is_blackjack(const Hand *h)
{
    return h->n == 2 && !h->from_split && bj_value(h, NULL) == 21;
}

void bj_init(BJ *g, unsigned seed)
{
    memset(g, 0, sizeof *g);
    g->rng = seed ? seed : 1;
    shuffle(g);
    g->bank = 1000;
    g->best_bank = 1000;
    g->bet = 50;
    g->state = ST_BET;
}

static void settle(BJ *g)
{
    int i, dv = bj_value(&g->dealer, NULL), dbj = bj_is_blackjack(&g->dealer);
    int any_won = 0;
    for (i = 0; i < g->nhands; i++) {
        Hand *h = &g->hand[i];
        int pv = bj_value(h, NULL);
        if (pv > 21) h->result = R_LOSE;
        else if (bj_is_blackjack(h) && !dbj) h->result = R_BJ;
        else if (dbj && !bj_is_blackjack(h)) h->result = R_LOSE;
        else if (dv > 21 || pv > dv) h->result = R_WIN;
        else if (pv == dv) h->result = R_PUSH;
        else h->result = R_LOSE;
        switch (h->result) {
          case R_BJ: g->bank += h->bet + h->bet * 3 / 2; g->blackjacks++; any_won = 1; break;
          case R_WIN: g->bank += 2 * h->bet; any_won = 1; break;
          case R_PUSH: g->bank += h->bet; break;
        }
    }
    g->hands_played++;
    if (any_won) g->hands_won++;
    if (g->bank > g->best_bank) g->best_bank = g->bank;
    g->state = ST_DONE;
}

static void dealer_play(BJ *g)
{
    int i, all_bust = 1;
    for (i = 0; i < g->nhands; i++) if (bj_value(&g->hand[i], NULL) <= 21) all_bust = 0;
    if (!all_bust)
        while (bj_value(&g->dealer, NULL) < 17) g->dealer.c[g->dealer.n++] = draw(g);
    settle(g);
}

static void next_hand(BJ *g)
{
    while (g->active < g->nhands && g->hand[g->active].done) g->active++;
    if (g->active >= g->nhands) dealer_play(g);
}

int bj_deal(BJ *g)
{
    if (g->bet <= 0 || g->bet > g->bank) return 0;
    if (g->pos > SHOE * 3 / 4) shuffle(g);
    memset(&g->dealer, 0, sizeof g->dealer);
    memset(g->hand, 0, sizeof g->hand);
    g->nhands = 1;
    g->active = 0;
    g->bank -= g->bet;
    g->hand[0].bet = g->bet;
    g->hand[0].c[g->hand[0].n++] = draw(g);
    g->dealer.c[g->dealer.n++] = draw(g);
    g->hand[0].c[g->hand[0].n++] = draw(g);
    g->dealer.c[g->dealer.n++] = draw(g);
    g->state = ST_PLAY;
    /* natural Black Jack on either side ends the round at once */
    if (bj_is_blackjack(&g->dealer) || bj_is_blackjack(&g->hand[0])) {
        g->hand[0].done = 1;
        settle(g);
    }
    return 1;
}

int bj_can_double(const BJ *g)
{
    const Hand *h = &g->hand[g->active];
    return g->state == ST_PLAY && h->n == 2 && g->bank >= h->bet;
}

int bj_can_split(const BJ *g)
{
    const Hand *h = &g->hand[0];
    return g->state == ST_PLAY && g->nhands == 1 && h->n == 2 &&
           bj_card_value(h->c[0]) == bj_card_value(h->c[1]) && g->bank >= h->bet;
}

void bj_hit(BJ *g)
{
    Hand *h;
    if (g->state != ST_PLAY) return;
    h = &g->hand[g->active];
    if (h->n < MAXC) h->c[h->n++] = draw(g);
    if (bj_value(h, NULL) >= 21) { h->done = 1; next_hand(g); }
}

void bj_stand(BJ *g)
{
    if (g->state != ST_PLAY) return;
    g->hand[g->active].done = 1;
    next_hand(g);
}

void bj_double(BJ *g)
{
    Hand *h;
    if (!bj_can_double(g)) return;
    h = &g->hand[g->active];
    g->bank -= h->bet;
    h->bet *= 2;
    h->doubled = 1;
    h->c[h->n++] = draw(g);
    h->done = 1;
    next_hand(g);
}

void bj_split(BJ *g)
{
    Hand *a = &g->hand[0], *b = &g->hand[1];
    int split_aces;
    if (!bj_can_split(g)) return;
    split_aces = (a->c[0] % 13 == 0);
    g->bank -= a->bet;
    memset(b, 0, sizeof *b);
    b->bet = a->bet;
    b->c[0] = a->c[1];
    b->n = 1;
    a->n = 1;
    a->from_split = b->from_split = 1;
    a->c[a->n++] = draw(g);
    b->c[b->n++] = draw(g);
    g->nhands = 2;
    g->active = 0;
    if (split_aces) {                /* split aces get one card each */
        a->done = b->done = 1;
        next_hand(g);
        return;
    }
    if (bj_value(a, NULL) == 21) { a->done = 1; next_hand(g); }
}
