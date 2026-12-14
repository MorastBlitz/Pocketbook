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
    for (int lv = 0; lv < 3; lv++) { double worst = 0; int mn = 999, mx = 0;
        for (int i = 0; i < 30; i++) { Rings r; app_srand(i + 1); double t = now(); rg_generate(&r, lv); t = now() - t; if (t > worst) worst = t;
            int d = rg_solve(&r, 0, 0); assert(d > 0); if (d < mn) mn = d; if (d > mx) mx = d;
            while (!rg_done(&r)) { int a, tn; int k = rg_solve(&r, &a, &tn); assert(k > 0); if (tn) rg_turn(&r, a, tn); else { assert(rg_free(&r, a)); r.out[a] = 1; } assert(rg_solve(&r, 0, 0) == k - 1); } }
        printf("Ringe %d: gen max %.2fs, moves %d..%d\n", lv, worst, mn, mx); }
    return 0; }
