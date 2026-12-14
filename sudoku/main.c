/*
 * Sudoku (classic and diagonal) for PocketBook, shared look from common/ui.c.
 */
#include <inkview.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

#include "ui.h"
#include "logic.h"

#define SAVE_MAGIC 0x53554431   /* "SUD1" */
#define MAXUNDO 300

typedef struct { int val[81]; short notes[81]; } Board;

static Sudoku S;
static Board B;
static Board undo_stack[MAXUNDO];
static int nundo;
static int sel = 40, notes_mode, show_errors = 1;
static int variant = V_KLASSISCH, diff = 1;
static int solved_shown, elapsed_saved;
static struct timeval t_resume;
static int played[2][3], solved[2][3], best[2][3];

static const char *const diff_names[3] = { "Leicht", "Mittel", "Schwer" };
static const char *const var_names[2] = { "Klassisch", "Diagonal" };

/* geometry */
static int GX, GY, CS, KY, KH, INFO_Y;
static ifont *f_digit, *f_note;

/* ================================================================== */

static int elapsed(void)
{
    struct timeval now;
    gettimeofday(&now, NULL);
    return elapsed_saved + (int)(now.tv_sec - t_resume.tv_sec);
}

struct savefile {
    int magic; Sudoku s; Board b; int variant, diff, notes, errors, shown, secs;
    int played[2][3], solved[2][3], best[2][3];
};

static void save_all(void)
{
    static struct savefile f0;
    FILE *f;
    f0.magic = SAVE_MAGIC; f0.s = S; f0.b = B; f0.variant = variant; f0.diff = diff;
    f0.notes = notes_mode; f0.errors = show_errors; f0.shown = solved_shown; f0.secs = elapsed();
    memcpy(f0.played, played, sizeof played); memcpy(f0.solved, solved, sizeof solved); memcpy(f0.best, best, sizeof best);
    if ((f = fopen(ui_save_path("sudoku.sav"), "wb")) != NULL) { fwrite(&f0, sizeof f0, 1, f); fclose(f); }
}

static int load_all(void)
{
    static struct savefile f0;
    FILE *f = fopen(ui_save_path("sudoku.sav"), "rb");
    int ok = 0;
    if (!f) return 0;
    if (fread(&f0, sizeof f0, 1, f) == 1 && f0.magic == SAVE_MAGIC) {
        S = f0.s; B = f0.b; variant = f0.variant; diff = f0.diff; notes_mode = f0.notes;
        show_errors = f0.errors; solved_shown = f0.shown; elapsed_saved = f0.secs;
        memcpy(played, f0.played, sizeof played); memcpy(solved, f0.solved, sizeof solved); memcpy(best, f0.best, sizeof best);
        gettimeofday(&t_resume, NULL);
        ok = 1;
    }
    fclose(f);
    return ok;
}

/* ================================================================== */
/* drawing                                                             */
/* ================================================================== */

static void layout(void)
{
    INFO_Y = UI_TB;
    CS = (SW - 2 * UI_PAD) / 9;
    GX = SW / 2 - 9 * CS / 2;
    GY = UI_TB + SH / 22 + 10;
    KY = GY + 9 * CS + 30;
    KH = SH - KY - UI_PAD;
    f_digit = OpenFont(DEFAULTFONTB, CS * 62 / 100, 1);
    f_note = OpenFont(DEFAULTFONT, CS / 4 + 2, 1);
}

static int value_at(int c) { return S.given[c] ? S.given[c] : B.val[c]; }

static int on_diagonal(int c)
{
    int r = c / 9, k = c % 9;
    return variant == V_DIAGONAL && (r == k || r + k == 8);
}

static void draw_cell(int c)
{
    int x = GX + (c % 9) * CS, y = GY + (c / 9) * CS, v = value_at(c), bg = WHITE;
    int sv = value_at(sel);
    char b[4];
    if (on_diagonal(c)) bg = 0xEEEEEE;
    if (sv && v == sv) bg = 0xDCDCDC;
    if (c == sel) bg = 0xB8B8B8;
    FillArea(x + 1, y + 1, CS - 2, CS - 2, bg);
    if (v) {
        snprintf(b, sizeof b, "%d", v);
        SetFont(f_digit, S.given[c] ? BLACK : UI_GREY_DARK);
        DrawTextRect(x, y, CS, CS, b, ALIGN_CENTER | VALIGN_MIDDLE);
        if (!S.given[c] && show_errors && v != S.sol[c])
            ui_thick_line(x + CS / 6, y + CS - CS / 6, x + CS - CS / 6, y + CS / 6, 4, BLACK);
    } else if (B.notes[c]) {
        int d;
        SetFont(f_note, BLACK);
        for (d = 1; d <= 9; d++)
            if (B.notes[c] & (1 << d)) {
                snprintf(b, sizeof b, "%d", d);
                DrawTextRect(x + ((d - 1) % 3) * CS / 3, y + ((d - 1) / 3) * CS / 3, CS / 3, CS / 3, b,
                             ALIGN_CENTER | VALIGN_MIDDLE);
            }
    }
}

static void draw_grid(void)
{
    int c, i;
    FillArea(GX - 4, GY - 4, 9 * CS + 8, 9 * CS + 8, WHITE);
    for (c = 0; c < 81; c++) draw_cell(c);
    for (i = 0; i <= 9; i++) {
        int t = (i % 3 == 0) ? 5 : 1;
        FillArea(GX + i * CS - t / 2, GY, t, 9 * CS, BLACK);
        FillArea(GX, GY + i * CS - t / 2, 9 * CS, t, BLACK);
    }
}

static int digit_count(int d)
{
    int c, n = 0;
    for (c = 0; c < 81; c++) if (value_at(c) == d) n++;
    return n;
}

static void draw_keypad(void)
{
    int i, kw = (SW - 2 * UI_PAD) / 5, kh = KH / 2;
    FillArea(0, KY, SW, KH, WHITE);
    for (i = 0; i < 10; i++) {
        char lab[8];
        int style = UI_NORMAL;
        if (i < 9) {
            snprintf(lab, sizeof lab, "%d", i + 1);
            if (digit_count(i + 1) >= 9) style = UI_DISABLED;
        } else strcpy(lab, "\xE2\x86\x90");
        ui_button(UI_PAD + (i % 5) * kw + 6, KY + (i / 5) * kh + 6, kw - 12, kh - 12, lab, F_BIG, style);
        if (notes_mode && i < 9) {
            SetFont(F_SMALL, UI_GREY_DARK);
            DrawTextRect(UI_PAD + (i % 5) * kw + 16, KY + (i / 5) * kh + 10, kw - 32, kh / 4,
                         (char *)"Notiz", ALIGN_LEFT | VALIGN_TOP);
        }
    }
}

static void draw_info(void)
{
    char buf[96];
    FillArea(0, INFO_Y, SW, SH / 22, WHITE);
    snprintf(buf, sizeof buf, "%s \xC2\xB7 %s%s", var_names[variant], diff_names[diff],
             notes_mode ? "  \xC2\xB7  Notizen sind an" : "");
    SetFont(F_TEXT, BLACK);
    DrawTextRect(UI_PAD, INFO_Y, SW - 2 * UI_PAD, SH / 22, buf, ALIGN_LEFT | VALIGN_MIDDLE);
}

static void draw_all(int full)
{
    ClearScreen();
    ui_header_set_disabled(0, nundo == 0);
    ui_header("Sudoku", notes_mode ? "Notizen: an" : "Notizen: aus", "R\xC3\xBC" "ckg\xC3\xA4" "ngig");
    draw_info();
    draw_grid();
    draw_keypad();
    if (full) FullUpdate(); else PartialUpdate(0, 0, SW, SH);
}

static void refresh_grid(void)
{
    draw_grid();
    draw_keypad();
    PartialUpdate(0, GY - 4, SW, SH - GY + 4);
}

/* ================================================================== */
/* game                                                                */
/* ================================================================== */

static void new_game(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    su_seed((unsigned)(tv.tv_sec * 2654435761u ^ tv.tv_usec));
    ShowHourglass();
    su_generate(&S, variant, diff);
    HideHourglass();
    memset(&B, 0, sizeof B);
    nundo = 0;
    sel = 40;
    solved_shown = 0;
    elapsed_saved = 0;
    gettimeofday(&t_resume, NULL);
    played[variant][diff]++;
    save_all();
    draw_all(1);
}

static void push_undo(void)
{
    if (nundo == MAXUNDO) { memmove(undo_stack, undo_stack + 1, sizeof(Board) * (MAXUNDO - 1)); nundo--; }
    undo_stack[nundo++] = B;
}

static void check_solved(void)
{
    int c;
    char buf[200], t[16], tb[16];
    for (c = 0; c < 81; c++) if (value_at(c) != S.sol[c]) return;
    if (solved_shown) return;
    solved_shown = 1;
    {
        int s = elapsed();
        solved[variant][diff]++;
        if (!best[variant][diff] || s < best[variant][diff]) best[variant][diff] = s;
        ui_fmt_time(t, sizeof t, s);
        ui_fmt_time(tb, sizeof tb, best[variant][diff]);
        snprintf(buf, sizeof buf, "Sudoku gel\xC3\xB6st!\n\nZeit: %s\nBestzeit (%s, %s): %s", t,
                 var_names[variant], diff_names[diff], tb);
    }
    save_all();
    ui_info("Geschafft", buf);
}

static void enter_digit(int d)
{
    int c = sel, i;
    if (S.given[c]) return;
    push_undo();
    if (notes_mode && d > 0) {
        if (B.val[c]) return;
        B.notes[c] ^= (short)(1 << d);
    } else if (d == 0) {
        B.val[c] = 0;
        B.notes[c] = 0;
    } else {
        B.val[c] = (B.val[c] == d) ? 0 : d;
        if (B.val[c]) {
            /* remove this digit from the notes of all peers */
            int r = c / 9, k = c % 9;
            for (i = 0; i < 81; i++) {
                int r2 = i / 9, k2 = i % 9;
                int peer = r2 == r || k2 == k || (r2 / 3 == r / 3 && k2 / 3 == k / 3);
                if (variant == V_DIAGONAL && ((r == k && r2 == k2) || (r + k == 8 && r2 + k2 == 8))) peer = 1;
                if (peer) B.notes[i] &= (short)~(1 << d);
            }
        }
    }
    save_all();
    ui_header_set_disabled(0, nundo == 0);
    ui_header("Sudoku", notes_mode ? "Notizen: an" : "Notizen: aus", "R\xC3\xBC" "ckg\xC3\xA4" "ngig");
    PartialUpdate(0, 0, SW, UI_TB);
    refresh_grid();
    check_solved();
}

static void tap(int x, int y)
{
    if (x >= GX && y >= GY && x < GX + 9 * CS && y < GY + 9 * CS) {
        sel = ((y - GY) / CS) * 9 + (x - GX) / CS;
        refresh_grid();
        return;
    }
    if (y >= KY) {
        int kw = (SW - 2 * UI_PAD) / 5, kh = KH / 2, c = (x - UI_PAD) / kw, r = (y - KY) / kh, i;
        if (c < 0 || c > 4 || r < 0 || r > 1) return;
        i = r * 5 + c;
        enter_digit(i < 9 ? i + 1 : 0);
    }
}

static void undo(void)
{
    if (!nundo) return;
    B = undo_stack[--nundo];
    save_all();
    draw_all(0);
}

/* ================================================================== */
/* menu + events                                                       */
/* ================================================================== */

enum { M_D0 = 1, M_D1, M_D2, M_VAR, M_ERR };

static const char rules_text[] =
    "F\xC3\xBC" "lle das Gitter so, dass in jeder Zeile, jeder Spalte und jedem 3\xC3\x97" "3-Block "
    "jede Ziffer von 1 bis 9 genau einmal vorkommt.\n\n"
    "Diagonal-Sudoku: zus\xC3\xA4tzlich enthalten auch die beiden grau hinterlegten Diagonalen jede Ziffer einmal.\n\n"
    "Feld antippen, dann Ziffer. Mit \"Notizen\" tr\xC3\xA4gst du kleine Kandidaten ein. "
    "Gleiche Ziffern werden grau hervorgehoben, falsche Eintr\xC3\xA4ge durchgestrichen (abschaltbar).\n\n"
    "Jedes Sudoku hat genau eine L\xC3\xB6sung. \"Schwer\" braucht mehr als die einfachen Techniken.";

static void menu_cb(int id)
{
    char buf[400];
    int v, d;
    switch (id) {
      case M_D0: case M_D1: case M_D2: diff = id - M_D0; new_game(); break;
      case M_VAR: variant = !variant; new_game(); break;
      case M_ERR: show_errors = !show_errors; save_all(); draw_all(0); break;
      case UI_M_NEW: new_game(); break;
      case UI_M_RULES: ui_info("Spielregeln", rules_text); break;
      case UI_M_STATS:
        buf[0] = 0;
        for (v = 0; v < 2; v++)
            for (d = 0; d < 3; d++) {
                char line[96], t[16] = "-";
                if (best[v][d]) ui_fmt_time(t, sizeof t, best[v][d]);
                snprintf(line, sizeof line, "%s %s: %d gel\xC3\xB6st, Bestzeit %s\n", var_names[v], diff_names[d],
                         solved[v][d], t);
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
        { M_D0, diff == 0 ? "\xE2\x9C\x93 Neues Spiel: Leicht" : "Neues Spiel: Leicht", 1 },
        { M_D1, diff == 1 ? "\xE2\x9C\x93 Neues Spiel: Mittel" : "Neues Spiel: Mittel", 1 },
        { M_D2, diff == 2 ? "\xE2\x9C\x93 Neues Spiel: Schwer" : "Neues Spiel: Schwer", 1 },
        { M_VAR, variant == V_DIAGONAL ? "\xE2\x9C\x93 Diagonal-Sudoku" : "Diagonal-Sudoku", 1 },
        { M_ERR, show_errors ? "\xE2\x9C\x93 Fehler anzeigen" : "Fehler anzeigen", 1 },
    };
    ui_menu("Sudoku", items, 5, UI_STD_ALL, NULL, menu_cb);
}

static int handler(int type, int par1, int par2)
{
    switch (type) {
      case EVT_INIT:
        ui_init();
        layout();
        if (!load_all()) {
            struct timeval tv;
            gettimeofday(&tv, NULL);
            su_seed((unsigned)(tv.tv_sec ^ tv.tv_usec));
            su_generate(&S, variant, diff);
            played[variant][diff]++;
            gettimeofday(&t_resume, NULL);
        }
        return 1;
      case EVT_SHOW:
      case EVT_FOREGROUND:
        draw_all(1);
        return 1;
      case EVT_POINTERUP: {
        int h = ui_header_hit(par1, par2);
        if (h == UI_HIT_MENU) open_menu();
        else if (h == UI_HIT_A1) { notes_mode = !notes_mode; save_all(); draw_all(0); }
        else if (h == UI_HIT_A2) undo();
        else if (h == UI_HIT_NONE) tap(par1, par2);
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
