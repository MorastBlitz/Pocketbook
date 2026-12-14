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
    for (int lv = 0; lv < 3; lv++) { double worst = 0, wh = 0; int minopt = 999, nohint = 0;
        for (int i = 0; i < 15; i++) { Store s; app_srand(i * 91 + lv + 1); double t = now(); ks_generate(&s, lv); t = now() - t; if (t > worst) worst = t;
            assert(s.optimal > 0); if (s.optimal < minopt) minopt = s.optimal;
            /* follow the hints to the end */
            int pushes = 0;
            while (!ks_solved(&s) && pushes < 200) { int f, to; t = now(); int r = ks_hint(&s, &f, &to); t = now() - t; if (t > wh) wh = t;
                if (r != 1) { nohint++; break; }
                int d = to - f, dir = d == 1 ? 1 : d == -1 ? 3 : d < 0 ? 0 : 2; assert(ks_walk(&s, f - d) >= 0); assert(ks_step(&s, dir) == 2); pushes++; }
            if (ks_solved(&s)) assert(pushes == s.optimal);
        }
        printf("Kisten %d: gen max %.2fs, min optimal %d, hint max %.2fs, unsolved by hint %d\n", lv, worst, minopt, wh, nohint); }
    return 0; }
