/* Flottenduell: sink the computer's fleet before it sinks yours. */
#include <stdio.h>
#include <string.h>
#include "app.h"
#include "logic.h"

static struct {
    Fleet me, foe;
    int battle, sel, shots, hint, turn, last_foe, last_me;
    char msg[2][96];
} G;
static int EX, EY, ES, OX, OY, OS;      /* enemy grid and own grid */

static const char *const levels[] = { "Leicht", "Mittel", "Schwer" };
static const char rules[] =
    "Jede Seite hat f\xC3\xBCnf Schiffe: Tr\xC3\xA4ger (5), Schlachtschiff (4), Kreuzer (3), U-Boot (3) und "
    "Zerst\xC3\xB6rer (2). Schiffe liegen waagrecht oder senkrecht und ber\xC3\xBChren sich nicht, auch nicht "
    "\xC3\xBC" "ber Eck.\n\nAufstellen: Schiff antippen, dann das Feld f\xC3\xBCr sein linkes bzw. oberes Ende. "
    "Nochmal antippen dreht es.\n\nIm Gefecht schie\xC3\x9Ft ihr abwechselnd je einmal. Wer zuerst die ganze "
    "gegnerische Flotte versenkt, gewinnt.";

static void new_game(int level)
{
    int i;
    (void)level;
    fl_random(&G.me);
    fl_random(&G.foe);
    G.sel = -1; G.hint = -1; G.last_foe = G.last_me = -1;
    for (i = 0; i < 2; i++) G.msg[i][0] = 0;
}

static void layout(void)
{
    if (!G.battle) {
        OS = (SW - 2 * UI_PAD - 50) / FN;
        OX = (SW - FN * OS + 40) / 2; OY = APP_TOP + 60;
    } else {
        ES = 70; EX = (SW - FN * ES + 40) / 2; EY = APP_TOP + 46;
        OS = 39; OX = UI_PAD + 44; OY = SH - UI_PAD - FN * OS;
    }
}

static void waves(int x, int y, int s)
{
    int k;
    for (k = 0; k < 2; k++) {
        int yy = y + s * (36 + 26 * k) / 100;
        ui_thick_line(x + s * 22 / 100, yy + s / 14, x + s * 38 / 100, yy - s / 20, 3, UI_GREY);
        ui_thick_line(x + s * 38 / 100, yy - s / 20, x + s * 58 / 100, yy + s / 14, 3, UI_GREY);
        ui_thick_line(x + s * 58 / 100, yy + s / 14, x + s * 76 / 100, yy - s / 20, 3, UI_GREY);
    }
}

static void hull(int X, int Y, int s, const Ship *sh, int len, int fill, int selected)
{
    int x = X + sh->x * s, y = Y + sh->y * s, w = sh->vert ? s : len * s, h = sh->vert ? len * s : s, k;
    int p = s / 10 + 1;
    ui_round_rect(x + p, y + p, w - 2 * p + 1, h - 2 * p + 1, s * 2 / 5, selected ? 8 : 4, BLACK, fill);
    for (k = 0; k < len; k++)
        ui_fill_circle(x + (sh->vert ? s / 2 : k * s + s / 2), y + (sh->vert ? k * s + s / 2 : s / 2), s / 12, BLACK);
}

static void grid(int X, int Y, int s, const Fleet *f, int show, int last)
{
    int i, c;
    char b[4];
    for (i = 0; i < FN; i++) {
        SetFont(F_SMALL, BLACK);
        b[0] = (char)('A' + i); b[1] = 0;
        DrawTextRect(X + i * s, Y - 34, s, 30, b, ALIGN_CENTER | VALIGN_MIDDLE);
        snprintf(b, sizeof b, "%d", i + 1);
        DrawTextRect(X - 44, Y + i * s, 38, s, b, ALIGN_RIGHT | VALIGN_MIDDLE);
    }
    for (i = 0; i <= FN; i++) {
        FillArea(X + i * s, Y, 1, FN * s + 1, UI_GREY);
        FillArea(X, Y + i * s, FN * s + 1, 1, UI_GREY);
    }
    ui_thick_rect(X - 3, Y - 3, FN * s + 7, FN * s + 7, 3, BLACK);
    for (i = 0; i < NSHIP; i++) {
        int sunk = G.battle && fl_sunk(f, i);
        if (f->s[i].x >= 0 && (show || sunk))
            hull(X, Y, s, &f->s[i], ship_len[i], sunk ? UI_GREY_DARK : UI_GREY_LIGHT, !G.battle && i == G.sel);
    }
    for (c = 0; c < FC; c++) {
        int x = X + (c % FN) * s, y = Y + (c / FN) * s, k = fl_ship_at(f, c);
        if (!f->shot[c]) continue;
        if (k < 0) waves(x, y, s);
        else {
            int col = fl_sunk(f, k) ? WHITE : BLACK, a = s / 4;
            ui_thick_line(x + a, y + a, x + s - a, y + s - a, s / 9 + 2, col);
            ui_thick_line(x + s - a, y + a, x + a, y + s - a, s / 9 + 2, col);
        }
        if (c == last) ui_thick_rect(x + 2, y + 2, s - 3, s - 3, 5, BLACK);
    }
}

static void draw(void)
{
    int i;
    layout();
    if (!G.battle) {
        static const char *const l[3] = { "Drehen", "Zuf\xC3\xA4llig", "Gefecht beginnen" };
        int st[3] = { G.sel >= 0 ? UI_NORMAL : UI_DISABLED, UI_NORMAL, UI_PRIMARY };
        app_info("Stelle deine Flotte auf.");
        grid(OX, OY, OS, &G.me, 1, -1);
        SetFont(F_TEXT, BLACK);
        DrawTextRect(UI_PAD, OY + FN * OS + 20, SW - 2 * UI_PAD, APP_BOTTOM - OY - FN * OS - 20,
                     G.sel >= 0 ? "Tippe das neue Feld an - oder das Schiff nochmal zum Drehen."
                                : "Tippe ein Schiff an, um es zu versetzen.", ALIGN_CENTER | VALIGN_MIDDLE);
        app_bar(3, l, st);
        return;
    }
    app_info("Gegnerische Gew\xC3\xA4sser   \xC2\xB7   Sch\xC3\xBCsse: %d%s", G.shots,
             app_busy() ? "   \xC2\xB7   Der Gegner zielt ..." : "");
    grid(EX, EY, ES, &G.foe, app_over() == 2, G.last_foe);
    if (G.hint >= 0) ui_ring(EX + (G.hint % FN) * ES + ES / 2, EY + (G.hint / FN) * ES + ES / 2, ES * 2 / 5, 8, BLACK);
    grid(OX, OY, OS, &G.me, 1, G.last_me);
    {
        int x = OX + FN * OS + 36, w = SW - x - UI_PAD, y = OY - 40;
        SetFont(F_BOLD, BLACK);
        DrawTextRect(x, y, w, 40, "Gegnerische Flotte", ALIGN_LEFT | VALIGN_MIDDLE);
        for (i = 0; i < NSHIP; i++) {
            int yy = y + 52 + i * 42, k, sunk = fl_sunk(&G.foe, i);
            for (k = 0; k < ship_len[i]; k++)
                ui_round_rect(x + k * 30, yy + 6, 27, 27, 6, 3, BLACK, sunk ? BLACK : WHITE);
            SetFont(F_SMALL, BLACK);
            DrawTextRect(x + 166, yy, w - 166, 40, (char *)ship_name[i], ALIGN_LEFT | VALIGN_MIDDLE);
            if (sunk) FillArea(x + 166, yy + 21, StringWidth((char *)ship_name[i]), 3, BLACK);
        }
        for (i = 0; i < 2; i++) {
            SetFont(F_TEXT, BLACK);
            DrawTextRect(x, y + 280 + i * 78, w, 74, G.msg[i], ALIGN_LEFT | VALIGN_TOP);
        }
    }
}

static void report(char *out, const char *who, int c, int r, const Fleet *f)
{
    char at[8];
    snprintf(at, sizeof at, "%c%d", 'A' + c % FN, c / FN + 1);
    if (r == 2) snprintf(out, 96, "%s %s: %s versenkt!", who, at, ship_name[fl_ship_at(f, c)]);
    else snprintf(out, 96, "%s %s: %s", who, at, r ? "Treffer!" : "Wasser.");
}

static void foe_turn(void)
{
    int c = fl_target(&G.me, app_level()), r;
    if (c < 0) return;
    r = fl_shoot(&G.me, c);
    G.turn = 0; G.last_me = c;
    report(G.msg[1], "Gegner", c, r, &G.me);
    app_save();
    app_redraw();
    if (fl_lost(&G.me)) app_finish(0, 0, "Verloren", "Deine Flotte ist versenkt. Die gegnerischen Schiffe sind jetzt zu sehen.");
}

static void fire(int c)
{
    int r;
    if (G.foe.shot[c]) return;
    app_mark_dirty_start();
    r = fl_shoot(&G.foe, c);
    G.shots++; G.hint = -1; G.last_foe = c;
    report(G.msg[0], "Du", c, r, &G.foe);
    G.msg[1][0] = 0;
    if (fl_lost(&G.foe)) {
        app_save();
        app_finish(1, G.shots, "Gewonnen", "Die gegnerische Flotte ist versenkt.");
        return;
    }
    G.turn = 1;
    app_later(900, foe_turn);
    app_save();
    app_redraw();
}

static void tap(int x, int y)
{
    int s;
    layout();
    if (!G.battle && y >= APP_BOTTOM) {
        int b = app_bar_hit(x, y, 3);
        if (b == 0 && G.sel >= 0) {
            Ship t = G.me.s[G.sel];
            int k;
            t.vert = !t.vert;
            /* slide back until the turned ship fits */
            for (k = 0; k < ship_len[G.sel]; k++) {
                Ship u = t;
                if (u.vert) u.y -= (signed char)k; else u.x -= (signed char)k;
                if (fl_fits(&G.me, G.sel, u)) { G.me.s[G.sel] = u; break; }
            }
            if (k == ship_len[G.sel]) ui_toast("Hier ist zum Drehen kein Platz.", 1500);
        } else if (b == 1) { fl_random(&G.me); G.sel = -1; }
        else if (b == 2) { G.battle = 1; G.sel = -1; }
        else return;
        app_save(); app_redraw();
        return;
    }
    if (!G.battle) {
        int c, k;
        if (!ui_inside(x, y, OX, OY, FN * OS, FN * OS)) return;
        c = (y - OY) / OS * FN + (x - OX) / OS;
        k = fl_ship_at(&G.me, c);
        if (k >= 0) {
            if (G.sel == k) { tap(UI_PAD + 20, APP_BOTTOM + 40); return; }
            G.sel = k;
        } else if (G.sel >= 0) {
            Ship t = G.me.s[G.sel];
            t.x = (signed char)(c % FN); t.y = (signed char)(c / FN);
            if (!fl_fits(&G.me, G.sel, t)) { ui_toast("Dort passt das Schiff nicht.", 1500); return; }
            G.me.s[G.sel] = t;
        } else return;
        app_save(); app_redraw();
        return;
    }
    if (G.turn) { foe_turn(); return; }     /* resumed in the middle of the computer's turn */
    s = ES;
    if (ui_inside(x, y, EX, EY, FN * s, FN * s)) fire((y - EY) / s * FN + (x - EX) / s);
}

static const char *a1(int *dis) { *dis = app_over() || !G.battle; return "Tipp"; }
static void hint(void) { G.hint = fl_target(&G.foe, 2); app_redraw(); }
static const char *a2(int *dis) { *dis = app_over() || !G.battle; return "Aufgeben"; }
static void resign(int yes) { if (yes) app_finish(0, 0, "Aufgegeben", "Die gegnerischen Schiffe sind jetzt zu sehen."); }
static void on_a2(void) { ui_ask("Aufgeben?", "Das Gefecht gilt dann als verloren.", "Ja", "Nein", resign); }

static const AppDef def = {
    .title = "Flottenduell", .file = "flotte.sav", .magic = 0x464C5431, .rules = rules,
    .levels = levels, .nlevels = 3, .def_level = 1, .state = &G, .size = sizeof G,
    .score_unit = "Sch\xC3\xBCsse", .new_game = new_game, .draw = draw, .tap = tap,
    .a1 = a1, .on_a1 = hint, .a2 = a2, .on_a2 = on_a2,
};

int main(void) { app_run(&def); return 0; }
