/* Host test: random play must never lose or duplicate cards. */
#include <stdio.h>
#include <stdlib.h>
#include "logic.h"
static void check(const Game *g, int step) {
    int seen[NCARDS] = {0}, i, c, f, n = 0;
    for (i = 0; i < g->ns; i++) seen[g->stock[i]]++, n++;
    for (i = 0; i < g->nw; i++) seen[g->waste[i]]++, n++;
    for (f = 0; f < 4; f++) for (i = 0; i < g->nf[f]; i++) {
        seen[g->found[f][i]]++, n++;
        if (SUIT(g->found[f][i]) != f || RANK(g->found[f][i]) != i) { printf("bad foundation step %d\n", step); exit(1); }
    }
    for (c = 0; c < 7; c++) {
        for (i = 0; i < g->nt[c]; i++) seen[g->tab[c][i]]++, n++;
        if (g->nt[c] && g->down[c] >= g->nt[c]) { printf("top face down step %d\n", step); exit(1); }
        for (i = g->down[c] + 1; i < g->nt[c]; i++) {
            int a = g->tab[c][i-1], b = g->tab[c][i];
            if (IS_RED(a) == IS_RED(b) || RANK(a) != RANK(b) + 1) { printf("bad run step %d\n", step); exit(1); }
        }
    }
    for (i = 0; i < NCARDS; i++) if (seen[i] != 1) { printf("card %d seen %d step %d\n", i, seen[i], step); exit(1); }
    if (n != NCARDS) { printf("count %d\n", n); exit(1); }
}
int main(void) {
    int games, won = 0;
    for (games = 0; games < 3000; games++) {
        Game g; int step, idle = 0;
        game_deal(&g, games & 1, 1234u + games);
        check(&g, 0);
        for (step = 1; step < 3000 && !game_won(&g) && idle < 200; step++) {
            Pos s, d; int moved = 0, c, i;
            moved += game_auto_found(&g);
            /* try a tableau/waste move found by the auto-target helper */
            for (c = -1; c < 7 && !moved; c++) {
                if (c < 0) { s.type = P_WASTE; s.n = 0; s.idx = 0; }
                else { if (!g.nt[c]) continue; s.type = P_TAB; s.n = c; s.idx = g.down[c]; }
                if (!game_can_pick(&g, s)) continue;
                if (game_auto_target(&g, s, &d) && !(d.type == P_TAB && s.type == P_TAB && s.idx == 0 && g.nt[d.n] == 0)) {
                    if (s.type == P_TAB && s.idx == g.down[c] && g.down[c] == 0 && d.type == P_TAB && g.nt[d.n]) { /* shuffle between columns, avoid loops */ if (rand() % 4) continue; }
                    moved = game_move(&g, s, d);
                }
            }
            if (!moved) { game_stock(&g); idle++; } else idle = 0;
            check(&g, step);
        }
        won += game_won(&g);
    }
    printf("OK: 3000 Spiele ohne Regelverletzung, davon %d vom einfachen Testspieler gewonnen\n", won);
    return 0;
}
