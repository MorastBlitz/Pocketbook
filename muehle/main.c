/*
 * Mühle for PocketBook - you (white) against the computer (black).
 */
#include <inkview.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

#include "ui.h"
#include "logic.h"

#define SAVE_MAGIC 0x4d554831   /* "MUH1" */
#define MAXHIST 200

static Pos P;
static Pos hist[MAXHIST];
static int nhist;
static int level = 1, computer_starts;
static int sel = -1;                 /* selected own stone */
static int pending_to = -1, pending_from = -1;   /* move waiting for a removal choice */
static Pos before_preview;
static int last_from = -1, last_to = -1, last_removed = -1;
static int result_shown;
static int stats[3][3];              /* [level][won, lost, draw] */
static unsigned rng;

static const char *const level_names[3] = { "Leicht", "Mittel", "Schwer" };

/* geometry */
static int BX0, BY0, BL, STEP, STONE_R, INFO_Y;

/* ================================================================== */

struct savefile { int magic; Pos p; Pos hist[MAXHIST]; int nhist, level, cstarts, lf, lt, lr, shown; int stats[3][3]; };

static void save_all(void)
{
    static struct savefile s;
    FILE *f;
    s.magic = SAVE_MAGIC; s.p = P; memcpy(s.hist, hist, sizeof hist); s.nhist = nhist;
    s.level = level; s.cstarts = computer_starts; s.lf = last_from; s.lt = last_to; s.lr = last_removed;
    s.shown = result_shown; memcpy(s.stats, stats, sizeof stats);
    if ((f = fopen(ui_save_path("muehle.sav"), "wb")) != NULL) { fwrite(&s, sizeof s, 1, f); fclose(f); }
}

static int load_all(void)
{
    static struct savefile s;
    FILE *f = fopen(ui_save_path("muehle.sav"), "rb");
    int ok = 0;
    if (!f) return 0;
    if (fread(&s, sizeof s, 1, f) == 1 && s.magic == SAVE_MAGIC) {
        P = s.p; memcpy(hist, s.hist, sizeof hist); nhist = s.nhist; level = s.level;
        computer_starts = s.cstarts; last_from = s.lf; last_to = s.lt; last_removed = s.lr;
        result_shown = s.shown; memcpy(stats, s.stats, sizeof stats);
        ok = 1;
    }
    fclose(f);
    return ok;
}

/* ================================================================== */
/* geometry and drawing                                                */
/* ================================================================== */

static void layout(void)
{
    int avail_h;
    INFO_Y = UI_TB;
    avail_h = SH - UI_TB - SH / 6;
    BL = SW - 4 * UI_PAD;
    if (BL > avail_h - 40) BL = avail_h - 40;
    STEP = BL / 6;
    BX0 = SW / 2 - BL / 2;
    BY0 = UI_TB + SH / 6 + (avail_h - BL) / 2;
    STONE_R = STEP * 36 / 100;
}

static void point_xy(int pt, int *x, int *y)
{
    static const int fx[8] = { 0, 1, 2, 2, 2, 1, 0, 0 }, fy[8] = { 0, 0, 0, 1, 2, 2, 2, 1 };
    int ring = pt / 8, i = pt % 8, off = ring * STEP, side = BL - 2 * off;
    *x = BX0 + off + fx[i] * side / 2;
    *y = BY0 + off + fy[i] * side / 2;
}

static int human_removing(void) { return pending_to >= 0; }

static void draw_stone(int x, int y, int player, int highlight)
{
    if (highlight) ui_ring(x, y, STONE_R + 12, 5, BLACK);
    if (player == WHITE_P) {
        ui_fill_circle(x, y, STONE_R, BLACK);
        ui_fill_circle(x, y, STONE_R - 6, WHITE);
        ui_ring(x, y, STONE_R / 2, 3, UI_GREY);
    } else {
        ui_fill_circle(x, y, STONE_R, BLACK);
        ui_ring(x, y, STONE_R / 2, 3, UI_GREY_DARK);
    }
}

static void draw_board(void)
{
    int r, i, x, y;
    FillArea(0, BY0 - STONE_R - 20, SW, BL + 2 * STONE_R + 40, WHITE);
    for (r = 0; r < 3; r++) {
        int off = r * STEP;
        ui_thick_rect(BX0 + off - 3, BY0 + off - 3, BL - 2 * off + 6, BL - 2 * off + 6, 6, BLACK);
    }
    FillArea(BX0 + BL / 2 - 3, BY0, 6, 2 * STEP, BLACK);
    FillArea(BX0 + BL / 2 - 3, BY0 + BL - 2 * STEP, 6, 2 * STEP, BLACK);
    FillArea(BX0, BY0 + BL / 2 - 3, 2 * STEP, 6, BLACK);
    FillArea(BX0 + BL - 2 * STEP, BY0 + BL / 2 - 3, 2 * STEP, 6, BLACK);
    for (i = 0; i < NPOINTS; i++) {
        point_xy(i, &x, &y);
        if (P.board[i]) {
            int hl = (i == sel) || (i == last_to && P.board[i] == BLACK_P);
            draw_stone(x, y, P.board[i], hl);
            if (human_removing() && can_remove(&P, i)) {     /* removable: cross */
                ui_thick_line(x - STONE_R / 2, y - STONE_R / 2, x + STONE_R / 2, y + STONE_R / 2, 6, WHITE);
                ui_thick_line(x - STONE_R / 2, y + STONE_R / 2, x + STONE_R / 2, y - STONE_R / 2, 6, WHITE);
            }
        } else {
            ui_fill_circle(x, y, STEP / 9, BLACK);
            if (i == last_from || i == last_removed) {   /* where the computer moved from / took */
                ui_ring(x, y, STONE_R, 3, UI_GREY);
                if (i == last_removed) {
                    ui_thick_line(x - STONE_R / 2, y - STONE_R / 2, x + STONE_R / 2, y + STONE_R / 2, 4, UI_GREY);
                    ui_thick_line(x - STONE_R / 2, y + STONE_R / 2, x + STONE_R / 2, y - STONE_R / 2, 4, UI_GREY);
                }
            }
        }
    }
}

static void hand_row(int y, int player, const char *who)
{
    char buf[96];
    int i, n = P.in_hand[player], r = SH / 70;
    SetFont(F_BOLD, BLACK);
    snprintf(buf, sizeof buf, "%s", who);
    DrawTextRect(UI_PAD, y, SW / 3, SH / 24, buf, ALIGN_LEFT | VALIGN_MIDDLE);
    for (i = 0; i < n; i++) {
        int cx = SW / 3 + i * (2 * r + 10) + r, cy = y + SH / 48;
        if (player == WHITE_P) { ui_fill_circle(cx, cy, r, BLACK); ui_fill_circle(cx, cy, r - 3, WHITE); }
        else ui_fill_circle(cx, cy, r, BLACK);
    }
    snprintf(buf, sizeof buf, "%d auf dem Brett", P.on_board[player]);
    SetFont(F_TEXT, UI_GREY_DARK);
    DrawTextRect(SW - UI_PAD - SW / 4, y, SW / 4, SH / 24, buf, ALIGN_RIGHT | VALIGN_MIDDLE);
}

static const char *status_text(void)
{
    int r = game_over(&P);
    if (r == WHITE_P) return "Gewonnen! Der Computer kann nicht mehr ziehen oder hat zu wenige Steine.";
    if (r == BLACK_P) return "Verloren. Der Computer hat gewonnen.";
    if (r == 3) return "Unentschieden: 50 Z\xC3\xBC" "ge ohne geschlagenen Stein.";
    if (human_removing()) return "M\xC3\xBC" "hle! Tippe einen schwarzen Stein mit Kreuz an, um ihn zu entfernen.";
    if (P.turn != WHITE_P) return "Der Computer ist am Zug \xE2\x80\xA6";
    if (P.in_hand[WHITE_P] > 0) return "Du bist dran: Tippe auf einen freien Punkt, um einen Stein zu setzen.";
    if (flying(&P, WHITE_P)) return "Du hast nur noch 3 Steine und darfst springen: Stein w\xC3\xA4hlen, dann beliebigen freien Punkt.";
    if (sel >= 0) return "Tippe auf einen freien Nachbarpunkt.";
    return "Du bist dran: Tippe einen deiner Steine an und dann das Ziel.";
}

static void draw_info(void)
{
    int y = INFO_Y + 10, h = SH / 6 - 20;
    FillArea(0, INFO_Y, SW, SH / 6, WHITE);
    hand_row(y, WHITE_P, "Du (wei\xC3\x9F)");
    hand_row(y + SH / 22, BLACK_P, "Computer");
    SetFont(F_TEXT, BLACK);
    DrawTextRect(UI_PAD, y + 2 * SH / 22, SW - 2 * UI_PAD, h - 2 * SH / 22, (char *)status_text(),
                 ALIGN_LEFT | VALIGN_MIDDLE);
    FillArea(0, INFO_Y + SH / 6 - 2, SW, 2, UI_GREY);
}

static void draw_all(int full)
{
    char title[64];
    ClearScreen();
    snprintf(title, sizeof title, "M\xC3\xBC" "hle \xC2\xB7 %s", level_names[level]);
    ui_header_set_disabled(0, nhist == 0);
    ui_header(title, NULL, "R\xC3\xBC" "ckg\xC3\xA4" "ngig");
    draw_info();
    draw_board();
    if (full) FullUpdate(); else PartialUpdate(0, 0, SW, SH);
}

/* ================================================================== */
/* flow                                                                */
/* ================================================================== */

static void check_end(void)
{
    int r = game_over(&P);
    if (!r || result_shown) return;
    result_shown = 1;
    stats[level][r == WHITE_P ? 0 : r == BLACK_P ? 1 : 2]++;
    save_all();
    ui_info(r == WHITE_P ? "Gewonnen!" : r == BLACK_P ? "Verloren" : "Unentschieden", status_text());
}

static void computer_turn(void)
{
    Move m;
    if (game_over(&P) || P.turn != BLACK_P) return;
    ShowHourglass();
    m = ai_move(&P, level, &rng);
    HideHourglass();
    make_move(&P, &m);
    last_from = m.from; last_to = m.to; last_removed = m.remove;
    save_all();
    draw_all(0);
    check_end();
}

static void human_move(int from, int to, int remove)
{
    Move m;
    m.from = (signed char)from; m.to = (signed char)to; m.remove = (signed char)remove;
    if (nhist == MAXHIST) { memmove(hist, hist + 1, sizeof(Pos) * (MAXHIST - 1)); nhist--; }
    hist[nhist++] = P;
    make_move(&P, &m);
    sel = -1; pending_to = pending_from = -1;
    last_from = last_to = last_removed = -1;
    save_all();
    draw_all(0);
    if (game_over(&P)) { check_end(); return; }
    computer_turn();
}

static void try_human(int from, int to)
{
    if (forms_mill(&P, from, to, WHITE_P)) {
        /* is there anything to remove at all? */
        Pos t = P;
        int i, any = 0;
        if (from >= 0) t.board[from] = EMPTY;
        t.board[to] = WHITE_P;
        for (i = 0; i < NPOINTS; i++) if (can_remove(&t, i)) any = 1;
        if (any) {
            pending_from = from; pending_to = to;
            /* show the stone already on its new place while choosing */
            before_preview = P;
            P = t;
            if (from < 0) { P.in_hand[WHITE_P]--; P.on_board[WHITE_P]++; }
            sel = -1;
            draw_all(0);
            return;
        }
    }
    human_move(from, to, -1);
}

static int point_at(int px, int py)
{
    int i, x, y, best = -1, bd = STEP * STEP / 4;
    for (i = 0; i < NPOINTS; i++) {
        int d;
        point_xy(i, &x, &y);
        d = (px - x) * (px - x) + (py - y) * (py - y);
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}

static int is_neighbour(int a, int b)
{
    int k;
    for (k = 0; k < 4 && adj[a][k] >= 0; k++) if (adj[a][k] == b) return 1;
    return 0;
}

static void board_tap(int px, int py)
{
    int pt = point_at(px, py);
    if (pt < 0 || game_over(&P) || P.turn != WHITE_P) return;
    if (human_removing()) {
        if (can_remove(&P, pt)) {
            int from = pending_from, to = pending_to;
            P = before_preview;
            pending_from = pending_to = -1;
            human_move(from, to, pt);
        }
        return;
    }
    if (P.in_hand[WHITE_P] > 0) {
        if (!P.board[pt]) try_human(-1, pt);
        return;
    }
    if (P.board[pt] == WHITE_P) {
        sel = (sel == pt) ? -1 : pt;
        draw_all(0);
        return;
    }
    if (!P.board[pt] && sel >= 0 && (flying(&P, WHITE_P) || is_neighbour(sel, pt))) {
        try_human(sel, pt);
        return;
    }
}

static void new_game(void)
{
    pos_init(&P);
    nhist = 0;
    sel = pending_from = pending_to = -1;
    last_from = last_to = last_removed = -1;
    result_shown = 0;
    if (computer_starts) P.turn = BLACK_P;
    save_all();
    draw_all(1);
    if (computer_starts) computer_turn();
}

static void undo(void)
{
    if (human_removing()) { P = before_preview; pending_from = pending_to = -1; draw_all(0); return; }
    if (nhist == 0) return;
    P = hist[--nhist];
    sel = -1;
    last_from = last_to = last_removed = -1;
    result_shown = 0;
    save_all();
    draw_all(0);
}

/* ================================================================== */
/* menu + events                                                       */
/* ================================================================== */

enum { M_L0 = 1, M_L1, M_L2, M_START };

static const char rules_text[] =
    "Jeder hat 9 Steine. Zuerst setzt ihr abwechselnd eure Steine auf freie Punkte. "
    "Danach zieht ihr sie entlang der Linien auf freie Nachbarpunkte.\n\n"
    "Drei eigene Steine in einer Linie sind eine M\xC3\xBC" "hle: dann darfst du einen gegnerischen Stein "
    "entfernen (aber keinen aus einer M\xC3\xBC" "hle, solange es andere gibt).\n\n"
    "Wer nur noch 3 Steine hat, darf springen. Wer weniger als 3 Steine hat oder nicht mehr ziehen kann, verliert.\n\n"
    "Du spielst Wei\xC3\x9F. Der letzte Zug des Computers ist umrandet.";

static void menu_cb(int id)
{
    char buf[300];
    int l;
    switch (id) {
      case M_L0: case M_L1: case M_L2:
        level = id - M_L0;
        new_game();
        break;
      case M_START:
        computer_starts = !computer_starts;
        new_game();
        break;
      case UI_M_NEW: new_game(); break;
      case UI_M_RULES: ui_info("Spielregeln", rules_text); break;
      case UI_M_STATS:
        buf[0] = 0;
        for (l = 0; l < 3; l++) {
            char line[96];
            snprintf(line, sizeof line, "%s: %d gewonnen, %d verloren, %d unentschieden\n",
                     level_names[l], stats[l][0], stats[l][1], stats[l][2]);
            strcat(buf, line);
        }
        ui_info("Statistik", buf);
        break;
      case UI_M_QUIT: save_all(); CloseApp(); break;
    }
}

static void open_menu(void)
{
    UiMenuItem items[4] = {
        { M_L0, level == 0 ? "\xE2\x9C\x93 Neues Spiel: Leicht" : "Neues Spiel: Leicht", 1 },
        { M_L1, level == 1 ? "\xE2\x9C\x93 Neues Spiel: Mittel" : "Neues Spiel: Mittel", 1 },
        { M_L2, level == 2 ? "\xE2\x9C\x93 Neues Spiel: Schwer" : "Neues Spiel: Schwer", 1 },
        { M_START, computer_starts ? "\xE2\x9C\x93 Computer beginnt" : "Computer beginnt", 1 },
    };
    ui_menu("M\xC3\xBC" "hle", items, 4, UI_STD_ALL, NULL, menu_cb);
}

static int handler(int type, int par1, int par2)
{
    switch (type) {
      case EVT_INIT: {
        struct timeval tv;
        ui_init();
        layout();
        gettimeofday(&tv, NULL);
        rng = (unsigned)(tv.tv_sec ^ tv.tv_usec ^ 0x5bd1e995);
        if (!load_all()) pos_init(&P);
        return 1;
      }
      case EVT_SHOW:
      case EVT_FOREGROUND:
        draw_all(1);
        if (P.turn == BLACK_P && !game_over(&P)) computer_turn();
        return 1;
      case EVT_POINTERUP: {
        int h = ui_header_hit(par1, par2);
        if (h == UI_HIT_MENU) open_menu();
        else if (h == UI_HIT_A2) undo();
        else if (h == UI_HIT_NONE) board_tap(par1, par2);
        return 1;
      }
      case EVT_KEYPRESS:
        if (par1 == IV_KEY_BACK || par1 == IV_KEY_HOME) { save_all(); CloseApp(); return 1; }
        if (par1 == IV_KEY_MENU) { open_menu(); return 1; }
        if (par1 == IV_KEY_PREV) { undo(); return 1; }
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
