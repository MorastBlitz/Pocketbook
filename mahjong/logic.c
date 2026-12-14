#include <stdlib.h>
#include <string.h>
#include "logic.h"

const char *const layout_names[NLAYOUTS] = { "Pyramide", "Festung", "Schildkr\xC3\xB6te" };

static unsigned rnd(Mahjong *m)
{
    unsigned x = m->rng ? m->rng : 0x9e3779b9u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return m->rng = x;
}
static int rr(Mahjong *m, int n) { return (int)(rnd(m) % (unsigned)n); }

static void add(Mahjong *m, int x2, int y2, int z)
{
    m->x[m->n] = x2; m->y[m->n] = y2; m->z[m->n] = z; m->n++;
}

/* rectangle of tiles in tile units (c0..c1, r0..r1), with optional half offsets */
static void rect(Mahjong *m, int c0, int c1, int r0, int r1, int z, int hx, int hy)
{
    int r, c;
    for (r = r0; r <= r1; r++)
        for (c = c0; c <= c1; c++) add(m, 2 * c + hx, 2 * r + hy, z);
}

static void build_layout(Mahjong *m, int layout)
{
    m->n = 0;
    switch (layout) {
      case L_PYRAMIDE:                 /* 84 tiles, 6 x 8 base */
        rect(m, 0, 5, 0, 7, 0, 0, 0);
        rect(m, 1, 4, 1, 6, 1, 0, 0);
        rect(m, 2, 3, 2, 5, 2, 0, 0);
        rect(m, 2, 3, 3, 4, 3, 0, 0);
        break;
      case L_FESTUNG:                  /* 136 tiles, 8 x 10 base */
        rect(m, 0, 7, 0, 9, 0, 0, 0);
        rect(m, 1, 6, 2, 7, 1, 0, 0);
        rect(m, 2, 5, 3, 6, 2, 0, 0);
        rect(m, 3, 4, 4, 5, 3, 0, 0);
        break;
      default: {                       /* the traditional turtle, 144 tiles */
        static const int widths[8] = { 12, 8, 10, 12, 12, 10, 8, 12 };
        int r;
        for (r = 0; r < 8; r++) {
            int c0 = 1 + (12 - widths[r]) / 2;
            rect(m, c0, c0 + widths[r] - 1, r, r, 0, 0, 0);
        }
        add(m, 0, 7, 0);               /* left end, between rows 3 and 4 */
        add(m, 26, 7, 0);              /* right ends */
        add(m, 28, 7, 0);
        rect(m, 4, 9, 1, 6, 1, 0, 0);
        rect(m, 5, 8, 2, 5, 2, 0, 0);
        rect(m, 6, 7, 3, 4, 3, 0, 0);
        add(m, 13, 7, 4);              /* the top stone */
        break;
      }
    }
    {
        int i;
        m->w2 = m->h2 = m->zmax = 0;
        for (i = 0; i < m->n; i++) {
            if (m->x[i] + 2 > m->w2) m->w2 = m->x[i] + 2;
            if (m->y[i] + 2 > m->h2) m->h2 = m->y[i] + 2;
            if (m->z[i] > m->zmax) m->zmax = m->z[i];
        }
    }
}

int mj_free(const Mahjong *m, int i)
{
    int j, left = 0, right = 0;
    if (!m->present[i]) return 0;
    for (j = 0; j < m->n; j++) {
        int dx, dy;
        if (j == i || !m->present[j]) continue;
        dx = m->x[j] - m->x[i];
        dy = m->y[j] - m->y[i];
        if (m->z[j] == m->z[i] + 1 && dx > -2 && dx < 2 && dy > -2 && dy < 2) return 0;
        if (m->z[j] == m->z[i] && dy > -2 && dy < 2) {
            if (dx == -2 || dx == -1) left = 1;
            if (dx == 2 || dx == 1) right = 1;
        }
    }
    return !(left && right);
}

int mj_match(const Mahjong *m, int a, int b)
{
    return a != b && m->kind[a] == m->kind[b];
}

/* Fill the positions in 'which' (count n) with the given pair kinds so that
 * the result can be solved: simulate removing free pairs from a full board
 * and give each removed pair the next kind. */
static int deal(Mahjong *m, const int *which, int n, const int *pair_kind, const int *pair_var)
{
    int tries;
    for (tries = 0; tries < 200; tries++) {
        int i, k, ok = 1;
        int saved_present[MJ_MAX];
        memcpy(saved_present, m->present, sizeof saved_present);
        for (i = 0; i < n; i++) m->present[which[i]] = 1;
        for (k = 0; k < n / 2 && ok; k++) {
            int freel[MJ_MAX], nf = 0, a, b;
            for (i = 0; i < n; i++)
                if (m->present[which[i]] && mj_free(m, which[i])) freel[nf++] = which[i];
            if (nf < 2) { ok = 0; break; }
            a = freel[rr(m, nf)];
            do b = freel[rr(m, nf)]; while (b == a);
            m->kind[a] = m->kind[b] = pair_kind[k];
            m->var[a] = pair_var[2 * k];
            m->var[b] = pair_var[2 * k + 1];
            m->present[a] = m->present[b] = 0;
        }
        if (ok) {
            for (i = 0; i < n; i++) m->present[which[i]] = 1;
            return 1;
        }
        memcpy(m->present, saved_present, sizeof saved_present);
    }
    return 0;
}

void mj_new(Mahjong *m, int layout, unsigned seed)
{
    int pairs[72], pv[144], i, k, np = 0, which[MJ_MAX];
    memset(m, 0, sizeof *m);
    m->rng = seed ? seed : 1;
    m->layout = layout;
    build_layout(m, layout);
    /* 34 normal kinds x 2 pairs, flowers 2 pairs, seasons 2 pairs */
    for (k = 0; k < 34; k++) { pairs[np++] = k; pairs[np++] = k; }
    pairs[np++] = K_BLUME; pairs[np++] = K_BLUME;
    pairs[np++] = K_ZEIT; pairs[np++] = K_ZEIT;
    for (i = np - 1; i > 0; i--) { int j = rr(m, i + 1), t = pairs[i]; pairs[i] = pairs[j]; pairs[j] = t; }
    /* variants: flowers/seasons get distinct pictures 0..3 */
    {
        int fl = 0, se = 0;
        for (i = 0; i < m->n / 2; i++) {
            if (pairs[i] == K_BLUME) { pv[2 * i] = fl++ % 4; pv[2 * i + 1] = fl++ % 4; }
            else if (pairs[i] == K_ZEIT) { pv[2 * i] = se++ % 4; pv[2 * i + 1] = se++ % 4; }
            else pv[2 * i] = pv[2 * i + 1] = 0;
        }
    }
    for (i = 0; i < m->n; i++) which[i] = i;
    while (!deal(m, which, m->n, pairs, pv)) ;
    m->left = m->n;
}

int mj_remove(Mahjong *m, int a, int b)
{
    if (!mj_free(m, a) || !mj_free(m, b) || !mj_match(m, a, b)) return 0;
    m->present[a] = m->present[b] = 0;
    m->undo[m->nundo++] = a;
    m->undo[m->nundo++] = b;
    m->left -= 2;
    return 1;
}

int mj_undo(Mahjong *m)
{
    if (m->nundo < 2) return 0;
    m->present[m->undo[--m->nundo]] = 1;
    m->present[m->undo[--m->nundo]] = 1;
    m->left += 2;
    return 1;
}

int mj_count_moves(const Mahjong *m, int *ha, int *hb)
{
    int i, j, n = 0, fr[MJ_MAX], nf = 0;
    for (i = 0; i < m->n; i++) if (mj_free(m, i)) fr[nf++] = i;
    for (i = 0; i < nf; i++)
        for (j = i + 1; j < nf; j++)
            if (mj_match(m, fr[i], fr[j])) {
                if (n == 0 && ha) { *ha = fr[i]; *hb = fr[j]; }
                n++;
            }
    return n;
}

int mj_shuffle(Mahjong *m)
{
    int which[MJ_MAX], kinds[MJ_MAX], vars[MJ_MAX], pk[72], pv[144], n = 0, i, j, np = 0;
    for (i = 0; i < m->n; i++)
        if (m->present[i]) { which[n] = i; kinds[n] = m->kind[i]; vars[n] = m->var[i]; n++; }
    /* group remaining tiles into pairs of equal kind */
    for (i = 0; i < n; i++) {
        if (kinds[i] < 0) continue;
        for (j = i + 1; j < n; j++)
            if (kinds[j] == kinds[i]) {
                pk[np] = kinds[i]; pv[2 * np] = vars[i]; pv[2 * np + 1] = vars[j]; np++;
                kinds[j] = -1;
                break;
            }
        kinds[i] = -1;
    }
    for (i = np - 1; i > 0; i--) {
        int k = rr(m, i + 1), t = pk[i], a = pv[2 * i], b = pv[2 * i + 1];
        pk[i] = pk[k]; pv[2 * i] = pv[2 * k]; pv[2 * i + 1] = pv[2 * k + 1];
        pk[k] = t; pv[2 * k] = a; pv[2 * k + 1] = b;
    }
    for (i = 0; i < n; i++) m->present[which[i]] = 0;
    if (!deal(m, which, n, pk, pv)) {
        for (i = 0; i < n; i++) m->present[which[i]] = 1;
        return 0;
    }
    m->nundo = 0;                     /* old moves no longer fit the new deal */
    return 1;
}
