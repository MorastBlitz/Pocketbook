#include <stdio.h>
#include <stdlib.h>
#include "logic.h"
#define FAIL(...) do { printf("FEHLER: "); printf(__VA_ARGS__); printf("\n"); exit(1); } while (0)
/* simplified basic strategy */
static int act(const BJ *g) {      /* 0 stand 1 hit 2 double 3 split */
    const Hand *h = &g->hand[g->active]; int soft, v = bj_value(h, &soft), up = bj_card_value(g->dealer.c[0]);
    if (bj_can_split(g)) { int c = bj_card_value(h->c[0]); if (c == 11 || c == 8) return 3; }
    if (bj_can_double(g) && !soft && (v == 11 || (v == 10 && up < 10))) return 2;
    if (soft) return v < 18 || (v == 18 && up >= 9) ? 1 : 0;
    if (v >= 17) return 0;
    if (v >= 13 && up <= 6) return 0;
    if (v == 12 && up >= 4 && up <= 6) return 0;
    return 1;
}
int main(void) {
    BJ g; long rounds = 2000000, staked = 0, i; long start;
    bj_init(&g, 12345); g.bank = 1000000000; start = g.bank;
    for (i = 0; i < rounds; i++) {
        long before = g.bank, guard = 0; int k;
        g.bet = 10;
        if (!bj_deal(&g)) FAIL("deal");
        while (g.state == ST_PLAY && guard++ < 50) {
            switch (act(&g)) { case 0: bj_stand(&g); break; case 1: bj_hit(&g); break; case 2: bj_double(&g); break; case 3: bj_split(&g); break; }
        }
        if (g.state != ST_DONE) FAIL("round did not end");
        for (k = 0; k < g.nhands; k++) { staked += g.hand[k].bet; if (bj_value(&g.hand[k], NULL) > 21 && g.hand[k].result != R_LOSE) FAIL("bust not lost"); }
        if (g.dealer.n < 2) FAIL("dealer cards");
        { int dv = bj_value(&g.dealer, NULL); int all_bust = 1; for (k = 0; k < g.nhands; k++) if (bj_value(&g.hand[k], NULL) <= 21) all_bust = 0;
          if (!all_bust && !bj_is_blackjack(&g.dealer) && !bj_is_blackjack(&g.hand[0]) && dv < 17) FAIL("dealer stopped below 17"); }
        (void)before;
    }
    printf("%ld Runden, Ergebnis des Spielers: %+.2f %% vom Einsatz (\xC3\xBC" "blich: etwa -0,5 bis -2 %%)\n", rounds, 100.0 * (g.bank - start) / staked);
    printf("OK\n");
    return 0;
}
