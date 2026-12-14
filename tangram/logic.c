#include "logic.h"
#include "app.h"
#include <string.h>

static const signed char shape[NP][4][2] = {
    { { 0, 0 }, { 4, 0 }, { 2, 2 } },                    /* large */
    { { 0, 0 }, { 4, 0 }, { 2, 2 } },
    { { 0, 0 }, { 2, 0 }, { 0, 2 } },                    /* medium */
    { { 0, 0 }, { 2, 0 }, { 1, 1 } },                    /* small */
    { { 0, 0 }, { 2, 0 }, { 1, 1 } },
    { { 1, 0 }, { 2, 1 }, { 1, 2 }, { 0, 1 } },          /* square */
    { { 0, 0 }, { 2, 0 }, { 3, 1 }, { 1, 1 } },          /* parallelogram */
};
static const int corners[NP] = { 3, 3, 3, 3, 3, 4, 4 };

int tg_polygon(int p, int rot, int flip, int *xs, int *ys)
{
    int i, r, n = corners[p], mx = 99, my = 99;
    for (i = 0; i < n; i++) {
        int x = shape[p][i][0], y = shape[p][i][1];
        if (flip) x = -x;
        for (r = 0; r < rot; r++) { int t = x; x = -y; y = t; }
        xs[i] = x; ys[i] = y;
        if (x < mx) mx = x;
        if (y < my) my = y;
    }
    for (i = 0; i < n; i++) { xs[i] -= mx; ys[i] -= my; }
    return n;
}

/* point in convex polygon, all coordinates times 6 */
static int inside(const int *xs, const int *ys, int n, int px, int py)
{
    int i, pos = 0, neg = 0;
    for (i = 0; i < n; i++) {
        int j = (i + 1) % n;
        long c = (long)(xs[j] - xs[i]) * 6 * (py - ys[i] * 6) - (long)(ys[j] - ys[i]) * 6 * (px - xs[i] * 6);
        if (c > 0) pos = 1;
        if (c < 0) neg = 1;
    }
    return !(pos && neg);
}

int tg_cells(int p, const Piece *pl, short *out)
{
    static const int qx[4] = { 3, 5, 3, 1 }, qy[4] = { 1, 3, 5, 3 };
    int xs[4], ys[4], n = tg_polygon(p, pl->rot, pl->flip, xs, ys), x, y, q, k = 0;
    for (y = 0; y < 5; y++)
        for (x = 0; x < 5; x++)
            for (q = 0; q < 4; q++) {
                int X = x + pl->x, Y = y + pl->y;
                if (!inside(xs, ys, n, x * 6 + qx[q], y * 6 + qy[q])) continue;
                if (X < 0 || Y < 0 || X >= TN || Y >= TN) return -1;
                out[k++] = (short)((Y * TN + X) * 4 + q);
            }
    return k;
}

void tg_mask(const Layout *l, unsigned char *mask)
{
    int p, i, n;
    short c[32];
    memset(mask, 0, TQ);
    for (p = 0; p < NP; p++) {
        if (!l->p[p].on) continue;
        n = tg_cells(p, &l->p[p], c);
        for (i = 0; i < n; i++) mask[c[i]] = (unsigned char)(p + 1);
    }
}

int tg_fits(const Layout *l, int p, const Piece *pl, const unsigned char *target)
{
    Layout w = *l;
    unsigned char m[TQ];
    short c[32];
    int i, n = tg_cells(p, pl, c);
    if (n < 0) return 0;
    w.p[p].on = 0;
    tg_mask(&w, m);
    for (i = 0; i < n; i++) if (m[c[i]] || (target && !target[c[i]])) return 0;
    return 1;
}

/* the quarter on the other side of each of the three edges */
static void neighbours(int c, int *out)
{
    int q = c & 3, cell = c >> 2, x = cell % TN, y = cell / TN;
    static const int dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };
    int X = x + dx[q], Y = y + dy[q];
    out[0] = cell * 4 + ((q + 1) & 3);
    out[1] = cell * 4 + ((q + 3) & 3);
    out[2] = (X < 0 || Y < 0 || X >= TN || Y >= TN) ? -1 : (Y * TN + X) * 4 + ((q + 2) & 3);
}

void tg_random(Layout *l, int compact)
{
    int order[NP] = { 0, 1, 2, 3, 4, 5, 6 }, i, k;
    for (i = NP - 1; i > 0; i--) { int j = app_rnd(i + 1), t = order[i]; order[i] = order[j]; order[j] = t; }
    memset(l, 0, sizeof *l);
    for (k = 0; k < NP; k++) {
        int p = order[k], rot, flip, x, y, total = 0;
        unsigned char m[TQ];
        Piece pick = { 8, 8, 0, 0, 1 };
        if (!k) {
            pick.rot = (signed char)app_rnd(4);
            pick.flip = (signed char)(p == 6 && app_rnd(2));
            l->p[p] = pick;
            continue;
        }
        tg_mask(l, m);
        for (rot = 0; rot < 4; rot++)
            for (flip = 0; flip < (p == 6 ? 2 : 1); flip++)
                for (y = 1; y < TN - 5; y++)
                    for (x = 1; x < TN - 5; x++) {
                        Piece t = { (signed char)x, (signed char)y, (signed char)rot, (signed char)flip, 1 };
                        short c[32];
                        int n = tg_cells(p, &t, c), j, e, touch = 0, w;
                        if (n < 0) continue;
                        for (j = 0; j < n && !m[c[j]]; j++) ;
                        if (j < n) continue;
                        for (j = 0; j < n; j++) {
                            int nb[3];
                            neighbours(c[j], nb);
                            for (e = 0; e < 3; e++) if (nb[e] >= 0 && m[nb[e]]) touch++;
                        }
                        if (touch < 2) continue;
                        /* weighted reservoir choice: more shared edge = more compact */
                        w = 1;
                        for (e = 0; e < compact; e++) w *= touch;
                        total += w;
                        if (app_rnd(total) < w) pick = t;
                    }
        l->p[p] = pick;
    }
}

void tg_centre(Layout *l)
{
    int p, i, minx = 999, miny = 999, maxx = 0, maxy = 0, dx, dy;
    for (p = 0; p < NP; p++) {
        int xs[4], ys[4], n = tg_polygon(p, l->p[p].rot, l->p[p].flip, xs, ys);
        for (i = 0; i < n; i++) {
            int x = xs[i] + l->p[p].x, y = ys[i] + l->p[p].y;
            if (x < minx) minx = x;
            if (x > maxx) maxx = x;
            if (y < miny) miny = y;
            if (y > maxy) maxy = y;
        }
    }
    dx = (TN - maxx - minx) / 2; dy = (TN - maxy - miny) / 2;
    for (p = 0; p < NP; p++) { l->p[p].x += (signed char)dx; l->p[p].y += (signed char)dy; }
}
