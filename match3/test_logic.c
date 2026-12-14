/* Host test: simulate players, check invariants, measure scores. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "logic.h"

static void resolve(Game *g) {
    Mask m; int casc = 1, guard = 0;
    while (lg_phase(g, casc++, m) > 0) { lg_gravity(g); if (++guard > 200) { printf("endless cascade\n"); exit(1); } }
}
static void check_full(const Game *g) {
    int x, y;
    for (y = 0; y < BH; y++) for (x = 0; x < BW; x++) {
        const Cell *c = &g->c[y][x];
        if (c->t < 0 && c->s != SP_STAR) { printf("hole at %d,%d\n", x, y); exit(1); }
        if (c->t >= g->ntypes) { printf("bad type\n"); exit(1); }
    }
}
/* greedy: try every productive move on a copy, keep the best */
static int play(Game *g, int greedy) {
    int bx=-1, by=-1, bx2=0, by2=0, best=-1, x, y, d;
    for (y = 0; y < BH; y++) for (x = 0; x < BW; x++) for (d = 0; d < 2; d++) {
        int x2 = x + (d==0), y2 = y + (d==1); Game t;
        if (x2 >= BW || y2 >= BH) continue;
        t = *g; t.rng = 1;
        if (!lg_swap(&t, x, y, x2, y2)) continue;
        resolve(&t);
        { int sc = greedy ? t.score : rand(); if (sc > best) { best = sc; bx=x; by=y; bx2=x2; by2=y2; } }
    }
    if (bx < 0) return 0;
    if (!lg_swap(g, bx, by, bx2, by2)) { printf("swap failed\n"); exit(1); }
    resolve(g);
    return 1;
}
int main(void) {
    int level, mode;
    for (mode = 0; mode < 2; mode++) {
        printf("%s Spieler:\n", mode ? "Gieriger" : "Zufalls-");
        for (level = 1; level <= 12; level += (level < 4 ? 1 : 4)) {
            int i, wins = 0, N = 300; long total = 0;
            for (i = 0; i < N; i++) {
                Game g; lg_start_level(&g, level, 777 + i * 31 + level);
                check_full(&g);
                while (g.moves_left > 0) {
                    if (!lg_find_move(&g, NULL)) lg_shuffle(&g);
                    if (!play(&g, mode)) { printf("no move after shuffle\n"); exit(1); }
                    check_full(&g);
                    if (lg_level_won(&g)) break;
                }
                total += g.score; wins += lg_level_won(&g);
            }
            { Game g; lg_start_level(&g, level, 1);
              printf("  Level %2d: Ziel %4d, %d Z\xC3\xBC" "ge, %d Farben -> %3d%% geschafft, \xC3\xB8 Punkte %ld\n",
                     level, g.target, g.moves_total, g.ntypes, wins * 100 / N, total / N); }
        }
    }
    printf("Invarianten OK\n");
    return 0;
}
