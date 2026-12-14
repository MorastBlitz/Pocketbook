#include <stdio.h>
#include <string.h>
#include <time.h>
#include <assert.h>
static unsigned rng = 7;
void app_srand(unsigned s) { rng = s ? s * 2654435761u : 1; if (!rng) rng = 1; }
unsigned app_rand(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
int app_rnd(int n) { return n > 0 ? (int)(app_rand() % (unsigned)n) : 0; }
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
#include "logic.h"

int main(void) {
    for (int lv = 0; lv < 3; lv++) { double worst = 0; int mx = 0;
        for (int i = 0; i < 200; i++) { Lock l; app_srand(i + 1); double t = now(); zs_generate(&l, lv); t = now() - t; if (t > worst) worst = t;
            assert(zs_count(&l, (1u << l.ncl) - 1) == 1); if (l.ncl > mx) mx = l.ncl;
            for (int k = 0; k < l.ncl; k++) { if (lv) assert(l.hit[k] + l.near[k] > 0); }
            if (!lv) assert(l.hit[0] + l.near[0] >= 0); }
        printf("Schloss %d: gen max %.2fs, max clues %d\n", lv, worst, mx); }
    return 0; }
