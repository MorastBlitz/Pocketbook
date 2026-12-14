/* Tangram: fill the outline with the seven pieces. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"
#include "logic.h"
#include "figures.h"

static struct { Layout sol, cur; int sel, figure, hints; } G;
static int next_fig;
static unsigned long long done_figs;
static unsigned char target[TQ], solmask[TQ], curmask[TQ];
static int U, OX, OY;                          /* lattice unit in pixels, origin */

static const char *const levels[] = { "Leicht (mit Linien)", "Mittel", "Schwer", "Figuren" };
static const char rules[] =
    "F\xC3\xBClle den Umriss mit allen sieben Teilen.\n\n"
    "Teil unten antippen, dann die Stelle im Umriss: es rastet dort ein, wo es ganz hineinpasst. "
    "Ein gelegtes Teil antippen nimmt es wieder in die Hand. \"Drehen\" (oder nochmal antippen) dreht um "
    "90\xC2\xB0, \"Spiegeln\" braucht nur das Parallelogramm.\n\n"
    "Leicht zeigt die L\xC3\xB6sung mit feinen Linien, Mittel und Schwer nur den Umriss (Schwer: kompakte "
    "Formen). Figuren: 40 benannte Bilder. \"Tipp\" legt ein Teil an seinen Platz.";

static const int shade[NP] = { 0x303030, 0x686868, 0x909090, 0x484848, 0xA8A8A8, 0x787878, 0xB8B8B8 };

static void load_opt(void)
{
    FILE *f = fopen(ui_save_path("tangram.opt"), "r");
    if (f) { if (fscanf(f, "%d %llu", &next_fig, &done_figs) < 1) next_fig = 0; fclose(f); }
    if (next_fig < 0 || next_fig >= NFIG) next_fig = 0;
}
static void save_opt(void)
{
    FILE *f = fopen(ui_save_path("tangram.opt"), "w");
    if (f) { fprintf(f, "%d %llu\n", next_fig, done_figs); fclose(f); }
}

static void new_game(int level)
{
    int p;
    memset(&G.cur, 0, sizeof G.cur);
    G.sel = 0;
    G.figure = -1;
    if (level == 3) {
        G.figure = next_fig;
        for (p = 0; p < NP; p++) {
            const signed char *v = figures[G.figure].p + 4 * p;
            Piece t = { v[0], v[1], v[2], v[3], 1 };
            G.sol.p[p] = t;
        }
        next_fig = (next_fig + 1) % NFIG;
        save_opt();
    } else tg_random(&G.sol, level == 0 ? 0 : level == 1 ? 1 : 4);
    tg_centre(&G.sol);
}

static int tray_y(void) { return APP_BOTTOM - 450; }
#define SLOT_W ((SW - 2 * UI_PAD) / 4)
#define SLOT_H 225
#define TU 52

static void layout(void)
{
    int c, minx = TN, miny = TN, maxx = 0, maxy = 0, w, h, a = SW - 2 * UI_PAD - 20, b = tray_y() - APP_TOP - 30;
    tg_mask(&G.sol, solmask);
    for (c = 0; c < TQ; c++) {
        int x = (c / 4) % TN, y = (c / 4) / TN;
        target[c] = solmask[c] != 0;
        if (!target[c]) continue;
        if (x < minx) minx = x;
        if (x + 1 > maxx) maxx = x + 1;
        if (y < miny) miny = y;
        if (y + 1 > maxy) maxy = y + 1;
    }
    w = maxx - minx; h = maxy - miny;
    U = a / w < b / h ? a / w : b / h;
    if (U > 150) U = 150;
    OX = SW / 2 - (minx + maxx) * U / 2;
    OY = (APP_TOP + tray_y()) / 2 - (miny + maxy) * U / 2;
}

/* quarter under a screen point, -1 outside the lattice */
static int quarter_at(int px, int py)
{
    int gx = px - OX, gy = py - OY, x, y, dx, dy, q;
    if (gx < 0 || gy < 0) return -1;
    x = gx / U; y = gy / U;
    if (x >= TN || y >= TN) return -1;
    dx = 2 * (gx - x * U) - U; dy = 2 * (gy - y * U) - U;
    if (abs(dx) > abs(dy)) q = dx > 0 ? 1 : 3;
    else q = dy > 0 ? 2 : 0;
    return (y * TN + x) * 4 + q;
}

static int id_at(int px, int py)                  /* -1 outside, 0 empty, piece + 1 */
{
    int q = quarter_at(px, py);
    if (q < 0 || !target[q]) return -1;
    return curmask[q];
}

static void draw_board(void)
{
    int px, py, y0 = APP_TOP + 4, y1 = tray_y() - 6, level = app_level();
    static signed char *ids;
    if (!ids) ids = malloc((size_t)SW * (size_t)SH);
    if (!ids) return;
    tg_mask(&G.cur, curmask);
    for (py = y0 - 3; py < y1 + 3; py++)           /* look up every pixel only once */
        for (px = 0; px < SW; px++) ids[py * SW + px] = (signed char)id_at(px, py);
#define ID(x, y) ((x) < 0 || (x) >= SW ? -1 : ids[(y) * SW + (x)])
    for (py = y0; py < y1; py++) {
        int start = 0, prev = WHITE;
        for (px = 0; px <= SW; px++) {
            int col = WHITE;
            if (px < SW) {
                int i = ID(px, py);
                int n1 = ID(px - 3, py), n2 = ID(px + 3, py), n3 = ID(px, py - 3), n4 = ID(px, py + 3);
                if (i != n1 || i != n2 || i != n3 || i != n4)
                    col = (i < 0 || n1 < 0 || n2 < 0 || n3 < 0 || n4 < 0) ? BLACK : WHITE;
                else if (i > 0) col = shade[i - 1];
                else if (i == 0) {
                    col = UI_GREY_LIGHT;
                    if (level == 0) {
                        int q = quarter_at(px, py), a = quarter_at(px + 2, py), b = quarter_at(px, py + 2);
                        if ((a >= 0 && solmask[a] && solmask[a] != solmask[q]) ||
                            (b >= 0 && solmask[b] && solmask[b] != solmask[q])) col = 0x808080;
                    }
                }
            }
            if (col != prev) {
                if (prev != WHITE) FillArea(start, py, px - start, 1, prev);
                start = px; prev = col;
            }
        }
    }
}

static void draw_tray(void)
{
    int p, i;
    for (p = 0; p < NP; p++) {
        int x = UI_PAD + (p % 4) * SLOT_W, y = tray_y() + (p / 4) * SLOT_H;
        int xs[4], ys[4], n, mx = 0, my = 0;
        const Piece *pc = &G.cur.p[p];
        ui_round_rect(x + 5, y + 5, SLOT_W - 10, SLOT_H - 10, 16, p == G.sel && !pc->on ? 7 : 2,
                      p == G.sel && !pc->on ? BLACK : UI_GREY, WHITE);
        if (pc->on) continue;
        n = tg_polygon(p, pc->rot, pc->flip, xs, ys);
        for (i = 0; i < n; i++) { if (xs[i] > mx) mx = xs[i]; if (ys[i] > my) my = ys[i]; }
        for (i = 0; i < n; i++) {
            xs[i] = x + SLOT_W / 2 + (2 * xs[i] - mx) * TU / 2;
            ys[i] = y + SLOT_H / 2 + (2 * ys[i] - my) * TU / 2;
        }
        ui_fill_poly(xs, ys, n, shade[p]);
        for (i = 0; i < n; i++) ui_thick_line(xs[i], ys[i], xs[(i + 1) % n], ys[(i + 1) % n], 4, BLACK);
    }
    {
        int x = UI_PAD + 3 * SLOT_W, y = tray_y() + SLOT_H;
        int left = 0;
        char b[32];
        for (p = 0; p < NP; p++) left += !G.cur.p[p].on;
        snprintf(b, sizeof b, "noch %d", left);
        SetFont(F_BOLD, BLACK);
        DrawTextRect(x, y, SLOT_W, SLOT_H, b, ALIGN_CENTER | VALIGN_MIDDLE);
    }
}

static void draw(void)
{
    static const char *const l[2] = { "Drehen", "Spiegeln" };
    layout();
    if (G.figure >= 0)
        app_info("Figur %d von %d: %s%s", G.figure + 1, NFIG, figures[G.figure].name,
                 (done_figs >> G.figure) & 1 ? "  \xE2\x9C\x93" : "");
    else app_info("%s%s", levels[app_level()], G.hints ? "   \xC2\xB7   mit Tipp" : "");
    draw_board();
    draw_tray();
    app_bar(2, l, NULL);
}

static void check(void)
{
    int p;
    for (p = 0; p < NP; p++) if (!G.cur.p[p].on) return;
    if (G.figure >= 0) { done_figs |= 1ULL << G.figure; save_opt(); }
    app_finish(1, -1, "Geschafft", "Der Umriss ist ausgef\xC3\xBCllt.");
}

static void select_next(void)
{
    int k;
    for (k = 0; k < NP; k++) {
        int p = (G.sel + k) % NP;
        if (!G.cur.p[p].on) { G.sel = p; return; }
    }
}

/* nearest place around the tapped point where the piece lies inside the outline */
static int place(int p, int px, int py)
{
    int xs[4], ys[4], n, i, x, y, found = 0;
    double cx = 0, cy = 0, best = 2.2, tx = (px - OX) / (double)U, ty = (py - OY) / (double)U;
    Piece t = G.cur.p[p], pick = t;
    n = tg_polygon(p, t.rot, t.flip, xs, ys);
    for (i = 0; i < n; i++) { cx += xs[i] / (double)n; cy += ys[i] / (double)n; }
    for (y = 0; y < TN; y++)
        for (x = 0; x < TN; x++) {
            double d = hypot(x + cx - tx, y + cy - ty);
            if (d >= best) continue;
            t.x = (signed char)x; t.y = (signed char)y;
            if (tg_fits(&G.cur, p, &t, target)) { best = d; pick = t; found = 1; }
        }
    if (found) { pick.on = 1; G.cur.p[p] = pick; }
    return found;
}

static void changed(void)
{
    app_save();
    app_redraw();
}

static void tap(int x, int y)
{
    layout();
    if (y >= APP_BOTTOM) {
        int b = app_bar_hit(x, y, 2);
        Piece *pc = &G.cur.p[G.sel];
        if (b < 0 || pc->on) return;
        if (b == 0) pc->rot = (signed char)((pc->rot + 1) & 3);
        else pc->flip = !pc->flip;
        changed();
        return;
    }
    if (y >= tray_y()) {
        int p = (y - tray_y()) / SLOT_H * 4 + (x - UI_PAD) / SLOT_W;
        if (p < 0 || p >= NP || G.cur.p[p].on) return;
        if (p == G.sel) G.cur.p[p].rot = (signed char)((G.cur.p[p].rot + 1) & 3);
        G.sel = p;
        changed();
        return;
    }
    tg_mask(&G.cur, curmask);
    {
        int id = id_at(x, y);
        if (id > 0) {
            app_push_undo();
            G.cur.p[id - 1].on = 0;
            G.sel = id - 1;
            changed();
            return;
        }
    }
    if (G.cur.p[G.sel].on) return;
    app_push_undo();
    if (!place(G.sel, x, y)) { app_pop_undo(); ui_toast("Hier passt das Teil nicht hinein.", 1200); return; }
    app_mark_dirty_start();
    select_next();
    changed();
    check();
}

static int same_type(int a, int b) { return a == b || (a < 2 && b < 2) || ((a == 3 || a == 4) && (b == 3 || b == 4)); }

static int same_cells(int p, const Piece *a, int q, const Piece *b)
{
    short x[32], y[32];
    int n = tg_cells(p, a, x), m = tg_cells(q, b, y);
    return n == m && !memcmp(x, y, n * sizeof *x);
}

static const char *a1(int *dis) { *dis = app_over(); return "Tipp"; }
static void hint(void)
{
    int s, p, i, correct[NP] = { 0 }, done[NP] = { 0 };
    layout();
    for (p = 0; p < NP; p++)
        for (s = 0; s < NP; s++)
            if (G.cur.p[p].on && !done[s] && same_type(p, s) && same_cells(p, &G.cur.p[p], s, &G.sol.p[s])) {
                correct[p] = done[s] = 1;
                break;
            }
    for (s = 0; s < NP; s++) if (!done[s]) break;        /* largest missing piece first */
    if (s == NP) return;
    for (p = 0; p < NP; p++) if (same_type(p, s) && !correct[p]) break;
    if (p == NP) return;
    app_push_undo();
    app_mark_dirty_start();
    {
        short want[32], have[32];
        int n = tg_cells(s, &G.sol.p[s], want), q, m, j;
        for (q = 0; q < NP; q++) {
            if (!G.cur.p[q].on || q == p) continue;
            m = tg_cells(q, &G.cur.p[q], have);
            for (i = 0; i < n; i++) for (j = 0; j < m; j++) if (want[i] == have[j]) G.cur.p[q].on = 0;
        }
    }
    G.cur.p[p] = G.sol.p[s];
    G.hints++;
    G.sel = p;
    select_next();
    changed();
    check();
}

static const AppDef def = {
    .title = "Tangram", .file = "tangram.sav", .magic = 0x54414E31, .rules = rules,
    .levels = levels, .nlevels = 4, .def_level = 0, .state = &G, .size = sizeof G, .undo = 1,
    .init = load_opt, .new_game = new_game, .draw = draw, .tap = tap, .a1 = a1, .on_a1 = hint,
};

int main(void) { app_run(&def); return 0; }
