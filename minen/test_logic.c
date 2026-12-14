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
    int dim[3][3] = { { 9, 9, 10 }, { 16, 16, 40 }, { 16, 22, 72 } };
    for (int lv = 0; lv < 3; lv++) { double worst = 0; int fair = 0;
        for (int i = 0; i < 40; i++) { Field f; memset(&f, 0, sizeof f); f.w = dim[lv][0]; f.h = dim[lv][1]; f.mines = dim[lv][2]; f.seed = i * 77 + 1; int c = (i * 13) % (f.w * f.h);
            double t = now(); mf_place(&f, c); t = now() - t; if (t > worst) worst = t; assert(!f.mine[c] && !f.num[c]); mf_open(&f, c);
            int h; while ((h = mf_hint(&f)) >= 0) { assert(!f.mine[h]); mf_open(&f, h); } fair += mf_won(&f); }
        printf("Minen %d: place max %.2fs, solvable without guessing %d/40\n", lv, worst, fair); }
    return 0; }
