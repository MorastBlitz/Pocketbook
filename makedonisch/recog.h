/* recog.h: handwriting recognition for the Macedonian alphabet (template matching on stroke skeletons). */
#ifndef MK_RECOG_H
#define MK_RECOG_H

#define RC_MAXP 900
#define RC_MAXS 16

typedef struct {
    short x[RC_MAXP], y[RC_MAXP];
    int n;
    unsigned short start[RC_MAXS + 1];   /* index of the first point of each stroke */
    int ns;
} RcInk;

void rc_clear(RcInk *k);
void rc_begin(RcInk *k, int x, int y);          /* pen down */
void rc_add(RcInk *k, int x, int y);            /* pen move */
int  rc_size(const RcInk *k);                   /* larger side of the bounding box in pixels */

/* Best matching letter (0..30) or -1. dist_target: distance to `target` (or -1 if target < 0). */
int  rc_recognize(const RcInk *k, int target, float *dist_target, float *dist_best);
/* 1 if the ink is accepted as `target` */
int  rc_accept(const RcInk *k, int target);

/* skeleton helpers (for drawing guides): stroke s of letter l in case c (0 upper, 1 lower) */
int  rc_nstrokes(int l, int c);
int  rc_stroke(int l, int c, int s, float *x, float *y, int max);   /* returns number of points, coords 0..100 */

#endif
