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
    double worst = 0;
    for (int i = 0; i < 100; i++) { Layout l; unsigned char m[TQ]; app_srand(i + 1); double t = now(); tg_random(&l, i % 3 == 2 ? 4 : i % 3); tg_centre(&l); t = now() - t; if (t > worst) worst = t;
        tg_mask(&l, m); int n = 0; for (int c = 0; c < TQ; c++) n += m[c] != 0; assert(n == 64); }
    printf("Tangram: gen max %.2fs\n", worst); return 0; }
