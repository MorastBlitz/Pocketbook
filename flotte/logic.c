#include "logic.h"
#include "app.h"
#include <string.h>

const int ship_len[NSHIP] = { 5, 4, 3, 3, 2 };
const char *const ship_name[NSHIP] = { "Tr\xC3\xA4ger", "Schlachtschiff", "Kreuzer", "U-Boot", "Zerst\xC3\xB6rer" };

static int covers(Ship s, int len, int x, int y)
{
    if (s.x < 0) return 0;
    if (s.vert) return x == s.x && y >= s.y && y < s.y + len;
    return y == s.y && x >= s.x && x < s.x + len;
}

int fl_ship_at(const Fleet *f, int c)
{
    int i;
    for (i = 0; i < NSHIP; i++) if (covers(f->s[i], ship_len[i], c % FN, c / FN)) return i;
    return -1;
}

int fl_fits(const Fleet *f, int i, Ship s)
{
    int k, j, dx, dy;
    for (k = 0; k < ship_len[i]; k++) {
        int x = s.x + (s.vert ? 0 : k), y = s.y + (s.vert ? k : 0);
        if (x < 0 || y < 0 || x >= FN || y >= FN) return 0;
        for (j = 0; j < NSHIP; j++) {
            if (j == i) continue;
            for (dx = -1; dx <= 1; dx++)
                for (dy = -1; dy <= 1; dy++)
                    if (covers(f->s[j], ship_len[j], x + dx, y + dy)) return 0;
        }
    }
    return 1;
}

void fl_random(Fleet *f)
{
    int i, t;
again:
    for (i = 0; i < NSHIP; i++) f->s[i].x = -1;
    for (i = 0; i < NSHIP; i++) {
        for (t = 0; t < 200; t++) {
            Ship s;
            s.x = (signed char)app_rnd(FN); s.y = (signed char)app_rnd(FN); s.vert = (signed char)app_rnd(2);
            if (fl_fits(f, i, s)) { f->s[i] = s; break; }
        }
        if (t == 200) goto again;
    }
}

int fl_sunk(const Fleet *f, int i)
{
    int k;
    for (k = 0; k < ship_len[i]; k++) {
        int x = f->s[i].x + (f->s[i].vert ? 0 : k), y = f->s[i].y + (f->s[i].vert ? k : 0);
        if (!f->shot[y * FN + x]) return 0;
    }
    return 1;
}

int fl_lost(const Fleet *f)
{
    int i;
    for (i = 0; i < NSHIP; i++) if (!fl_sunk(f, i)) return 0;
    return 1;
}

int fl_shoot(Fleet *f, int c)
{
    int i = fl_ship_at(f, c), k, dx, dy;
    f->shot[c] = 1;
    if (i < 0) return 0;
    if (!fl_sunk(f, i)) return 1;
    for (k = 0; k < ship_len[i]; k++) {
        int x = f->s[i].x + (f->s[i].vert ? 0 : k), y = f->s[i].y + (f->s[i].vert ? k : 0);
        for (dx = -1; dx <= 1; dx++)
            for (dy = -1; dy <= 1; dy++)
                if (x + dx >= 0 && y + dy >= 0 && x + dx < FN && y + dy < FN) f->shot[(y + dy) * FN + x + dx] = 1;
    }
    return 2;
}

/* what the shooter knows: 0 open, 1 water or sunk, 2 hit on a floating ship */
static void view(const Fleet *f, unsigned char *v)
{
    int c, i;
    for (c = 0; c < FC; c++) {
        i = fl_ship_at(f, c);
        v[c] = !f->shot[c] ? 0 : (i >= 0 && !fl_sunk(f, i)) ? 2 : 1;
    }
}

int fl_target(const Fleet *f, int level)
{
    unsigned char v[FC];
    int c, i, k, d, hits = 0, best = -1, n = 0;
    long score[FC] = { 0 }, top = -1;
    view(f, v);
    for (c = 0; c < FC; c++) hits += v[c] == 2;
    if (level < 2) {
        /* follow up a hit (the easy captain forgets that half of the time) */
        if (hits && (level == 1 || app_rnd(2))) {
            for (c = 0; c < FC; c++) {
                static const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
                if (v[c] != 2) continue;
                for (d = 0; d < 4; d++) {
                    int x = c % FN + dx[d], y = c / FN + dy[d], bx = c % FN - dx[d], by = c / FN - dy[d], s = 10;
                    if (x < 0 || y < 0 || x >= FN || y >= FN || v[y * FN + x]) continue;
                    if (level == 1) {
                        int diag = (dx[d] && ((y > 0 && v[(y - 1) * FN + c % FN] == 2) || (y < 9 && v[(y + 1) * FN + c % FN] == 2)));
                        if (bx >= 0 && by >= 0 && bx < FN && by < FN && v[by * FN + bx] == 2) s = 50;
                        if (diag) s = 1;
                    }
                    if (s > score[y * FN + x]) score[y * FN + x] = s;
                }
            }
        }
        for (c = 0; c < FC; c++) if (score[c] > top && !v[c]) top = score[c];
        if (top <= 0) {
            for (c = 0; c < FC; c++) score[c] = level == 1 && ((c % FN + c / FN) & 1) ? 0 : 1;
            top = -1;
            for (c = 0; c < FC; c++) if (!v[c] && score[c] > top) top = score[c];
        }
    } else {
        /* count all positions of the floating ships that agree with what is known */
        for (i = 0; i < NSHIP; i++) {
            if (fl_sunk(f, i)) continue;
            for (c = 0; c < FC; c++)
                for (d = 0; d < 2; d++) {
                    int len = ship_len[i], covered = 0, ok = 1;
                    long w;
                    if ((d ? c / FN : c % FN) + len > FN) continue;
                    for (k = 0; k < len; k++) {
                        int e = c + k * (d ? FN : 1);
                        if (v[e] == 1) { ok = 0; break; }
                        covered += v[e] == 2;
                    }
                    if (!ok || covered == len) continue;
                    w = 1;
                    for (k = 0; k < covered; k++) w *= 40;
                    for (k = 0; k < len; k++) score[c + k * (d ? FN : 1)] += w;
                }
        }
        for (c = 0; c < FC; c++) if (!v[c] && score[c] > top) top = score[c];
    }
    for (c = 0; c < FC; c++)
        if (!v[c] && score[c] == top && !app_rnd(++n)) best = c;
    return best;
}
