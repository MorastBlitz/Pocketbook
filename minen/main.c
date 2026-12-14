/* Minensucher for PocketBook. */
#include <stdio.h>
#include "app.h"
#include "logic.h"

static struct { Field f; int flagmode, boom, hint; } G;
static int GX, GY, CS, f_size;
static ifont *f_num;

static const char *const levels[] = { "Leicht (9\xC3\x97" "9, 10)", "Mittel (16\xC3\x97" "16, 40)", "Schwer (16\xC3\x97" "22, 72)" };
static const char rules[] =
    "Decke alle Felder ohne Mine auf. Eine Zahl sagt, wie viele Minen in den acht Nachbarfeldern liegen.\n\n"
    "Der erste Tipp ist immer sicher, und die Felder sind so gelegt, dass man fast immer ohne Raten "
    "auskommt.\n\nFahne setzen: lange dr\xC3\xBC" "cken oder oben den Fahnen-Modus einschalten.\n\n"
    "Tippst du eine Zahl an, neben der schon genauso viele Fahnen stehen, werden die \xC3\xBC" "brigen "
    "Nachbarn aufgedeckt. \"Tipp\" markiert ein sicheres Feld.";

static void new_game(int level)
{
    static const int dim[3][3] = { { 9, 9, 10 }, { 16, 16, 40 }, { 16, 22, 72 } };
    G.f.w = dim[level][0]; G.f.h = dim[level][1]; G.f.mines = dim[level][2];
    G.f.seed = app_rand();
    G.boom = -1; G.hint = -1;
}

static void mine_symbol(int cx, int cy, int r, int c)
{
    int k = r * 7 / 10;
    ui_fill_circle(cx, cy, r * 2 / 3, c);
    ui_thick_line(cx - r, cy, cx + r, cy, 4, c);
    ui_thick_line(cx, cy - r, cx, cy + r, 4, c);
    ui_thick_line(cx - k, cy - k, cx + k, cy + k, 4, c);
    ui_thick_line(cx + k, cy - k, cx - k, cy + k, 4, c);
}

static void flag_symbol(int x, int y, int s)
{
    int xs[3] = { x + s * 38 / 100, x + s * 78 / 100, x + s * 38 / 100 };
    int ys[3] = { y + s * 18 / 100, y + s * 34 / 100, y + s * 52 / 100 };
    ui_fill_poly(xs, ys, 3, BLACK);
    FillArea(x + s * 36 / 100, y + s * 18 / 100, s / 12 + 1, s * 62 / 100, BLACK);
    FillArea(x + s * 22 / 100, y + s * 76 / 100, s * 44 / 100, s / 12 + 1, BLACK);
}

static void draw(void)
{
    int c, w = G.f.w, h = G.f.h, flags = 0;
    int cw = (SW - 2 * UI_PAD) / w, ch = (SH - APP_TOP - 10 - (SH - APP_BOTTOM)) / h;
    CS = cw < ch ? cw : ch;
    GX = SW / 2 - w * CS / 2;
    GY = (APP_TOP + APP_BOTTOM) / 2 - h * CS / 2;
    if (f_size != CS) {
        if (f_num) CloseFont(f_num);
        f_num = OpenFont(DEFAULTFONTB, CS * 60 / 100, 1);
        f_size = CS;
    }
    for (c = 0; c < w * h; c++) if (G.f.st[c] == C_FLAG) flags++;
    app_info("%sMinen \xC3\xBC" "brig: %d%s", app_is_daily() ? "Tagesaufgabe \xC2\xB7 " : "", G.f.mines - flags,
             G.flagmode ? "   \xC2\xB7   Fahnen-Modus" : "");
    for (c = 0; c < w * h; c++) {
        int x = GX + (c % w) * CS, y = GY + (c / w) * CS, st = G.f.st[c];
        int show_mine = app_over() == 2 && G.f.mine[c] && st != C_FLAG;
        if (st == C_OPEN || show_mine) {
            FillArea(x, y, CS, CS, c == G.boom ? BLACK : WHITE);
            ui_thick_rect(x, y, CS + 1, CS + 1, 1, UI_GREY);
            if (G.f.mine[c]) mine_symbol(x + CS / 2, y + CS / 2, CS / 3, c == G.boom ? WHITE : BLACK);
            else if (G.f.num[c]) {
                char b[2] = { (char)('0' + G.f.num[c]), 0 };
                SetFont(f_num, BLACK);
                DrawTextRect(x, y, CS, CS, b, ALIGN_CENTER | VALIGN_MIDDLE);
            }
        } else {
            FillArea(x, y, CS, CS, WHITE);
            ui_round_rect(x + 2, y + 2, CS - 3, CS - 3, 6, 3, BLACK, 0xB8B8B8);
            if (st == C_FLAG) {
                ui_round_rect(x + 5, y + 5, CS - 9, CS - 9, 4, 0, WHITE, WHITE);
                flag_symbol(x, y, CS);
                if (app_over() == 2 && !G.f.mine[c]) {
                    ui_thick_line(x + 6, y + 6, x + CS - 6, y + CS - 6, 5, BLACK);
                    ui_thick_line(x + CS - 6, y + 6, x + 6, y + CS - 6, 5, BLACK);
                }
            }
        }
        if (c == G.hint) ui_thick_rect(x, y, CS, CS, 7, BLACK);
    }
    ui_thick_rect(GX - 3, GY - 3, w * CS + 7, h * CS + 7, 3, BLACK);
}

static void check(void)
{
    if (mf_won(&G.f)) app_finish(1, 0, "Geschafft", "Alle sicheren Felder sind aufgedeckt.");
}

static void reveal(int c)
{
    if (G.f.mine[c]) { G.boom = c; return; }
    mf_open(&G.f, c);
}

static void after_move(void)
{
    G.hint = -1;
    app_save();
    if (G.boom >= 0) { app_finish(0, 0, "Bumm!", "Du hast eine Mine erwischt."); return; }
    app_redraw();
    check();
}

static int cell_at(int x, int y)
{
    if (!ui_inside(x, y, GX, GY, G.f.w * CS, G.f.h * CS)) return -1;
    return (y - GY) / CS * G.f.w + (x - GX) / CS;
}

static void toggle_flag(int c)
{
    if (G.f.st[c] == C_OPEN) return;
    G.f.st[c] = G.f.st[c] == C_FLAG ? C_HIDDEN : C_FLAG;
    app_save();
    app_redraw();
}

static void tap(int x, int y)
{
    int c = cell_at(x, y), nb[8], n, i, flags = 0, opened = 0;
    if (c < 0) return;
    if (G.f.st[c] != C_OPEN) {
        if (G.flagmode) { toggle_flag(c); return; }
        if (G.f.st[c] == C_FLAG) return;
        app_mark_dirty_start();
        if (!G.f.placed) { ShowHourglass(); mf_place(&G.f, c); HideHourglass(); }
        reveal(c);
        after_move();
        return;
    }
    n = mf_neigh(&G.f, c, nb);
    for (i = 0; i < n; i++) if (G.f.st[nb[i]] == C_FLAG) flags++;
    if (!G.f.num[c] || flags != G.f.num[c]) return;
    for (i = 0; i < n; i++) if (G.f.st[nb[i]] == C_HIDDEN) { reveal(nb[i]); opened++; }
    if (opened) after_move();
}

static void longtap(int x, int y)
{
    int c = cell_at(x, y);
    if (c >= 0) toggle_flag(c);
}

static const char *a1(int *dis) { *dis = app_over(); return G.flagmode ? "Fahne: an" : "Fahne: aus"; }
static void on_a1(void) { G.flagmode = !G.flagmode; app_save(); app_redraw(); }
static const char *a2(int *dis) { *dis = app_over(); return "Tipp"; }
static void on_a2(void)
{
    if (!G.f.placed) { ui_toast("Tippe irgendwo hin: der erste Zug ist immer sicher.", 2500); return; }
    G.hint = mf_hint(&G.f);
    if (G.hint < 0) ui_toast("Hier hilft leider nur Raten.", 2500);
    else {
        if (G.f.st[G.hint] == C_FLAG) G.f.st[G.hint] = C_HIDDEN;
        app_redraw();
    }
}

static const AppDef def = {
    .title = "Minensucher", .file = "minen.sav", .magic = 0x4D494E31, .rules = rules,
    .levels = levels, .nlevels = 3, .def_level = 0, .state = &G, .size = sizeof G, .daily = 1,
    .new_game = new_game, .draw = draw, .tap = tap, .longtap = longtap,
    .a1 = a1, .on_a1 = on_a1, .a2 = a2, .on_a2 = on_a2,
};

int main(void) { app_run(&def); return 0; }
