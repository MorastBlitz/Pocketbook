/* Host test: perturbed skeletons must be recognised as their own letter. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "recog.h"
#include "data.h"

static double rnd(void) { return rand() / (double)RAND_MAX; }

static void write_letter(RcInk *k, int l, int c, double jit, double scale, double rot, int sx, int sy)
{
    int s, ns = rc_nstrokes(l, c);
    double sc = scale * 3.0, ca = cos(rot), sa = sin(rot);
    double wob = (rnd() - .5) * 2 * jit * 3;
    rc_clear(k);
    for (s = 0; s < ns; s++) {
        float x[64], y[64];
        int n = rc_stroke(l, c, s, x, y, 64), i, j;
        for (i = 0; i + 1 < n || i == 0; i++) {
            int steps = n == 1 ? 1 : 6;
            for (j = 0; j < steps; j++) {
                double fx = n == 1 ? x[0] : x[i] + (x[i + 1] - x[i]) * j / steps;
                double fy = n == 1 ? y[0] : y[i] + (y[i + 1] - y[i]) * j / steps;
                double px = (fx - 50) * sc, py = (fy - 50) * sc;
                double qx = px * ca - py * sa + sx + (rnd() - .5) * jit * 30 + wob;
                double qy = px * sa + py * ca + sy + (rnd() - .5) * jit * 30;
                if (i == 0 && j == 0) rc_begin(k, (int)qx, (int)qy); else rc_add(k, (int)qx, (int)qy);
            }
            if (n == 1) break;
        }
        { double fx = (x[n - 1] - 50) * sc, fy = (y[n - 1] - 50) * sc;
          rc_add(k, (int)(fx * ca - fy * sa + sx), (int)(fx * sa + fy * ca + sy)); }
    }
}

int main(void)
{
    int l, c, t, ok = 0, tot = 0, fails_per[MK_NLET] = {0};
    int conf[MK_NLET][MK_NLET] = {{0}};
    RcInk k;
    srand(7);
    for (l = 0; l < MK_NLET; l++)
        for (c = 0; c < 2; c++)
            for (t = 0; t < 40; t++) {
                double jit = 0.35 + rnd() * 0.45;                   /* hand tremor, in px*30 units */
                write_letter(&k, l, c, jit, 0.8 + rnd() * 0.6, (rnd() - .5) * 0.35, 400, 400);
                tot++;
                if (rc_accept(&k, l)) ok++;
                else {
                    int b = rc_recognize(&k, l, NULL, NULL);
                    fails_per[l]++;
                    if (b >= 0) conf[l][b]++;
                }
            }
    printf("accepted %d / %d (%.1f%%)\n", ok, tot, ok * 100.0 / tot);
    for (l = 0; l < MK_NLET; l++) {
        if (fails_per[l] > 4) {
            int b, best = -1;
            for (b = 0; b < MK_NLET; b++) if (conf[l][b] > (best < 0 ? 0 : conf[l][best])) best = b;
            printf("  %s: %d/80 failed, mostly read as %s\n", mk_letters[l].up, fails_per[l], best >= 0 ? mk_letters[best].up : "?");
        }
    }
    /* false accepts: a letter drawn as l accepted as another letter m? */
    { int fa = 0, ft = 0, m;
      for (l = 0; l < MK_NLET; l++)
        for (m = 0; m < MK_NLET; m++) {
            if (l == m) continue;
            for (t = 0; t < 3; t++) {
                write_letter(&k, l, t % 2, 0.5, 1.0, 0, 400, 400);
                ft++;
                if (rc_accept(&k, m)) { fa++; if (fa < 25) printf("  false accept: wrote %s, accepted as %s\n", mk_letters[l].up, mk_letters[m].up); }
            }
        }
      printf("false accepts: %d / %d\n", fa, ft); }
    return 0;
}
