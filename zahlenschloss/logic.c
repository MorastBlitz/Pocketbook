#include "logic.h"
#include "app.h"
#include <stdio.h>
#include <string.h>

static void score(const unsigned char *code, const unsigned char *g, int len, int *hit, int *near)
{
    int i, j;
    *hit = *near = 0;
    for (i = 0; i < len; i++)
        for (j = 0; j < len; j++)
            if (g[i] == code[j]) { if (i == j) (*hit)++; else (*near)++; }
}

/* all codes with distinct digits */
static int ncodes(int len) { return len == 3 ? 720 : 5040; }
static void code_of(int idx, int len, unsigned char *c)
{
    int used = 0, i, base = ncodes(len);
    for (i = 0; i < len; i++) {
        int k, d;
        base /= 10 - i;
        k = idx / base; idx %= base;
        for (d = 0; d < 10; d++) if (!(used & (1 << d)) && !k--) break;
        c[i] = (unsigned char)d; used |= 1 << d;
    }
}

static int fits(const Lock *l, unsigned mask, const unsigned char *c)
{
    int k, h, n;
    for (k = 0; k < l->ncl; k++) {
        if (!(mask & (1u << k))) continue;
        score(c, l->clue[k], l->len, &h, &n);
        if (h != l->hit[k] || n != l->near[k]) return 0;
    }
    return 1;
}

int zs_count(const Lock *l, unsigned mask)
{
    int i, n = 0;
    unsigned char c[4];
    for (i = 0; i < ncodes(l->len); i++) { code_of(i, l->len, c); n += fits(l, mask, c); }
    return n;
}

static void add(Lock *l, const unsigned char *g)
{
    int h, n;
    memcpy(l->clue[l->ncl], g, 4);
    score(l->code, g, l->len, &h, &n);
    l->hit[l->ncl] = (unsigned char)h; l->near[l->ncl] = (unsigned char)n;
    l->ncl++;
}

void zs_generate(Lock *l, int level)
{
    int len = level == 2 ? 4 : 3, max = level == 2 ? 7 : 6;
    for (;;) {
        int left, k, tries = 0;
        unsigned char g[4];
        memset(l, 0, sizeof *l);
        l->len = len;
        code_of(app_rnd(ncodes(len)), len, l->code);
        if (level == 0) {                   /* one clue without any right digit */
            int h, n;
            do { code_of(app_rnd(ncodes(len)), len, g); score(l->code, g, len, &h, &n); } while (h + n);
            add(l, g);
        }
        left = zs_count(l, (1u << l->ncl) - 1);
        while (left > 1 && l->ncl < max && tries++ < 600) {
            int h, n, now;
            code_of(app_rnd(ncodes(len)), len, g);
            score(l->code, g, len, &h, &n);
            if (!(h + n) || h == len) continue;
            if (h + n >= len && tries < 400) continue;   /* too revealing */
            add(l, g);
            now = zs_count(l, (1u << l->ncl) - 1);
            if (now < left && (now > 1 || l->ncl >= 4)) left = now;
            else l->ncl--;
        }
        if (left != 1) continue;
        for (k = l->ncl - 1; k >= 0; k--) {  /* drop clues that are not needed */
            if (level == 0 && k == 0) continue;
            if (zs_count(l, ((1u << l->ncl) - 1) & ~(1u << k)) == 1) {
                memmove(l->clue[k], l->clue[k + 1], (size_t)(l->ncl - k - 1) * 4);
                memmove(&l->hit[k], &l->hit[k + 1], (size_t)(l->ncl - k - 1));
                memmove(&l->near[k], &l->near[k + 1], (size_t)(l->ncl - k - 1));
                l->ncl--;
            }
        }
        if (level == 0 && zs_count(l, ((1u << l->ncl) - 1) & ~1u) == 1) continue;
        /* random order */
        for (k = l->ncl - 1; k > 0; k--) {
            int j = app_rnd(k + 1);
            unsigned char t[4], h = l->hit[k], n = l->near[k];
            memcpy(t, l->clue[k], 4); memcpy(l->clue[k], l->clue[j], 4); memcpy(l->clue[j], t, 4);
            l->hit[k] = l->hit[j]; l->near[k] = l->near[j]; l->hit[j] = h; l->near[j] = n;
        }
        return;
    }
}

/* fact ids: 0..9 digit absent, 10..19 digit present, 20+d*4+p digit not at p, 60+p*10+d fixed */
int zs_hint(const Lock *l, unsigned char *given, char *out, int size)
{
    int a, b, pass;
    for (pass = 0; pass < 2; pass++)
        for (a = 0; a < l->ncl; a++)
            for (b = pass ? a + 1 : a; b < (pass ? l->ncl : a + 1); b++) {
                unsigned mask = (1u << a) | (1u << b);
                int total = 0, i, d, p, cnt[10] = { 0 }, at[10][4] = { { 0 } }, kind;
                unsigned char c[4];
                char from[48];
                for (i = 0; i < ncodes(l->len); i++) {
                    code_of(i, l->len, c);
                    if (!fits(l, mask, c)) continue;
                    total++;
                    for (p = 0; p < l->len; p++) { cnt[c[p]]++; at[c[p]][p]++; }
                }
                if (pass) snprintf(from, sizeof from, "Aus den Hinweisen %d und %d folgt", a + 1, b + 1);
                else snprintf(from, sizeof from, "Aus Hinweis %d folgt", a + 1);
                for (kind = 0; kind < 4; kind++)
                    for (d = 0; d < 10; d++)
                        for (p = 0; p < (kind >= 2 ? l->len : 1); p++) {
                            int in_clue = 0, pos_in = 0, id;
                            for (i = 0; i < l->len; i++) {
                                if (l->clue[a][i] == d || l->clue[b][i] == d) in_clue = 1;
                                if ((l->clue[a][i] == d && i == p) || (l->clue[b][i] == d && i == p)) pos_in = 1;
                            }
                            if (!in_clue) continue;
                            if (kind == 0) {              /* fixed position */
                                continue;
                            } else if (kind == 1) {       /* absent / present */
                                if (cnt[d] == 0) {
                                    if (given[d]) continue;
                                    given[d] = 1;
                                    snprintf(out, size, "%s: Die %d kommt nicht im Code vor.", from, d);
                                    return 1;
                                }
                                if (cnt[d] == total) {
                                    if (given[10 + d]) continue;
                                    given[10 + d] = 1;
                                    snprintf(out, size, "%s: Die %d kommt im Code vor.", from, d);
                                    return 1;
                                }
                            } else if (kind == 2) {
                                id = 60 + p * 10 + d;
                                if (at[d][p] == total && !given[id]) {
                                    given[id] = 1;
                                    snprintf(out, size, "%s: Die %d steht an Stelle %d.", from, d, p + 1);
                                    return 1;
                                }
                            } else {
                                id = 20 + d * 4 + p;
                                if (at[d][p] == 0 && cnt[d] && pos_in && !given[id]) {
                                    given[id] = 1;
                                    snprintf(out, size, "%s: Die %d steht nicht an Stelle %d.", from, d, p + 1);
                                    return 1;
                                }
                            }
                        }
            }
    return 0;
}
