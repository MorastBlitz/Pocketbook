/* art.h: draw 4-bit alpha masks (160 x 160) with fill patterns. */
#ifndef ART_H
#define ART_H
#define ART_N 160
#define ART_BYTES (ART_N * ART_N / 2)
enum { ART_SOLID, ART_GREY, ART_STRIPES, ART_DOTS, ART_OUTLINE };
#define ART_MIRROR 1
void art_draw(const unsigned char *mask, int x, int y, int size, int fill, int flags);
/* draw in one colour on a background of colour bg (anti-aliased) */
void art_tint(const unsigned char *mask, int x, int y, int size, int fg, int bg);
#endif
