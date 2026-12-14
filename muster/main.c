/* Musterreihe: which symbol comes next? */
#include <stdio.h>
#include <string.h>
#include "app.h"

#define ROWS 6
#define MAXLEN 12
/* a symbol is shape * 3 + fill */
static struct {
    int round, len, nans, mistakes, solved, hint;
    int row[MAXLEN], ans[4], crossed[4];
} G;

static const char *const levels[] = { "Leicht", "Mittel", "Schwer" };
static const char rules[] =
    "In jeder Reihe wiederholt sich ein Muster, der letzte Platz ist leer. Tippe unten das Zeichen an, "
    "das dorthin geh\xC3\xB6rt, dann \"Weiter\". Ein Spiel hat 6 Reihen.\n\n"
    "Falsche Antworten werden durchgestrichen und gez\xC3\xA4hlt.\n\n"
    "Leicht: zwei Zeichen. Mittel: bis zu drei Zeichen in l\xC3\xA4ngeren Gruppen. "
    "Schwer: Form und F\xC3\xBCllung folgen jeweils ihrem eigenen Muster.";

static void shuffle(int *a, int n)
{
    int i;
    for (i = n - 1; i > 0; i--) { int j = app_rnd(i + 1), t = a[i]; a[i] = a[j]; a[j] = t; }
}

static void make_row(void)
{
    int level = app_level(), i, right;
    int shapes[UI_NSHAPES] = { 0, 1, 2, 3, 4 }, fills[3] = { 0, 1, 2 };
    shuffle(shapes, UI_NSHAPES);
    shuffle(fills, 3);
    G.solved = 0; G.hint = 0;
    memset(G.crossed, 0, sizeof G.crossed);
    if (level < 2) {
        static const char *const easy[] = { "AB", "AAB", "ABB", "AABB" };
        static const char *const mid[] = { "ABC", "AABC", "ABBC", "ABCC", "ABAC", "AAABB", "AABCC", "ABCB" };
        const char *p = level ? mid[app_rnd(8)] : easy[app_rnd(4)];
        int n = (int)strlen(p), sym[3], have = 0;
        for (i = 0; i < 3; i++) sym[i] = shapes[i] * 3 + (level ? fills[app_rnd(3)] : fills[i % 2]);
        G.len = n * 2 + 1 + app_rnd(n);
        if (G.len < 7) G.len = 7;
        if (G.len > MAXLEN) G.len = MAXLEN;
        for (i = 0; i < G.len; i++) G.row[i] = sym[p[i % n] - 'A'];
        right = G.row[G.len - 1];
        G.nans = level ? 4 : 3;
        for (i = 0; i < 3; i++) if (strchr(p, 'A' + i)) G.ans[have++] = sym[i];
        while (have < G.nans) {
            int c = shapes[app_rnd(UI_NSHAPES)] * 3 + app_rnd(3), k;
            for (k = 0; k < have; k++) if (G.ans[k] == c) break;
            if (k == have) G.ans[have++] = c;
        }
    } else {
        static const char *const sp[] = { "ABC", "AAB", "ABB", "AABB", "ABCB" };
        static const char *const fp[] = { "AB", "AAB", "ABB", "AABB" };
        const char *a = sp[app_rnd(5)], *b;
        int na, nb, f1 = 0, f2 = 2;
        do b = fp[app_rnd(4)]; while (!strcmp(a, b));
        na = (int)strlen(a); nb = (int)strlen(b);
        if (app_rnd(2)) { f1 = 2; f2 = 0; }
        G.len = MAXLEN;
        for (i = 0; i < G.len; i++)
            G.row[i] = shapes[a[i % na] - 'A'] * 3 + (b[i % nb] == 'A' ? f1 : f2);
        right = G.row[G.len - 1];
        G.nans = 4;
        {
            int s = right / 3, f = right % 3, other = shapes[0] == s ? shapes[1] : shapes[0];
            G.ans[0] = right; G.ans[1] = s * 3 + (2 - f); G.ans[2] = other * 3 + f; G.ans[3] = other * 3 + (2 - f);
        }
    }
    shuffle(G.ans, G.nans);
}

static void new_game(int level) { (void)level; G.round = 0; make_row(); }

/* geometry */
static int cell(void) { return (SW - 2 * UI_PAD) / 6; }
static int row_y(void) { return APP_TOP + 80; }
static int ans_y(void) { return row_y() + 2 * cell() + 200; }
static int ans_x(int i) { int w = (SW - 2 * UI_PAD) / 4; return SW / 2 - G.nans * w / 2 + i * w; }

static void symbol(int s, int cx, int cy, int r) { ui_shape(s / 3, s % 3, cx, cy, r); }

static void draw(void)
{
    int i, cs = cell(), w = (SW - 2 * UI_PAD) / 4;
    app_info("Reihe %d von %d   \xC2\xB7   Fehler: %d", G.round + 1, ROWS, G.mistakes);
    for (i = 0; i < G.len; i++) {
        int x = UI_PAD + (i % 6) * cs, y = row_y() + (i / 6) * (cs + 30);
        if (i == G.len - 1 && !G.solved) {
            ui_round_rect(x + 8, y + 8, cs - 16, cs - 16, 16, 6, BLACK, UI_GREY_LIGHT);
            SetFont(F_BIG, BLACK);
            DrawTextRect(x, y, cs, cs, "?", ALIGN_CENTER | VALIGN_MIDDLE);
        } else {
            if (i == G.len - 1) ui_round_rect(x + 8, y + 8, cs - 16, cs - 16, 16, 6, BLACK, WHITE);
            symbol(G.row[i], x + cs / 2, y + cs / 2, cs * 31 / 100);
        }
    }
    SetFont(F_TEXT, BLACK);
    DrawTextRect(UI_PAD, ans_y() - 80, SW - 2 * UI_PAD, 60, G.solved ? "Richtig!" : "Was kommt als N\xC3\xA4" "chstes?",
                 ALIGN_CENTER | VALIGN_MIDDLE);
    for (i = 0; i < G.nans; i++) {
        int x = ans_x(i), y = ans_y(), right = G.ans[i] == G.row[G.len - 1];
        int mark = (G.hint || G.solved) && right;
        ui_round_rect(x + 10, y, w - 20, w - 20, 20, mark ? 10 : 3, BLACK, WHITE);
        symbol(G.ans[i], x + w / 2, y + (w - 20) / 2, w * 27 / 100);
        if (G.crossed[i]) {
            ui_thick_line(x + 25, y + 15, x + w - 25, y + w - 35, 10, BLACK);
            ui_thick_line(x + w - 25, y + 15, x + 25, y + w - 35, 10, BLACK);
        }
    }
    if (G.solved && G.round < ROWS - 1) {
        static const char *const l[1] = { "Weiter" };
        static const int st[1] = { UI_PRIMARY };
        app_bar(1, l, st);
    }
}

static void tap(int x, int y)
{
    int i, w = (SW - 2 * UI_PAD) / 4;
    if (G.solved) {
        if (y >= APP_BOTTOM) { G.round++; make_row(); app_save(); app_redraw(); }
        return;
    }
    for (i = 0; i < G.nans; i++) {
        if (!ui_inside(x, y, ans_x(i), ans_y(), w, w - 20) || G.crossed[i]) continue;
        app_mark_dirty_start();
        if (G.ans[i] == G.row[G.len - 1]) G.solved = 1;
        else { G.crossed[i] = 1; G.mistakes++; }
        app_save();
        app_redraw();
        if (G.solved && G.round == ROWS - 1) app_finish(1, G.mistakes, "Geschafft", "Alle 6 Reihen fortgesetzt.");
        return;
    }
}

static const char *a1(int *dis) { *dis = app_over() || G.solved; return "Tipp"; }
static void hint(void) { G.hint = 1; app_redraw(); }

static const AppDef def = {
    .title = "Musterreihe", .file = "muster.sav", .magic = 0x4D555331, .rules = rules,
    .levels = levels, .nlevels = 3, .def_level = 0, .state = &G, .size = sizeof G,
    .score_unit = "Fehler", .new_game = new_game, .draw = draw, .tap = tap, .a1 = a1, .on_a1 = hint,
};

int main(void) { app_run(&def); return 0; }
