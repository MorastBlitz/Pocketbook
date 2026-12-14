#include <string.h>
#include "logic.h"

#define IS_EMPTY(c) ((c).t < 0 && (c).s != SP_STAR)
#define IS_STAR(c)  ((c).s == SP_STAR)

static unsigned rnd(Game *g)
{
    unsigned x = g->rng ? g->rng : 0x9e3779b9u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return g->rng = x;
}

int lg_adjacent(int x1, int y1, int x2, int y2)
{
    int dx = x1 - x2, dy = y1 - y2;
    if (x1 < 0 || x2 < 0 || y1 < 0 || y2 < 0 ||
        x1 >= BW || x2 >= BW || y1 >= BH || y2 >= BH) return 0;
    return (dx == 0 && (dy == 1 || dy == -1)) || (dy == 0 && (dx == 1 || dx == -1));
}

/* same matchable type? */
static int same(const Game *g, int x1, int y1, int x2, int y2)
{
    const Cell *a = &g->c[y1][x1], *b = &g->c[y2][x2];
    return a->t >= 0 && !IS_STAR(*a) && !IS_STAR(*b) && a->t == b->t;
}

static int any_match(const Game *g)
{
    int x, y;
    for (y = 0; y < BH; y++)
        for (x = 0; x + 2 < BW; x++)
            if (same(g, x, y, x + 1, y) && same(g, x, y, x + 2, y)) return 1;
    for (x = 0; x < BW; x++)
        for (y = 0; y + 2 < BH; y++)
            if (same(g, x, y, x, y + 1) && same(g, x, y, x, y + 2)) return 1;
    return 0;
}

static void swap_cells(Game *g, int x1, int y1, int x2, int y2)
{
    Cell t = g->c[y1][x1];
    g->c[y1][x1] = g->c[y2][x2];
    g->c[y2][x2] = t;
}

static int is_line(int s) { return s == SP_ROW || s == SP_COL; }

/* Would swapping these two cells do anything? */
static int swap_productive(const Game *g, int x1, int y1, int x2, int y2)
{
    Game t;
    const Cell *a = &g->c[y1][x1], *b = &g->c[y2][x2];
    if (IS_STAR(*a) || IS_STAR(*b)) return 1;
    if (a->s != SP_NONE && b->s != SP_NONE) return 1;
    t = *g;
    swap_cells(&t, x1, y1, x2, y2);
    return any_match(&t);
}

static void force_rect(Game *g, int x0, int y0, int x1, int y1)
{
    int x, y;
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++)
            if (x >= 0 && y >= 0 && x < BW && y < BH) g->force[y][x] = 1;
}

int lg_swap(Game *g, int x1, int y1, int x2, int y2)
{
    Cell *a, *b;
    if (!lg_adjacent(x1, y1, x2, y2) || g->moves_left <= 0) return 0;
    if (!swap_productive(g, x1, y1, x2, y2)) return 0;

    memset(g->force, 0, sizeof g->force);
    a = &g->c[y1][x1];
    b = &g->c[y2][x2];

    if (IS_STAR(*a) || IS_STAR(*b)) {
        int x, y;
        if (IS_STAR(*a) && IS_STAR(*b)) {
            force_rect(g, 0, 0, BW - 1, BH - 1);
        } else {
            int t = IS_STAR(*a) ? b->t : a->t;
            for (y = 0; y < BH; y++)
                for (x = 0; x < BW; x++)
                    if (g->c[y][x].t == t && !IS_STAR(g->c[y][x])) g->force[y][x] = 1;
            g->force[y1][x1] = g->force[y2][x2] = 1;
        }
        /* the star itself is consumed, it must not fire again */
        if (IS_STAR(*a)) { a->s = SP_NONE; a->t = -1; }
        if (IS_STAR(*b)) { b->s = SP_NONE; b->t = -1; }
        g->force[y1][x1] = g->force[y2][x2] = 1;
    } else if (a->s != SP_NONE && b->s != SP_NONE) {
        int sa = a->s, sb = b->s;
        swap_cells(g, x1, y1, x2, y2);
        if (is_line(sa) && is_line(sb)) {
            force_rect(g, 0, y2, BW - 1, y2);
            force_rect(g, x2, 0, x2, BH - 1);
        } else if (sa == SP_BOMB && sb == SP_BOMB) {
            force_rect(g, x2 - 2, y2 - 2, x2 + 2, y2 + 2);
        } else {
            force_rect(g, 0, y2 - 1, BW - 1, y2 + 1);
            force_rect(g, x2 - 1, 0, x2 + 1, BH - 1);
        }
        g->c[y1][x1].s = g->c[y2][x2].s = SP_NONE;
        g->force[y1][x1] = g->force[y2][x2] = 1;
    } else {
        swap_cells(g, x1, y1, x2, y2);
    }

    g->pending = 1;
    g->swx[0] = x1; g->swy[0] = y1;
    g->swx[1] = x2; g->swy[1] = y2;
    g->moves_left--;
    return 1;
}

/* ------------------------------------------------------------------ */

typedef struct { int x, y, len, horiz, cross; } Run;

static int find_runs(const Game *g, Run *runs)
{
    int n = 0, x, y;
    for (y = 0; y < BH; y++) {
        x = 0;
        while (x < BW) {
            int e = x + 1;
            while (e < BW && same(g, x, y, e, y)) e++;
            if (e - x >= 3 && g->c[y][x].t >= 0) {
                runs[n].x = x; runs[n].y = y; runs[n].len = e - x;
                runs[n].horiz = 1; runs[n].cross = 0; n++;
            }
            x = e;
        }
    }
    for (x = 0; x < BW; x++) {
        y = 0;
        while (y < BH) {
            int e = y + 1;
            while (e < BH && same(g, x, y, x, e)) e++;
            if (e - y >= 3 && g->c[y][x].t >= 0) {
                runs[n].x = x; runs[n].y = y; runs[n].len = e - y;
                runs[n].horiz = 0; runs[n].cross = 0; n++;
            }
            y = e;
        }
    }
    return n;
}

static int in_run(const Run *r, int x, int y)
{
    if (r->horiz) return y == r->y && x >= r->x && x < r->x + r->len;
    return x == r->x && y >= r->y && y < r->y + r->len;
}

typedef struct { int x, y, t, s; } NewSpecial;

static void place_pos(const Game *g, const Run *r, int *px, int *py)
{
    int i;
    if (g->pending)
        for (i = 1; i >= 0; i--)
            if (in_run(r, g->swx[i], g->swy[i])) { *px = g->swx[i]; *py = g->swy[i]; return; }
    *px = r->horiz ? r->x + r->len / 2 : r->x;
    *py = r->horiz ? r->y : r->y + r->len / 2;
}

static int most_common_type(const Game *g)
{
    int cnt[MAXTYPES] = { 0 }, x, y, best = 0;
    for (y = 0; y < BH; y++)
        for (x = 0; x < BW; x++)
            if (g->c[y][x].t >= 0 && !IS_STAR(g->c[y][x])) cnt[g->c[y][x].t]++;
    for (x = 1; x < MAXTYPES; x++) if (cnt[x] > cnt[best]) best = x;
    return best;
}

int lg_phase(Game *g, int cascade, Mask cleared)
{
    Run runs[64];
    NewSpecial ns[32];
    int nruns, nns = 0, i, j, x, y, count = 0, changed;
    Mask fired;

    memset(cleared, 0, sizeof(Mask));
    memset(fired, 0, sizeof fired);
    nruns = find_runs(g, runs);

    /* L / T shapes: a horizontal and a vertical run sharing a cell */
    for (i = 0; i < nruns; i++) {
        if (!runs[i].horiz) continue;
        for (j = 0; j < nruns; j++) {
            if (runs[j].horiz) continue;
            if (g->c[runs[i].y][runs[i].x].t != g->c[runs[j].y][runs[j].x].t) continue;
            if (in_run(&runs[i], runs[j].x, runs[i].y) && in_run(&runs[j], runs[j].x, runs[i].y)) {
                if (runs[i].len < 5 && runs[j].len < 5 && nns < 32 &&
                    !runs[i].cross && !runs[j].cross) {
                    ns[nns].x = runs[j].x; ns[nns].y = runs[i].y;
                    ns[nns].t = g->c[runs[i].y][runs[i].x].t;
                    ns[nns].s = SP_BOMB; nns++;
                }
                runs[i].cross = runs[j].cross = 1;
            }
        }
    }
    for (i = 0; i < nruns; i++) {
        Run *r = &runs[i];
        int px, py;
        if (r->len >= 5 || (r->len == 4 && !r->cross)) {
            if (nns >= 32) break;
            place_pos(g, r, &px, &py);
            ns[nns].x = px; ns[nns].y = py;
            ns[nns].t = g->c[r->y][r->x].t;
            ns[nns].s = r->len >= 5 ? SP_STAR : (r->horiz ? SP_ROW : SP_COL);
            nns++;
        }
        for (j = 0; j < r->len; j++) {
            if (r->horiz) cleared[r->y][r->x + j] = 1;
            else cleared[r->y + j][r->x] = 1;
        }
    }
    if (g->pending)
        for (y = 0; y < BH; y++)
            for (x = 0; x < BW; x++)
                if (g->force[y][x]) cleared[y][x] = 1;

    /* chain reactions of specials */
    do {
        changed = 0;
        for (y = 0; y < BH; y++)
            for (x = 0; x < BW; x++) {
                const Cell *c = &g->c[y][x];
                int xx, yy;
                if (!cleared[y][x] || fired[y][x] || c->s == SP_NONE) continue;
                fired[y][x] = 1;
                changed = 1;
                switch (c->s) {
                  case SP_ROW:
                    for (xx = 0; xx < BW; xx++) cleared[y][xx] = 1;
                    break;
                  case SP_COL:
                    for (yy = 0; yy < BH; yy++) cleared[yy][x] = 1;
                    break;
                  case SP_BOMB:
                    for (yy = y - 1; yy <= y + 1; yy++)
                        for (xx = x - 1; xx <= x + 1; xx++)
                            if (xx >= 0 && yy >= 0 && xx < BW && yy < BH) cleared[yy][xx] = 1;
                    break;
                  case SP_STAR: {
                    int t = most_common_type(g);
                    for (yy = 0; yy < BH; yy++)
                        for (xx = 0; xx < BW; xx++)
                            if (g->c[yy][xx].t == t) cleared[yy][xx] = 1;
                    break;
                  }
                }
            }
    } while (changed);

    for (y = 0; y < BH; y++)
        for (x = 0; x < BW; x++)
            if (cleared[y][x]) {
                if (!IS_EMPTY(g->c[y][x])) count++;
                g->c[y][x].t = -1;
                g->c[y][x].s = SP_NONE;
            }
    for (i = 0; i < nns; i++) {
        Cell *c = &g->c[ns[i].y][ns[i].x];
        c->s = ns[i].s;
        c->t = ns[i].s == SP_STAR ? -1 : ns[i].t;
        cleared[ns[i].y][ns[i].x] = 2;          /* 2 = became a special */
        g->score += 60;
    }

    g->score += count * 20 * cascade;
    g->pending = 0;
    memset(g->force, 0, sizeof g->force);
    return count;
}

void lg_gravity(Game *g)
{
    int x, y;
    for (x = 0; x < BW; x++) {
        int w = BH - 1;
        for (y = BH - 1; y >= 0; y--)
            if (!IS_EMPTY(g->c[y][x])) g->c[w--][x] = g->c[y][x];
        while (w >= 0) {
            g->c[w][x].t = rnd(g) % g->ntypes;
            g->c[w][x].s = SP_NONE;
            w--;
        }
    }
}

int lg_find_move(const Game *g, int hint[4])
{
    int x, y;
    for (y = 0; y < BH; y++)
        for (x = 0; x < BW; x++) {
            if (x + 1 < BW && swap_productive(g, x, y, x + 1, y)) {
                if (hint) { hint[0] = x; hint[1] = y; hint[2] = x + 1; hint[3] = y; }
                return 1;
            }
            if (y + 1 < BH && swap_productive(g, x, y, x, y + 1)) {
                if (hint) { hint[0] = x; hint[1] = y; hint[2] = x; hint[3] = y + 1; }
                return 1;
            }
        }
    return 0;
}

static void fill_fresh(Game *g)
{
    int x, y;
    do {
        for (y = 0; y < BH; y++)
            for (x = 0; x < BW; x++) {
                int t, tries = 0;
                do {
                    t = rnd(g) % g->ntypes;
                    tries++;
                } while (tries < 50 &&
                         ((x >= 2 && g->c[y][x - 1].t == t && g->c[y][x - 2].t == t) ||
                          (y >= 2 && g->c[y - 1][x].t == t && g->c[y - 2][x].t == t)));
                g->c[y][x].t = t;
                g->c[y][x].s = SP_NONE;
            }
    } while (any_match(g) || !lg_find_move(g, NULL));
}

void lg_shuffle(Game *g)
{
    int tries;
    for (tries = 0; tries < 500; tries++) {
        int i;
        Cell *flat = &g->c[0][0];
        for (i = BW * BH - 1; i > 0; i--) {
            int j = rnd(g) % (i + 1);
            Cell t = flat[i]; flat[i] = flat[j]; flat[j] = t;
        }
        if (!any_match(g) && lg_find_move(g, NULL)) return;
    }
    fill_fresh(g);
}

void lg_start_level(Game *g, int level, unsigned seed)
{
    memset(g, 0, sizeof *g);
    g->rng = seed ? seed : 12345;
    g->level = level;
    g->ntypes = level <= 3 ? 5 : 6;
    g->moves_total = g->moves_left = level <= 3 ? 20 : 25;
    /* calibrated with test_logic.c / calib.c: a random player reaches
     * ~5900 (5 colours, 20 moves) or ~4700 (6 colours, 25 moves) points
     * on average, a one-move-lookahead player ~18600 / ~11200 */
    if (level <= 3)
        g->target = 3000 + (level - 1) * 1500;
    else
        g->target = 4000 + (level - 4) * 600;
    if (g->target > 11000) g->target = 11000;
    fill_fresh(g);
}

int lg_level_won(const Game *g) { return g->score >= g->target; }
int lg_level_lost(const Game *g) { return g->moves_left <= 0 && !lg_level_won(g); }

int lg_stars(const Game *g)
{
    if (!lg_level_won(g)) return 0;
    if (g->moves_left * 10 >= g->moves_total * 3) return 3;
    if (g->moves_left * 10 >= g->moves_total * 1) return 2;
    return 1;
}
