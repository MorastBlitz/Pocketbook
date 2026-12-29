/* Simulator: renders into a grey buffer. Commands are read from stdin:
 *   tap X Y | long X Y | menu ID | shot FILE.pgm | run (fire timers) | key N | quit  */
#include "inkview.h"
#include <ft2build.h>
#include FT_FREETYPE_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>

#define W 1072
#define H 1448
static unsigned char fb[H][W];
static int cx0, cy0, cx1 = W, cy1 = H, fcolor;
static const ifont *cur;
static FT_Library ft;
static FT_Face face[2];
static iv_handler app;
static iv_menuhandler menu_h;
static iv_timerproc timer;

static int grey(int c) { return c & 255; }
static void px(int x, int y, int v) { if (x >= cx0 && y >= cy0 && x < cx1 && y < cy1) fb[y][x] = (unsigned char)v; }
void DrawPixel(int x, int y, int c) { px(x, y, grey(c)); }
void FillArea(int x, int y, int w, int h, int c)
{ int i, j; for (j = y; j < y + h; j++) for (i = x; i < x + w; i++) px(i, j, grey(c)); }
void DrawLine(int x1, int y1, int x2, int y2, int c)
{
    int dx = abs(x2 - x1), sx = x1 < x2 ? 1 : -1, dy = -abs(y2 - y1), sy = y1 < y2 ? 1 : -1, e = dx + dy;
    for (;;) { px(x1, y1, grey(c)); if (x1 == x2 && y1 == y2) break;
        if (2 * e >= dy) { e += dy; x1 += sx; } else { e += dx; y1 += sy; } }
}
void DrawRect(int x, int y, int w, int h, int c)
{ FillArea(x, y, w, 1, c); FillArea(x, y + h - 1, w, 1, c); FillArea(x, y, 1, h, c); FillArea(x + w - 1, y, 1, h, c); }
void DrawRectRound(int x, int y, int w, int h, int c, int r)
{
    int i, j, x1 = x + w - 1, y1 = y + h - 1;
    FillArea(x + r, y, w - 2 * r, 1, c); FillArea(x + r, y1, w - 2 * r, 1, c);
    FillArea(x, y + r, 1, h - 2 * r, c); FillArea(x1, y + r, 1, h - 2 * r, c);
    for (j = 0; j < r; j++) for (i = 0; i < r; i++) {      /* corners: pixels at distance r from the centre */
        int d = (r - i) * (r - i) + (r - j) * (r - j);
        if (d > r * r || d <= (r - 1) * (r - 1)) continue;
        DrawPixel(x + i, y + j, c); DrawPixel(x1 - i, y + j, c); DrawPixel(x + i, y1 - j, c); DrawPixel(x1 - i, y1 - j, c);
    }
}
void SetClip(int x, int y, int w, int h)
{ cx0 = x < 0 ? 0 : x; cy0 = y < 0 ? 0 : y; cx1 = x + w > W ? W : x + w; cy1 = y + h > H ? H : y + h; }
void ClearScreen(void) { memset(fb, 255, sizeof fb); }
void FullUpdate(void) {}
void PartialUpdate(int x, int y, int w, int h) { (void)x; (void)y; (void)w; (void)h; }
void DynamicUpdate(int x, int y, int w, int h) { (void)x; (void)y; (void)w; (void)h; }
void DynamicUpdateBW(int x, int y, int w, int h) { (void)x; (void)y; (void)w; (void)h; }
ifont *OpenFont(const char *name, int size, int aa)
{ ifont *f = calloc(1, sizeof *f); (void)aa; f->size = size; f->bold = strcmp(name, "bold") == 0; return f; }
void CloseFont(ifont *f) { free(f); }
void SetFont(const ifont *f, int c) { cur = f; fcolor = grey(c); }
static unsigned utf8(const char **s)
{
    const unsigned char *p = (const unsigned char *)*s; unsigned c = *p++; int n = 0;
    if (c >= 0xF0) { c &= 7; n = 3; } else if (c >= 0xE0) { c &= 15; n = 2; } else if (c >= 0xC0) { c &= 31; n = 1; }
    while (n--) c = (c << 6) | (*p++ & 63);
    *s = (const char *)p; return c;
}
static int text_width(const char *s, int len)
{
    const char *e = s + len; int w = 0;
    FT_Face f = face[cur->bold];
    FT_Set_Pixel_Sizes(f, 0, cur->size);
    while (s < e && *s) { unsigned c = utf8(&s); if (!FT_Load_Char(f, c, FT_LOAD_DEFAULT)) w += f->glyph->advance.x >> 6; }
    return w;
}
int StringWidth(const char *s) { return text_width(s, (int)strlen(s)); }
static void text(int x, int y, const char *s, int len)
{
    const char *e = s + len; FT_Face f = face[cur->bold]; int base = y + cur->size * 80 / 100;
    FT_Set_Pixel_Sizes(f, 0, cur->size);
    while (s < e && *s) {
        unsigned c = utf8(&s), i, j;
        if (FT_Load_Char(f, c, FT_LOAD_RENDER)) continue;
        FT_Bitmap *b = &f->glyph->bitmap;
        if (!FT_Get_Char_Index(f, c)) fprintf(stderr, "missing glyph U+%04X\n", c);
        for (j = 0; j < b->rows; j++) for (i = 0; i < b->width; i++) {
            int a = b->buffer[j * b->pitch + i], X = x + f->glyph->bitmap_left + (int)i, Y = base - f->glyph->bitmap_top + (int)j;
            if (a && X >= cx0 && Y >= cy0 && X < cx1 && Y < cy1) fb[Y][X] = (unsigned char)(fb[Y][X] + (fcolor - fb[Y][X]) * a / 255);
        }
        x += f->glyph->advance.x >> 6;
    }
}
void DrawString(int x, int y, const char *s) { text(x, y, s, (int)strlen(s)); }
char *DrawTextRect(int x, int y, int w, int h, const char *s, int flags)
{
    const char *lines[64]; int len[64], n = 0, lh = cur->size * 118 / 100, i, ty;
    const char *p = s;
    while (*p && n < 64) {
        const char *q = p, *brk = NULL;
        while (*q && *q != '\n') {
            const char *r = q; utf8(&r);
            if (text_width(p, (int)(r - p)) > w && q > p) break;
            if (*q == ' ') brk = q;
            q = r;
        }
        if (*q && *q != '\n' && *q != ' ' && brk) q = brk;
        lines[n] = p; len[n] = (int)(q - p); n++;
        p = (*q == '\n' || *q == ' ') ? q + 1 : q;
    }
    if (flags & DOTS && n * lh > h + lh / 3 && n > 1) fprintf(stderr, "truncated: %s\n", s);
    if (n == 1 && text_width(s, (int)strlen(s)) > w) fprintf(stderr, "too wide: %s\n", s);
    ty = y; if (flags & VALIGN_MIDDLE) ty = y + (h - n * lh) / 2; if (flags & VALIGN_BOTTOM) ty = y + h - n * lh;
    for (i = 0; i < n; i++) {
        int tw = text_width(lines[i], len[i]), tx = x;
        if (flags & ALIGN_CENTER) tx = x + (w - tw) / 2; if (flags & ALIGN_RIGHT) tx = x + w - tw;
        text(tx, ty + i * lh, lines[i], len[i]);
    }
    return NULL;
}
int ScreenWidth(void) { return W; }
int ScreenHeight(void) { return H; }
void SetPanelType(int t) { (void)t; }
void OpenMenu(imenu *m, int pos, int x, int y, iv_menuhandler h)
{ (void)pos; (void)x; (void)y; menu_h = h; for (; m->type; m++) if (m->text) printf("  menu %d: %s\n", m->index, m->text); }
void Dialog(int icon, const char *t, const char *s, const char *b1, const char *b2, iv_dialoghandler h)
{ (void)icon; (void)b2; (void)h; (void)b1; printf("DIALOG [%s] %s\n", t, s); }
void Message(int icon, const char *t, const char *s, int ms) { (void)icon; (void)t; (void)ms; printf("MESSAGE %s\n", s); }
void ShowHourglass(void) {}
void HideHourglass(void) {}
void SetHardTimer(const char *n, iv_timerproc p, int ms) { (void)n; (void)ms; timer = p; }
void ClearTimer(iv_timerproc p) { if (timer == p) timer = NULL; }
void CloseApp(void) { app(EVT_EXIT, 0, 0); exit(0); }
void InkViewMain(iv_handler h)
{
    char line[256], cmd[16], arg[200];
    app = h;
    FT_Init_FreeType(&ft);
    if (FT_New_Face(ft, "/System/Library/Fonts/Supplemental/Arial.ttf", 0, &face[0]) ||
        FT_New_Face(ft, "/System/Library/Fonts/Supplemental/Arial Bold.ttf", 0, &face[1])) exit(2);
    ClearScreen();
    h(EVT_INIT, 0, 0); h(EVT_SHOW, 0, 0);
    while (fgets(line, sizeof line, stdin)) {
        int a = 0, b = 0;
        if (sscanf(line, "%15s", cmd) != 1) continue;
        if (!strcmp(cmd, "tap") && sscanf(line, "%*s %d %d", &a, &b) == 2) { h(EVT_POINTERDOWN, a, b); h(EVT_POINTERUP, a, b); }
        else if (!strcmp(cmd, "long") && sscanf(line, "%*s %d %d", &a, &b) == 2) { h(EVT_POINTERDOWN, a, b); h(EVT_POINTERLONG, a, b); h(EVT_POINTERUP, a, b); }
        else if (!strcmp(cmd, "drag")) { int x1, y1, x2, y2, n = 12, i;
            if (sscanf(line, "%*s %d %d %d %d %d", &x1, &y1, &x2, &y2, &n) >= 4) {
                h(EVT_POINTERDOWN, x1, y1);
                for (i = 1; i < n; i++) h(EVT_POINTERMOVE, x1 + (x2 - x1) * i / n, y1 + (y2 - y1) * i / n);
                h(EVT_POINTERUP, x2, y2); } }
        else if (!strcmp(cmd, "down") && sscanf(line, "%*s %d %d", &a, &b) == 2) h(EVT_POINTERDOWN, a, b);
        else if (!strcmp(cmd, "move") && sscanf(line, "%*s %d %d", &a, &b) == 2) h(EVT_POINTERMOVE, a, b);
        else if (!strcmp(cmd, "up") && sscanf(line, "%*s %d %d", &a, &b) == 2) h(EVT_POINTERUP, a, b);
        else if (!strcmp(cmd, "key") && sscanf(line, "%*s %d", &a) == 1) h(EVT_KEYPRESS, a, 0);
        else if (!strcmp(cmd, "menu") && sscanf(line, "%*s %d", &a) == 1) { h(EVT_POINTERDOWN, W - 30, 30); h(EVT_POINTERUP, W - 30, 30); if (menu_h) menu_h(a); }
        else if (!strcmp(cmd, "run")) { int n = 0; while (timer && n++ < 500) { iv_timerproc t = timer; timer = NULL; t(); } }
        else if (!strcmp(cmd, "time")) { struct timeval tv; static struct timeval t0; gettimeofday(&tv, NULL); if (t0.tv_sec) printf("TIME %ld ms\n", (tv.tv_sec - t0.tv_sec) * 1000 + (tv.tv_usec - t0.tv_usec) / 1000); t0 = tv; }
        else if (!strcmp(cmd, "shot") && sscanf(line, "%*s %199s", arg) == 1) {
            FILE *f = fopen(arg, "wb"); if (f) { fprintf(f, "P5\n%d %d\n255\n", W, H); fwrite(fb, 1, sizeof fb, f); fclose(f); }
        } else if (!strcmp(cmd, "quit")) break;
    }
}
char *sim_name = "sim";
