/* Schiebepuzzle (15 puzzle) for PocketBook. */
#include <stdio.h>
#include "app.h"
#include "logic.h"

static struct { Slide s; int moves, hint, optimal; } G;
static int GX, GY, CS;
static ifont *f_num;
static int f_size;

static const char *const levels[] = { "3 \xC3\x97 3", "4 \xC3\x97 4", "5 \xC3\x97 5" };
static const char rules[] =
    "Bringe die Zahlen zeilenweise in die richtige Reihenfolge, die L\xC3\xBC" "cke geh\xC3\xB6rt nach unten rechts.\n\n"
    "Tippe ein Pl\xC3\xA4ttchen neben der L\xC3\xBC" "cke an, um es hineinzuschieben. Tippst du weiter weg in derselben "
    "Zeile oder Spalte, rutschen alle dazwischen mit. Jeder Tipp ist ein Zug.\n\n"
    "\"Tipp\" markiert das n\xC3\xA4" "chste Pl\xC3\xA4ttchen mit doppeltem Rahmen. Bei 3 \xC3\x97 3 ist es der k\xC3\xBCrzeste Weg.";

static void new_game(int level)
{
    sl_shuffle(&G.s, 3 + level);
    G.hint = -1;
    G.optimal = -1;
    if (G.s.n == 3) sl_hint(&G.s, &G.optimal);
}

static void draw(void)
{
    int n = G.s.n, i, side = SW - 2 * UI_PAD - 24;
    CS = side / n;
    GX = SW / 2 - n * CS / 2;
    GY = (APP_TOP + APP_BOTTOM) / 2 - n * CS / 2;
    if (G.optimal > 0) app_info("Z\xC3\xBCge: %d   \xC2\xB7   mindestens m\xC3\xB6glich: %d", G.moves, G.optimal);
    else app_info("Z\xC3\xBCge: %d", G.moves);
    ui_round_rect(GX - 14, GY - 14, n * CS + 28, n * CS + 28, 22, 6, BLACK, UI_GREY_LIGHT);
    if (f_size != CS) {
        if (f_num) CloseFont(f_num);
        f_num = OpenFont(DEFAULTFONTB, CS * 44 / 100, 1);
        f_size = CS;
    }
    for (i = 0; i < n * n; i++) {
        int v = G.s.c[i], x = GX + (i % n) * CS, y = GY + (i / n) * CS;
        char b[4];
        if (!v) continue;
        ui_round_rect(x + 5, y + 5, CS - 10, CS - 10, 18, 5, BLACK, WHITE);
        if (i == G.hint) ui_round_rect(x + 18, y + 18, CS - 36, CS - 36, 12, 6, BLACK, WHITE);
        snprintf(b, sizeof b, "%d", v);
        SetFont(f_num, BLACK);
        DrawTextRect(x, y, CS, CS, b, ALIGN_CENTER | VALIGN_MIDDLE);
    }
}

static void tap(int x, int y)
{
    int n = G.s.n, p;
    Slide t = G.s;
    if (!ui_inside(x, y, GX, GY, n * CS, n * CS)) return;
    p = (y - GY) / CS * n + (x - GX) / CS;
    if (!sl_move(&t, p)) return;
    app_push_undo();
    app_mark_dirty_start();
    G.s = t;
    G.moves++;
    G.hint = -1;
    app_save();
    app_redraw();
    if (sl_solved(&G.s)) app_finish(1, G.moves, "Geschafft", "Alle Zahlen liegen richtig.");
}

static const char *a1(int *dis) { *dis = app_over(); return "Tipp"; }

static void hint(void)
{
    ShowHourglass();
    G.hint = sl_hint(&G.s, NULL);
    HideHourglass();
    app_mark_dirty_start();
    app_redraw();
}

static const AppDef def = {
    .title = "Schiebepuzzle", .file = "schiebepuzzle.sav", .magic = 0x534C4431, .rules = rules,
    .levels = levels, .nlevels = 3, .def_level = 1, .state = &G, .size = sizeof G, .undo = 1,
    .score_unit = "Z\xC3\xBCge", .new_game = new_game, .draw = draw, .tap = tap, .a1 = a1, .on_a1 = hint,
};

int main(void) { app_run(&def); return 0; }
