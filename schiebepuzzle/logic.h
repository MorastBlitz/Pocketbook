#ifndef LOGIC_H
#define LOGIC_H
typedef struct { int n; unsigned char c[25]; } Slide;   /* 0 = gap */
void sl_shuffle(Slide *s, int n);
int  sl_solved(const Slide *s);
int  sl_move(Slide *s, int pos);                        /* slides row/column; 1 if moved */
int  sl_hint(const Slide *s, int *optimal);             /* position of tile to tap, -1 none */
#endif
