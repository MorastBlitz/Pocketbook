/*
 * Landpartie - hex tile laying game for PocketBook (own design).
 * Shared look from common/ui.c.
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

#define SAVE_MAGIC 0x4c4e4431   /* "LND1" */

static Game G;
static int rot;                       /* rotation of the tile in hand */
static int pq, pr, has_preview;       /* preview position */
static double cam_x, cam_y;           /* world point shown at the board centre */
static int best_score, games_played;
static char last_msg[160];
static int over_shown;
static int moves_since_full;
static int zoom = 1;                  /* 0 klein, 1 mittel, 2 gross */

/* geometry */
static int R, BOARD_Y, BOARD_H, PANEL_Y, PANEL_H, INFO_H;
static ifont *f_badge;

/* ================================================================== */

struct savefile { int magic; Game g; int rot, best, played, shown; double cx, cy; char msg[160]; int zoom; };

static void save_all(void)
{
    static struct savefile s;
    FILE *f;
    s.magic = SAVE_MAGIC; s.g = G; s.rot = rot; s.best = best_score; s.played = games_played;
    s.shown = over_shown; s.cx = cam_x; s.cy = cam_y; memcpy(s.msg, last_msg, sizeof last_msg); s.zoom = zoom;
    if ((f = fopen(ui_save_path("landpartie.sav"), "wb")) != NULL) { fwrite(&s, sizeof s, 1, f); fclose(f); }
}

static int load_all(void)
{
    static struct savefile s;
    FILE *f = fopen(ui_save_path("landpartie.sav"), "rb");
    int ok = 0;
    if (!f) return 0;
    memset(&s, 0, sizeof s);
    s.zoom = 1;
    /* saves from before the zoom option are one int shorter */
    if (fread(&s, 1, sizeof s, f) >= sizeof s - sizeof(int) && s.magic == SAVE_MAGIC) {
        G = s.g; rot = s.rot; best_score = s.best; games_played = s.played; over_shown = s.shown;
        cam_x = s.cx; cam_y = s.cy; memcpy(last_msg, s.msg, sizeof last_msg);
        zoom = (s.zoom >= 0 && s.zoom <= 2) ? s.zoom : 1;
        ok = 1;
    }
    fclose(f);
    return ok;
}

/* ================================================================== */
/* geometry                                                            */
/* ================================================================== */

static void layout(void)
{
    static const int div[3] = { 15, 11, 8 };
    R = SW / div[zoom < 0 || zoom > 2 ? 1 : zoom];
    INFO_H = SH / 22;
    BOARD_Y = UI_TB + INFO_H;
    PANEL_H = SH / 5;
    PANEL_Y = SH - PANEL_H;
    BOARD_H = PANEL_Y - BOARD_Y;
    if (f_badge) CloseFont(f_badge);
    f_badge = OpenFont(DEFAULTFONTB, R / 2, 1);
}

static void world_of(int q, int r, double *x, double *y)
{
    *x = R * sqrt(3.0) * (q + r / 2.0);
    *y = R * 1.5 * r;
}

static void screen_of(int q, int r, int *sx, int *sy)
{
    double x, y;
    world_of(q, r, &x, &y);
    *sx = (int)floor(x - cam_x + SW / 2.0 + 0.5);
    *sy = (int)floor(y - cam_y + BOARD_Y + BOARD_H / 2.0 + 0.5);
}

static void axial_at(int sx, int sy, int *q, int *r)
{
    double x = sx - SW / 2.0 + cam_x, y = sy - BOARD_Y - BOARD_H / 2.0 + cam_y;
    double fq = (sqrt(3.0) / 3 * x - y / 3.0) / R, fr = (2.0 / 3 * y) / R, fs = -fq - fr;
    int rq = (int)floor(fq + 0.5), rr_ = (int)floor(fr + 0.5), rs = (int)floor(fs + 0.5);
    double dq = fabs(rq - fq), dr = fabs(rr_ - fr), ds = fabs(rs - fs);
    if (dq > dr && dq > ds) rq = -rr_ - rs;
    else if (dr > ds) rr_ = -rq - rs;
    *q = rq; *r = rr_;
}

static void corner(int cx, int cy, int rad, double deg, int *x, int *y)
{
    double a = deg * M_PI / 180.0;
    *x = cx + (int)floor(cos(a) * rad + 0.5);
    *y = cy + (int)floor(sin(a) * rad + 0.5);
}

/* ================================================================== */
/* drawing tiles                                                       */
/* ================================================================== */

static int terrain_fill(int t)
{
    switch (t) {
      case T_WALD: return 0x8C8C8C;
      case T_FELD: return 0xD4D4D4;
      case T_DORF: return 0xF0F0F0;
    }
    return WHITE;
}

static void sector_pattern(int t, int cx, int cy, int ax, int ay, int bx, int by, int rad)
{
    /* centroid-ish point of the sector */
    int mx = (cx + ax + bx) / 3, my = (cy + ay + by) / 3, s = rad / 6 + 2;
    mx = (mx * 2 + (ax + bx) / 2) / 3;
    my = (my * 2 + (ay + by) / 2) / 3;
    switch (t) {
      case T_WALD: {
        int k;
        for (k = -1; k <= 1; k += 2) {
            int x = mx + k * s * 6 / 10, y = my + (k < 0 ? -s / 3 : s / 3);
            int xs[3] = { x, x + s / 2, x - s / 2 }, ys[3] = { y - s * 7 / 10, y + s / 2, y + s / 2 };
            ui_fill_poly(xs, ys, 3, BLACK);
        }
        break;
      }
      case T_FELD: {
        double f;
        for (f = 0.45; f < 0.95; f += 0.22)
            DrawLine(cx + (int)((ax - cx) * f), cy + (int)((ay - cy) * f),
                     cx + (int)((bx - cx) * f), cy + (int)((by - cy) * f), UI_GREY_DARK);
        break;
      }
      case T_DORF: {
        int w = s, h = s * 7 / 10;
        FillArea(mx - w / 2, my - h / 2 + 2, w, h, WHITE);
        DrawRect(mx - w / 2, my - h / 2 + 2, w, h, BLACK);
        {
            int xs[3] = { mx - w / 2 - 2, mx + w / 2 + 2, mx }, ys[3] = { my - h / 2 + 2, my - h / 2 + 2, my - h / 2 - h * 7 / 10 };
            ui_fill_poly(xs, ys, 3, UI_GREY_DARK);
        }
        break;
      }
      case T_WIESE: {
        /* three grass tufts so meadow is clearly visible */
        int k, g = s / 2 + 2;
        for (k = -1; k <= 1; k++) {
            int x = mx + k * s * 8 / 10, y = my + (k == 0 ? -s / 3 : s / 4);
            ui_thick_line(x, y, x - g / 2, y - g, 2, UI_GREY_DARK);
            ui_thick_line(x, y, x, y - g - 2, 2, UI_GREY_DARK);
            ui_thick_line(x, y, x + g / 2, y - g, 2, UI_GREY_DARK);
        }
        break;
      }
    }
}

static void draw_tile(int cx, int cy, int rad, Tile t, int tile_index, int hand_quest_sector, int hand_target)
{
    int i, xs[6], ys[6], lines = 0;
    for (i = 0; i < 6; i++) {
        int ax, ay, bx, by, px[3], py[3], te = t.e[i];
        corner(cx, cy, rad, -60.0 * i - 30, &ax, &ay);
        corner(cx, cy, rad, -60.0 * i + 30, &bx, &by);
        px[0] = cx; py[0] = cy; px[1] = ax; py[1] = ay; px[2] = bx; py[2] = by;
        if (te == T_WASSER || te == T_BAHN) { te = T_WIESE; lines++; }
        ui_fill_poly(px, py, 3, terrain_fill(te));
        sector_pattern(te, cx, cy, ax, ay, bx, by, rad);
    }
    /* borders between different land sectors */
    for (i = 0; i < 6; i++) {
        int a = t.e[i], b = t.e[(i + 1) % 6], x, y;
        if (a != b && a != T_WASSER && a != T_BAHN && b != T_WASSER && b != T_BAHN) {
            corner(cx, cy, rad, -60.0 * i - 30 - 60 + 60, &x, &y);
            corner(cx, cy, rad, -60.0 * (i + 1) + 30, &x, &y);
            ui_thick_line(cx, cy, x, y, 2, UI_GREY_DARK);
        }
    }
    /* rivers and rails */
    if (lines) {
        for (i = 0; i < 6; i++) {
            int te = t.e[i], ex, ey;
            if (te != T_WASSER && te != T_BAHN) continue;
            corner(cx, cy, rad * 87 / 100, -60.0 * i, &ex, &ey);
            if (te == T_WASSER) {
                ui_thick_line(cx, cy, ex, ey, rad / 4 + 6, BLACK);
                ui_thick_line(cx, cy, ex, ey, rad / 4, 0x9A9A9A);
            } else {
                int k;
                for (k = 1; k <= 4; k++) {
                    double f = k / 5.0, px = cx + (ex - cx) * f, py = cy + (ey - cy) * f;
                    double nx = -(ey - cy), ny = ex - cx, l = sqrt(nx * nx + ny * ny);
                    nx = nx / l * rad / 8; ny = ny / l * rad / 8;
                    ui_thick_line(px - nx, py - ny, px + nx, py + ny, 3, BLACK);
                }
                ui_thick_line(cx, cy, ex, ey, 5, BLACK);
            }
        }
        for (i = 0; i < 6; i++) if (t.e[i] == T_WASSER) { ui_fill_circle(cx, cy, rad / 8 + 3, BLACK); ui_fill_circle(cx, cy, rad / 8, 0x9A9A9A); break; }
    }
    for (i = 0; i < 6; i++) corner(cx, cy, rad, -60.0 * i - 30, &xs[i], &ys[i]);
    for (i = 0; i < 6; i++)          /* strong outline so every hex is easy to see */
        ui_thick_line(xs[i], ys[i], xs[(i + 1) % 6], ys[(i + 1) % 6], rad / 22 + 3, BLACK);

    /* quest badges */
    {
        int k;
        for (k = 0; k < G.nquests + 1; k++) {
            int sector, target, done;
            char b[8];
            if (k < G.nquests) {
                if (tile_index == -1 || G.quest[k].tile != tile_index) continue;
                sector = G.quest[k].sector; target = G.quest[k].target; done = G.quest[k].done;
            } else {
                if (hand_quest_sector < 0) continue;
                sector = hand_quest_sector; target = hand_target; done = 0;
            }
            {
                int bx, by, br = rad / 4 + 2;
                corner(cx, cy, rad * 52 / 100, -60.0 * sector, &bx, &by);
                if (done) {
                    ui_fill_circle(bx, by, br, BLACK);
                    ui_thick_line(bx - br / 2, by, bx - br / 8, by + br / 2, 4, WHITE);
                    ui_thick_line(bx - br / 8, by + br / 2, bx + br / 2, by - br / 2, 4, WHITE);
                } else {
                    ui_fill_circle(bx, by, br, BLACK);
                    ui_fill_circle(bx, by, br - 3, WHITE);
                    snprintf(b, sizeof b, "%d", target);
                    SetFont(f_badge, BLACK);
                    DrawTextRect(bx - br, by - br, 2 * br, 2 * br, b, ALIGN_CENTER | VALIGN_MIDDLE);
                }
            }
        }
    }
}

static void dashed_hex(int cx, int cy, int rad, int strong)
{
    int i;
    for (i = 0; i < 6; i++) {
        int ax, ay, bx, by, k;
        corner(cx, cy, rad - 4, -60.0 * i - 30, &ax, &ay);
        corner(cx, cy, rad - 4, -60.0 * i + 30, &bx, &by);
        for (k = 0; k < 6; k += 2) {
            double f0 = k / 6.0, f1 = (k + 1) / 6.0;
            ui_thick_line(ax + (bx - ax) * f0, ay + (by - ay) * f0, ax + (bx - ax) * f1, ay + (by - ay) * f1,
                          strong ? 6 : 4, strong ? BLACK : UI_GREY_DARK);
        }
    }
}

/* ================================================================== */
/* screen                                                              */
/* ================================================================== */

static void hand_tile(Tile *t, int *qs)
{
    *t = lp_rotate(G.next, rot);
    *qs = G.next_quest_sector >= 0 ? (G.next_quest_sector + rot) % 6 : -1;
}

static void draw_board(void)
{
    int i, d, sx, sy;
    SetClip(0, BOARD_Y, SW, BOARD_H);
    FillArea(0, BOARD_Y, SW, BOARD_H, WHITE);
    for (i = 0; i < G.n; i++) {
        screen_of(G.q[i], G.r[i], &sx, &sy);
        if (sx < -R * 2 || sx > SW + R * 2 || sy < BOARD_Y - R * 2 || sy > PANEL_Y + R * 2) continue;
        draw_tile(sx, sy, R, G.t[i], i, -1, 0);
    }
    if (!lp_over(&G)) {
        for (i = 0; i < G.n; i++)
            for (d = 0; d < 6; d++) {
                int q = G.q[i] + DQ[d], r = G.r[i] + DR[d];
                if (lp_find(&G, q, r) >= 0) continue;
                if (has_preview && q == pq && r == pr) continue;
                if (!lp_any_rotation_legal(&G, q, r, G.next)) continue;
                screen_of(q, r, &sx, &sy);
                dashed_hex(sx, sy, R, 0);
            }
        if (has_preview) {
            Tile t;
            int qs;
            hand_tile(&t, &qs);
            screen_of(pq, pr, &sx, &sy);
            draw_tile(sx, sy, R, t, -1, qs, G.next_quest_target);
            dashed_hex(sx, sy, R + 6, 1);
            if (!lp_legal(&G, pq, pr, t)) {
                ui_thick_line(sx - R / 2, sy - R / 2, sx + R / 2, sy + R / 2, 8, BLACK);
                ui_thick_line(sx - R / 2, sy + R / 2, sx + R / 2, sy - R / 2, 8, BLACK);
            }
        }
    }
    SetClip(0, 0, SW, SH);
}

enum { BT_ROT, BT_PLACE, BT_N };
static int btx[BT_N], bty[BT_N], btw, bth;

static void draw_panel(void)
{
    char buf[96];
    int hx = UI_PAD + PANEL_H / 2, hy = PANEL_Y + PANEL_H / 2, hr = PANEL_H * 42 / 100;
    FillArea(0, PANEL_Y, SW, PANEL_H, WHITE);
    FillArea(0, PANEL_Y, SW, 3, BLACK);
    if (!lp_over(&G)) {
        Tile t;
        int qs;
        hand_tile(&t, &qs);
        draw_tile(hx, hy, hr, t, -1, qs, G.next_quest_target);
    }
    snprintf(buf, sizeof buf, "Stapel: %d\nPunkte: %d", lp_over(&G) ? 0 : G.stack + 1, G.score);
    SetFont(F_BOLD, BLACK);
    DrawTextRect(hx + hr + 30, PANEL_Y + 10, SW / 3, PANEL_H - 20, buf, ALIGN_LEFT | VALIGN_MIDDLE);
    btw = SW / 4 - 10;
    bth = PANEL_H / 2 - 24;
    btx[BT_ROT] = SW - UI_PAD - btw; bty[BT_ROT] = PANEL_Y + 16;
    btx[BT_PLACE] = SW - UI_PAD - btw; bty[BT_PLACE] = PANEL_Y + 16 + bth + 16;
    ui_button(btx[BT_ROT], bty[BT_ROT], btw, bth, "Drehen", F_BOLD, lp_over(&G) ? UI_DISABLED : UI_NORMAL);
    {
        Tile t;
        int qs, ok;
        hand_tile(&t, &qs);
        ok = has_preview && !lp_over(&G) && lp_legal(&G, pq, pr, t);
        ui_button(btx[BT_PLACE], bty[BT_PLACE], btw, bth, "Legen", F_BOLD, ok ? UI_PRIMARY : UI_DISABLED);
    }
}

static void draw_info(void)
{
    FillArea(0, UI_TB, SW, INFO_H, WHITE);
    SetFont(F_TEXT, BLACK);
    DrawTextRect(UI_PAD, UI_TB, SW - 2 * UI_PAD, INFO_H,
                 last_msg[0] ? last_msg : "Tippe auf ein gestricheltes Feld. Nochmal tippen dreht das Pl\xC3\xA4ttchen.",
                 ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
    FillArea(0, UI_TB + INFO_H - 1, SW, 1, UI_GREY);
}

static int legend_open;

static void show_legend(void)
{
    static const struct { const char *name; const char *text; int kind; } rows[] = {
        { "Wiese", "freie Fl\xC3\xA4" "che, passt nur an Wiese", 0 },
        { "Wald", "dunkel mit B\xC3\xA4umen", 1 },
        { "Feld", "hellgrau mit Furchen", 2 },
        { "Dorf", "kleine H\xC3\xA4user", 3 },
        { "Fluss", "muss durchgehend verbunden sein", 4 },
        { "Schiene", "muss durchgehend verbunden sein", 5 },
        { "Aufgabe", "Gebiet soll so viele Pl\xC3\xA4ttchen gro\xC3\x9F werden", 6 },
        { "Erf\xC3\xBCllt", "Aufgabe geschafft", 7 },
    };
    int i, rowh = (SH - UI_TB - 20) / 8, rad = rowh * 44 / 100, y = UI_TB + 10;
    legend_open = 1;
    ClearScreen();
    ui_header("Legende", "Zur\xC3\xBC" "ck", NULL);
    for (i = 0; i < 8; i++, y += rowh) {
        Tile t;
        int k, cx = UI_PAD + rad + 10, cy = y + rowh / 2;
        int saved_nq = G.nquests;
        Quest saved_q = G.quest[0];
        for (k = 0; k < 6; k++) t.e[k] = rows[i].kind <= 3 ? rows[i].kind : T_WIESE;
        if (rows[i].kind == 4 || rows[i].kind == 5) { t.e[0] = t.e[3] = rows[i].kind; t.e[1] = t.e[2] = T_WALD; }
        if (rows[i].kind >= 6) { t.e[0] = t.e[1] = t.e[2] = T_WALD; t.e[3] = t.e[4] = t.e[5] = T_FELD; }
        if (rows[i].kind == 7) {           /* show a finished quest badge */
            G.nquests = 1;
            G.quest[0].tile = -2; G.quest[0].sector = 1; G.quest[0].target = 6; G.quest[0].done = 1;
            draw_tile(cx, cy, rad, t, -2, -1, 0);
            G.nquests = saved_nq; G.quest[0] = saved_q;
        } else {
            draw_tile(cx, cy, rad, t, -1, rows[i].kind == 6 ? 1 : -1, 6);
        }
        SetFont(F_BOLD, BLACK);
        DrawTextRect(cx + rad + 30, y, SW - cx - rad - 30 - UI_PAD, rowh / 2, (char *)rows[i].name, ALIGN_LEFT | VALIGN_BOTTOM);
        SetFont(F_TEXT, UI_GREY_DARK);
        DrawTextRect(cx + rad + 30, y + rowh / 2, SW - cx - rad - 30 - UI_PAD, rowh / 2, (char *)rows[i].text, ALIGN_LEFT | VALIGN_TOP);
    }
    FullUpdate();
}

static void draw_all(int full)
{
    ClearScreen();
    {
        static const char *const zl[3] = { "Zoom 1/3", "Zoom 2/3", "Zoom 3/3" };
        ui_header("Landpartie", zl[zoom], "Legende");
    }
    draw_info();
    draw_board();
    draw_panel();
    if (full || ++moves_since_full >= 10) { moves_since_full = 0; FullUpdate(); }
    else PartialUpdate(0, 0, SW, SH);
}

/* ================================================================== */
/* game flow                                                           */
/* ================================================================== */

static void center_view(void)
{
    double sx = 0, sy = 0, x, y;
    int i;
    for (i = 0; i < G.n; i++) { world_of(G.q[i], G.r[i], &x, &y); sx += x; sy += y; }
    cam_x = sx / G.n;
    cam_y = sy / G.n;
}

static void new_game(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    lp_new(&G, (unsigned)(tv.tv_sec * 2654435761u ^ tv.tv_usec));
    rot = 0; has_preview = 0; over_shown = 0;
    games_played++;
    snprintf(last_msg, sizeof last_msg, "Neues Spiel: 41 Pl\xC3\xA4ttchen im Stapel.");
    center_view();
    save_all();
    draw_all(1);
}

static void check_over(void)
{
    char buf[200];
    while (!lp_over(&G) && !lp_has_legal_move(&G)) {
        lp_discard(&G);
        snprintf(last_msg, sizeof last_msg, "Ein Pl\xC3\xA4ttchen passte nirgends und wurde abgelegt.");
    }
    if (lp_over(&G) && !over_shown) {
        over_shown = 1;
        if (G.score > best_score) best_score = G.score;
        save_all();
        snprintf(buf, sizeof buf, "Der Stapel ist leer.\n\nPunkte: %d\nGelegte Pl\xC3\xA4ttchen: %d\n"
                 "Perfekte Pl\xC3\xA4ttchen: %d\nErf\xC3\xBCllte Aufgaben: %d\n\nRekord: %d",
                 G.score, G.placed_count, G.perfect_count, G.quests_done, best_score);
        ui_info("Spielende", buf);
    }
}

static int next_legal_rotation(int from)
{
    int k;
    for (k = 1; k <= 6; k++) {
        int r2 = (from + k) % 6;
        if (!has_preview || lp_legal(&G, pq, pr, lp_rotate(G.next, r2))) return r2;
    }
    return from;
}

static void place_now(void)
{
    Tile t;
    int qs;
    hand_tile(&t, &qs);
    if (!has_preview || !lp_legal(&G, pq, pr, t)) return;
    if (lp_place(&G, pq, pr, rot)) {
        char extra[96] = "";
        if (G.last_perfect) strcat(extra, "  \xC2\xB7  Perfekt! +1 Pl\xC3\xA4ttchen");
        if (G.last_quests) strcat(extra, "  \xC2\xB7  Aufgabe erf\xC3\xBCllt! +4 Pl\xC3\xA4ttchen");
        snprintf(last_msg, sizeof last_msg, "+%d Punkte (%d passende Kanten)%s", G.last_points, G.last_matches, extra);
        has_preview = 0;
        rot = 0;
        check_over();
        save_all();
        draw_all(0);
    }
}

static void board_tap(int x, int y)
{
    int q, r;
    axial_at(x, y, &q, &r);
    if (lp_over(&G)) return;
    if (has_preview && q == pq && r == pr) {
        rot = next_legal_rotation(rot);
    } else if (lp_find(&G, q, r) < 0 && lp_any_rotation_legal(&G, q, r, G.next)) {
        pq = q; pr = r; has_preview = 1;
        if (!lp_legal(&G, pq, pr, lp_rotate(G.next, rot))) rot = next_legal_rotation(rot);
    } else return;
    save_all();
    draw_board();
    draw_panel();
    PartialUpdate(0, BOARD_Y, SW, SH - BOARD_Y);
}

/* ================================================================== */
/* menu + events                                                       */
/* ================================================================== */

static const char rules_text[] =
    "Lege Sechseck-Pl\xC3\xA4ttchen an deine Landschaft. Jede Kante, die zur Nachbarkante passt, "
    "bringt 10 Punkte.\n\n"
    "Fl\xC3\xBC" "sse (grau) und Schienen (schwarz mit Schwellen) m\xC3\xBCssen durchgehend verbunden sein.\n\n"
    "Passt ein Pl\xC3\xA4ttchen an mindestens drei Seiten perfekt, gibt es 20 Punkte extra und ein Pl\xC3\xA4ttchen mehr.\n\n"
    "Aufgaben: Eine Zahl auf Wald, Feld oder Dorf bedeutet, dass dieses Gebiet so viele Pl\xC3\xA4ttchen gro\xC3\x9F "
    "werden soll. Geschafft gibt es Bonuspunkte und 4 neue Pl\xC3\xA4ttchen.\n\n"
    "Bedienung: gestricheltes Feld antippen, nochmal tippen oder \"Drehen\" dreht, \"Legen\" legt. "
    "Die Karte l\xC3\xA4sst sich durch Wischen verschieben. \"Zoom\" schaltet zwischen drei Gr\xC3\xB6\xC3\x9F" "en um, "
    "Men\xC3\xBC > Karte zentrieren holt die Landschaft zur\xC3\xBC" "ck in die Mitte.\n\n"
    "Das Spiel endet, wenn der Stapel leer ist.";

enum { M_CENTER = 1 };

static void menu_cb(int id)
{
    char buf[200];
    switch (id) {
      case M_CENTER: center_view(); save_all(); draw_all(0); break;
      case UI_M_NEW: new_game(); break;
      case UI_M_RULES: ui_info("Spielregeln", rules_text); break;
      case UI_M_STATS:
        snprintf(buf, sizeof buf, "Gespielte Partien: %d\nRekord: %d Punkte\n\nAktuelle Partie: %d Punkte, %d Pl\xC3\xA4ttchen gelegt",
                 games_played, best_score, G.score, G.placed_count);
        ui_info("Statistik", buf);
        break;
      case UI_M_QUIT: save_all(); CloseApp(); break;
    }
}

static const UiMenuItem center_item[1] = { { M_CENTER, "Karte zentrieren", 1 } };
static int down_x, down_y;

static int handler(int type, int par1, int par2)
{
    switch (type) {
      case EVT_INIT:
        ui_init();
        if (!load_all()) {
            struct timeval tv;
            gettimeofday(&tv, NULL);
            lp_new(&G, (unsigned)(tv.tv_sec ^ tv.tv_usec));
            games_played = 1;
        }
        layout();
        center_view();          /* tile size may have changed since the save */
        return 1;
      case EVT_SHOW:
      case EVT_FOREGROUND:
        draw_all(1);
        return 1;
      case EVT_POINTERDOWN:
        down_x = par1; down_y = par2;
        return 1;
      case EVT_POINTERUP: {
        int h = ui_header_hit(par1, par2), dx = par1 - down_x, dy = par2 - down_y;
        if (legend_open) {
            legend_open = 0;
            if (h == UI_HIT_MENU) ui_menu("Landpartie", center_item, 1, UI_STD_ALL, NULL, menu_cb);
            else draw_all(1);
            return 1;
        }
        if (h == UI_HIT_MENU) { ui_menu("Landpartie", center_item, 1, UI_STD_ALL, NULL, menu_cb); return 1; }
        if (h == UI_HIT_A1) {               /* cycle zoom, keep the same spot in view */
            int oldR = R;
            zoom = (zoom + 1) % 3;
            layout();
            cam_x = cam_x * R / oldR;
            cam_y = cam_y * R / oldR;
            save_all();
            draw_all(1);
            return 1;
        }
        if (h == UI_HIT_A2) { show_legend(); return 1; }
        if (h != UI_HIT_NONE) return 1;
        if (down_y >= BOARD_Y && down_y < PANEL_Y && (abs(dx) > 30 || abs(dy) > 30)) {
            cam_x -= dx; cam_y -= dy;            /* pan the map */
            save_all();
            draw_board();
            PartialUpdate(0, BOARD_Y, SW, BOARD_H);
            return 1;
        }
        if (par2 >= PANEL_Y) {
            if (ui_inside(par1, par2, btx[BT_ROT], bty[BT_ROT], btw, bth) && !lp_over(&G)) {
                rot = has_preview ? next_legal_rotation(rot) : (rot + 1) % 6;
                save_all();
                draw_board(); draw_panel();
                PartialUpdate(0, BOARD_Y, SW, SH - BOARD_Y);
            } else if (ui_inside(par1, par2, btx[BT_PLACE], bty[BT_PLACE], btw, bth)) {
                place_now();
            }
            return 1;
        }
        if (par2 >= BOARD_Y) board_tap(par1, par2);
        return 1;
      }
      case EVT_KEYPRESS:
        if (par1 == IV_KEY_BACK || par1 == IV_KEY_HOME) { save_all(); CloseApp(); return 1; }
        if (par1 == IV_KEY_MENU) { ui_menu("Landpartie", center_item, 1, UI_STD_ALL, NULL, menu_cb); return 1; }
        if (par1 == IV_KEY_NEXT) { place_now(); return 1; }
        if (par1 == IV_KEY_PREV && !lp_over(&G)) {
            rot = has_preview ? next_legal_rotation(rot) : (rot + 1) % 6;
            draw_board(); draw_panel(); PartialUpdate(0, BOARD_Y, SW, SH - BOARD_Y);
            return 1;
        }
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
