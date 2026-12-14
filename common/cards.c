/*
 * cards.c: playing cards in the same style as Solitär (shared by card games).
 * card = suit * 13 + rank; suit 0 Pik, 1 Herz, 2 Karo, 3 Kreuz; rank 0 = Ass.
 * Black suits are solid, red suits outlined (grey-scale friendly).
 */
#include "cards.h"
#include "ui.h"

#include <stdio.h>

static ifont *f_rank, *f_big;
static int font_w;

static void tri(int x0, int y0, int x1, int y1, int x2, int y2, int c)
{
    int xs[3] = { x0, x1, x2 }, ys[3] = { y0, y1, y2 };
    ui_fill_poly(xs, ys, 3, c);
}

void card_suit_shape(int suit, int cx, int cy, int s, int c)
{
    int r = s / 4;
    switch (suit) {
      case 0:
        tri(cx, cy - s / 2, cx - s / 2, cy + s / 10, cx + s / 2, cy + s / 10, c);
        ui_fill_circle(cx - r, cy + s / 10, r, c);
        ui_fill_circle(cx + r, cy + s / 10, r, c);
        tri(cx, cy, cx - s / 5, cy + s / 2, cx + s / 5, cy + s / 2, c);
        break;
      case 1:
        ui_fill_circle(cx - r, cy - s / 8, r, c);
        ui_fill_circle(cx + r, cy - s / 8, r, c);
        tri(cx - s / 2 + 1, cy - s / 16, cx + s / 2 - 1, cy - s / 16, cx, cy + s / 2, c);
        break;
      case 2: {
        int xs[4] = { cx, cx + (s * 2) / 5, cx, cx - (s * 2) / 5 };
        int ys[4] = { cy - s / 2, cy, cy + s / 2, cy };
        ui_fill_poly(xs, ys, 4, c);
        break;
      }
      case 3:
        r = (s * 2) / 9;
        ui_fill_circle(cx, cy - s / 4, r, c);
        ui_fill_circle(cx - s / 4, cy + s / 12, r, c);
        ui_fill_circle(cx + s / 4, cy + s / 12, r, c);
        ui_fill_circle(cx, cy, r / 2, c);
        tri(cx, cy, cx - s / 5, cy + s / 2, cx + s / 5, cy + s / 2, c);
        break;
    }
}

void card_suit(int suit, int cx, int cy, int s, int bg)
{
    card_suit_shape(suit, cx, cy, s, BLACK);
    if (suit == 1 || suit == 2) {
        int t = s / 7 > 2 ? s / 7 : 2;
        card_suit_shape(suit, cx, cy + (suit == 1 ? t / 3 : 0), s - 2 * t, bg);
    }
}

const char *card_rank_str(int r)
{
    static const char *const names[13] = { "A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "B", "D", "K" };
    return names[r % 13];
}

void card_draw(int x, int y, int w, int h, int card, int faceup, int selected)
{
    int inner = selected ? UI_GREY_LIGHT : WHITE, rad = w / 12;
    if (w != font_w) {
        if (f_rank) CloseFont(f_rank);
        if (f_big) CloseFont(f_big);
        f_rank = OpenFont(DEFAULTFONTB, w / 4, 1);
        f_big = OpenFont(DEFAULTFONTB, w / 2, 1);
        font_w = w;
    }
    if (!faceup) {
        int i;
        ui_round_rect(x, y, w, h, rad, 3, BLACK, WHITE);
        FillArea(x + 7, y + 7, w - 14, h - 14, 0x606060);
        SetClip(x + 7, y + 7, w - 14, h - 14);
        for (i = -h; i < w; i += 12) DrawLine(x + 7 + i, y + 7, x + 7 + i + h, y + 7 + h, 0xB0B0B0);
        SetClip(0, 0, SW, SH);
        return;
    }
    ui_round_rect(x, y, w, h, rad, selected ? 6 : 3, BLACK, inner);
    SetFont(f_rank, BLACK);
    DrawString(x + w / 14, y + h / 40, card_rank_str(card % 13));
    card_suit(card / 13, x + w - w / 5, y + h / 10, w / 4, inner);
    if (card % 13 >= 10) {
        SetFont(f_big, BLACK);
        DrawTextRect(x, y + h / 4, w, h * 3 / 4 - h / 8, (char *)card_rank_str(card % 13),
                     ALIGN_CENTER | VALIGN_MIDDLE);
        card_suit(card / 13, x + w / 2, y + h - h / 6, w / 4, inner);
    } else {
        card_suit(card / 13, x + w / 2, y + h / 2 + h / 12, w / 2, inner);
    }
}
