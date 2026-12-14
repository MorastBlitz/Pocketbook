#include "logic.h"
#include "app.h"
#include <string.h>

static const int DX[4] = { 0, 1, 0, -1 }, DY[4] = { -1, 0, 1, 0 };

static void owners(const Lanes *g, short *own)
{
    int i, k;
    memset(own, 0, GCELLS * sizeof *own);
    for (i = 0; i < g->narr; i++)
        if (g->a[i].alive)
            for (k = 0; k < g->a[i].len; k++) own[g->a[i].c[k]] = (short)(i + 1);
}

int gl_at(const Lanes *g, int cell)
{
    short own[GCELLS];
    owners(g, own);
    return own[cell] - 1;
}

int gl_look(const Lanes *g, int i, int *blocker)
{
    short own[GCELLS];
    int n = g->n, x = g->a[i].c[0] % n, y = g->a[i].c[0] / n, d = g->a[i].dir, steps = 0;
    owners(g, own);
    *blocker = -1;
    for (;;) {
        x += DX[d]; y += DY[d];
        if (x < 0 || y < 0 || x >= n || y >= n) return steps;
        if (own[y * n + x]) { *blocker = own[y * n + x] - 1; return steps; }
        steps++;
    }
}

void gl_glide(Lanes *g, int i, int steps)
{
    Arrow *a = &g->a[i];
    while (steps-- > 0) {
        int head = a->c[0] + DX[a->dir] + DY[a->dir] * g->n;
        memmove(a->c + 1, a->c, a->len - 1);
        a->c[0] = (unsigned char)head;
    }
}

int gl_left(const Lanes *g)
{
    int i, n = 0;
    for (i = 0; i < g->narr; i++) n += g->a[i].alive;
    return n;
}

static int first_free(const Lanes *g)
{
    int i, b;
    for (i = 0; i < g->narr; i++)
        if (g->a[i].alive) { gl_look(g, i, &b); if (b < 0) return i; }
    return -1;
}

/* can the board be emptied? removes free arrows, tries glides up to the given depth */
static int budget;
static int clearable(Lanes *g, int depth)
{
    int i, b;
    while ((i = first_free(g)) >= 0) g->a[i].alive = 0;
    if (!gl_left(g)) return 1;
    if (!depth) return 0;
    for (i = 0; i < g->narr; i++) {
        Lanes w;
        int s;
        if (!g->a[i].alive) continue;
        s = gl_look(g, i, &b);
        if (!s) continue;
        if (--budget < 0) return 0;
        w = *g;
        gl_glide(&w, i, s);
        if (clearable(&w, depth - 1)) return 1;
    }
    return 0;
}

int gl_hint(const Lanes *g)
{
    int i, b, depth;
    i = first_free(g);
    if (i >= 0) return i;
    if (!g->glide) return -1;
    for (depth = 1; depth <= 4; depth++) {
        budget = 600;
        for (i = 0; i < g->narr; i++) {
            Lanes w;
            int s;
            if (!g->a[i].alive) continue;
            s = gl_look(g, i, &b);
            if (!s) continue;
            w = *g;
            gl_glide(&w, i, s);
            if (clearable(&w, depth - 1)) return i;
        }
    }
    return -1;
}

/* ---- generator: arrows are placed in the reverse order of removal -- */
static int try_place(Lanes *g, unsigned char *occ, int maxlen, int minlen, int corners)
{
    int n = g->n, start = app_rnd(n * n), want = minlen + app_rnd(maxlen - minlen + 1);
    int back = app_rnd(4), x = start % n, y = start / n, len = 1, turns = 0, k;
    unsigned char own[GCELLS] = { 0 };
    Arrow a;
    if (occ[start] || !g->mask[start]) return 0;
    memset(&a, 0, sizeof a);
    a.c[0] = (unsigned char)start; own[start] = 1;
    a.dir = (unsigned char)((back + 2) & 3);            /* head points away from the body */
    while (len < want) {
        int d = back, tries;
        for (tries = 0; tries < 6; tries++) {
            int X, Y;
            d = back;
            if (len > 1 && turns < corners && app_rnd(100) < (tries ? 70 : 30)) d = (back + (app_rnd(2) ? 1 : 3)) & 3;
            X = x + DX[d]; Y = y + DY[d];
            if (X >= 0 && Y >= 0 && X < n && Y < n && !occ[Y * n + X] && !own[Y * n + X] && g->mask[Y * n + X]) break;
        }
        if (tries == 6) break;
        if (d != back) turns++;
        back = d;
        x += DX[d]; y += DY[d];
        a.c[len++] = (unsigned char)(y * n + x);
        own[y * n + x] = 1;
    }
    if (len < minlen) return 0;
    x = start % n; y = start / n;                        /* the way out must be free */
    for (;;) {
        x += DX[a.dir]; y += DY[a.dir];
        if (x < 0 || y < 0 || x >= n || y >= n) break;
        if (occ[y * n + x] || own[y * n + x]) return 0;
    }
    a.len = (unsigned char)len; a.alive = 1;
    for (k = 0; k < len; k++) occ[a.c[k]] = 1;
    g->a[g->narr++] = a;
    return 1;
}

static void shape_mask(Lanes *g, int kind)
{
    int x, y, n = g->n;
    for (y = 0; y < n; y++)
        for (x = 0; x < n; x++) {
            double u = (x - (n - 1) / 2.0) / (n / 2.0), v = (y - (n - 1) / 2.0) / (n / 2.0);
            double au = u < 0 ? -u : u, av = v < 0 ? -v : v;
            int in = 1;
            switch (kind) {
              case 0: { double X = u * 1.2, Y = -v * 1.2 + 0.15, t = X * X + Y * Y - 1; in = t * t * t - X * X * Y * Y * Y <= 0.02; break; }
              case 1: in = au + av <= 1.08; break;
              case 2: in = u * u + v * v <= 1.05 && u * u + v * v >= 0.14; break;
              case 3: in = au <= 0.4 || av <= 0.4; break;
              case 4: in = au <= (v + 1) / 2 + 0.12; break;
              default: in = au + 0.15 >= av || av < 0.2; break;
            }
            g->mask[y * n + x] = (unsigned char)in;
        }
}

void gl_generate(Lanes *g, int level)
{
    /*                     size  min max corners glide */
    static const int p[6][5] = { { 5, 2, 3, 1, 0 }, { 7, 2, 4, 1, 0 }, { 11, 2, 7, 2, 1 },
                                 { 11, 2, 7, 2, 1 }, { 15, 2, 15, 6, 1 }, { 13, 2, 5, 2, 0 } };
    unsigned char occ[GCELLS];
    int i, tries;
    memset(g, 0, sizeof *g);
    g->n = p[level][0]; g->glide = p[level][4];
    memset(g->mask, 1, sizeof g->mask);
    if (level == 5) shape_mask(g, app_rnd(6));
    memset(occ, 0, sizeof occ);
    /* long arrows first, short ones fill the rest */
    for (i = p[level][2]; i >= p[level][1]; i--)
        for (tries = 0; tries < g->n * g->n * (i == p[level][1] ? 60 : 6) && g->narr < GARR; tries++)
            try_place(g, occ, i, i > p[level][1] + 1 ? i - 1 : p[level][1], p[level][3]);
}
