#include <string.h>
#include "logic.h"

static unsigned rs = 1;
void su_seed(unsigned s) { rs = s ? s : 1; }
static unsigned rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }

/* peers of every cell, depending on the variant */
static int peers[2][81][40], npeers[2][81], peers_ready;

static void init_peers(void)
{
    int v, c, o;
    if (peers_ready) return;
    for (v = 0; v < 2; v++)
        for (c = 0; c < 81; c++) {
            int r = c / 9, k = c % 9, n = 0;
            for (o = 0; o < 81; o++) {
                int r2 = o / 9, k2 = o % 9, same;
                if (o == c) continue;
                same = r2 == r || k2 == k || (r2 / 3 == r / 3 && k2 / 3 == k / 3);
                if (v == V_DIAGONAL) {
                    if (r == k && r2 == k2) same = 1;
                    if (r + k == 8 && r2 + k2 == 8) same = 1;
                }
                if (same) peers[v][c][n++] = o;
            }
            npeers[v][c] = n;
        }
    peers_ready = 1;
}

static int cand_mask(const int *g, int v, int c)
{
    int m = 0x3FE, i;
    for (i = 0; i < npeers[v][c]; i++) m &= ~(1 << g[peers[v][c][i]]);
    return m;
}

static int bits(int m) { int n = 0; while (m) { m &= m - 1; n++; } return n; }

static int solve_rec(int *g, int v, int limit, int *count, int randomize)
{
    int best = -1, bestn = 10, c, m, d;
    for (c = 0; c < 81; c++) {
        if (g[c]) continue;
        m = cand_mask(g, v, c);
        d = bits(m);
        if (d == 0) return 0;
        if (d < bestn) { bestn = d; best = c; if (d == 1) break; }
    }
    if (best < 0) { (*count)++; return *count >= limit; }
    m = cand_mask(g, v, best);
    {
        int order[9], n = 0, i;
        for (d = 1; d <= 9; d++) if (m & (1 << d)) order[n++] = d;
        if (randomize)
            for (i = n - 1; i > 0; i--) { int j = rnd() % (i + 1), t = order[i]; order[i] = order[j]; order[j] = t; }
        for (i = 0; i < n; i++) {
            g[best] = order[i];
            if (solve_rec(g, v, limit, count, randomize)) return 1;
        }
        g[best] = 0;
    }
    return 0;
}

int su_count(const int *grid, int v, int limit)
{
    int g[81], count = 0, c;
    init_peers();
    memcpy(g, grid, sizeof g);
    for (c = 0; c < 81; c++)
        if (g[c]) { int d = g[c]; g[c] = 0; if (!(cand_mask(g, v, c) & (1 << d))) return 0; g[c] = d; }
    solve_rec(g, v, limit, &count, 0);
    return count;
}

int su_conflict(const int *g, int v, int c)
{
    int i;
    init_peers();
    if (!g[c]) return 0;
    for (i = 0; i < npeers[v][c]; i++) if (g[peers[v][c][i]] == g[c]) return 1;
    return 0;
}

/* units (rows, columns, boxes, diagonals) for hidden singles */
static int units[29][9], nunits[2];

static void init_units(void)
{
    int u = 0, i, j;
    for (i = 0; i < 9; i++) { for (j = 0; j < 9; j++) units[u][j] = i * 9 + j; u++; }
    for (i = 0; i < 9; i++) { for (j = 0; j < 9; j++) units[u][j] = j * 9 + i; u++; }
    for (i = 0; i < 9; i++) { for (j = 0; j < 9; j++) units[u][j] = ((i / 3) * 3 + j / 3) * 9 + (i % 3) * 3 + j % 3; u++; }
    nunits[0] = u;
    for (j = 0; j < 9; j++) units[u][j] = j * 9 + j;
    u++;
    for (j = 0; j < 9; j++) units[u][j] = j * 9 + (8 - j);
    u++;
    nunits[1] = u;
}

int su_logic_solvable(const int *grid, int v)
{
    int g[81], progress = 1, c, u, d;
    init_peers();
    if (!nunits[0]) init_units();
    memcpy(g, grid, sizeof g);
    while (progress) {
        progress = 0;
        for (c = 0; c < 81; c++) {               /* naked singles */
            int m;
            if (g[c]) continue;
            m = cand_mask(g, v, c);
            if (!m) return 0;
            if (bits(m) == 1) { for (d = 1; d <= 9; d++) if (m == (1 << d)) g[c] = d; progress = 1; }
        }
        for (u = 0; u < nunits[v]; u++)          /* hidden singles */
            for (d = 1; d <= 9; d++) {
                int where = -1, n = 0, k, present = 0;
                for (k = 0; k < 9; k++) {
                    int cc = units[u][k];
                    if (g[cc] == d) { present = 1; break; }
                    if (!g[cc] && (cand_mask(g, v, cc) & (1 << d))) { n++; where = cc; }
                }
                if (!present && n == 1) { g[where] = d; progress = 1; }
            }
    }
    for (c = 0; c < 81; c++) if (!g[c]) return 0;
    return 1;
}

int su_givens(const Sudoku *s)
{
    int c, n = 0;
    for (c = 0; c < 81; c++) n += s->given[c] != 0;
    return n;
}

static void generate_once(Sudoku *s, int variant, int diff)
{
    static const int min_givens[3] = { 38, 30, 24 };
    int order[41], i, count = 0, n;
    init_peers();
    memset(s, 0, sizeof *s);
    s->variant = variant;
    solve_rec(s->sol, variant, 1, &count, 1);
    memcpy(s->given, s->sol, sizeof s->given);
    for (i = 0; i < 41; i++) order[i] = i;            /* cell and its 180° partner */
    for (i = 40; i > 0; i--) { int j = rnd() % (i + 1), t = order[i]; order[i] = order[j]; order[j] = t; }
    n = 81;
    for (i = 0; i < 41; i++) {
        int a = order[i], b = 80 - a, ga = s->given[a], gb = s->given[b], removed = (a == b) ? 1 : 2;
        if (n - removed < min_givens[diff]) continue;
        s->given[a] = s->given[b] = 0;
        if (su_count(s->given, variant, 2) == 1 && (diff == 2 || su_logic_solvable(s->given, variant)))
            n -= removed;
        else { s->given[a] = ga; s->given[b] = gb; }
    }
}

void su_generate(Sudoku *s, int variant, int diff)
{
    int tries;
    /* "schwer" should need more than the simple techniques */
    for (tries = 0; tries < 25; tries++) {
        generate_once(s, variant, diff);
        if (diff < 2 || !su_logic_solvable(s->given, variant)) return;
    }
}
