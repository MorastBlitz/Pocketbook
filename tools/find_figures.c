/* Search mirror symmetric tangram outlines.  Prints layouts and PGM thumbnails. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "logic.h"
static unsigned rng = 7;
void app_srand(unsigned s) { rng = s; }
unsigned app_rand(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
int app_rnd(int n) { return n > 0 ? (int)(app_rand() % (unsigned)n) : 0; }

static int symmetric(const unsigned char *m)
{
    static const int mq[4] = { 0, 3, 2, 1 };
    int x, y, q, minx = TN, maxx = 0;
    for (y = 0; y < TN; y++) for (x = 0; x < TN; x++) for (q = 0; q < 4; q++)
        if (m[(y * TN + x) * 4 + q]) { if (x < minx) minx = x; if (x > maxx) maxx = x; }
    for (y = 0; y < TN; y++) for (x = minx; x <= maxx; x++) for (q = 0; q < 4; q++)
        if (!m[(y * TN + x) * 4 + q] != !m[(y * TN + minx + maxx - x) * 4 + mq[q]]) return 0;
    return 1;
}
int main(int argc, char **argv)
{
    static unsigned char seen[4000][TQ];
    int found = 0, want = argc > 1 ? atoi(argv[1]) : 100;
    long t;
    for (t = 0; t < 3000000 && found < want; t++) {
        Layout l; unsigned char m[TQ]; int i;
        tg_random(&l, 1 + (int)(t % 3));
        tg_centre(&l); tg_mask(&l, m);
        for (i = 0; i < TQ; i++) m[i] = m[i] != 0;
        if (!symmetric(m)) continue;
        for (i = 0; i < found; i++) if (!memcmp(seen[i], m, TQ)) break;
        if (i < found) continue;
        memcpy(seen[found], m, TQ);
        for (i = 0; i < NP; i++) printf("%d %d %d %d ", l.p[i].x, l.p[i].y, l.p[i].rot, l.p[i].flip);
        printf("\n"); fflush(stdout);
        found++;
    }
    fprintf(stderr, "%d figures in %ld tries\n", found, t);
    return 0;
}
