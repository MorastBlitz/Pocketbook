#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "logic.h"
#define FAIL(...) do { printf("FEHLER: "); printf(__VA_ARGS__); printf("\n"); exit(1); } while (0)
int main(void) {
    int v, d, i;
    for (v = 0; v < NVARIANTS; v++)
        for (d = 0; d < 3; d++) {
            double worst = 0; int tot = 0, logic = 0, N = 40;
            for (i = 0; i < N; i++) {
                Sudoku s; int c; double t0 = (double)clock() / CLOCKS_PER_SEC, t;
                su_seed(i * 7919 + v * 31 + d + 1);
                su_generate(&s, v, d);
                t = (double)clock() / CLOCKS_PER_SEC - t0; if (t > worst) worst = t;
                for (c = 0; c < 81; c++) { if (s.sol[c] < 1 || s.sol[c] > 9) FAIL("sol"); if (su_conflict(s.sol, v, c)) FAIL("sol conflict"); if (s.given[c] && s.given[c] != s.sol[c]) FAIL("given"); }
                if (su_count(s.given, v, 2) != 1) FAIL("not unique");
                tot += su_givens(&s); logic += su_logic_solvable(s.given, v);
            }
            printf("%s %s: \xC3\xB8 %.1f Vorgaben, %d/%d nur mit Einfach-Techniken l\xC3\xB6sbar, langsamste %.0f ms\n",
                   v ? "Diagonal " : "Klassisch", d == 0 ? "leicht" : d == 1 ? "mittel" : "schwer", tot / (double)N, logic, N, worst * 1000);
        }
    printf("OK\n");
    return 0;
}
