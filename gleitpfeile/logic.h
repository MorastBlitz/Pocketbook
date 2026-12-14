#ifndef LOGIC_H
#define LOGIC_H
#define GN 15
#define GCELLS (GN * GN)
#define GLEN 16
#define GARR 112
typedef struct {
    unsigned char len, alive, dir;                /* dir: 0 up, 1 right, 2 down, 3 left */
    unsigned char c[GLEN];                        /* cells, head first */
} Arrow;
typedef struct {
    int n, narr, glide;
    unsigned char mask[GCELLS];
    Arrow a[GARR];
} Lanes;
void gl_generate(Lanes *g, int level);
int  gl_at(const Lanes *g, int cell);             /* arrow on this cell or -1 */
/* number of free squares before arrow i; *blocker = arrow in the way, -1 = way out is free */
int  gl_look(const Lanes *g, int i, int *blocker);
void gl_glide(Lanes *g, int i, int steps);
int  gl_left(const Lanes *g);
int  gl_hint(const Lanes *g);                     /* arrow to tap or -1 */
#endif
