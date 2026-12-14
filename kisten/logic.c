#include "logic.h"
#include "app.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static void dirs(int n, int *d) { d[0] = -n; d[1] = 1; d[2] = n; d[3] = -1; }

int ks_solved(const Store *s)
{
    int c;
    for (c = 0; c < s->n * s->n; c++) if (s->box[c] && !s->goal[c]) return 0;
    return 1;
}

int ks_step(Store *s, int dir)
{
    int d[4], p, q;
    dirs(s->n, d);
    p = s->player + d[dir];
    if (s->wall[p]) return 0;
    if (s->box[p]) {
        q = p + d[dir];
        if (s->wall[q] || s->box[q]) return 0;
        s->box[p] = 0; s->box[q] = 1; s->player = p;
        return 2;
    }
    s->player = p;
    return 1;
}

int ks_walk(Store *s, int target)
{
    int dist[KC], q[KC], h = 0, t = 0, d[4], i;
    dirs(s->n, d);
    if (s->wall[target] || s->box[target]) return -1;
    memset(dist, -1, sizeof dist);
    dist[s->player] = 0; q[t++] = s->player;
    while (h < t) {
        int c = q[h++];
        for (i = 0; i < 4; i++) {
            int e = c + d[i];
            if (s->wall[e] || s->box[e] || dist[e] >= 0) continue;
            dist[e] = dist[c] + 1; q[t++] = e;
        }
    }
    if (dist[target] < 0) return -1;
    s->player = target;
    return dist[target];
}

static int corner(const Store *s, int c)
{
    int n = s->n, v = s->wall[c - n] || s->wall[c + n], h = s->wall[c - 1] || s->wall[c + 1];
    return v && h && !s->goal[c];
}

int ks_stuck(const Store *s)
{
    int c;
    for (c = 0; c < s->n * s->n; c++) if (s->box[c] && corner(s, c)) return 1;
    return 0;
}

/* ---- search over pushes ------------------------------------------ */
/* a state: nbox box cells (7 bits each, sorted) + smallest cell the player can reach */
typedef struct { uint64_t key; int parent; unsigned short depth; unsigned char from, to; } Node;
#define HBITS 20
#define HSIZE (1 << HBITS)
static int *table;
static Node *nodes;
static int nnodes, cap;

static int open_search(int max)
{
    cap = max;
    table = malloc(HSIZE * sizeof *table);
    nodes = malloc((size_t)max * sizeof *nodes);
    if (!table || !nodes) { free(table); free(nodes); return 0; }
    memset(table, -1, HSIZE * sizeof *table);
    nnodes = 0;
    return 1;
}
static void close_search(void) { free(table); free(nodes); }

static void add(uint64_t key, int parent, int depth, int from, int to)
{
    unsigned i = (unsigned)((key * 0x9e3779b97f4a7c15ULL) >> (64 - HBITS));
    while (table[i] >= 0) {
        if (nodes[table[i]].key == key) return;
        i = (i + 1) & (HSIZE - 1);
    }
    if (nnodes >= cap) return;
    nodes[nnodes].key = key; nodes[nnodes].parent = parent; nodes[nnodes].depth = (unsigned short)depth;
    nodes[nnodes].from = (unsigned char)from; nodes[nnodes].to = (unsigned char)to;
    table[i] = nnodes++;
}

static int reach(const Store *s, const unsigned char *box, int p, unsigned char *seen)
{
    int q[KC], h = 0, t = 0, d[4], i, min = p;
    dirs(s->n, d);
    memset(seen, 0, KC);
    seen[p] = 1; q[t++] = p;
    while (h < t) {
        int c = q[h++];
        for (i = 0; i < 4; i++) {
            int e = c + d[i];
            if (seen[e] || s->wall[e] || box[e]) continue;
            seen[e] = 1; q[t++] = e;
            if (e < min) min = e;
        }
    }
    return min;
}

static uint64_t pack(const Store *s, const unsigned char *box, int p)
{
    uint64_t k = 0;
    int c;
    for (c = 0; c < s->n * s->n; c++) if (box[c]) k = (k << 7) | (unsigned)c;
    return (k << 7) | (unsigned)p;
}

static int unpack(const Store *s, uint64_t k, unsigned char *box)
{
    int p = (int)(k & 127), i;
    memset(box, 0, KC);
    for (i = 0; i < s->nbox; i++) { k >>= 7; box[k & 127] = 1; }
    return p;
}

/* cells from which a single box can still reach some goal */
static void live_cells(const Store *s, unsigned char *live)
{
    int q[KC], h = 0, t = 0, d[4], i, c;
    dirs(s->n, d);
    memset(live, 0, KC);
    for (c = 0; c < s->n * s->n; c++) if (s->goal[c]) { live[c] = 1; q[t++] = c; }
    while (h < t) {
        c = q[h++];
        for (i = 0; i < 4; i++) {
            int b = c + d[i], p = b + d[i];       /* pulled from c to b, player at p */
            if (b < 0 || p < 0 || b >= KC || p >= KC || s->wall[b] || s->wall[p] || live[b]) continue;
            live[b] = 1; q[t++] = b;
        }
    }
}

int ks_hint(const Store *s, int *from, int *to)
{
    unsigned char box[KC], seen[KC], seen2[KC], live[KC];
    int head, d[4], i, c, result = 0;
    dirs(s->n, d);
    if (ks_solved(s)) return 0;
    if (!open_search(500000)) return -1;
    live_cells(s, live);
    memcpy(box, s->box, KC);
    add(pack(s, box, reach(s, box, s->player, seen)), -1, 0, 0, 0);
    for (head = 0; head < nnodes; head++) {
        int p = unpack(s, nodes[head].key, box);
        reach(s, box, p, seen);
        for (c = 0; c < s->n * s->n; c++) {
            if (!box[c]) continue;
            for (i = 0; i < 4; i++) {
                int dst = c + d[i], stand = c - d[i], k, done = 1;
                if (s->wall[dst] || box[dst] || !live[dst] || !seen[stand]) continue;
                box[c] = 0; box[dst] = 1;
                for (k = 0; k < s->n * s->n; k++) if (box[k] && !s->goal[k]) { done = 0; break; }
                if (done) {
                    int j = head;
                    if (nodes[j].parent < 0) { *from = c; *to = dst; }
                    else {
                        while (nodes[nodes[j].parent].parent >= 0) j = nodes[j].parent;
                        *from = nodes[j].from; *to = nodes[j].to;
                    }
                    result = 1;
                    goto end;
                }
                add(pack(s, box, reach(s, box, c, seen2)), head, nodes[head].depth + 1, c, dst);
                box[dst] = 0; box[c] = 1;
            }
        }
    }
    if (nnodes >= cap) result = -1;
end:
    close_search();
    return result;
}

/* ---- generator: search backwards from the solved position --------- */
static int build_room(Store *s)
{
    int n = s->n, x, y, c, inner = 0, walls, first = -1, count = 0;
    unsigned char seen[KC], none[KC] = { 0 };
    memset(s->wall, 0, KC);
    for (y = 0; y < n; y++)
        for (x = 0; x < n; x++)
            if (!x || !y || x == n - 1 || y == n - 1) s->wall[y * n + x] = 1; else inner++;
    walls = inner * (12 + app_rnd(12)) / 100;
    while (walls > 0) {
        c = app_rnd(n * n);
        if (s->wall[c]) continue;
        s->wall[c] = 1; walls--;
        if (walls && app_rnd(2)) {
            int e = c + (app_rnd(2) ? 1 : n);
            if (!s->wall[e]) { s->wall[e] = 1; walls--; }
        }
    }
    for (c = 0; c < n * n; c++) if (!s->wall[c]) { if (first < 0) first = c; count++; }
    if (first < 0) return 0;
    reach(s, none, first, seen);
    for (c = 0; c < n * n; c++) if (!s->wall[c] && !seen[c]) { s->wall[c] = 1; count--; }
    return count >= s->nbox * 3 + 4;
}

static int generate_one(Store *s, int max)
{
    unsigned char box[KC], seen[KC], seen2[KC], done[KC] = { 0 };
    int n = s->n, d[4], i, c, placed = 0, head, deepest = 0, pick = -1, picks = 0, guard = 0;
    dirs(n, d);
    memset(s->goal, 0, KC);
    while (placed < s->nbox && guard++ < 500) {
        c = app_rnd(n * n);
        if (s->wall[c] || s->goal[c]) continue;
        s->goal[c] = 1; placed++;
    }
    if (placed < s->nbox || !open_search(max)) return -1;
    memcpy(box, s->goal, KC);
    for (c = 0; c < n * n; c++) {           /* one start per player region */
        int min, k;
        if (s->wall[c] || box[c] || done[c]) continue;
        min = reach(s, box, c, seen);
        for (k = 0; k < n * n; k++) if (seen[k]) done[k] = 1;
        add(pack(s, box, min), -1, 0, 0, 0);
    }
    for (head = 0; head < nnodes; head++) {
        int p = unpack(s, nodes[head].key, box), off = 0;
        for (c = 0; c < n * n; c++) if (box[c] && !s->goal[c]) off++;
        if (off == s->nbox) {
            if (nodes[head].depth > deepest) { deepest = nodes[head].depth; picks = 0; }
            if (nodes[head].depth == deepest && !app_rnd(++picks)) pick = head;
        }
        reach(s, box, p, seen);
        for (c = 0; c < n * n; c++) {
            if (!box[c]) continue;
            for (i = 0; i < 4; i++) {
                int at = c + d[i], back;            /* player stands at "at" and pulls */
                if (at < 0 || at >= n * n || !seen[at]) continue;
                back = at + d[i];
                if (back < 0 || back >= n * n || s->wall[back] || box[back]) continue;
                box[c] = 0; box[at] = 1;
                add(pack(s, box, reach(s, box, back, seen2)), head, nodes[head].depth + 1, 0, 0);
                box[at] = 0; box[c] = 1;
            }
        }
    }
    if (pick >= 0) {
        int p = unpack(s, nodes[pick].key, s->box), cells[KC], m = 0;
        reach(s, s->box, p, seen);
        for (c = 0; c < n * n; c++) if (seen[c]) cells[m++] = c;
        s->player = cells[app_rnd(m)];
        s->optimal = nodes[pick].depth;
    } else deepest = -1;
    close_search();
    return deepest;
}

void ks_generate(Store *s, int level)
{
    static const int size[3] = { 7, 9, 10 }, boxes[3] = { 3, 4, 5 }, want[3] = { 9, 17, 19 },
                     max[3] = { 40000, 80000, 60000 }, rounds[3] = { 40, 14, 6 };
    Store best, w;
    int bd = -1, t, got = 0;
    memset(&best, 0, sizeof best);
    for (t = 0; t < 400 && (got < rounds[level] || bd < 1); t++) {
        int d;
        memset(&w, 0, sizeof w);
        w.n = size[level]; w.nbox = boxes[level];
        if (!build_room(&w)) continue;
        d = generate_one(&w, max[level]);
        got++;
        if (d > bd) { bd = d; best = w; }
        if (bd >= want[level]) break;
    }
    *s = best;
}
