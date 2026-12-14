#include "app.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>

#define MAXUNDO 200
#define STATEFILE_VERSION 1

int APP_TOP, APP_BOTTOM;

typedef struct {
    int magic, version, size;
    int level, over, daily, seconds, counted;
    int played[APP_MAXLEVELS], won[APP_MAXLEVELS], best[APP_MAXLEVELS];
} Head;

static const AppDef *A;
static Head H;
static unsigned char *undo_buf;
static int nundo, undo_head;
static struct timeval t_resume;
static void (*later_fn)(void);
static unsigned rng = 12345;

/* ---- random ------------------------------------------------------ */
void app_srand(unsigned s) { rng = s ? s * 2654435761u : 0x9e3779b9u; if (!rng) rng = 1; app_rand(); app_rand(); }
unsigned app_rand(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
int app_rnd(int n) { return n > 0 ? (int)(app_rand() % (unsigned)n) : 0; }

static unsigned time_seed(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (unsigned)(tv.tv_sec * 2654435761u ^ tv.tv_usec);
}

/* ---- time and saving ---------------------------------------------- */
int app_seconds(void)
{
    struct timeval now;
    if (H.over) return H.seconds;
    gettimeofday(&now, NULL);
    return H.seconds + (int)(now.tv_sec - t_resume.tv_sec);
}

static void pause_clock(void)
{
    H.seconds = app_seconds();
    gettimeofday(&t_resume, NULL);
}

void app_save(void)
{
    FILE *f;
    char tmp[300], dst[300];
    pause_clock();
    snprintf(dst, sizeof dst, "%s", ui_save_path(A->file));
    snprintf(tmp, sizeof tmp, "%s.tmp", dst);
    if ((f = fopen(tmp, "wb")) == NULL) return;
    if (fwrite(&H, sizeof H, 1, f) == 1 && fwrite(A->state, A->size, 1, f) == 1) {
        fclose(f);
        rename(tmp, dst);
    } else fclose(f);
}

static int load(void)
{
    FILE *f = fopen(ui_save_path(A->file), "rb");
    Head h;
    unsigned char *s;
    int ok = 0;
    if (!f) return 0;
    s = malloc(A->size);
    if (s && fread(&h, sizeof h, 1, f) == 1 && h.magic == (int)A->magic && h.version == STATEFILE_VERSION &&
        h.size == (int)A->size && h.level >= 0 && h.level < A->nlevels && fread(s, A->size, 1, f) == 1) {
        H = h;
        memcpy(A->state, s, A->size);
        ok = 1;
    }
    free(s);
    fclose(f);
    gettimeofday(&t_resume, NULL);
    return ok;
}

/* ---- undo --------------------------------------------------------- */
void app_push_undo(void)
{
    if (!undo_buf) return;
    memcpy(undo_buf + (size_t)((undo_head + nundo) % MAXUNDO) * A->size, A->state, A->size);
    if (nundo < MAXUNDO) nundo++;
    else undo_head = (undo_head + 1) % MAXUNDO;
}

void app_pop_undo(void) { if (nundo) nundo--; }
void app_clear_undo(void) { nundo = undo_head = 0; }
int app_can_undo(void) { return nundo > 0; }

void app_undo(void)
{
    if (!nundo || H.over || later_fn) return;
    nundo--;
    memcpy(A->state, undo_buf + (size_t)((undo_head + nundo) % MAXUNDO) * A->size, A->size);
    if (A->undone) A->undone();
    app_save();
    app_redraw();
}

/* ---- timer -------------------------------------------------------- */
static void timer_proc(void)
{
    void (*fn)(void) = later_fn;
    later_fn = NULL;
    if (fn) fn();
}

void app_later(int ms, void (*fn)(void))
{
    later_fn = fn;
    SetHardTimer("app_later", timer_proc, ms);
}

int app_busy(void) { return later_fn != NULL; }

static void cancel_later(void)
{
    if (later_fn) { ClearTimer(timer_proc); later_fn = NULL; }
}

/* ---- drawing ------------------------------------------------------ */
void app_info(const char *fmt, ...)
{
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    FillArea(0, UI_TB, SW, APP_TOP - UI_TB, WHITE);
    SetFont(F_TEXT, BLACK);
    DrawTextRect(UI_PAD, UI_TB, SW - 2 * UI_PAD, APP_TOP - UI_TB, buf, ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
}

static void bar_geom(int n, int i, int *x, int *y, int *w, int *h)
{
    int tw = SW - 2 * UI_PAD, gap = 14;
    *w = (tw - (n - 1) * gap) / n;
    *x = UI_PAD + i * (*w + gap);
    *y = APP_BOTTOM + 14;
    *h = SH - *y - UI_PAD;
}

void app_bar(int n, const char *const *labels, const int *styles)
{
    int i, x, y, w, h;
    if (H.over) return;
    FillArea(0, APP_BOTTOM, SW, SH - APP_BOTTOM, WHITE);
    for (i = 0; i < n; i++) {
        bar_geom(n, i, &x, &y, &w, &h);
        ui_button(x, y, w, h, labels[i], F_BOLD, styles ? styles[i] : UI_NORMAL);
    }
}

int app_bar_hit(int px, int py, int n)
{
    int i, x, y, w, h;
    for (i = 0; i < n; i++) {
        bar_geom(n, i, &x, &y, &w, &h);
        if (ui_inside(px, py, x, y - 7, w, h + 14)) return i;
    }
    return -1;
}

static void header(void)
{
    const char *l1 = NULL, *l2 = NULL;
    int d1 = 0, d2 = 0;
    if (A->a1) l1 = A->a1(&d1);
    if (A->undo) { l2 = "R\xC3\xBC" "ckg\xC3\xA4" "ngig"; d2 = !nundo || H.over; }
    else if (A->a2) l2 = A->a2(&d2);
    ui_header_set_disabled(d1, d2);
    ui_header(A->title, l1, l2);
}

static void paint(void)
{
    ClearScreen();
    header();
    A->draw();
    if (H.over) {
        static const char *const l[1] = { "Neues Spiel" };
        static const int st[1] = { UI_PRIMARY };
        int x, y, w, h;
        FillArea(0, APP_BOTTOM, SW, SH - APP_BOTTOM, WHITE);
        bar_geom(1, 0, &x, &y, &w, &h);
        ui_button(x, y, w, h, l[0], F_BOLD, st[0]);
    }
}

void app_redraw(void) { paint(); PartialUpdate(0, 0, SW, SH); }
void app_redraw_full(void) { paint(); FullUpdate(); }

/* ---- game flow ---------------------------------------------------- */
int app_level(void) { return H.level; }
int app_over(void) { return H.over; }
int app_is_daily(void) { return H.daily; }

static void start(int level, int daily)
{
    cancel_later();
    H.level = level;
    H.over = 0;
    H.daily = daily;
    H.seconds = 0;
    H.counted = 0;
    app_clear_undo();
    app_srand(daily ? (unsigned)(ui_today() * 31 + level + A->magic) : time_seed());
    memset(A->state, 0, A->size);
    A->new_game(level);
    if (daily) app_srand(time_seed());
    gettimeofday(&t_resume, NULL);
}

void app_new(int level)
{
    ShowHourglass();
    start(level, 0);
    HideHourglass();
    app_save();
    app_redraw_full();
}

static void new_daily(void)
{
    ShowHourglass();
    start(H.level, 1);
    HideHourglass();
    app_save();
    app_redraw_full();
}

/* a game counts as started with its first move */
void app_mark_dirty_start(void)
{
    if (!H.counted) { H.counted = 1; H.played[H.level]++; }
}

void app_finish(int won, int score, const char *title, const char *text)
{
    static char buf[600];
    if (H.over) return;
    app_mark_dirty_start();
    pause_clock();
    H.over = won ? 1 : 2;
    if (!A->score_unit) score = H.seconds;
    if (won) {
        char t[16], tb[16];
        H.won[H.level]++;
        if (score >= 0 && (!H.best[H.level] || score + 1 < H.best[H.level])) H.best[H.level] = score + 1;
        if (score < 0) snprintf(buf, sizeof buf, "%s", text);
        else if (!A->score_unit) {
            ui_fmt_time(t, sizeof t, score);
            ui_fmt_time(tb, sizeof tb, H.best[H.level] - 1);
            snprintf(buf, sizeof buf, "%s\n\nZeit: %s\nBestzeit (%s): %s", text, t, A->levels[H.level], tb);
        } else
            snprintf(buf, sizeof buf, "%s\n\n%s: %d\nBestwert (%s): %d", text, A->score_unit, score,
                     A->levels[H.level], H.best[H.level] - 1);
    } else snprintf(buf, sizeof buf, "%s", text);
    app_save();
    app_redraw();
    ui_info(title, buf);
}

/* ---- menu --------------------------------------------------------- */
enum { M_LEVEL = 500, M_DAILY = 600 };

static void show_stats(void)
{
    static char buf[900];
    int i, n = 0;
    buf[0] = 0;
    for (i = 0; i < A->nlevels; i++) {
        char best[40] = "-";
        if (H.best[i]) {
            if (A->score_unit) snprintf(best, sizeof best, "%d %s", H.best[i] - 1, A->score_unit);
            else ui_fmt_time(best, sizeof best, H.best[i] - 1);
        }
        n += snprintf(buf + n, sizeof buf - n, "%s: %d von %d gewonnen, best %s\n", A->levels[i],
                      H.won[i], H.played[i], best);
        if (n >= (int)sizeof buf - 1) break;
    }
    ui_info("Statistik", buf);
}

static void menu_cb(int id)
{
    if (id >= M_LEVEL && id < M_LEVEL + A->nlevels) app_new(id - M_LEVEL);
    else if (id == M_DAILY) new_daily();
    else if (id == UI_M_NEW) app_new(H.level);
    else if (id == UI_M_RULES) ui_info("Spielregeln", A->rules);
    else if (id == UI_M_STATS) show_stats();
    else if (id == UI_M_QUIT) { app_save(); CloseApp(); }
    else if (id > 0 && id < 100 && A->on_menu) A->on_menu(id);
}

static void open_menu(void)
{
    static UiMenuItem items[16];
    static char labels[APP_MAXLEVELS][80];
    int i, n = 0;
    for (i = 0; i < A->nlevels; i++) {
        snprintf(labels[i], sizeof labels[i], "%sNeu: %s", i == H.level ? "\xE2\x9C\x93 " : "", A->levels[i]);
        items[n].id = M_LEVEL + i; items[n].label = labels[i]; items[n].enabled = 1; n++;
    }
    if (A->daily) { items[n].id = M_DAILY; items[n].label = "Tagesaufgabe"; items[n].enabled = 1; n++; }
    if (A->menu) n += A->menu(items + n);
    ui_menu(A->title, items, n, UI_STD_ALL, NULL, menu_cb);
}

/* ---- events ------------------------------------------------------- */
static int long_done;

static int handler(int type, int par1, int par2)
{
    switch (type) {
      case EVT_INIT:
        ui_init();
        APP_TOP = UI_TB + SH / 22 + 8;
        APP_BOTTOM = SH - SH / 12;
        if (A->undo) undo_buf = malloc((size_t)MAXUNDO * A->size);
        if (A->init) A->init();
        if (!load()) {
            memset(&H, 0, sizeof H);
            H.magic = (int)A->magic; H.version = STATEFILE_VERSION; H.size = (int)A->size;
            ShowHourglass();
            start(A->def_level, 0);
            HideHourglass();
        }
        return 1;
      case EVT_SHOW:
      case EVT_FOREGROUND:
        gettimeofday(&t_resume, NULL);
        app_redraw_full();
        return 1;
      case EVT_POINTERDOWN:
        long_done = 0;
        return 1;
      case EVT_POINTERLONG:
        if (A->longtap && !H.over && par2 >= UI_TB && par2 < APP_BOTTOM && !later_fn) {
            long_done = 1;
            A->longtap(par1, par2);
        }
        return 1;
      case EVT_POINTERUP: {
        int h;
        if (long_done) { long_done = 0; return 1; }
        h = ui_header_hit(par1, par2);
        if (h == UI_HIT_MENU) open_menu();
        else if (h == UI_HIT_A1) { int d = 0; if (A->a1) { A->a1(&d); if (!d && !later_fn) A->on_a1(); } }
        else if (h == UI_HIT_A2) {
            if (A->undo) app_undo();
            else { int d = 0; if (A->a2) { A->a2(&d); if (!d && !later_fn) A->on_a2(); } }
        } else if (h == UI_HIT_NONE) {
            if (H.over && par2 >= APP_BOTTOM) app_new(H.level);
            else if (!later_fn) A->tap(par1, par2);
        }
        return 1;
      }
      case EVT_KEYPRESS:
        if (par1 == IV_KEY_BACK || par1 == IV_KEY_HOME) { app_save(); CloseApp(); return 1; }
        if (par1 == IV_KEY_MENU) { open_menu(); return 1; }
        if (A->key && A->key(par1)) return 1;
        if (par1 == IV_KEY_PREV && A->undo) { app_undo(); return 1; }
        return 0;
      case EVT_BACKGROUND:
      case EVT_HIDE:
        app_save();
        return 1;
      case EVT_EXIT:
        cancel_later();
        app_save();
        return 1;
    }
    return 0;
}

void app_run(const AppDef *def)
{
    A = def;
    InkViewMain(handler);
}
