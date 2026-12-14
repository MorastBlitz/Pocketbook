/* Suchbild: find the differences, or find the objects in a room. */
#include <stdio.h>
#include <string.h>
#include "app.h"
#include "art.h"
#include "art_data.h"
#include "rooms.h"

#define MAXO 48
#define MAXD 10
typedef struct { short x, y, size; unsigned char icon, fill, flip; } Obj;
static struct {
    int room, n, nd, found_n, misses, hint;
    Obj a[MAXO], b[MAXO];           /* differences: both pictures; search: a = picture, b = list */
    unsigned char diff[MAXD], found[MAXD];
} G;
static int room_choice;             /* 0 = random */
static char msg[96];

static const char *const levels[] = { "Unterschiede: leicht", "Unterschiede: mittel", "Unterschiede: schwer",
                                      "Bildersuche: leicht", "Bildersuche: mittel", "Bildersuche: schwer" };
static const char rules[] =
    "Unterschiede: Finde alle Stellen, an denen sich die beiden Bilder unterscheiden. Ein Ding kann fehlen, "
    "ein anderes Muster haben, gespiegelt oder verschoben sein. Tippe die Stelle in einem der Bilder an.\n\n"
    "Bildersuche: Oben stehen die gesuchten Dinge. Jedes ist genau einmal mit gleichem Muster und gleicher "
    "Richtung im gro\xC3\x9F" "en Bild. Tippe es dort an.\n\n"
    "Den Raum w\xC3\xA4hlst du im Men\xC3\xBC. Es gibt keine Zeitgrenze.\n\nSymbole: game-icons.net (CC BY 3.0).";

static int searching(void) { return app_level() >= 3; }

/* ---- geometry ------------------------------------------------------ */
#define PW (SW - 2 * UI_PAD)
static int diff_h(void) { return (APP_BOTTOM - APP_TOP - 30) / 2; }
static int diff_y(int i) { return APP_TOP + i * (diff_h() + 18); }
#define TILE_H 150
static int list_h(void) { return G.nd > 6 ? 2 * TILE_H + 10 : TILE_H + 10; }
static int pic_y(void) { return APP_TOP + list_h() + 14; }
static int pic_h(void) { return SH - UI_PAD - pic_y() - (app_over() ? SH - APP_BOTTOM - UI_PAD : 0); }

static void shuffle(int *v, int n)
{
    int i;
    for (i = n - 1; i > 0; i--) { int j = app_rnd(i + 1), t = v[i]; v[i] = v[j]; v[j] = t; }
}

static int asymmetric(int icon)
{
    const unsigned char *m = art_data[icon];
    int u, v, d = 0, s = 0;
    for (v = 0; v < ART_N; v += 4)
        for (u = 0; u < ART_N; u += 4) {
            int i = v * ART_N + u, j = v * ART_N + ART_N - 1 - u;
            int a = (i & 1) ? m[i >> 1] >> 4 : m[i >> 1] & 15, b = (j & 1) ? m[j >> 1] >> 4 : m[j >> 1] & 15;
            d += a > b ? a - b : b - a;
            s += a;
        }
    return d * 100 > s * 45;
}

static int random_fill(void)
{
    static const int f[8] = { ART_SOLID, ART_SOLID, ART_SOLID, ART_OUTLINE, ART_OUTLINE, ART_GREY, ART_STRIPES, ART_SOLID };
    return f[app_rnd(8)];
}

static void new_differences(int level)
{
    static const int cols[3] = { 4, 5, 5 }, rows[3] = { 2, 2, 3 }, nd[3] = { 3, 5, 7 };
    int c = cols[level], r = rows[level], n = c * r, cw = PW / c, ch = diff_h() / r, i, k;
    int items[ROOM_MAX], slot[MAXO], done = 0;
    G.n = n; G.nd = nd[level];
    for (i = 0; i < rooms[G.room].n; i++) items[i] = rooms[G.room].item[i];
    shuffle(items, rooms[G.room].n);
    for (i = 0; i < n; i++) {
        int max = (cw < ch ? cw : ch) - 8, size = max * (70 + app_rnd(16)) / 100;
        Obj *o = &G.a[i];
        o->icon = (unsigned char)items[i % rooms[G.room].n];
        o->size = (short)size;
        o->x = (short)((i % c) * cw + 4 + app_rnd(cw - size - 7));
        o->y = (short)((i / c) * ch + ch - size - 4 - app_rnd((ch - size - 6) / 3 + 1));
        o->fill = (unsigned char)random_fill();
        o->flip = (unsigned char)app_rnd(2);
        G.b[i] = *o;
        slot[i] = i;
    }
    shuffle(slot, n);
    for (k = 0; k < n && done < G.nd; k++) {
        Obj *o;
        int s = slot[k], kind = app_rnd(4), side = app_rnd(2);
        o = side ? &G.b[s] : &G.a[s];
        if (kind == 3) {                              /* moved sideways inside its place */
            int left = (s % c) * cw + 4, right = left + cw - 8 - o->size, shift = cw / 6;
            if (right - o->x >= shift) o->x = (short)(right);
            else if (o->x - left >= shift) o->x = (short)(left);
            else kind = 1;
        }
        if (kind == 2) { if (asymmetric(o->icon)) o->flip = !o->flip; else kind = 1; }
        if (kind == 1) o->fill = (unsigned char)(o->fill == ART_SOLID ? (app_rnd(2) ? ART_OUTLINE : ART_STRIPES) : ART_SOLID);
        if (kind == 0) o->size = 0;                   /* missing */
        G.diff[done++] = (unsigned char)s;
    }
}

static int overlaps(const Obj *o, int n, int x, int y, int s)
{
    int i;
    for (i = 0; i < n; i++)
        if (x < o[i].x + o[i].size * 9 / 10 && o[i].x < x + s * 9 / 10 &&
            y < o[i].y + o[i].size * 9 / 10 && o[i].y < y + s * 9 / 10) return 1;
    return 0;
}

static void new_search(int level)
{
    static const int count[3] = { 14, 24, 40 }, nd[3] = { 5, 7, 10 }, lo[3] = { 150, 120, 96 }, var[3] = { 50, 40, 30 };
    int items[ROOM_MAX], i, c, cols = level == 0 ? 4 : level == 1 ? 5 : 6, rows, n = count[level], H;
    int cells[64], nc, cw, ch;
    G.nd = nd[level];
    H = SH - UI_PAD - pic_y();
    rows = (n + cols - 1) / cols;
    if (level == 0) rows = 4; else if (level == 1) rows = 5; else rows = 7;
    cw = PW / cols; ch = H / rows;
    nc = cols * rows;
    for (i = 0; i < nc; i++) cells[i] = i;
    shuffle(cells, nc);
    for (i = 0; i < rooms[G.room].n; i++) items[i] = rooms[G.room].item[i];
    shuffle(items, rooms[G.room].n);
    G.n = 0;
    for (c = 0; c < n && c < nc; c++) {
        int cell = cells[c], max = cw < ch ? cw : ch, size = lo[level] + app_rnd(var[level]), x, y, t;
        Obj *o = &G.a[G.n];
        if (size > max - 6) size = max - 6;
        for (t = 0; t < 30; t++) {
            x = (cell % cols) * cw + 3 + app_rnd(cw - size - 5);
            y = (cell / cols) * ch + 3 + app_rnd(ch - size - 5);
            if (!overlaps(G.a, G.n, x, y, size)) break;
        }
        o->x = (short)x; o->y = (short)y; o->size = (short)size;
        o->fill = (unsigned char)random_fill();
        o->flip = (unsigned char)app_rnd(2);
        if (G.n < G.nd) {
            o->icon = (unsigned char)items[G.n];       /* the things to find */
        } else {
            int icon, k, clash;
            do {
                if (level == 2 && !app_rnd(5)) {       /* look-alike with another pattern */
                    k = app_rnd(G.nd);
                    icon = G.a[k].icon;
                    o->fill = (unsigned char)(G.a[k].fill == ART_SOLID ? ART_OUTLINE : ART_SOLID);
                    break;
                }
                icon = app_rnd(2) ? items[app_rnd(rooms[G.room].n)] : app_rnd(NART);
                for (clash = 0, k = 0; k < G.nd; k++) clash |= G.a[k].icon == icon;
            } while (clash);
            o->icon = (unsigned char)icon;
        }
        G.n++;
    }
    for (i = 0; i < G.nd; i++) { G.b[i] = G.a[i]; G.diff[i] = (unsigned char)i; }
    {
        int order[MAXD];
        for (i = 0; i < G.nd; i++) order[i] = i;
        shuffle(order, G.nd);
        for (i = 0; i < G.nd; i++) { G.b[i] = G.a[order[i]]; G.diff[i] = (unsigned char)order[i]; }
    }
}

static void init(void)
{
    FILE *f = fopen(ui_save_path("suchbild.opt"), "r");
    if (f) { if (fscanf(f, "%d", &room_choice) != 1) room_choice = 0; fclose(f); }
    if (room_choice < 0 || room_choice > NROOMS) room_choice = 0;
}

static void new_game(int level)
{
    G.room = room_choice ? room_choice - 1 : app_rnd(NROOMS);
    G.hint = -1; msg[0] = 0;
    if (level < 3) new_differences(level);
    else new_search(level - 3);
}

/* ---- drawing -------------------------------------------------------- */
static void object(const Obj *o, int ox, int oy)
{
    if (o->size) art_draw(art_data[o->icon], ox + o->x, oy + o->y, o->size, o->fill, o->flip ? ART_MIRROR : 0);
}

static void circle(int cx, int cy, int r)
{
    ui_ring(cx, cy, r + 3, 14, WHITE);
    ui_ring(cx, cy, r, 8, BLACK);
}

static void dashed_rect(int x, int y, int w, int h)
{
    int i;
    for (i = 0; i < w; i += 28) { FillArea(x + i, y, 16, 7, BLACK); FillArea(x + i, y + h - 7, 16, 7, BLACK); }
    for (i = 0; i < h; i += 28) { FillArea(x, y + i, 7, 16, BLACK); FillArea(x + w - 7, y + i, 7, 16, BLACK); }
}

/* centre and radius of difference k in a picture */
static void diff_spot(int k, int *cx, int *cy, int *r)
{
    const Obj *a = &G.a[G.diff[k]], *b = &G.b[G.diff[k]];
    const Obj *o = a->size ? a : b, *p = b->size ? b : a;
    int x0 = o->x < p->x ? o->x : p->x, x1 = o->x + o->size > p->x + p->size ? o->x + o->size : p->x + p->size;
    *cx = (x0 + x1) / 2;
    *cy = o->y + o->size / 2;
    *r = (x1 - x0 > o->size ? x1 - x0 : o->size) * 55 / 100;
}

static void draw(void)
{
    int i, k;
    if (searching()) {
        int cols = G.nd > 6 ? 5 : G.nd, tx;
        app_info("%s%s   \xC2\xB7   gefunden: %d von %d%s%s", "", rooms[G.room].name, G.found_n, G.nd,
                 msg[0] ? "   \xC2\xB7   " : "", msg);
        tx = SW / 2 - cols * (PW / 6) / 2;
        for (i = 0; i < G.nd; i++) {
            int w = PW / 6, x = tx + (i % cols) * w, y = APP_TOP + (i / cols) * TILE_H;
            Obj o = G.b[i];
            ui_round_rect(x + 6, y + 4, w - 12, TILE_H - 8, 14, 3, BLACK, WHITE);
            o.size = TILE_H - 34;
            o.x = (short)((w - o.size) / 2); o.y = 17;
            object(&o, x, y);
            if (G.found[i]) {
                ui_thick_line(x + 20, y + TILE_H - 18, x + w - 20, y + 18, 16, WHITE);
                ui_thick_line(x + 20, y + TILE_H - 18, x + w - 20, y + 18, 9, BLACK);
            }
        }
        ui_thick_rect(UI_PAD - 4, pic_y() - 4, PW + 8, SH - UI_PAD - pic_y() + 8, 4, BLACK);
        for (i = 0; i < G.n; i++) object(&G.a[i], UI_PAD, pic_y());
        for (i = 0; i < G.nd; i++) {
            const Obj *o = &G.a[G.diff[i]];
            if (G.found[i]) circle(UI_PAD + o->x + o->size / 2, pic_y() + o->y + o->size / 2, o->size * 55 / 100);
        }
        if (G.hint >= 0) {
            const Obj *o = &G.a[G.diff[G.hint]];
            int s = o->size * 2, x = UI_PAD + o->x - o->size / 2, y = pic_y() + o->y - o->size / 2;
            if (x < UI_PAD) x = UI_PAD;
            if (x + s > SW - UI_PAD) x = SW - UI_PAD - s;
            if (y < pic_y()) y = pic_y();
            if (y + s > SH - UI_PAD) y = SH - UI_PAD - s;
            dashed_rect(x, y, s, s);
        }
        return;
    }
    app_info("%s   \xC2\xB7   gefunden: %d von %d%s%s", rooms[G.room].name, G.found_n, G.nd,
             msg[0] ? "   \xC2\xB7   " : "", msg);
    for (k = 0; k < 2; k++) {
        int y = diff_y(k), h = diff_h(), rows = app_level() == 2 ? 3 : 2;
        ui_thick_rect(UI_PAD - 4, y - 4, PW + 8, h + 8, 4, BLACK);
        for (i = 1; i <= rows; i++) FillArea(UI_PAD, y + i * (h / rows) - 3, PW, 2, UI_GREY);
        for (i = 0; i < G.n; i++) object(k ? &G.b[i] : &G.a[i], UI_PAD, y);
        for (i = 0; i < G.nd; i++) {
            int cx, cy, r;
            if (!G.found[i] && G.hint != i) continue;
            diff_spot(i, &cx, &cy, &r);
            SetClip(UI_PAD, y, PW, h);
            if (G.found[i]) circle(UI_PAD + cx, y + cy, r);
            else dashed_rect(UI_PAD + cx - r, y + cy - r, 2 * r, 2 * r);
            SetClip(0, 0, SW, SH);
        }
    }
}

static void found(int k)
{
    G.found[k] = 1; G.found_n++;
    if (G.hint == k) G.hint = -1;
    app_save();
    app_redraw();
    if (G.found_n == G.nd) {
        char b[120];
        snprintf(b, sizeof b, "Alles gefunden!\nFehltipps: %d", G.misses);
        app_finish(1, G.misses, "Geschafft", b);
    }
}

static void tap(int x, int y)
{
    int i, best = -1, bd = 1 << 30, px = x - UI_PAD, py = -1;
    msg[0] = 0;
    if (searching()) {
        if (y < pic_y() || y >= pic_y() + pic_h()) return;
        py = y - pic_y();
    } else {
        for (i = 0; i < 2; i++)
            if (y >= diff_y(i) && y < diff_y(i) + diff_h()) py = y - diff_y(i);
        if (py < 0) return;
    }
    app_mark_dirty_start();
    for (i = 0; i < G.nd; i++) {
        int cx, cy, r, d;
        if (searching()) {
            const Obj *o = &G.a[G.diff[i]];
            cx = o->x + o->size / 2; cy = o->y + o->size / 2; r = o->size / 2;
        } else diff_spot(i, &cx, &cy, &r);
        d = (px - cx) * (px - cx) + (py - cy) * (py - cy);
        if (d <= r * r * 5 / 4 && d < bd) { bd = d; best = i; }
    }
    if (best >= 0 && !G.found[best]) { found(best); return; }
    if (best < 0) { G.misses++; snprintf(msg, sizeof msg, searching() ? "nicht gesucht" : "kein Unterschied"); }
    app_save();
    app_redraw();
}

static const char *a1(int *dis) { *dis = app_over(); return "Tipp"; }
static void hint(void)
{
    int i, open[MAXD], n = 0;
    for (i = 0; i < G.nd; i++) if (!G.found[i]) open[n++] = i;
    if (!n) return;
    G.hint = open[app_rnd(n)];
    msg[0] = 0;
    app_mark_dirty_start();
    app_redraw();
}

static void room_cb(int id)
{
    FILE *f;
    if (id == UI_M_QUIT) { app_save(); CloseApp(); return; }
    if (id < 100 || id > 100 + NROOMS) return;
    room_choice = id - 100;
    if ((f = fopen(ui_save_path("suchbild.opt"), "w"))) { fprintf(f, "%d\n", room_choice); fclose(f); }
    app_new(app_level());
}

static int menu(UiMenuItem *it)
{
    static char label[64];
    snprintf(label, sizeof label, "Raum: %s ...", room_choice ? rooms[room_choice - 1].name : "zuf\xC3\xA4llig");
    it->id = 1; it->label = label; it->enabled = 1;
    return 1;
}

static void on_menu(int id)
{
    static UiMenuItem it[NROOMS + 1];
    int i;
    (void)id;
    for (i = 0; i <= NROOMS; i++) {
        it[i].id = 100 + i; it[i].label = i ? rooms[i - 1].name : "Zuf\xC3\xA4llig"; it[i].enabled = 1;
    }
    ui_menu("Raum w\xC3\xA4hlen", it, NROOMS + 1, 0, NULL, room_cb);
}

static const AppDef def = {
    .title = "Suchbild", .file = "suchbild.sav", .magic = 0x53554231, .rules = rules,
    .levels = levels, .nlevels = 6, .def_level = 0, .state = &G, .size = sizeof G,
    .score_unit = "Fehltipps", .init = init, .new_game = new_game, .draw = draw, .tap = tap,
    .a1 = a1, .on_a1 = hint, .menu = menu, .on_menu = on_menu,
};

int main(void) { app_run(&def); return 0; }
