/*
 * logic.h: Sudoku generator and solver (classic and diagonal), no InkView.
 */
#ifndef SUDOKU_LOGIC_H
#define SUDOKU_LOGIC_H

enum { V_KLASSISCH, V_DIAGONAL, NVARIANTS };

typedef struct {
    int variant;
    int sol[81];
    int given[81];      /* 0 = empty */
} Sudoku;

void su_seed(unsigned s);
void su_generate(Sudoku *s, int variant, int diff);       /* diff 0..2 */
int  su_count(const int *grid, int variant, int limit);   /* solutions, up to limit */
int  su_logic_solvable(const int *grid, int variant);     /* by singles only */
int  su_conflict(const int *grid, int variant, int cell); /* digit in cell clashes with another */
int  su_givens(const Sudoku *s);

#endif
