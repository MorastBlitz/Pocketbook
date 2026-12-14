#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "gen.h"

const PuzzleInfo puzzles[NP] = {
    { "Zahlenmauer", "Mathe",
      "Jeder Stein ist die Summe der beiden Steine darunter. F\xC3\xBC" "lle die leeren Steine aus.",
      3, { 60, 120, 180 } },
    { "Symbolr\xC3\xA4tsel", "Mathe",
      "Jedes Symbol steht f\xC3\xBC" "r eine Zahl. Finde heraus welche und l\xC3\xB6se die letzte Aufgabe. Punkt vor Strich!",
      3, { 60, 100, 150 } },
    { "Futoshiki", "Logik",
      "Jede Zahl darf in jeder Zeile und Spalte nur einmal vorkommen. Die Zeichen < und > zwischen Feldern m\xC3\xBCssen stimmen.",
      1, { 120, 300, 600 } },
    { "Zahlenpfad", "Logik",
      "Erg\xC3\xA4nze die Zahlen so, dass 1, 2, 3 \xE2\x80\xA6 einen Weg bilden. Aufeinanderfolgende Zahlen liegen waagerecht oder senkrecht nebeneinander.",
      1, { 60, 180, 360 } },
    { "Zahnr\xC3\xA4" "der", "Visuell",
      "Das markierte Zahnrad dreht sich in Pfeilrichtung. In welche Richtung dreht sich das Rad mit dem Fragezeichen?",
      6, { 40, 70, 110 } },
    { "Figurenreihen", "Visuell",
      "Die Figuren ver\xC3\xA4ndern sich nach einer Regel. Welche Figur kommt als N\xC3\xA4" "chstes?",
      6, { 60, 90, 130 } },
    { "Figuren z\xC3\xA4hlen", "Wahrnehmung",
      "Wie viele Quadrate oder Dreiecke stecken in der Figur? Auch die gro\xC3\x9F" "en z\xC3\xA4hlen mit!",
      5, { 60, 100, 150 } },
    { "Bildged\xC3\xA4" "chtnis", "Ged\xC3\xA4" "chtnis",
      "Pr\xC3\xA4ge dir das Bild gut ein. Danach beantwortest du Fragen dazu.",
      5, { 40, 50, 60 } },
};

/* ------------------------------------------------------------------ */

static unsigned rs = 0x1234567u;
void g_seed(unsigned s) { rs = s ? s : 0x1234567u; }
static unsigned rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
int g_rand(int lo, int hi) { return lo + (int)(rnd() % (unsigned)(hi - lo + 1)); }

static void shuffle(int *a, int n)
{
    int i;
    for (i = n - 1; i > 0; i--) { int j = g_rand(0, i), t = a[i]; a[i] = a[j]; a[j] = t; }
}

/* ================================================================== */
/* Zahlenmauer                                                         */
/* ================================================================== */

int mauer_idx(int row, int i) { return row * (row + 1) / 2 + i; }

int mauer_solvable(const int *val, const unsigned char *known_in, int rows)
{
    unsigned char k[MAUER_MAX];
    int changed = 1, r, i, n = rows * (rows + 1) / 2;
    (void)val;
    memcpy(k, known_in, n);
    while (changed) {
        changed = 0;
        for (r = 0; r + 1 < rows; r++)
            for (i = 0; i <= r; i++) {
                int p = mauer_idx(r, i), a = mauer_idx(r + 1, i), b = mauer_idx(r + 1, i + 1);
                int cnt = k[p] + k[a] + k[b];
                if (cnt == 2) { k[p] = k[a] = k[b] = 1; changed = 1; }
            }
    }
    for (i = 0; i < n; i++) if (!k[i]) return 0;
    return 1;
}

void gen_mauer(Mauer *m, int diff)
{
    static const int rows_d[3] = { 4, 5, 5 }, maxb[3] = { 9, 12, 20 }, blanks[3] = { 6, 10, 12 };
    int order[MAUER_MAX], n, i, r, removed = 0;
    memset(m, 0, sizeof *m);
    m->rows = rows_d[diff];
    n = m->rows * (m->rows + 1) / 2;
    for (i = 0; i <= m->rows - 1; i++)
        m->val[mauer_idx(m->rows - 1, i)] = g_rand(1, maxb[diff]);
    for (r = m->rows - 2; r >= 0; r--)
        for (i = 0; i <= r; i++)
            m->val[mauer_idx(r, i)] = m->val[mauer_idx(r + 1, i)] + m->val[mauer_idx(r + 1, i + 1)];
    for (i = 0; i < n; i++) { m->given[i] = 1; order[i] = i; }
    shuffle(order, n);
    for (i = 0; i < n && removed < blanks[diff]; i++) {
        m->given[order[i]] = 0;
        if (mauer_solvable(m->val, m->given, m->rows)) removed++;
        else m->given[order[i]] = 1;
    }
}

/* ================================================================== */
/* Symbolrätsel                                                        */
/* ================================================================== */

int sym_eval(const SymEq *e, const int *val)
{
    long sum = 0, term = 0;
    int i, sign = 1;
    for (i = 0; i < e->ntok; i++) {
        int t = e->tok[i];
        if (t < 10) {
            if (i > 0 && e->tok[i - 1] == T_TIMES) term *= val[t];
            else term = val[t];
        } else if (t == T_PLUS || t == T_MINUS) {
            sum += sign * term;
            sign = (t == T_PLUS) ? 1 : -1;
        }
    }
    sum += sign * term;
    return (int)sum;
}

static void eq_set(SymEq *e, const int *toks, int n, const int *val)
{
    memcpy(e->tok, toks, n * sizeof(int));
    e->ntok = n;
    e->result = sym_eval(e, val);
}

#define S(a) (a)
void gen_symbol(Symbol *s, int diff)
{
    int *v = s->val, tries;
    memset(s, 0, sizeof *s);
    for (tries = 0; tries < 1000; tries++) {
        if (diff == 0) {
            int e1[] = { 0, T_PLUS, 0 }, e1b[] = { 0, T_PLUS, 0, T_PLUS, 0 };
            int e2[] = { 0, T_PLUS, 1 };
            int q1[] = { 1, T_PLUS, 1, T_PLUS, 0 }, q2[] = { 0, T_TIMES, 1 };
            s->nsym = 2;
            v[0] = g_rand(2, 9); v[1] = g_rand(1, 9);
            if (v[0] == v[1]) continue;
            s->neq = 2;
            if (g_rand(0, 1)) eq_set(&s->eq[0], e1, 3, v); else eq_set(&s->eq[0], e1b, 5, v);
            eq_set(&s->eq[1], e2, 3, v);
            if (g_rand(0, 1)) eq_set(&s->question, q1, 5, v); else eq_set(&s->question, q2, 3, v);
        } else if (diff == 1) {
            int e1[] = { 0, T_PLUS, 0, T_PLUS, 0 };
            int e2[] = { 0, T_PLUS, 1, T_PLUS, 1 };
            int e3a[] = { 1, T_PLUS, 2, T_PLUS, 2 }, e3b[] = { 1, T_TIMES, 2 };
            int qa[] = { 0, T_PLUS, 1, T_TIMES, 2 }, qb[] = { 2, T_TIMES, 2, T_MINUS, 1 };
            s->nsym = 3;
            v[0] = g_rand(2, 12); v[1] = g_rand(1, 10); v[2] = g_rand(1, 9);
            if (v[0] == v[1] || v[1] == v[2] || v[0] == v[2]) continue;
            s->neq = 3;
            eq_set(&s->eq[0], e1, 5, v);
            eq_set(&s->eq[1], e2, 5, v);
            if (g_rand(0, 1)) eq_set(&s->eq[2], e3a, 5, v); else eq_set(&s->eq[2], e3b, 3, v);
            if (g_rand(0, 1)) eq_set(&s->question, qa, 5, v); else eq_set(&s->question, qb, 5, v);
            if (s->question.result < 0) continue;
        } else {
            int e1[] = { 0, T_TIMES, 0 };
            int e2[] = { 0, T_PLUS, 1, T_PLUS, 1 };
            int e3[] = { 1, T_TIMES, 2, T_MINUS, 0 };
            int e4[] = { 3, T_PLUS, 3, T_MINUS, 2 };
            int qa[] = { 0, T_TIMES, 1, T_MINUS, 2, T_PLUS, 3 };
            int qb[] = { 3, T_PLUS, 2, T_TIMES, 1, T_MINUS, 0 };
            s->nsym = 4;
            v[0] = g_rand(2, 9); v[1] = g_rand(2, 9); v[2] = g_rand(2, 9); v[3] = g_rand(3, 15);
            if (v[0] == v[1] || v[0] == v[2] || v[1] == v[2] || v[3] == v[0] || v[3] == v[1] || v[3] == v[2])
                continue;
            s->neq = 4;
            eq_set(&s->eq[0], e1, 3, v);
            eq_set(&s->eq[1], e2, 5, v);
            eq_set(&s->eq[2], e3, 5, v);
            eq_set(&s->eq[3], e4, 5, v);
            if (s->eq[2].result <= 0 || s->eq[3].result <= 0) continue;
            if (g_rand(0, 1)) eq_set(&s->question, qa, 7, v); else eq_set(&s->question, qb, 7, v);
            if (s->question.result < 0) continue;
        }
        return;
    }
}

/* ================================================================== */
/* Futoshiki                                                           */
/* ================================================================== */

static int fu_ok(const Futoshiki *f, const int *g, int cell, int val)
{
    int n = f->n, r = cell / n, c = cell % n, i;
    for (i = 0; i < n; i++) {
        if (i != c && g[r * n + i] == val) return 0;
        if (i != r && g[i * n + c] == val) return 0;
    }
    if (f->given[cell] && f->given[cell] != val) return 0;
    /* relation with left / up (assigned in row-major order) and bounds for right / down */
    if (c > 0 && g[cell - 1]) {
        int rel = f->h[cell - 1];
        if (rel == '<' && !(g[cell - 1] < val)) return 0;
        if (rel == '>' && !(g[cell - 1] > val)) return 0;
    }
    if (r > 0 && g[cell - n]) {
        int rel = f->v[cell - n];
        if (rel == '<' && !(g[cell - n] < val)) return 0;
        if (rel == '>' && !(g[cell - n] > val)) return 0;
    }
    if (c < n - 1) {
        if (f->h[cell] == '<' && val == n) return 0;
        if (f->h[cell] == '>' && val == 1) return 0;
        if (g[cell + 1]) {
            if (f->h[cell] == '<' && !(val < g[cell + 1])) return 0;
            if (f->h[cell] == '>' && !(val > g[cell + 1])) return 0;
        }
    }
    if (r < n - 1) {
        if (f->v[cell] == '<' && val == n) return 0;
        if (f->v[cell] == '>' && val == 1) return 0;
        if (g[cell + n]) {
            if (f->v[cell] == '<' && !(val < g[cell + n])) return 0;
            if (f->v[cell] == '>' && !(val > g[cell + n])) return 0;
        }
    }
    return 1;
}

static int fu_rec(const Futoshiki *f, int *g, int limit, int *count)
{
    int n = f->n, best = -1, bestc = 99, cell, v;
    /* choose the most constrained empty cell */
    for (cell = 0; cell < n * n; cell++) {
        int c = 0;
        if (g[cell]) continue;
        for (v = 1; v <= n; v++) if (fu_ok(f, g, cell, v)) c++;
        if (c == 0) return 0;
        if (c < bestc) { bestc = c; best = cell; if (c == 1) break; }
    }
    if (best < 0) { (*count)++; return *count >= limit; }
    for (v = 1; v <= n; v++) {
        if (!fu_ok(f, g, best, v)) continue;
        g[best] = v;
        if (fu_rec(f, g, limit, count)) { g[best] = 0; return 1; }
        g[best] = 0;
    }
    return 0;
}

int futoshiki_count(const Futoshiki *f, int limit)
{
    int g[FU_MAX * FU_MAX], i, count = 0;
    for (i = 0; i < f->n * f->n; i++) g[i] = f->given[i];
    /* givens must be consistent among themselves */
    for (i = 0; i < f->n * f->n; i++)
        if (g[i]) { int v = g[i]; g[i] = 0; if (!fu_ok(f, g, i, v)) return 0; g[i] = v; }
    fu_rec(f, g, limit, &count);
    return count;
}

int futoshiki_check(const Futoshiki *f, const int *grid)
{
    int n = f->n, i, g[FU_MAX * FU_MAX];
    for (i = 0; i < n * n; i++) if (grid[i] < 1 || grid[i] > n) return 0;
    memcpy(g, grid, sizeof(int) * n * n);
    for (i = 0; i < n * n; i++) {
        int v = g[i];
        g[i] = 0;
        if (!fu_ok(f, g, i, v)) return 0;
        g[i] = v;
    }
    return 1;
}

void gen_futoshiki(Futoshiki *f, int diff)
{
    static const int nd[3] = { 4, 5, 6 };
    int n = nd[diff], i, r, c, perm[FU_MAX], rows[FU_MAX], cols[FU_MAX];
    int clues[3 * FU_MAX * FU_MAX], nclues = 0, used[3 * FU_MAX * FU_MAX], nused = 0;
    memset(f, 0, sizeof *f);
    f->n = n;
    for (i = 0; i < n; i++) perm[i] = rows[i] = cols[i] = i;
    shuffle(perm, n); shuffle(rows, n); shuffle(cols, n);
    for (r = 0; r < n; r++)
        for (c = 0; c < n; c++)
            f->sol[r * n + c] = perm[(rows[r] + cols[c]) % n] + 1;

    /* candidate clues: 0..n*n-1 givens, then h relations, then v relations */
    for (i = 0; i < n * n; i++) {
        clues[nclues++] = i;                                  /* given */
        if (i % n < n - 1) clues[nclues++] = 1000 + i;        /* h */
        if (i / n < n - 1) clues[nclues++] = 2000 + i;        /* v */
    }
    shuffle(clues, nclues);
#define APPLY(cl, on) do { int _c = (cl); \
        if (_c < 1000) f->given[_c] = (on) ? f->sol[_c] : 0; \
        else if (_c < 2000) { int _i = _c - 1000; f->h[_i] = (on) ? (f->sol[_i] < f->sol[_i + 1] ? '<' : '>') : 0; } \
        else { int _i = _c - 2000; f->v[_i] = (on) ? (f->sol[_i] < f->sol[_i + n] ? '<' : '>') : 0; } } while (0)

    /* add clues (relations preferred) until the solution is unique */
    for (i = 0; i < nclues && futoshiki_count(f, 2) != 1; i++) {
        if (clues[i] < 1000 && g_rand(0, 2) != 0) continue;    /* fewer givens */
        APPLY(clues[i], 1);
        used[nused++] = clues[i];
    }
    for (i = 0; i < nclues && futoshiki_count(f, 2) != 1; i++) {
        if (clues[i] >= 1000) continue;
        if (f->given[clues[i]]) continue;
        APPLY(clues[i], 1);
        used[nused++] = clues[i];
    }
    /* remove what is not needed */
    shuffle(used, nused);
    for (i = 0; i < nused; i++) {
        APPLY(used[i], 0);
        if (futoshiki_count(f, 2) != 1) APPLY(used[i], 1);
    }
    /* make "leicht" friendlier: a few extra givens */
    if (diff == 0) {
        int extra = 2;
        for (i = 0; i < n * n && extra > 0; i++) {
            int cell = g_rand(0, n * n - 1);
            if (!f->given[cell]) { f->given[cell] = f->sol[cell]; extra--; }
        }
    }
#undef APPLY
}

/* ================================================================== */
/* Zahlenpfad                                                          */
/* ================================================================== */

static int pf_free_neighbours(int w, int h, const int *g, int cell)
{
    int x = cell % w, y = cell / w, n = 0;
    if (x > 0 && !g[cell - 1]) n++;
    if (x < w - 1 && !g[cell + 1]) n++;
    if (y > 0 && !g[cell - w]) n++;
    if (y < h - 1 && !g[cell + w]) n++;
    return n;
}

static int pf_build(int w, int h, int *g)
{
    int N = w * h, k, cell;
    memset(g, 0, sizeof(int) * N);
    cell = g_rand(0, N - 1);
    g[cell] = 1;
    for (k = 2; k <= N; k++) {
        int x = cell % w, y = cell / w, cand[4], nc = 0, best = -1, bestv = 99, i;
        if (x > 0 && !g[cell - 1]) cand[nc++] = cell - 1;
        if (x < w - 1 && !g[cell + 1]) cand[nc++] = cell + 1;
        if (y > 0 && !g[cell - w]) cand[nc++] = cell - w;
        if (y < h - 1 && !g[cell + w]) cand[nc++] = cell + w;
        if (nc == 0) return 0;
        shuffle(cand, nc);
        for (i = 0; i < nc; i++) {             /* Warnsdorff with random ties */
            int v = pf_free_neighbours(w, h, g, cand[i]);
            if (v < bestv) { bestv = v; best = cand[i]; }
        }
        cell = best;
        g[cell] = k;
    }
    return 1;
}

typedef struct {
    const Pfad *p;
    int N;
    int pos_of[PF_MAX * PF_MAX + 2];     /* given number -> cell, or -1 */
    int next_given[PF_MAX * PF_MAX + 2]; /* smallest given number > k */
    int used[PF_MAX * PF_MAX];
    int count, limit;
} PfSolver;

static int pf_dist(int w, int a, int b) { return abs(a % w - b % w) + abs(a / w - b / w); }

static void pf_rec(PfSolver *s, int k, int cell)
{
    int w = s->p->w, h = s->p->h, nb[4], nn = 0, i, x = cell % w, y = cell / w;
    if (s->count >= s->limit) return;
    if (k == s->N) { s->count++; return; }
    if (x > 0) nb[nn++] = cell - 1;
    if (x < w - 1) nb[nn++] = cell + 1;
    if (y > 0) nb[nn++] = cell - w;
    if (y < h - 1) nb[nn++] = cell + w;
    if (s->pos_of[k + 1] >= 0) {
        int t = s->pos_of[k + 1];
        for (i = 0; i < nn; i++)
            if (nb[i] == t) { s->used[t] = 1; pf_rec(s, k + 1, t); s->used[t] = 0; }
        return;
    }
    for (i = 0; i < nn; i++) {
        int c = nb[i], g = s->next_given[k + 1];
        if (s->used[c] || s->p->given[c]) continue;
        if (g <= s->N) {
            int d = pf_dist(w, c, s->pos_of[g]), steps = g - (k + 1);
            if (d > steps || ((steps - d) & 1)) continue;
        }
        s->used[c] = 1;
        pf_rec(s, k + 1, c);
        s->used[c] = 0;
        if (s->count >= s->limit) return;
    }
}

int pfad_count(const Pfad *p, int limit)
{
    PfSolver s;
    int i, k;
    memset(&s, 0, sizeof s);
    s.p = p;
    s.N = p->w * p->h;
    s.limit = limit;
    for (k = 0; k <= s.N + 1; k++) s.pos_of[k] = -1;
    for (i = 0; i < s.N; i++) if (p->given[i]) s.pos_of[p->given[i]] = i;
    s.next_given[s.N + 1] = s.N + 1;
    for (k = s.N; k >= 1; k--)
        s.next_given[k] = (s.pos_of[k] >= 0) ? k : s.next_given[k + 1];
    if (s.pos_of[1] >= 0) {
        s.used[s.pos_of[1]] = 1;
        pf_rec(&s, 1, s.pos_of[1]);
    } else {
        for (i = 0; i < s.N && s.count < limit; i++) {
            if (p->given[i]) continue;
            s.used[i] = 1;
            pf_rec(&s, 1, i);
            s.used[i] = 0;
        }
    }
    return s.count;
}

int pfad_check(const Pfad *p, const int *grid)
{
    int N = p->w * p->h, pos[PF_MAX * PF_MAX + 1], i, k;
    for (k = 0; k <= N; k++) pos[k] = -1;
    for (i = 0; i < N; i++) {
        if (grid[i] < 1 || grid[i] > N || pos[grid[i]] >= 0) return 0;
        if (p->given[i] && p->given[i] != grid[i]) return 0;
        pos[grid[i]] = i;
    }
    for (k = 1; k < N; k++) if (pf_dist(p->w, pos[k], pos[k + 1]) != 1) return 0;
    return 1;
}

void gen_pfad(Pfad *p, int diff)
{
    static const int sz[3] = { 4, 5, 6 };
    static const int keep_pct[3] = { 45, 30, 20 };
    int N, order[PF_MAX * PF_MAX], i, ngiven, minkeep;
    memset(p, 0, sizeof *p);
    p->w = p->h = sz[diff];
    N = p->w * p->h;
    while (!pf_build(p->w, p->h, p->sol)) ;
    for (i = 0; i < N; i++) { p->given[i] = p->sol[i]; order[i] = i; }
    shuffle(order, N);
    ngiven = N;
    minkeep = N * keep_pct[diff] / 100;
    for (i = 0; i < N && ngiven > minkeep; i++) {
        int c = order[i];
        if (p->sol[c] == 1 || p->sol[c] == N) continue;
        p->given[c] = 0;
        if (pfad_count(p, 2) == 1) ngiven--;
        else p->given[c] = p->sol[c];
    }
}

/* ================================================================== */
/* Zahnräder                                                           */
/* ================================================================== */

void gen_zahnrad(Zahnrad *z, int diff)
{
    static const int radii[4] = { 55, 70, 85, 100 };
    int lo[3] = { 4, 6, 9 }, hi[3] = { 5, 8, 12 };
    int attempt;
    for (attempt = 0; attempt < 500; attempt++) {
        int n = g_rand(lo[diff], hi[diff]), i, ok = 1, depth[ZR_MAX], best;
        memset(z, 0, sizeof *z);
        z->r[0] = radii[g_rand(0, 3)];
        z->x[0] = g_rand(z->r[0] + 30, 400);
        z->y[0] = g_rand(z->r[0] + 30, 800 - z->r[0] - 30);
        z->parent[0] = -1;
        depth[0] = 0;
        z->n = 1;
        for (i = 1; i < n && ok; i++) {
            int tries;
            ok = 0;
            for (tries = 0; tries < 300; tries++) {
                int p, j, r = radii[g_rand(0, 3)], x, y, good = 1;
                double a = g_rand(0, 359) * M_PI / 180.0;
                if (diff == 0) p = i - 1;
                else if (diff == 1) p = g_rand(0, 3) ? i - 1 : g_rand(0, i - 1);
                else p = g_rand(0, 1) ? i - 1 : g_rand(0, i - 1);
                x = z->x[p] + (int)floor(cos(a) * (z->r[p] + r + 6) + 0.5);
                y = z->y[p] + (int)floor(sin(a) * (z->r[p] + r + 6) + 0.5);
                if (x < r + 25 || x > 1000 - r - 25 || y < r + 25 || y > 800 - r - 25) continue;
                for (j = 0; j < i && good; j++) {
                    long dx = x - z->x[j], dy = y - z->y[j];
                    long md = z->r[j] + r + (j == p ? 0 : 40);
                    if (j != p && dx * dx + dy * dy < md * md) good = 0;
                }
                if (!good) continue;
                z->x[i] = x; z->y[i] = y; z->r[i] = r; z->parent[i] = p;
                depth[i] = depth[p] + 1;
                z->n = i + 1;
                ok = 1;
                break;
            }
        }
        if (!ok) continue;
        /* target: deepest gear (or a random deep one when hard) */
        best = 1;
        for (i = 1; i < z->n; i++) if (depth[i] > depth[best]) best = i;
        if (diff == 2) {
            int cand[ZR_MAX], nc = 0;
            for (i = 1; i < z->n; i++) if (depth[i] >= 3) cand[nc++] = i;
            if (nc) best = cand[g_rand(0, nc - 1)];
        }
        z->start = 0;
        z->target = best;
        z->start_cw = g_rand(0, 1);
        z->target_cw = (depth[best] % 2 == 0) ? z->start_cw : !z->start_cw;
        return;
    }
}

/* ================================================================== */
/* Figurenreihen                                                       */
/* ================================================================== */

int figure_eq(const Figure *a, const Figure *b)
{
    return a->shape == b->shape && a->fill == b->fill && a->count == b->count && a->mark == b->mark;
}

static void fig_step(Figure *f, const int *vary, const int *step, int k, const Figure *base, int alt_a, int alt_b)
{
    *f = *base;
    if (vary[0]) f->shape = (base->shape + k * step[0]) % 4;
    if (vary[1]) f->fill = (base->fill + k * step[1]) % 3;
    if (vary[2]) f->count = (k % 2 == 0) ? alt_a : alt_b;
    if (vary[3]) f->mark = (base->mark + k * step[3]) % 8;
}

void gen_figuren(Figuren *fg, int diff)
{
    int vary[4] = { 0, 0, 0, 0 }, step[4] = { 1, 1, 0, 1 }, nvary = diff + 2, i, k;
    int attrs[4] = { 0, 1, 2, 3 }, alt_a, alt_b;
    Figure base, ans;
    memset(fg, 0, sizeof *fg);
    if (nvary > 4) nvary = 4;
    shuffle(attrs, 4);
    for (i = 0; i < nvary; i++) vary[attrs[i]] = 1;
    if (diff >= 1) step[3] = g_rand(0, 1) ? 1 : 7;      /* clockwise or anticlockwise */
    if (diff == 2) { step[3] = g_rand(0, 1) ? 3 : 2; step[0] = g_rand(1, 3); }
    base.shape = g_rand(0, 3);
    base.fill = g_rand(0, 2);
    base.count = g_rand(1, 3);
    base.mark = g_rand(0, 7);
    alt_a = g_rand(1, 4);
    do alt_b = g_rand(1, 4); while (alt_b == alt_a);
    for (k = 0; k < 4; k++) fig_step(&fg->seq[k], vary, step, k, &base, alt_a, alt_b);
    fig_step(&ans, vary, step, 4, &base, alt_a, alt_b);

    fg->correct = g_rand(0, 3);
    fg->choice[fg->correct] = ans;
    for (i = 0; i < 4; i++) {
        int tries = 0;
        if (i == fg->correct) continue;
        for (;;) {
            Figure d = ans;
            int a = attrs[g_rand(0, nvary - 1)], j, dup = 0;
            if (tries++ > 30) a = g_rand(0, 3);
            switch (a) {
              case 0: d.shape = (d.shape + g_rand(1, 3)) % 4; break;
              case 1: d.fill = (d.fill + g_rand(1, 2)) % 3; break;
              case 2: d.count = d.count % 4 + 1; break;
              case 3: d.mark = (d.mark + g_rand(1, 7)) % 8; break;
            }
            for (j = 0; j < 4; j++)
                if ((j == fg->correct || j < i) && figure_eq(&d, &fg->choice[j])) dup = 1;
            if (!dup) { fg->choice[i] = d; break; }
        }
    }
}

/* ================================================================== */
/* Figuren zählen                                                      */
/* ================================================================== */

static int count_squares(const Zaehlen *z)
{
    int m = z->m, s, r, c, k, n = 0;
    for (s = 1; s <= m; s++)
        for (r = 0; r + s <= m; r++)
            for (c = 0; c + s <= m; c++) {
                int ok = 1;
                for (k = 0; k < s && ok; k++)
                    ok = z->hseg[r][c + k] && z->hseg[r + s][c + k] &&
                         z->vseg[r + k][c] && z->vseg[r + k][c + s];
                n += ok;
            }
    return n;
}

void gen_zaehlen(Zaehlen *z, int diff, int idx)
{
    memset(z, 0, sizeof *z);
    z->kind = (idx % 2 == 0) ? Z_SQUARES : Z_TRIANGLES;
    if (z->kind == Z_SQUARES) {
        static const int md[3] = { 3, 4, 5 }, rlo[3] = { 0, 2, 4 }, rhi[3] = { 2, 4, 8 };
        int m = md[diff], r, c, remove = g_rand(rlo[diff], rhi[diff]);
        z->m = m;
        for (r = 0; r <= m; r++) for (c = 0; c < m; c++) z->hseg[r][c] = 1;
        for (r = 0; r < m; r++) for (c = 0; c <= m; c++) z->vseg[r][c] = 1;
        while (remove-- > 0) {
            if (g_rand(0, 1)) z->hseg[g_rand(1, m - 1)][g_rand(0, m - 1)] = 0;
            else z->vseg[g_rand(0, m - 1)][g_rand(1, m - 1)] = 0;
        }
        z->answer = count_squares(z);
    } else {
        static const int clo[3] = { 1, 2, 3 }, chi[3] = { 2, 3, 4 }, llo[3] = { 0, 1, 2 }, lhi[3] = { 1, 2, 3 };
        z->cevians = g_rand(clo[diff], chi[diff]);
        z->levels = g_rand(llo[diff], lhi[diff]);
        /* each band between horizontal lines holds C(k+2, 2) triangles */
        z->answer = (z->cevians + 2) * (z->cevians + 1) / 2 * (z->levels + 1);
    }
}

/* ================================================================== */
/* Bildgedächtnis                                                      */
/* ================================================================== */

void gen_gedaechtnis(Gedaechtnis *g, int diff)
{
    static const int rows_d[3] = { 2, 3, 3 }, nobj_d[3] = { 6, 8, 10 }, secs_d[3] = { 15, 12, 10 };
    int combos[NSHAPES * 3], i, ncells, nobj, cells[GD_ROWS * GD_COLS], qtypes[5];
    memset(g, 0, sizeof *g);
    g->cols = GD_COLS;
    g->rows = rows_d[diff];
    g->show_secs = secs_d[diff];
    ncells = g->cols * g->rows;
    nobj = nobj_d[diff];
    for (i = 0; i < NSHAPES * 3; i++) combos[i] = i;
    shuffle(combos, NSHAPES * 3);
    for (i = 0; i < ncells; i++) cells[i] = i;
    shuffle(cells, ncells);
    for (i = 0; i < nobj; i++) {
        int c = cells[i];
        g->has[c] = 1;
        g->obj[c].shape = combos[i] / 3;
        g->obj[c].fill = combos[i] % 3;
        g->obj[c].count = 1;
    }
    g->nq = 5;
    qtypes[0] = GQ_WHERE; qtypes[1] = GQ_COUNT_SHAPE; qtypes[2] = GQ_WHAT;
    qtypes[3] = GQ_COUNT_FILL; qtypes[4] = GQ_WHERE;
    shuffle(qtypes, 5);
    for (i = 0; i < 5; i++) {
        int c, k, t = qtypes[i];
        g->q[i].type = t;
        do c = g_rand(0, ncells - 1); while (!g->has[c] ||
                 (i > 0 && t == GQ_WHERE && g->q[i - 1].type == GQ_WHERE && g->q[i - 1].cell == c));
        g->q[i].cell = c;
        g->q[i].shape = g->obj[c].shape;
        g->q[i].fill = g->obj[c].fill;
        if (t == GQ_COUNT_SHAPE || t == GQ_COUNT_FILL) {
            int n = 0;
            for (k = 0; k < ncells; k++)
                if (g->has[k] && (t == GQ_COUNT_SHAPE ? g->obj[k].shape == g->q[i].shape
                                                      : g->obj[k].fill == g->q[i].fill)) n++;
            g->q[i].answer = n;
        } else if (t == GQ_WHAT) {
            int j;
            g->q[i].correct = g_rand(0, 3);
            g->q[i].choice[g->q[i].correct] = g->obj[c];
            for (j = 0; j < 4; j++) {
                if (j == g->q[i].correct) continue;
                for (;;) {
                    Figure d;
                    int m, dup = 0;
                    d.count = 1; d.mark = 0;
                    if (g_rand(0, 1)) {          /* something that was elsewhere in the picture */
                        int o = g_rand(0, ncells - 1);
                        if (!g->has[o]) continue;
                        d = g->obj[o];
                    } else {
                        d.shape = g_rand(0, NSHAPES - 1);
                        d.fill = g_rand(0, 2);
                    }
                    for (m = 0; m < 4; m++)
                        if ((m == g->q[i].correct || m < j) && d.shape == g->q[i].choice[m].shape &&
                            d.fill == g->q[i].choice[m].fill) dup = 1;
                    if (!dup) { g->q[i].choice[j] = d; break; }
                }
            }
        }
    }
}

/* ================================================================== */

int g_value(int pz, int diff, int secs, int errors)
{
    const PuzzleInfo *p = &puzzles[pz];
    double pen = p->items >= 5 ? 1.0 / p->items : 0.15, acc, speed, v;
    acc = 1.0 - errors * pen;
    if (acc < 0) acc = 0;
    if (secs < 1) secs = 1;
    speed = (double)p->ref_secs[diff] / secs;
    if (speed > 1.15) speed = 1.15;
    v = 100.0 * acc * acc * sqrt(speed);
    if (v > 100) v = 100;
    return (int)(v + 0.5);
}
