#include "logic.h"
#include "app.h"
#include <stdlib.h>
#include <string.h>

int mf_neigh(const Field *f, int c, int *out)
{
    int x = c % f->w, y = c / f->w, dx, dy, n = 0;
    for (dy = -1; dy <= 1; dy++)
        for (dx = -1; dx <= 1; dx++) {
            int X = x + dx, Y = y + dy;
            if ((dx || dy) && X >= 0 && Y >= 0 && X < f->w && Y < f->h) out[n++] = Y * f->w + X;
        }
    return n;
}

void mf_open(Field *f, int c)
{
    int stack[MCELLS * 9], sp = 0, nb[8], i, n;
    stack[sp++] = c;
    while (sp) {
        c = stack[--sp];
        if (f->st[c] != C_HIDDEN) continue;
        f->st[c] = C_OPEN;
        if (f->num[c] || f->mine[c]) continue;
        n = mf_neigh(f, c, nb);
        for (i = 0; i < n; i++) if (f->st[nb[i]] == C_HIDDEN) stack[sp++] = nb[i];
    }
}

int mf_won(const Field *f)
{
    int c;
    for (c = 0; c < f->w * f->h; c++) if (!f->mine[c] && f->st[c] != C_OPEN) return 0;
    return 1;
}

/* ---- solver -------------------------------------------------------- */
/* know: 0 unknown, 1 mine, 2 safe */
typedef struct { short cell[8]; int n, need; } Cons;

static int constraint(const Field *f, const unsigned char *know, int c, Cons *k)
{
    int nb[8], i, n = mf_neigh(f, c, nb);
    if (f->st[c] != C_OPEN) return 0;
    k->n = 0; k->need = f->num[c];
    for (i = 0; i < n; i++) {
        if (f->st[nb[i]] == C_OPEN) continue;
        if (know[nb[i]] == 1) k->need--;
        else if (!know[nb[i]]) k->cell[k->n++] = (short)nb[i];
    }
    return k->n > 0;
}

/* one round of deductions; returns number of new facts */
static int deduce(const Field *f, unsigned char *know)
{
    int c, d, i, j, found = 0, total = f->w * f->h;
    for (c = 0; c < total; c++) {
        Cons a;
        if (!constraint(f, know, c, &a)) continue;
        if (a.need == 0 || a.need == a.n) {
            for (i = 0; i < a.n; i++) { know[a.cell[i]] = a.need ? 1 : 2; found++; }
            continue;
        }
        for (d = 0; d < total; d++) {          /* subset rule */
            Cons b;
            int dx = d % f->w - c % f->w, dy = d / f->w - c / f->w, rest[8], nr = 0, need;
            if (d == c || dx < -2 || dx > 2 || dy < -2 || dy > 2) continue;
            if (!constraint(f, know, c, &a)) break;
            if (!constraint(f, know, d, &b) || b.n <= a.n) continue;
            for (i = 0; i < a.n; i++) {
                for (j = 0; j < b.n; j++) if (a.cell[i] == b.cell[j]) break;
                if (j == b.n) break;
            }
            if (i < a.n) continue;
            for (j = 0; j < b.n; j++) {
                for (i = 0; i < a.n; i++) if (a.cell[i] == b.cell[j]) break;
                if (i == a.n) rest[nr++] = b.cell[j];
            }
            need = b.need - a.need;
            if (need == 0 || need == nr)
                for (i = 0; i < nr; i++) { know[rest[i]] = need ? 1 : 2; found++; }
        }
    }
    if (!found) {                              /* count all mines */
        int known = 0, unknown = 0;
        for (c = 0; c < total; c++) if (f->st[c] != C_OPEN) { if (know[c] == 1) known++; else if (!know[c]) unknown++; }
        if (unknown && (known == f->mines || f->mines - known == unknown)) {
            int v = known == f->mines ? 2 : 1;
            for (c = 0; c < total; c++) if (f->st[c] != C_OPEN && !know[c]) { know[c] = (unsigned char)v; found++; }
        }
    }
    return found;
}

static int solvable(const Field *start, int first)
{
    static Field f;
    static unsigned char know[MCELLS];
    int c;
    f = *start;
    memset(know, 0, sizeof know);
    mf_open(&f, first);
    for (;;) {
        int progress = deduce(&f, know);
        for (c = 0; c < f.w * f.h; c++) if (know[c] == 2 && f.st[c] != C_OPEN) mf_open(&f, c);
        if (mf_won(&f)) return 1;
        if (!progress) return 0;
    }
}

void mf_place(Field *f, int first)
{
    int try, c, i, total = f->w * f->h, nb[8];
    app_srand(f->seed + (unsigned)first);
    for (try = 0; try < 400; try++) {
        int left = f->mines;
        memset(f->mine, 0, sizeof f->mine);
        while (left) {
            c = app_rnd(total);
            if (f->mine[c] || (abs(c % f->w - first % f->w) <= 1 && abs(c / f->w - first / f->w) <= 1)) continue;
            f->mine[c] = 1;
            left--;
        }
        for (c = 0; c < total; c++) {
            int n = mf_neigh(f, c, nb);
            f->num[c] = 0;
            for (i = 0; i < n; i++) f->num[c] += f->mine[nb[i]];
        }
        if (solvable(f, first)) break;
    }
    f->placed = 1;
}

int mf_hint(const Field *f)
{
    unsigned char know[MCELLS];
    int c;
    memset(know, 0, sizeof know);
    for (;;) {
        int progress = deduce(f, know);
        for (c = 0; c < f->w * f->h; c++) if (know[c] == 2 && f->st[c] != C_OPEN) return c;
        if (!progress) return -1;
    }
}
