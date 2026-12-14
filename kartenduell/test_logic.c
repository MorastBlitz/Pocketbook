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
    for (int a = 0; a < 3; a++) { int b = (a + 1) % 3, win = 0, n = 60, longest = 0; double worst = 0;
        for (int i = 0; i < n; i++) { Duel d; app_srand(i + 1); cd_start(&d, i % 4, (i / 4) % 4); int side = i / 16 % 2; int g = 0;
            while (d.winner < 0 && g++ < 2000) { double t = now(); Act x = cd_ai(&d, d.turn == side ? b : a); t = now() - t; if (t > worst) worst = t; assert(cd_target_ok(&d, x) || x.type == A_END); cd_apply(&d, x, "x"); }
            assert(d.winner >= 0); if (d.turns > longest) longest = d.turns; win += d.winner == side; }
        printf("Karten level %d beats level %d: %d/%d, longest %d turns, think max %.3fs\n", b, a, win, n, longest, worst); }
    return 0; }
