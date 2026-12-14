#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "logic.h"
#define FAIL(...) do { printf("FEHLER: "); printf(__VA_ARGS__); printf("\n"); exit(1); } while (0)
static void check(const Pos *p) {
    int c[3] = {0}, i;
    for (i = 0; i < NPOINTS; i++) c[(int)p->board[i]]++;
    if (c[1] != p->on_board[1] || c[2] != p->on_board[2]) FAIL("count mismatch");
    if (p->in_hand[1] < 0 || p->in_hand[2] < 0) FAIL("hand");
}
/* level a (white) vs level b (black); -1 = random */
static int play(int a, int b, unsigned seed, double *worst) {
    Pos p; unsigned rng = seed; int ply;
    pos_init(&p);
    for (ply = 0; ply < 400; ply++) {
        int r = game_over(&p), lv; Move m;
        if (r) return r;
        lv = p.turn == WHITE_P ? a : b;
        if (lv < 0) { Move ms[600]; int n = gen_moves(&p, ms); m = ms[rand() % n]; }
        else { double t0 = (double)clock() / CLOCKS_PER_SEC, t; m = ai_move(&p, lv, &rng); t = (double)clock() / CLOCKS_PER_SEC - t0; if (t > *worst) *worst = t; }
        { Move ms[600]; int n = gen_moves(&p, ms), i, ok = 0;
          for (i = 0; i < n; i++) if (ms[i].from == m.from && ms[i].to == m.to && ms[i].remove == m.remove) ok = 1;
          if (!ok) FAIL("illegal ai move"); }
        make_move(&p, &m);
        check(&p);
    }
    return 3;
}
int main(void) {
    int lv, g; double worst;
    for (lv = 0; lv < 3; lv++) {
        int res[4] = {0}; worst = 0;
        for (g = 0; g < (lv == 2 ? 20 : 60); g++) res[play(-1, lv, g + 1, &worst)]++;
        printf("Zufall gegen Stufe %d: Zufall %d, Computer %d, remis %d  (l\xC3\xA4ngster Zug %.0f ms)\n", lv, res[1], res[2], res[3], worst * 1000);
    }
    { int res[4] = {0}; worst = 0; for (g = 0; g < 10; g++) res[play(0, 2, g + 7, &worst)]++;
      printf("Stufe 0 gegen Stufe 2: Stufe0 %d, Stufe2 %d, remis %d\n", res[1], res[2], res[3]); }
    { int res[4] = {0}; worst = 0; for (g = 0; g < 10; g++) res[play(1, 2, g + 9, &worst)]++;
      printf("Stufe 1 gegen Stufe 2: Stufe1 %d, Stufe2 %d, remis %d (l\xC3\xA4ngster Zug %.0f ms)\n", res[1], res[2], res[3], worst * 1000); }
    printf("OK\n");
    return 0;
}
