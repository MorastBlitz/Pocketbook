/*
 * Denksport v2 - logic, math, visual and memory puzzles for PocketBook.
 * Uses the shared look from common/ui.c.
 */
#include <inkview.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

#include "ui.h"
#include "gen.h"

#define SAVE_MAGIC 0x44534b32   /* "DSK2" */
#define NHIST 20
#define NDAYS 60

typedef struct { int day; short secs, errors, value, diff; } Rec;
typedef struct { int day; short value, done; short vals[3]; short pz[3]; } DayRec;

static struct {
    int magic;
    int diff[NP];
    int nhist[NP];
    Rec hist[NP][NHIST];
    int ndays;
    DayRec days[NDAYS];
} S;

static const char *const diff_names[3] = { "Leicht", "Mittel", "Schwer" };

enum { SC_HOME, SC_INTRO, SC_PLAY, SC_RESULT, SC_STATS };
static int screen = SC_HOME;

/* round state */
static int pz, diff, item, errors;
static struct timeval t_start;
static long paused_ms;
static int last_secs, last_value, last_best;
static int in_training, train_step, train_pz[3];

/* puzzle data */
static Mauer M;
static Symbol SY;
static Futoshiki FU;
static Pfad PF;
static Zahnrad ZR;
static Figuren FG;
static Zaehlen ZC;
static Gedaechtnis GD;
static int ug[64], wrong[64], sel = -1;
static char typed[8];
static int gd_showing;
static struct timeval gd_show_start;

/* play layout */
static int CY0, CH0, IY, IH, KY, KH;

static void show_home(void);
static void show_intro(int p);
static void start_round(void);
static void next_item(void);
static void draw_play(int full);

/* ================================================================== */
/* persistence                                                         */
/* ================================================================== */

static void save_all(void)
{
    FILE *f = fopen(ui_save_path("denksport2.sav"), "wb");
    S.magic = SAVE_MAGIC;
    if (f) { fwrite(&S, sizeof S, 1, f); fclose(f); }
}

static void load_all(void)
{
    FILE *f = fopen(ui_save_path("denksport2.sav"), "rb");
    if (f) {
        if (fread(&S, sizeof S, 1, f) != 1 || S.magic != SAVE_MAGIC) memset(&S, 0, sizeof S);
        fclose(f);
    }
}

static DayRec *day_rec(int day, int create)
{
    if (S.ndays > 0 && S.days[S.ndays - 1].day == day) return &S.days[S.ndays - 1];
    if (!create) return NULL;
    if (S.ndays == NDAYS) { memmove(S.days, S.days + 1, sizeof(DayRec) * (NDAYS - 1)); S.ndays--; }
    memset(&S.days[S.ndays], 0, sizeof(DayRec));
    S.days[S.ndays].day = day;
    return &S.days[S.ndays++];
}

static int best_value(int p, int d)
{
    int i, b = -1;
    for (i = 0; i < S.nhist[p]; i++)
        if ((d < 0 || S.hist[p][i].diff == d) && S.hist[p][i].value > b) b = S.hist[p][i].value;
    return b;
}

static void add_hist(int p, int d, int secs, int errs, int value)
{
    Rec *r;
    if (S.nhist[p] == NHIST) { memmove(S.hist[p], S.hist[p] + 1, sizeof(Rec) * (NHIST - 1)); S.nhist[p]--; }
    r = &S.hist[p][S.nhist[p]++];
    r->day = ui_today(); r->secs = secs; r->errors = errs; r->value = value; r->diff = d;
}

static void plan_training(void)
{
    static const int math[2] = { P_MAUER, P_SYMBOL }, logic[2] = { P_FUTOSHIKI, P_PFAD };
    static const int other[4] = { P_ZAHNRAD, P_FIGUREN, P_ZAEHLEN, P_GEDAECHTNIS };
    int d = ui_today();
    train_pz[0] = math[d % 2];
    train_pz[1] = other[d % 4];
    train_pz[2] = logic[(d / 2) % 2];
}

static unsigned seed_now(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (unsigned)(tv.tv_sec * 2654435761u ^ tv.tv_usec * 40503u ^ getpid());
}

/* ================================================================== */
/* day strip (home + statistics)                                       */
/* ================================================================== */

static void draw_day_strip(int y, int h)
{
    int i, n = 14, w = (SW - 2 * UI_PAD) / n, d0 = ui_today() - n + 1;
    SetFont(F_SMALL, BLACK);
    DrawTextRect(UI_PAD, y - 44, SW - 2 * UI_PAD, 40, (char *)"Tagestraining der letzten 14 Tage",
                 ALIGN_LEFT | VALIGN_MIDDLE);
    for (i = 0; i < n; i++) {
        DayRec *r = NULL;
        int k, x = UI_PAD + i * w;
        for (k = 0; k < S.ndays; k++) if (S.days[k].day == d0 + i) r = &S.days[k];
        if (r && r->done == 7) {
            char b[8];
            ui_round_rect(x + 3, y, w - 6, h, 8, 2, BLACK, UI_GREY_DARK);
            snprintf(b, sizeof b, "%d", r->value);
            SetFont(F_SMALL, WHITE);
            DrawTextRect(x + 3, y, w - 6, h, b, ALIGN_CENTER | VALIGN_MIDDLE);
        } else {
            ui_round_rect(x + 3, y, w - 6, h, 8, 2, BLACK, (r && r->done) ? UI_GREY_LIGHT : WHITE);
        }
        if (d0 + i == ui_today()) FillArea(x + 3, y + h + 5, w - 6, 5, BLACK);
    }
}

/* ================================================================== */
/* home                                                                */
/* ================================================================== */

static int h_train_y, h_train_h, h_grid_y, h_cell_h, h_cell_w;

static void show_home(void)
{
    char buf[160];
    int i;
    DayRec *r = day_rec(ui_today(), 0);
    screen = SC_HOME;
    in_training = 0;
    ClearScreen();
    ui_header("Denksport", "Statistik", NULL);

    h_train_y = UI_TB + 24;
    h_train_h = SH / 9;
    if (r && r->done == 7)
        snprintf(buf, sizeof buf, "Tagestraining erledigt \xE2\x80\x93 Tageswert %d", r->value);
    else if (r && r->done)
        snprintf(buf, sizeof buf, "Tagestraining fortsetzen");
    else
        snprintf(buf, sizeof buf, "Tagestraining starten\n3 R\xC3\xA4tsel aus verschiedenen Bereichen");
    ui_button(UI_PAD, h_train_y, SW - 2 * UI_PAD, h_train_h, buf, F_BOLD,
              (r && r->done == 7) ? UI_NORMAL : UI_PRIMARY);

    h_grid_y = h_train_y + h_train_h + 24;
    h_cell_w = (SW - 2 * UI_PAD - 20) / 2;
    h_cell_h = (SH - h_grid_y - SH / 6) / 4 - 14;
    for (i = 0; i < NP; i++) {
        int x = UI_PAD + (i % 2) * (h_cell_w + 20), y = h_grid_y + (i / 2) * (h_cell_h + 14);
        int b = best_value(i, -1);
        ui_button(x, y, h_cell_w, h_cell_h, NULL, F_BOLD, UI_NORMAL);
        SetFont(F_SMALL, UI_GREY_DARK);
        DrawTextRect(x + 20, y + 12, h_cell_w - 40, h_cell_h / 4, (char *)puzzles[i].category,
                     ALIGN_LEFT | VALIGN_TOP);
        SetFont(F_BOLD, BLACK);
        DrawTextRect(x + 20, y, h_cell_w - 40, h_cell_h, (char *)puzzles[i].name,
                     ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
        if (b >= 0) snprintf(buf, sizeof buf, "Bestwert %d \xC2\xB7 %s", b, diff_names[S.diff[i]]);
        else snprintf(buf, sizeof buf, "neu");
        SetFont(F_SMALL, UI_GREY_DARK);
        DrawTextRect(x + 20, y + h_cell_h - h_cell_h / 4 - 12, h_cell_w - 40, h_cell_h / 4, buf,
                     ALIGN_LEFT | VALIGN_BOTTOM);
    }
    draw_day_strip(SH - SH / 14 - UI_PAD, SH / 14);
    FullUpdate();
}

static int home_hit(int x, int y)
{
    int i;
    if (ui_inside(x, y, UI_PAD, h_train_y, SW - 2 * UI_PAD, h_train_h)) return 100;
    for (i = 0; i < NP; i++) {
        int bx = UI_PAD + (i % 2) * (h_cell_w + 20), by = h_grid_y + (i / 2) * (h_cell_h + 14);
        if (ui_inside(x, y, bx, by, h_cell_w, h_cell_h)) return i;
    }
    return -1;
}

/* ================================================================== */
/* intro                                                               */
/* ================================================================== */

static int in_diff_y, in_diff_h, in_start_y, in_start_h;

static void show_intro(int p)
{
    char buf[200];
    int i, b, w;
    pz = p;
    diff = S.diff[p];
    screen = SC_INTRO;
    ClearScreen();
    if (in_training) snprintf(buf, sizeof buf, "Tagestraining %d/3", train_step + 1);
    else snprintf(buf, sizeof buf, "%s", puzzles[p].category);
    ui_header(buf, "\xC3\x9C" "bersicht", NULL);

    SetFont(F_BIG, BLACK);
    DrawTextRect(UI_PAD, UI_TB + SH / 20, SW - 2 * UI_PAD, SH / 10, (char *)puzzles[p].name,
                 ALIGN_CENTER | VALIGN_MIDDLE);
    SetFont(F_BOLD, BLACK);
    DrawTextRect(UI_PAD * 3, UI_TB + SH / 20 + SH / 9, SW - 6 * UI_PAD, SH / 4,
                 (char *)puzzles[p].info, ALIGN_CENTER | VALIGN_TOP);

    in_diff_y = SH / 2 + SH / 20;
    in_diff_h = SH / 12;
    w = (SW - 2 * UI_PAD - 40) / 3;
    SetFont(F_TEXT, UI_GREY_DARK);
    DrawTextRect(UI_PAD, in_diff_y - 56, SW - 2 * UI_PAD, 50, (char *)"Schwierigkeit",
                 ALIGN_CENTER | VALIGN_MIDDLE);
    for (i = 0; i < 3; i++)
        ui_button(UI_PAD + i * (w + 20), in_diff_y, w, in_diff_h, diff_names[i], F_BOLD,
                  i == diff ? UI_PRIMARY : UI_NORMAL);
    b = best_value(p, diff);
    if (b >= 0) snprintf(buf, sizeof buf, "Bestwert auf \"%s\": %d", diff_names[diff], b);
    else snprintf(buf, sizeof buf, "Auf \"%s\" noch nicht gespielt", diff_names[diff]);
    SetFont(F_TEXT, BLACK);
    DrawTextRect(UI_PAD, in_diff_y + in_diff_h + 20, SW - 2 * UI_PAD, 60, buf, ALIGN_CENTER | VALIGN_MIDDLE);

    in_start_y = SH - SH / 5;
    in_start_h = SH / 10;
    ui_button(SW / 6, in_start_y, SW * 2 / 3, in_start_h, "Los geht's", F_TITLE, UI_PRIMARY);
    FullUpdate();
}

/* ================================================================== */
/* play: layout helpers                                                */
/* ================================================================== */

static int uses_keypad(void)
{
    switch (pz) {
      case P_MAUER: case P_SYMBOL: case P_FUTOSHIKI: case P_PFAD: case P_ZAEHLEN: return 1;
      case P_GEDAECHTNIS:
        return !gd_showing && (GD.q[item].type == GQ_COUNT_SHAPE || GD.q[item].type == GQ_COUNT_FILL);
    }
    return 0;
}

static void play_layout(void)
{
    CY0 = UI_TB + 16;
    KH = SH * 21 / 100;
    KY = SH - KH - UI_PAD;
    IH = SH / 13;
    IY = KY - IH - 12;
    CH0 = IY - 12 - CY0;
}

static int board_cells(void)
{
    switch (pz) {
      case P_MAUER: return M.rows * (M.rows + 1) / 2;
      case P_FUTOSHIKI: return FU.n * FU.n;
      case P_PFAD: return PF.w * PF.h;
    }
    return 0;
}

static int cell_given(int i)
{
    switch (pz) {
      case P_MAUER: return M.given[i];
      case P_FUTOSHIKI: return FU.given[i] != 0;
      case P_PFAD: return PF.given[i] != 0;
    }
    return 1;
}

static int cell_value(int i)
{
    switch (pz) {
      case P_MAUER: return M.given[i] ? M.val[i] : ug[i];
      case P_FUTOSHIKI: return FU.given[i] ? FU.given[i] : ug[i];
      case P_PFAD: return PF.given[i] ? PF.given[i] : ug[i];
    }
    return 0;
}

static void select_next_empty(void)
{
    int n = board_cells(), k;
    for (k = 1; k <= n; k++) {
        int i = (sel + k + n) % n;
        if (!cell_given(i) && ug[i] == 0) { sel = i; return; }
    }
}

/* ================================================================== */
/* play: drawing per puzzle                                            */
/* ================================================================== */

static void draw_number_cell(int x, int y, int w, int h, int i, ifont *fnt)
{
    char b[8];
    int given = cell_given(i), v = cell_value(i);
    int fill = (i == sel) ? UI_GREY_LIGHT : WHITE;
    FillArea(x, y, w, h, fill);
    ui_thick_rect(x, y, w, h, wrong[i] ? 7 : 3, BLACK);
    if (v) {
        snprintf(b, sizeof b, "%d", v);
        SetFont(fnt, given ? BLACK : UI_GREY_DARK);
        DrawTextRect(x, y, w, h, b, ALIGN_CENTER | VALIGN_MIDDLE);
        if (!given) FillArea(x + w / 2 - w / 6, y + h - h / 6, w / 3, 3, UI_GREY);   /* own entry */
    }
}

static int mauer_geom(int i, int *x, int *y, int *w, int *h)
{
    int r, k, bw = (SW - 2 * UI_PAD) / M.rows, bh = CH0 / M.rows;
    if (bw > SW / 5) bw = SW / 5;
    if (bh > bw * 2 / 3) bh = bw * 2 / 3;
    for (r = 0; r < M.rows; r++)
        for (k = 0; k <= r; k++)
            if (mauer_idx(r, k) == i) {
                *w = bw; *h = bh;
                *x = SW / 2 - (r + 1) * bw / 2 + k * bw;
                *y = CY0 + (CH0 - M.rows * bh) / 2 + r * bh;
                return 1;
            }
    return 0;
}

static void draw_mauer(void)
{
    int i, n = board_cells(), x, y, w, h;
    for (i = 0; i < n; i++) {
        mauer_geom(i, &x, &y, &w, &h);
        draw_number_cell(x, y, w, h, i, w > 160 ? F_BIG : F_TITLE);
    }
}

static void sym_draw_symbol(int s, int cx, int cy, int r)
{
    static const int shp[4] = { UI_SH_CIRCLE, UI_SH_TRIANGLE, UI_SH_SQUARE, UI_SH_STAR };
    static const int fil[4] = { 2, 0, 1, 2 };
    ui_shape(shp[s], fil[s], cx, cy, r);
}

static int sym_tok_width(int t, int r)
{
    if (t < 10) return 2 * r + 24;
    return r + 30;
}

static void sym_draw_eq(const SymEq *e, int cy, int r, int show_result)
{
    int i, w = 0, x;
    char res[16];
    const char *ops[3] = { "+", "\xE2\x88\x92", "\xC3\x97" };
    snprintf(res, sizeof res, "= %d", e->result);
    if (!show_result) strcpy(res, "= ?");
    SetFont(F_BIG, BLACK);
    for (i = 0; i < e->ntok; i++) w += sym_tok_width(e->tok[i], r);
    w += StringWidth(res) + 20;
    x = SW / 2 - w / 2;
    for (i = 0; i < e->ntok; i++) {
        int t = e->tok[i], tw = sym_tok_width(t, r);
        if (t < 10) sym_draw_symbol(t, x + tw / 2, cy, r);
        else DrawTextRect(x, cy - r - 10, tw, 2 * r + 20, (char *)ops[t - 10], ALIGN_CENTER | VALIGN_MIDDLE);
        x += tw;
    }
    DrawTextRect(x + 20, cy - r - 10, StringWidth(res) + 10, 2 * r + 20, res, ALIGN_LEFT | VALIGN_MIDDLE);
}

static void draw_symbol(void)
{
    int i, lines = SY.neq + 1, lh = CH0 / (lines + 1), r = lh / 3;
    if (r > 46) r = 46;
    for (i = 0; i < SY.neq; i++) sym_draw_eq(&SY.eq[i], CY0 + lh / 2 + i * lh, r, 1);
    FillArea(UI_PAD * 2, CY0 + SY.neq * lh + lh / 8, SW - 4 * UI_PAD, 3, UI_GREY);
    sym_draw_eq(&SY.question, CY0 + lh / 2 + SY.neq * lh + lh / 3, r, 0);
}

static void chevron(int cx, int cy, int s, int dir, int w)
{
    /* dir: 0 points left, 1 right, 2 up, 3 down (the tip points to the smaller value) */
    int dx[4] = { -1, 1, 0, 0 }, dy[4] = { 0, 0, -1, 1 };
    int tx = cx + dx[dir] * s / 2, ty = cy + dy[dir] * s / 2;
    int bx = cx - dx[dir] * s / 2, by = cy - dy[dir] * s / 2;
    int px = dy[dir] ? s / 2 : 0, py = dx[dir] ? s / 2 : 0;
    ui_thick_line(bx - px, by - py, tx, ty, w, BLACK);
    ui_thick_line(bx + px, by + py, tx, ty, w, BLACK);
}

static void fu_geom(int *cs, int *g, int *x0, int *y0)
{
    int n = FU.n, avail = (SW - 2 * UI_PAD) < CH0 ? (SW - 2 * UI_PAD) : CH0;
    *cs = (int)(avail / (n + (n - 1) * 0.5));
    *g = *cs / 2;
    *x0 = SW / 2 - (n * *cs + (n - 1) * *g) / 2;
    *y0 = CY0 + (CH0 - (n * *cs + (n - 1) * *g)) / 2;
}

static void draw_futoshiki(void)
{
    int n = FU.n, cs, g, x0, y0, r, c;
    fu_geom(&cs, &g, &x0, &y0);
    for (r = 0; r < n; r++)
        for (c = 0; c < n; c++) {
            int i = r * n + c, x = x0 + c * (cs + g), y = y0 + r * (cs + g);
            draw_number_cell(x, y, cs, cs, i, cs > 130 ? F_BIG : F_TITLE);
            if (c < n - 1 && FU.h[i])
                chevron(x + cs + g / 2, y + cs / 2, g / 2, FU.h[i] == '<' ? 0 : 1, 6);
            if (r < n - 1 && FU.v[i])
                chevron(x + cs / 2, y + cs + g / 2, g / 2, FU.v[i] == '<' ? 2 : 3, 6);
        }
}

static void pf_geom(int *cs, int *x0, int *y0)
{
    int a = (SW - 2 * UI_PAD) / PF.w, b = CH0 / PF.h;
    *cs = a < b ? a : b;
    *x0 = SW / 2 - PF.w * *cs / 2;
    *y0 = CY0 + (CH0 - PF.h * *cs) / 2;
}

static void draw_pfad(void)
{
    int cs, x0, y0, i, N = PF.w * PF.h;
    pf_geom(&cs, &x0, &y0);
    for (i = 0; i < N; i++)
        draw_number_cell(x0 + (i % PF.w) * cs, y0 + (i / PF.w) * cs, cs, cs, i, cs > 150 ? F_BIG : F_TITLE);
    /* link marks between consecutive numbers that touch */
    for (i = 0; i < N; i++) {
        int v = cell_value(i), d;
        if (!v) continue;
        for (d = 0; d < 2; d++) {
            int j = d == 0 ? i + 1 : i + PF.w;
            if ((d == 0 && i % PF.w == PF.w - 1) || j >= N) continue;
            if (cell_value(j) && abs(cell_value(j) - v) == 1) {
                int cx = x0 + (i % PF.w) * cs + cs / 2, cy = y0 + (i / PF.w) * cs + cs / 2;
                if (d == 0) FillArea(cx + cs / 2 - cs / 8, cy - 5, cs / 4, 10, BLACK);
                else FillArea(cx - 5, cy + cs / 2 - cs / 8, 10, cs / 4, BLACK);
            }
        }
    }
}

static void draw_gear(int cx, int cy, int r, int fill)
{
    int teeth = r / 9 < 8 ? 8 : r / 9, n = teeth * 4, i;
    int *xs = malloc(sizeof(int) * n), *ys = malloc(sizeof(int) * n);
    int ro = r + r / 7 + 4, ri = r - r / 9;
    for (i = 0; i < n; i++) {
        double a = (i / 4 + ((i % 4) == 0 ? 0.0 : (i % 4) == 1 ? 0.15 : (i % 4) == 2 ? 0.5 : 0.65)) * 2 * M_PI / teeth;
        int rr = ((i % 4) == 1 || (i % 4) == 2) ? ro : ri;
        xs[i] = cx + (int)floor(cos(a) * rr + 0.5);
        ys[i] = cy + (int)floor(sin(a) * rr + 0.5);
    }
    ui_fill_poly(xs, ys, n, BLACK);
    ui_fill_circle(cx, cy, ri - 6, fill);
    ui_ring(cx, cy, r / 4, 5, BLACK);
    free(xs); free(ys);
}

static void curved_arrow(int cx, int cy, int r, int cw, int w)
{
    int k, steps = 24;
    double a0 = -M_PI * 0.75, span = M_PI * 1.4, px = 0, py = 0;
    for (k = 0; k <= steps; k++) {
        double a = cw ? a0 + span * k / steps : a0 + span - span * k / steps;
        double x = cx + cos(a) * r, y = cy + sin(a) * r;
        if (k > 0) ui_thick_line(px, py, x, y, w, BLACK);
        px = x; py = y;
    }
    {
        double a = cw ? a0 + span : a0, t = cw ? 1 : -1;
        double tx = -sin(a) * t, ty = cos(a) * t;          /* tangent */
        double nx = cos(a), ny = sin(a);
        int xs[3], ys[3], s = w * 3;
        xs[0] = (int)(px + tx * s); ys[0] = (int)(py + ty * s);
        xs[1] = (int)(px + nx * s * 0.8); ys[1] = (int)(py + ny * s * 0.8);
        xs[2] = (int)(px - nx * s * 0.8); ys[2] = (int)(py - ny * s * 0.8);
        ui_fill_poly(xs, ys, 3, BLACK);
    }
}

static double zr_scale(int *ox, int *oy)
{
    double s = (double)(SW - 2 * UI_PAD) / 1000.0, s2 = (double)CH0 / 800.0;
    if (s2 < s) s = s2;
    *ox = SW / 2 - (int)(500 * s);
    *oy = CY0 + (CH0 - (int)(800 * s)) / 2;
    return s;
}

static void draw_zahnrad(void)
{
    int ox, oy, i;
    double s = zr_scale(&ox, &oy);
    for (i = 0; i < ZR.n; i++) {
        int cx = ox + (int)(ZR.x[i] * s), cy = oy + (int)(ZR.y[i] * s), r = (int)(ZR.r[i] * s);
        int special = (i == ZR.start || i == ZR.target);
        draw_gear(cx, cy, r, special ? WHITE : UI_GREY_LIGHT);
        if (i == ZR.start) curved_arrow(cx, cy, r * 6 / 10, ZR.start_cw, 7);
        if (i == ZR.target) {
            SetFont(F_BIG, BLACK);
            DrawTextRect(cx - r, cy - r, 2 * r, 2 * r, (char *)"?", ALIGN_CENTER | VALIGN_MIDDLE);
        }
    }
}

static void draw_figure_in_box(const Figure *f, int x, int y, int b)
{
    static const int pos1[1][2] = { { 50, 50 } };
    static const int pos2[2][2] = { { 30, 50 }, { 70, 50 } };
    static const int pos3[3][2] = { { 50, 30 }, { 30, 68 }, { 70, 68 } };
    static const int pos4[4][2] = { { 32, 32 }, { 68, 32 }, { 32, 68 }, { 68, 68 } };
    const int (*pos)[2] = f->count == 1 ? pos1 : f->count == 2 ? pos2 : f->count == 3 ? pos3 : pos4;
    int r = f->count == 1 ? b * 28 / 100 : f->count == 2 ? b * 17 / 100 : b * 14 / 100, i;
    for (i = 0; i < f->count; i++)
        ui_shape(f->shape, f->fill, x + pos[i][0] * b / 100, y + pos[i][1] * b / 100, r);
    {
        double a = -M_PI / 2 + f->mark * M_PI / 4;
        ui_fill_circle(x + b / 2 + (int)(cos(a) * b * 0.43), y + b / 2 + (int)(sin(a) * b * 0.43), b / 16 + 2, BLACK);
    }
}

static int fg_box, fg_gap, fg_choice_y, fg_choice_box;

static void draw_figuren(void)
{
    int i, x0;
    fg_gap = 14;
    fg_box = (SW - 2 * UI_PAD - 4 * fg_gap) / 5;
    x0 = UI_PAD;
    for (i = 0; i < 5; i++) {
        int x = x0 + i * (fg_box + fg_gap), y = CY0 + 20;
        ui_round_rect(x, y, fg_box, fg_box, 12, 3, BLACK, i == 4 ? UI_GREY_LIGHT : WHITE);
        if (i < 4) draw_figure_in_box(&FG.seq[i], x, y, fg_box);
        else {
            SetFont(F_BIG, BLACK);
            DrawTextRect(x, y, fg_box, fg_box, (char *)"?", ALIGN_CENTER | VALIGN_MIDDLE);
        }
    }
    SetFont(F_BOLD, BLACK);
    DrawTextRect(UI_PAD, CY0 + fg_box + 40, SW - 2 * UI_PAD, 70,
                 (char *)"Welche Figur geh\xC3\xB6rt an die Stelle des Fragezeichens?", ALIGN_CENTER | VALIGN_MIDDLE);
    fg_choice_box = (SW - 2 * UI_PAD - 3 * 24) / 4;
    fg_choice_y = KY + KH - fg_choice_box;
    for (i = 0; i < 4; i++) {
        int x = UI_PAD + i * (fg_choice_box + 24);
        ui_round_rect(x, fg_choice_y, fg_choice_box, fg_choice_box, 14, 4, BLACK, WHITE);
        draw_figure_in_box(&FG.choice[i], x, fg_choice_y, fg_choice_box);
    }
}

static void draw_zaehlen(void)
{
    int side = (SW - 4 * UI_PAD) < CH0 ? (SW - 4 * UI_PAD) : CH0 - 20;
    int x0 = SW / 2 - side / 2, y0 = CY0 + (CH0 - side) / 2, t = 5;
    if (ZC.kind == Z_SQUARES) {
        int m = ZC.m, u = side / m, r, c;
        x0 = SW / 2 - m * u / 2;
        for (r = 0; r <= m; r++)
            for (c = 0; c < m; c++)
                if (ZC.hseg[r][c]) FillArea(x0 + c * u - t / 2, y0 + r * u - t / 2, u + t, t, BLACK);
        for (r = 0; r < m; r++)
            for (c = 0; c <= m; c++)
                if (ZC.vseg[r][c]) FillArea(x0 + c * u - t / 2, y0 + r * u - t / 2, t, u + t, BLACK);
    } else {
        double ax = SW / 2.0, ay = y0, bl = x0, br = x0 + side, by = y0 + side * 0.87;
        int i;
        ui_thick_line(ax, ay, bl, by, t, BLACK);
        ui_thick_line(ax, ay, br, by, t, BLACK);
        ui_thick_line(bl, by, br, by, t, BLACK);
        for (i = 1; i <= ZC.cevians; i++) {
            double bx = bl + (br - bl) * i / (ZC.cevians + 1);
            ui_thick_line(ax, ay, bx, by, t, BLACK);
        }
        for (i = 1; i <= ZC.levels; i++) {
            double f = (double)i / (ZC.levels + 1), y = ay + (by - ay) * f;
            ui_thick_line(ax + (bl - ax) * f, y, ax + (br - ax) * f, y, t, BLACK);
        }
    }
}

/* Bildgedächtnis */
static int gd_cell, gd_x0, gd_y0;

static void gd_geom(void)
{
    int a = (SW - 2 * UI_PAD) / GD.cols, b = (CH0 - 90) / GD.rows;
    gd_cell = a < b ? a : b;
    gd_x0 = SW / 2 - GD.cols * gd_cell / 2;
    gd_y0 = CY0 + 90 + (CH0 - 90 - GD.rows * gd_cell) / 2;
}

static void draw_gedaechtnis(void)
{
    int i, n = GD.cols * GD.rows, t = GD.q[item].type;
    char buf[120];
    gd_geom();
    SetFont(F_BOLD, BLACK);
    if (gd_showing) {
        snprintf(buf, sizeof buf, "Pr\xC3\xA4ge dir das Bild ein (%d Sekunden)", GD.show_secs);
        DrawTextRect(UI_PAD, CY0, SW - 2 * UI_PAD, 80, buf, ALIGN_CENTER | VALIGN_MIDDLE);
    } else if (t == GQ_WHERE) {
        DrawTextRect(UI_PAD, CY0, SW - 2 * UI_PAD, 80, (char *)"Wo war diese Form? Tippe auf das Feld.",
                     ALIGN_CENTER | VALIGN_MIDDLE);
    } else if (t == GQ_WHAT) {
        DrawTextRect(UI_PAD, CY0, SW - 2 * UI_PAD, 80, (char *)"Was war auf dem Feld mit dem Fragezeichen?",
                     ALIGN_CENTER | VALIGN_MIDDLE);
    } else if (t == GQ_COUNT_SHAPE) {
        DrawTextRect(UI_PAD, CY0, SW - 2 * UI_PAD, 80, (char *)"Wie viele Formen dieser Art waren es (egal welche Farbe)?",
                     ALIGN_CENTER | VALIGN_MIDDLE);
    } else {
        DrawTextRect(UI_PAD, CY0, SW - 2 * UI_PAD, 80, (char *)"Wie viele Formen hatten diese Farbe?",
                     ALIGN_CENTER | VALIGN_MIDDLE);
    }
    for (i = 0; i < n; i++) {
        int x = gd_x0 + (i % GD.cols) * gd_cell, y = gd_y0 + (i / GD.cols) * gd_cell;
        ui_round_rect(x + 6, y + 6, gd_cell - 12, gd_cell - 12, 14, 3, BLACK, WHITE);
        if (gd_showing && GD.has[i])
            ui_shape(GD.obj[i].shape, GD.obj[i].fill, x + gd_cell / 2, y + gd_cell / 2, gd_cell * 3 / 10);
        if (!gd_showing && t == GQ_WHAT && i == GD.q[item].cell) {
            SetFont(F_BIG, BLACK);
            DrawTextRect(x, y, gd_cell, gd_cell, (char *)"?", ALIGN_CENTER | VALIGN_MIDDLE);
        }
    }
}

static int gd_icon_x(void) { return SW / 2; }

static void draw_gd_bottom(void)
{
    int t = GD.q[item].type, i;
    if (gd_showing) {
        ui_button(SW / 4, KY + KH / 4, SW / 2, KH / 2, "Fertig gemerkt", F_TITLE, UI_PRIMARY);
        return;
    }
    if (t == GQ_WHERE || t == GQ_COUNT_SHAPE || t == GQ_COUNT_FILL) {
        /* the asked thing, shown above the keypad / at the bottom */
        int cy = (t == GQ_WHERE) ? KY + KH / 2 : IY + IH / 2, r = IH * 4 / 10;
        int cx = (t == GQ_WHERE) ? gd_icon_x() : UI_PAD + r + 20;
        if (t == GQ_WHERE) r = KH / 3;
        if (t == GQ_COUNT_FILL) {
            int col = GD.q[item].fill == 2 ? BLACK : GD.q[item].fill == 1 ? UI_GREY : WHITE;
            ui_round_rect(cx - r, cy - r, 2 * r, 2 * r, 10, 4, BLACK, col);
        } else {
            ui_shape(GD.q[item].shape, t == GQ_WHERE ? GD.q[item].fill : 0, cx, cy, r);
        }
    } else if (t == GQ_WHAT) {
        int b = (SW - 2 * UI_PAD - 3 * 24) / 4;
        for (i = 0; i < 4; i++) {
            int x = UI_PAD + i * (b + 24), y = KY + KH - b;
            ui_round_rect(x, y, b, b, 14, 4, BLACK, WHITE);
            ui_shape(GD.q[item].choice[i].shape, GD.q[item].choice[i].fill, x + b / 2, y + b / 2, b * 3 / 10);
        }
    }
}

/* ================================================================== */
/* play: frame                                                         */
/* ================================================================== */

static void draw_input_line(const char *msg)
{
    char buf[96];
    FillArea(0, IY, SW, IH, WHITE);
    if (msg) {
        SetFont(F_BOLD, BLACK);
        DrawTextRect(UI_PAD, IY, SW - 2 * UI_PAD, IH, (char *)msg, ALIGN_CENTER | VALIGN_MIDDLE);
        return;
    }
    switch (pz) {
      case P_SYMBOL: case P_ZAEHLEN: case P_GEDAECHTNIS: {
        int w = SW / 3, x = SW - UI_PAD - w;
        if (pz == P_GEDAECHTNIS && !uses_keypad()) return;
        SetFont(F_BOLD, BLACK);
        if (pz == P_ZAEHLEN)
            DrawTextRect(UI_PAD, IY, x - UI_PAD - 20, IH,
                         ZC.kind == Z_SQUARES ? (char *)"Wie viele Quadrate?" : (char *)"Wie viele Dreiecke?",
                         ALIGN_LEFT | VALIGN_MIDDLE);
        else if (pz == P_SYMBOL)
            DrawTextRect(UI_PAD, IY, x - UI_PAD - 20, IH, (char *)"Deine Antwort:", ALIGN_LEFT | VALIGN_MIDDLE);
        ui_round_rect(x, IY, w, IH, 12, 4, BLACK, WHITE);
        SetFont(F_BIG, BLACK);
        DrawTextRect(x, IY, w, IH, typed, ALIGN_CENTER | VALIGN_MIDDLE);
        break;
      }
      case P_MAUER: case P_FUTOSHIKI: case P_PFAD:
        SetFont(F_TEXT, UI_GREY_DARK);
        snprintf(buf, sizeof buf, "Feld antippen, Zahl eingeben. OK springt zum n\xC3\xA4" "chsten leeren Feld.");
        DrawTextRect(UI_PAD, IY, SW - 2 * UI_PAD, IH, buf, ALIGN_CENTER | VALIGN_MIDDLE);
        break;
    }
}

static void draw_play(int full)
{
    char title[96];
    int maxd = 9;
    play_layout();
    ClearScreen();
    if (puzzles[pz].items > 1)
        snprintf(title, sizeof title, "%s %d/%d", puzzles[pz].name, item + 1, puzzles[pz].items);
    else
        snprintf(title, sizeof title, "%s", puzzles[pz].name);
    ui_header(title, "\xC3\x9C" "bersicht", NULL);
    switch (pz) {
      case P_MAUER: draw_mauer(); break;
      case P_SYMBOL: draw_symbol(); break;
      case P_FUTOSHIKI: draw_futoshiki(); maxd = FU.n; break;
      case P_PFAD: draw_pfad(); break;
      case P_ZAHNRAD: draw_zahnrad(); break;
      case P_FIGUREN: draw_figuren(); break;
      case P_ZAEHLEN: draw_zaehlen(); break;
      case P_GEDAECHTNIS: draw_gedaechtnis(); break;
    }
    draw_input_line(NULL);
    if (uses_keypad()) ui_keypad(UI_PAD, KY, SW - 2 * UI_PAD, KH, maxd);
    else if (pz == P_ZAHNRAD) {
        int w = (SW - 2 * UI_PAD - 24) / 2;
        ui_button(UI_PAD, KY + KH / 5, w, KH * 3 / 5, NULL, F_BOLD, UI_NORMAL);
        ui_button(UI_PAD + w + 24, KY + KH / 5, w, KH * 3 / 5, NULL, F_BOLD, UI_NORMAL);
        curved_arrow(UI_PAD + KH / 3, KY + KH / 2, KH / 6, 1, 5);
        curved_arrow(UI_PAD + w + 24 + KH / 3, KY + KH / 2, KH / 6, 0, 5);
        SetFont(F_BOLD, BLACK);
        DrawTextRect(UI_PAD + KH * 2 / 3, KY + KH / 5, w - KH * 2 / 3 - 10, KH * 3 / 5,
                     (char *)"im Uhrzeigersinn", ALIGN_CENTER | VALIGN_MIDDLE);
        DrawTextRect(UI_PAD + w + 24 + KH * 2 / 3, KY + KH / 5, w - KH * 2 / 3 - 10, KH * 3 / 5,
                     (char *)"gegen den Uhrzeigersinn", ALIGN_CENTER | VALIGN_MIDDLE);
    } else if (pz == P_GEDAECHTNIS) draw_gd_bottom();
    if (full) FullUpdate();
    else PartialUpdate(0, 0, SW, SH);
}

/* ================================================================== */
/* play: flow                                                          */
/* ================================================================== */

static void finish_round(void);

static void gd_hide(void)
{
    struct timeval now;
    if (screen != SC_PLAY || !gd_showing) return;
    gettimeofday(&now, NULL);
    paused_ms += (now.tv_sec - gd_show_start.tv_sec) * 1000L + (now.tv_usec - gd_show_start.tv_usec) / 1000;
    gd_showing = 0;
    draw_play(1);
}

static void next_item(void)
{
    if (item >= puzzles[pz].items) { finish_round(); return; }
    memset(ug, 0, sizeof ug);
    memset(wrong, 0, sizeof wrong);
    typed[0] = 0;
    sel = -1;
    switch (pz) {
      case P_MAUER: gen_mauer(&M, diff); break;
      case P_SYMBOL: gen_symbol(&SY, diff); break;
      case P_FUTOSHIKI: ShowHourglass(); gen_futoshiki(&FU, diff); HideHourglass(); break;
      case P_PFAD: ShowHourglass(); gen_pfad(&PF, diff); HideHourglass(); break;
      case P_ZAHNRAD: gen_zahnrad(&ZR, diff); break;
      case P_FIGUREN: gen_figuren(&FG, diff); break;
      case P_ZAEHLEN: gen_zaehlen(&ZC, diff, item); break;
      case P_GEDAECHTNIS:
        if (item == 0) {
            gen_gedaechtnis(&GD, diff);
            gd_showing = 1;
            gettimeofday(&gd_show_start, NULL);
            SetHardTimer("ds_gd", gd_hide, GD.show_secs * 1000);
        }
        break;
    }
    if (pz == P_MAUER || pz == P_FUTOSHIKI || pz == P_PFAD) { sel = -1; select_next_empty(); }
    draw_play(item == 0 || pz == P_ZAHNRAD || pz == P_FIGUREN);
}

static void start_round(void)
{
    screen = SC_PLAY;
    item = 0;
    errors = 0;
    paused_ms = 0;
    g_seed(seed_now());
    gettimeofday(&t_start, NULL);
    next_item();
}

static void feedback_wrong(const char *right)
{
    char buf[96];
    snprintf(buf, sizeof buf, "Leider falsch \xE2\x80\x93 richtig ist: %s", right);
    draw_input_line(buf);
    PartialUpdate(0, IY, SW, IH);
    usleep(1500 * 1000);
}

static void item_answered(int right, const char *right_text)
{
    if (!right) { errors++; feedback_wrong(right_text); }
    item++;
    next_item();
}

/* board puzzles: check when everything is filled */
static void board_check(void)
{
    int n = board_cells(), i, ok;
    for (i = 0; i < n; i++) if (!cell_given(i) && ug[i] == 0) return;
    if (pz == P_MAUER) {
        ok = 1;
        for (i = 0; i < n; i++) { wrong[i] = !M.given[i] && ug[i] != M.val[i]; if (wrong[i]) ok = 0; }
    } else if (pz == P_FUTOSHIKI) {
        int g[64];
        for (i = 0; i < n; i++) g[i] = cell_value(i);
        ok = futoshiki_check(&FU, g);
        for (i = 0; i < n; i++) wrong[i] = !ok && !FU.given[i] && ug[i] != FU.sol[i];
    } else {
        int g[64];
        for (i = 0; i < n; i++) g[i] = cell_value(i);
        ok = pfad_check(&PF, g);
        for (i = 0; i < n; i++) wrong[i] = !ok && !PF.given[i] && ug[i] != PF.sol[i];
    }
    if (ok) {
        draw_input_line("Richtig gel\xC3\xB6st!");
        PartialUpdate(0, IY, SW, IH);
        usleep(900 * 1000);
        item++;
        next_item();
    } else {
        errors++;
        draw_play(0);
        draw_input_line("Noch nicht richtig \xE2\x80\x93 die dick umrandeten Felder stimmen nicht.");
        PartialUpdate(0, 0, SW, SH);
    }
}

static int board_hit(int x, int y)
{
    int n = board_cells(), i;
    if (pz == P_MAUER) {
        for (i = 0; i < n; i++) {
            int bx, by, bw, bh;
            mauer_geom(i, &bx, &by, &bw, &bh);
            if (ui_inside(x, y, bx, by, bw, bh)) return i;
        }
    } else if (pz == P_FUTOSHIKI) {
        int cs, g, x0, y0, c, r;
        fu_geom(&cs, &g, &x0, &y0);
        c = (x - x0) / (cs + g); r = (y - y0) / (cs + g);
        if (x >= x0 && y >= y0 && c < FU.n && r < FU.n) return r * FU.n + c;
    } else if (pz == P_PFAD) {
        int cs, x0, y0, c, r;
        pf_geom(&cs, &x0, &y0);
        c = (x - x0) / cs; r = (y - y0) / cs;
        if (x >= x0 && y >= y0 && c < PF.w && r < PF.h) return r * PF.w + c;
    }
    return -1;
}

static void redraw_board_area(void)
{
    FillArea(0, CY0, SW, CH0, WHITE);
    switch (pz) {
      case P_MAUER: draw_mauer(); break;
      case P_FUTOSHIKI: draw_futoshiki(); break;
      case P_PFAD: draw_pfad(); break;
    }
    draw_input_line(NULL);
    PartialUpdate(0, CY0, SW, IY + IH - CY0);
}

static void board_key(int k)
{
    int maxv = pz == P_FUTOSHIKI ? FU.n : pz == P_PFAD ? PF.w * PF.h : 999;
    if (sel < 0) return;
    if (k == 'K') { select_next_empty(); redraw_board_area(); return; }
    if (cell_given(sel)) return;
    wrong[sel] = 0;
    if (k == 'B') ug[sel] /= 10;
    else if (pz == P_FUTOSHIKI) ug[sel] = k - '0';
    else {
        int v = ug[sel] * 10 + (k - '0');
        if (v > maxv) v = k - '0';
        ug[sel] = v;
    }
    redraw_board_area();
    board_check();
}

static void answer_key(int k, int answer)
{
    size_t n = strlen(typed);
    if (k == 'B') { if (n) typed[n - 1] = 0; }
    else if (k == 'K') {
        char r[16];
        if (!n) return;
        snprintf(r, sizeof r, "%d", answer);
        item_answered(atoi(typed) == answer, r);
        return;
    } else if (n < 4) { typed[n] = (char)k; typed[n + 1] = 0; }
    draw_input_line(NULL);
    PartialUpdate(0, IY, SW, IH);
}

static void play_tap(int x, int y)
{
    int k;
    if (pz == P_GEDAECHTNIS && gd_showing) {
        if (ui_inside(x, y, SW / 4, KY + KH / 4, SW / 2, KH / 2)) { ClearTimer(gd_hide); gd_hide(); }
        return;
    }
    if (uses_keypad()) {
        k = ui_keypad_hit(x, y, UI_PAD, KY, SW - 2 * UI_PAD, KH, pz == P_FUTOSHIKI ? FU.n : 9);
        if (k) {
            if (pz == P_MAUER || pz == P_FUTOSHIKI || pz == P_PFAD) board_key(k);
            else if (pz == P_SYMBOL) answer_key(k, SY.question.result);
            else if (pz == P_ZAEHLEN) answer_key(k, ZC.answer);
            else answer_key(k, GD.q[item].answer);
            return;
        }
    }
    switch (pz) {
      case P_MAUER: case P_FUTOSHIKI: case P_PFAD: {
        int c = board_hit(x, y);
        if (c >= 0 && !cell_given(c)) { sel = c; redraw_board_area(); }
        break;
      }
      case P_ZAHNRAD:
        if (y >= KY && y < KY + KH) {
            int cw = x < SW / 2;
            item_answered(cw == ZR.target_cw, ZR.target_cw ? "im Uhrzeigersinn" : "gegen den Uhrzeigersinn");
        }
        break;
      case P_FIGUREN:
        if (y >= fg_choice_y && y < fg_choice_y + fg_choice_box) {
            int i = (x - UI_PAD) / (fg_choice_box + 24);
            if (i >= 0 && i < 4) {
                char r[32];
                snprintf(r, sizeof r, "Figur %d", FG.correct + 1);
                item_answered(i == FG.correct, r);
            }
        }
        break;
      case P_GEDAECHTNIS: {
        int t = GD.q[item].type;
        if (t == GQ_WHERE) {
            int c = (x - gd_x0) / gd_cell, r = (y - gd_y0) / gd_cell;
            if (x >= gd_x0 && y >= gd_y0 && c < GD.cols && r < GD.rows) {
                char rt[48];
                snprintf(rt, sizeof rt, "Zeile %d, Spalte %d", GD.q[item].cell / GD.cols + 1,
                         GD.q[item].cell % GD.cols + 1);
                item_answered(r * GD.cols + c == GD.q[item].cell, rt);
            }
        } else if (t == GQ_WHAT) {
            int b = (SW - 2 * UI_PAD - 3 * 24) / 4, i = (x - UI_PAD) / (b + 24);
            if (y >= KY + KH - b && i >= 0 && i < 4) {
                char rt[32];
                snprintf(rt, sizeof rt, "Antwort %d", GD.q[item].correct + 1);
                item_answered(i == GD.q[item].correct, rt);
            }
        }
        break;
      }
    }
}

/* ================================================================== */
/* result + statistics                                                 */
/* ================================================================== */

static int r_btn_y, r_btn_h;

static void finish_round(void)
{
    struct timeval now;
    long ms;
    char buf[200], t[16];
    int y;
    gettimeofday(&now, NULL);
    ms = (now.tv_sec - t_start.tv_sec) * 1000L + (now.tv_usec - t_start.tv_usec) / 1000 - paused_ms;
    last_secs = (int)((ms + 500) / 1000);
    last_value = g_value(pz, diff, last_secs, errors);
    last_best = best_value(pz, diff);
    add_hist(pz, diff, last_secs, errors, last_value);
    if (in_training) {
        DayRec *r = day_rec(ui_today(), 1);
        r->vals[train_step] = last_value;
        r->pz[train_step] = pz;
        r->done |= 1 << train_step;
        if (r->done == 7) r->value = (r->vals[0] + r->vals[1] + r->vals[2] + 1) / 3;
    }
    save_all();

    screen = SC_RESULT;
    ClearScreen();
    ui_header(in_training ? "Tagestraining" : puzzles[pz].name, "\xC3\x9C" "bersicht", NULL);
    y = UI_TB + SH / 16;
    snprintf(buf, sizeof buf, "%s \xC2\xB7 %s", puzzles[pz].name, diff_names[diff]);
    SetFont(F_BOLD, BLACK);
    DrawTextRect(0, y, SW, 60, buf, ALIGN_CENTER | VALIGN_MIDDLE);
    snprintf(buf, sizeof buf, "%d", last_value);
    SetFont(F_HUGE, BLACK);
    DrawTextRect(0, y + 70, SW, SH / 6, buf, ALIGN_CENTER | VALIGN_MIDDLE);
    SetFont(F_TEXT, UI_GREY_DARK);
    DrawTextRect(0, y + 70 + SH / 6, SW, 50, (char *)"Punkte von 100", ALIGN_CENTER | VALIGN_MIDDLE);
    ui_fmt_time(t, sizeof t, last_secs);
    snprintf(buf, sizeof buf, "Zeit %s  \xC2\xB7  Fehler %d", t, errors);
    SetFont(F_BOLD, BLACK);
    DrawTextRect(0, y + 140 + SH / 6, SW, 60, buf, ALIGN_CENTER | VALIGN_MIDDLE);
    if (last_best >= 0 && last_value > last_best) snprintf(buf, sizeof buf, "Neuer Bestwert! (vorher %d)", last_best);
    else if (last_best >= 0) snprintf(buf, sizeof buf, "Bestwert: %d", last_best);
    else snprintf(buf, sizeof buf, "Erster Durchgang auf dieser Stufe");
    DrawTextRect(0, y + 210 + SH / 6, SW, 60, buf, ALIGN_CENTER | VALIGN_MIDDLE);
    if (in_training && train_step == 2) {
        DayRec *r = day_rec(ui_today(), 0);
        snprintf(buf, sizeof buf, "Tagestraining geschafft!\nTageswert: %d", r ? r->value : 0);
        SetFont(F_TITLE, BLACK);
        DrawTextRect(0, y + 300 + SH / 6, SW, SH / 8, buf, ALIGN_CENTER | VALIGN_MIDDLE);
    }
    r_btn_y = SH - SH / 6;
    r_btn_h = SH / 11;
    if (in_training && train_step < 2) {
        ui_button(SW / 6, r_btn_y, SW * 2 / 3, r_btn_h, "N\xC3\xA4" "chstes R\xC3\xA4tsel", F_TITLE, UI_PRIMARY);
    } else {
        int w = (SW - 2 * UI_PAD - 24) / 2;
        ui_button(UI_PAD, r_btn_y, w, r_btn_h, in_training ? "Statistik" : "Nochmal", F_BOLD, UI_NORMAL);
        ui_button(UI_PAD + w + 24, r_btn_y, w, r_btn_h, "Zur \xC3\x9C" "bersicht", F_BOLD, UI_PRIMARY);
    }
    FullUpdate();
}

static void show_stats(void)
{
    int i, j, rowh, y;
    screen = SC_STATS;
    ClearScreen();
    ui_header("Statistik", "\xC3\x9C" "bersicht", NULL);
    y = UI_TB + 16;
    rowh = (SH - UI_TB - SH / 6 - 30) / NP;
    for (i = 0; i < NP; i++, y += rowh) {
        char buf[128];
        int n = S.nhist[i], bars = 10, bw, bx = SW / 2, bmax = rowh - 24;
        SetFont(F_BOLD, BLACK);
        DrawTextRect(UI_PAD, y, SW / 2 - UI_PAD - 20, rowh / 2, (char *)puzzles[i].name, ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
        if (n > 0) {
            int sum = 0, k = n < 5 ? n : 5;
            for (j = n - k; j < n; j++) sum += S.hist[i][j].value;
            snprintf(buf, sizeof buf, "Bestwert %d \xC2\xB7 Schnitt %d \xC2\xB7 %d\xC3\x97", best_value(i, -1), sum / k, n);
        } else snprintf(buf, sizeof buf, "noch nicht gespielt");
        SetFont(F_SMALL, UI_GREY_DARK);
        DrawTextRect(UI_PAD, y + rowh / 2, SW / 2 - UI_PAD - 20, rowh / 2 - 8, buf, ALIGN_LEFT | VALIGN_TOP);
        bw = (SW / 2 - UI_PAD) / bars;
        FillArea(bx, y + rowh - 10, SW / 2 - UI_PAD, 2, BLACK);
        for (j = 0; j < bars; j++) {
            int idx = n - bars + j, h;
            if (idx < 0) continue;
            h = S.hist[i][idx].value * bmax / 100;
            if (h < 3) h = 3;
            FillArea(bx + j * bw + 4, y + rowh - 10 - h, bw - 8, h, idx == n - 1 ? BLACK : UI_GREY);
        }
    }
    draw_day_strip(SH - SH / 14 - UI_PAD, SH / 14);
    FullUpdate();
}

/* ================================================================== */
/* menu + events                                                       */
/* ================================================================== */

static const char general_rules[] =
    "Denksport hat acht R\xC3\xA4tselarten in vier Bereichen: Mathe, Logik, Visuell sowie "
    "Wahrnehmung und Ged\xC3\xA4" "chtnis. Jedes R\xC3\xA4tsel wird neu erzeugt und hat genau eine L\xC3\xB6sung.\n\n"
    "F\xC3\xBC" "r jede Runde gibt es 0 bis 100 Punkte, je nach Tempo und Fehlern.\n\n"
    "Das Tagestraining stellt jeden Tag drei R\xC3\xA4tsel aus verschiedenen Bereichen zusammen.";

enum { M_HOME = 1, M_TRAIN, M_RESTART };

static void start_training(void)
{
    DayRec *r = day_rec(ui_today(), 0);
    in_training = 1;
    plan_training();
    train_step = 0;
    while (r && train_step < 2 && (r->done & (1 << train_step))) train_step++;
    show_intro(train_pz[train_step]);
}

static void menu_cb(int id)
{
    switch (id) {
      case M_HOME: ClearTimer(gd_hide); show_home(); break;
      case M_TRAIN: start_training(); break;
      case M_RESTART: ClearTimer(gd_hide); start_round(); break;
      case UI_M_RULES:
        if (screen == SC_HOME || screen == SC_STATS) ui_info("Denksport", general_rules);
        else ui_info(puzzles[pz].name, puzzles[pz].info);
        break;
      case UI_M_STATS: ClearTimer(gd_hide); show_stats(); break;
      case UI_M_QUIT: save_all(); CloseApp(); break;
    }
}

static void open_menu(void)
{
    UiMenuItem items[3];
    int n = 0;
    if (screen != SC_HOME) { items[n].id = M_HOME; items[n].label = "Zur \xC3\x9C" "bersicht"; items[n].enabled = 1; n++; }
    if (screen == SC_PLAY) { items[n].id = M_RESTART; items[n].label = "Runde neu beginnen"; items[n].enabled = 1; n++; }
    items[n].id = M_TRAIN; items[n].label = "Tagestraining"; items[n].enabled = 1; n++;
    ui_menu("Denksport", items, n, UI_STD_RULES | UI_STD_STATS, NULL, menu_cb);
}

static void tap(int x, int y)
{
    int h = ui_header_hit(x, y);
    if (h == UI_HIT_MENU) { open_menu(); return; }
    if (h == UI_HIT_A1) {
        if (screen == SC_HOME) show_stats();
        else { ClearTimer(gd_hide); show_home(); }
        return;
    }
    if (h != UI_HIT_NONE) return;
    switch (screen) {
      case SC_HOME: {
        int t = home_hit(x, y);
        if (t == 100) {
            DayRec *r = day_rec(ui_today(), 0);
            if (r && r->done == 7)
                ui_info("Tagestraining", "Heute schon erledigt. Morgen gibt es ein neues Training. "
                        "Einzelne R\xC3\xA4tsel kannst du jederzeit spielen.");
            else start_training();
        } else if (t >= 0) { in_training = 0; show_intro(t); }
        break;
      }
      case SC_INTRO: {
        int w = (SW - 2 * UI_PAD - 40) / 3, i;
        for (i = 0; i < 3; i++)
            if (ui_inside(x, y, UI_PAD + i * (w + 20), in_diff_y, w, in_diff_h)) {
                S.diff[pz] = i;
                save_all();
                show_intro(pz);
                return;
            }
        if (ui_inside(x, y, SW / 6, in_start_y, SW * 2 / 3, in_start_h)) start_round();
        break;
      }
      case SC_PLAY: play_tap(x, y); break;
      case SC_RESULT:
        if (y < r_btn_y || y > r_btn_y + r_btn_h) break;
        if (in_training && train_step < 2) { train_step++; show_intro(train_pz[train_step]); }
        else if (x < SW / 2) { if (in_training) show_stats(); else show_intro(pz); }
        else show_home();
        break;
    }
}

static int handler(int type, int par1, int par2)
{
    switch (type) {
      case EVT_INIT:
        ui_init();
        load_all();
        return 1;
      case EVT_SHOW:
        if (screen == SC_PLAY) draw_play(1);
        else show_home();
        return 1;
      case EVT_POINTERUP:
        tap(par1, par2);
        return 1;
      case EVT_KEYPRESS:
        if (par1 == IV_KEY_BACK || par1 == IV_KEY_HOME) {
            if (screen == SC_HOME) { save_all(); CloseApp(); }
            else { ClearTimer(gd_hide); show_home(); }
            return 1;
        }
        if (par1 == IV_KEY_MENU) { open_menu(); return 1; }
        return 0;
      case EVT_BACKGROUND:
      case EVT_EXIT:
        save_all();
        return 1;
    }
    return 0;
}

int main(void)
{
    InkViewMain(handler);
    return 0;
}
