#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "logic.h"
#define FAIL(...) do { printf("FEHLER: "); printf(__VA_ARGS__); printf("\n"); exit(1); } while (0)
int main(void) {
    int L, g;
    for (L = 0; L < NLAYOUTS; L++) {
        int wins = 0, shuffles = 0, N = 300; double t0 = (double)clock() / CLOCKS_PER_SEC, worst = 0;
        for (g = 0; g < N; g++) {
            Mahjong m; int cnt[MJ_KINDS] = {0}, i, a, b, guard = 0;
            double s = (double)clock() / CLOCKS_PER_SEC;
            mj_new(&m, L, 1000 + g * 7 + L);
            s = (double)clock() / CLOCKS_PER_SEC - s; if (s > worst) worst = s;
            if (m.n % 2) FAIL("odd tiles");
            for (i = 0; i < m.n; i++) cnt[m.kind[i]]++;
            for (i = 0; i < MJ_KINDS; i++) if (cnt[i] % 2) FAIL("odd kind %d", i);
            if (!mj_count_moves(&m, &a, &b)) FAIL("no first move");
            /* random player; shuffles when stuck */
            while (m.left > 0 && guard++ < 500) {
                int fr[MJ_MAX], nf = 0, pa[400], pb[400], np = 0, j;
                for (i = 0; i < m.n; i++) if (mj_free(&m, i)) fr[nf++] = i;
                for (i = 0; i < nf; i++) for (j = i + 1; j < nf; j++) if (mj_match(&m, fr[i], fr[j]) && np < 400) { pa[np] = fr[i]; pb[np] = fr[j]; np++; }
                if (!np) { if (!mj_shuffle(&m)) break; shuffles++; continue; }
                j = rand() % np;
                if (!mj_remove(&m, pa[j], pb[j])) FAIL("remove failed");
            }
            if (m.left == 0) wins++;
            /* undo check */
        }
        { Mahjong m; mj_new(&m, L, 5); int a, b; mj_count_moves(&m, &a, &b); mj_remove(&m, a, b); mj_undo(&m); if (m.left != m.n) FAIL("undo"); 
          printf("%-14s %3d Steine: %d/%d Spiele beendet, %d mal gemischt, l\xC3\xA4ngste Erzeugung %.1f ms\n", layout_names[L], m.n, wins, N, shuffles, worst * 1000); }
        (void)t0;
    }
    printf("OK\n");
    return 0;
}
