#ifndef LOGIC_H
#define LOGIC_H
/* Lattice of unit squares, each split by both diagonals into 4 quarter triangles
 * (0 top, 1 right, 2 bottom, 3 left). The seven pieces cover 64 quarters. */
#define TN 20
#define TQ (TN * TN * 4)
#define NP 7
typedef struct { signed char x, y, rot, flip, on; } Piece;   /* x, y: lower corner of the bounding box */
typedef struct { Piece p[NP]; } Layout;
int  tg_polygon(int piece, int rot, int flip, int *xs, int *ys);   /* normalised to min 0; returns corners */
int  tg_cells(int piece, const Piece *pl, short *out);              /* quarters covered, -1 if outside lattice */
void tg_mask(const Layout *l, unsigned char *mask);                 /* quarters covered by all pieces that are on */
int  tg_fits(const Layout *l, int piece, const Piece *pl, const unsigned char *target);
void tg_random(Layout *l, int compact);                             /* a connected arrangement */
void tg_centre(Layout *l);
#endif
