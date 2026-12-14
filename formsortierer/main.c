/* Formsortierer: sort the shapes into tubes. */
#include <stdio.h>
#include "app.h"
#include "logic.h"

static struct { Tubes t; int sel, moves, hint_a, hint_b, cap; } G;
static int cap_choice = 4;
static int TX[MT], TY[MT], TW, TH, SS;

static const char *const levels[] = { "Leicht (4 Formen)", "Mittel (6 Formen)", "Schwer (8 Formen)" };
static const char rules[] =
    "Sortiere die Steine, bis jede R\xC3\xB6hre leer ist oder nur noch eine Form enth\xC3\xA4lt.\n\n"
    "Tippe eine R\xC3\xB6hre an: der oberste Stein wird angehoben, zusammen mit gleichen Steinen darunter. "
    "Tippe dann eine zweite R\xC3\xB6hre an. Die Steine wandern dorthin, wenn sie leer ist oder oben "
    "dieselbe Form liegt - so viele, wie Platz haben.\n\n"
    "\"Tipp\" markiert Start (1) und Ziel (2). Die Steine je R\xC3\xB6hre (4 bis 10) w\xC3\xA4hlst du im Men\xC3\xBC.";

static void new_game(int level)
{
    G.cap = cap_choice;
    fs_deal(&G.t, 4 + 2 * level, G.cap);
    G.sel = -1; G.hint_a = G.hint_b = -1;
}

static void init(void)
{
    FILE *f = fopen(ui_save_path("formsortierer.opt"), "r");
    if (f) { if (fscanf(f, "%d", &cap_choice) != 1) cap_choice = 4; fclose(f); }
    if (cap_choice < 4 || cap_choice > MC) cap_choice = 4;
}

static void poly(int n, const int *px, const int *py, int cx, int cy, int r, int filled)
{
    int xs[16], ys[16], i;
    for (i = 0; i < n; i++) { xs[i] = cx + px[i] * r / 100; ys[i] = cy + py[i] * r / 100; }
    if (filled) ui_fill_poly(xs, ys, n, BLACK);
    else ui_outlined_poly(xs, ys, n, cx, cy, r, r / 4 + 1, WHITE);
}

/* 8 clearly different shapes; every second one is solid */
static void stone(int k, int cx, int cy, int r)
{
    switch (k) {
      case 0: ui_shape(UI_SH_CIRCLE, 2, cx, cy, r); break;
      case 1: ui_shape(UI_SH_SQUARE, 0, cx, cy, r); break;
      case 2: ui_shape(UI_SH_TRIANGLE, 2, cx, cy, r); break;
      case 3: ui_shape(UI_SH_STAR, 0, cx, cy, r * 11 / 10); break;
      case 4: {                                   /* heart */
        int xs[3] = { cx - r * 94 / 100, cx + r * 94 / 100, cx }, ys[3] = { cy, cy, cy + r };
        ui_fill_circle(cx - r / 2, cy - r / 4, r / 2, BLACK);
        ui_fill_circle(cx + r / 2, cy - r / 4, r / 2, BLACK);
        ui_fill_poly(xs, ys, 3, BLACK);
        break;
      }
      case 5: {                                   /* cross */
        int a = r / 3, t = r / 7 + 2;
        FillArea(cx - a, cy - r, 2 * a, 2 * r, BLACK);
        FillArea(cx - r, cy - a, 2 * r, 2 * a, BLACK);
        FillArea(cx - a + t, cy - r + t, 2 * (a - t), 2 * (r - t), WHITE);
        FillArea(cx - r + t, cy - a + t, 2 * (r - t), 2 * (a - t), WHITE);
        break;
      }
      case 6: {                                   /* diamond */
        static const int px[4] = { 0, 90, 0, -90 }, py[4] = { -105, 0, 105, 0 };
        poly(4, px, py, cx, cy, r, 1);
        break;
      }
      default:                                    /* moon */
        ui_fill_circle(cx, cy, r, BLACK);
        ui_fill_circle(cx + r * 45 / 100, cy - r * 25 / 100, r * 78 / 100, WHITE);
        break;
    }
}

static void layout(void)
{
    int n = G.t.n, rows = n > 6 ? 2 : 1, per = (n + rows - 1) / rows, i;
    int avail = APP_BOTTOM - APP_TOP, rowh = avail / rows, sw = (SW - 2 * UI_PAD) / per;
    TW = sw - 24; if (TW > 150) TW = 150;
    SS = TW - 20;
    if (SS * G.t.cap > rowh - 130) SS = (rowh - 110) / G.t.cap;
    if (TW > SS + 44) TW = SS + 44;
    TH = SS * G.t.cap + 20;
    for (i = 0; i < n; i++) {
        int row = i / per, inrow = row == rows - 1 ? n - per * row : per;
        TX[i] = SW / 2 - inrow * sw / 2 + (i - per * row) * sw + (sw - TW) / 2;
        TY[i] = APP_TOP + row * rowh + (rowh - TH) / 2 + 25;
    }
}

static void draw(void)
{
    int i, j;
    layout();
    app_info("Z\xC3\xBCge: %d   \xC2\xB7   %d Steine je R\xC3\xB6hre", G.moves, G.t.cap);
    for (i = 0; i < G.t.n; i++) {
        int x = TX[i], y = TY[i], c = G.t.cnt[i], lifted = 0;
        ui_round_rect(x, y - 10, TW, TH + 18, TW / 3, 4, BLACK, WHITE);
        FillArea(x, y - 10, TW, TW / 3 + 4, WHITE);
        FillArea(x, y - 10, 4, TW / 3 + 6, BLACK);
        FillArea(x + TW - 4, y - 10, 4, TW / 3 + 6, BLACK);
        FillArea(x - 8, y - 14, TW + 16, 6, BLACK);
        if (i == G.sel && c) {
            int s = G.t.s[i][c - 1];
            while (lifted < c && G.t.s[i][c - 1 - lifted] == s) lifted++;
        }
        for (j = 0; j < c; j++) {
            int sy = y + TH - (j + 1) * SS - 2, up = j >= c - lifted;
            if (up) ui_round_rect(x + 8, sy + 1, TW - 16, SS - 2, 10, 4, BLACK, UI_GREY_LIGHT);
            if (up) ui_fill_circle(x + TW / 2, sy + SS / 2, SS * 42 / 100, WHITE);
            stone(G.t.s[i][j], x + TW / 2, sy + SS / 2, SS * 34 / 100);
        }
        if (i == G.hint_a || i == G.hint_b) {
            SetFont(F_BIG, BLACK);
            DrawTextRect(x, y - 85, TW, 65, i == G.hint_a ? "1" : "2", ALIGN_CENTER | VALIGN_MIDDLE);
        }
    }
}

static void tap(int x, int y)
{
    int i;
    for (i = 0; i < G.t.n; i++)
        if (ui_inside(x, y, TX[i] - 12, TY[i] - 40, TW + 24, TH + 60)) break;
    if (i == G.t.n) return;
    if (G.sel < 0) { if (G.t.cnt[i]) G.sel = i; }
    else if (G.sel == i) G.sel = -1;
    else if (fs_can(&G.t, G.sel, i)) {
        int from = G.sel;
        G.sel = -1; G.hint_a = G.hint_b = -1;
        app_push_undo();
        app_mark_dirty_start();
        fs_move(&G.t, from, i);
        G.moves++;
    } else G.sel = G.t.cnt[i] ? i : -1;
    app_save();
    app_redraw();
    if (fs_solved(&G.t)) app_finish(1, G.moves, "Geschafft", "Alle Formen sind sortiert.");
}

static const char *a1(int *dis) { *dis = app_over(); return "Tipp"; }
static void hint(void)
{
    int a = -1, b = -1, r;
    ShowHourglass();
    r = fs_solve(&G.t, &a, &b);
    HideHourglass();
    app_mark_dirty_start();
    G.sel = -1;
    if (r == 1) { G.hint_a = a; G.hint_b = b; }
    app_redraw();
    if (r == 0) ui_info("Tipp", "Von hier aus gibt es keine L\xC3\xB6sung mehr. Nimm ein paar Z\xC3\xBCge zur\xC3\xBC" "ck.");
    if (r < 0) ui_info("Tipp", "Kein Weg gefunden. Nimm ein paar Z\xC3\xBCge zur\xC3\xBC" "ck und versuche es erneut.");
}

static int menu(UiMenuItem *it)
{
    static char label[64];
    snprintf(label, sizeof label, "Steine je R\xC3\xB6hre: %d (\xC3\xA4ndern)", cap_choice);
    it->id = 1; it->label = label; it->enabled = 1;
    return 1;
}

static void on_menu(int id)
{
    FILE *f;
    (void)id;
    cap_choice = cap_choice >= MC ? 4 : cap_choice + 2;
    if ((f = fopen(ui_save_path("formsortierer.opt"), "w"))) { fprintf(f, "%d\n", cap_choice); fclose(f); }
    app_new(app_level());
}

static void undone(void) { G.sel = -1; G.hint_a = G.hint_b = -1; }

static const AppDef def = {
    .title = "Formsortierer", .file = "formsortierer.sav", .magic = 0x464F5231, .rules = rules,
    .levels = levels, .nlevels = 3, .def_level = 0, .state = &G, .size = sizeof G, .undo = 1,
    .score_unit = "Z\xC3\xBCge", .init = init, .new_game = new_game, .draw = draw, .tap = tap,
    .a1 = a1, .on_a1 = hint, .menu = menu, .on_menu = on_menu, .undone = undone,
};

int main(void) { app_run(&def); return 0; }
