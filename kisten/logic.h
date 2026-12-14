#ifndef LOGIC_H
#define LOGIC_H
#define KN 10
#define KC (KN * KN)
#define KB 5
typedef struct {
    int n, nbox, player, optimal;
    unsigned char wall[KC], goal[KC], box[KC];
} Store;
void ks_generate(Store *s, int level);
int  ks_solved(const Store *s);
int  ks_step(Store *s, int dir);              /* 0 blocked, 1 walked, 2 pushed */
int  ks_walk(Store *s, int target);           /* shortest way without pushing: number of steps, -1 none */
int  ks_stuck(const Store *s);                /* a box in a corner that is no goal */
/* first push of a shortest solution: 1 found, 0 none, -1 search limit */
int  ks_hint(const Store *s, int *from, int *to);
#endif
