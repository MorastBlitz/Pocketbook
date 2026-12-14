/*
 * app.h: small game framework on top of ui.c (save game, statistics, undo,
 * menu and events), so that every game only contains its own rules and drawing.
 */
#ifndef APP_H
#define APP_H

#include <stddef.h>
#include "ui.h"

#define APP_MAXLEVELS 8

typedef struct {
    const char *title;           /* header title */
    const char *file;            /* save file name */
    unsigned magic;              /* change when the state layout changes */
    const char *rules;
    const char *const *levels;
    int nlevels, def_level;
    void *state;                 /* saved and used for undo */
    size_t size;
    int undo;                    /* 1: header button "Rückgängig" */
    int daily;                   /* 1: menu entry "Tagesaufgabe" */
    const char *score_unit;      /* NULL: best value is a time; else e.g. "Züge" */

    void (*init)(void);                          /* fonts, layout */
    void (*new_game)(int level);                 /* random generator is seeded */
    void (*draw)(void);                          /* everything below the header */
    void (*tap)(int x, int y);
    void (*longtap)(int x, int y);
    const char *(*a1)(int *disabled);            /* label of header button 1 */
    void (*on_a1)(void);
    const char *(*a2)(int *disabled);            /* header button 2 (if !undo) */
    void (*on_a2)(void);
    int (*menu)(UiMenuItem *items);              /* up to 6 entries, ids 1..99 */
    void (*on_menu)(int id);
    void (*undone)(void);                        /* after an undo */
    int (*key)(int key);
} AppDef;

extern int APP_TOP;              /* first row below the info line */
extern int APP_BOTTOM;           /* games draw above this line; below: button bar */

void app_run(const AppDef *def);             /* call from main() */

void app_redraw(void);                       /* redraw, partial update */
void app_redraw_full(void);
void app_save(void);
void app_new(int level);
int  app_level(void);
int  app_over(void);                         /* game finished (won or lost) */
int  app_is_daily(void);
void app_push_undo(void);
void app_pop_undo(void);                     /* drop the last snapshot again */
void app_clear_undo(void);
void app_undo(void);
int  app_can_undo(void);
void app_mark_dirty_start(void);             /* count the game as started */
void app_finish(int won, int score, const char *title, const char *text);
int  app_seconds(void);
void app_info(const char *fmt, ...);         /* info line under the header */
/* bottom bar: n buttons next to each other */
void app_bar(int n, const char *const *labels, const int *styles);
int  app_bar_hit(int x, int y, int n);       /* index or -1 */
/* timer: call fn once after ms (cancelled by a new game) */
void app_later(int ms, void (*fn)(void));
int  app_busy(void);                         /* a delayed step is pending */

/* deterministic random numbers */
void app_srand(unsigned s);
unsigned app_rand(void);
int  app_rnd(int n);                         /* 0..n-1 */

#endif
