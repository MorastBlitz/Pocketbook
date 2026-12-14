#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "logic.h"
#define FAIL(...) do { printf("FEHLER: "); printf(__VA_ARGS__); printf("\n"); exit(1); } while (0)
static void check(const Game *g) {
    int i, d;
    for (i = 0; i < g->n; i++) for (d = 0; d < 6; d++) {
        int nb = lp_find(g, g->q[i] + DQ[d], g->r[i] + DR[d]); int a, b;
        if (nb < 0) continue;
        a = g->t[i].e[d]; b = g->t[nb].e[(d + 3) % 6];
        if ((a == T_WASSER || a == T_BAHN || b == T_WASSER || b == T_BAHN) && a != b) FAIL("line mismatch");
    }
    for (i = 0; i < g->n; i++) { int j; for (j = i + 1; j < g->n; j++) if (g->q[i]==g->q[j] && g->r[i]==g->r[j]) FAIL("double place"); }
}
int main(void) {
    int mode, gm;
    for (mode = 0; mode < 2; mode++) {
        long sc = 0, tiles = 0, quests = 0, perf = 0, disc = 0; double worst = 0; int N = 200;
        for (gm = 0; gm < N; gm++) {
            Game g; int guard = 0;
            lp_new(&g, gm * 977 + 3);
            while (!lp_over(&g) && guard++ < 1000) {
                double t0 = (double)clock() / CLOCKS_PER_SEC, t;
                int bq = 0, br = 0, brot = -1, bestv = -1, i, d, rot;
                for (i = 0; i < g.n; i++) for (d = 0; d < 6; d++) {
                    int q = g.q[i] + DQ[d], r = g.r[i] + DR[d];
                    if (lp_find(&g, q, r) >= 0) continue;
                    for (rot = 0; rot < 6; rot++) {
                        Tile t = lp_rotate(g.next, rot); int v = 0, e;
                        if (!lp_legal(&g, q, r, t)) continue;
                        if (mode == 1) { for (e = 0; e < 6; e++) { int nb = lp_find(&g, q + DQ[e], r + DR[e]); if (nb >= 0 && g.t[nb].e[(e+3)%6] == t.e[e]) v++; } }
                        else v = rand() % 100;
                        if (v > bestv) { bestv = v; bq = q; br = r; brot = rot; }
                    }
                }
                t = (double)clock() / CLOCKS_PER_SEC - t0; if (t > worst) worst = t;
                if (brot < 0) { lp_discard(&g); disc++; continue; }
                if (lp_has_legal_move(&g) != 1) FAIL("has_legal_move disagrees");
                if (!lp_place(&g, bq, br, brot)) FAIL("place failed");
                check(&g);
            }
            if (!lp_over(&g)) FAIL("game did not end");
            sc += g.score; tiles += g.placed_count; quests += g.quests_done; perf += g.perfect_count;
        }
        printf("%s Spieler: \xC3\xB8 %ld Punkte, %ld Pl\xC3\xA4ttchen gelegt, %ld Aufgaben, %ld perfekte, %ld verworfen gesamt, l\xC3\xA4ngste Zugsuche %.1f ms\n",
               mode ? "Gieriger" : "Zufalls-", sc / N, tiles / N, quests / N, perf / N, disc, worst * 1000);
    }
    printf("OK\n");
    return 0;
}
