#ifndef LOGIC_H
#define LOGIC_H
#define MW 16
#define MCELLS 352
enum { C_HIDDEN, C_OPEN, C_FLAG };
typedef struct {
    int w, h, mines, placed;
    unsigned seed;
    unsigned char mine[MCELLS], st[MCELLS], num[MCELLS];
} Field;
void mf_place(Field *f, int first);          /* mines so that no guessing is needed */
void mf_open(Field *f, int c);               /* flood fill; does not check for mines */
int  mf_neigh(const Field *f, int c, int *out);
int  mf_won(const Field *f);
/* a safe hidden cell that follows from the open numbers (flags are ignored), or -1 */
int  mf_hint(const Field *f);
#endif
