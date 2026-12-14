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
    for (int lv = 0; lv < 6; lv++) { int mn = 999, stuck = 0; double worst = 0;
        for (int i = 0; i < 100; i++) { Lanes g; app_srand(i + 1); gl_generate(&g, lv); if (g.narr < mn) mn = g.narr;
            int n = 0; while (gl_left(&g) && n < 500) { double t = now(); int a = gl_hint(&g), b; t = now() - t; if (t > worst) worst = t; if (a < 0) break; int s = gl_look(&g, a, &b); if (b < 0) g.a[a].alive = 0; else gl_glide(&g, a, s); n++; }
            if (gl_left(&g)) stuck++; }
        printf("Pfeile %d: min arrows %d, unsolved %d/100, hint max %.3fs\n", lv, mn, stuck, worst); }
    return 0; }
