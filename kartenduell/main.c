/* Kartenduell: two mages duel with creatures and spells. */
#include <stdio.h>
#include <string.h>
#include "app.h"
#include "art.h"
#include "art_data.h"
#include "logic.h"

static struct {
    Duel d;
    int two, cover;
    int sel_kind, sel_side, sel;       /* 0 nothing, 1 hand card, 2 creature */
    int zoom;                          /* card + 1 shown large */
} G;
static int opt_mine = 4, opt_foe = 4;  /* 4 = random */

static const char *const levels[] = { "Computer: leicht", "Computer: mittel", "Computer: schwer", "Zu zweit" };
static const char rules[] =
    "Bringe das Leben des anderen Magiers auf 0. Jedes Deck hat 20 Karten. Zu Beginn deines Zuges "
    "bekommst du 3 Kraft (h\xC3\xB6" "chstens 9, Reste bleiben) und ziehst eine Karte (h\xC3\xB6" "chstens 7 "
    "auf der Hand, 6 Kreaturen auf dem Tisch). Wer beginnt, startet mit 17 Leben und 2 Kraft.\n\n"
    "Karte antippen, dann \"Spielen\". Jede Kreatur greift einmal je Zug an, auch gleich im ersten: "
    "erst Kreatur, dann Ziel antippen. Beide schlagen gleichzeitig zu.\n\n"
    "W\xC3\xA4" "chter: dein Magier nimmt 1 Schaden weniger. Fernkampf: kein Gegenschlag. "
    "Dickhaut: jeder Treffer 1 weniger. Nachwachsen: +2 Leben am Zugende.\n\nSymbole: game-icons.net (CC BY 3.0).";

/* ---- options -------------------------------------------------------- */
static void init(void)
{
    FILE *f = fopen(ui_save_path("kartenduell.opt"), "r");
    if (f) { if (fscanf(f, "%d %d", &opt_mine, &opt_foe) != 2) opt_mine = opt_foe = 4; fclose(f); }
    if (opt_mine < 0 || opt_mine > 4) opt_mine = 4;
    if (opt_foe < 0 || opt_foe > 4) opt_foe = 4;
}

static void new_game(int level)
{
    int a = opt_mine < 4 ? opt_mine : app_rnd(4), b = opt_foe < 4 ? opt_foe : app_rnd(4);
    G.two = level == 3;
    cd_start(&G.d, a, b);
    G.cover = G.two;
}

static int viewer(void) { return G.two ? G.d.turn : 0; }
static int human(void) { return !app_over() && !G.cover && (G.two || G.d.turn == 0); }
static const char *pname(int p)
{
    if (G.two) return p ? "Spieler 2" : "Spieler 1";
    return p ? "Gegner" : "Du";
}

/* ---- card faces ------------------------------------------------------ */
static ifont *font(int size, int bold)
{
    static struct { int size, bold; ifont *f; } c[24];
    int i;
    for (i = 0; i < 24 && c[i].f; i++) if (c[i].size == size && c[i].bold == bold) return c[i].f;
    if (i == 24) i = 23;
    c[i].size = size; c[i].bold = bold;
    c[i].f = OpenFont(bold ? DEFAULTFONTB : DEFAULTFONT, size, 1);
    return c[i].f;
}

static void text(int x, int y, int w, int h, const char *s, int size, int bold, int col, int flags)
{
    SetFont(font(size, bold), col);
    DrawTextRect(x, y, w, h, (char *)s, flags);
}

/* picture window with a background for each deck */
static void picture(int c, int x, int y, int w, int h)
{
    int deck = c / 10, i, j, s = (w < h ? w : h) * 92 / 100, fg = BLACK, bg = WHITE;
    SetClip(x, y, w, h);
    if (deck == 0) {                                      /* forest: hills and firs */
        FillArea(x, y, w, h, WHITE);
        for (i = 0; i < 6; i++) {
            int cx = x + w * (2 * i + 1) / 12, th = h * (30 + (i * 37 + c * 11) % 28) / 100, tw = w / 8;
            int xs[3] = { cx, cx + tw, cx - tw }, ys[3] = { y + h - th, y + h, y + h };
            ui_fill_poly(xs, ys, 3, UI_GREY_LIGHT);
        }
    } else if (deck == 1) {                               /* fire: night with sparks */
        fg = WHITE; bg = 0x282828;
        FillArea(x, y, w, h, bg);
        for (i = 0; i < 22; i++) {
            int px = x + (i * 73 + c * 29) % w, py = y + (i * 41 + c * 17) % h;
            ui_fill_circle(px, py, 1 + i % 3 * w / 220, UI_GREY_DARK);
        }
    } else if (deck == 2) {                               /* water: waves */
        bg = 0xD8D8D8;
        FillArea(x, y, w, h, bg);
        for (j = h / 8; j < h; j += h / 5 + 1)
            for (i = -w / 8; i < w; i += w / 4) {
                ui_thick_line(x + i, y + j, x + i + w / 8, y + j - h / 22, w / 70 + 2, WHITE);
                ui_thick_line(x + i + w / 8, y + j - h / 22, x + i + w / 4, y + j, w / 70 + 2, WHITE);
            }
    } else {                                              /* stone: masonry */
        int bh = h / 5 + 1, bw = w / 3 + 1;
        bg = 0xD0D0D0;
        FillArea(x, y, w, h, bg);
        for (j = 0; j < 6; j++) {
            FillArea(x, y + j * bh, w, w / 90 + 2, WHITE);
            for (i = 0; i < 4; i++) FillArea(x + i * bw + (j & 1) * bw / 2, y + j * bh, w / 90 + 2, bh, WHITE);
        }
    }
    art_tint(art_data[c], x + (w - s) / 2, y + (h - s) / 2, s, fg, bg);
    SetClip(0, 0, SW, SH);
}

static void badge(int cx, int cy, int r, int value, int kind)
{
    char b[8];
    if (kind == 0) { ui_fill_circle(cx, cy, r + 3, WHITE); ui_fill_circle(cx, cy, r, BLACK); }        /* cost */
    else if (kind == 1) { FillArea(cx - r - 2, cy - r - 2, 2 * r + 4, 2 * r + 4, WHITE); FillArea(cx - r, cy - r, 2 * r, 2 * r, BLACK); }
    else { ui_fill_circle(cx, cy, r + 3, WHITE); ui_fill_circle(cx, cy, r, BLACK); ui_fill_circle(cx, cy, r - 4, WHITE); }
    snprintf(b, sizeof b, "%d", value);
    text(cx - r - 8, cy - r, 2 * r + 16, 2 * r, b, r * 3 / 2, 1, kind == 2 ? BLACK : WHITE, ALIGN_CENTER | VALIGN_MIDDLE);
}

/* a card; mon != NULL shows the creature's current values */
static void face(int c, int x, int y, int w, int h, const Mon *m, int frame)
{
    const Card *k = &cards[c];
    int ph = h * 64 / 100, r = w / 9, ny = y + ph + 4, nh = h * 14 / 100;
    ui_round_rect(x, y, w, h, w / 12, frame, BLACK, WHITE);
    picture(c, x + 7, y + 7, w - 14, ph - 7);
    ui_thick_rect(x + 7, y + 7, w - 14, ph - 7, 2, BLACK);
    text(x + 4, ny, w - 8, nh, k->name, w * 14 / 100 > h / 9 ? h / 9 : w * 14 / 100, 1, BLACK,
         ALIGN_CENTER | VALIGN_MIDDLE);
    if (!m) badge(x + r + 5, y + r + 5, r, k->cost, 0);
    if (k->spell) {
        FillArea(x + w / 6, y + h - h / 8 - 4, w * 2 / 3, 2, BLACK);
        text(x, y + h - h / 8 - 2, w, h / 8, "Zauber", w / 8 < h / 14 ? w / 8 : h / 14, 0, BLACK, ALIGN_CENTER | VALIGN_MIDDLE);
    } else {
        int in = r + 6 + w / 30, by = y + h - in;
        badge(x + in, by, r, m ? m->atk : k->atk, 1);
        badge(x + w - in, by, r, m ? m->life : k->life, 2);
        if (k->ability) {
            int s = w / 4, ix = x + w / 2 - s / 2, iy = by - s / 2;
            static const int icon[5] = { 0, ART_SHIELD, ART_BOW, ART_ARMOR, ART_SPROUT };
            art_draw(art_data[icon[k->ability]], ix, iy, s, ART_SOLID, 0);
        }
    }
}

static void describe(int c, char *s, int n)
{
    const Card *k = &cards[c];
    static const char *const ab[5] = {
        "", "W\xC3\xA4" "chter: Treffer auf deinen Magier machen 1 Schaden weniger.",
        "Fernkampf: greift Kreaturen ohne Gegenschlag an.",
        "Dickhaut: jeder Treffer macht 1 Schaden weniger.",
        "Nachwachsen: bekommt am Ende deines Zuges 2 Leben zur\xC3\xBC" "ck." };
    switch (k->spell) {
      case SP_HIT_ANY: snprintf(s, n, "%d Schaden an einer gegnerischen Kreatur oder am Magier.", k->amount); break;
      case SP_HIT_CREATURE: snprintf(s, n, "%d Schaden an einer gegnerischen Kreatur.", k->amount); break;
      case SP_HIT_ALL_FOE: snprintf(s, n, "%d Schaden an allen gegnerischen Kreaturen.", k->amount); break;
      case SP_QUAKE: snprintf(s, n, "%d Schaden an allen Kreaturen - auch an deinen.", k->amount); break;
      case SP_HEAL: snprintf(s, n, "Dein Magier erh\xC3\xA4lt %d Leben (h\xC3\xB6" "chstens 20).", k->amount); break;
      case SP_BUFF:
        if (k->amount) snprintf(s, n, "Eine eigene Kreatur erh\xC3\xA4lt +%d Angriff und +%d Leben.", k->amount, k->amount);
        else snprintf(s, n, "Eine eigene Kreatur erh\xC3\xA4lt +4 Leben.");
        break;
      case SP_DRAW: snprintf(s, n, "Ziehe %d Karten.", k->amount); break;
      case SP_BOUNCE: snprintf(s, n, "Schickt eine gegnerische Kreatur zur\xC3\xBC" "ck auf die Hand."); break;
      default: snprintf(s, n, "%s", k->ability ? ab[k->ability] : "Kreatur ohne besondere F\xC3\xA4higkeit."); break;
    }
}

/* ---- layout ---------------------------------------------------------- */
#define FOE_BAR 172
#define FOE_ROW 246
#define MID 526
#define OWN_ROW 794
#define OWN_BAR 1072
#define HAND_Y 1148
#define BAR_H 66
#define ROW_H 268
#define SLOT ((SW - 2 * UI_PAD) / BOARD)
#define HSLOT ((SW - 2 * UI_PAD) / HAND)
#define BTN_W 230

static int row_x(int n, int i) { return SW / 2 - n * SLOT / 2 + i * SLOT; }

static int selected_card(void)
{
    if (G.sel_kind == 1) return G.d.s[viewer()].hand[G.sel];
    if (G.sel_kind == 2) return G.d.s[G.sel_side].b[G.sel].card;
    return -1;
}

/* the action that tapping "target" would perform now */
static int target_act(int target, Act *a)
{
    if (!human()) return 0;
    if (G.sel_kind == 1 && cd_needs_target(G.d.s[viewer()].hand[G.sel])) a->type = A_PLAY;
    else if (G.sel_kind == 2 && G.sel_side == viewer()) a->type = A_ATTACK;
    else return 0;
    a->a = (signed char)G.sel; a->t = (signed char)target;
    return cd_target_ok(&G.d, *a);
}

static void dashed(int x, int y, int w, int h)
{
    int i;
    for (i = 0; i < w; i += 26) { FillArea(x + i, y, i + 15 > w ? w - i : 15, 8, BLACK); FillArea(x + i, y + h - 8, i + 15 > w ? w - i : 15, 8, BLACK); }
    for (i = 0; i < h; i += 26) { FillArea(x, y + i, 8, i + 15 > h ? h - i : 15, BLACK); FillArea(x + w - 8, y + i, 8, i + 15 > h ? h - i : 15, BLACK); }
}

static void mage_bar(int p, int y)
{
    const Side *s = &G.d.s[p];
    char b[160];
    int active = G.d.turn == p && !app_over();
    ui_round_rect(UI_PAD, y, SW - 2 * UI_PAD, BAR_H, 14, active ? 4 : 2, BLACK, active ? UI_GREY_LIGHT : WHITE);
    snprintf(b, sizeof b, "%s \xC2\xB7 %s", pname(p), deck_names[s->deckid]);
    text(UI_PAD + 18, y, 330, BAR_H, b, 30, 1, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
    art_tint(art_data[ART_HEART], UI_PAD + 350, y + 8, 50, BLACK, active ? UI_GREY_LIGHT : WHITE);
    snprintf(b, sizeof b, "%d", s->life);
    text(UI_PAD + 410, y, 80, BAR_H, b, 44, 1, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
    snprintf(b, sizeof b, "Kraft %d   \xC2\xB7   Hand %d   \xC2\xB7   Deck %d", s->power, s->nhand, s->ndeck);
    text(UI_PAD + 500, y, SW - 2 * UI_PAD - 515, BAR_H, b, 28, 0, BLACK, ALIGN_RIGHT | VALIGN_MIDDLE);
}

static void board(int p, int y, int own)
{
    const Side *s = &G.d.s[p];
    int i;
    if (!s->nb) text(UI_PAD, y, SW - 2 * UI_PAD, ROW_H, "keine Kreaturen", 28, 0, UI_GREY, ALIGN_CENTER | VALIGN_MIDDLE);
    for (i = 0; i < s->nb; i++) {
        int x = row_x(s->nb, i), sel = G.sel_kind == 2 && G.sel_side == p && G.sel == i;
        int ready = own && human() && s->b[i].ready && s->b[i].atk;
        Act a;
        face(s->b[i].card, x + 5, y + 5, SLOT - 10, ROW_H - 10, &s->b[i], sel ? 10 : ready ? 7 : 2);
        if (target_act(own ? 10 + i : i, &a)) dashed(x, y, SLOT, ROW_H);
    }
}

static void middle(void)
{
    int c = selected_card(), h = OWN_ROW - MID - 8, i;
    char s[200];
    FillArea(UI_PAD, MID, SW - 2 * UI_PAD, 2, BLACK);
    FillArea(UI_PAD, MID + h, SW - 2 * UI_PAD, 2, BLACK);
    if (c < 0) {
        for (i = 0; i < 4; i++)
            text(UI_PAD, MID + 12 + i * 60, SW - 2 * UI_PAD, 56, G.d.log[i], i == 3 ? 34 : 28, i == 3,
                 i == 3 ? BLACK : UI_GREY_DARK, ALIGN_CENTER | VALIGN_MIDDLE | DOTS);
        return;
    }
    {
        int w = 210, x = UI_PAD, tx = UI_PAD + w + 20, tw = SW - UI_PAD - tx - BTN_W - 20, bx = SW - UI_PAD - BTN_W;
        picture(c, x, MID + 14, w, h - 26);
        ui_thick_rect(x, MID + 14, w, h - 26, 3, BLACK);
        text(tx, MID + 12, tw, 48, cards[c].name, 38, 1, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
        if (cards[c].spell) snprintf(s, sizeof s, "Zauber \xC2\xB7 Kosten %d", cards[c].cost);
        else snprintf(s, sizeof s, "Kosten %d \xC2\xB7 %d / %d%s%s", cards[c].cost, cards[c].atk, cards[c].life,
                      cards[c].ability ? " \xC2\xB7 " : "", ability_names[cards[c].ability]);
        text(tx, MID + 62, tw, 40, s, 27, 0, UI_GREY_DARK, ALIGN_LEFT | VALIGN_MIDDLE);
        describe(c, s, sizeof s);
        text(tx, MID + 106, tw, h - 112, s, 30, 0, BLACK, ALIGN_LEFT | VALIGN_TOP);
        ui_button(bx, MID + h - 96, BTN_W, 80, "Ansehen", F_BOLD, UI_NORMAL);
        if (G.sel_kind == 1 && human()) {
            if (cd_needs_target(c) && cd_can_play(&G.d, G.sel))
                text(bx, MID + 30, BTN_W, 110, "Ziel antippen", 32, 1, BLACK, ALIGN_CENTER | VALIGN_MIDDLE);
            else ui_button(bx, MID + 30, BTN_W, 110, "Spielen", F_TITLE,
                           cd_can_play(&G.d, G.sel) ? UI_PRIMARY : UI_DISABLED);
        } else if (G.sel_kind == 2 && G.sel_side == viewer() && human())
            text(bx, MID + 30, BTN_W, 110, G.d.s[G.sel_side].b[G.sel].ready && cards[c].atk ? "Ziel antippen" : "schon fertig",
                 30, 1, BLACK, ALIGN_CENTER | VALIGN_MIDDLE);
    }
}

static void ai_step(void);

static void draw(void)
{
    int me = viewer(), i;
    const Side *s = &G.d.s[me];
    if (G.cover && !app_over()) {
        char b[80];
        static const int back[4] = { 7, 15, 26, 34 };
        picture(back[G.d.turn * 2], SW / 2 - 250, 330, 500, 500);
        ui_thick_rect(SW / 2 - 250, 330, 500, 500, 5, BLACK);
        snprintf(b, sizeof b, "%s ist am Zug", pname(G.d.turn));
        text(0, 880, SW, 90, b, 64, 1, BLACK, ALIGN_CENTER | VALIGN_MIDDLE);
        text(0, 980, SW, 60, "Gib das Ger\xC3\xA4t weiter.", 34, 0, BLACK, ALIGN_CENTER | VALIGN_MIDDLE);
        ui_button(SW / 2 - 250, 1100, 500, 130, "Meine Karten zeigen", F_BOLD, UI_PRIMARY);
        return;
    }
    mage_bar(!me, FOE_BAR);
    {
        Act a;
        if (target_act(T_MAGE, &a)) dashed(UI_PAD - 4, FOE_BAR - 4, SW - 2 * UI_PAD + 8, BAR_H + 8);
    }
    board(!me, FOE_ROW, 0);
    middle();
    board(me, OWN_ROW, 1);
    mage_bar(me, OWN_BAR);
    for (i = 0; i < s->nhand; i++) {
        int x = SW / 2 - s->nhand * HSLOT / 2 + i * HSLOT, sel = G.sel_kind == 1 && G.sel == i;
        int can = human() && cd_can_play(&G.d, i);
        face(s->hand[i], x + 3, HAND_Y + (sel ? 0 : 12), HSLOT - 6, SH - HAND_Y - 22, NULL, sel ? 10 : can ? 7 : 2);
    }
    if (G.zoom) {
        int c = G.zoom - 1, w = 720, h = 960, x = (SW - w) / 2, y = 220;
        char d[200];
        FillArea(0, UI_TB, SW, SH - UI_TB, WHITE);
        face(c, x, y, w, h, NULL, 8);
        describe(c, d, sizeof d);
        text(x, y + h + 20, w, 120, d, 36, 0, BLACK, ALIGN_CENTER | VALIGN_TOP);
        text(0, SH - 70, SW, 50, "Zum Schlie\xC3\x9F" "en antippen", 28, 0, UI_GREY_DARK, ALIGN_CENTER | VALIGN_MIDDLE);
    }
    if (!G.two && G.d.turn == 1 && !app_over() && !app_busy()) app_later(1100, ai_step);
}

static void draw_all(void)
{
    if (app_over()) app_info("Das Duell ist vorbei.");
    else if (G.cover) app_info("Zu zweit an einem Ger\xC3\xA4t");
    else if (G.two || G.d.turn == 0) app_info("%s", G.two ? pname(G.d.turn) : "Du bist am Zug");
    else app_info("Der Gegner ist am Zug ...");
    draw();
}

static int check_end(void)
{
    char b[100];
    if (G.d.winner < 0) return 0;
    G.sel_kind = 0; G.cover = 0; G.zoom = 0;
    app_save();
    if (G.two) {
        snprintf(b, sizeof b, "%s gewinnt das Duell.", pname(G.d.winner));
        app_finish(1, -1, "Sieg", b);
    } else if (G.d.winner == 0)
        app_finish(1, (G.d.turns + 2) / 2, "Gewonnen", "Der gegnerische Magier ist besiegt.");
    else app_finish(0, 0, "Verloren", "Dein Magier ist besiegt.");
    return 1;
}

static void ai_step(void)
{
    Act a;
    if (app_over() || G.d.turn != 1 || G.two) return;
    a = cd_ai(&G.d, app_level());
    cd_apply(&G.d, a, "Gegner");
    G.sel_kind = 0;
    if (check_end()) return;
    app_save();
    app_redraw();                       /* draw() schedules the next step */
}

static void do_act(Act a)
{
    app_mark_dirty_start();
    cd_apply(&G.d, a, pname(G.d.turn));
    G.sel_kind = 0;
    if (check_end()) return;
    app_save();
    app_redraw();
}

static void tap(int x, int y)
{
    int me = viewer(), i, p;
    Act a;
    if (G.zoom) { G.zoom = 0; app_redraw_full(); return; }
    if (G.cover) {
        if (ui_inside(x, y, SW / 2 - 250, 1100, 500, 130)) { G.cover = 0; app_save(); app_redraw_full(); }
        return;
    }
    if (y >= HAND_Y) {
        const Side *s = &G.d.s[me];
        i = (x - (SW / 2 - s->nhand * HSLOT / 2)) / HSLOT;
        if (x < SW / 2 - s->nhand * HSLOT / 2 || i >= s->nhand) return;
        if (G.sel_kind == 1 && G.sel == i) G.sel_kind = 0;
        else { G.sel_kind = 1; G.sel = i; }
        app_redraw();
        return;
    }
    if (y >= MID && y < OWN_ROW && G.sel_kind) {
        int bx = SW - UI_PAD - BTN_W, h = OWN_ROW - MID - 8;
        if (ui_inside(x, y, bx, MID + h - 96, BTN_W, 80) || x < UI_PAD + 210) {
            G.zoom = selected_card() + 1; app_redraw_full(); return;
        }
        if (G.sel_kind == 1 && human() && ui_inside(x, y, bx, MID + 30, BTN_W, 110)) {
            Act play = { A_PLAY, (signed char)G.sel, -1 };
            if (!cd_needs_target(G.d.s[me].hand[G.sel]) && cd_target_ok(&G.d, play)) do_act(play);
        }
        return;
    }
    if (y >= FOE_BAR && y < FOE_BAR + BAR_H) { if (target_act(T_MAGE, &a)) do_act(a); return; }
    for (p = 0; p < 2; p++) {
        int side = p ? me : !me, ry = p ? OWN_ROW : FOE_ROW;
        if (y < ry || y >= ry + ROW_H) continue;
        i = (x - row_x(G.d.s[side].nb, 0)) / SLOT;
        if (x < row_x(G.d.s[side].nb, 0) || i >= G.d.s[side].nb) break;
        if (target_act(side == me ? 10 + i : i, &a)) { do_act(a); return; }
        if (G.sel_kind == 2 && G.sel_side == side && G.sel == i) G.sel_kind = 0;
        else { G.sel_kind = 2; G.sel_side = side; G.sel = i; }
        app_redraw();
        return;
    }
    if (G.sel_kind) { G.sel_kind = 0; app_redraw(); }
}

static const char *a1(int *dis) { *dis = !human(); return "Zug beenden"; }
static void end_turn(void)
{
    Act a = { A_END, 0, -1 };
    G.zoom = 0;
    if (G.two) G.cover = 1;
    do_act(a);
}
static const char *a2(int *dis) { *dis = !human(); return "Aufgeben"; }
static void resign(int yes)
{
    if (!yes) return;
    G.d.winner = !viewer();
    check_end();
}
static void on_a2(void) { ui_ask("Aufgeben?", "Das Duell gilt dann als verloren.", "Ja", "Nein", resign); }

static int menu(UiMenuItem *it)
{
    static char a[64], b[64];
    snprintf(a, sizeof a, "Dein Deck: %s (\xC3\xA4ndern)", opt_mine < 4 ? deck_names[opt_mine] : "Zufall");
    snprintf(b, sizeof b, "Gegnerdeck: %s (\xC3\xA4ndern)", opt_foe < 4 ? deck_names[opt_foe] : "Zufall");
    it[0].id = 1; it[0].label = a; it[0].enabled = 1;
    it[1].id = 2; it[1].label = b; it[1].enabled = 1;
    return 2;
}

static void on_menu(int id)
{
    char s[160];
    FILE *f;
    int *o = id == 1 ? &opt_mine : &opt_foe;
    *o = (*o + 1) % 5;
    if ((f = fopen(ui_save_path("kartenduell.opt"), "w"))) { fprintf(f, "%d %d\n", opt_mine, opt_foe); fclose(f); }
    snprintf(s, sizeof s, "%s: %s - gilt ab dem n\xC3\xA4" "chsten Spiel.", id == 1 ? "Dein Deck" : "Gegnerdeck",
             *o < 4 ? deck_names[*o] : "Zufall");
    ui_toast(s, 1800);
}

static const AppDef def = {
    .title = "Kartenduell", .file = "kartenduell.sav", .magic = 0x4B415231, .rules = rules,
    .levels = levels, .nlevels = 4, .def_level = 1, .state = &G, .size = sizeof G,
    .score_unit = "Z\xC3\xBCge", .init = init, .new_game = new_game, .draw = draw_all, .tap = tap,
    .a1 = a1, .on_a1 = end_turn, .a2 = a2, .on_a2 = on_a2, .menu = menu, .on_menu = on_menu,
};

int main(void) { app_run(&def); return 0; }
