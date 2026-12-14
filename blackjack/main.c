/*
 * Black Jack for PocketBook (shared look from common/ui.c, cards from common/cards.c).
 */
#include <inkview.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

#include "ui.h"
#include "cards.h"
#include "logic.h"

#define SAVE_MAGIC 0x424a4b31   /* "BJK1" */

static BJ G;
static int last_bet = 50;

/* geometry */
static int CW, CH, INFO_Y, INFO_H, DEALER_Y, PLAYER_Y, CTRL_Y, CTRL_H;

static void save_all(void)
{
    FILE *f = fopen(ui_save_path("blackjack.sav"), "wb");
    int magic = SAVE_MAGIC;
    if (f) { fwrite(&magic, sizeof magic, 1, f); fwrite(&G, sizeof G, 1, f); fwrite(&last_bet, sizeof last_bet, 1, f); fclose(f); }
}

static int load_all(void)
{
    FILE *f = fopen(ui_save_path("blackjack.sav"), "rb");
    int magic = 0, ok = 0;
    if (!f) return 0;
    if (fread(&magic, sizeof magic, 1, f) == 1 && magic == SAVE_MAGIC &&
        fread(&G, sizeof G, 1, f) == 1 && fread(&last_bet, sizeof last_bet, 1, f) == 1) ok = 1;
    fclose(f);
    return ok;
}

static void layout(void)
{
    INFO_Y = UI_TB;
    INFO_H = SH / 18;
    CW = SW / 6;
    CH = CW * 7 / 5;
    DEALER_Y = INFO_Y + INFO_H + 70;
    PLAYER_Y = DEALER_Y + CH + 140;
    CTRL_H = SH / 5;
    CTRL_Y = SH - CTRL_H - UI_PAD;
}

static void fmt_money(char *b, int n, int v)
{
    if (v >= 1000) snprintf(b, n, "%d.%03d", v / 1000, v % 1000);
    else snprintf(b, n, "%d", v);
}

/* ================================================================== */

static void draw_hand(const Hand *h, int y, int hide_second, int cw, int ch, int x0, int x1, int active)
{
    int n = h->n, i, span = x1 - x0, step = cw * 6 / 10;
    if (n > 1 && (n - 1) * step + cw > span) step = (span - cw) / (n - 1);
    {
        int total = (n - 1) * step + cw, x = x0 + (span - total) / 2;
        if (active) ui_round_rect(x - 14, y - 14, total + 28, ch + 28, 20, 4, BLACK, WHITE);
        for (i = 0; i < n; i++)
            card_draw(x + i * step, y, cw, ch, h->c[i], !(hide_second && i == 1), 0);
    }
}

static void hand_label(const Hand *h, int x, int w, int y, const char *who, int hidden)
{
    char buf[96], m[16];
    int soft, v = bj_value(h, &soft);
    if (hidden) snprintf(buf, sizeof buf, "%s: %d + ?", who, bj_card_value(h->c[0]) == 11 ? 11 : bj_card_value(h->c[0]));
    else if (bj_is_blackjack(h)) snprintf(buf, sizeof buf, "%s: Black Jack!", who);
    else if (v > 21) snprintf(buf, sizeof buf, "%s: %d \xE2\x80\x93 \xC3\xBC" "berkauft", who, v);
    else if (soft && v < 21) snprintf(buf, sizeof buf, "%s: %d oder %d", who, v - 10, v);
    else snprintf(buf, sizeof buf, "%s: %d", who, v);
    if (h->bet && !hidden) {
        fmt_money(m, sizeof m, h->bet);
        strcat(buf, "  \xC2\xB7  Einsatz ");
        strcat(buf, m);
    }
    if (G.state == ST_DONE && h->result != R_NONE) {
        static const char *const res[] = { "", "  \xE2\x86\x92 gewonnen", "  \xE2\x86\x92 verloren", "  \xE2\x86\x92 unentschieden", "  \xE2\x86\x92 Black Jack (3:2)" };
        strcat(buf, res[h->result]);
    }
    SetFont(F_BOLD, BLACK);
    DrawTextRect(x, y, w, 56, buf, ALIGN_CENTER | VALIGN_MIDDLE | DOTS);
}

enum { B_C10, B_C25, B_C50, B_C100, B_CLEAR, B_DEAL, B_HIT, B_STAND, B_DOUBLE, B_SPLIT, B_NEXT, B_N };
static int bx[B_N], by[B_N], bw[B_N], bh[B_N], bvis[B_N];

static void place(int id, int x, int y, int w, int h) { bx[id] = x; by[id] = y; bw[id] = w; bh[id] = h; bvis[id] = 1; }

static void draw_controls(void)
{
    char buf[64], m[16];
    int i, w, h = CTRL_H / 2 - 12;
    memset(bvis, 0, sizeof bvis);
    FillArea(0, CTRL_Y, SW, CTRL_H, WHITE);
    if (G.state == ST_BET || G.state == ST_DONE) {
        static const int chips[4] = { 10, 25, 50, 100 };
        w = (SW - 2 * UI_PAD - 4 * 16) / 5;
        for (i = 0; i < 4; i++) {
            int x = UI_PAD + i * (w + 16), cx = x + w / 2, cy = CTRL_Y + h / 2, r = h / 2 - 4;
            place(B_C10 + i, x, CTRL_Y, w, h);
            ui_fill_circle(cx, cy, r, BLACK);
            ui_fill_circle(cx, cy, r - 8, WHITE);
            ui_ring(cx, cy, r - 16, 3, UI_GREY);
            snprintf(buf, sizeof buf, "+%d", chips[i]);
            SetFont(F_BOLD, BLACK);
            DrawTextRect(x, CTRL_Y, w, h, buf, ALIGN_CENTER | VALIGN_MIDDLE);
        }
        place(B_CLEAR, UI_PAD + 4 * (w + 16), CTRL_Y, w, h);
        ui_button(bx[B_CLEAR], by[B_CLEAR], w, h, "0", F_BIG, UI_NORMAL);
        fmt_money(m, sizeof m, G.bet);
        snprintf(buf, sizeof buf, G.state == ST_DONE ? "Neue Runde (Einsatz %s)" : "Austeilen (Einsatz %s)", m);
        place(B_DEAL, UI_PAD, CTRL_Y + h + 24, SW - 2 * UI_PAD, h);
        ui_button(bx[B_DEAL], by[B_DEAL], bw[B_DEAL], h, buf, F_TITLE,
                  (G.bet > 0 && G.bet <= G.bank) ? UI_PRIMARY : UI_DISABLED);
    } else {
        w = (SW - 2 * UI_PAD - 16) / 2;
        place(B_HIT, UI_PAD, CTRL_Y, w, h);
        place(B_STAND, UI_PAD + w + 16, CTRL_Y, w, h);
        place(B_DOUBLE, UI_PAD, CTRL_Y + h + 24, w, h);
        place(B_SPLIT, UI_PAD + w + 16, CTRL_Y + h + 24, w, h);
        ui_button(bx[B_HIT], by[B_HIT], w, h, "Karte", F_TITLE, UI_PRIMARY);
        ui_button(bx[B_STAND], by[B_STAND], w, h, "Halten", F_TITLE, UI_PRIMARY);
        ui_button(bx[B_DOUBLE], by[B_DOUBLE], w, h, "Verdoppeln", F_TITLE, bj_can_double(&G) ? UI_NORMAL : UI_DISABLED);
        ui_button(bx[B_SPLIT], by[B_SPLIT], w, h, "Teilen", F_TITLE, bj_can_split(&G) ? UI_NORMAL : UI_DISABLED);
    }
}

static void draw_all(int full)
{
    char buf[128], m1[16];
    int hidden = (G.state == ST_PLAY);
    ClearScreen();
    ui_header("Black Jack", NULL, NULL);
    FillArea(0, INFO_Y, SW, INFO_H, WHITE);
    fmt_money(m1, sizeof m1, G.bank);
    snprintf(buf, sizeof buf, "Guthaben: %s Chips", m1);
    SetFont(F_BOLD, BLACK);
    DrawTextRect(UI_PAD, INFO_Y, SW - 2 * UI_PAD, INFO_H, buf, ALIGN_LEFT | VALIGN_MIDDLE);
    FillArea(0, INFO_Y + INFO_H - 2, SW, 2, UI_GREY);

    if (G.state != ST_BET) {
        hand_label(&G.dealer, UI_PAD, SW - 2 * UI_PAD, DEALER_Y - 64, "Bank", hidden);
        draw_hand(&G.dealer, DEALER_Y, hidden, CW, CH, UI_PAD, SW - UI_PAD, 0);
        if (G.nhands == 1) {
            hand_label(&G.hand[0], UI_PAD, SW - 2 * UI_PAD, PLAYER_Y - 64, "Du", 0);
            draw_hand(&G.hand[0], PLAYER_Y, 0, CW, CH, UI_PAD, SW - UI_PAD, 0);
        } else {
            int i, half = (SW - 2 * UI_PAD) / 2, cw = CW * 4 / 5, ch = CH * 4 / 5;
            for (i = 0; i < 2; i++) {
                int x0 = UI_PAD + i * half;
                hand_label(&G.hand[i], x0, half, PLAYER_Y - 64, i == 0 ? "Hand 1" : "Hand 2", 0);
                draw_hand(&G.hand[i], PLAYER_Y + 10, 0, cw, ch, x0 + 16, x0 + half - 16,
                          G.state == ST_PLAY && G.active == i);
            }
        }
    } else {
        SetFont(F_TITLE, BLACK);
        DrawTextRect(UI_PAD, DEALER_Y, SW - 2 * UI_PAD, CH,
                     (char *)"W\xC3\xA4hle deinen Einsatz mit den Chips\nund tippe auf \"Austeilen\".",
                     ALIGN_CENTER | VALIGN_MIDDLE);
        card_draw(SW / 2 - CW - 10, PLAYER_Y, CW, CH, 0, 1, 0);
        card_draw(SW / 2 + 10, PLAYER_Y, CW, CH, 12 + 13, 1, 0);
    }
    draw_controls();
    if (full) FullUpdate(); else PartialUpdate(0, 0, SW, SH);
}

/* ================================================================== */

static void after_action(void)
{
    if (G.state == ST_DONE) {
        if (G.bank <= 0) {
            ui_info("Pleite", "Dein Guthaben ist aufgebraucht. Du bekommst neue 1.000 Chips.");
            G.bank = 1000;
        }
        if (G.bet > G.bank) G.bet = G.bank;
    }
    save_all();
    draw_all(0);
}

static void tap(int x, int y)
{
    static const int chips[4] = { 10, 25, 50, 100 };
    int i, hit = -1;
    for (i = 0; i < B_N; i++) if (bvis[i] && ui_inside(x, y, bx[i], by[i], bw[i], bh[i])) hit = i;
    if (hit < 0) return;
    switch (hit) {
      case B_C10: case B_C25: case B_C50: case B_C100:
        if (G.state == ST_DONE) { G.state = ST_BET; G.bet = 0; }
        G.bet += chips[hit - B_C10];
        if (G.bet > G.bank) G.bet = G.bank;
        save_all(); draw_all(0);
        break;
      case B_CLEAR:
        if (G.state == ST_DONE) G.state = ST_BET;
        G.bet = 0; save_all(); draw_all(0);
        break;
      case B_DEAL:
        if (G.bet <= 0 || G.bet > G.bank) return;
        last_bet = G.bet;
        bj_deal(&G);
        after_action();
        break;
      case B_HIT: bj_hit(&G); after_action(); break;
      case B_STAND: bj_stand(&G); after_action(); break;
      case B_DOUBLE: if (bj_can_double(&G)) { bj_double(&G); after_action(); } break;
      case B_SPLIT: if (bj_can_split(&G)) { bj_split(&G); after_action(); } break;
    }
}

static const char rules_text[] =
    "Ziel: n\xC3\xA4her an 21 Punkte kommen als die Bank, ohne dar\xC3\xBC" "ber zu gehen.\n\n"
    "Zahlkarten z\xC3\xA4hlen ihren Wert, Bube, Dame und K\xC3\xB6nig 10, das Ass 1 oder 11.\n\n"
    "Karte: noch eine Karte. Halten: keine weitere Karte. Verdoppeln: Einsatz verdoppeln, "
    "genau eine Karte. Teilen: zwei gleichwertige Karten werden zu zwei H\xC3\xA4nden.\n\n"
    "Die Bank zieht bis 17. Gewinn 1:1, Black Jack (Ass + 10er mit den ersten zwei Karten) 3:2. "
    "Gespielt wird mit 6 Kartendecks.";

static void new_bank(int yes)
{
    if (!yes) return;
    G.bank = 1000; G.bet = 50; G.state = ST_BET;
    save_all(); draw_all(1);
}

static void menu_cb(int id)
{
    char buf[256], m1[16], m2[16];
    switch (id) {
      case UI_M_NEW:
        ui_ask("Neues Spiel", "Guthaben auf 1.000 Chips zur\xC3\xBC" "cksetzen?", "Ja", "Nein", new_bank);
        break;
      case UI_M_RULES: ui_info("Spielregeln", rules_text); break;
      case UI_M_STATS:
        fmt_money(m1, sizeof m1, G.bank);
        fmt_money(m2, sizeof m2, G.best_bank);
        snprintf(buf, sizeof buf, "Gespielte Runden: %d\nGewonnene Runden: %d\nBlack Jacks: %d\n"
                 "Guthaben: %s\nH\xC3\xB6" "chstes Guthaben: %s",
                 G.hands_played, G.hands_won, G.blackjacks, m1, m2);
        ui_info("Statistik", buf);
        break;
      case UI_M_QUIT: save_all(); CloseApp(); break;
    }
}

static int handler(int type, int par1, int par2)
{
    switch (type) {
      case EVT_INIT: {
        struct timeval tv;
        ui_init();
        layout();
        if (!load_all()) {
            gettimeofday(&tv, NULL);
            bj_init(&G, (unsigned)(tv.tv_sec * 2654435761u ^ tv.tv_usec));
        }
        return 1;
      }
      case EVT_SHOW:
      case EVT_FOREGROUND:
        draw_all(1);
        return 1;
      case EVT_POINTERUP: {
        int h = ui_header_hit(par1, par2);
        if (h == UI_HIT_MENU) ui_menu("Black Jack", NULL, 0, UI_STD_ALL, "Neues Spiel (1.000 Chips)", menu_cb);
        else if (h == UI_HIT_NONE) tap(par1, par2);
        return 1;
      }
      case EVT_KEYPRESS:
        if (par1 == IV_KEY_BACK || par1 == IV_KEY_HOME) { save_all(); CloseApp(); return 1; }
        if (par1 == IV_KEY_MENU) { ui_menu("Black Jack", NULL, 0, UI_STD_ALL, "Neues Spiel (1.000 Chips)", menu_cb); return 1; }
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
