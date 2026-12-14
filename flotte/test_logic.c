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
    for (int lv = 0; lv < 3; lv++) { long sum = 0;
        for (int i = 0; i < 300; i++) { Fleet f; memset(&f, 0, sizeof f); app_srand(i + 1); fl_random(&f); int n = 0; while (!fl_lost(&f)) { int c = fl_target(&f, lv); assert(c >= 0 && !f.shot[c]); fl_shoot(&f, c); n++; } sum += n; }
        printf("Flotte %d: average shots %ld\n", lv, sum / 300); }
    return 0; }
