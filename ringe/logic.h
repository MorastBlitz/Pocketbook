#ifndef LOGIC_H
#define LOGIC_H
#define MR 7
/* gap and crossing positions: 0 NE, 1 SE, 2 SW, 3 NW (clockwise) */
typedef struct {
    int n, nlink;
    signed char x[MR], y[MR];
    unsigned char gap[MR], out[MR];
    struct { unsigned char a, b, atop; } link[MR - 1];   /* atop: crossing index (of a) where a lies on top */
} Rings;
void rg_generate(Rings *r, int level);
int  rg_dir(const Rings *r, int a, int b);               /* 0 E, 1 S, 2 W, 3 N */
void rg_crossings(int dir, int *c1, int *c2);            /* crossing indices of a ring towards dir */
int  rg_free(const Rings *r, int i);
void rg_turn(Rings *r, int i, int d);                    /* d = 1 clockwise, -1 */
int  rg_done(const Rings *r);
/* fewest moves, or -1; *ring and *turn (0 = take out, 1, -1) describe the first one */
int  rg_solve(const Rings *r, int *ring, int *turn);
#endif
