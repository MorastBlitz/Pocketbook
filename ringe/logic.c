#include "logic.h"
#include "app.h"
#include <stdlib.h>
#include <string.h>

int rg_dir(const Rings *r, int a, int b)
{
    if (r->x[b] > r->x[a]) return 0;
    if (r->y[b] > r->y[a]) return 1;
    if (r->x[b] < r->x[a]) return 2;
    return 3;
}

void rg_crossings(int dir, int *c1, int *c2) { *c1 = dir; *c2 = (dir + 1) & 3; }

/* crossing index of ring b that is the same point as crossing c of ring a */
static int other_index(int dir, int c)
{
    static const int h[4] = { 3, 2, 1, 0 }, v[4] = { 1, 0, 3, 2 };
    return (dir & 1) ? v[c] : h[c];
}

/* gap that ring i needs so that it can leave link k */
static int need(const Rings *r, int k, int i)
{
    int a = r->link[k].a, b = r->link[k].b, d = rg_dir(r, a, b), c1, c2, other;
    rg_crossings(d, &c1, &c2);
    other = r->link[k].atop == c1 ? c2 : c1;             /* here b is on top */
    if (i == a) return other;
    return other_index(d, r->link[k].atop);              /* here a is on top */
}

int rg_free(const Rings *r, int i)
{
    int k, deg = 0, ok = 1;
    if (r->out[i]) return 0;
    for (k = 0; k < r->nlink; k++) {
        int a = r->link[k].a, b = r->link[k].b;
        if ((a != i && b != i) || r->out[a] || r->out[b]) continue;
        deg++;
        if (r->gap[i] != need(r, k, i)) ok = 0;
    }
    return !deg || (deg == 1 && ok);
}

void rg_turn(Rings *r, int i, int d)
{
    int k;
    r->gap[i] = (unsigned char)((r->gap[i] + d + 4) & 3);
    for (k = 0; k < r->nlink; k++) {
        int a = r->link[k].a, b = r->link[k].b, j = a == i ? b : b == i ? a : -1;
        if (j >= 0 && !r->out[j]) r->gap[j] = (unsigned char)((r->gap[j] - d + 4) & 3);
    }
}

int rg_done(const Rings *r)
{
    int i;
    for (i = 0; i < r->n; i++) if (!r->out[i]) return 0;
    return 1;
}

/* breadth first search over gap positions and removed rings */
static int encode(const Rings *r)
{
    int i, s = 0;
    for (i = 0; i < r->n; i++) s |= (r->out[i] ? 0 : r->gap[i]) << (2 * i);
    for (i = 0; i < r->n; i++) s |= r->out[i] << (2 * MR + i);
    return s;
}

static void decode(Rings *r, int s)
{
    int i;
    for (i = 0; i < r->n; i++) { r->gap[i] = (s >> (2 * i)) & 3; r->out[i] = (s >> (2 * MR + i)) & 1; }
}

int rg_solve(const Rings *r, int *ring, int *turn)
{
    const int size = 1 << (3 * MR);
    unsigned char *dist = malloc(size), *first = malloc(size);
    int *q = malloc(sizeof(int) * size), head = 0, tail = 0, result = -1, goal = 0, i, t;
    Rings w = *r;
    if (!dist || !first || !q) goto end;
    memset(dist, 255, size);
    for (i = 0; i < r->n; i++) goal |= 1 << (2 * MR + i);
    q[tail++] = encode(r);
    dist[q[0]] = 0;
    while (head < tail) {
        int s = q[head++];
        if (s == goal) {
            result = dist[s];
            if (result && ring) { *ring = first[s] / 3; *turn = first[s] % 3 == 2 ? -1 : first[s] % 3; }
            break;
        }
        for (i = 0; i < r->n; i++)
            for (t = 0; t < 3; t++) {
                int u;
                decode(&w, s);
                if (w.out[i]) continue;
                if (t == 0) { if (!rg_free(&w, i)) continue; w.out[i] = 1; }
                else rg_turn(&w, i, t == 1 ? 1 : -1);
                u = encode(&w);
                if (dist[u] != 255) continue;
                dist[u] = (unsigned char)(dist[s] + 1);
                first[u] = s == q[0] ? (unsigned char)(i * 3 + t) : first[s];
                q[tail++] = u;
            }
    }
end:
    free(dist); free(first); free(q);
    return result;
}

void rg_generate(Rings *r, int level)
{
    static const int lo[3] = { 5, 8, 12 }, hi[3] = { 8, 12, 99 };
    static const int dx[4] = { 1, 0, -1, 0 }, dy[4] = { 0, 1, 0, -1 };
    Rings best;
    int bestscore = -1000, tries;
    for (tries = 0; tries < 24; tries++) {
        int n = level == 0 ? 3 : level == 1 ? 4 + app_rnd(2) : 6 + app_rnd(2), i, k, deg[MR] = { 0 }, guard = 0,
            maxdeg = 0, d, score, freeat = 0;
        memset(r, 0, sizeof *r);
        r->n = 1;
        while (r->n < n && guard++ < 500) {
            int p = app_rnd(r->n), dir = app_rnd(4), X, Y, bad = 0, minx = 0, maxx = 0, miny = 0, maxy = 0;
            if (level == 2 && r->n < 4) p = 0;               /* one ring with three others */
            if (deg[p] >= (level == 2 ? 3 : 2)) continue;
            X = r->x[p] + dx[dir]; Y = r->y[p] + dy[dir];
            for (i = 0; i < r->n; i++) {
                int ax = abs(r->x[i] - X), ay = abs(r->y[i] - Y);
                if (ax + ay == 0 || (ax + ay == 1 && i != p)) bad = 1;
                if (r->x[i] < minx) minx = r->x[i];
                if (r->x[i] > maxx) maxx = r->x[i];
                if (r->y[i] < miny) miny = r->y[i];
                if (r->y[i] > maxy) maxy = r->y[i];
            }
            if (X < minx) minx = X;
            if (X > maxx) maxx = X;
            if (Y < miny) miny = Y;
            if (Y > maxy) maxy = Y;
            if (bad || maxx - minx > 3 || maxy - miny > 4) continue;
            r->x[r->n] = (signed char)X; r->y[r->n] = (signed char)Y;
            k = r->nlink++;
            r->link[k].a = (unsigned char)p; r->link[k].b = (unsigned char)r->n;
            {
                int c1, c2;
                rg_crossings(dir, &c1, &c2);
                r->link[k].atop = (unsigned char)(app_rnd(2) ? c1 : c2);
            }
            deg[p]++; deg[r->n]++;
            r->n++;
        }
        if (r->n < n) continue;
        for (i = 0; i < n; i++) { r->gap[i] = (unsigned char)app_rnd(4); if (deg[i] > maxdeg) maxdeg = deg[i]; }
        for (i = 0; i < n; i++) freeat += rg_free(r, i);
        d = rg_solve(r, NULL, NULL);
        if (d < 0) continue;
        score = 100 - 4 * (d < lo[level] ? lo[level] - d : d > hi[level] ? d - hi[level] : 0) - 3 * freeat;
        if (score > bestscore) { bestscore = score; best = *r; }
        if (d >= lo[level] && d <= hi[level] && !freeat) break;
    }
    if (bestscore > -1000) *r = best;
}
