#include "recog.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "glyphs.h"

#define TP 160                      /* max template points */
#define IP 160                      /* resampled ink points */

typedef struct { float x[TP], y[TP]; int n; } Tpl;

static Tpl tpl[MK_NLET][2];
static int tpl_ready;

void rc_clear(RcInk *k) { k->n = 0; k->ns = 0; k->start[0] = 0; }

void rc_begin(RcInk *k, int x, int y)
{
    if (k->ns >= RC_MAXS || k->n >= RC_MAXP) return;
    k->start[k->ns++] = (unsigned short)k->n;
    k->start[k->ns] = (unsigned short)(k->n + 1);
    k->x[k->n] = (short)x; k->y[k->n] = (short)y; k->n++;
}

void rc_add(RcInk *k, int x, int y)
{
    if (k->ns == 0 || k->n >= RC_MAXP) return;
    if (abs(x - k->x[k->n - 1]) + abs(y - k->y[k->n - 1]) < 2) return;
    k->x[k->n] = (short)x; k->y[k->n] = (short)y; k->n++;
    k->start[k->ns] = (unsigned short)k->n;
}

int rc_size(const RcInk *k)
{
    int i, x0 = 99999, x1 = -99999, y0 = 99999, y1 = -99999;
    if (!k->n) return 0;
    for (i = 0; i < k->n; i++) {
        if (k->x[i] < x0) x0 = k->x[i];
        if (k->x[i] > x1) x1 = k->x[i];
        if (k->y[i] < y0) y0 = k->y[i];
        if (k->y[i] > y1) y1 = k->y[i];
    }
    return x1 - x0 > y1 - y0 ? x1 - x0 : y1 - y0;
}

/* ---- skeleton access ------------------------------------------------ */
int rc_nstrokes(int l, int c) { return mk_glyph[l][c][0]; }

int rc_stroke(int l, int c, int s, float *x, float *y, int max)
{
    const unsigned char *g = mk_glyph[l][c];
    int ns = g[0], i, n = 0;
    g++;
    for (i = 0; i < ns; i++) {
        int np = g[0];
        if (i == s) {
            int j;
            for (j = 0; j < np && j < max; j++) { x[j] = (float)g[1 + 2 * j] - 20; y[j] = (float)g[2 + 2 * j] - 20; }
            n = np < max ? np : max;
            break;
        }
        g += 1 + 2 * np;
    }
    return n;
}

/* ---- normalisation --------------------------------------------------- */
/* polyline set -> point cloud, equally spaced, normalised to the unit box (aspect floor 0.3) */
typedef struct { float x[IP + 8], y[IP + 8]; int n; } Cloud;

static void cloud_norm(Cloud *c)
{
    float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f, w, h, m;
    int i;
    for (i = 0; i < c->n; i++) {
        if (c->x[i] < x0) x0 = c->x[i];
        if (c->x[i] > x1) x1 = c->x[i];
        if (c->y[i] < y0) y0 = c->y[i];
        if (c->y[i] > y1) y1 = c->y[i];
    }
    w = x1 - x0; h = y1 - y0; m = w > h ? w : h;
    if (m < 1e-3f) m = 1;
    if (w < 0.3f * m) w = 0.3f * m;
    if (h < 0.3f * m) h = 0.3f * m;
    for (i = 0; i < c->n; i++) {
        c->x[i] = (c->x[i] - (x0 + x1) / 2) / w;
        c->y[i] = (c->y[i] - (y0 + y1) / 2) / h;
    }
}

/* resample polylines: points every `step` along the strokes */
static void sample_stroke(Cloud *c, const float *x, const float *y, int n, float step)
{
    int i;
    if (n == 1 && c->n < IP) { c->x[c->n] = x[0]; c->y[c->n] = y[0]; c->n++; return; }
    for (i = 0; i + 1 < n; i++) {
        float dx = x[i + 1] - x[i], dy = y[i + 1] - y[i], l = sqrtf(dx * dx + dy * dy);
        int k, m = (int)(l / step) + 1;
        for (k = 0; k < m && c->n < IP; k++) {
            c->x[c->n] = x[i] + dx * k / m;
            c->y[c->n] = y[i] + dy * k / m;
            c->n++;
        }
    }
    if (c->n < IP) { c->x[c->n] = x[n - 1]; c->y[c->n] = y[n - 1]; c->n++; }
}

static void tpl_init(void)
{
    int l, c;
    for (l = 0; l < MK_NLET; l++)
        for (c = 0; c < 2; c++) {
            Cloud cl;
            float x[64], y[64];
            int s, ns = rc_nstrokes(l, c), i;
            cl.n = 0;
            for (s = 0; s < ns; s++) {
                int n = rc_stroke(l, c, s, x, y, 64);
                sample_stroke(&cl, x, y, n, 4.0f);
            }
            cloud_norm(&cl);
            tpl[l][c].n = cl.n < TP ? cl.n : TP;
            for (i = 0; i < tpl[l][c].n; i++) { tpl[l][c].x[i] = cl.x[i]; tpl[l][c].y[i] = cl.y[i]; }
        }
    tpl_ready = 1;
}

static float chamfer(const Cloud *a, const Tpl *t)
{
    float sa = 0, st = 0;
    int i, j;
    for (i = 0; i < a->n; i++) {
        float best = 1e9f;
        for (j = 0; j < t->n; j++) {
            float dx = a->x[i] - t->x[j], dy = a->y[i] - t->y[j], d = dx * dx + dy * dy;
            if (d < best) best = d;
        }
        sa += sqrtf(best);
    }
    for (j = 0; j < t->n; j++) {
        float best = 1e9f;
        for (i = 0; i < a->n; i++) {
            float dx = a->x[i] - t->x[j], dy = a->y[i] - t->y[j], d = dx * dx + dy * dy;
            if (d < best) best = d;
        }
        st += sqrtf(best);
    }
    return (sa / (a->n ? a->n : 1) + st / (t->n ? t->n : 1)) / 2;
}

static void ink_cloud(const RcInk *k, Cloud *c)
{
    int s, size = rc_size(k);
    float step = size / 28.0f;
    c->n = 0;
    if (step < 1.0f) step = 1.0f;
    for (s = 0; s < k->ns; s++) {
        float x[RC_MAXP], y[RC_MAXP];
        int i, n = 0, a = k->start[s], b = k->start[s + 1];
        for (i = a; i < b; i++) { x[n] = k->x[i]; y[n] = k->y[i]; n++; }
        if (n) sample_stroke(c, x, y, n, step);
    }
    cloud_norm(c);
}

int rc_recognize(const RcInk *k, int target, float *dist_target, float *dist_best)
{
    Cloud c;
    int l, cs, best = -1;
    float bd = 1e9f, td = 1e9f;
    if (!tpl_ready) tpl_init();
    if (k->n < 2 || rc_size(k) < 12) { if (dist_target) *dist_target = -1; if (dist_best) *dist_best = -1; return -1; }
    ink_cloud(k, &c);
    for (l = 0; l < MK_NLET; l++)
        for (cs = 0; cs < 2; cs++) {
            float d = chamfer(&c, &tpl[l][cs]);
            if (d < bd) { bd = d; best = l; }
            if (l == target && d < td) td = d;
        }
    if (dist_target) *dist_target = target >= 0 ? td : -1;
    if (dist_best) *dist_best = bd;
    return best;
}

#define RC_MAXDIST 0.17f
#define RC_MARGIN  0.012f

int rc_accept(const RcInk *k, int target)
{
    float dt, db;
    int b = rc_recognize(k, target, &dt, &db);
    if (b < 0) return 0;
    if (b == target) return db < RC_MAXDIST + 0.03f;
    return dt < RC_MAXDIST && dt - db < RC_MARGIN;
}
