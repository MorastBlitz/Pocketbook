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
    for (int n = 3; n <= 5; n++) { double worst = 0; int bad = 0, mv = 0;
        for (int i = 0; i < 20; i++) { Slide s; app_srand(i + 1); sl_shuffle(&s, n); int k = 0;
            while (!sl_solved(&s) && k < 600) { double t = now(); int p = sl_hint(&s, 0); t = now() - t; if (t > worst) worst = t; if (p < 0) break; assert(sl_move(&s, p)); k++; }
            if (!sl_solved(&s)) bad++; else if (k > mv) mv = k; }
        printf("Schiebe %d: hint max %.2fs, unsolved %d/20, longest %d\n", n, worst, bad, mv); }
    return 0; }
