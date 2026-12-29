/*
 * ui.h: shared look and feel for all PocketBook games in this project.
 *
 * Every screen has the same header bar:
 *     [ Title ...................... ( Action 1 ) ( Action 2 ) ( Menü ) ]
 * and every app menu has the same structure:
 *     <app specific entries>
 *     Neues Spiel / Spielregeln / Statistik / Info / Beenden
 */
#ifndef UI_H
#define UI_H

#include <inkview.h>

extern int SW, SH;        /* screen size */
extern int UI_TB;         /* header height */
extern int UI_PAD;        /* outer margin */
extern ifont *F_SMALL, *F_TEXT, *F_BOLD, *F_TITLE, *F_BIG, *F_HUGE;

#define UI_GREY_LIGHT 0xD8D8D8
#define UI_GREY       0xA0A0A0
#define UI_GREY_DARK  0x505050

void ui_init(void);
void ui_log(const char *what);   /* append to /mnt/ext1/system/state/apps.log */

/* ---- header ------------------------------------------------------ */
enum { UI_HIT_NONE, UI_HIT_A1, UI_HIT_A2, UI_HIT_MENU, UI_HIT_TITLE };
void ui_header(const char *title, const char *action1, const char *action2);
int  ui_header_hit(int x, int y);      /* uses the labels of the last ui_header() */
void ui_header_set_disabled(int a1_disabled, int a2_disabled);

/* ---- buttons ----------------------------------------------------- */
enum { UI_NORMAL, UI_PRIMARY, UI_DISABLED, UI_SELECTED };
void ui_button(int x, int y, int w, int h, const char *label, ifont *f, int style);
int  ui_inside(int px, int py, int x, int y, int w, int h);

/* ---- menu -------------------------------------------------------- */
typedef struct { int id; const char *label; int enabled; } UiMenuItem;
enum { UI_M_NEW = 900, UI_M_RULES, UI_M_STATS, UI_M_QUIT, UI_M_INFO };
/* "Info" is part of every menu and handled in ui.c; the callback never sees UI_M_INFO. */
#define UI_REPO_URL  "https://github.com/MorastBlitz/Pocketbook"
#define UI_INFO_TEXT "Teil der PocketBook-Apps von MorastBlitz.\n\n" \
                     "Quellcode, Anleitung und neue Versionen:\n" UI_REPO_URL "\n\n" \
                     "Freie Software unter der MIT-Lizenz, ohne Gew\xC3\xA4hr."
#define UI_STD_NEW   1
#define UI_STD_RULES 2
#define UI_STD_STATS 4
#define UI_STD_ALL   7
/* items: app specific entries (may be NULL/0). std: which standard entries.
 * new_label: label for UI_M_NEW (NULL = "Neues Spiel"). */
void ui_menu(const char *appname, const UiMenuItem *items, int nitems, int std,
             const char *new_label, void (*cb)(int id));

/* ---- dialogs ----------------------------------------------------- */
void ui_info(const char *title, const char *text);          /* OK dialog */
void ui_toast(const char *text, int ms);                    /* short message */
void ui_ask(const char *title, const char *text, const char *yes, const char *no,
            void (*cb)(int yes));

/* ---- keypad (digits) --------------------------------------------- */
/* 2 rows x 6: 1 2 3 4 5 ← / 6 7 8 9 0 OK. Returns '0'..'9', 'B' (back), 'K' (ok), 0. */
void ui_keypad(int x, int y, int w, int h, int max_digit);
int  ui_keypad_hit(int px, int py, int x, int y, int w, int h, int max_digit);

/* ---- graphics ---------------------------------------------------- */
void ui_fill_circle(int cx, int cy, int r, int c);
void ui_ring(int cx, int cy, int r, int t, int c);
void ui_fill_poly(const int *xs, const int *ys, int n, int c);
void ui_outlined_poly(const int *xs, const int *ys, int n, int cx, int cy, int r, int t, int fill);
void ui_thick_line(double x1, double y1, double x2, double y2, double w, int c);
void ui_thick_rect(int x, int y, int w, int h, int t, int c);
void ui_round_rect(int x, int y, int w, int h, int rad, int t, int border, int fill);

/* Shapes shared by the games: circle, square, triangle, diamond, star.
 * fill: 0 white (outlined), 1 grey, 2 black. */
enum { UI_SH_CIRCLE, UI_SH_SQUARE, UI_SH_TRIANGLE, UI_SH_DIAMOND, UI_SH_STAR, UI_NSHAPES };
void ui_shape(int shape, int fill, int cx, int cy, int r);

/* ---- misc -------------------------------------------------------- */
const char *ui_save_path(const char *file);   /* /mnt/ext1/system/state/<file> */
int  ui_today(void);                          /* local day number */
void ui_fmt_time(char *buf, int n, int secs); /* m:ss */

#endif
