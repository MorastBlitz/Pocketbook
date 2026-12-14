/*
 * logic.h: Mahjong solitaire rules (tile matching), no InkView.
 *
 * Positions use half-tile units so tiles can sit offset by half a tile.
 * A tile is free if nothing lies on top of it and its left or right side
 * is open. Two free tiles of the same kind can be removed.
 */
#ifndef MAHJONG_LOGIC_H
#define MAHJONG_LOGIC_H

#define MJ_MAX 144

/* tile kinds: 0-8 Kreise 1-9, 9-17 Bambus 1-9, 18-26 Zahlen 1-9,
 * 27-30 Winde (N O S W), 31-33 Drachen, 34 Blumen, 35 Jahreszeiten.
 * Blumen match any Blume, Jahreszeiten any Jahreszeit; variant 0-3 is
 * only used for drawing. */
#define K_BLUME 34
#define K_ZEIT  35
#define MJ_KINDS 36

enum { L_PYRAMIDE, L_FESTUNG, L_SCHILDKROETE, NLAYOUTS };
extern const char *const layout_names[NLAYOUTS];

typedef struct {
    int layout;
    int n;                       /* number of positions */
    int x[MJ_MAX], y[MJ_MAX], z[MJ_MAX];
    int kind[MJ_MAX], var[MJ_MAX];
    int present[MJ_MAX];
    int left;                    /* tiles still on the board */
    int undo[MJ_MAX], nundo;     /* removed tile indices, in pairs */
    int w2, h2, zmax;            /* extent in half units */
    unsigned rng;
} Mahjong;

void mj_new(Mahjong *m, int layout, unsigned seed);
int  mj_free(const Mahjong *m, int i);
int  mj_match(const Mahjong *m, int a, int b);
int  mj_remove(Mahjong *m, int a, int b);     /* 1 if removed */
int  mj_undo(Mahjong *m);
int  mj_count_moves(const Mahjong *m, int *ha, int *hb);  /* pairs available, one as hint */
int  mj_shuffle(Mahjong *m);                  /* re-deal remaining tiles solvably */

#endif
