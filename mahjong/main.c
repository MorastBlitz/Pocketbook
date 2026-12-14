/*
 * Mahjong (solitaire) for PocketBook, using the shared look in common/ui.c.
 * Tap two free, matching tiles to remove them.
 */
#include <inkview.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

#include "ui.h"
#include "logic.h"

#define SAVE_MAGIC 0x4d4a4731   /* "MJG1" */

static Mahjong G;
static int layout_pref = L_PYRAMIDE;
static int sel = -1, hint_a = -1, hint_b = -1;
static int played[NLAYOUTS], won[NLAYOUTS], best_secs[NLAYOUTS];
static int elapsed_saved;          /* seconds played before this session */
static struct timeval t_resume;
static int won_shown;
static int moves_since_full;

/* geometry */
static int TW, TH, DZ, OX, OY, INFO_Y, INFO_H;
static ifont *f_tile, *f_tile_small;

/* ================================================================== */

static int elapsed(void)
{
    struct timeval now;
    gettimeofday(&now, NULL);
    return elapsed_saved + (int)(now.tv_sec - t_resume.tv_sec);
}

struct savefile {
    int magic;
    Mahjong g;
    int layout_pref, played[NLAYOUTS], won[NLAYOUTS], best[NLAYOUTS], secs, won_shown;
};

static void save_all(void)
{
    struct savefile s;
    FILE *f;
    s.magic = SAVE_MAGIC;
    s.g = G;
    s.layout_pref = layout_pref;
    memcpy(s.played, played, sizeof played);
    memcpy(s.won, won, sizeof won);
    memcpy(s.best, best_secs, sizeof best_secs);
    s.secs = elapsed();
    s.won_shown = won_shown;
    if ((f = fopen(ui_save_path("mahjong.sav"), "wb")) != NULL) { fwrite(&s, sizeof s, 1, f); fclose(f); }
}

static int load_all(void)
{
    struct savefile s;
    FILE *f = fopen(ui_save_path("mahjong.sav"), "rb");
    int ok = 0;
    if (!f) return 0;
    if (fread(&s, sizeof s, 1, f) == 1 && s.magic == SAVE_MAGIC) {
        G = s.g;
        layout_pref = s.layout_pref;
        memcpy(played, s.played, sizeof played);
        memcpy(won, s.won, sizeof won);
        memcpy(best_secs, s.best, sizeof best_secs);
        elapsed_saved = s.secs;
        won_shown = s.won_shown;
        gettimeofday(&t_resume, NULL);
        ok = 1;
    }
    fclose(f);
    return ok;
}

/* ================================================================== */
/* geometry                                                            */
/* ================================================================== */

static void tile_fonts(void)
{
    if (f_tile) CloseFont(f_tile);
    if (f_tile_small) CloseFont(f_tile_small);
    f_tile = OpenFont(DEFAULTFONTB, TH * 45 / 100, 1);
    f_tile_small = OpenFont(DEFAULTFONTB, TH / 6 + 4, 1);
}

static void layout_geometry(void)
{
    int aw = SW - 2 * UI_PAD, top, ah, tw1, tw2;
    INFO_Y = UI_TB;
    INFO_H = SH / 22;
    top = INFO_Y + INFO_H + 10;
    ah = SH - top - UI_PAD;
    /* tile aspect 3:4, plus room for the 3D offset */
    tw1 = (int)(aw / (G.w2 / 2.0 + 0.3));
    tw2 = (int)(ah / (G.h2 / 2.0 + 0.3) * 3 / 4);
    TW = tw1 < tw2 ? tw1 : tw2;
    TH = TW * 4 / 3;
    DZ = TW / 7 + 2;
    OX = SW / 2 - (G.w2 * TW / 2) / 2 + (G.zmax * DZ) / 2;
    OY = top + (ah - G.h2 * TH / 2) / 2 + (G.zmax * DZ) / 2;
    tile_fonts();
}

static void tile_pos(int i, int *x, int *y)
{
    *x = OX + G.x[i] * TW / 2 - G.z[i] * DZ;
    *y = OY + G.y[i] * TH / 2 - G.z[i] * DZ;
}

/* ================================================================== */
/* tile faces (original designs, grey-scale friendly)                  */
/* ================================================================== */

static void grid_positions(int n, int w, int h, int *xs, int *ys, int *cw, int *ch)
{
    int cols = n <= 3 ? 1 : (n == 4 || n == 6 || n == 8) ? 2 : 3;
    int rows = (n + cols - 1) / cols, i;
    if (n <= 3) { cols = 1; rows = n; }
    *cw = w / cols; *ch = h / rows;
    for (i = 0; i < n; i++) {
        int r = i / cols, c = i % cols, inrow = (r == rows - 1) ? n - r * cols : cols;
        int off = (cols - inrow) * *cw / 2;
        xs[i] = off + c * *cw + *cw / 2;
        ys[i] = r * *ch + *ch / 2;
    }
}

static void face_dots(int x, int y, int w, int h, int n)
{
    int xs[9], ys[9], cw, ch, i, r;
    grid_positions(n, w, h, xs, ys, &cw, &ch);
    r = (cw < ch ? cw : ch) * 36 / 100;
    if (n == 1) r = w * 32 / 100;
    for (i = 0; i < n; i++) {
        ui_fill_circle(x + xs[i], y + ys[i], r, BLACK);
        ui_fill_circle(x + xs[i], y + ys[i], r * 6 / 10, WHITE);
        ui_fill_circle(x + xs[i], y + ys[i], r * 3 / 10, UI_GREY);
    }
}

static void face_bamboo(int x, int y, int w, int h, int n)
{
    int xs[9], ys[9], cw, ch, i;
    grid_positions(n, w, h, xs, ys, &cw, &ch);
    for (i = 0; i < n; i++) {
        int bw = cw * 30 / 100 + 2, bh = ch * 80 / 100;
        if (n == 1) { bw = w / 5; bh = h * 8 / 10; }
        ui_round_rect(x + xs[i] - bw / 2, y + ys[i] - bh / 2, bw, bh, bw / 2, 2, BLACK, UI_GREY);
        FillArea(x + xs[i] - bw / 2, y + ys[i] - 1, bw, 3, BLACK);    /* node */
    }
}

static void face_number(int x, int y, int w, int h, int n)
{
    char b[4];
    snprintf(b, sizeof b, "%d", n);
    SetFont(f_tile, BLACK);
    DrawTextRect(x, y, w, h * 80 / 100, b, ALIGN_CENTER | VALIGN_MIDDLE);
    /* "Zahlen" mark: two short bars */
    FillArea(x + w / 4, y + h * 82 / 100, w / 2, 3, BLACK);
    FillArea(x + w / 4, y + h * 90 / 100, w / 2, 3, BLACK);
}

static void face_wind(int x, int y, int w, int h, int n)
{
    static const char *const letters[4] = { "N", "O", "S", "W" };
    int r = w * 45 / 100;
    ui_ring(x + w / 2, y + h / 2, r, 3, BLACK);
    SetFont(f_tile, BLACK);
    DrawTextRect(x, y, w, h, (char *)letters[n], ALIGN_CENTER | VALIGN_MIDDLE);
}

static void face_dragon(int x, int y, int w, int h, int n)
{
    int cx = x + w / 2, cy = y + h / 2, r = w * 42 / 100;
    if (n == 0) {
        ui_fill_circle(cx, cy, r, BLACK);
        ui_ring(cx, cy, r * 6 / 10, 3, WHITE);
    } else if (n == 1) {
        ui_thick_rect(x + w / 10, y + h / 10, w - w / 5, h - h / 5, w / 9 + 2, BLACK);
        ui_thick_rect(x + w / 4, y + h / 4, w / 2, h / 2, 3, BLACK);
    } else {
        int xs[4] = { cx, cx + r, cx, cx - r }, ys[4] = { cy - r * 4 / 3, cy, cy + r * 4 / 3, cy };
        ui_outlined_poly(xs, ys, 4, cx, cy, r, r / 3, UI_GREY);
    }
}

static void face_flower(int x, int y, int w, int h, int v)
{
    int cx = x + w / 2, cy = y + h / 2, r = w / 6, i;
    char b[4];
    for (i = 0; i < 5; i++) {
        double a = -M_PI / 2 + i * 2 * M_PI / 5;
        ui_fill_circle(cx + (int)(cos(a) * r * 1.3), cy + (int)(sin(a) * r * 1.3), r, BLACK);
        ui_fill_circle(cx + (int)(cos(a) * r * 1.3), cy + (int)(sin(a) * r * 1.3), r - 3, UI_GREY_LIGHT);
    }
    ui_fill_circle(cx, cy, r * 6 / 10, BLACK);
    snprintf(b, sizeof b, "%d", v + 1);
    SetFont(f_tile_small, BLACK);
    DrawTextRect(x + 2, y + h - h / 4, w / 3, h / 4, b, ALIGN_LEFT | VALIGN_BOTTOM);
}

static void face_season(int x, int y, int w, int h, int v)
{
    int cx = x + w / 2, cy = y + h / 2, r = w / 5, i;
    char b[4];
    for (i = 0; i < 8; i++) {
        double a = i * M_PI / 4;
        ui_thick_line(cx + cos(a) * r * 1.4, cy + sin(a) * r * 1.4, cx + cos(a) * r * 2.1,
                      cy + sin(a) * r * 2.1, 4, BLACK);
    }
    ui_fill_circle(cx, cy, r, BLACK);
    ui_fill_circle(cx, cy, r - 4, UI_GREY);
    snprintf(b, sizeof b, "%d", v + 1);
    SetFont(f_tile_small, BLACK);
    DrawTextRect(x + 2, y + h - h / 4, w / 3, h / 4, b, ALIGN_LEFT | VALIGN_BOTTOM);
}

static void draw_face(int kind, int var, int x, int y, int w, int h)
{
    if (kind < 9) face_dots(x, y, w, h, kind + 1);
    else if (kind < 18) face_bamboo(x, y, w, h, kind - 9 + 1);
    else if (kind < 27) face_number(x, y, w, h, kind - 18 + 1);
    else if (kind < 31) face_wind(x, y, w, h, kind - 27);
    else if (kind < 34) face_dragon(x, y, w, h, kind - 31);
    else if (kind == K_BLUME) face_flower(x, y, w, h, var);
    else face_season(x, y, w, h, var);
}

/* Face colour per layer: lower layers greyer, the top white, so the
 * height can be seen at a glance. */
static int layer_face(int z)
{
    static const int face[5] = { 0xD0D0D0, 0xE0E0E0, 0xEEEEEE, WHITE, WHITE };
    return face[z < 0 ? 0 : z > 4 ? 4 : z];
}

static void draw_tile_at(int x, int y, int kind, int var, int z, int selected, int hinted)
{
    int m = TW / 9, rad = TW / 8, face = layer_face(z);
    if (selected) face = 0x9C9C9C;
    else if (hinted) face = 0xB4B4B4;
    /* thick side so stacked tiles stand out */
    ui_round_rect(x + DZ, y + DZ, TW, TH, rad, 2, BLACK, UI_GREY_DARK);
    ui_round_rect(x + DZ / 2, y + DZ / 2, TW, TH, rad, 2, BLACK, UI_GREY);
    ui_round_rect(x, y, TW, TH, rad, (selected || hinted) ? 6 : 3, BLACK, face);
    draw_face(kind, var, x + m, y + m, TW - 2 * m, TH - 2 * m);
}

static void draw_tile(int i)
{
    int x, y;
    tile_pos(i, &x, &y);
    draw_tile_at(x, y, G.kind[i], G.var[i], G.z[i], i == sel, i == hint_a || i == hint_b);
}

/* ---- legend ------------------------------------------------------- */
static int legend_open;

static void show_legend(void)
{
    static const struct { const char *name; const char *text; int kinds[4]; int vars[4]; int n; } rows[] = {
        { "Kreise", "1 bis 9 Kreise", { 0, 4, 8 }, { 0, 0, 0 }, 3 },
        { "Bambus", "1 bis 9 St\xC3\xA4" "be", { 9, 13, 17 }, { 0, 0, 0 }, 3 },
        { "Zahlen", "1 bis 9, mit zwei Strichen", { 18, 22, 26 }, { 0, 0, 0 }, 3 },
        { "Winde", "Nord, Ost, S\xC3\xBC" "d, West", { 27, 28, 29, 30 }, { 0, 0, 0, 0 }, 4 },
        { "Drachen", "drei verschiedene", { 31, 32, 33 }, { 0, 0, 0 }, 3 },
        { "Blumen", "passen alle zueinander", { K_BLUME, K_BLUME, K_BLUME, K_BLUME }, { 0, 1, 2, 3 }, 4 },
        { "Jahreszeiten", "passen alle zueinander", { K_ZEIT, K_ZEIT, K_ZEIT, K_ZEIT }, { 0, 1, 2, 3 }, 4 },
    };
    int i, k, rowh, saved_tw = TW, saved_th = TH, saved_dz = DZ, y;
    legend_open = 1;
    ClearScreen();
    ui_header("Legende der Steine", "Zur\xC3\xBC" "ck", NULL);
    rowh = (SH - UI_TB - SH / 7) / 7;
    TH = rowh - 24;
    TW = TH * 3 / 4;
    DZ = TW / 7 + 2;
    tile_fonts();
    y = UI_TB + 16;
    for (i = 0; i < 7; i++, y += rowh) {
        SetFont(F_BOLD, BLACK);
        DrawTextRect(UI_PAD, y, SW / 3, rowh / 2, (char *)rows[i].name, ALIGN_LEFT | VALIGN_BOTTOM);
        SetFont(F_SMALL, UI_GREY_DARK);
        DrawTextRect(UI_PAD, y + rowh / 2, SW / 3, rowh / 2, (char *)rows[i].text, ALIGN_LEFT | VALIGN_TOP);
        for (k = 0; k < rows[i].n; k++)
            draw_tile_at(SW / 3 + 10 + k * (TW + DZ + 18), y + 4, rows[i].kinds[k], rows[i].vars[k], 3, 0, 0);
    }
    /* layers */
    SetFont(F_BOLD, BLACK);
    DrawTextRect(UI_PAD, y, SW / 3, SH / 14, (char *)"Ebenen", ALIGN_LEFT | VALIGN_MIDDLE);
    SetFont(F_SMALL, UI_GREY_DARK);
    DrawTextRect(UI_PAD, y + SH / 20, SW - 2 * UI_PAD, SH / 16,
                 (char *)"Je h\xC3\xB6her ein Stein liegt, desto heller ist er. Die oberste Lage ist wei\xC3\x9F, "
                 "die unterste grau. Frei ist ein Stein, wenn nichts auf ihm liegt und links oder rechts Platz ist.",
                 ALIGN_LEFT | VALIGN_TOP);
    for (k = 0; k < 4; k++) {
        int bx = SW / 3 + 10 + k * (TW / 2 + 30), by = y + 6 - k * 6;
        ui_round_rect(bx + DZ, by + DZ, TW / 2, TH / 3, 8, 2, BLACK, UI_GREY_DARK);
        ui_round_rect(bx, by, TW / 2, TH / 3, 8, 3, BLACK, layer_face(k));
    }
    TW = saved_tw; TH = saved_th; DZ = saved_dz;
    tile_fonts();
    FullUpdate();
}

/* ================================================================== */
/* screen                                                              */
/* ================================================================== */

static void draw_info(void)
{
    char buf[128];
    int moves = mj_count_moves(&G, NULL, NULL);
    FillArea(0, INFO_Y, SW, INFO_H, WHITE);
    snprintf(buf, sizeof buf, "%s  \xC2\xB7  noch %d Steine  \xC2\xB7  %d m\xC3\xB6gliche Paare",
             layout_names[G.layout], G.left, moves);
    SetFont(F_TEXT, BLACK);
    DrawTextRect(UI_PAD, INFO_Y, SW - 2 * UI_PAD, INFO_H, buf, ALIGN_LEFT | VALIGN_MIDDLE);
    FillArea(0, INFO_Y + INFO_H - 1, SW, 1, UI_GREY);
}

static void draw_board(void)
{
    int order[MJ_MAX], i, j, n = 0;
    for (i = 0; i < G.n; i++) if (G.present[i]) order[n++] = i;
    /* draw from bottom layer up, back to front */
    for (i = 1; i < n; i++) {
        int v = order[i], k = i - 1;
        while (k >= 0 && (G.z[order[k]] > G.z[v] ||
               (G.z[order[k]] == G.z[v] && (G.y[order[k]] > G.y[v] ||
                (G.y[order[k]] == G.y[v] && G.x[order[k]] > G.x[v]))))) {
            order[k + 1] = order[k]; k--;
        }
        order[k + 1] = v;
    }
    FillArea(0, INFO_Y + INFO_H, SW, SH - INFO_Y - INFO_H, WHITE);
    for (j = 0; j < n; j++) draw_tile(order[j]);
}

static void draw_all(int full)
{
    ClearScreen();
    ui_header_set_disabled(0, G.nundo == 0);
    ui_header("Mahjong", "Tipp", "R\xC3\xBC" "ckg\xC3\xA4" "ngig");
    draw_info();
    draw_board();
    if (full || ++moves_since_full >= 8) { moves_since_full = 0; FullUpdate(); }
    else PartialUpdate(0, 0, SW, SH);
}

/* ================================================================== */
/* game flow                                                           */
/* ================================================================== */

static void new_game(int layout)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    layout_pref = layout;
    mj_new(&G, layout, (unsigned)(tv.tv_sec * 2654435761u ^ tv.tv_usec));
    sel = hint_a = hint_b = -1;
    elapsed_saved = 0;
    gettimeofday(&t_resume, NULL);
    won_shown = 0;
    played[layout]++;
    layout_geometry();
    save_all();
    draw_all(1);
}

static void after_move(void);

static void stuck_answer(int yes)
{
    if (yes) {
        if (mj_shuffle(&G)) { sel = hint_a = hint_b = -1; save_all(); draw_all(1); }
        else ui_info("Mahjong", "Mit diesen Steinen ist keine L\xC3\xB6sung mehr m\xC3\xB6glich. "
                     "Nimm Z\xC3\xBC" "ge zur\xC3\xBC" "ck oder starte ein neues Spiel.");
    }
}

static void after_move(void)
{
    char buf[200];
    save_all();
    if (G.left == 0 && !won_shown) {
        int s = elapsed(), L = G.layout;
        char t[16];
        won_shown = 1;
        won[L]++;
        if (!best_secs[L] || s < best_secs[L]) best_secs[L] = s;
        save_all();
        ui_fmt_time(t, sizeof t, s);
        snprintf(buf, sizeof buf, "Alle Steine abger\xC3\xA4umt!\n\nZeit: %s\nBestzeit %s: ", t, layout_names[L]);
        ui_fmt_time(t, sizeof t, best_secs[L]);
        strcat(buf, t);
        ui_info("Geschafft", buf);
        return;
    }
    if (G.left > 0 && mj_count_moves(&G, NULL, NULL) == 0)
        ui_ask("Keine Paare mehr", "Es gibt keine passenden freien Steine mehr. Die restlichen Steine neu mischen?",
               "Mischen", "Nein", stuck_answer);
}

static int hit_tile(int px, int py)
{
    int i, best = -1;
    for (i = 0; i < G.n; i++) {
        int x, y;
        if (!G.present[i]) continue;
        tile_pos(i, &x, &y);
        if (px >= x && px < x + TW && py >= y && py < y + TH) {
            if (best < 0 || G.z[i] > G.z[best] ||
                (G.z[i] == G.z[best] && (G.y[i] > G.y[best] || (G.y[i] == G.y[best] && G.x[i] > G.x[best]))))
                best = i;
        }
    }
    return best;
}

static void board_tap(int x, int y)
{
    int t = hit_tile(x, y);
    hint_a = hint_b = -1;
    if (t < 0) { if (sel >= 0) { sel = -1; draw_all(0); } return; }
    if (!mj_free(&G, t)) {
        ui_toast("Dieser Stein ist blockiert.", 900);
        return;
    }
    if (sel < 0 || sel == t) {
        sel = (sel == t) ? -1 : t;
        draw_all(0);
        return;
    }
    if (mj_remove(&G, sel, t)) {
        sel = -1;
        draw_all(0);
        after_move();
    } else {
        sel = t;
        draw_all(0);
    }
}

/* ================================================================== */
/* menu                                                                */
/* ================================================================== */

enum { M_SHUFFLE = 1, M_L0, M_L1, M_L2, M_LEGEND };

static const char rules_text[] =
    "Entferne alle Steine paarweise. Tippe zwei gleiche Steine an, die beide frei sind.\n\n"
    "Frei ist ein Stein, wenn kein anderer auf ihm liegt und er links oder rechts nicht "
    "eingeklemmt ist.\n\n"
    "Alle Blumen passen zueinander, ebenso alle Jahreszeiten (Sonne).\n\n"
    "Steine: Kreise 1-9, Bambus 1-9, Zahlen 1-9, Winde N O S W, drei Drachen, Blumen, Jahreszeiten.\n\n"
    "Tipp zeigt ein m\xC3\xB6gliches Paar. Jedes Spiel ist l\xC3\xB6sbar, falls du feststeckst: Men\xC3\xBC > Mischen.";

static void menu_cb(int id)
{
    char buf[400], line[96];
    int L;
    switch (id) {
      case M_SHUFFLE: stuck_answer(1); break;
      case M_LEGEND: show_legend(); break;
      case M_L0: case M_L1: case M_L2: new_game(id - M_L0); break;
      case UI_M_NEW: new_game(layout_pref); break;
      case UI_M_RULES: ui_info("Spielregeln", rules_text); break;
      case UI_M_STATS:
        buf[0] = 0;
        for (L = 0; L < NLAYOUTS; L++) {
            char t[16] = "-";
            if (best_secs[L]) ui_fmt_time(t, sizeof t, best_secs[L]);
            snprintf(line, sizeof line, "%s: %d gespielt, %d gewonnen, Bestzeit %s\n",
                     layout_names[L], played[L], won[L], t);
            strcat(buf, line);
        }
        ui_info("Statistik", buf);
        break;
      case UI_M_QUIT: save_all(); CloseApp(); break;
    }
}

static void open_menu(void)
{
    UiMenuItem items[5] = {
        { M_LEGEND, "Legende der Steine", 1 },
        { M_SHUFFLE, "Restliche Steine mischen", 1 },
        { M_L0, "Neues Spiel: Pyramide (leicht)", 1 },
        { M_L1, "Neues Spiel: Festung (mittel)", 1 },
        { M_L2, "Neues Spiel: Schildkr\xC3\xB6te (schwer)", 1 },
    };
    ui_menu("Mahjong", items, 5, UI_STD_ALL, NULL, menu_cb);
}

/* ================================================================== */

static int handler(int type, int par1, int par2)
{
    switch (type) {
      case EVT_INIT:
        ui_init();
        if (!load_all()) {
            struct timeval tv;
            gettimeofday(&tv, NULL);
            mj_new(&G, L_PYRAMIDE, (unsigned)(tv.tv_sec ^ tv.tv_usec));
            played[L_PYRAMIDE]++;
            gettimeofday(&t_resume, NULL);
        }
        layout_geometry();
        return 1;
      case EVT_SHOW:
      case EVT_FOREGROUND:
        draw_all(1);
        return 1;
      case EVT_POINTERUP: {
        int h = ui_header_hit(par1, par2);
        if (legend_open) {
            if (h == UI_HIT_MENU) { legend_open = 0; open_menu(); }
            else { legend_open = 0; draw_all(1); }
            return 1;
        }
        if (h == UI_HIT_MENU) open_menu();
        else if (h == UI_HIT_A1) {
            sel = -1;
            if (mj_count_moves(&G, &hint_a, &hint_b) == 0) { hint_a = hint_b = -1; after_move(); }
            else draw_all(0);
        } else if (h == UI_HIT_A2) {
            if (mj_undo(&G)) { sel = hint_a = hint_b = -1; save_all(); draw_all(0); }
        } else if (h == UI_HIT_NONE) board_tap(par1, par2);
        return 1;
      }
      case EVT_KEYPRESS:
        if (par1 == IV_KEY_BACK || par1 == IV_KEY_HOME) { save_all(); CloseApp(); return 1; }
        if (par1 == IV_KEY_MENU) { open_menu(); return 1; }
        if (par1 == IV_KEY_PREV) { if (mj_undo(&G)) { sel = -1; save_all(); draw_all(0); } return 1; }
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
