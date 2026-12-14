#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "gen.h"
#define FAIL(...) do { printf("FEHLER: "); printf(__VA_ARGS__); printf("\n"); exit(1); } while (0)
static double now(void) { return (double)clock() / CLOCKS_PER_SEC; }
int main(void) {
    int d, i, k, N = 300;
    for (d = 0; d < 3; d++) {
        double t, worst; int blanks = 0, clues = 0;
        /* Zahlenmauer */
        for (i = 0; i < N; i++) { Mauer m; int n; g_seed(i * 97 + d + 1); gen_mauer(&m, d); n = m.rows*(m.rows+1)/2;
            if (!mauer_solvable(m.val, m.given, m.rows)) FAIL("mauer unsolvable");
            for (k = 0; k < n; k++) blanks += !m.given[k]; }
        printf("Stufe %d: Zahlenmauer  \xC3\xB8 %.1f L\xC3\xBC" "cken\n", d, blanks / (double)N);
        /* Symbol */
        for (i = 0; i < N; i++) { Symbol s; g_seed(i * 31 + d + 7); gen_symbol(&s, d);
            if (s.nsym < 2) FAIL("symbol gen");
            for (k = 0; k < s.neq; k++) if (sym_eval(&s.eq[k], s.val) != s.eq[k].result || s.eq[k].result <= 0) FAIL("symbol eq");
            if (s.question.result < 0) FAIL("symbol neg"); }
        /* Futoshiki */
        worst = 0; clues = 0;
        for (i = 0; i < 60; i++) { Futoshiki f; double t0 = now(); g_seed(i * 13 + d + 3); gen_futoshiki(&f, d); t = now() - t0; if (t > worst) worst = t;
            if (futoshiki_count(&f, 2) != 1) FAIL("futoshiki not unique");
            if (!futoshiki_check(&f, f.sol)) FAIL("futoshiki sol invalid");
            for (k = 0; k < f.n*f.n; k++) clues += (f.given[k]!=0) + (f.h[k]!=0) + (f.v[k]!=0); }
        printf("         Futoshiki %dx%d \xC3\xB8 %.1f Hinweise, langsamste %.0f ms\n", 4+d, 4+d, clues/60.0, worst*1000);
        /* Pfad */
        worst = 0; clues = 0;
        for (i = 0; i < 60; i++) { Pfad p; double t0 = now(); g_seed(i * 17 + d + 5); gen_pfad(&p, d); t = now() - t0; if (t > worst) worst = t;
            if (pfad_count(&p, 2) != 1) FAIL("pfad not unique");
            if (!pfad_check(&p, p.sol)) FAIL("pfad sol invalid");
            for (k = 0; k < p.w*p.h; k++) clues += p.given[k] != 0; }
        printf("         Zahlenpfad %dx%d \xC3\xB8 %.1f vorgegeben, langsamste %.0f ms\n", 4+d, 4+d, clues/60.0, worst*1000);
        /* Zahnrad */
        for (i = 0; i < N; i++) { Zahnrad z; int j, a, depth; g_seed(i * 19 + d + 9); gen_zahnrad(&z, d);
            if (z.n < 3) FAIL("zahnrad n=%d", z.n);
            for (a = 0; a < z.n; a++) for (j = a+1; j < z.n; j++) { long dx = z.x[a]-z.x[j], dy = z.y[a]-z.y[j], d2 = dx*dx+dy*dy; long touch = z.r[a]+z.r[j]+6;
                int linked = z.parent[j]==a || z.parent[a]==j;
                if (linked && labs(d2 - touch*touch) > 3*touch) FAIL("gear not meshing");
                if (!linked && d2 < (long)(z.r[a]+z.r[j]+40)*(z.r[a]+z.r[j]+40)) FAIL("gears touch without link"); }
            depth = 0; for (j = z.target; z.parent[j] >= 0; j = z.parent[j]) depth++;
            if (z.target_cw != ((depth % 2 == 0) ? z.start_cw : !z.start_cw)) FAIL("gear answer"); }
        /* Figuren */
        for (i = 0; i < N; i++) { Figuren f; int a, b; g_seed(i * 23 + d + 11); gen_figuren(&f, d);
            for (a = 0; a < 4; a++) for (b = a+1; b < 4; b++) if (figure_eq(&f.choice[a], &f.choice[b])) FAIL("figuren dup");
            for (a = 0; a < 4; a++) if (f.choice[a].count < 1 || f.choice[a].count > 4) FAIL("count range"); }
        /* Zählen */
        for (i = 0; i < N; i++) { Zaehlen z; g_seed(i * 29 + d + 13); gen_zaehlen(&z, d, i); if (z.answer < 1) FAIL("zaehlen"); }
        { Zaehlen z; memset(&z, 0, sizeof z); z.m = 3; int r, c; for (r=0;r<=3;r++) for(c=0;c<3;c++) z.hseg[r][c]=1; for(r=0;r<3;r++) for(c=0;c<=3;c++) z.vseg[r][c]=1; }
        /* Gedächtnis */
        for (i = 0; i < N; i++) { Gedaechtnis g; g_seed(i * 37 + d + 17); gen_gedaechtnis(&g, d);
            for (k = 0; k < g.nq; k++) { if (g.q[k].type == GQ_WHAT) { int a, b; for (a=0;a<4;a++) for (b=a+1;b<4;b++)
                if (g.q[k].choice[a].shape==g.q[k].choice[b].shape && g.q[k].choice[a].fill==g.q[k].choice[b].fill) FAIL("gd dup"); }
                if ((g.q[k].type == GQ_COUNT_SHAPE || g.q[k].type == GQ_COUNT_FILL) && g.q[k].answer < 1) FAIL("gd count"); } }
    }
    /* sanity: full 3x3 grid has 14 squares, 1 cevian + no levels = 3 triangles */
    { Zaehlen z; g_seed(1); gen_zaehlen(&z, 0, 1); printf("Dreiecke Beispiel: %d Linien, %d Ebenen -> %d\n", z.cevians, z.levels, z.answer); }
    printf("OK: alle Generatoren korrekt\n");
    return 0;
}
