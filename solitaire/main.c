/*
 * Solitär (Klondike) for PocketBook, InkView front end.
 *
 * Tap a card to select it, tap a destination to move it there.
 * Tapping the selected card again moves it to the best place
 * automatically. Tap the stock to draw.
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

#define SAVE_DIR  "/mnt/ext1/system/state"
#define SAVE_FILE SAVE_DIR "/solitaire.sav"
#define SAVE_MAGIC 0x534f4c32  /* "SOL2" */
#define MAX_UNDO 300

static Game G;
static Game undo_stack[MAX_UNDO];
static int nundo;
static Pos sel;                       /* sel.type == P_NONE: nothing selected */
static int draw3_pref;
static int stat_played, stat_won, won_counted;
static int moves_since_full;

/* layout */
static int TB, GAP, CW, CH, ROW1, ROW2;
static ifont *f_ui, *f_rank, *f_big;



/* ---------------------------------------------------------------- */
/* persistence                                                       */
/* ---------------------------------------------------------------- */

struct savefile {
    int magic;
    Game g;
    int draw3_pref, played, won, won_counted;
};

static void save_game(void)
{
    struct savefile s;
    FILE *f;
    mkdir(SAVE_DIR, 0755);
    s.magic = SAVE_MAGIC;
    s.g = G;
    s.draw3_pref = draw3_pref;
    s.played = stat_played;
    s.won = stat_won;
    s.won_counted = won_counted;
    if ((f = fopen(SAVE_FILE, "wb")) != NULL) {
        fwrite(&s, sizeof s, 1, f);
        fclose(f);
    }
}

static int load_game(void)
{
    struct savefile s;
    FILE *f = fopen(SAVE_FILE, "rb");
    int ok = 0;
    if (!f) return 0;
    if (fread(&s, sizeof s, 1, f) == 1 && s.magic == SAVE_MAGIC) {
        G = s.g;
        draw3_pref = s.draw3_pref;
        stat_played = s.played;
        stat_won = s.won;
        won_counted = s.won_counted;
        ok = 1;
    }
    fclose(f);
    return ok;
}

/* ---------------------------------------------------------------- */
/* primitive drawing                                                 */
/* ---------------------------------------------------------------- */

static void fill_circle(int cx, int cy, int r, int c)
{
    int y;
    for (y = -r; y <= r; y++) {
        int hw = (int)floor(sqrt((double)r * r - (double)y * y) + 0.5);
        FillArea(cx - hw, cy + y, 2 * hw + 1, 1, c);
    }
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

static void tri(int x0, int y0, int x1, int y1, int x2, int y2, int c)
{
    int xs[3] = { x0, x1, x2 }, ys[3] = { y0, y1, y2 };
    fill_poly(xs, ys, 3, c);
}

/* solid suit symbol of overall size s centred at (cx, cy) */
static void suit_shape(int suit, int cx, int cy, int s, int c)
{
    int r = s / 4;
    switch (suit) {
      case 0: /* spade */
        tri(cx, cy - s / 2, cx - s / 2, cy + s / 10, cx + s / 2, cy + s / 10, c);
        fill_circle(cx - r, cy + s / 10, r, c);
        fill_circle(cx + r, cy + s / 10, r, c);
        tri(cx, cy, cx - s / 5, cy + s / 2, cx + s / 5, cy + s / 2, c);
        break;
      case 1: /* heart */
        fill_circle(cx - r, cy - s / 8, r, c);
        fill_circle(cx + r, cy - s / 8, r, c);
        tri(cx - s / 2 + 1, cy - s / 16, cx + s / 2 - 1, cy - s / 16, cx, cy + s / 2, c);
        break;
      case 2: { /* diamond */
        int xs[4] = { cx, cx + (s * 2) / 5, cx, cx - (s * 2) / 5 };
        int ys[4] = { cy - s / 2, cy, cy + s / 2, cy };
        fill_poly(xs, ys, 4, c);
        break;
      }
      case 3: /* club */
        r = (s * 2) / 9;
        fill_circle(cx, cy - s / 4, r, c);
        fill_circle(cx - s / 4, cy + s / 12, r, c);
        fill_circle(cx + s / 4, cy + s / 12, r, c);
        fill_circle(cx, cy, r / 2, c);
        tri(cx, cy, cx - s / 5, cy + s / 2, cx + s / 5, cy + s / 2, c);
        break;
    }
}

/* black suits solid, red suits drawn as outlines so they are easy to
 * tell apart on a grey-scale screen */
static void draw_suit(int suit, int cx, int cy, int s, int bg)
{
    suit_shape(suit, cx, cy, s, BLACK);
    if (suit == 1 || suit == 2) {
        int t = s / 7 > 2 ? s / 7 : 2;
        suit_shape(suit, cx, cy + (suit == 1 ? t / 3 : 0), s - 2 * t, bg);
    }
}

static const char *rank_str(int r)
{
    static const char *const names[13] = {
        "A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "B", "D", "K"
    };
    return names[r];
}

static void card_outline(int x, int y, int w, int h, int c)
{
    DrawRectRound(x, y, w, h, c, CW / 12);
}

static void draw_card(int x, int y, int card, int faceup, int selected)
{
    int inner = selected ? 0xD0D0D0 : WHITE;
    if (!faceup) {
        int i;
        FillArea(x + 2, y + 2, CW - 4, CH - 4, WHITE);
        FillArea(x + 7, y + 7, CW - 14, CH - 14, 0x606060);
        SetClip(x + 7, y + 7, CW - 14, CH - 14);
        for (i = -CH; i < CW; i += 12)
            DrawLine(x + 7 + i, y + 7, x + 7 + i + CH, y + 7 + CH, 0xB0B0B0);
        SetClip(0, 0, SW, SH);
        card_outline(x, y, CW, CH, BLACK);
        return;
    }
    FillArea(x + 2, y + 2, CW - 4, CH - 4, inner);
    card_outline(x, y, CW, CH, BLACK);
    if (selected) {
        card_outline(x + 1, y + 1, CW - 2, CH - 2, BLACK);
        card_outline(x + 2, y + 2, CW - 4, CH - 4, BLACK);
        card_outline(x + 3, y + 3, CW - 6, CH - 6, BLACK);
    }
    /* corner index: rank and a small suit, readable when overlapped */
    SetFont(f_rank, BLACK);
    DrawString(x + CW / 14, y + CH / 40, rank_str(RANK(card)));
    draw_suit(SUIT(card), x + CW - CW / 5, y + CH / 10, CW / 4, inner);
    /* big centre symbol, or the letter for face cards */
    if (RANK(card) >= 10) {
        SetFont(f_big, BLACK);
        DrawTextRect(x, y + CH / 4, CW, CH * 3 / 4 - CH / 8,
                     (char *)rank_str(RANK(card)), ALIGN_CENTER | VALIGN_MIDDLE);
        draw_suit(SUIT(card), x + CW / 2, y + CH - CH / 6, CW / 4, inner);
    } else {
        draw_suit(SUIT(card), x + CW / 2, y + CH / 2 + CH / 12, CW / 2, inner);
    }
}

static void draw_slot(int x, int y, const char *label)
{
    FillArea(x, y, CW, CH, WHITE);
    DrawRectRound(x, y, CW, CH, 0x909090, CW / 12);
    DrawRectRound(x + 1, y + 1, CW - 2, CH - 2, 0x909090, CW / 12);
    if (label) {
        SetFont(f_big, 0xB0B0B0);
        DrawTextRect(x, y, CW, CH, (char *)label, ALIGN_CENTER | VALIGN_MIDDLE);
    }
}

/* ---------------------------------------------------------------- */
/* layout                                                            */
/* ---------------------------------------------------------------- */

static void layout(void)
{
    TB = UI_TB;
    GAP = SW / 80;
    CW = (SW - 8 * GAP) / 7;
    CH = CW * 7 / 5;
    ROW1 = TB + GAP * 2;
    ROW2 = ROW1 + CH + GAP * 3;
}

static int col_x(int c) { return GAP + c * (CW + GAP); }

/* vertical offsets for a column so that it fits on screen */
static void col_offsets(int c, int *off_down, int *off_up)
{
    int avail = SH - GAP - ROW2 - CH;
    int nd = G.down[c], nu = G.nt[c] - G.down[c] - 1;
    int od = CH / 9, ou = CH / 4;
    if (nu < 0) nu = 0;
    if (nd * od + nu * ou > avail && nu > 0) {
        ou = (avail - nd * od) / nu;
        if (ou < CH / 7) {
            ou = CH / 7;
            if (nd > 0) od = (avail - nu * ou) / nd;
            if (od < 6) od = 6;
        }
    }
    *off_down = od;
    *off_up = ou;
}

static int card_y(int c, int i)
{
    int od, ou, k, y = ROW2;
    col_offsets(c, &od, &ou);
    for (k = 0; k < i; k++) y += (k < G.down[c]) ? od : ou;
    return y;
}

/* waste: with draw-3, show up to three top cards fanned out */
static int waste_shown(void) { return G.draw3 ? (G.nw < 3 ? G.nw : 3) : (G.nw ? 1 : 0); }
static int waste_x(int k) { return col_x(1) + k * (CW / 3); }

/* ---------------------------------------------------------------- */
/* screen                                                            */
/* ---------------------------------------------------------------- */

static int is_selected_tab(int c, int i)
{
    return sel.type == P_TAB && sel.n == c && i >= sel.idx;
}

static void draw_toolbar(void)
{
    ui_header_set_disabled(0, nundo == 0);
    ui_header("Solit\xC3\xA4r", "Auto", "R\xC3\xBC" "ckg\xC3\xA4" "ngig");
}

static void draw_board(void)
{
    int c, i, f;
    char buf[64];

    ClearScreen();
    draw_toolbar();

    /* stock */
    if (G.ns > 0) {
        draw_card(col_x(0), ROW1, 0, 0, 0);
        SetFont(f_ui, BLACK);
        snprintf(buf, sizeof buf, "%d", G.ns);
        FillArea(col_x(0) + CW / 2 - 30, ROW1 + CH - 50, 60, 40, WHITE);
        DrawTextRect(col_x(0), ROW1 + CH - 50, CW, 40, buf, ALIGN_CENTER | VALIGN_MIDDLE);
    } else {
        draw_slot(col_x(0), ROW1, NULL);
        if (G.nw) {
            SetFont(f_ui, DGRAY);
            DrawTextRect(col_x(0) + 6, ROW1, CW - 12, CH, (char *)"Tippen:\nneu\nmischen",
                         ALIGN_CENTER | VALIGN_MIDDLE);
        }
    }

    /* waste */
    if (G.nw == 0) {
        draw_slot(col_x(1), ROW1, NULL);
    } else {
        int n = waste_shown();
        for (i = 0; i < n; i++) {
            int card = G.waste[G.nw - n + i];
            draw_card(waste_x(i), ROW1, card, 1,
                      i == n - 1 && sel.type == P_WASTE);
        }
    }

    /* foundations */
    for (f = 0; f < 4; f++) {
        int x = col_x(3 + f);
        if (G.nf[f] == 0) {
            draw_slot(x, ROW1, NULL);
            suit_shape(f, x + CW / 2, ROW1 + CH / 2, CW / 2, 0xC8C8C8);
        } else {
            draw_card(x, ROW1, G.found[f][G.nf[f] - 1], 1,
                      sel.type == P_FOUND && sel.n == f);
        }
    }

    /* tableau */
    for (c = 0; c < 7; c++) {
        if (G.nt[c] == 0) {
            draw_slot(col_x(c), ROW2, "K");
            continue;
        }
        for (i = 0; i < G.nt[c]; i++)
            draw_card(col_x(c), card_y(c, i), G.tab[c][i], i >= G.down[c],
                      is_selected_tab(c, i));
    }
}

static void refresh(int force_full)
{
    draw_board();
    if (force_full || ++moves_since_full >= 15) {
        moves_since_full = 0;
        FullUpdate();
    } else {
        PartialUpdate(0, 0, SW, SH);
    }
}

/* ---------------------------------------------------------------- */
/* game actions                                                      */
/* ---------------------------------------------------------------- */

static void push_undo(void)
{
    if (nundo == MAX_UNDO) {
        memmove(undo_stack, undo_stack + 1, sizeof(Game) * (MAX_UNDO - 1));
        nundo--;
    }
    undo_stack[nundo++] = G;
}

static void check_won(void)
{
    char buf[200];
    if (!game_won(&G) || won_counted) return;
    won_counted = 1;
    stat_won++;
    save_game();
    refresh(1);
    snprintf(buf, sizeof buf,
             "Alle Karten abgelegt in %d Z\xC3\xBC" "gen.\n\nGewonnen: %d von %d Spielen",
             G.moves, stat_won, stat_played);
    ui_info("Gewonnen!", buf);
}

static void new_game(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    game_deal(&G, draw3_pref, (unsigned)(tv.tv_sec * 1000003u ^ tv.tv_usec ^ getpid()));
    nundo = 0;
    sel.type = P_NONE;
    won_counted = 0;
    stat_played++;
    save_game();
    refresh(1);
}

static void after_change(void)
{
    save_game();
    refresh(0);
    check_won();
}

static int try_move(Pos s, Pos d)
{
    Game before = G;
    if (!game_move(&G, s, d)) return 0;
    G = before;
    push_undo();
    game_move(&G, s, d);
    return 1;
}

static void do_undo(void)
{
    if (nundo == 0) return;
    G = undo_stack[--nundo];
    sel.type = P_NONE;
    after_change();
}

static void do_auto(void)
{
    Game before = G;
    sel.type = P_NONE;
    if (game_auto_found(&G) > 0) {
        Game after = G;
        G = before;
        push_undo();
        G = after;
    }
    after_change();
}

/* ---------------------------------------------------------------- */
/* hit testing                                                       */
/* ---------------------------------------------------------------- */

static Pos hit(int x, int y)
{
    Pos p;
    int c, i, f;
    p.type = P_NONE; p.n = 0; p.idx = 0;
    if (y >= ROW1 && y < ROW1 + CH + GAP) {
        if (x >= col_x(0) && x < col_x(0) + CW) { p.type = P_STOCK; return p; }
        if (x >= col_x(1) && x < col_x(3) - GAP) {
            p.type = P_WASTE; return p;
        }
        for (f = 0; f < 4; f++)
            if (x >= col_x(3 + f) - GAP / 2 && x < col_x(3 + f) + CW + GAP / 2) {
                p.type = P_FOUND; p.n = f; return p;
            }
        return p;
    }
    if (y >= ROW2 - GAP) {
        for (c = 0; c < 7; c++) {
            if (x < col_x(c) - GAP / 2 || x >= col_x(c) + CW + GAP / 2) continue;
            p.type = P_TAB; p.n = c; p.idx = G.nt[c];   /* below the cards = column */
            for (i = G.nt[c] - 1; i >= 0; i--) {
                int top = card_y(c, i);
                int bottom = (i == G.nt[c] - 1) ? top + CH : card_y(c, i + 1);
                if (y >= top && y < bottom) { p.idx = i; break; }
            }
            if (p.idx == G.nt[c] && G.nt[c] > 0) p.idx = G.nt[c] - 1;
            return p;
        }
    }
    return p;
}

/* turn a raw hit into a pick-up position (top card for waste/foundation) */
static Pos as_pick(Pos p)
{
    if (p.type == P_TAB && p.idx < G.down[p.n]) p.idx = G.down[p.n];
    return p;
}

static int same_pos(Pos a, Pos b)
{
    if (a.type != b.type) return 0;
    if (a.type == P_TAB) return a.n == b.n && a.idx == b.idx;
    if (a.type == P_FOUND) return a.n == b.n;
    return 1;
}

static void tap(int x, int y)
{
    Pos p = hit(x, y), d;

    if (p.type == P_STOCK) {
        Game before = G;
        sel.type = P_NONE;
        if (game_stock(&G)) {
            Game after = G;
            G = before; push_undo(); G = after;
        }
        after_change();
        return;
    }
    if (p.type == P_NONE) {
        if (sel.type != P_NONE) { sel.type = P_NONE; refresh(0); }
        return;
    }

    if (sel.type == P_NONE) {
        Pos q = as_pick(p);
        if (game_can_pick(&G, q)) { sel = q; refresh(0); }
        return;
    }

    /* something is selected */
    if (same_pos(as_pick(p), sel) || (p.type == P_TAB && sel.type == P_TAB &&
                                       p.n == sel.n)) {
        if (game_auto_target(&G, sel, &d) && try_move(sel, d)) {
            sel.type = P_NONE;
            after_change();
        } else {
            sel.type = P_NONE;
            refresh(0);
        }
        return;
    }
    d = p;
    if ((d.type == P_FOUND || d.type == P_TAB) && try_move(sel, d)) {
        sel.type = P_NONE;
        after_change();
        return;
    }
    /* illegal: select the tapped card instead, if possible */
    {
        Pos q = as_pick(p);
        sel = game_can_pick(&G, q) ? q : (Pos){ P_NONE, 0, 0 };
        refresh(0);
    }
}

/* ---------------------------------------------------------------- */
/* menu                                                              */
/* ---------------------------------------------------------------- */

enum { M_DRAW1 = 1, M_DRAW3, M_RESTART };

static const char rules_text[] =
    "Ziel: alle Karten nach Farben sortiert von Ass bis K\xC3\xB6nig auf die vier Ablagestapel oben rechts legen.\n\n"
    "In den sieben Spalten legst du absteigend und abwechselnd rot und schwarz an. "
    "Auf leere Spalten passt nur ein K\xC3\xB6nig.\n\n"
    "Bedienung: Karte antippen, dann das Ziel antippen. Dieselbe Karte zweimal antippen legt sie automatisch ab. "
    "Stapel oben links antippen zieht Karten.\n\n"
    "Pik und Kreuz sind ausgef\xC3\xBCllt, Herz und Karo umrandet. B = Bube, D = Dame, K = K\xC3\xB6nig.\n\n"
    "Auto legt alles ab, was auf die Ablagestapel passt.";

static void menu_handler(int index)
{
    char buf[200];
    switch (index) {
      case M_DRAW1:
      case M_DRAW3:
        draw3_pref = (index == M_DRAW3);
        save_game();
        ui_toast(draw3_pref ? "Ab dem n\xC3\xA4" "chsten Spiel werden 3 Karten gezogen."
                            : "Ab dem n\xC3\xA4" "chsten Spiel wird 1 Karte gezogen.", 2500);
        break;
      case M_RESTART:
        if (nundo > 0) {
            G = undo_stack[0];
            nundo = 0;
            sel.type = P_NONE;
            after_change();
        }
        break;
      case UI_M_NEW: new_game(); break;
      case UI_M_RULES: ui_info("Spielregeln", rules_text); break;
      case UI_M_STATS:
        snprintf(buf, sizeof buf, "Gespielt: %d\nGewonnen: %d\nQuote: %d %%",
                 stat_played, stat_won,
                 stat_played ? (100 * stat_won) / stat_played : 0);
        ui_info("Statistik", buf);
        break;
      case UI_M_QUIT:
        save_game();
        CloseApp();
        break;
    }
}

static void open_menu(void)
{
    UiMenuItem items[3] = {
        { M_DRAW1, draw3_pref ? "1 Karte ziehen (leicht)" : "\xE2\x9C\x93 1 Karte ziehen (leicht)", 1 },
        { M_DRAW3, draw3_pref ? "\xE2\x9C\x93 3 Karten ziehen (klassisch)" : "3 Karten ziehen (klassisch)", 1 },
        { M_RESTART, "Dieses Spiel neu beginnen", 1 },
    };
    ui_menu("Solit\xC3\xA4r", items, 3, UI_STD_ALL, NULL, menu_handler);
}

/* ---------------------------------------------------------------- */
/* events                                                            */
/* ---------------------------------------------------------------- */

static int handler(int type, int par1, int par2)
{
    switch (type) {
      case EVT_INIT:
        ui_init();
        layout();
        f_ui = F_TEXT;
        f_rank = OpenFont(DEFAULTFONTB, CW / 4, 1);
        f_big = OpenFont(DEFAULTFONTB, CW / 2, 1);
        sel.type = P_NONE;
        if (!load_game()) {
            draw3_pref = 0;
            new_game();
        }
        return 1;
      case EVT_SHOW:
      case EVT_FOREGROUND:
        layout();
        refresh(1);
        return 1;
      case EVT_POINTERUP:
        if (par2 < TB) {
            int h = ui_header_hit(par1, par2);
            if (h == UI_HIT_A1) do_auto();
            else if (h == UI_HIT_A2) do_undo();
            else if (h == UI_HIT_MENU) open_menu();
        } else {
            tap(par1, par2);
        }
        return 1;
      case EVT_KEYPRESS:
        if (par1 == IV_KEY_PREV || par1 == IV_KEY_LEFT) { do_undo(); return 1; }
        if (par1 == IV_KEY_NEXT || par1 == IV_KEY_RIGHT) {
            tap(col_x(0) + CW / 2, ROW1 + CH / 2);   /* draw from stock */
            return 1;
        }
        if (par1 == IV_KEY_BACK || par1 == IV_KEY_HOME) {
            save_game(); CloseApp(); return 1;
        }
        if (par1 == IV_KEY_MENU) { open_menu(); return 1; }
        return 0;
      case EVT_BACKGROUND:
      case EVT_EXIT:
        save_game();
        return 1;
    }
    return 0;
}

int main(void)
{
    InkViewMain(handler);
    return 0;
}
