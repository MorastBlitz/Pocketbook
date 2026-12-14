/* Zahlenschloss: find the code from the clues. */
#include <stdio.h>
#include <string.h>
#include "app.h"
#include "logic.h"

static struct {
    Lock l;
    int number, nent, mistakes, wrong, shown;
    unsigned char entry[4], struck[MAXCL][4], given[100];
    char hint[160];
} G;
static int KY, KH, CY, RH, BW;
static ifont *f_d;

static const char *const levels[] = { "Leicht (3 Ziffern)", "Mittel (3 Ziffern)", "Schwer (4 Ziffern)" };
static const char rules[] =
    "Finde den Code. Keine Ziffer kommt doppelt vor, er darf mit 0 beginnen.\n\n"
    "Jeder Hinweis nennt, wie viele seiner Ziffern im Code sind - am richtigen oder am falschen Platz. "
    "Es gibt genau eine L\xC3\xB6sung, geraten werden muss nie.\n\n"
    "Tippe eine Ziffer im Hinweis an, um sie als Notiz durchzustreichen. Gib den Code unten ein und "
    "tippe OK. \"Tipp\" nennt eine Folgerung aus ein oder zwei Hinweisen.";

static void new_game(int level)
{
    G.number = 1 + app_rnd(99999);
    app_srand((unsigned)G.number * 7 + level);
    zs_generate(&G.l, level);
}

static void layout(void)
{
    KH = SH / 6;
    KY = SH - KH - UI_PAD;
    CY = APP_TOP + 6;
    RH = (KY - CY - 250) / 6;
    if (G.l.ncl > 6) RH = (KY - CY - 250) / G.l.ncl;
    BW = G.l.len == 4 ? 84 : 96;
}

static void init(void) { f_d = OpenFont(DEFAULTFONTB, SH / 28, 1); }

static void digit_box(int x, int y, int h, int d, int struck)
{
    char b[2] = { (char)('0' + d), 0 };
    ui_round_rect(x, y, BW - 10, h, 12, 3, BLACK, struck ? UI_GREY_LIGHT : WHITE);
    SetFont(f_d, struck ? UI_GREY_DARK : BLACK);
    DrawTextRect(x, y, BW - 10, h, b, ALIGN_CENTER | VALIGN_MIDDLE);
    if (struck) ui_thick_line(x + 8, y + h - 10, x + BW - 18, y + 10, 7, BLACK);
}

static void describe(int k, char *s, int n)
{
    int h = G.l.hit[k], m = G.l.near[k];
    if (!h && !m) snprintf(s, n, "Keine Ziffer ist richtig.");
    else if (h && m) snprintf(s, n, "%d am richtigen Platz,\n%d am falschen Platz", h, m);
    else if (h) snprintf(s, n, "%d richtig,\nam richtigen Platz", h);
    else snprintf(s, n, "%d richtig,\naber am falschen Platz", m);
}

static void draw(void)
{
    int k, i, len = G.l.len, y, ex;
    char s[96];
    layout();
    app_info("R\xC3\xA4tsel Nr. %d   \xC2\xB7   Fehlversuche: %d", G.number, G.mistakes);
    for (k = 0; k < G.l.ncl; k++) {
        int h = RH - 14 > 96 ? 96 : RH - 14;
        y = CY + k * RH;
        SetFont(F_SMALL, UI_GREY_DARK);
        snprintf(s, sizeof s, "%d", k + 1);
        DrawTextRect(UI_PAD, y, 30, h, s, ALIGN_LEFT | VALIGN_MIDDLE);
        for (i = 0; i < len; i++) digit_box(UI_PAD + 36 + i * BW, y, h, G.l.clue[k][i], G.struck[k][i]);
        describe(k, s, sizeof s);
        SetFont(F_TEXT, BLACK);
        DrawTextRect(UI_PAD + 56 + len * BW, y - 6, SW - 2 * UI_PAD - 56 - len * BW, h + 12, s,
                     ALIGN_LEFT | VALIGN_MIDDLE);
    }
    y = KY - 240;
    FillArea(UI_PAD, y - 4, SW - 2 * UI_PAD, 3, BLACK);
    SetFont(F_TEXT, BLACK);
    DrawTextRect(UI_PAD, y + 6, SW - 2 * UI_PAD, 90,
                 G.hint[0] ? G.hint : G.wrong ? "Das Schloss bleibt zu. Versuche es noch einmal."
                 : app_over() ? (G.shown ? "Das war die L\xC3\xB6sung." : "Das Schloss ist offen!") : "Dein Code:",
                 ALIGN_CENTER | VALIGN_MIDDLE);
    ex = SW / 2 - len * 130 / 2;
    for (i = 0; i < len; i++) {
        ui_round_rect(ex + i * 130 + 8, y + 105, 114, 118, 16, i == G.nent && !app_over() ? 7 : 4, BLACK, WHITE);
        if (i < G.nent) {
            snprintf(s, sizeof s, "%d", G.entry[i]);
            SetFont(F_BIG, BLACK);
            DrawTextRect(ex + i * 130 + 8, y + 105, 114, 118, s, ALIGN_CENTER | VALIGN_MIDDLE);
        }
    }
    if (!app_over()) ui_keypad(UI_PAD, KY, SW - 2 * UI_PAD, KH, 9);
}

static void tap(int x, int y)
{
    int k, i, ch, len = G.l.len;
    for (k = 0; k < G.l.ncl; k++)
        for (i = 0; i < len; i++)
            if (ui_inside(x, y, UI_PAD + 36 + i * BW, CY + k * RH, BW, RH)) {
                G.struck[k][i] ^= 1;
                app_save();
                app_redraw();
                return;
            }
    ch = ui_keypad_hit(x, y, UI_PAD, KY, SW - 2 * UI_PAD, KH, 9);
    if (!ch) return;
    G.wrong = 0; G.hint[0] = 0;
    if (ch == 'B') { if (G.nent) G.nent--; }
    else if (ch == 'K') {
        if (G.nent < len) return;
        app_mark_dirty_start();
        if (!memcmp(G.entry, G.l.code, len)) {
            app_save();
            app_finish(1, G.mistakes, "Offen!", "Das Schloss ist geknackt.");
            return;
        }
        G.mistakes++; G.wrong = 1; G.nent = 0;
    } else if (G.nent < len) G.entry[G.nent++] = (unsigned char)(ch - '0');
    app_save();
    app_redraw();
}

static const char *a1(int *dis) { *dis = app_over(); return "Tipp"; }
static void hint(void)
{
    app_mark_dirty_start();
    G.wrong = 0;
    if (!zs_hint(&G.l, G.given, G.hint, sizeof G.hint)) {
        memset(G.given, 0, sizeof G.given);
        snprintf(G.hint, sizeof G.hint, "Alle einfachen Folgerungen sind genannt - kombiniere sie!");
    }
    app_save();
    app_redraw();
}

static const char *a2(int *dis) { *dis = app_over(); return "L\xC3\xB6sung"; }
static void solution_answer(int yes)
{
    if (!yes) return;
    memcpy(G.entry, G.l.code, 4);
    G.nent = G.l.len; G.shown = 1; G.hint[0] = 0;
    app_finish(0, 0, "Aufgegeben", "Der Code steht jetzt in den Feldern.");
}
static void solution(void)
{
    ui_ask("L\xC3\xB6sung zeigen?", "Das R\xC3\xA4tsel z\xC3\xA4hlt dann als aufgegeben.", "Ja", "Nein", solution_answer);
}

static const AppDef def = {
    .title = "Zahlenschloss", .file = "zahlenschloss.sav", .magic = 0x5A414831, .rules = rules,
    .levels = levels, .nlevels = 3, .def_level = 0, .state = &G, .size = sizeof G,
    .score_unit = "Fehlversuche", .init = init, .new_game = new_game, .draw = draw, .tap = tap,
    .a1 = a1, .on_a1 = hint, .a2 = a2, .on_a2 = solution,
};

int main(void) { app_run(&def); return 0; }
