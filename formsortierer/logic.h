#ifndef LOGIC_H
#define LOGIC_H
#define MT 10
#define MC 10
typedef struct { unsigned char n, cap, cnt[MT], s[MT][MC]; } Tubes;
void fs_deal(Tubes *t, int shapes, int cap);
int  fs_can(const Tubes *t, int a, int b);        /* number of stones that move, 0 = illegal */
void fs_move(Tubes *t, int a, int b);
int  fs_solved(const Tubes *t);
/* 1: move a -> b found, 0: no solution from here, -1: search limit reached */
int  fs_solve(const Tubes *t, int *a, int *b);
#endif
