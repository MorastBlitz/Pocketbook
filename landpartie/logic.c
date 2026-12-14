#include <string.h>
#include "logic.h"

const int DQ[6] = { 1, 1, 0, -1, -1, 0 };
const int DR[6] = { 0, -1, -1, 0, 1, 1 };

static unsigned rnd(Game *g) { unsigned x = g->rng ? g->rng : 1; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return g->rng = x; }
static int rr(Game *g, int n) { return (int)(rnd(g) % (unsigned)n); }

static int is_line(int t) { return t == T_WASSER || t == T_BAHN; }

Tile lp_rotate(Tile t, int rot)
{
    Tile o;
    int i;
    rot = ((rot % 6) + 6) % 6;
    for (i = 0; i < 6; i++) o.e[(i + rot) % 6] = t.e[i];
    return o;
}

static Tile random_tile_once(Game *g);

/* A tile made only of meadow looks empty and is dull to play: draw again. */
static Tile random_tile(Game *g)
{
    Tile t;
    int i, all_meadow;
    do {
        t = random_tile_once(g);
        all_meadow = 1;
        for (i = 0; i < 6; i++) if (t.e[i] != T_WIESE) all_meadow = 0;
    } while (all_meadow);
    return t;
}

static Tile random_tile_once(Game *g)
{
    static const int land[4] = { T_WIESE, T_WALD, T_FELD, T_DORF };
    static const int weight[4] = { 3, 4, 4, 2 };
    Tile t;
    int i, k, line = -1, roll = rr(g, 100);
    int lineedges[6] = { 0, 0, 0, 0, 0, 0 };
    if (roll < 14) line = T_WASSER;
    else if (roll < 22) line = T_BAHN;
    if (line >= 0) {
        int e = rr(g, 6), shape = rr(g, 10);
        lineedges[e] = 1;
        if (shape < 5) lineedges[(e + 3) % 6] = 1;         /* straight */
        else if (shape < 9) lineedges[(e + 2) % 6] = 1;    /* curve */
        else { lineedges[(e + 2) % 6] = 1; lineedges[(e + 4) % 6] = 1; }   /* junction */
    }
    /* land in 1-3 arcs */
    {
        int arcs = 1 + rr(g, 3), start = rr(g, 6), pos = 0;
        int cuts[4], terr[3];
        cuts[0] = 0;
        for (k = 1; k < arcs; k++) cuts[k] = cuts[k - 1] + 1 + rr(g, 6 - cuts[k - 1] - (arcs - k));
        cuts[arcs] = 6;
        for (k = 0; k < arcs; k++) {
            int w = rr(g, 13), j = 0, acc = weight[0];
            while (w >= acc) { j++; acc += weight[j]; }
            terr[k] = land[j];
        }
        for (k = 0; k < arcs; k++)
            for (pos = cuts[k]; pos < cuts[k + 1]; pos++) t.e[(start + pos) % 6] = (signed char)terr[k];
    }
    for (i = 0; i < 6; i++) if (lineedges[i]) t.e[i] = (signed char)line;
    return t;
}

int lp_find(const Game *g, int q, int r)
{
    int i;
    for (i = 0; i < g->n; i++) if (g->q[i] == q && g->r[i] == r) return i;
    return -1;
}

int lp_is_frontier(const Game *g, int q, int r)
{
    int d;
    if (lp_find(g, q, r) >= 0) return 0;
    for (d = 0; d < 6; d++) if (lp_find(g, q + DQ[d], r + DR[d]) >= 0) return 1;
    return 0;
}

int lp_legal(const Game *g, int q, int r, Tile t)
{
    int d;
    if (!lp_is_frontier(g, q, r)) return 0;
    for (d = 0; d < 6; d++) {
        int nb = lp_find(g, q + DQ[d], r + DR[d]);
        int a, b;
        if (nb < 0) continue;
        a = t.e[d];
        b = g->t[nb].e[(d + 3) % 6];
        if ((is_line(a) || is_line(b)) && a != b) return 0;
    }
    return 1;
}

int lp_any_rotation_legal(const Game *g, int q, int r, Tile t)
{
    int rot;
    for (rot = 0; rot < 6; rot++) if (lp_legal(g, q, r, lp_rotate(t, rot))) return 1;
    return 0;
}

static void draw_next(Game *g)
{
    g->next = random_tile(g);
    g->next_quest_sector = -1;
    g->next_quest_target = 0;
    if (rr(g, 100) < 22) {
        int tries;
        for (tries = 0; tries < 6; tries++) {
            int s = rr(g, 6), te = g->next.e[s];
            if (te == T_WALD || te == T_FELD || te == T_DORF) {
                g->next_quest_sector = s;
                g->next_quest_target = 3 + rr(g, 4) + g->placed_count / 12;
                if (g->next_quest_target > 14) g->next_quest_target = 14;
                break;
            }
        }
    }
}

void lp_new(Game *g, unsigned seed)
{
    memset(g, 0, sizeof *g);
    g->rng = seed ? seed : 1;
    do g->t[0] = random_tile(g); while (is_line(g->t[0].e[0]) || is_line(g->t[0].e[1]) ||
                                        is_line(g->t[0].e[2]) || is_line(g->t[0].e[3]) ||
                                        is_line(g->t[0].e[4]) || is_line(g->t[0].e[5]));
    g->n = 1;
    g->stack = 40;
    draw_next(g);
}

/* region: (tile, sector) nodes of one land terrain, connected inside tiles
 * through neighbouring sectors and across matching edges */
int lp_region_tiles(const Game *g, int tile, int sector)
{
    static unsigned char seen[LP_MAXTILES][6];
    static unsigned char tile_hit[LP_MAXTILES];
    static int stack_t[LP_MAXTILES * 6], stack_s[LP_MAXTILES * 6];
    int sp = 0, terrain = g->t[tile].e[sector], count = 0;
    memset(seen, 0, sizeof(seen[0]) * g->n);
    memset(tile_hit, 0, g->n);
    stack_t[sp] = tile; stack_s[sp] = sector; sp++;
    seen[tile][sector] = 1;
    while (sp > 0) {
        int t, s, k;
        sp--;
        t = stack_t[sp]; s = stack_s[sp];
        if (!tile_hit[t]) { tile_hit[t] = 1; count++; }
        for (k = -1; k <= 1; k += 2) {                  /* neighbouring sectors in the same tile */
            int s2 = (s + k + 6) % 6;
            if (!seen[t][s2] && g->t[t].e[s2] == terrain) {
                seen[t][s2] = 1; stack_t[sp] = t; stack_s[sp] = s2; sp++;
            }
        }
        {                                               /* across the edge */
            int nb = lp_find(g, g->q[t] + DQ[s], g->r[t] + DR[s]), s2 = (s + 3) % 6;
            if (nb >= 0 && !seen[nb][s2] && g->t[nb].e[s2] == terrain) {
                seen[nb][s2] = 1; stack_t[sp] = nb; stack_s[sp] = s2; sp++;
            }
        }
    }
    return count;
}

int lp_place(Game *g, int q, int r, int rot)
{
    Tile t = lp_rotate(g->next, rot);
    int d, matches = 0, neighbours = 0, i, idx;
    if (g->n >= LP_MAXTILES || !lp_legal(g, q, r, t)) return 0;
    idx = g->n++;
    g->q[idx] = q; g->r[idx] = r; g->t[idx] = t;
    for (d = 0; d < 6; d++) {
        int nb = lp_find(g, q + DQ[d], r + DR[d]);
        if (nb < 0) continue;
        neighbours++;
        if (t.e[d] == g->t[nb].e[(d + 3) % 6]) matches++;
    }
    g->last_matches = matches;
    g->last_points = matches * 10;
    g->last_perfect = neighbours >= 3 && matches == neighbours;   /* every touching edge fits */
    if (g->last_perfect) { g->stack += 1; g->perfect_count++; g->last_points += 20; }
    if (g->next_quest_sector >= 0 && g->nquests < LP_MAXQUESTS) {
        Quest *qq = &g->quest[g->nquests++];
        qq->tile = idx;
        qq->sector = (g->next_quest_sector + rot) % 6;
        qq->terrain = t.e[qq->sector];
        qq->target = g->next_quest_target;
        qq->done = 0;
    }
    g->last_quests = 0;
    for (i = 0; i < g->nquests; i++) {
        Quest *qq = &g->quest[i];
        if (qq->done) continue;
        if (lp_region_tiles(g, qq->tile, qq->sector) >= qq->target) {
            qq->done = 1;
            g->quests_done++;
            g->last_quests++;
            g->last_points += qq->target * 10;
            g->stack += 4;
        }
    }
    g->score += g->last_points;
    g->placed_count++;
    if (g->stack > 0) { g->stack--; draw_next(g); }
    else { g->next.e[0] = -1; }          /* no tile in hand any more */
    return 1;
}

int lp_has_legal_move(const Game *g)
{
    int i, d;
    if (g->next.e[0] < 0) return 0;
    for (i = 0; i < g->n; i++)
        for (d = 0; d < 6; d++) {
            int q = g->q[i] + DQ[d], r = g->r[i] + DR[d];
            if (lp_find(g, q, r) < 0 && lp_any_rotation_legal(g, q, r, g->next)) return 1;
        }
    return 0;
}

void lp_discard(Game *g)
{
    if (g->stack > 0) { g->stack--; draw_next(g); }
    else g->next.e[0] = -1;
}

int lp_over(const Game *g)
{
    return g->next.e[0] < 0;
}
