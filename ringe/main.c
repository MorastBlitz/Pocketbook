/* Ringe loesen: turn hooked rings until they slip off. */
#include <math.h>
#include <stdio.h>
#include "app.h"
#include "logic.h"

static struct { Rings r; int moves, best, sel, hint, hint_turn; } G;
static double R, SP, CX0, CY0;

static const char *const levels[] = { "Leicht", "Mittel", "Schwer" };
static const char rules[] =
    "Die Ringe sind ineinander verhakt, jeder hat eine L\xC3\xBC" "cke. An einem der beiden Kreuzungspunkte "
    "liegt der eine oben, am anderen der andere - der untere ist dort unterbrochen.\n\n"
    "Tippe einen Ring an: ist er frei, kommt er heraus, sonst dreht er sich eine Vierteldrehung nach rechts. "
    "Eingehakte Ringe drehen sich gegenl\xC3\xA4ufig mit. Die Kn\xC3\xB6pfe unten drehen den gew\xC3\xA4hlten Ring.\n\n"
    "Frei ist ein Ring, wenn seine L\xC3\xBC" "cke dort sitzt, wo der verhakte Ring oben liegt. Mit zwei oder "
    "mehr Nachbarn kommt er noch nicht frei. Ziel: alle Ringe entfernen.";

static void new_game(int level)
{
    rg_generate(&G.r, level);
    G.best = rg_solve(&G.r, NULL, NULL);
    G.sel = -1; G.hint = -1;
}

static void layout(void)
{
    int i, minx = 99, maxx = -99, miny = 99, maxy = -99;
    double w, h, a = (SW - 2.0 * UI_PAD), b = APP_BOTTOM - APP_TOP - 20;
    for (i = 0; i < G.r.n; i++) {
        if (G.r.x[i] < minx) minx = G.r.x[i];
        if (G.r.x[i] > maxx) maxx = G.r.x[i];
        if (G.r.y[i] < miny) miny = G.r.y[i];
        if (G.r.y[i] > maxy) maxy = G.r.y[i];
    }
    w = (maxx - minx) * 1.5 + 2.2; h = (maxy - miny) * 1.5 + 2.2;
    R = a / w < b / h ? a / w : b / h;
    if (R > 190) R = 190;
    SP = 1.5 * R;
    CX0 = SW / 2.0 - (minx + maxx) * SP / 2;
    CY0 = (APP_TOP + APP_BOTTOM) / 2.0 - (miny + maxy) * SP / 2;
}

static void center(int i, double *x, double *y) { *x = CX0 + G.r.x[i] * SP; *y = CY0 + G.r.y[i] * SP; }

/* crossing point c of the link between rings a and b */
static void crossing(int a, int b, int c, double *x, double *y)
{
    double ax, ay, bx, by, h = sqrt(R * R - SP * SP / 4);
    int d = rg_dir(&G.r, a, b);
    center(a, &ax, &ay); center(b, &bx, &by);
    *x = (ax + bx) / 2; *y = (ay + by) / 2;
    if (d & 1) *x += (c == 0 || c == 1) ? h : -h;
    else *y += (c == 1 || c == 2) ? h : -h;
}

static void draw_ring(int i)
{
    double cx, cy, T = R * 0.17, ga, cutx[4], cuty[4];
    int other[4], ncut = 0, k, px, py, x0, x1, y0, y1;
    int fill = i == G.sel ? UI_GREY : UI_GREY_LIGHT;
    center(i, &cx, &cy);
    ga = (-45 + 90 * G.r.gap[i]) * M_PI / 180;
    for (k = 0; k < G.r.nlink; k++) {
        int a = G.r.link[k].a, b = G.r.link[k].b, c1, c2, under;
        if ((a != i && b != i) || G.r.out[a] || G.r.out[b]) continue;
        rg_crossings(rg_dir(&G.r, a, b), &c1, &c2);
        under = G.r.link[k].atop == c1 ? c2 : c1;        /* b on top: a is under */
        if (b == i) under = G.r.link[k].atop;
        crossing(a, b, under, &cutx[ncut], &cuty[ncut]);
        other[ncut++] = a == i ? b : a;
    }
    x0 = (int)(cx - R - T); x1 = (int)(cx + R + T); y0 = (int)(cy - R - T); y1 = (int)(cy + R + T);
    for (py = y0; py <= y1; py++) {
        int start = x0, prev = -1;
        for (px = x0; px <= x1 + 1; px++) {
            double dx = px - cx, dy = py - cy, rr = sqrt(dx * dx + dy * dy), e = fabs(rr - R);
            int col = -1;
            if (px <= x1 && e <= T / 2) {
                double diff = remainder(atan2(dy, dx) - ga, 2 * M_PI);
                if (fabs(diff) > 0.40) {
                    col = (e > T / 2 - 5 || fabs(diff) < 0.40 + 5 / R) ? BLACK : fill;
                    for (k = 0; k < ncut; k++) {         /* broken where it lies underneath */
                        double ox, oy;
                        center(other[k], &ox, &oy);
                        if (hypot(px - cutx[k], py - cuty[k]) < T * 2 &&
                            fabs(hypot(px - ox, py - oy) - R) < T / 2 + T * 0.45) col = -1;
                    }
                }
            }
            if (col != prev) {
                if (prev >= 0) FillArea(start, py, px - start, 1, prev);
                start = px; prev = col;
            }
        }
    }
    for (k = -1; k <= 1; k += 2) {                     /* knobs mark the ends of the gap */
        double a = ga + k * 0.40;
        ui_fill_circle((int)lround(cx + cos(a) * R), (int)lround(cy + sin(a) * R), (int)(T * 0.72), BLACK);
    }
}

static void draw(void)
{
    int i, left = 0;
    static const char *const l2[2] = { "Links drehen", "Rechts drehen" };
    int st[2];
    layout();
    for (i = 0; i < G.r.n; i++) left += !G.r.out[i];
    if (G.hint >= 0)
        app_info("Tipp: Ring %d %s", G.hint + 1,
                 !G.hint_turn ? "herausnehmen" : G.hint_turn > 0 ? "rechts drehen" : "links drehen");
    else app_info("Z\xC3\xBCge: %d   \xC2\xB7   mindestens: %d   \xC2\xB7   Ringe: %d", G.moves, G.best, left);
    for (i = 0; i < G.r.n; i++) {
        double x, y;
        char b[4];
        if (G.r.out[i]) continue;
        draw_ring(i);
        center(i, &x, &y);
        if (i == G.hint) ui_ring((int)x, (int)y, (int)(R * 0.34), 7, BLACK);
        snprintf(b, sizeof b, "%d", i + 1);
        SetFont(F_BIG, BLACK);
        DrawTextRect((int)x - 40, (int)y - 40, 80, 80, b, ALIGN_CENTER | VALIGN_MIDDLE);
    }
    st[0] = st[1] = G.sel >= 0 ? UI_NORMAL : UI_DISABLED;
    app_bar(2, l2, st);
}

static void after(void)
{
    G.moves++; G.hint = -1;
    app_save();
    app_redraw();
    if (rg_done(&G.r)) app_finish(1, G.moves, "Geschafft", "Alle Ringe sind gel\xC3\xB6st.");
}

static void turn(int i, int d)
{
    app_push_undo();
    app_mark_dirty_start();
    rg_turn(&G.r, i, d);
    G.sel = i;
    after();
}

static void tap(int x, int y)
{
    int i, best = -1;
    double bd = 1e9;
    if (y >= APP_BOTTOM) {
        int b = app_bar_hit(x, y, 2);
        if (b >= 0 && G.sel >= 0 && !G.r.out[G.sel]) turn(G.sel, b ? 1 : -1);
        return;
    }
    for (i = 0; i < G.r.n; i++) {
        double cx, cy, d;
        if (G.r.out[i]) continue;
        center(i, &cx, &cy);
        d = hypot(x - cx, y - cy);
        if (d < bd && d < R * 1.15) { bd = d; best = i; }
    }
    if (best < 0) return;
    if (rg_free(&G.r, best)) {
        app_push_undo();
        app_mark_dirty_start();
        G.r.out[best] = 1;
        G.sel = -1;
        after();
    } else turn(best, 1);
}

static const char *a1(int *dis) { *dis = app_over(); return "Tipp"; }
static void hint(void)
{
    int r = -1, t = 0;
    ShowHourglass();
    if (rg_solve(&G.r, &r, &t) > 0) { G.hint = r; G.hint_turn = t; if (t) G.sel = r; }
    HideHourglass();
    app_mark_dirty_start();
    app_redraw();
}
static void undone(void) { G.hint = -1; }

static const AppDef def = {
    .title = "Ringe l\xC3\xB6sen", .file = "ringe.sav", .magic = 0x52494E31, .rules = rules,
    .levels = levels, .nlevels = 3, .def_level = 0, .state = &G, .size = sizeof G, .undo = 1,
    .score_unit = "Z\xC3\xBCge", .new_game = new_game, .draw = draw, .tap = tap,
    .a1 = a1, .on_a1 = hint, .undone = undone,
};

int main(void) { app_run(&def); return 0; }
