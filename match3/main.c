/*
 * Juwelen - a match-3 game for PocketBook (InkView front end).
 *
 * Swipe a gem towards a neighbour, or tap two neighbouring gems, to swap
 * them. Three or more in a line disappear. Reach the target score
 * before the moves run out.
 */
#include <inkview.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>

#include "logic.h"
#include "ui.h"

#define SAVE_DIR   "/mnt/ext1/system/state"
#define SAVE_FILE  SAVE_DIR "/juwelen.sav"
#define SAVE_MAGIC 0x4a574c31   /* "JWL1" */
#define MAXLEVEL   100

static Game G;
static int unlocked = 1;
static unsigned char best_stars[MAXLEVEL + 1];
static int sel_x = -1, sel_y = -1;
static int hint[4], show_hint;
static int moves_since_full;
static int busy;

/* layout */
static int TB, INFO, CS, BX, BY;
static ifont *f_ui, *f_info, *f_big;


/* ---------------------------------------------------------------- */
/* persistence                                                       */
/* ---------------------------------------------------------------- */

struct savefile {
    int magic;
    Game g;
    int unlocked;
    unsigned char best[MAXLEVEL + 1];
};

static void save_all(void)
{
    struct savefile s;
    FILE *f;
    mkdir(SAVE_DIR, 0755);
    memset(&s, 0, sizeof s);
    s.magic = SAVE_MAGIC;
    s.g = G;
    s.unlocked = unlocked;
    memcpy(s.best, best_stars, sizeof best_stars);
    if ((f = fopen(SAVE_FILE, "wb")) != NULL) {
        fwrite(&s, sizeof s, 1, f);
        fclose(f);
    }
}

static int load_all(void)
{
    struct savefile s;
    FILE *f = fopen(SAVE_FILE, "rb");
    int ok = 0;
    if (!f) return 0;
    if (fread(&s, sizeof s, 1, f) == 1 && s.magic == SAVE_MAGIC) {
        G = s.g;
        unlocked = s.unlocked;
        memcpy(best_stars, s.best, sizeof best_stars);
        ok = 1;
    }
    fclose(f);
    return ok;
}

static unsigned fresh_seed(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (unsigned)(tv.tv_sec * 2654435761u ^ tv.tv_usec * 40503u ^ getpid());
}

/* ---------------------------------------------------------------- */
/* primitives                                                        */
/* ---------------------------------------------------------------- */

static void fill_circle(int cx, int cy, int r, int c)
{
    int y;
    for (y = -r; y <= r; y++) {
        int hw = (int)floor(sqrt((double)r * r - (double)y * y) + 0.5);
        FillArea(cx - hw, cy + y, 2 * hw + 1, 1, c);
    }
}

static void ring(int cx, int cy, int r, int t, int c, int bg)
{
    fill_circle(cx, cy, r, c);
    fill_circle(cx, cy, r - t, bg);
}

static void fill_poly(const int *xs, const int *ys, int n, int c)
{
    int miny = ys[0], maxy = ys[0], i, y, nodes[16];
    for (i = 1; i < n; i++) {
        if (ys[i] < miny) miny = ys[i];
        if (ys[i] > maxy) maxy = ys[i];
    }
    for (y = miny; y <= maxy; y++) {
        int nn = 0, j = n - 1;
        double fy = y + 0.5;
        for (i = 0; i < n; i++) {
            if (((ys[i] < fy && ys[j] >= fy) || (ys[j] < fy && ys[i] >= fy)) && nn < 16)
                nodes[nn++] = (int)floor(xs[i] + (fy - ys[i]) /
                              (double)(ys[j] - ys[i]) * (xs[j] - xs[i]) + 0.5);
            j = i;
        }
        for (i = 1; i < nn; i++) {
            int v = nodes[i], k = i - 1;
            while (k >= 0 && nodes[k] > v) { nodes[k + 1] = nodes[k]; k--; }
            nodes[k + 1] = v;
        }
        for (i = 0; i + 1 < nn; i += 2)
            if (nodes[i + 1] > nodes[i])
                FillArea(nodes[i], y, nodes[i + 1] - nodes[i], 1, c);
    }
}

/* polygon with an outline of thickness t: draw it big in black, then
 * the fill colour shrunk towards the centre */
static void outlined_poly(const int *xs, const int *ys, int n, int cx, int cy,
                          int r, int t, int fill)
{
    int i, xi[16], yi[16];
    double k = r > t ? (double)(r - t) / r : 0;
    fill_poly(xs, ys, n, BLACK);
    for (i = 0; i < n; i++) {
        xi[i] = cx + (int)floor((xs[i] - cx) * k + 0.5);
        yi[i] = cy + (int)floor((ys[i] - cy) * k + 0.5);
    }
    fill_poly(xi, yi, n, fill);
}

static void thick_rect(int x, int y, int w, int h, int t, int c)
{
    FillArea(x, y, w, t, c);
    FillArea(x, y + h - t, w, t, c);
    FillArea(x, y, t, h, c);
    FillArea(x + w - t, y, t, h, c);
}

/* ---------------------------------------------------------------- */
/* gems                                                              */
/* ---------------------------------------------------------------- */

/*
 * Six gems that differ by shape first and grey value second, so they
 * are easy to tell apart on a 16-grey screen:
 *   0 black ball, 1 hollow square, 2 grey diamond,
 *   3 light triangle, 4 ring with centre dot, 5 black cross
 */
static void draw_gem(int type, int cx, int cy, int r, int bg)
{
    int t = r / 5 > 3 ? r / 5 : 3;
    switch (type) {
      case 0:
        fill_circle(cx, cy, r, BLACK);
        fill_circle(cx - r / 3, cy - r / 3, r / 5, 0x909090);   /* shine */
        break;
      case 1: {
        int a = (r * 17) / 20;
        FillArea(cx - a, cy - a, 2 * a, 2 * a, BLACK);
        FillArea(cx - a + t, cy - a + t, 2 * (a - t), 2 * (a - t), WHITE);
        FillArea(cx - a / 3, cy - a / 3, (2 * a) / 3, (2 * a) / 3, BLACK);
        break;
      }
      case 2: {
        int xs[4] = { cx, cx + r, cx, cx - r };
        int ys[4] = { cy - r, cy, cy + r, cy };
        outlined_poly(xs, ys, 4, cx, cy, r, t, 0x707070);
        break;
      }
      case 3: {
        int xs[3] = { cx, cx + r, cx - r };
        int ys[3] = { cy - r, cy + (r * 4) / 5, cy + (r * 4) / 5 };
        int cy3 = cy + r / 5;
        outlined_poly(xs, ys, 3, cx, cy3, r, (t * 3) / 2, 0xC8C8C8);
        break;
      }
      case 4:
        ring(cx, cy, r, t, BLACK, bg);
        fill_circle(cx, cy, r / 3, 0x505050);
        break;
      case 5: {
        int a = r, b = (r * 2) / 5;
        FillArea(cx - a, cy - b, 2 * a, 2 * b, BLACK);
        FillArea(cx - b, cy - a, 2 * b, 2 * a, BLACK);
        FillArea(cx - b / 2, cy - b / 2, b, b, 0x909090);
        break;
      }
    }
}

static void draw_star_gem(int cx, int cy, int r)
{
    int i;
    fill_circle(cx, cy, r, BLACK);
    for (i = 0; i < 8; i++) {
        double a = i * M_PI / 4;
        fill_circle(cx + (int)(cos(a) * r * 0.62), cy + (int)(sin(a) * r * 0.62),
                    r / 7 + 1, WHITE);
    }
    fill_circle(cx, cy, r / 4, WHITE);
}

static void draw_cell(int x, int y, int burst)
{
    int px = BX + x * CS, py = BY + y * CS;
    int cx = px + CS / 2, cy = py + CS / 2, r = (CS * 36) / 100;
    int selected = (x == sel_x && y == sel_y);
    int hinted = show_hint && ((x == hint[0] && y == hint[1]) ||
                               (x == hint[2] && y == hint[3]));
    int bg = selected ? 0xD0D0D0 : WHITE;
    const Cell *c = &G.c[y][x];

    FillArea(px, py, CS, CS, bg);
    DrawRect(px, py, CS, CS, 0xE0E0E0);

    if (burst) {
        /* cleared this step: small sparkle */
        int k = CS / 6;
        DrawLine(cx - k, cy - k, cx + k, cy + k, 0x808080);
        DrawLine(cx - k, cy + k, cx + k, cy - k, 0x808080);
        DrawLine(cx - k, cy, cx + k, cy, 0x808080);
        DrawLine(cx, cy - k, cx, cy + k, 0x808080);
    } else if (c->s == SP_STAR) {
        draw_star_gem(cx, cy, r);
    } else if (c->t >= 0) {
        if (c->s == SP_BOMB) {
            thick_rect(px + 5, py + 5, CS - 10, CS - 10, CS / 16 + 2, BLACK);
            draw_gem(c->t, cx, cy, (r * 3) / 4, bg);
        } else {
            draw_gem(c->t, cx, cy, r, bg);
        }
        if (c->s == SP_ROW || c->s == SP_COL) {
            int i, w = CS / 14 + 2;
            for (i = -1; i <= 1; i += 2) {
                int o = i * (CS / 7);
                if (c->s == SP_ROW) {
                    FillArea(px + 3, cy + o - w, CS - 6, 2 * w, WHITE);
                    FillArea(px + 3, cy + o - w / 2, CS - 6, w, BLACK);
                } else {
                    FillArea(cx + o - w, py + 3, 2 * w, CS - 6, WHITE);
                    FillArea(cx + o - w / 2, py + 3, w, CS - 6, BLACK);
                }
            }
        }
    }
    if (selected) thick_rect(px + 1, py + 1, CS - 2, CS - 2, 5, BLACK);
    if (hinted) {
        int i;
        for (i = 0; i < CS; i += 16) {          /* dashed frame */
            FillArea(px + i, py + 2, 8, 4, BLACK);
            FillArea(px + i, py + CS - 6, 8, 4, BLACK);
            FillArea(px + 2, py + i, 4, 8, BLACK);
            FillArea(px + CS - 6, py + i, 4, 8, BLACK);
        }
    }
}

/* ---------------------------------------------------------------- */
/* screen                                                            */
/* ---------------------------------------------------------------- */

static void layout(void)
{
    int availw, availh;
    TB = UI_TB;
    INFO = SH / 9;
    availw = SW - 24;
    availh = SH - TB - INFO - 20;
    CS = availw / BW;
    if (availh / BH < CS) CS = availh / BH;
    BX = (SW - CS * BW) / 2;
    BY = TB + INFO + (availh - CS * BH) / 2 + 8;
}

static void draw_toolbar(void)
{
    ui_header("Juwelen", "Tipp", NULL);
}

static void draw_star_icon(int cx, int cy, int r, int filled)
{
    int xs[10], ys[10], i;
    for (i = 0; i < 10; i++) {
        double a = -M_PI / 2 + i * M_PI / 5;
        double rr = (i & 1) ? r * 0.45 : r;
        xs[i] = cx + (int)floor(cos(a) * rr + 0.5);
        ys[i] = cy + (int)floor(sin(a) * rr + 0.5);
    }
    if (filled) fill_poly(xs, ys, 10, BLACK);
    else outlined_poly(xs, ys, 10, cx, cy, r, 3, WHITE);
}

static void draw_info(void)
{
    char buf[96];
    int y = TB, pad = 24, barw, barx, bary, barh, fillw, i;
    FillArea(0, y, SW, INFO, WHITE);

    SetFont(f_info, BLACK);
    snprintf(buf, sizeof buf, "Level %d", G.level);
    DrawTextRect(pad, y + 6, SW / 3, INFO / 2, buf, ALIGN_LEFT | VALIGN_MIDDLE);
    snprintf(buf, sizeof buf, "Z\xC3\xBC" "ge: %d", G.moves_left);
    DrawTextRect(SW / 3, y + 6, SW / 3, INFO / 2, buf, ALIGN_CENTER | VALIGN_MIDDLE);
    /* best stars for this level */
    for (i = 0; i < 3; i++)
        draw_star_icon(SW - pad - INFO / 6 - i * (INFO / 3 + 4), y + 6 + INFO / 4,
                       INFO / 6, best_stars[G.level] > 2 - i);

    /* progress bar */
    barx = pad; bary = y + INFO / 2 + 10; barw = SW - 2 * pad; barh = INFO / 2 - 24;
    fillw = G.target ? (int)((long)barw * (G.score < G.target ? G.score : G.target) / G.target) : 0;
    FillArea(barx, bary, barw, barh, WHITE);
    FillArea(barx, bary, fillw, barh, 0x606060);
    DrawRect(barx, bary, barw, barh, BLACK);
    snprintf(buf, sizeof buf, "%d / %d Punkte", G.score, G.target);
    SetFont(f_ui, BLACK);
    FillArea(barx + barw / 2 - 160, bary + 4, 320, barh - 8, WHITE);
    DrawTextRect(barx, bary, barw, barh, buf, ALIGN_CENTER | VALIGN_MIDDLE);
}

static void draw_board(const Mask burst)
{
    int x, y;
    for (y = 0; y < BH; y++)
        for (x = 0; x < BW; x++)
            draw_cell(x, y, burst && burst[y][x] == 1 && G.c[y][x].t < 0 &&
                            G.c[y][x].s != SP_STAR);
    DrawRect(BX - 2, BY - 2, CS * BW + 4, CS * BH + 4, BLACK);
}

static void full_redraw(void)
{
    ClearScreen();
    draw_toolbar();
    draw_info();
    draw_board(NULL);
    FullUpdate();
    moves_since_full = 0;
}

static void update_board_fast(void)
{
    DynamicUpdate(BX - 2, BY - 2, CS * BW + 4, CS * BH + 4);
}

static void update_cell(int x, int y)
{
    draw_cell(x, y, 0);
    PartialUpdate(BX + x * CS, BY + y * CS, CS, CS);
}

static void pause_ms(int ms)
{
    usleep(ms * 1000);
}

/* ---------------------------------------------------------------- */
/* game flow                                                         */
/* ---------------------------------------------------------------- */

static void start_level(int level)
{
    if (level < 1) level = 1;
    if (level > MAXLEVEL) level = MAXLEVEL;
    lg_start_level(&G, level, fresh_seed());
    sel_x = sel_y = -1;
    show_hint = 0;
    save_all();
    full_redraw();
}

static void end_dialog_next(int button)
{
    start_level(G.level + 1);
}

static void end_dialog_retry(int button)
{
    start_level(G.level);
}

static void check_end(void)
{
    char buf[256];
    if (lg_level_won(&G)) {
        int st = lg_stars(&G);
        if (st > best_stars[G.level]) best_stars[G.level] = st;
        if (G.level + 1 > unlocked && G.level < MAXLEVEL) unlocked = G.level + 1;
        save_all();
        snprintf(buf, sizeof buf,
                 "Level %d geschafft!\n\n%d von 3 Sternen\n%d Punkte, %d Z\xC3\xBC" "ge \xC3\xBC" "brig",
                 G.level, st, G.score, G.moves_left);
        Dialog(ICON_INFORMATION, "Geschafft", buf, "N\xC3\xA4" "chstes Level", NULL, end_dialog_next);
    } else if (lg_level_lost(&G)) {
        save_all();
        snprintf(buf, sizeof buf,
                 "Keine Z\xC3\xBC" "ge mehr.\n\n%d von %d Punkten erreicht.",
                 G.score, G.target);
        Dialog(ICON_WARNING, "Level verloren", buf, "Nochmal", NULL, end_dialog_retry);
    }
}

static void do_swap(int x1, int y1, int x2, int y2)
{
    Mask m;
    int cascade = 1;

    sel_x = sel_y = -1;
    show_hint = 0;
    if (!lg_swap(&G, x1, y1, x2, y2)) {
        /* show the swap briefly, then undo it */
        Cell t = G.c[y1][x1];
        G.c[y1][x1] = G.c[y2][x2];
        G.c[y2][x2] = t;
        draw_board(NULL);
        update_board_fast();
        pause_ms(250);
        t = G.c[y1][x1];
        G.c[y1][x1] = G.c[y2][x2];
        G.c[y2][x2] = t;
        draw_board(NULL);
        PartialUpdate(BX - 2, BY - 2, CS * BW + 4, CS * BH + 4);
        return;
    }
    busy = 1;
    draw_board(NULL);
    update_board_fast();
    pause_ms(120);
    while (lg_phase(&G, cascade++, m) > 0) {
        draw_board(m);
        draw_info();
        update_board_fast();
        DynamicUpdate(0, TB, SW, INFO);
        pause_ms(180);
        lg_gravity(&G);
        draw_board(NULL);
        update_board_fast();
        pause_ms(120);
    }
    if (!lg_find_move(&G, NULL) && G.moves_left > 0 && !lg_level_won(&G)) {
        lg_shuffle(&G);
        ui_toast("Kein Zug mehr m\xC3\xB6glich \xE2\x80\x93 neu gemischt.", 1500);
    }
    save_all();
    draw_info();
    draw_board(NULL);
    if (++moves_since_full >= 6) {
        draw_toolbar();
        FullUpdate();
        moves_since_full = 0;
    } else {
        PartialUpdate(0, TB, SW, SH - TB);
    }
    busy = 0;
    check_end();
}

/* ---------------------------------------------------------------- */
/* menu                                                              */
/* ---------------------------------------------------------------- */

enum { M_PREV = 1, M_NEXT, M_FIRST, M_LAST };

static const char rules_text[] =
    "Tausche zwei benachbarte Steine: wischen oder beide antippen. "
    "Drei oder mehr gleiche in einer Reihe verschwinden.\n\n"
    "4 in einer Reihe: Streifenstein, r\xC3\xA4umt eine ganze Zeile oder Spalte.\n"
    "L- oder T-Form: Bombe (dicker Rahmen), r\xC3\xA4umt 3x3 Felder.\n"
    "5 in einer Reihe: Sternstein, mit einem Stein getauscht "
    "verschwinden alle Steine dieser Sorte.\n"
    "Zwei Spezialsteine tauschen: gro\xC3\x9F" "e Kombi!\n\n"
    "Erreiche die Punkte, bevor die Z\xC3\xBC" "ge ausgehen.";

static void do_hint(void)
{
    if (lg_find_move(&G, hint)) {
        show_hint = 1;
        draw_cell(hint[0], hint[1], 0);
        draw_cell(hint[2], hint[3], 0);
        PartialUpdate(BX - 2, BY - 2, CS * BW + 4, CS * BH + 4);
    }
}

static void menu_handler(int index)
{
    char buf[200];
    int i, stars = 0, three = 0;
    switch (index) {
      case M_PREV: if (G.level > 1) start_level(G.level - 1); break;
      case M_NEXT: if (G.level < unlocked) start_level(G.level + 1); break;
      case M_LAST: start_level(unlocked); break;
      case M_FIRST: start_level(1); break;
      case UI_M_NEW: start_level(G.level); break;
      case UI_M_RULES: ui_info("Spielregeln", rules_text); break;
      case UI_M_STATS:
        for (i = 1; i <= MAXLEVEL; i++) { stars += best_stars[i]; three += best_stars[i] == 3; }
        snprintf(buf, sizeof buf, "H\xC3\xB6" "chstes Level: %d\nSterne gesamt: %d\nLevel mit 3 Sternen: %d",
                 unlocked, stars, three);
        ui_info("Statistik", buf);
        break;
      case UI_M_QUIT: save_all(); CloseApp(); break;
    }
}

static void open_menu(void)
{
    UiMenuItem items[4] = {
        { M_PREV, "Vorheriges Level", G.level > 1 },
        { M_NEXT, "N\xC3\xA4" "chstes Level", G.level < unlocked },
        { M_LAST, "H\xC3\xB6" "chstes erreichtes Level", 1 },
        { M_FIRST, "Level 1", 1 },
    };
    ui_menu("Juwelen", items, 4, UI_STD_ALL, "Level neu starten", menu_handler);
}

/* ---------------------------------------------------------------- */
/* input                                                             */
/* ---------------------------------------------------------------- */

static int down_x, down_y, down_cell_x = -1, down_cell_y = -1;

static int cell_at(int px, int py, int *cx, int *cy)
{
    if (px < BX || py < BY || px >= BX + CS * BW || py >= BY + CS * BH) return 0;
    *cx = (px - BX) / CS;
    *cy = (py - BY) / CS;
    return 1;
}

static void board_up(int px, int py)
{
    int dx = px - down_x, dy = py - down_y, cx, cy;
    if (down_cell_x < 0) return;

    if (abs(dx) > CS / 3 || abs(dy) > CS / 3) {
        /* swipe */
        int tx = down_cell_x, ty = down_cell_y, ox = sel_x, oy = sel_y;
        if (abs(dx) > abs(dy)) tx += dx > 0 ? 1 : -1;
        else ty += dy > 0 ? 1 : -1;
        if (ox >= 0) { sel_x = sel_y = -1; draw_cell(ox, oy, 0); }
        if (lg_adjacent(down_cell_x, down_cell_y, tx, ty))
            do_swap(down_cell_x, down_cell_y, tx, ty);
        return;
    }
    if (!cell_at(px, py, &cx, &cy)) return;
    if (sel_x < 0) {
        sel_x = cx; sel_y = cy;
        update_cell(cx, cy);
    } else if (cx == sel_x && cy == sel_y) {
        sel_x = sel_y = -1;
        update_cell(cx, cy);
    } else if (lg_adjacent(sel_x, sel_y, cx, cy)) {
        do_swap(sel_x, sel_y, cx, cy);
    } else {
        int ox = sel_x, oy = sel_y;
        sel_x = cx; sel_y = cy;
        draw_cell(ox, oy, 0);
        draw_cell(cx, cy, 0);
        PartialUpdate(BX - 2, BY - 2, CS * BW + 4, CS * BH + 4);
    }
}

static int handler(int type, int par1, int par2)
{
    switch (type) {
      case EVT_INIT:
        ui_init();
        layout();
        f_ui = F_TEXT;
        f_info = F_BOLD;
        f_big = F_BIG;
        if (!load_all()) {
            unlocked = 1;
            lg_start_level(&G, 1, fresh_seed());
            save_all();
        }
        return 1;
      case EVT_SHOW:
      case EVT_FOREGROUND:
        layout();
        full_redraw();
        if (lg_level_won(&G) || lg_level_lost(&G)) check_end();
        return 1;
      case EVT_POINTERDOWN:
        down_x = par1; down_y = par2;
        if (!cell_at(par1, par2, &down_cell_x, &down_cell_y))
            down_cell_x = down_cell_y = -1;
        return 1;
      case EVT_POINTERUP:
        if (busy) return 1;
        if (par2 < TB && down_y < TB) {
            int h = ui_header_hit(par1, par2);
            if (h == UI_HIT_A1) do_hint();
            else if (h == UI_HIT_MENU) open_menu();
        } else if (G.moves_left > 0 && !lg_level_won(&G)) {
            board_up(par1, par2);
        }
        return 1;
      case EVT_KEYPRESS:
        if (par1 == IV_KEY_BACK || par1 == IV_KEY_HOME) { save_all(); CloseApp(); return 1; }
        if (par1 == IV_KEY_MENU) { open_menu(); return 1; }
        if (par1 == IV_KEY_PREV || par1 == IV_KEY_NEXT) { do_hint(); return 1; }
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
