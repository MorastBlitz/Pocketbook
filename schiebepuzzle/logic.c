#include "logic.h"
#include "app.h"
#include <stdlib.h>
#include <string.h>

static int gap_of(const Slide *s) { int i; for (i = 0; i < s->n * s->n; i++) if (!s->c[i]) return i; return 0; }

int sl_solved(const Slide *s)
{
    int i, m = s->n * s->n;
    for (i = 0; i < m - 1; i++) if (s->c[i] != i + 1) return 0;
    return 1;
}

int sl_move(Slide *s, int pos)
{
    int n = s->n, g = gap_of(s), step;
    if (pos == g) return 0;
    if (pos / n == g / n) step = pos > g ? 1 : -1;
    else if (pos % n == g % n) step = pos > g ? n : -n;
    else return 0;
    for (; g != pos; g += step) s->c[g] = s->c[g + step];
    s->c[pos] = 0;
    return 1;
}

static int neighbours(int n, int g, int *out)
{
    int k = 0;
    if (g >= n) out[k++] = g - n;
    if (g < n * (n - 1)) out[k++] = g + n;
    if (g % n) out[k++] = g - 1;
    if (g % n < n - 1) out[k++] = g + 1;
    return k;
}

void sl_shuffle(Slide *s, int n)
{
    int i, g, last = -1, nb[4], k;
    s->n = n;
    for (i = 0; i < n * n; i++) s->c[i] = (unsigned char)((i + 1) % (n * n));
    do {
        for (i = 0; i < 60 * n * n + app_rnd(2); i++) {
            int p;
            g = gap_of(s);
            k = neighbours(n, g, nb);
            do p = nb[app_rnd(k)]; while (p == last);
            sl_move(s, p);
            last = g;
        }
        /* bring the gap to the bottom right is not required */
    } while (sl_solved(s));
}

static int heur(const Slide *s)
{
    int n = s->n, i, j, h = 0;
    for (i = 0; i < n * n; i++) {
        int v = s->c[i] - 1;
        if (v < 0) continue;
        h += abs(i / n - v / n) + abs(i % n - v % n);
    }
    /* linear conflicts */
    for (i = 0; i < n; i++)
        for (j = 0; j < n; j++) {
            int a = s->c[i * n + j] - 1, b = s->c[j * n + i] - 1, k;
            for (k = j + 1; k < n; k++) {
                int a2 = s->c[i * n + k] - 1, b2 = s->c[k * n + i] - 1;
                if (a >= 0 && a2 >= 0 && a / n == i && a2 / n == i && a > a2) h += 2;
                if (b >= 0 && b2 >= 0 && b % n == i && b2 % n == i && b > b2) h += 2;
            }
        }
    return h;
}

/* ---- 3x3: optimal by iterative deepening -------------------------- */
static int first3;
static int ida(Slide *s, int depth, int bound, int last)
{
    int h = heur(s), g, nb[4], k, i;
    if (!h) return 1;
    if (depth + h > bound) return 0;
    g = gap_of(s);
    k = neighbours(s->n, g, nb);
    for (i = 0; i < k; i++) {
        if (nb[i] == last) continue;
        sl_move(s, nb[i]);
        if (ida(s, depth + 1, bound, g)) { sl_move(s, g); if (!depth) first3 = nb[i]; return 1; }
        sl_move(s, g);
    }
    return 0;
}

/* ---- larger boards: beam search, the found path is cached --------- */
#define BEAM 2500
#define MAXPATH 400
typedef struct { Slide s; int h; short len; unsigned char path[MAXPATH]; } Node;

static Slide cache_s;
static unsigned char cache_path[MAXPATH];
static int cache_len, cache_i;

#define HSIZE (1 << 21)
static unsigned *seen;
static unsigned hash(const Slide *s)
{
    unsigned h = 2166136261u; int i;
    for (i = 0; i < s->n * s->n; i++) h = (h ^ s->c[i]) * 16777619u;
    return h ? h : 1;
}
static int visit(const Slide *s)
{
    unsigned h = hash(s), i = h & (HSIZE - 1), k;
    for (k = 0; k < 32; k++, i = (i + 1) & (HSIZE - 1)) {
        if (seen[i] == h) return 0;
        if (!seen[i]) { seen[i] = h; return 1; }
    }
    return 1;
}

static int cmp(const void *a, const void *b) { return (*(Node *const *)a)->h - (*(Node *const *)b)->h; }

static int beam(const Slide *start)
{
    Node *cur = malloc(BEAM * sizeof *cur), *next = malloc(BEAM * 4 * sizeof *next);
    Node **ord = malloc(BEAM * 4 * sizeof *ord);
    int ncur = 1, found = 0, d, i, j;
    seen = calloc(HSIZE, sizeof *seen);
    if (cur && next && ord && seen) {
        cur[0].s = *start; cur[0].len = 0;
        visit(start);
        for (d = 0; d < MAXPATH - 1 && ncur && !found; d++) {
            int nn = 0;
            for (i = 0; i < ncur && !found; i++) {
                int g = gap_of(&cur[i].s), nb[4], k = neighbours(start->n, g, nb);
                for (j = 0; j < k; j++) {
                    Node *x = &next[nn];
                    *x = cur[i];
                    sl_move(&x->s, nb[j]);
                    if (!visit(&x->s)) continue;
                    x->path[x->len++] = (unsigned char)nb[j];
                    x->h = heur(&x->s) * 16 + app_rnd(16);
                    if (x->h < 16) { memcpy(cache_path, x->path, x->len); cache_len = x->len; found = 1; break; }
                    ord[nn] = x; nn++;
                }
            }
            if (found) break;
            qsort(ord, nn, sizeof *ord, cmp);
            ncur = nn < BEAM ? nn : BEAM;
            for (i = 0; i < ncur; i++) cur[i] = *ord[i];
        }
    }
    free(cur); free(next); free(ord); free(seen);
    return found;
}

int sl_hint(const Slide *s, int *optimal)
{
    if (optimal) *optimal = -1;
    if (sl_solved(s)) return -1;
    if (s->n == 3) {
        Slide t = *s;
        int b;
        for (b = heur(&t); b <= 40; b++)
            if (ida(&t, 0, b, -1)) { if (optimal) *optimal = b; return first3; }
        return -1;
    }
    if (!(cache_i < cache_len && cache_s.n == s->n && !memcmp(cache_s.c, s->c, 25))) {
        if (!beam(s)) return -1;
        cache_i = 0;
    }
    {
        int p = cache_path[cache_i++];
        cache_s = *s;
        sl_move(&cache_s, p);
        return p;
    }
}
