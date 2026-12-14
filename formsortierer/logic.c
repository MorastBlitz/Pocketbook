#include "logic.h"
#include "app.h"
#include <stdlib.h>
#include <string.h>

static int run(const Tubes *t, int a)
{
    int n = t->cnt[a], r = 0;
    while (r < n && t->s[a][n - 1 - r] == t->s[a][n - 1]) r++;
    return r;
}

int fs_can(const Tubes *t, int a, int b)
{
    int r, free_;
    if (a == b || !t->cnt[a]) return 0;
    free_ = t->cap - t->cnt[b];
    if (!free_) return 0;
    if (t->cnt[b] && t->s[b][t->cnt[b] - 1] != t->s[a][t->cnt[a] - 1]) return 0;
    r = run(t, a);
    return r < free_ ? r : free_;
}

void fs_move(Tubes *t, int a, int b)
{
    int k = fs_can(t, a, b);
    while (k--) {
        t->s[b][t->cnt[b]++] = t->s[a][--t->cnt[a]];
        t->s[a][t->cnt[a]] = 0;
    }
}

int fs_solved(const Tubes *t)
{
    int i;
    for (i = 0; i < t->n; i++)
        if (t->cnt[i] && (t->cnt[i] != t->cap || run(t, i) != t->cap)) return 0;
    return 1;
}

/* ---- depth first search with a table of visited positions ---------- */
#define HSIZE (1 << 19)
static unsigned long long *seen;
static int nodes, limit;
#define MAXD 320
static unsigned char path_a[MAXD], path_b[MAXD];
static int path_len;
/* the solution found last: hints follow it as long as the player does */
static unsigned long long cache_key;
static int cache_i;

static unsigned long long key(const Tubes *t)       /* independent of the tube order */
{
    unsigned long long sum = 0;
    int i, j;
    for (i = 0; i < t->n; i++) {
        unsigned long long h = 1469598103934665603ULL;
        for (j = 0; j < t->cnt[i]; j++) h = (h ^ (t->s[i][j] + 1)) * 1099511628211ULL;
        h ^= h >> 29; h *= 0xbf58476d1ce4e5b9ULL; h ^= h >> 32;
        sum += h;
    }
    return sum ? sum : 1;
}

static int visit(unsigned long long k)
{
    unsigned i = (unsigned)k & (HSIZE - 1), j;
    for (j = 0; j < 24; j++, i = (i + 1) & (HSIZE - 1)) {
        if (seen[i] == k) return 0;
        if (!seen[i]) { seen[i] = k; return 1; }
    }
    return 1;
}

static int dfs(const Tubes *t, int depth)
{
    struct { signed char a, b; short score; } m[MT * MT];
    int a, b, n = 0, i, j;
    if (fs_solved(t)) { path_len = depth; return 1; }
    if (++nodes > limit || depth >= MAXD) return 0;
    for (a = 0; a < t->n; a++) {
        int r = run(t, a), used_empty = 0;
        if (!t->cnt[a]) continue;
        if (r == t->cap) continue;
        for (b = 0; b < t->n; b++) {
            int k = fs_can(t, a, b), score;
            if (!k) continue;
            if (!t->cnt[b]) {
                if (used_empty || r == t->cnt[a]) continue;
                used_empty = 1;
                score = 10 + (k == r ? 5 : 0);
            } else {
                score = 40 + (k == r ? 30 : 0) + (k == t->cnt[a] ? 20 : 0) + (t->cnt[b] + k == t->cap ? 10 : 0) +
                        (run(t, b) == t->cnt[b] ? 15 : 0);
            }
            m[n].a = (signed char)a; m[n].b = (signed char)b; m[n].score = (short)score; n++;
        }
    }
    for (i = 0; i < n; i++) {
        int best = i;
        Tubes u;
        for (j = i + 1; j < n; j++) if (m[j].score > m[best].score) best = j;
        { __typeof__(m[0]) x = m[i]; m[i] = m[best]; m[best] = x; }
        u = *t;
        fs_move(&u, m[i].a, m[i].b);
        if (!visit(key(&u))) continue;
        if (dfs(&u, depth + 1)) { path_a[depth] = (unsigned char)m[i].a; path_b[depth] = (unsigned char)m[i].b; return 1; }
        if (nodes > limit) return 0;
    }
    return 0;
}

static unsigned long long exact_key(const Tubes *t)
{
    const unsigned char *p = (const unsigned char *)t;
    unsigned long long h = 1469598103934665603ULL;
    size_t i;
    for (i = 0; i < sizeof *t; i++) h = (h ^ p[i]) * 1099511628211ULL;
    return h;
}

static int search(const Tubes *t, int max)
{
    int r;
    if (!seen) seen = malloc(HSIZE * sizeof *seen);
    if (!seen) return -1;
    memset(seen, 0, HSIZE * sizeof *seen);
    nodes = 0; limit = max;
    visit(key(t));
    r = dfs(t, 0);
    return r ? 1 : (nodes > limit ? -1 : 0);
}

int fs_solve(const Tubes *t, int *a, int *b)
{
    Tubes u;
    if (fs_solved(t)) return 0;
    if (!(cache_i < path_len && exact_key(t) == cache_key)) {
        int r = search(t, 300000);
        if (r != 1) { path_len = 0; return r; }
        cache_i = 0;
    }
    if (a) *a = path_a[cache_i];
    if (b) *b = path_b[cache_i];
    u = *t;
    fs_move(&u, path_a[cache_i], path_b[cache_i]);
    cache_key = exact_key(&u);
    cache_i++;
    return 1;
}

void fs_deal(Tubes *t, int shapes, int cap)
{
    unsigned char bag[MT * MC];
    int i, j, total = shapes * cap, tries;
    for (tries = 0; tries < 60; tries++) {
        memset(t, 0, sizeof *t);
        t->n = (unsigned char)(shapes + 2); t->cap = (unsigned char)cap;
        for (i = 0; i < total; i++) bag[i] = (unsigned char)(i / cap);
        for (i = total - 1; i > 0; i--) { unsigned char x; j = app_rnd(i + 1); x = bag[i]; bag[i] = bag[j]; bag[j] = x; }
        for (i = 0; i < total; i++) { t->s[i / cap][i % cap] = bag[i]; t->cnt[i / cap]++; }
        if (search(t, 60000) == 1) { path_len = 0; return; }
    }
    /* fall back: mix a solved board with moves that can be taken back */
    memset(t, 0, sizeof *t);
    t->n = (unsigned char)(shapes + 2); t->cap = (unsigned char)cap;
    for (i = 0; i < shapes; i++) { t->cnt[i] = (unsigned char)cap; for (j = 0; j < cap; j++) t->s[i][j] = (unsigned char)i; }
    for (i = 0; i < 4000; i++) {
        int a = app_rnd(t->n), b = app_rnd(t->n), r, k;
        if (a == b || !t->cnt[a] || t->cnt[b] == cap) continue;
        r = run(t, a);
        k = 1 + app_rnd(r);
        if (k > cap - t->cnt[b]) k = cap - t->cnt[b];
        if (k == r && r < t->cnt[a]) k--;
        while (k-- > 0) { t->s[b][t->cnt[b]++] = t->s[a][--t->cnt[a]]; t->s[a][t->cnt[a]] = 0; }
    }
}
