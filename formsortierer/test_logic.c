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
    for (int shapes = 4; shapes <= 8; shapes += 2) for (int cap = 4; cap <= 10; cap += 2) { double worst = 0; int bad = 0;
        for (int i = 0; i < 20; i++) { Tubes t; app_srand(i + 1); double s = now(); fs_deal(&t, shapes, cap); s = now() - s; if (s > worst) worst = s;
            int a, b, n = 0; while (!fs_solved(&t) && n < 600) { if (fs_solve(&t, &a, &b) != 1) break; assert(fs_can(&t, a, b)); fs_move(&t, a, b); n++; }
            if (!fs_solved(&t)) bad++; }
        printf("Sortierer %d/%d: deal max %.2fs, hints failed %d/20\n", shapes, cap, worst, bad); }
    return 0; }
