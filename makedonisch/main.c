/* Makedonisch lernen (Mazedonisch fuer Deutschsprachige) - PocketBook Verse Pro. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "data.h"
#include "logic.h"
#include "recog.h"
#include "ui.h"

#define SAVEFILE "makedonisch.sav"

static Save SV;
static Lesson LS;

enum { SC_HOME, SC_UNIT, SC_LIST, SC_LESSON, SC_RESULT, SC_ALPHA, SC_LETTER };
enum { TAB_PATH, TAB_PRACTICE, TAB_GOALS, TAB_PROFILE };
enum { LIST_NOTE, LIST_WORDS, LIST_AWARDS, LIST_RULES };
static int scr, tab, cur_unit, cur_letter, list_kind, prev_scr;
static int path_scroll, list_scroll, TABH, TABY, STRIP_H, TODAY;

/* fonts for Cyrillic text (device font, or DejaVu if it was copied to the reader) */
static ifont *CF_HUGE, *CF_BIG, *CF_CARD, *CF_MID, *CF_SM;
#define NICE_MAX 0x7fffffff

/* ================================================================== */
/* helpers                                                             */
/* ================================================================== */
static int hour_now(void)
{
    time_t t = time(NULL);
    struct tm tm;
    localtime_r(&t, &tm);
    return tm.tm_hour;
}

static unsigned seed_now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return (unsigned)(ts.tv_sec * 2654435761u ^ ts.tv_nsec);
}

static void save_now(void) { sv_save(&SV, ui_save_path(SAVEFILE)); }

static void fonts_open(void)
{
    const char *r = DEFAULTFONT, *b = DEFAULTFONTB;
    if (SV.set_font == 1 && access("/mnt/ext1/system/fonts/DejaVuSans.ttf", R_OK) == 0) { r = "DejaVuSans"; b = "DejaVuSans-Bold"; }
    (void)r;
    CF_HUGE = OpenFont(b, SH / 8, 1);
    CF_BIG = OpenFont(b, SH / 14, 1);
    CF_CARD = OpenFont(b, SH / 21, 1);
    CF_MID = OpenFont(r, SH / 24, 1);
    CF_SM = OpenFont(b, SH / 36, 1);
}

typedef struct { short x, y, w, h, id, arg; } Hit;
#define MAXHIT 160
static Hit hits[MAXHIT];
static int nhits;
enum { H_NONE, H_TAB, H_UNIT, H_LESSON, H_PRACT, H_BTN, H_OPT, H_KEY, H_TILE_B, H_TILE_A, H_LETTER, H_ROW, H_NEXT };
static void hit_clear(void) { nhits = 0; }
static void hit_add(int x, int y, int w, int h, int id, int arg)
{
    if (nhits < MAXHIT) { Hit *t = &hits[nhits++]; t->x = (short)x; t->y = (short)y; t->w = (short)w; t->h = (short)h; t->id = (short)id; t->arg = (short)arg; }
}
static int hit_at(int px, int py, int *arg)
{
    int i;
    for (i = nhits - 1; i >= 0; i--)
        if (ui_inside(px, py, hits[i].x, hits[i].y, hits[i].w, hits[i].h)) { if (arg) *arg = hits[i].arg; return hits[i].id; }
    return H_NONE;
}

static void txt(int x, int y, int w, int h, const char *s, ifont *f, int color, int flags)
{
    SetFont(f, color);
    DrawTextRect(x, y, w, h, (char *)s, flags | DOTS);
}
static int twidth(const char *s, ifont *f) { SetFont(f, BLACK); return StringWidth((char *)s); }

/* ---- small icons ------------------------------------------------------ */
static void heart_shape(int cx, int cy, int r, int col)
{
    int xs[3] = { cx - 2 * r + 1, cx + 2 * r - 1, cx }, ys[3] = { cy - r / 4, cy - r / 4, cy + 2 * r };
    ui_fill_circle(cx - r, cy - r / 2, r, col);
    ui_fill_circle(cx + r, cy - r / 2, r, col);
    ui_fill_poly(xs, ys, 3, col);
}
static void heart(int cx, int cy, int r, int filled)
{
    heart_shape(cx, cy, r, BLACK);
    if (!filled) heart_shape(cx, cy, r - 3 > 2 ? r - 3 : 2, WHITE);
}
static void flame(int cx, int cy, int r, int col)
{
    int xs[7] = { cx, cx + r * 6 / 10, cx + r * 8 / 10, cx + r * 4 / 10, cx, cx - r * 5 / 10, cx - r * 7 / 10 };
    int ys[7] = { cy - r * 13 / 10, cy - r * 3 / 10, cy + r * 4 / 10, cy + r, cy + r, cy + r * 5 / 10, cy - r * 2 / 10 };
    ui_fill_poly(xs, ys, 7, col);
    ui_fill_circle(cx, cy + r * 5 / 10, r * 3 / 10, col == BLACK ? WHITE : BLACK);
}
static void check_mark(int x, int y, int s, int col)
{
    ui_thick_line(x, y + s * 55 / 100, x + s * 38 / 100, y + s * 90 / 100, s / 7 + 2, col);
    ui_thick_line(x + s * 38 / 100, y + s * 90 / 100, x + s, y + s * 10 / 100, s / 7 + 2, col);
}
static void lock_icon(int cx, int cy, int s, int col)
{
    ui_ring(cx, cy - s / 5, s / 3, s / 8 + 1, col);
    ui_round_rect(cx - s / 2, cy - s / 8, s, s * 7 / 10, s / 8, 0, col, col);
}
static void progress_bar(int x, int y, int w, int h, int val, int max)
{
    int fw;
    ui_round_rect(x, y, w, h, h / 2, 3, BLACK, WHITE);
    if (max <= 0) return;
    if (val > max) val = max;
    fw = (w - 8) * val / max;
    if (fw > 0) ui_round_rect(x + 4, y + 4, fw < h - 8 ? h - 8 : fw, h - 8, (h - 8) / 2, 0, BLACK, BLACK);
}
static void medal(int cx, int cy, int r, int earned)
{
    if (earned) {
        ui_fill_circle(cx, cy, r, BLACK);
        ui_shape(UI_SH_STAR, 0, cx, cy, r * 6 / 10);
    } else {
        ui_ring(cx, cy, r, 4, UI_GREY);
        lock_icon(cx, cy + r / 8, r * 8 / 10, UI_GREY);
    }
}

static void paint(void);
static void redraw(void) { paint(); PartialUpdate(0, 0, SW, SH); }
static void redraw_full(void) { paint(); FullUpdate(); }

/* ================================================================== */
/* scrolling list rows (notes, word lists, awards)                      */
/* ================================================================== */
enum { R_HEAD, R_TEXT, R_WORD, R_AWARD, R_GAP };
typedef struct { unsigned char kind, flag; short h; char a[120], b[160], c[60], d[120]; } Row;
#define MAXROWS 900
static Row rows[MAXROWS];
static int nrows, rows_h;
static char list_title[100];

static int dia_on(const char *d) { return d && d[0] && !SV.set_nodia; }

static Row *row_add(int kind, int h)
{
    Row *r;
    if (nrows >= MAXROWS) return &rows[MAXROWS - 1];
    r = &rows[nrows++];
    memset(r, 0, sizeof *r);
    r->kind = (unsigned char)kind; r->h = (short)h;
    return r;
}

static void add_wrapped(const char *text, ifont *f, int width, int lh, int kind)
{
    const char *p = text;
    while (*p) {
        char line[160];
        int n = 0, lastsp = -1, w;
        const char *q = p;
        while (*q && *q != '\n') {
            int clen = ((unsigned char)*q >= 0xC0) ? ((unsigned char)*q >= 0xE0 ? 3 : 2) : 1;
            if (n + clen >= (int)sizeof line - 1) break;
            memcpy(line + n, q, clen); n += clen; q += clen;
            line[n] = 0;
            if (*(q - clen) == ' ') lastsp = n - 1;
            w = twidth(line, f);
            if (w > width) {
                if (lastsp > 0) { n = lastsp; q = p + n; while (*q == ' ') q++; line[n] = 0; }
                else { n -= clen; q -= clen; line[n] = 0; }
                break;
            }
        }
        line[n] = 0;
        if (n > 0) { Row *r = row_add(kind, lh); snprintf(r->a, sizeof r->a, "%s", line); }
        p = q;
        while (*p == ' ') p++;
        if (*p == '\n') { p++; row_add(R_GAP, lh / 2); }
    }
}

static void build_list(int kind, int unit)
{
    int i;
    nrows = 0;
    list_kind = kind;
    if (kind == LIST_NOTE) {
        const Unit *u = &mk_units[unit];
        snprintf(list_title, sizeof list_title, "%s", u->title);
        add_wrapped(u->note[0] ? u->note : "F\xC3\xBCr diese Einheit gibt es keinen Hinweis.", F_TEXT, SW - 2 * UI_PAD, SH / 34, R_TEXT);
    } else if (kind == LIST_WORDS) {
        const Unit *u = &mk_units[unit];
        snprintf(list_title, sizeof list_title, "W\xC3\xB6rter: %s", u->title);
        for (i = u->w0; i < u->w1; i++) {
            Row *r = row_add(R_WORD, SH / 13);
            snprintf(r->a, sizeof r->a, "%s", mk_words[i].mk);
            snprintf(r->b, sizeof r->b, "%s", mk_words[i].de);
            snprintf(r->c, sizeof r->c, "%s", mk_words[i].tr);
            if (dia_on(mk_words[i].dia)) snprintf(r->d, sizeof r->d, "\xD0\xA1\xD1\x82\xD1\x80\xD1\x83\xD0\xBC\xD0\xB8\xD1\x86\xD0\xB0: %s", mk_words[i].dia);
            r->flag = SV.box[i] >= 3 ? 2 : (SV.box[i] >= 1 ? 1 : 0);
        }
        if (u->s1 > u->s0) {
            Row *h = row_add(R_HEAD, SH / 16);
            snprintf(h->a, sizeof h->a, "S\xC3\xA4tze");
            for (i = u->s0; i < u->s1; i++) {
                Row *r = row_add(R_WORD, dia_on(mk_sents[i].dia) ? SH / 6 : SH / 8);
                snprintf(r->a, sizeof r->a, "%s", mk_sents[i].mk);
                snprintf(r->b, sizeof r->b, "%s", mk_sents[i].de);
                snprintf(r->c, sizeof r->c, "%s", mk_sents[i].tr);
                if (dia_on(mk_sents[i].dia)) snprintf(r->d, sizeof r->d, "\xD0\xA1\xD1\x82\xD1\x80\xD1\x83\xD0\xBC\xD0\xB8\xD1\x86\xD0\xB0: %s", mk_sents[i].dia);
                r->flag = 3;
            }
        }
    } else if (kind == LIST_AWARDS) {
        int n = award_count(), got = 0;
        for (i = 0; i < n; i++) if (SV.aw[i]) got++;
        snprintf(list_title, sizeof list_title, "Auszeichnungen %d/%d", got, n);
        for (i = 0; i < n; i++) {
            int cur, max;
            Row *r = row_add(R_AWARD, SH / 11);
            award_progress(&SV, i, &cur, &max);
            snprintf(r->a, sizeof r->a, "%s", award_info(i)->name);
            snprintf(r->b, sizeof r->b, "%s", award_info(i)->desc);
            if (SV.aw[i]) snprintf(r->c, sizeof r->c, "erreicht");
            else snprintf(r->c, sizeof r->c, "%d / %d", cur, max);
            r->flag = SV.aw[i] ? 1 : 0;
        }
    } else {
        snprintf(list_title, sizeof list_title, "So funktioniert's");
        add_wrapped(
            "Du lernst Mazedonisch (Nordmazedonien) von null bis etwa B2, mit kyrillischer Schrift.\n"
            "Der Lernpfad besteht aus Einheiten. Jede Einheit hat Lektionen: neue W\xC3\xB6rter, S\xC3\xA4tze und Grammatik, "
            "am Ende ein Test. Die erste Lektion ist immer offen; die n\xC3\xA4" "chste Einheit \xC3\xB6" "ffnet sich nach zwei geschafften Lektionen.\n"
            "Am Ende jeder Stufe (A1, A2, B1, B2) wartet ein Abschlusstest mit Zertifikat.\n"
            "Fehler kosten Herzen (5 pro Lektion). Falsche Aufgaben kommen am Ende noch einmal. Ohne Herzen musst du die Lektion wiederholen. "
            "Im Men\xC3\xBC kannst du die Herzen ausschalten.\n"
            "XP bekommst du f\xC3\xBCr richtige Antworten. Wer jeden Tag lernt, baut eine Serie auf; alle 7 Tage gibt es einen Eisschutz, "
            "der einen verpassten Tag verzeiht.\n"
            "\xC3\x9C" "ben: W\xC3\xB6rter wiederholen (Abstands-Wiederholung), Blitzrunde, Buchstaben mit dem Finger schreiben, Lesetraining und W\xC3\xB6rter tippen.\n"
            "Ziele: drei Tagesaufgaben pro Tag und viele Auszeichnungen.\n"
            "Schreiben mit dem Finger: Schreibe den Buchstaben gro\xC3\x9F in das Feld. Zuerst mit Vorlage zum Nachspuren, sp\xC3\xA4ter aus dem Ged\xC3\xA4" "chtnis.\n"
            "Hinweis: Ton gibt es nicht. Die Lautschrift unter den W\xC3\xB6rtern hilft bei der Aussprache; die Betonung liegt im Mazedonischen meist auf der drittletzten Silbe.",
            F_TEXT, SW - 2 * UI_PAD, SH / 34, R_TEXT);
    }
    rows_h = 0;
    for (i = 0; i < nrows; i++) rows_h += rows[i].h;
    list_scroll = 0;
}

static int list_view_h(void) { return SH - UI_TB - 8 - UI_PAD; }

static void draw_list(void)
{
    int y = UI_TB + 8 - list_scroll, i, vy0 = UI_TB + 4, vy1 = SH - UI_PAD;
    FillArea(0, UI_TB, SW, SH - UI_TB, WHITE);
    for (i = 0; i < nrows; i++) {
        Row *r = &rows[i];
        if (y + r->h > vy0 && y < vy1) {
            switch (r->kind) {
              case R_HEAD:
                txt(UI_PAD, y, SW - 2 * UI_PAD, r->h, r->a, F_BOLD, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
                FillArea(UI_PAD, y + r->h - 4, SW - 2 * UI_PAD, 2, UI_GREY);
                break;
              case R_TEXT:
                txt(UI_PAD, y, SW - 2 * UI_PAD, r->h, r->a, F_TEXT, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
                break;
              case R_WORD:
                if (r->flag == 3) {
                    txt(UI_PAD, y + 2, SW - 2 * UI_PAD, r->h * 38 / 100, r->a, CF_SM, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
                    if (r->d[0]) {
                        txt(UI_PAD, y + 2, SW - 2 * UI_PAD, r->h * 26 / 100, r->a, CF_SM, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
                        txt(UI_PAD, y + r->h * 26 / 100, SW - 2 * UI_PAD, r->h * 24 / 100, r->d, CF_SM, UI_GREY_DARK, ALIGN_LEFT | VALIGN_MIDDLE);
                        txt(UI_PAD, y + r->h * 50 / 100, SW - 2 * UI_PAD, r->h * 20 / 100, r->c, F_SMALL, UI_GREY_DARK, ALIGN_LEFT | VALIGN_MIDDLE);
                        txt(UI_PAD, y + r->h * 70 / 100, SW - 2 * UI_PAD, r->h * 28 / 100, r->b, F_TEXT, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
                    } else {
                    txt(UI_PAD, y + r->h * 38 / 100, SW - 2 * UI_PAD, r->h * 28 / 100, r->c, F_SMALL, UI_GREY_DARK, ALIGN_LEFT | VALIGN_MIDDLE);
                    txt(UI_PAD, y + r->h * 66 / 100, SW - 2 * UI_PAD, r->h * 30 / 100, r->b, F_TEXT, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
                    }
                } else {
                    int half = (SW - 2 * UI_PAD) * 52 / 100;
                    txt(UI_PAD + 40, y, half - 40, r->h * 62 / 100, r->a, CF_MID, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
                    txt(UI_PAD + 40, y + r->h * 58 / 100, half - 40, r->h * 40 / 100, r->c, F_SMALL, UI_GREY_DARK, ALIGN_LEFT | VALIGN_TOP);
                    if (r->d[0]) {
                        txt(UI_PAD + half + 10, y, SW - 2 * UI_PAD - half - 10, r->h * 52 / 100, r->b, F_BOLD, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
                        txt(UI_PAD + half + 10, y + r->h * 50 / 100, SW - 2 * UI_PAD - half - 10, r->h * 48 / 100, r->d, CF_SM, UI_GREY_DARK, ALIGN_LEFT | VALIGN_MIDDLE);
                    } else
                    txt(UI_PAD + half + 10, y, SW - 2 * UI_PAD - half - 10, r->h, r->b, F_BOLD, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
                    ui_fill_circle(UI_PAD + 12, y + r->h / 2, 8, r->flag == 2 ? BLACK : (r->flag == 1 ? UI_GREY : WHITE));
                    if (r->flag == 0) ui_ring(UI_PAD + 12, y + r->h / 2, 8, 2, UI_GREY);
                }
                FillArea(UI_PAD, y + r->h - 2, SW - 2 * UI_PAD, 1, UI_GREY_LIGHT);
                break;
              case R_AWARD:
                medal(UI_PAD + 44, y + r->h / 2, 38, r->flag);
                txt(UI_PAD + 104, y + 4, SW - 2 * UI_PAD - 300, r->h * 40 / 100, r->a, F_BOLD, r->flag ? BLACK : UI_GREY_DARK, ALIGN_LEFT | VALIGN_MIDDLE);
                txt(UI_PAD + 104, y + r->h * 42 / 100, SW - 2 * UI_PAD - 120, r->h * 56 / 100, r->b, F_SMALL, UI_GREY_DARK, ALIGN_LEFT | VALIGN_TOP);
                txt(SW - UI_PAD - 190, y + 4, 190, r->h * 40 / 100, r->c, F_TEXT, r->flag ? BLACK : UI_GREY_DARK, ALIGN_RIGHT | VALIGN_MIDDLE);
                FillArea(UI_PAD, y + r->h - 2, SW - 2 * UI_PAD, 1, UI_GREY_LIGHT);
                break;
              default: break;
            }
        }
        y += r->h;
    }
    if (rows_h > list_view_h()) {      /* scroll bar */
        int th = list_view_h(), bh = th * th / rows_h, by = UI_TB + 8 + (th - bh) * list_scroll / (rows_h - th);
        FillArea(SW - 8, UI_TB + 8, 4, th, UI_GREY_LIGHT);
        FillArea(SW - 10, by, 8, bh, UI_GREY_DARK);
    }
}

static void list_scroll_by(int dy)
{
    int max = rows_h - list_view_h();
    if (max < 0) max = 0;
    list_scroll += dy;
    if (list_scroll < 0) list_scroll = 0;
    if (list_scroll > max) list_scroll = max;
    redraw();
}

/* ================================================================== */
/* home: learning path                                                 */
/* ================================================================== */
typedef struct { short kind, idx; } PRow;
static PRow prow[96];
static int nprow, path_h;

static int prow_h(const PRow *r) { return r->kind == 0 ? SH / 15 : SH / 10; }

static void build_path(void)
{
    int u, last_level = -1;
    nprow = 0;
    for (u = 0; u < mk_nunits && nprow < 90; u++) {
        if (mk_units[u].level != last_level) {
            last_level = mk_units[u].level;
            prow[nprow].kind = 0; prow[nprow].idx = (short)last_level; nprow++;
        }
        prow[nprow].kind = 1; prow[nprow].idx = (short)u; nprow++;
    }
    path_h = 0;
    for (u = 0; u < nprow; u++) path_h += prow_h(&prow[u]);
}

static int path_view_top(void) { return UI_TB + STRIP_H; }
static int path_view_h(void) { return TABY - path_view_top(); }

static void path_scroll_to_unit(int unit)
{
    int i, y = 0;
    for (i = 0; i < nprow; i++) {
        if (prow[i].kind == 1 && prow[i].idx == unit) { path_scroll = y - path_view_h() / 3; break; }
        y += prow_h(&prow[i]);
    }
    if (path_scroll > path_h - path_view_h()) path_scroll = path_h - path_view_h();
    if (path_scroll < 0) path_scroll = 0;
}

static void draw_strip(void)
{
    int sx = UI_PAD, y = UI_TB, streak = sv_streak_now(&SV, TODAY), bx;
    char b[64];
    FillArea(0, y, SW, STRIP_H, WHITE);
    flame(sx + 26, y + STRIP_H / 2 - 4, 22, streak > 0 ? BLACK : UI_GREY);
    snprintf(b, sizeof b, "%d", streak);
    txt(sx + 62, y, 90, STRIP_H, b, F_TITLE, streak > 0 ? BLACK : UI_GREY_DARK, ALIGN_LEFT | VALIGN_MIDDLE);
    bx = sx + 170;
    snprintf(b, sizeof b, "Tagesziel  %d / %d XP", SV.day_xp > SV.goal ? SV.goal : SV.day_xp, SV.goal);
    txt(bx, y + 6, SW - bx - UI_PAD, STRIP_H / 2 - 4, b, F_TEXT, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
    progress_bar(bx, y + STRIP_H / 2 + 2, SW - bx - UI_PAD, STRIP_H / 3, SV.day_xp, SV.goal);
    FillArea(0, y + STRIP_H - 2, SW, 2, UI_GREY_LIGHT);
}

static void draw_path(void)
{
    int top = path_view_top(), bot = TABY, y = top - path_scroll, i, nx, nl, rec = unit_next(&SV, &nl);
    (void)nx;
    FillArea(0, top, SW, bot - top, WHITE);
    for (i = 0; i < nprow; i++) {
        int h = prow_h(&prow[i]);
        if (y + h > top && y < bot) {
            if (prow[i].kind == 0) {
                int lv = prow[i].idx, d, t;
                char b[80];
                level_progress(&SV, lv, &d, &t);
                snprintf(b, sizeof b, "%s  \xC2\xB7  %s", mk_level_names[lv], mk_level_titles[lv]);
                txt(UI_PAD, y, SW - 2 * UI_PAD - 260, h, b, F_TITLE, BLACK, ALIGN_LEFT | VALIGN_BOTTOM);
                snprintf(b, sizeof b, "%d / %d", d, t);
                txt(SW - UI_PAD - 250, y, 250, h - 6, b, F_TEXT, UI_GREY_DARK, ALIGN_RIGHT | VALIGN_BOTTOM);
                FillArea(UI_PAD, y + h - 4, SW - 2 * UI_PAD, 3, BLACK);
            } else {
                int u = prow[i].idx, nlsn = unit_nlessons(u), done = unit_done(&SV, u), locked = !unit_unlocked(&SV, u), k;
                int cx = UI_PAD + 62, cy = y + h / 2, r = h * 36 / 100, full = done == nlsn;
                const Unit *un = &mk_units[u];
                char b[16];
                if (u == rec) ui_round_rect(UI_PAD, y + 4, SW - 2 * UI_PAD, h - 8, 14, 4, BLACK, WHITE);
                if (locked) { ui_ring(cx, cy, r, 4, UI_GREY); lock_icon(cx, cy + 2, r, UI_GREY); }
                else if (full) { ui_fill_circle(cx, cy, r, BLACK); check_mark(cx - r / 2, cy - r / 3, r, WHITE); }
                else if (un->kind == UK_EXAM) { ui_ring(cx, cy, r, 5, BLACK); ui_shape(UI_SH_STAR, 0, cx, cy, r * 6 / 10); }
                else {
                    ui_ring(cx, cy, r, 5, BLACK);
                    snprintf(b, sizeof b, "%d", done);
                    txt(cx - r, cy - r, 2 * r, 2 * r, b, F_BOLD, BLACK, ALIGN_CENTER | VALIGN_MIDDLE);
                }
                txt(UI_PAD + 128, y + 8, SW - 2 * UI_PAD - 128 - nlsn * 40 - 24, h * 48 / 100, un->title, F_BOLD, locked ? UI_GREY_DARK : BLACK, ALIGN_LEFT | VALIGN_BOTTOM);
                txt(UI_PAD + 128, y + h * 52 / 100, SW - 2 * UI_PAD - 128 - nlsn * 40 - 24, h * 40 / 100, un->title_mk, CF_SM, locked ? UI_GREY : UI_GREY_DARK, ALIGN_LEFT | VALIGN_TOP);
                for (k = 0; k < nlsn; k++) {
                    int sx = SW - UI_PAD - 20 - (nlsn - k) * 40 + 10, sy = cy;
                    if (SV.les[u] & (1 << (4 + k))) ui_shape(UI_SH_STAR, 2, sx + 14, sy, 15);
                    else if (SV.les[u] & (1 << k)) ui_fill_circle(sx + 14, sy, 11, BLACK);
                    else { ui_fill_circle(sx + 14, sy, 11, locked ? UI_GREY_LIGHT : BLACK); ui_fill_circle(sx + 14, sy, 7, WHITE); }
                }
                if (y + h - 8 > top + 10 && y + 8 < bot - 10) hit_add(UI_PAD, y < top ? top : y, SW - 2 * UI_PAD, (y + h > bot ? bot : y + h) - (y < top ? top : y), H_UNIT, u);
            }
        }
        y += h;
    }
    if (path_h > path_view_h()) {
        int th = path_view_h(), bh = th * th / path_h, by = top + (th - bh) * path_scroll / (path_h - th);
        FillArea(SW - 8, top, 4, th, UI_GREY_LIGHT);
        FillArea(SW - 10, by, 8, bh, UI_GREY_DARK);
    }
}

static void path_scroll_by(int dy)
{
    int max = path_h - path_view_h();
    if (max < 0) max = 0;
    path_scroll += dy;
    if (path_scroll < 0) path_scroll = 0;
    if (path_scroll > max) path_scroll = max;
    redraw();
}

/* ---- tab bar ------------------------------------------------------------ */
static void draw_tabs(void)
{
    static const char *const names[4] = { "Lernpfad", "\xC3\x9C" "ben", "Ziele", "Profil" };
    int i, gap = 12, w = (SW - 2 * UI_PAD - 3 * gap) / 4;
    FillArea(0, TABY, SW, SH - TABY, WHITE);
    FillArea(0, TABY, SW, 3, BLACK);
    for (i = 0; i < 4; i++) {
        int x = UI_PAD + i * (w + gap);
        ui_button(x, TABY + 14, w, TABH - 14 - UI_PAD / 2, names[i], F_BOLD, i == tab ? UI_PRIMARY : UI_NORMAL);
        hit_add(x, TABY, w, TABH, H_TAB, i);
    }
}

/* ---- practice tab ---------------------------------------------------------- */
static void card_button(int x, int y, int w, int h, const char *title, const char *sub, int id, int arg, int enabled)
{
    ui_round_rect(x, y, w, h, 18, 3, enabled ? BLACK : UI_GREY, WHITE);
    txt(x + 28, y + 12, w - 120, h * 46 / 100, title, F_TITLE, enabled ? BLACK : UI_GREY_DARK, ALIGN_LEFT | VALIGN_MIDDLE);
    txt(x + 28, y + h * 50 / 100, w - 120, h * 44 / 100, sub, F_TEXT, UI_GREY_DARK, ALIGN_LEFT | VALIGN_TOP);
    ui_thick_line(x + w - 62, y + h / 2 - 18, x + w - 38, y + h / 2, 5, enabled ? BLACK : UI_GREY);
    ui_thick_line(x + w - 38, y + h / 2, x + w - 62, y + h / 2 + 18, 5, enabled ? BLACK : UI_GREY);
    hit_add(x, y, w, h, id, arg);
}

static void draw_practice(void)
{
    int y = UI_TB + 24, h = (TABY - y - 20 - 5 * 14) / 6, x = UI_PAD, w = SW - 2 * UI_PAD, known = sv_words_known(&SV);
    char b[100];
    FillArea(0, UI_TB, SW, TABY - UI_TB, WHITE);
    snprintf(b, sizeof b, "F\xC3\xA4llig: %d W\xC3\xB6rter  \xC2\xB7  gelernt: %d", sv_words_due(&SV, TODAY), known);
    card_button(x, y, w, h, "W\xC3\xB6rter wiederholen", b, H_PRACT, LM_REVIEW, known >= 4); y += h + 14;
    snprintf(b, sizeof b, "60 Sekunden, so viele wie m\xC3\xB6glich  \xC2\xB7  Bestwert: %d", SV.blitz_best);
    card_button(x, y, w, h, "Blitzrunde", b, H_PRACT, LM_BLITZ, known >= 8); y += h + 14;
    card_button(x, y, w, h, "Buchstaben schreiben", "Mit dem Finger auf dem Bildschirm", H_PRACT, LM_LETTERS, 1); y += h + 14;
    card_button(x, y, w, h, "Lesetraining", "Kyrillisch lesen: Buchstaben und W\xC3\xB6rter", H_PRACT, LM_READ, 1); y += h + 14;
    card_button(x, y, w, h, "W\xC3\xB6rter tippen", "Mit der kyrillischen Tastatur", H_PRACT, LM_TYPE, known >= 6); y += h + 14;
    card_button(x, y, w, h, "Alphabet-Tabelle", "Alle 31 Buchstaben mit Aussprache", H_PRACT, 100, 1);
}

/* ---- goals tab -------------------------------------------------------------- */
static void draw_goals(void)
{
    int y = UI_TB + 24, w = SW - 2 * UI_PAD, x = UI_PAD, nx, px, i, streak = sv_streak_now(&SV, TODAY);
    char b[160];
    const char *rank = sv_rank(SV.xp, &nx, &px);
    FillArea(0, UI_TB, SW, TABY - UI_TB, WHITE);
    /* rank */
    ui_round_rect(x, y, w, 170, 18, 3, BLACK, WHITE);
    snprintf(b, sizeof b, "Rang: %s", rank);
    txt(x + 28, y + 10, w - 56, 64, b, F_TITLE, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
    if (nx > 0) snprintf(b, sizeof b, "%d XP  \xC2\xB7  n\xC3\xA4" "chster Rang bei %d XP", SV.xp, nx);
    else snprintf(b, sizeof b, "%d XP  \xC2\xB7  h\xC3\xB6" "chster Rang erreicht", SV.xp);
    txt(x + 28, y + 76, w - 56, 36, b, F_TEXT, UI_GREY_DARK, ALIGN_LEFT | VALIGN_MIDDLE);
    progress_bar(x + 28, y + 120, w - 56, 32, nx > 0 ? SV.xp - px : 1, nx > 0 ? nx - px : 1);
    y += 170 + 20;
    /* daily goal + streak */
    ui_round_rect(x, y, w, 290, 18, 3, BLACK, WHITE);
    snprintf(b, sizeof b, "Tagesziel: %d / %d XP", SV.day_xp > SV.goal ? SV.goal : SV.day_xp, SV.goal);
    txt(x + 28, y + 10, w - 300, 60, b, F_BOLD, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
    ui_button(x + w - 250, y + 14, 222, 56, "Ziel \xC3\xA4ndern", F_TEXT, UI_NORMAL);
    hit_add(x + w - 250, y + 14, 222, 56, H_BTN, 1);
    progress_bar(x + 28, y + 80, w - 56, 32, SV.day_xp, SV.goal);
    flame(x + 52, y + 168, 26, streak > 0 ? BLACK : UI_GREY);
    snprintf(b, sizeof b, "Serie: %d %s  \xC2\xB7  Bestwert %d  \xC2\xB7  Eisschutz: %d", streak, streak == 1 ? "Tag" : "Tage", SV.best_streak, SV.freezes);
    txt(x + 100, y + 128, w - 120, 80, b, F_TEXT, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
    for (i = 0; i < 7; i++) {
        int cx = x + 60 + i * ((w - 120) / 6), cy = y + 244, active = (SV.act >> (6 - i)) & 1;
        ui_fill_circle(cx, cy, 20, active ? BLACK : UI_GREY_LIGHT);
        if (active) check_mark(cx - 9, cy - 9, 18, WHITE);
        if (i == 6) ui_ring(cx, cy, 25, 3, BLACK);
    }
    y += 290 + 20;
    /* quests */
    txt(x, y, w, 56, "Tagesaufgaben", F_TITLE, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
    y += 62;
    for (i = 0; i < 3; i++) {
        char q[100];
        ui_round_rect(x, y, w, 150, 18, SV.qdone[i] ? 5 : 3, BLACK, SV.qdone[i] ? UI_GREY_LIGHT : WHITE);
        quest_text(&SV, i, q, sizeof q);
        txt(x + 28, y + 10, w - 150, 70, q, F_BOLD, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
        snprintf(b, sizeof b, "%d / %d   \xC2\xB7   +10 XP", SV.qprog[i], SV.qtarget[i]);
        txt(x + 28, y + 80, w - 200, 30, b, F_SMALL, UI_GREY_DARK, ALIGN_LEFT | VALIGN_MIDDLE);
        progress_bar(x + 28, y + 112, w - 56, 26, SV.qprog[i], SV.qtarget[i]);
        if (SV.qdone[i]) { ui_fill_circle(x + w - 62, y + 42, 28, BLACK); check_mark(x + w - 76, y + 28, 28, WHITE); }
        y += 150 + 14;
    }
}

/* ---- profile tab -------------------------------------------------------------- */
static void draw_profile(void)
{
    int y = UI_TB + 20, w = SW - 2 * UI_PAD, x = UI_PAD, i, got = 0, rowh = 62;
    char a[80], b[80];
    int known = sv_words_known(&SV), strong = sv_words_strong(&SV);
    FillArea(0, UI_TB, SW, TABY - UI_TB, WHITE);
    for (i = 0; i < award_count(); i++) if (SV.aw[i]) got++;
    {
        struct { const char *k; char v[60]; } kv[7];
        snprintf(kv[0].v, 60, "%d von %d", known, mk_nwords);
        snprintf(kv[1].v, 60, "%d", strong);
        snprintf(kv[2].v, 60, "%d", SV.c[C_LESSONS]);
        snprintf(kv[3].v, 60, "%d %%", sv_accuracy(&SV));
        snprintf(kv[4].v, 60, "%d Tage", SV.best_streak);
        snprintf(kv[5].v, 60, "%d", SV.xp);
        snprintf(kv[6].v, 60, "%d von %d", got, award_count());
        kv[0].k = "W\xC3\xB6rter gelernt"; kv[1].k = "W\xC3\xB6rter gefestigt"; kv[2].k = "Lektionen geschafft";
        kv[3].k = "Genauigkeit"; kv[4].k = "L\xC3\xA4ngste Serie"; kv[5].k = "XP gesamt"; kv[6].k = "Auszeichnungen";
        for (i = 0; i < 7; i++) {
            txt(x + 12, y, w * 60 / 100, rowh, kv[i].k, F_TEXT, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
            txt(x + w * 55 / 100, y, w * 45 / 100 - 12, rowh, kv[i].v, F_BOLD, BLACK, ALIGN_RIGHT | VALIGN_MIDDLE);
            FillArea(x, y + rowh - 1, w, 1, UI_GREY_LIGHT);
            y += rowh;
        }
    }
    y += 16;
    txt(x, y, w, 50, "Fortschritt nach Stufe", F_BOLD, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
    y += 56;
    for (i = 0; i < 4; i++) {
        int d, t;
        level_progress(&SV, i, &d, &t);
        snprintf(a, sizeof a, "%s", mk_level_names[i]);
        snprintf(b, sizeof b, "%d %%%s", t ? d * 100 / t : 0, level_exam_passed(&SV, i) ? "  \xE2\x9C\x93" : "");
        txt(x + 12, y, 90, 50, a, F_BOLD, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
        progress_bar(x + 110, y + 8, w - 110 - 170, 34, d, t);
        txt(x + w - 160, y, 160, 50, b, F_TEXT, BLACK, ALIGN_RIGHT | VALIGN_MIDDLE);
        y += 62;
    }
    y += 14;
    {
        int bh = 100, bw = (w - 16) / 2;
        ui_button(x, y, bw, bh, "Auszeichnungen", F_BOLD, UI_PRIMARY);
        hit_add(x, y, bw, bh, H_BTN, 2);
        ui_button(x + bw + 16, y, bw, bh, "So funktioniert's", F_BOLD, UI_NORMAL);
        hit_add(x + bw + 16, y, bw, bh, H_BTN, 3);
    }
}

/* ================================================================== */
/* unit screen                                                         */
/* ================================================================== */
static int lesson_open(int u, int l)
{
    if (!unit_unlocked(&SV, u)) return 0;
    if (SV.unlock_all || l == 0) return 1;
    return (SV.les[u] & (1 << (l - 1))) != 0;
}

static void draw_unit(void)
{
    const Unit *u = &mk_units[cur_unit];
    int y = UI_TB + 14, w = SW - 2 * UI_PAD, x = UI_PAD, nl = unit_nlessons(cur_unit), l, rh = SH / 9;
    char b[100];
    FillArea(0, UI_TB, SW, SH - UI_TB, WHITE);
    snprintf(b, sizeof b, "%s  \xC2\xB7  %s", mk_level_names[u->level], mk_level_titles[u->level]);
    txt(x, y, w, 40, b, F_TEXT, UI_GREY_DARK, ALIGN_LEFT | VALIGN_MIDDLE);
    txt(x, y + 40, w, 70, u->title_mk, CF_MID, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
    y += 130;
    for (l = 0; l < nl; l++) {
        int open = lesson_open(cur_unit, l), done = (SV.les[cur_unit] & (1 << l)) != 0, gold = (SV.les[cur_unit] & (1 << (4 + l))) != 0;
        ui_round_rect(x, y, w, rh - 14, 18, open ? 4 : 3, open ? BLACK : UI_GREY, WHITE);
        if (!open) lock_icon(x + 62, y + (rh - 14) / 2, 46, UI_GREY);
        else if (done) { ui_fill_circle(x + 62, y + (rh - 14) / 2, 34, BLACK); check_mark(x + 48, y + (rh - 14) / 2 - 11, 28, WHITE); }
        else { ui_ring(x + 62, y + (rh - 14) / 2, 34, 4, BLACK); snprintf(b, sizeof b, "%d", l + 1); txt(x + 28, y, 68, rh - 14, b, F_BOLD, BLACK, ALIGN_CENTER | VALIGN_MIDDLE); }
        txt(x + 120, y + 8, w - 120 - 140, (rh - 14) * 55 / 100, unit_lesson_name(cur_unit, l), F_BOLD, open ? BLACK : UI_GREY_DARK, ALIGN_LEFT | VALIGN_BOTTOM);
        txt(x + 120, y + (rh - 14) * 58 / 100, w - 120 - 140, (rh - 14) * 36 / 100,
            !open ? "Noch gesperrt" : (gold ? "Fehlerfrei geschafft" : (done ? "Geschafft \xE2\x80\x93 nochmal \xC3\xBC" "ben" : "Bereit")),
            F_SMALL, UI_GREY_DARK, ALIGN_LEFT | VALIGN_TOP);
        if (gold) ui_shape(UI_SH_STAR, 2, x + w - 60, y + (rh - 14) / 2, 28);
        if (open) hit_add(x, y, w, rh - 14, H_LESSON, l);
        y += rh;
    }
    y += 6;
    {
        int bw = (w - 16) / 2, bh = 100;
        ui_button(x, y, bw, bh, "Hinweise", F_BOLD, UI_NORMAL);
        hit_add(x, y, bw, bh, H_BTN, 10);
        ui_button(x + bw + 16, y, bw, bh, "W\xC3\xB6rter ansehen", F_BOLD, UI_NORMAL);
        hit_add(x + bw + 16, y, bw, bh, H_BTN, 11);
    }
}

/* ================================================================== */
/* alphabet table and letter detail                                      */
/* ================================================================== */
static void draw_alpha(void)
{
    int cols = 5, cw = (SW - 2 * UI_PAD) / cols, ch = (SH - UI_TB - 2 * UI_PAD - 70) / 7, i;
    FillArea(0, UI_TB, SW, SH - UI_TB, WHITE);
    for (i = 0; i < MK_NLET; i++) {
        int x = UI_PAD + (i % cols) * cw, y = UI_TB + UI_PAD + (i / cols) * ch;
        char b[16];
        ui_round_rect(x + 5, y + 5, cw - 10, ch - 10, 14, SV.lwrote[i] ? 4 : 2, SV.lwrote[i] ? BLACK : UI_GREY, WHITE);
        snprintf(b, sizeof b, "%s %s", mk_letters[i].up, mk_letters[i].low);
        txt(x + 4, y + 10, cw - 8, (ch - 20) * 62 / 100, b, CF_MID, BLACK, ALIGN_CENTER | VALIGN_MIDDLE);
        txt(x + 8, y + 10 + (ch - 20) * 62 / 100, cw - 16, (ch - 20) * 34 / 100, mk_letters[i].tr, F_BOLD, UI_GREY_DARK, ALIGN_CENTER | VALIGN_MIDDLE);
        hit_add(x, y, cw, ch, H_LETTER, i);
    }
    txt(UI_PAD, UI_TB + UI_PAD + 7 * ch + 10, SW - 2 * UI_PAD, 60, "Tippe auf einen Buchstaben. Ein dicker Rahmen hei\xC3\x9Ft: schon von Hand geschrieben.", F_SMALL, UI_GREY_DARK, ALIGN_CENTER | VALIGN_MIDDLE);
}

static void draw_guide(int l, int c, int x, int y, int size, int col, int numbers)
{
    int s, ns = rc_nstrokes(l, c);
    for (s = 0; s < ns; s++) {
        float px[64], py[64];
        int n = rc_stroke(l, c, s, px, py, 64), i;
        for (i = 0; i + 1 < n; i++)
            ui_thick_line(x + px[i] * size / 100.0, y + py[i] * size / 100.0, x + px[i + 1] * size / 100.0, y + py[i + 1] * size / 100.0, size / 28.0 + 3, col);
        if (n > 0) {
            int sx = x + (int)(px[0] * size / 100.0), sy = y + (int)(py[0] * size / 100.0);
            ui_fill_circle(sx, sy, size / 28 + 5, BLACK);
            if (numbers) {
                char b[4];
                snprintf(b, sizeof b, "%d", s + 1);
                txt(sx - 24, sy - 46, 48, 40, b, F_SMALL, BLACK, ALIGN_CENTER | VALIGN_MIDDLE);
            }
        }
    }
}

static void draw_letter(void)
{
    const Letter *L = &mk_letters[cur_letter];
    int w = SW - 2 * UI_PAD, x = UI_PAD, y = UI_TB + 20, box = (w - 20) / 2;
    char b[200];
    FillArea(0, UI_TB, SW, SH - UI_TB, WHITE);
    ui_round_rect(x, y, box, box, 18, 3, UI_GREY, WHITE);
    ui_round_rect(x + box + 20, y, box, box, 18, 3, UI_GREY, WHITE);
    draw_guide(cur_letter, 0, x + box / 8, y + box / 8, box * 3 / 4, UI_GREY, 1);
    draw_guide(cur_letter, 1, x + box + 20 + box / 8, y + box / 8, box * 3 / 4, UI_GREY, 1);
    y += box + 20;
    snprintf(b, sizeof b, "%s  %s", L->up, L->low);
    txt(x, y, w / 2, 190, b, CF_HUGE, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
    snprintf(b, sizeof b, "Laut: %s", L->tr);
    txt(x + w / 2, y + 10, w / 2, 70, b, F_TITLE, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
    txt(x + w / 2, y + 80, w / 2, 90, L->sound, F_TEXT, UI_GREY_DARK, ALIGN_LEFT | VALIGN_TOP);
    y += 190;
    snprintf(b, sizeof b, "Beispiel: %s (%s) = %s", L->ex_mk, L->ex_tr, L->ex_de);
    txt(x, y, w, 70, b, CF_SM, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
    y += 100;
    ui_button(x, y, w, 110, "Schreiben \xC3\xBC" "ben", F_BOLD, UI_PRIMARY);
    hit_add(x, y, w, 110, H_BTN, 20);
}

/* ================================================================== */
/* lesson screens                                                      */
/* ================================================================== */
enum { ST_Q, ST_FB, ST_CARD };
static struct {
    int state, chosen, ok, attempts, pen, guide;
    char tiles[16][48];
    int ntiles, nans, ans[16];
    unsigned char used[16];
    char typed[64];
    RcInk ink;
} Q;
static time_t blitz_t0;
static int blitz_active, answers_since_save;
static char res_notes[8][120];
static int res_nnotes;

static const char *const kb_rows[3][11] = {
    { "\xD1\x99", "\xD1\x9A", "\xD0\xB5", "\xD1\x80", "\xD1\x82", "\xD1\x95", "\xD1\x83", "\xD0\xB8", "\xD0\xBE", "\xD0\xBF", "\xD1\x88" },
    { "\xD0\xB0", "\xD1\x81", "\xD0\xB4", "\xD1\x84", "\xD0\xB3", "\xD1\x85", "\xD1\x98", "\xD0\xBA", "\xD0\xBB", "\xD1\x87", "\xD1\x9C" },
    { "\xD0\xB7", "\xD1\x9F", "\xD1\x86", "\xD0\xB2", "\xD0\xB1", "\xD0\xBD", "\xD0\xBC", "\xD0\xB6", "\xD1\x93", NULL, NULL }
};

static const char *lesson_title(void)
{
    static const char *const pn[LM_NPRACTICE] = { "", "W\xC3\xB6rter wiederholen", "Blitzrunde", "Buchstaben schreiben", "Lesetraining", "W\xC3\xB6rter tippen" };
    if (LS.mode == LM_UNIT) return mk_units[LS.unit].title;
    return pn[LS.mode];
}

static void ex_begin(void)
{
    const Ex *e = les_cur(&LS);
    memset(&Q, 0, sizeof Q);
    if (!e) return;
    Q.state = e->kind == X_CARD ? ST_CARD : ST_Q;
    Q.chosen = -1;
    if (e->kind == X_TILES) Q.ntiles = ex_tiles(e, Q.tiles, 16);
    if (e->kind == X_WRITE) { rc_clear(&Q.ink); Q.guide = e->guide; }
}

static void blitz_timeout(void);

static void finish_lesson(void)
{
    char b[120];
    int score = LS.correct;
    if (blitz_active) { ClearTimer(blitz_timeout); blitz_active = 0; }
    les_finish(&LS, &SV, TODAY, hour_now(), score);
    res_nnotes = 0;
    while (res_nnotes < 8 && note_pop(b, sizeof b)) snprintf(res_notes[res_nnotes++], 120, "%s", b);
    save_now();
    scr = SC_RESULT;
    redraw_full();
}

static void blitz_timeout(void)
{
    blitz_active = 0;
    if (scr == SC_LESSON && LS.mode == LM_BLITZ) finish_lesson();
}

static void next_ex(void)
{
    if (!les_next(&LS)) { finish_lesson(); return; }
    ex_begin();
    redraw();
}

static void judge(int ok)
{
    les_answer(&LS, &SV, ok, TODAY);
    if (++answers_since_save >= 6) { answers_since_save = 0; save_now(); }
    Q.ok = ok;
    Q.state = ST_FB;
    if (LS.mode == LM_BLITZ) { next_ex(); return; }
    redraw();
}

/* text of option i of a pick exercise */
static void opt_label(const Ex *e, int i, char *out, int n, ifont **f)
{
    int v = e->opt[i];
    switch (e->sub) {
      case PK_MK2DE: snprintf(out, n, "%s", mk_words[v].de); *f = F_BOLD; break;
      case PK_DE2MK: snprintf(out, n, "%s", mk_words[v].mk); *f = CF_MID; break;
      case PK_TR: snprintf(out, n, "%s", mk_words[v].tr); *f = F_TITLE; break;
      case PK_LSOUND: snprintf(out, n, "%s", mk_letters[v].tr); *f = F_BIG; break;
      case PK_LFIND: snprintf(out, n, "%s", e->lower ? mk_letters[v].low : mk_letters[v].up); *f = CF_BIG; break;
      case PK_SENT: snprintf(out, n, "%s", mk_sents[v].de); *f = F_TEXT; break;
      default: {
        const Drill *d = &mk_drills[e->item];
        snprintf(out, n, "%s", v == 0 ? d->ans : v == 1 ? d->w1 : d->w2);
        *f = CF_MID;
      }
    }
}

static void drill_filled(const Drill *d, char *out, int n)
{
    const char *p = strstr(d->txt, "___");
    if (!p) { snprintf(out, n, "%s", d->txt); return; }
    snprintf(out, n, "%.*s%s%s", (int)(p - d->txt), d->txt, d->ans, p + 3);
}

static void correct_text(const Ex *e, char *out, int n)
{
    switch (e->kind) {
      case X_PICK:
        switch (e->sub) {
          case PK_MK2DE: snprintf(out, n, "%s = %s", mk_words[e->item].mk, mk_words[e->item].de); break;
          case PK_DE2MK: snprintf(out, n, "%s = %s", mk_words[e->item].de, mk_words[e->item].mk); break;
          case PK_TR: snprintf(out, n, "%s = %s", mk_words[e->item].mk, mk_words[e->item].tr); break;
          case PK_LSOUND: case PK_LFIND: snprintf(out, n, "%s %s = %s", mk_letters[e->item].up, mk_letters[e->item].low, mk_letters[e->item].tr); break;
          case PK_SENT: snprintf(out, n, "%s", mk_sents[e->item].de); break;
          default: drill_filled(&mk_drills[e->item], out, n);
        }
        break;
      case X_TILES: snprintf(out, n, "%s", mk_sents[e->item].mk); break;
      case X_TYPE: snprintf(out, n, "%s", mk_words[e->item].mk); break;
      default: snprintf(out, n, "%s %s", mk_letters[e->item].up, mk_letters[e->item].low);
    }
}

static void draw_lesson_top(void)
{
    int y = UI_TB + 16, bw = SW - 2 * UI_PAD, i;
    FillArea(0, UI_TB, SW, 70, WHITE);
    if (LS.hearts < 99) {
        for (i = 0; i < LS.maxhearts && i < 5; i++) heart(SW - UI_PAD - 24 - (4 - i) * 52, y + 20, 12, i < LS.hearts);
        bw -= 5 * 52 + 20;
    }
    if (LS.mode == LM_BLITZ) {
        int left = 60 - (int)(time(NULL) - blitz_t0);
        char b[64];
        if (left < 0) left = 0;
        snprintf(b, sizeof b, "Zeit: %d s     Punkte: %d", left, LS.correct);
        txt(UI_PAD, y - 8, bw, 56, b, F_BOLD, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
    } else progress_bar(UI_PAD, y, bw, 34, LS.pos, LS.n);
}

static void draw_feedback(const Ex *e)
{
    char c[240], b[300];
    int y0 = SH - 310;
    FillArea(0, y0, SW, SH - y0, WHITE);
    FillArea(0, y0, SW, 5, BLACK);
    if (Q.ok) {
        ui_fill_circle(UI_PAD + 30, y0 + 52, 30, BLACK);
        check_mark(UI_PAD + 15, y0 + 40, 30, WHITE);
        txt(UI_PAD + 80, y0 + 14, SW - 2 * UI_PAD - 80, 76, "Richtig!", F_TITLE, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
    } else {
        ui_fill_circle(UI_PAD + 30, y0 + 52, 30, UI_GREY_DARK);
        ui_thick_line(UI_PAD + 17, y0 + 39, UI_PAD + 43, y0 + 65, 6, WHITE);
        ui_thick_line(UI_PAD + 43, y0 + 39, UI_PAD + 17, y0 + 65, 6, WHITE);
        txt(UI_PAD + 80, y0 + 14, SW - 2 * UI_PAD - 80, 76, LS.hearts <= 0 ? "Leider falsch \xE2\x80\x93 keine Herzen mehr" : "Leider falsch", F_TITLE, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
    }
    correct_text(e, c, sizeof c);
    snprintf(b, sizeof b, "%s%s", Q.ok ? "" : "Richtig: ", c);
    txt(UI_PAD, y0 + 94, SW - 2 * UI_PAD, 90, b, e->kind == X_PICK && e->sub == PK_SENT ? F_TEXT : CF_SM, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
    ui_button(UI_PAD, SH - 120, SW - 2 * UI_PAD, 100, "Weiter", F_BOLD, UI_PRIMARY);
    hit_add(0, y0, SW, SH - y0, H_NEXT, 0);
}

static void draw_card(const Ex *e)
{
    int y = UI_TB + 90, i, w = SW - 2 * UI_PAD, n = e->ngrp, rh = (SH - y - 160) / 4;
    txt(UI_PAD, y - 10, w, 60, e->sub ? "Neue Buchstaben" : "Neue W\xC3\xB6rter", F_TITLE, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
    y += 66;
    for (i = 0; i < n; i++) {
        int yy = y + i * rh;
        if (e->sub == 0) {
            const Word *wd = &mk_words[e->grp[i]];
            txt(UI_PAD + 10, yy, w * 55 / 100, rh * 62 / 100, wd->mk, CF_CARD, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
            txt(UI_PAD + 10, yy + rh * 60 / 100, w * 55 / 100, rh * 30 / 100, wd->tr, F_TEXT, UI_GREY_DARK, ALIGN_LEFT | VALIGN_TOP);
            if (dia_on(wd->dia)) {
                char db[140];
                snprintf(db, sizeof db, "\xD0\xA1\xD1\x82\xD1\x80\xD1\x83\xD0\xBC\xD0\xB8\xD1\x86\xD0\xB0: %s", wd->dia);
                txt(UI_PAD + w * 56 / 100, yy, w * 44 / 100, rh * 50 / 100, wd->de, F_BOLD, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
                txt(UI_PAD + w * 56 / 100, yy + rh * 48 / 100, w * 44 / 100, rh * 46 / 100, db, CF_SM, UI_GREY_DARK, ALIGN_LEFT | VALIGN_TOP);
            } else
            txt(UI_PAD + w * 56 / 100, yy, w * 44 / 100, rh * 90 / 100, wd->de, F_BOLD, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
        } else {
            const Letter *L = &mk_letters[e->grp[i]];
            char b[160];
            snprintf(b, sizeof b, "%s %s", L->up, L->low);
            txt(UI_PAD + 10, yy, 260, rh * 90 / 100, b, CF_BIG, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
            snprintf(b, sizeof b, "%s", L->tr);
            txt(UI_PAD + 270, yy, 120, rh * 90 / 100, b, F_BIG, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
            snprintf(b, sizeof b, "%s", L->sound);
            txt(UI_PAD + 400, yy + 4, w - 410, rh * 48 / 100, b, F_BOLD, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
            snprintf(b, sizeof b, "%s (%s) = %s", L->ex_mk, L->ex_tr, L->ex_de);
            txt(UI_PAD + 400, yy + rh * 48 / 100, w - 410, rh * 46 / 100, b, F_TEXT, UI_GREY_DARK, ALIGN_LEFT | VALIGN_TOP);
        }
        FillArea(UI_PAD, yy + rh - 6, w, 1, UI_GREY_LIGHT);
    }
    ui_button(UI_PAD, SH - 120, w, 100, "Weiter", F_BOLD, UI_PRIMARY);
    hit_add(0, SH - 140, SW, 140, H_NEXT, 0);
}

static void draw_pick(const Ex *e)
{
    static const char *const instr[] = { "Was bedeutet dieses Wort?", "W\xC3\xA4hle das mazedonische Wort:", "Wie wird das Wort gesprochen?",
        "Welcher Laut geh\xC3\xB6rt zu diesem Buchstaben?", "Welcher Buchstabe ist das?", "Was bedeutet der Satz?", "Erg\xC3\xA4nze den Satz:" };
    int py = UI_TB + 90, ph = SH * 40 / 100 - py - 10, w = SW - 2 * UI_PAD, i, oy0 = SH * 40 / 100;
    int avail = SH - 320 - oy0, bh, grid = e->sub == PK_LFIND;
    txt(UI_PAD, py, w, 44, instr[e->sub], F_TEXT, UI_GREY_DARK, ALIGN_LEFT | VALIGN_MIDDLE);
    py += 50; ph -= 50;
    switch (e->sub) {
      case PK_MK2DE: case PK_TR:
        if (e->sub == PK_MK2DE && dia_on(mk_words[e->item].dia)) {
            char db[140];
            snprintf(db, sizeof db, "\xD0\xA1\xD1\x82\xD1\x80\xD1\x83\xD0\xBC\xD0\xB8\xD1\x86\xD0\xB0: %s", mk_words[e->item].dia);
            txt(UI_PAD, py, w, ph * 56 / 100, mk_words[e->item].mk, CF_BIG, BLACK, ALIGN_CENTER | VALIGN_MIDDLE);
            if (SV.set_translit) txt(UI_PAD, py + ph * 54 / 100, w, ph * 20 / 100, mk_words[e->item].tr, F_TEXT, UI_GREY_DARK, ALIGN_CENTER | VALIGN_TOP);
            txt(UI_PAD, py + ph * 74 / 100, w, ph * 26 / 100, db, CF_SM, UI_GREY_DARK, ALIGN_CENTER | VALIGN_TOP);
            break;
        }
        txt(UI_PAD, py, w, ph * 72 / 100, mk_words[e->item].mk, CF_BIG, BLACK, ALIGN_CENTER | VALIGN_MIDDLE);
        if (SV.set_translit && e->sub == PK_MK2DE) txt(UI_PAD, py + ph * 70 / 100, w, ph * 28 / 100, mk_words[e->item].tr, F_TEXT, UI_GREY_DARK, ALIGN_CENTER | VALIGN_TOP);
        break;
      case PK_DE2MK:
        txt(UI_PAD, py, w, ph, mk_words[e->item].de, F_BIG, BLACK, ALIGN_CENTER | VALIGN_MIDDLE);
        break;
      case PK_LSOUND:
        txt(UI_PAD, py, w, ph, e->lower ? mk_letters[e->item].low : mk_letters[e->item].up, CF_HUGE, BLACK, ALIGN_CENTER | VALIGN_MIDDLE);
        break;
      case PK_LFIND:
        txt(UI_PAD, py, w, ph * 70 / 100, mk_letters[e->item].tr, F_HUGE, BLACK, ALIGN_CENTER | VALIGN_MIDDLE);
        txt(UI_PAD, py + ph * 68 / 100, w, ph * 32 / 100, mk_letters[e->item].sound, F_TEXT, UI_GREY_DARK, ALIGN_CENTER | VALIGN_TOP);
        break;
      case PK_SENT:
        if (dia_on(mk_sents[e->item].dia)) {
            char db[240];
            snprintf(db, sizeof db, "\xD0\xA1\xD1\x82\xD1\x80\xD1\x83\xD0\xBC\xD0\xB8\xD1\x86\xD0\xB0: %s", mk_sents[e->item].dia);
            txt(UI_PAD, py, w, ph * 48 / 100, mk_sents[e->item].mk, CF_MID, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
            txt(UI_PAD, py + ph * 47 / 100, w, ph * 30 / 100, db, CF_SM, UI_GREY_DARK, ALIGN_LEFT | VALIGN_TOP);
            if (SV.set_translit) txt(UI_PAD, py + ph * 78 / 100, w, ph * 22 / 100, mk_sents[e->item].tr, F_SMALL, UI_GREY_DARK, ALIGN_LEFT | VALIGN_TOP);
            break;
        }
        txt(UI_PAD, py, w, ph * 68 / 100, mk_sents[e->item].mk, CF_MID, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
        if (SV.set_translit) txt(UI_PAD, py + ph * 66 / 100, w, ph * 34 / 100, mk_sents[e->item].tr, F_TEXT, UI_GREY_DARK, ALIGN_LEFT | VALIGN_TOP);
        break;
      default: {
        char b[240];
        const Drill *d = &mk_drills[e->item];
        if (Q.state == ST_FB) drill_filled(d, b, sizeof b); else snprintf(b, sizeof b, "%s", d->txt);
        txt(UI_PAD, py, w, ph * 68 / 100, b, CF_MID, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
        txt(UI_PAD, py + ph * 68 / 100, w, ph * 32 / 100, d->de, F_TEXT, UI_GREY_DARK, ALIGN_LEFT | VALIGN_TOP);
      }
    }
    bh = grid ? (avail - 16) / 2 : (avail - 3 * 14) / 4;
    if (bh > 124) bh = 124;
    if (grid) bh = avail / 2 - 10 > 220 ? 220 : avail / 2 - 10;
    for (i = 0; i < e->nopt; i++) {
        char lab[300];
        ifont *f;
        int x, y, bw, style = UI_NORMAL;
        opt_label(e, i, lab, sizeof lab, &f);
        if (grid) { bw = (w - 16) / 2; x = UI_PAD + (i % 2) * (bw + 16); y = oy0 + (i / 2) * (bh + 16); }
        else { bw = w; x = UI_PAD; y = oy0 + i * (bh + 14); }
        if (Q.state == ST_FB) {
            if (i == e->correct) style = UI_PRIMARY;
            else if (i == Q.chosen) style = UI_DISABLED;
        }
        ui_button(x, y, bw, bh, lab, f, style);
        if (Q.state == ST_Q) hit_add(x, y, bw, bh, H_OPT, i);
    }
}

/* ---- tiles ------------------------------------------------------------------ */
static void tile_box(int x, int y, int w, int h, const char *t, int style)
{
    ui_button(x, y, w, h, t, CF_SM, style);
}

static void draw_tiles(const Ex *e)
{
    int w = SW - 2 * UI_PAD, th = 88, gap = 12, x, y, i, k, ay = SH * 34 / 100;
    txt(UI_PAD, UI_TB + 90, w, 44, "\xC3\x9C" "bersetze den Satz ins Mazedonische:", F_TEXT, UI_GREY_DARK, ALIGN_LEFT | VALIGN_MIDDLE);
    txt(UI_PAD, UI_TB + 138, w, ay - UI_TB - 150, mk_sents[e->item].de, F_TITLE, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
    /* answer lines */
    for (k = 0; k < 2; k++) FillArea(UI_PAD, ay + (k + 1) * (th + gap) - 4, w, 2, UI_GREY);
    x = UI_PAD; y = ay;
    for (k = 0; k < Q.nans; k++) {
        const char *t = Q.tiles[Q.ans[k]];
        int tw = twidth(t, CF_SM) + 44;
        if (x + tw > SW - UI_PAD) { x = UI_PAD; y += th + gap; }
        tile_box(x, y, tw, th, t, Q.state == ST_FB ? (Q.ok ? UI_PRIMARY : UI_DISABLED) : UI_NORMAL);
        if (Q.state == ST_Q) hit_add(x, y, tw, th, H_TILE_A, k);
        x += tw + gap;
    }
    if (Q.state == ST_Q) {
        x = UI_PAD; y = SH * 54 / 100;
        for (i = 0; i < Q.ntiles; i++) {
            const char *t = Q.tiles[i];
            int tw = twidth(t, CF_SM) + 44;
            if (x + tw > SW - UI_PAD) { x = UI_PAD; y += th + gap; }
            if (Q.used[i]) ui_round_rect(x, y, tw, th, 16, 2, UI_GREY_LIGHT, UI_GREY_LIGHT);
            else { tile_box(x, y, tw, th, t, UI_NORMAL); hit_add(x, y, tw, th, H_TILE_B, i); }
            x += tw + gap;
        }
        ui_button(UI_PAD, SH - 120, w, 100, "Pr\xC3\xBC" "fen", F_BOLD, Q.nans ? UI_PRIMARY : UI_DISABLED);
        if (Q.nans) hit_add(UI_PAD, SH - 130, w, 120, H_BTN, 30);
    }
}

static int tiles_correct(const Ex *e)
{
    char want[16][48];
    int n = tokens(mk_sents[e->item].mk, want, 16), k;
    if (n != Q.nans) return 0;
    for (k = 0; k < n; k++) if (strcmp(want[k], Q.tiles[Q.ans[k]])) return 0;
    return 1;
}

/* ---- typing --------------------------------------------------------------------- */
static void kb_geom(int row, int col, int *x, int *y, int *w, int *h)
{
    int kw = (SW - 2 * UI_PAD) / 11, kh = SH * 7 / 100, y0 = SH - 4 * (kh + 8) - 16, off = row == 2 ? kw : 0;
    *x = UI_PAD + off + col * kw; *y = y0 + row * (kh + 8); *w = kw - 8; *h = kh;
}

static void draw_type_field(const Ex *e)
{
    int w = SW - 2 * UI_PAD, fy = SH * 34 / 100;
    (void)e;
    FillArea(UI_PAD - 4, fy - 4, w + 8, 140, WHITE);
    ui_round_rect(UI_PAD, fy, w, 130, 18, 3, BLACK, WHITE);
    if (Q.typed[0]) txt(UI_PAD + 20, fy + 4, w - 40, 122, Q.typed, CF_BIG, BLACK, ALIGN_CENTER | VALIGN_MIDDLE);
    else FillArea(UI_PAD + w / 2 - 100, fy + 100, 200, 3, UI_GREY);
}

static void draw_type(const Ex *e)
{
    int w = SW - 2 * UI_PAD, r, c, kx = 0, ky = 0, kw = 0, kh = 0;
    txt(UI_PAD, UI_TB + 90, w, 44, "Schreibe auf Mazedonisch:", F_TEXT, UI_GREY_DARK, ALIGN_LEFT | VALIGN_MIDDLE);
    txt(UI_PAD, UI_TB + 140, w, SH * 34 / 100 - UI_TB - 160, mk_words[e->item].de, F_BIG, BLACK, ALIGN_CENTER | VALIGN_MIDDLE);
    if (Q.state == ST_FB) {
        int fy = SH * 34 / 100;
        ui_round_rect(UI_PAD, fy, w, 130, 18, Q.ok ? 3 : 3, Q.ok ? BLACK : UI_GREY_DARK, WHITE);
        txt(UI_PAD + 20, fy + 4, w - 40, 122, Q.typed, CF_BIG, Q.ok ? BLACK : UI_GREY_DARK, ALIGN_CENTER | VALIGN_MIDDLE);
        return;
    }
    draw_type_field(e);
    for (r = 0; r < 3; r++)
        for (c = 0; c < 11 && kb_rows[r][c]; c++) {
            kb_geom(r, c, &kx, &ky, &kw, &kh);
            ui_button(kx, ky, kw, kh, kb_rows[r][c], CF_CARD, UI_NORMAL);
            hit_add(kx, ky, kw + 8, kh + 8, H_KEY, r * 11 + c);
        }
    {   /* control row */
        int cw = (SW - 2 * UI_PAD) / 11, y = ky + kh + 8, x = UI_PAD;
        ui_button(x, y, cw * 3 - 8, kh, "Leerzeichen", F_SMALL, UI_NORMAL); hit_add(x, y, cw * 3, kh + 8, H_KEY, 100); x += cw * 3;
        ui_button(x, y, cw * 2 - 8, kh, "\xE2\x86\x90", F_BOLD, UI_NORMAL); hit_add(x, y, cw * 2, kh + 8, H_KEY, 101); x += cw * 2;
        ui_button(x, y, cw * 3 - 8, kh, "wei\xC3\x9F nicht", F_SMALL, UI_NORMAL); hit_add(x, y, cw * 3, kh + 8, H_KEY, 103); x += cw * 3;
        ui_button(x, y, cw * 3 - 8, kh, "Pr\xC3\xBC" "fen", F_BOLD, Q.typed[0] ? UI_PRIMARY : UI_DISABLED); hit_add(x, y, cw * 3, kh + 8, H_KEY, 102);
    }
}

static void type_key(const Ex *e, int k)
{
    int len = (int)strlen(Q.typed);
    if (k < 33) {
        int r = k / 11, c = k % 11;
        const char *s = kb_rows[r][c];
        if (s && len + 3 < (int)sizeof Q.typed) { strcat(Q.typed, s); }
    } else if (k == 100) { if (len && Q.typed[len - 1] != ' ' && len + 2 < (int)sizeof Q.typed) strcat(Q.typed, " "); }
    else if (k == 101) {
        if (len) { len--; while (len > 0 && ((unsigned char)Q.typed[len] & 0xC0) == 0x80) len--; Q.typed[len] = 0; }
    } else if (k == 102) {
        if (!Q.typed[0]) return;
        judge(type_match(Q.typed, mk_words[e->item].mk));
        return;
    } else if (k == 103) { Q.typed[0] = 0; judge(0); return; }
    draw_type_field(e);
    PartialUpdate(UI_PAD - 4, SH * 34 / 100 - 4, SW - 2 * UI_PAD + 8, 140);
}

/* ---- handwriting ------------------------------------------------------------------- */
static void write_rect(int *x, int *y, int *w, int *h)
{
    *x = UI_PAD; *y = SH * 30 / 100; *w = SW - 2 * UI_PAD; *h = SH * 38 / 100;
}

static void draw_ink(void)
{
    int s, i;
    for (s = 0; s < Q.ink.ns; s++) {
        int a = Q.ink.start[s], b = Q.ink.start[s + 1];
        if (b - a == 1) ui_fill_circle(Q.ink.x[a], Q.ink.y[a], 4, BLACK);
        for (i = a; i + 1 < b; i++) ui_thick_line(Q.ink.x[i], Q.ink.y[i], Q.ink.x[i + 1], Q.ink.y[i + 1], 8, BLACK);
    }
}

static void draw_write(const Ex *e)
{
    int wx, wy, ww, wh, size, w = SW - 2 * UI_PAD, bw = (w - 32) / 3, by, c = e->lower;
    char b[200];
    const Letter *L = &mk_letters[e->item];
    write_rect(&wx, &wy, &ww, &wh);
    snprintf(b, sizeof b, "Schreibe den %s: \xC2\xBB%s\xC2\xAB", c ? "Kleinbuchstaben" : "Gro\xC3\x9F" "buchstaben", L->tr);
    txt(UI_PAD, UI_TB + 84, w, 54, b, F_BOLD, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
    txt(UI_PAD, UI_TB + 136, w, 80, L->sound, F_BOLD, UI_GREY_DARK, ALIGN_LEFT | VALIGN_TOP);
    ui_round_rect(wx, wy, ww, wh, 18, 3, BLACK, WHITE);
    size = wh - 60;
    FillArea(wx + 20, wy + 30 + size * 36 / 100, ww - 40, 1, UI_GREY_LIGHT);
    FillArea(wx + 20, wy + 30 + size, ww - 40, 2, UI_GREY);
    if (Q.guide || Q.state == ST_FB) draw_guide(e->item, c, wx + (ww - size) / 2, wy + 30, size, Q.state == ST_FB && !Q.guide ? UI_GREY_LIGHT : UI_GREY_LIGHT, 1);
    draw_ink();
    by = wy + wh + 20;
    if (Q.state == ST_Q) {
        ui_button(UI_PAD, by, bw, 100, "L\xC3\xB6schen", F_BOLD, UI_NORMAL); hit_add(UI_PAD, by, bw, 100, H_BTN, 40);
        ui_button(UI_PAD + bw + 16, by, bw, 100, Q.guide ? "Vorlage aus" : "Vorlage", F_BOLD, UI_NORMAL); hit_add(UI_PAD + bw + 16, by, bw, 100, H_BTN, 41);
        ui_button(UI_PAD + 2 * (bw + 16), by, bw, 100, "Pr\xC3\xBC" "fen", F_BOLD, UI_PRIMARY); hit_add(UI_PAD + 2 * (bw + 16), by, bw, 100, H_BTN, 42);
        if (Q.attempts) txt(UI_PAD, by + 108, w, 50, "Noch nicht erkannt. Schreibe gr\xC3\xB6\xC3\x9F" "er und deutlicher, oder nutze die Vorlage.", F_SMALL, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
    }
}

static void write_check(const Ex *e)
{
    if (rc_size(&Q.ink) < 60 || Q.ink.n < 6) {
        ui_toast("Schreibe den Buchstaben gr\xC3\xB6\xC3\x9F" "er in das Feld.", 1800);
        return;
    }
    if (rc_accept(&Q.ink, e->item)) { judge(1); return; }
    Q.attempts++;
    if (Q.attempts < 2) { Q.guide = 1; redraw(); return; }
    judge(0);
}

/* ---- the lesson screen -------------------------------------------------------------- */
static void draw_lesson(void)
{
    const Ex *e = les_cur(&LS);
    if (!e) return;
    draw_lesson_top();
    switch (e->kind) {
      case X_CARD: draw_card(e); break;
      case X_PICK: draw_pick(e); break;
      case X_TILES: draw_tiles(e); break;
      case X_TYPE: draw_type(e); break;
      case X_WRITE: draw_write(e); break;
    }
    if (Q.state == ST_FB) draw_feedback(e);
}

/* ---- result -------------------------------------------------------------------------- */
static void draw_result(void)
{
    int y = UI_TB + 50, w = SW - 2 * UI_PAD, i;
    char b[160];
    const char *head = LS.mode == LM_BLITZ ? "Zeit abgelaufen!" : (LS.mode == LM_UNIT && !LS.passed ? "Keine Herzen mehr" : (LS.mode == LM_UNIT ? "Lektion geschafft!" : "Geschafft!"));
    FillArea(0, UI_TB, SW, SH - UI_TB, WHITE);
    if (LS.mode == LM_UNIT && !LS.passed) { for (i = 0; i < 5; i++) heart(SW / 2 - 130 + i * 65, y + 30, 16, 0); }
    else ui_shape(UI_SH_STAR, LS.done_perfect ? 2 : 0, SW / 2, y + 50, 56);
    y += 130;
    txt(UI_PAD, y, w, 90, head, F_BIG, BLACK, ALIGN_CENTER | VALIGN_MIDDLE);
    y += 100;
    if (LS.mode == LM_BLITZ) {
        snprintf(b, sizeof b, "%d Punkte", LS.correct);
        txt(UI_PAD, y, w, 120, b, F_HUGE, BLACK, ALIGN_CENTER | VALIGN_MIDDLE);
        y += 120;
        snprintf(b, sizeof b, "Bestwert: %d", SV.blitz_best);
        txt(UI_PAD, y, w, 50, b, F_TEXT, UI_GREY_DARK, ALIGN_CENTER | VALIGN_MIDDLE);
        y += 70;
    }
    snprintf(b, sizeof b, "+%d XP", LS.xp);
    txt(UI_PAD, y, w, 70, b, F_TITLE, BLACK, ALIGN_CENTER | VALIGN_MIDDLE);
    y += 74;
    if (LS.mode != LM_BLITZ) {
        int tot = LS.correct + LS.errors;
        snprintf(b, sizeof b, "Richtig: %d von %d  \xC2\xB7  Fehler: %d", LS.correct, tot, LS.errors);
        txt(UI_PAD, y, w, 50, b, F_TEXT, BLACK, ALIGN_CENTER | VALIGN_MIDDLE);
        y += 60;
    }
    if (LS.mode == LM_UNIT && !LS.passed) {
        txt(UI_PAD, y, w, 100, "Probiere die Lektion noch einmal. Tipp: Lies zuerst die Hinweise der Einheit.", F_TEXT, UI_GREY_DARK, ALIGN_CENTER | VALIGN_MIDDLE);
        y += 100;
    }
    for (i = 0; i < res_nnotes; i++) {
        ui_round_rect(UI_PAD + 20, y, w - 40, 62, 14, 2, UI_GREY, UI_GREY_LIGHT);
        txt(UI_PAD + 36, y, w - 72, 62, res_notes[i], F_TEXT, BLACK, ALIGN_LEFT | VALIGN_MIDDLE);
        y += 72;
    }
    {
        int bw = (w - 16) / 2;
        ui_button(UI_PAD, SH - 130, bw, 100, "Nochmal", F_BOLD, UI_NORMAL); hit_add(UI_PAD, SH - 140, bw, 120, H_BTN, 50);
        ui_button(UI_PAD + bw + 16, SH - 130, bw, 100, "Weiter", F_BOLD, UI_PRIMARY); hit_add(UI_PAD + bw + 16, SH - 140, bw, 120, H_BTN, 51);
    }
}

/* ================================================================== */
/* painting                                                            */
/* ================================================================== */
static void paint(void)
{
    ClearScreen();
    hit_clear();
    switch (scr) {
      case SC_HOME:
        if (tab == TAB_PATH) draw_path();
        else if (tab == TAB_PRACTICE) draw_practice();
        else if (tab == TAB_GOALS) draw_goals();
        else draw_profile();
        ui_header("Mazedonisch", tab == TAB_PATH ? "Weiter" : NULL, NULL);
        if (tab == TAB_PATH) draw_strip();
        draw_tabs();
        break;
      case SC_UNIT: ui_header(mk_units[cur_unit].title, "Zur\xC3\xBC" "ck", NULL); draw_unit(); break;
      case SC_LIST: ui_header(list_title, "Zur\xC3\xBC" "ck", NULL); draw_list(); break;
      case SC_ALPHA: ui_header("Alphabet", "Zur\xC3\xBC" "ck", NULL); draw_alpha(); break;
      case SC_LETTER: ui_header(mk_letters[cur_letter].up, "Zur\xC3\xBC" "ck", NULL); draw_letter(); break;
      case SC_LESSON: ui_header(lesson_title(), "Abbruch", NULL); draw_lesson(); break;
      case SC_RESULT: ui_header("Ergebnis", NULL, NULL); draw_result(); break;
    }
}

/* ================================================================== */
/* actions                                                             */
/* ================================================================== */
static void flush_toast(void)
{
    char b[120];
    if (note_pop(b, sizeof b)) ui_toast(b, 2500);
}

static void goto_home(void) { scr = SC_HOME; redraw_full(); }

static void begin_lesson(void)
{
    LS.pos = 0;
    scr = SC_LESSON;
    answers_since_save = 0;
    ex_begin();
    if (LS.mode == LM_BLITZ) {
        blitz_t0 = time(NULL);
        blitz_active = 1;
        SetHardTimer("mk_blitz", blitz_timeout, 60000);
    }
    redraw_full();
}

static void start_unit_lesson(int u, int l)
{
    les_unit(&LS, &SV, u, l, SV.set_hearts, seed_now(), TODAY);
    if (LS.n == 0) { ui_toast("Diese Lektion hat keinen Inhalt.", 2000); return; }
    begin_lesson();
}

static void start_practice(int mode)
{
    if (mode == 100) { scr = SC_ALPHA; redraw_full(); return; }
    if (!les_practice(&LS, &SV, mode, seed_now(), TODAY)) {
        ui_toast("Daf\xC3\xBC musst du zuerst ein paar W\xC3\xB6rter in Lektionen lernen.", 2500);
        return;
    }
    begin_lesson();
}

static void start_letter_practice(int letter)
{
    memset(&LS, 0, sizeof LS);
    LS.rng = seed_now() | 1;
    LS.mode = LM_LETTERS; LS.unit = -1;
    LS.maxhearts = LS.hearts = 99;
    LS.q[0].kind = X_WRITE; LS.q[0].item = (short)letter; LS.q[0].guide = 1;
    LS.q[1].kind = X_WRITE; LS.q[1].item = (short)letter; LS.q[1].guide = 1; LS.q[1].lower = 1;
    LS.q[2].kind = X_WRITE; LS.q[2].item = (short)letter; LS.q[2].guide = 0;
    LS.n = 3;
    begin_lesson();
}

static int kb_hit_letters(int px, int py)
{
    (void)px; (void)py;
    return 0;
}

static void open_unit(int u)
{
    if (!unit_unlocked(&SV, u)) {
        ui_toast("Schlie\xC3\x9F" "e zuerst die vorherige Einheit ab (mindestens zwei Lektionen).", 2500);
        return;
    }
    cur_unit = u;
    scr = SC_UNIT;
    redraw_full();
}

static void open_list(int kind, int unit)
{
    prev_scr = scr;
    build_list(kind, unit);
    scr = SC_LIST;
    redraw_full();
}

static void abort_cb(int yes)
{
    if (!yes) return;
    if (blitz_active) { ClearTimer(blitz_timeout); blitz_active = 0; }
    save_now();
    if (LS.mode == LM_UNIT) { scr = SC_UNIT; redraw_full(); }
    else if (LS.unit == -1 && LS.q[0].kind == X_WRITE && LS.n == 3) { scr = SC_LETTER; redraw_full(); }
    else goto_home();
}

static void go_back(void)
{
    switch (scr) {
      case SC_UNIT: goto_home(); break;
      case SC_LIST: scr = prev_scr; redraw_full(); break;
      case SC_ALPHA: tab = TAB_PRACTICE; goto_home(); break;
      case SC_LETTER: scr = SC_ALPHA; redraw_full(); break;
      case SC_LESSON: ui_ask("Lektion abbrechen?", "Dein Fortschritt in dieser Lektion geht verloren.", "Abbrechen", "Weiter lernen", abort_cb); break;
      case SC_RESULT:
        if (LS.mode == LM_UNIT) { scr = SC_UNIT; redraw_full(); }
        else if (LS.q[0].kind == X_WRITE && LS.n == 3 && LS.unit == -1) { scr = SC_LETTER; redraw_full(); }
        else goto_home();
        break;
      default: save_now(); CloseApp();
    }
}

static void continue_learning(void)
{
    int l = 0, u = unit_next(&SV, &l);
    if (u < 0) { ui_toast("Du hast den ganzen Lernpfad abgeschlossen. Gl\xC3\xBC" "ckwunsch!", 3000); return; }
    cur_unit = u;
    start_unit_lesson(u, l);
}

/* ---- menu ---------------------------------------------------------------------- */
enum { M_GOAL = 1, M_DIALECT, M_TRANSLIT, M_HEARTS, M_UNLOCK, M_FONT, M_RESET, M_ABORT };

static void reset_cb(int yes)
{
    if (!yes) return;
    sv_init(&SV, TODAY);
    sv_roll(&SV, TODAY);
    save_now();
    tab = TAB_PATH; path_scroll = 0;
    goto_home();
}

static void menu_cb(int id)
{
    switch (id) {
      case M_GOAL: { static const int g[4] = { 10, 20, 30, 50 }; int i, nx = 0; for (i = 0; i < 4; i++) if (g[i] == SV.goal) nx = (i + 1) % 4; SV.goal = g[nx]; save_now(); redraw(); break; }
      case M_DIALECT: SV.set_nodia = !SV.set_nodia; save_now(); redraw(); break;
      case M_TRANSLIT: SV.set_translit = !SV.set_translit; save_now(); redraw(); break;
      case M_HEARTS: SV.set_hearts = !SV.set_hearts; save_now(); redraw(); break;
      case M_UNLOCK: SV.unlock_all = !SV.unlock_all; save_now(); redraw(); break;
      case M_FONT: SV.set_font = SV.set_font ? 0 : 1; save_now(); fonts_open(); redraw_full(); break;
      case M_RESET: ui_ask("Fortschritt l\xC3\xB6schen?", "Alle Lektionen, W\xC3\xB6rter, Serien und Auszeichnungen werden gel\xC3\xB6scht.", "L\xC3\xB6schen", "Behalten", reset_cb); break;
      case M_ABORT: go_back(); break;
      case UI_M_RULES: open_list(LIST_RULES, 0); break;
      case UI_M_STATS: scr = SC_HOME; tab = TAB_PROFILE; redraw_full(); break;
      case UI_M_QUIT: save_now(); CloseApp(); break;
    }
}

static void open_menu(void)
{
    static UiMenuItem items[8];
    static char l_dia[60], l_goal[60], l_tr[60], l_he[60], l_un[60], l_fo[60];
    int n = 0;
    if (scr == SC_LESSON) {
        items[n].id = M_ABORT; items[n].label = "Lektion abbrechen"; items[n].enabled = 1; n++;
    } else {
        snprintf(l_goal, sizeof l_goal, "Tagesziel: %d XP (\xC3\xA4ndern)", SV.goal);
        snprintf(l_tr, sizeof l_tr, "Lautschrift: %s", SV.set_translit ? "an" : "aus");
        snprintf(l_dia, sizeof l_dia, "Strumica-Dialekt: %s", SV.set_nodia ? "aus" : "an");
        snprintf(l_he, sizeof l_he, "Herzen (Fehlerlimit): %s", SV.set_hearts ? "an" : "aus");
        snprintf(l_un, sizeof l_un, SV.unlock_all ? "Sperren wieder aktivieren" : "Alle Einheiten freischalten");
        items[n].id = M_GOAL; items[n].label = l_goal; items[n].enabled = 1; n++;
        items[n].id = M_TRANSLIT; items[n].label = l_tr; items[n].enabled = 1; n++;
        items[n].id = M_DIALECT; items[n].label = l_dia; items[n].enabled = 1; n++;
        items[n].id = M_HEARTS; items[n].label = l_he; items[n].enabled = 1; n++;
        items[n].id = M_UNLOCK; items[n].label = l_un; items[n].enabled = 1; n++;
        if (access("/mnt/ext1/system/fonts/DejaVuSans.ttf", R_OK) == 0) {
            snprintf(l_fo, sizeof l_fo, "Kyrillische Schrift: %s", SV.set_font ? "DejaVu" : "Ger\xC3\xA4t");
            items[n].id = M_FONT; items[n].label = l_fo; items[n].enabled = 1; n++;
        }
        items[n].id = M_RESET; items[n].label = "Fortschritt l\xC3\xB6schen"; items[n].enabled = 1; n++;
    }
    ui_menu("Mazedonisch", items, n, UI_STD_RULES | UI_STD_STATS, NULL, menu_cb);
}

/* ================================================================== */
/* input                                                               */
/* ================================================================== */
static void tap(int x, int y)
{
    int arg = 0, id;
    const Ex *e = scr == SC_LESSON ? les_cur(&LS) : NULL;
    (void)kb_hit_letters;
    if (y < UI_TB) {
        int h = ui_header_hit(x, y);
        if (h == UI_HIT_MENU) { open_menu(); return; }
        if (h == UI_HIT_A1) {
            if (scr == SC_HOME) { if (tab == TAB_PATH) continue_learning(); }
            else go_back();
        }
        return;
    }
    id = hit_at(x, y, &arg);
    if (id == H_TAB) { tab = arg; if (tab == TAB_PATH) path_scroll_to_unit(unit_next(&SV, NULL) < 0 ? 0 : unit_next(&SV, NULL)); redraw_full(); return; }
    if (scr == SC_HOME) {
        if (id == H_UNIT) open_unit(arg);
        else if (id == H_PRACT) start_practice(arg);
        else if (id == H_BTN) {
            if (arg == 1) menu_cb(M_GOAL);
            else if (arg == 2) open_list(LIST_AWARDS, 0);
            else if (arg == 3) open_list(LIST_RULES, 0);
        }
    } else if (scr == SC_UNIT) {
        if (id == H_LESSON) start_unit_lesson(cur_unit, arg);
        else if (id == H_BTN && arg == 10) open_list(LIST_NOTE, cur_unit);
        else if (id == H_BTN && arg == 11) open_list(LIST_WORDS, cur_unit);
    } else if (scr == SC_ALPHA) {
        if (id == H_LETTER) { cur_letter = arg; scr = SC_LETTER; redraw_full(); }
    } else if (scr == SC_LETTER) {
        if (id == H_BTN && arg == 20) start_letter_practice(cur_letter);
    } else if (scr == SC_RESULT) {
        if (id == H_BTN && arg == 51) { if (LS.mode == LM_UNIT || LS.mode == LM_LETTERS) go_back(); else goto_home(); }
        else if (id == H_BTN && arg == 50) {
            if (LS.mode == LM_UNIT) start_unit_lesson(LS.unit, LS.lesson);
            else if (LS.unit == -1 && LS.n == 3 && LS.q[0].kind == X_WRITE) start_letter_practice(LS.q[0].item);
            else start_practice(LS.mode);
        }
    } else if (scr == SC_LESSON && e) {
        if (id == H_NEXT && (Q.state == ST_FB || Q.state == ST_CARD)) { next_ex(); return; }
        if (Q.state == ST_Q) {
            if (e->kind == X_PICK && id == H_OPT) {
                Q.chosen = arg;
                judge(arg == e->correct);
            } else if (e->kind == X_TILES) {
                if (id == H_TILE_B && !Q.used[arg] && Q.nans < 16) { Q.used[arg] = 1; Q.ans[Q.nans++] = arg; redraw(); }
                else if (id == H_TILE_A) {
                    int k;
                    Q.used[Q.ans[arg]] = 0;
                    for (k = arg; k + 1 < Q.nans; k++) Q.ans[k] = Q.ans[k + 1];
                    Q.nans--;
                    redraw();
                } else if (id == H_BTN && arg == 30) { Q.ok = tiles_correct(e); judge(Q.ok); }
            } else if (e->kind == X_TYPE && id == H_KEY) type_key(e, arg);
            else if (e->kind == X_WRITE && id == H_BTN) {
                if (arg == 40) { rc_clear(&Q.ink); redraw(); }
                else if (arg == 41) { Q.guide = !Q.guide; redraw(); }
                else if (arg == 42) write_check(e);
            }
        }
    }
}

static int dx0, dy0, moved;

static int write_active(void)
{
    const Ex *e = scr == SC_LESSON ? les_cur(&LS) : NULL;
    return e && e->kind == X_WRITE && Q.state == ST_Q;
}

static void ink_segment(int x, int y)
{
    int n = Q.ink.n, x0, y0;
    rc_add(&Q.ink, x, y);
    if (Q.ink.n == n || n < 1) return;
    x0 = Q.ink.x[n - 1]; y0 = Q.ink.y[n - 1];
    ui_thick_line(x0, y0, Q.ink.x[n], Q.ink.y[n], 8, BLACK);
    {
        int ax = (x0 < x ? x0 : x) - 10, ay = (y0 < y ? y0 : y) - 10;
        DynamicUpdateBW(ax, ay, abs(x - x0) + 20, abs(y - y0) + 20);
    }
}

static int in_write_rect(int x, int y)
{
    int wx, wy, ww, wh;
    write_rect(&wx, &wy, &ww, &wh);
    return ui_inside(x, y, wx, wy, ww, wh);
}

static int scrollable(void)
{
    return (scr == SC_HOME && tab == TAB_PATH) || scr == SC_LIST;
}

static void scroll_page(int dir)
{
    if (scr == SC_HOME && tab == TAB_PATH) path_scroll_by(dir * (path_view_h() - 140));
    else if (scr == SC_LIST) list_scroll_by(dir * (list_view_h() - 140));
}

static int handler(int type, int p1, int p2)
{
    switch (type) {
      case EVT_INIT: {
        ui_init();
        TABH = SH / 11; TABY = SH - TABH; STRIP_H = SH / 16;
        TODAY = ui_today();
        if (!sv_load(&SV, ui_save_path(SAVEFILE))) sv_init(&SV, TODAY);
        sv_roll(&SV, TODAY);
        awards_check(&SV, TODAY);
        fonts_open();
        build_path();
        { int u = unit_next(&SV, NULL); path_scroll_to_unit(u < 0 ? 0 : u); }
        scr = SC_HOME; tab = TAB_PATH;
        return 1;
      }
      case EVT_SHOW:
      case EVT_FOREGROUND:
        TODAY = ui_today();
        sv_roll(&SV, TODAY);
        redraw_full();
        flush_toast();
        return 1;
      case EVT_POINTERDOWN:
        dx0 = p1; dy0 = p2; moved = 0;
        if (write_active() && in_write_rect(p1, p2)) {
            Q.pen = 1;
            rc_begin(&Q.ink, p1, p2);
            ui_fill_circle(p1, p2, 4, BLACK);
            DynamicUpdateBW(p1 - 8, p2 - 8, 16, 16);
        }
        return 1;
      case EVT_POINTERMOVE:
      case EVT_POINTERDRAG:
        if (Q.pen && scr == SC_LESSON) { ink_segment(p1, p2); return 1; }
        return 1;
      case EVT_POINTERUP:
        if (Q.pen && scr == SC_LESSON) {
            ink_segment(p1, p2);
            Q.pen = 0;
            return 1;
        }
        if (scrollable() && abs(p2 - dy0) > 60 && abs(p2 - dy0) > abs(p1 - dx0)) {
            int d = dy0 - p2;
            if (scr == SC_HOME) path_scroll_by(d); else list_scroll_by(d);
            return 1;
        }
        tap(dx0, dy0 >= 0 && abs(p1 - dx0) + abs(p2 - dy0) < 80 ? dy0 : p2);
        return 1;
      case EVT_KEYPRESS:
        if (p1 == IV_KEY_BACK) { go_back(); return 1; }
        if (p1 == IV_KEY_HOME) { save_now(); CloseApp(); return 1; }
        if (p1 == IV_KEY_MENU) { open_menu(); return 1; }
        if (p1 == IV_KEY_NEXT && scrollable()) { scroll_page(1); return 1; }
        if (p1 == IV_KEY_PREV && scrollable()) { scroll_page(-1); return 1; }
        return 0;
      case EVT_HIDE:
      case EVT_BACKGROUND:
        save_now();
        return 1;
      case EVT_EXIT:
        save_now();
        return 1;
    }
    return 0;
}

int main(void)
{
    InkViewMain(handler);
    return 0;
}
