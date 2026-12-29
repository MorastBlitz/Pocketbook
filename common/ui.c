#include "ui.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

int SW, SH, UI_TB, UI_PAD;

#ifndef UI_STATE_DIR                    /* overridden by the simulator build */
#define UI_STATE_DIR "/mnt/ext1/system/state"
#endif

/* Start log for diagnosis: /mnt/ext1/system/state/apps.log */
void ui_log(const char *what)
{
    FILE *f = fopen("/mnt/ext1/system/state/apps.log", "a");
    if (f) {
        time_t t = time(NULL);
        char ts[32];
        strftime(ts, sizeof ts, "%Y-%m-%d %H:%M:%S", localtime(&t));
        fprintf(f, "%s %s\n", ts, what);
        fclose(f);
    }
}

extern char *program_invocation_name;
__attribute__((constructor)) static void ui_log_start(void)
{
    char buf[300];
    snprintf(buf, sizeof buf, "start %s", program_invocation_name ? program_invocation_name : "?");
    ui_log(buf);
}
ifont *F_SMALL, *F_TEXT, *F_BOLD, *F_TITLE, *F_BIG, *F_HUGE;

void ui_init(void)
{
    ui_log("ui_init");
    SetPanelType(PANEL_DISABLED);
    SW = ScreenWidth();
    SH = ScreenHeight();
    UI_TB = SH / 14;
    UI_PAD = SW / 40;
    F_SMALL = OpenFont(DEFAULTFONT, SH / 60, 1);
    F_TEXT  = OpenFont(DEFAULTFONT, SH / 46, 1);
    F_BOLD  = OpenFont(DEFAULTFONTB, SH / 40, 1);
    F_TITLE = OpenFont(DEFAULTFONTB, SH / 28, 1);
    F_BIG   = OpenFont(DEFAULTFONTB, SH / 18, 1);
    F_HUGE  = OpenFont(DEFAULTFONTB, SH / 10, 1);
    mkdir("/mnt/ext1/system/state", 0755);
    ui_log("ui_init ok");
}

/* ================================================================== */
/* graphics                                                            */
/* ================================================================== */

void ui_fill_circle(int cx, int cy, int r, int c)
{
    int y;
    if (r < 1) { FillArea(cx, cy, 1, 1, c); return; }
    for (y = -r; y <= r; y++) {
        int hw = (int)floor(sqrt((double)r * r - (double)y * y) + 0.5);
        FillArea(cx - hw, cy + y, 2 * hw + 1, 1, c);
    }
}

void ui_ring(int cx, int cy, int r, int t, int c)
{
    int y;
    for (y = -r; y <= r; y++) {
        int ho = (int)floor(sqrt((double)r * r - (double)y * y) + 0.5);
        int ri = r - t, hi = (abs(y) < ri) ? (int)floor(sqrt((double)ri * ri - (double)y * y) + 0.5) : -1;
        if (hi < 0) FillArea(cx - ho, cy + y, 2 * ho + 1, 1, c);
        else {
            FillArea(cx - ho, cy + y, ho - hi, 1, c);
            FillArea(cx + hi + 1, cy + y, ho - hi, 1, c);
        }
    }
}

void ui_fill_poly(const int *xs, const int *ys, int n, int c)
{
    int miny = ys[0], maxy = ys[0], i, y, nodes[32];
    for (i = 1; i < n; i++) {
        if (ys[i] < miny) miny = ys[i];
        if (ys[i] > maxy) maxy = ys[i];
    }
    for (y = miny; y <= maxy; y++) {
        int nn = 0, j = n - 1;
        double fy = y + 0.5;
        for (i = 0; i < n; i++) {
            if (((ys[i] < fy && ys[j] >= fy) || (ys[j] < fy && ys[i] >= fy)) && nn < 32)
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
            if (nodes[i + 1] > nodes[i]) FillArea(nodes[i], y, nodes[i + 1] - nodes[i], 1, c);
    }
}

void ui_outlined_poly(const int *xs, const int *ys, int n, int cx, int cy, int r, int t, int fill)
{
    int i, xi[32], yi[32];
    double k = r > t ? (double)(r - t) / r : 0;
    ui_fill_poly(xs, ys, n, BLACK);
    for (i = 0; i < n && i < 32; i++) {
        xi[i] = cx + (int)floor((xs[i] - cx) * k + 0.5);
        yi[i] = cy + (int)floor((ys[i] - cy) * k + 0.5);
    }
    ui_fill_poly(xi, yi, n, fill);
}

void ui_thick_line(double x1, double y1, double x2, double y2, double w, int c)
{
    double dx = x2 - x1, dy = y2 - y1, l = sqrt(dx * dx + dy * dy), nx, ny;
    int xs[4], ys[4];
    if (l < 0.5) return;
    if (w < 1.5) { DrawLine((int)x1, (int)y1, (int)x2, (int)y2, c); return; }
    nx = -dy / l * w / 2; ny = dx / l * w / 2;
    xs[0] = (int)floor(x1 + nx + 0.5); ys[0] = (int)floor(y1 + ny + 0.5);
    xs[1] = (int)floor(x2 + nx + 0.5); ys[1] = (int)floor(y2 + ny + 0.5);
    xs[2] = (int)floor(x2 - nx + 0.5); ys[2] = (int)floor(y2 - ny + 0.5);
    xs[3] = (int)floor(x1 - nx + 0.5); ys[3] = (int)floor(y1 - ny + 0.5);
    ui_fill_poly(xs, ys, 4, c);
}

void ui_thick_rect(int x, int y, int w, int h, int t, int c)
{
    FillArea(x, y, w, t, c);
    FillArea(x, y + h - t, w, t, c);
    FillArea(x, y, t, h, c);
    FillArea(x + w - t, y, t, h, c);
}

void ui_round_rect(int x, int y, int w, int h, int rad, int t, int border, int fill)
{
    /* filled rounded rectangle with a border of thickness t */
    int i;
    if (rad * 2 > h) rad = h / 2;
    if (rad * 2 > w) rad = w / 2;
    for (i = 0; i < 2; i++) {
        int col = i == 0 ? border : fill, o = i == 0 ? 0 : t, r = rad - o, yy;
        int x0 = x + o, y0 = y + o, ww = w - 2 * o, hh = h - 2 * o;
        if (ww <= 0 || hh <= 0) break;
        if (r < 0) r = 0;
        FillArea(x0, y0 + r, ww, hh - 2 * r, col);
        for (yy = 0; yy < r; yy++) {
            double dy = r - yy - 0.5;
            int dx = (int)floor(r - sqrt((double)r * r - dy * dy) + 0.5);
            FillArea(x0 + dx, y0 + yy, ww - 2 * dx, 1, col);
            FillArea(x0 + dx, y0 + hh - 1 - yy, ww - 2 * dx, 1, col);
        }
    }
}

void ui_shape(int shape, int fill, int cx, int cy, int r)
{
    int t = r / 5 > 3 ? r / 5 : 3;
    int col = fill == 2 ? BLACK : (fill == 1 ? UI_GREY : WHITE);
    switch (shape) {
      case UI_SH_CIRCLE:
        ui_fill_circle(cx, cy, r, BLACK);
        if (fill != 2) ui_fill_circle(cx, cy, r - t, col);
        break;
      case UI_SH_SQUARE: {
        int a = (r * 17) / 20;
        FillArea(cx - a, cy - a, 2 * a, 2 * a, BLACK);
        if (fill != 2) FillArea(cx - a + t, cy - a + t, 2 * (a - t), 2 * (a - t), col);
        break;
      }
      case UI_SH_TRIANGLE: {
        int xs[3] = { cx, cx + r, cx - r };
        int ys[3] = { cy - r, cy + (r * 4) / 5, cy + (r * 4) / 5 };
        if (fill == 2) ui_fill_poly(xs, ys, 3, BLACK);
        else ui_outlined_poly(xs, ys, 3, cx, cy + r / 5, r, (t * 3) / 2, col);
        break;
      }
      case UI_SH_DIAMOND: {
        int xs[4] = { cx, cx + r, cx, cx - r };
        int ys[4] = { cy - r, cy, cy + r, cy };
        if (fill == 2) ui_fill_poly(xs, ys, 4, BLACK);
        else ui_outlined_poly(xs, ys, 4, cx, cy, r, (t * 4) / 3, col);
        break;
      }
      case UI_SH_STAR: {
        int xs[10], ys[10], i;
        for (i = 0; i < 10; i++) {
            double a = -M_PI / 2 + i * M_PI / 5, rr = (i & 1) ? r * 0.45 : r;
            xs[i] = cx + (int)floor(cos(a) * rr + 0.5);
            ys[i] = cy + (int)floor(sin(a) * rr + 0.5) + r / 10;
        }
        if (fill == 2) ui_fill_poly(xs, ys, 10, BLACK);
        else ui_outlined_poly(xs, ys, 10, cx, cy + r / 10, r, (t * 3) / 2, col);
        break;
      }
    }
}

/* ================================================================== */
/* header and buttons                                                  */
/* ================================================================== */

static const char *hdr_a1, *hdr_a2;
static int hdr_dis1, hdr_dis2;

static int hdr_bw(void) { return SW / 5; }

void ui_button(int x, int y, int w, int h, const char *label, ifont *f, int style)
{
    int fill = WHITE, text = BLACK, border = BLACK;
    int rad = h / 5 < 18 ? h / 5 : 18;
    if (style == UI_PRIMARY) { fill = BLACK; text = WHITE; }
    if (style == UI_SELECTED) { fill = UI_GREY_LIGHT; }
    if (style == UI_DISABLED) { text = UI_GREY; border = UI_GREY; }
    ui_round_rect(x, y, w, h, rad, style == UI_SELECTED ? 5 : 3, border, fill);
    if (label) {
        SetFont(f, text);
        DrawTextRect(x + 8, y + 2, w - 16, h - 4, (char *)label, ALIGN_CENTER | VALIGN_MIDDLE | DOTS);
    }
}

int ui_inside(int px, int py, int x, int y, int w, int h)
{
    return px >= x && py >= y && px < x + w && py < y + h;
}

void ui_header_set_disabled(int d1, int d2)
{
    hdr_dis1 = d1;
    hdr_dis2 = d2;
}

/* smaller font for labels that would not fit into a header button */
static ifont *fit(const char *label, int w)
{
    SetFont(F_BOLD, BLACK);
    return StringWidth((char *)label) <= w ? F_BOLD : F_TEXT;
}

void ui_header(const char *title, const char *a1, const char *a2)
{
    int bw = hdr_bw(), bh = UI_TB - 20, by = 10, x = SW - UI_PAD - bw;
    ifont *tf;
    hdr_a1 = a1;
    hdr_a2 = a2;
    FillArea(0, 0, SW, UI_TB, WHITE);
    ui_button(x, by, bw, bh, "Men\xC3\xBC", F_BOLD, UI_PRIMARY);
    if (a2) { x -= bw + 12; ui_button(x, by, bw, bh, a2, fit(a2, bw - 16), hdr_dis2 ? UI_DISABLED : UI_NORMAL); }
    if (a1) { x -= bw + 12; ui_button(x, by, bw, bh, a1, fit(a1, bw - 16), hdr_dis1 ? UI_DISABLED : UI_NORMAL); }
    tf = F_TITLE;
    SetFont(tf, BLACK);
    if (StringWidth((char *)title) > x - UI_PAD - 12) tf = F_BOLD;
    SetFont(tf, BLACK);
    DrawTextRect(UI_PAD, 0, x - UI_PAD - 12, UI_TB, (char *)title, ALIGN_LEFT | VALIGN_MIDDLE | DOTS);
    FillArea(0, UI_TB - 3, SW, 3, BLACK);
    hdr_dis1 = hdr_dis2 = 0;
}

int ui_header_hit(int px, int py)
{
    int bw = hdr_bw(), x = SW - UI_PAD - bw;
    if (py >= UI_TB) return UI_HIT_NONE;
    if (px >= x - 6) return UI_HIT_MENU;
    if (hdr_a2) { x -= bw + 12; if (px >= x - 6) return UI_HIT_A2; }
    if (hdr_a1) { x -= bw + 12; if (px >= x - 6) return UI_HIT_A1; }
    return UI_HIT_TITLE;
}

/* ================================================================== */
/* menu                                                                */
/* ================================================================== */

static imenu menu_buf[26];
static const char *menu_app;
static void (*menu_user_cb)(int id);

/* "Info" is the same in every app, so it is handled here and not in the apps. */
static void menu_dispatch(int id)
{
    if (id == UI_M_INFO) ui_info(menu_app, UI_INFO_TEXT);
    else if (menu_user_cb) menu_user_cb(id);
}

void ui_menu(const char *appname, const UiMenuItem *items, int nitems, int std,
             const char *new_label, void (*cb)(int id))
{
    int n = 0, i;
    menu_buf[n].type = ITEM_HEADER; menu_buf[n].index = 0;
    menu_buf[n].text = (char *)appname; menu_buf[n].submenu = NULL; n++;
    for (i = 0; i < nitems && n < 18; i++) {
        menu_buf[n].type = items[i].enabled ? ITEM_ACTIVE : ITEM_INACTIVE;
        menu_buf[n].index = items[i].id;
        menu_buf[n].text = (char *)items[i].label;
        menu_buf[n].submenu = NULL;
        n++;
    }
    if (nitems > 0) {
        menu_buf[n].type = ITEM_SEPARATOR; menu_buf[n].index = 0;
        menu_buf[n].text = NULL; menu_buf[n].submenu = NULL; n++;
    }
#define STD(flag, id, lab) if (std & (flag)) { menu_buf[n].type = ITEM_ACTIVE; \
        menu_buf[n].index = (id); menu_buf[n].text = (char *)(lab); menu_buf[n].submenu = NULL; n++; }
    STD(UI_STD_NEW, UI_M_NEW, new_label ? new_label : "Neues Spiel");
    STD(UI_STD_RULES, UI_M_RULES, "Spielregeln");
    STD(UI_STD_STATS, UI_M_STATS, "Statistik");
#undef STD
    menu_buf[n].type = ITEM_ACTIVE; menu_buf[n].index = UI_M_INFO;
    menu_buf[n].text = (char *)"Info"; menu_buf[n].submenu = NULL; n++;
    menu_buf[n].type = ITEM_ACTIVE; menu_buf[n].index = UI_M_QUIT;
    menu_buf[n].text = (char *)"Beenden"; menu_buf[n].submenu = NULL; n++;
    memset(&menu_buf[n], 0, sizeof(imenu));
    menu_app = appname;
    menu_user_cb = cb;
    OpenMenu(menu_buf, 0, SW - UI_PAD - SW / 2, UI_TB, menu_dispatch);
}

/* ================================================================== */
/* dialogs                                                             */
/* ================================================================== */

static void noop_dialog(int b) { (void)b; }
static void (*ask_cb)(int);
static void ask_dialog(int b) { if (ask_cb) ask_cb(b == 1); }

void ui_info(const char *title, const char *text)
{
    Dialog(ICON_INFORMATION, (char *)title, (char *)text, "OK", NULL, noop_dialog);
}

void ui_toast(const char *text, int ms)
{
    Message(ICON_INFORMATION, "", (char *)text, ms);
}

void ui_ask(const char *title, const char *text, const char *yes, const char *no,
            void (*cb)(int yes))
{
    ask_cb = cb;
    Dialog(ICON_QUESTION, (char *)title, (char *)text, (char *)yes, (char *)no, ask_dialog);
}

/* ================================================================== */
/* keypad                                                              */
/* ================================================================== */

static const char key_chars[12] = { '1', '2', '3', '4', '5', 'B', '6', '7', '8', '9', '0', 'K' };

void ui_keypad(int x, int y, int w, int h, int max_digit)
{
    int i, kw = w / 6, kh = h / 2;
    FillArea(x, y, w, h, WHITE);
    for (i = 0; i < 12; i++) {
        char lab[8];
        char ch = key_chars[i];
        int style = UI_NORMAL;
        if (ch == 'B') strcpy(lab, "\xE2\x86\x90");
        else if (ch == 'K') { strcpy(lab, "OK"); style = UI_PRIMARY; }
        else { lab[0] = ch; lab[1] = 0; }
        /* max_digit 9: all digits; smaller: only 1..max_digit */
        if (ch >= '0' && ch <= '9' && max_digit < 9 && (ch == '0' || ch - '0' > max_digit)) style = UI_DISABLED;
        ui_button(x + (i % 6) * kw + 5, y + (i / 6) * kh + 5, kw - 10, kh - 10, lab,
                  ch == 'K' ? F_BOLD : F_BIG, style);
    }
}

int ui_keypad_hit(int px, int py, int x, int y, int w, int h, int max_digit)
{
    int kw = w / 6, kh = h / 2, c, r;
    char ch;
    if (!ui_inside(px, py, x, y, w, h)) return 0;
    c = (px - x) / kw; r = (py - y) / kh;
    if (c < 0 || c > 5 || r < 0 || r > 1) return 0;
    ch = key_chars[r * 6 + c];
    if (ch >= '0' && ch <= '9' && max_digit < 9 && (ch == '0' || ch - '0' > max_digit)) return 0;
    return ch;
}

/* ================================================================== */
/* misc                                                                */
/* ================================================================== */

const char *ui_save_path(const char *file)
{
    static char buf[256];
    snprintf(buf, sizeof buf, UI_STATE_DIR "/%s", file);
    return buf;
}

int ui_today(void)
{
    time_t t = time(NULL);
    struct tm tm;
    localtime_r(&t, &tm);
    return (int)((t + tm.tm_gmtoff) / 86400);
}

void ui_fmt_time(char *b, int n, int s)
{
    snprintf(b, n, "%d:%02d", s / 60, s % 60);
}
