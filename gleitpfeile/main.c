/* Gleitpfeile: send every arrow out of the field. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"
#include "logic.h"

static struct { Lanes g; int moves, misses, blocker, hint, total; } G;
static int GX, GY, CS;

static const char *const levels[] = { "Leicht", "Mittel", "Schwer (gleiten)", "Meister", "Gro\xC3\x9Fmeister", "Formen" };
static const char rules[] =
    "Schicke alle Pfeile aus dem Feld. Ein angetippter Pfeil gleitet in Richtung seiner Spitze hinaus, "
    "wenn der Weg bis zum Rand frei ist.\n\n"
    "Versperrt: Bei Leicht, Mittel und Formen bleibt er liegen, der st\xC3\xB6rende Pfeil wird gestrichelt "
    "umrahmt. Ab Schwer gleitet er bis zum n\xC3\xA4" "chsten Pfeil und kann dort andere dauerhaft blockieren - "
    "dann hilft \"R\xC3\xBC" "ckg\xC3\xA4ngig\".\n\n"
    "Meister und Gro\xC3\x9Fmeister z\xC3\xA4hlen jeden Tipp, der keinen Pfeil hinausbringt, als Fehler. "
    "Meister hat weder Tipp noch Rahmen.";

static void new_game(int level)
{
    gl_generate(&G.g, level);
    G.total = G.g.narr; G.blocker = -1; G.hint = -1;
}

static void center(int c, int *x, int *y) { *x = GX + (c % G.g.n) * CS + CS / 2; *y = GY + (c / G.g.n) * CS + CS / 2; }

static void draw_arrow(int i)
{
    static const int DX[4] = { 0, 1, 0, -1 }, DY[4] = { -1, 0, 1, 0 };
    const Arrow *a = &G.g.a[i];
    int k, x, y, px, py, w = CS * 20 / 100, h = CS * 34 / 100, d = a->dir;
    int xs[3], ys[3];
    if (w < 8) w = 8;
    for (k = a->len - 1; k > 0; k--) {
        center(a->c[k], &x, &y);
        center(a->c[k - 1], &px, &py);
        FillArea((x < px ? x : px) - w / 2, (y < py ? y : py) - w / 2, abs(px - x) + w, abs(py - y) + w, BLACK);
    }
    center(a->c[0], &x, &y);
    xs[0] = x + DX[d] * CS * 44 / 100; ys[0] = y + DY[d] * CS * 44 / 100;
    xs[1] = x - DX[d] * CS * 4 / 100 - DY[d] * h; ys[1] = y - DY[d] * CS * 4 / 100 + DX[d] * h;
    xs[2] = x - DX[d] * CS * 4 / 100 + DY[d] * h; ys[2] = y - DY[d] * CS * 4 / 100 - DX[d] * h;
    ui_fill_poly(xs, ys, 3, BLACK);
    center(a->c[a->len - 1], &x, &y);
    ui_fill_circle(x, y, w * 3 / 4, BLACK);
    if (i == G.hint) {                         /* white core marks the suggested arrow */
        for (k = a->len - 1; k > 0; k--) {
            center(a->c[k], &x, &y);
            center(a->c[k - 1], &px, &py);
            FillArea((x < px ? x : px) - w / 6, (y < py ? y : py) - w / 6, abs(px - x) + w / 3, abs(py - y) + w / 3, WHITE);
        }
    }
}

static void dashed(int x, int y, int s)
{
    int i, d = s / 5;
    for (i = 0; i < s; i += 2 * d) {
        int l = i + d > s ? s - i : d;
        FillArea(x + i, y, l, 4, BLACK); FillArea(x + i, y + s - 4, l, 4, BLACK);
        FillArea(x, y + i, 4, l, BLACK); FillArea(x + s - 4, y + i, 4, l, BLACK);
    }
}

static void draw(void)
{
    int c, i, k, n = G.g.n, side = SW - 2 * UI_PAD, high = APP_BOTTOM - APP_TOP - 20;
    if (high < side) side = high;
    CS = side / n;
    if (CS > 150) CS = 150;
    GX = SW / 2 - n * CS / 2;
    GY = (APP_TOP + APP_BOTTOM) / 2 - n * CS / 2;
    if (app_level() == 3 || app_level() == 4)
        app_info("Pfeile: %d   \xC2\xB7   Z\xC3\xBCge: %d   \xC2\xB7   Fehler: %d", gl_left(&G.g), G.moves, G.misses);
    else app_info("Pfeile: %d von %d   \xC2\xB7   Z\xC3\xBCge: %d", gl_left(&G.g), G.total, G.moves);
    for (c = 0; c < n * n; c++) {
        int x, y;
        if (!G.g.mask[c]) continue;
        center(c, &x, &y);
        ui_fill_circle(x, y, 3, UI_GREY);
    }
    if (app_level() != 5) ui_thick_rect(GX - 8, GY - 8, n * CS + 16, n * CS + 16, 3, BLACK);
    for (i = 0; i < G.g.narr; i++) if (G.g.a[i].alive) draw_arrow(i);
    if (G.blocker >= 0 && G.g.a[G.blocker].alive)
        for (k = 0; k < G.g.a[G.blocker].len; k++) {
            int x, y;
            center(G.g.a[G.blocker].c[k], &x, &y);
            dashed(x - CS / 2 + 1, y - CS / 2 + 1, CS - 2);
        }
}

static void tap(int x, int y)
{
    int i, b, steps, lv = app_level();
    if (!ui_inside(x, y, GX, GY, G.g.n * CS, G.g.n * CS)) return;
    i = gl_at(&G.g, (y - GY) / CS * G.g.n + (x - GX) / CS);
    if (i < 0) return;
    app_mark_dirty_start();
    steps = gl_look(&G.g, i, &b);
    G.hint = -1; G.blocker = -1;
    if (b < 0) {
        app_push_undo();
        G.g.a[i].alive = 0;
        G.moves++;
    } else {
        if (lv != 3) G.blocker = b;
        if (G.g.glide && steps) {
            app_push_undo();
            gl_glide(&G.g, i, steps);
            G.moves++;
        }
        if (lv == 3 || lv == 4) G.misses++;
    }
    app_save();
    app_redraw();
    if (!gl_left(&G.g)) {
        char buf[100];
        if (lv == 3 || lv == 4) snprintf(buf, sizeof buf, "Das Feld ist leer.\nFehler: %d", G.misses);
        else snprintf(buf, sizeof buf, "Das Feld ist leer.");
        app_finish(1, lv == 3 || lv == 4 ? G.misses + G.moves : G.moves, "Geschafft", buf);
    }
}

static const char *a1(int *dis) { *dis = app_over() || app_level() == 3; return "Tipp"; }
static void hint(void)
{
    ShowHourglass();
    G.hint = gl_hint(&G.g);
    HideHourglass();
    G.blocker = -1;
    app_mark_dirty_start();
    app_redraw();
    if (G.hint < 0) ui_info("Tipp", "Kein Weg gefunden. Nimm ein paar Z\xC3\xBCge zur\xC3\xBC" "ck.");
}

/* undo restores the arrows, but misses stay counted */
static int keep_misses;
static void undone(void) { G.hint = -1; G.blocker = -1; if (keep_misses > G.misses) G.misses = keep_misses; G.moves++; }
static void tap_track(int x, int y) { tap(x, y); keep_misses = G.misses; }
static void fresh(int level) { new_game(level); keep_misses = 0; }

static const AppDef def = {
    .title = "Gleitpfeile", .file = "gleitpfeile.sav", .magic = 0x474C4931, .rules = rules,
    .levels = levels, .nlevels = 6, .def_level = 0, .state = &G, .size = sizeof G, .undo = 1,
    .score_unit = "Z\xC3\xBCge", .new_game = fresh, .draw = draw, .tap = tap_track,
    .a1 = a1, .on_a1 = hint, .undone = undone,
};

int main(void) { app_run(&def); return 0; }
