/* Kistenschieber (Sokoban-style) for PocketBook. */
#include <stdio.h>
#include <stdlib.h>
#include "app.h"
#include "logic.h"

static struct { Store s, start; int steps, pushes, hint_from, hint_to; } G;
static int GX, GY, CS;
static char msg[128];

static const char *const levels[] = { "Leicht (3 Kisten)", "Mittel (4 Kisten)", "Schwer (5 Kisten)" };
static const char rules[] =
    "Schiebe alle Kisten auf die Zielfelder (kleine Quadrate). Du bist der schwarze Kreis.\n\n"
    "Tippe ein Nachbarfeld an, um dorthin zu gehen oder eine Kiste zu schieben. Ein Tipp weiter weg l\xC3\xA4sst "
    "dich dorthin laufen, ohne etwas zu schieben. Es l\xC3\xA4sst sich immer nur eine Kiste schieben, Ziehen "
    "geht nicht.\n\n\"Tipp\" zeigt den ersten Schub eines k\xC3\xBCrzesten Weges: Kiste gestrichelt, Ziel "
    "gerahmt. Steht eine Kiste in einer Ecke fest, wirst du gewarnt.";

static void new_game(int level)
{
    ks_generate(&G.s, level);
    G.start = G.s;
    G.hint_from = G.hint_to = -1;
    msg[0] = 0;
}

static void draw(void)
{
    int c, n = G.s.n, on = 0, side = SW - 2 * UI_PAD, high = APP_BOTTOM - APP_TOP - 100;
    static const char *const l[1] = { "Neu starten" };
    if (high < side) side = high;
    CS = side / n;
    GX = SW / 2 - n * CS / 2;
    GY = APP_TOP + (APP_BOTTOM - APP_TOP - 80 - n * CS) / 2;
    for (c = 0; c < n * n; c++) if (G.s.box[c] && G.s.goal[c]) on++;
    app_info("%sSch\xC3\xBC" "be: %d (best %d)   \xC2\xB7   Schritte: %d   \xC2\xB7   am Ziel: %d/%d",
             app_is_daily() ? "Heute \xC2\xB7 " : "", G.pushes, G.start.optimal, G.steps, on, G.s.nbox);
    for (c = 0; c < n * n; c++) {
        int x = GX + (c % n) * CS, y = GY + (c / n) * CS, m = CS / 2;
        if (G.s.wall[c]) {
            FillArea(x, y, CS, CS, 0x303030);
            FillArea(x + 3, y + m, CS - 6, 3, 0x808080);
            FillArea(x + m, y + 3, 3, m - 3, 0x808080);
            FillArea(x + CS / 4, y + m + 3, 3, m - 6, 0x808080);
            continue;
        }
        ui_thick_rect(x, y, CS + 1, CS + 1, 1, UI_GREY_LIGHT);
        if (G.s.box[c]) {
            int p = CS / 10;
            if (G.s.goal[c]) {
                ui_round_rect(x + p, y + p, CS - 2 * p, CS - 2 * p, 6, 4, BLACK, BLACK);
                ui_thick_line(x + CS * 30 / 100, y + CS * 52 / 100, x + CS * 44 / 100, y + CS * 66 / 100, 7, WHITE);
                ui_thick_line(x + CS * 42 / 100, y + CS * 66 / 100, x + CS * 72 / 100, y + CS * 34 / 100, 7, WHITE);
            } else {
                ui_round_rect(x + p, y + p, CS - 2 * p, CS - 2 * p, 6, 6, BLACK, UI_GREY_LIGHT);
                ui_thick_line(x + p + 6, y + p + 6, x + CS - p - 6, y + CS - p - 6, 6, BLACK);
                ui_thick_line(x + CS - p - 6, y + p + 6, x + p + 6, y + CS - p - 6, 6, BLACK);
            }
        } else if (G.s.goal[c]) ui_thick_rect(x + CS * 34 / 100, y + CS * 34 / 100, CS * 32 / 100, CS * 32 / 100, 5, BLACK);
        if (c == G.s.player) {
            ui_fill_circle(x + m, y + m, CS * 34 / 100, BLACK);
            ui_fill_circle(x + m - CS / 10, y + m - CS / 12, CS / 18 + 1, WHITE);
            ui_fill_circle(x + m + CS / 10, y + m - CS / 12, CS / 18 + 1, WHITE);
        }
        if (c == G.hint_from) {
            int k;
            for (k = 0; k < CS; k += CS / 4) {
                FillArea(x + k, y, CS / 8, 8, BLACK); FillArea(x + k, y + CS - 8, CS / 8, 8, BLACK);
                FillArea(x, y + k, 8, CS / 8, BLACK); FillArea(x + CS - 8, y + k, 8, CS / 8, BLACK);
            }
        }
        if (c == G.hint_to) ui_thick_rect(x + 2, y + 2, CS - 4, CS - 4, 9, BLACK);
    }
    SetFont(F_TEXT, BLACK);
    DrawTextRect(UI_PAD, APP_BOTTOM - 80, SW - 2 * UI_PAD, 70,
                 msg[0] ? msg : ks_stuck(&G.s) ? "Achtung: Eine Kiste steht in einer Ecke fest." : "",
                 ALIGN_CENTER | VALIGN_MIDDLE);
    app_bar(1, l, NULL);
}

static void moved(void)
{
    G.hint_from = G.hint_to = -1;
    msg[0] = 0;
    app_save();
    app_redraw();
    if (ks_solved(&G.s)) app_finish(1, G.pushes, "Geschafft", "Alle Kisten stehen am Ziel.");
}

static void step(int dir)
{
    Store before = G.s;
    int r = ks_step(&G.s, dir);
    if (!r) return;
    { Store after = G.s; G.s = before; app_push_undo(); G.s = after; }
    app_mark_dirty_start();
    G.steps++;
    if (r == 2) G.pushes++;
    moved();
}

static void restart_answer(int yes)
{
    if (!yes) return;
    app_push_undo();
    G.s = G.start; G.steps = G.pushes = 0;
    moved();
}

static void tap(int x, int y)
{
    int c, n = G.s.n, d, dx, dy, k;
    Store w;
    if (y >= APP_BOTTOM) {
        if (app_bar_hit(x, y, 1) == 0 && G.steps)
            ui_ask("Neu starten?", "Das Lager kommt in den Anfangszustand.", "Ja", "Nein", restart_answer);
        return;
    }
    if (!ui_inside(x, y, GX, GY, n * CS, n * CS)) return;
    c = (y - GY) / CS * n + (x - GX) / CS;
    dx = c % n - G.s.player % n; dy = c / n - G.s.player / n;
    if (abs(dx) + abs(dy) == 1) {
        d = dy < 0 ? 0 : dx > 0 ? 1 : dy > 0 ? 2 : 3;
        step(d);
        return;
    }
    w = G.s;
    k = ks_walk(&w, c);
    if (k <= 0) return;
    app_push_undo();
    app_mark_dirty_start();
    G.s = w; G.steps += k;
    moved();
}

static const char *a1(int *dis) { *dis = app_over(); return "Tipp"; }
static void hint(void)
{
    int from, to, r, n = G.s.n;
    ShowHourglass();
    r = ks_hint(&G.s, &from, &to);
    HideHourglass();
    G.hint_from = G.hint_to = -1;
    if (r == 1) {
        int d = to - from;
        G.hint_from = from; G.hint_to = to;
        snprintf(msg, sizeof msg, "Kiste in Reihe %d, Spalte %d nach %s schieben.", from / n, from % n,
                 d == 1 ? "rechts" : d == -1 ? "links" : d < 0 ? "oben" : "unten");
    } else snprintf(msg, sizeof msg, "%s", r ? "Kein Tipp gefunden - die Suche ist zu gro\xC3\x9F."
                    : "Von hier aus gibt es keine L\xC3\xB6sung. Nimm Z\xC3\xBCge zur\xC3\xBC" "ck.");
    app_redraw();
}

static void undone(void) { G.hint_from = G.hint_to = -1; msg[0] = 0; }

static const AppDef def = {
    .title = "Kistenschieber", .file = "kisten.sav", .magic = 0x4B495331, .rules = rules,
    .levels = levels, .nlevels = 3, .def_level = 0, .state = &G, .size = sizeof G, .undo = 1, .daily = 1,
    .score_unit = "Sch\xC3\xBC" "be", .new_game = new_game, .draw = draw, .tap = tap,
    .a1 = a1, .on_a1 = hint, .undone = undone,
};

int main(void) { app_run(&def); return 0; }
