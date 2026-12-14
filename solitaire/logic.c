#include <string.h>
#include "logic.h"

static unsigned rng_state;
static unsigned rng(void)
{
    /* xorshift32 */
    unsigned x = rng_state;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return rng_state = x;
}

void game_deal(Game *g, int draw3, unsigned seed)
{
    int deck[NCARDS], i, c, k = 0;
    memset(g, 0, sizeof *g);
    g->draw3 = draw3;
    rng_state = seed ? seed : 0x9e3779b9u;
    for (i = 0; i < NCARDS; i++) deck[i] = i;
    for (i = NCARDS - 1; i > 0; i--) {
        int j = rng() % (i + 1), t = deck[i];
        deck[i] = deck[j]; deck[j] = t;
    }
    for (c = 0; c < 7; c++) {
        for (i = 0; i <= c; i++) g->tab[c][i] = deck[k++];
        g->nt[c] = c + 1;
        g->down[c] = c;
    }
    while (k < NCARDS) g->stock[g->ns++] = deck[k++];
}

int game_won(const Game *g)
{
    int f;
    for (f = 0; f < 4; f++) if (g->nf[f] != 13) return 0;
    return 1;
}

int game_stock(Game *g)
{
    if (g->ns > 0) {
        int n = g->draw3 ? 3 : 1;
        while (n-- > 0 && g->ns > 0)
            g->waste[g->nw++] = g->stock[--g->ns];
        g->moves++;
        return 1;
    }
    if (g->nw > 0) {
        while (g->nw > 0) g->stock[g->ns++] = g->waste[--g->nw];
        g->moves++;
        return 1;
    }
    return 0;
}

/* card at src (the bottom card of the moved stack), or -1 */
static int src_card(const Game *g, Pos s)
{
    switch (s.type) {
      case P_WASTE: return g->nw ? g->waste[g->nw - 1] : -1;
      case P_FOUND: return g->nf[s.n] ? g->found[s.n][g->nf[s.n] - 1] : -1;
      case P_TAB:
        if (s.idx < g->down[s.n] || s.idx >= g->nt[s.n]) return -1;
        return g->tab[s.n][s.idx];
    }
    return -1;
}

static int src_count(const Game *g, Pos s)
{
    return s.type == P_TAB ? g->nt[s.n] - s.idx : 1;
}

int game_can_pick(const Game *g, Pos s)
{
    return src_card(g, s) >= 0;
}

static int legal(const Game *g, Pos s, Pos d)
{
    int c = src_card(g, s), cnt;
    if (c < 0) return 0;
    cnt = src_count(g, s);
    if (d.type == P_FOUND) {
        if (cnt != 1 || s.type == P_FOUND) return 0;
        return SUIT(c) == d.n && RANK(c) == g->nf[d.n];
    }
    if (d.type == P_TAB) {
        if (s.type == P_TAB && s.n == d.n) return 0;
        if (g->nt[d.n] == 0) return RANK(c) == 12;
        {
            int t = g->tab[d.n][g->nt[d.n] - 1];
            return IS_RED(t) != IS_RED(c) && RANK(t) == RANK(c) + 1;
        }
    }
    return 0;
}

int game_move(Game *g, Pos s, Pos d)
{
    int i, cnt, buf[NCARDS];
    if (!legal(g, s, d)) return 0;
    cnt = src_count(g, s);
    /* take */
    switch (s.type) {
      case P_WASTE: buf[0] = g->waste[--g->nw]; break;
      case P_FOUND: buf[0] = g->found[s.n][--g->nf[s.n]]; break;
      case P_TAB:
        for (i = 0; i < cnt; i++) buf[i] = g->tab[s.n][s.idx + i];
        g->nt[s.n] = s.idx;
        if (g->nt[s.n] > 0 && g->down[s.n] >= g->nt[s.n])
            g->down[s.n] = g->nt[s.n] - 1;          /* flip new top */
        break;
    }
    /* put */
    if (d.type == P_FOUND) {
        g->found[d.n][g->nf[d.n]++] = buf[0];
    } else {
        for (i = 0; i < cnt; i++) g->tab[d.n][g->nt[d.n]++] = buf[i];
    }
    g->moves++;
    return 1;
}

int game_auto_target(const Game *g, Pos s, Pos *d)
{
    Pos t;
    int pass;
    t.idx = 0;
    t.type = P_FOUND;
    for (t.n = 0; t.n < 4; t.n++)
        if (legal(g, s, t)) { *d = t; return 1; }
    t.type = P_TAB;
    for (pass = 0; pass < 2; pass++) {
        int k;
        for (k = 0; k < 7; k++) {
            /* search columns starting to the right of the source */
            t.n = ((s.type == P_TAB ? s.n + 1 : 0) + k) % 7;
            if ((g->nt[t.n] == 0) != pass) continue;
            /* moving a king from the bottom of a column to an empty one is pointless */
            if (pass == 1 && s.type == P_TAB && s.idx == 0) continue;
            if (legal(g, s, t)) { *d = t; return 1; }
        }
    }
    return 0;
}

int game_auto_found(Game *g)
{
    int moved = 0, any = 1;
    while (any) {
        Pos s, d;
        int c;
        any = 0;
        d.type = P_FOUND; d.idx = 0;
        s.type = P_WASTE; s.n = 0; s.idx = 0;
        for (c = -1; c < 7; c++) {
            if (c >= 0) {
                if (g->nt[c] == 0) continue;
                s.type = P_TAB; s.n = c; s.idx = g->nt[c] - 1;
            }
            if (!game_can_pick(g, s)) continue;
            for (d.n = 0; d.n < 4; d.n++) {
                if (game_move(g, s, d)) { moved++; any = 1; break; }
            }
        }
    }
    return moved;
}
