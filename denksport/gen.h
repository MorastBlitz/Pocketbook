/*
 * gen.h: puzzle generators and solvers for "Denksport" (v2).
 * Pure C, no InkView, so everything can be tested on the build host.
 *
 * Difficulty: 0 = leicht, 1 = mittel, 2 = schwer.
 */
#ifndef DENKSPORT_GEN_H
#define DENKSPORT_GEN_H

enum { P_MAUER, P_SYMBOL, P_FUTOSHIKI, P_PFAD, P_ZAHNRAD, P_FIGUREN,
       P_ZAEHLEN, P_GEDAECHTNIS, NP };

typedef struct {
    const char *name;
    const char *category;
    const char *info;
    int items;            /* puzzles/questions per round */
    int ref_secs[3];      /* time for a full-score round per difficulty */
} PuzzleInfo;

extern const PuzzleInfo puzzles[NP];

void g_seed(unsigned s);
int  g_rand(int lo, int hi);

/* ---- Zahlenmauer -------------------------------------------------- */
#define MAUER_MAX 15
typedef struct {
    int rows;                 /* bricks: rows*(rows+1)/2, row 0 = top */
    int val[MAUER_MAX];
    unsigned char given[MAUER_MAX];
} Mauer;
int  mauer_idx(int row, int i);
void gen_mauer(Mauer *m, int diff);
int  mauer_solvable(const int *val, const unsigned char *known, int rows);

/* ---- Symbolrätsel ------------------------------------------------- */
/* An equation is a list of tokens: symbol (0..3) or operator. */
enum { T_SYM0 = 0, T_PLUS = 10, T_MINUS, T_TIMES };
#define SYM_MAXTOK 9
typedef struct {
    int ntok;
    int tok[SYM_MAXTOK];
    int result;               /* shown right of '=' */
} SymEq;
typedef struct {
    int nsym;
    int val[4];
    int neq;
    SymEq eq[4];
    SymEq question;           /* result is the answer */
} Symbol;
void gen_symbol(Symbol *s, int diff);
int  sym_eval(const SymEq *e, const int *val);   /* with × before +/− */

/* ---- Futoshiki ---------------------------------------------------- */
#define FU_MAX 6
typedef struct {
    int n;
    int sol[FU_MAX * FU_MAX];
    int given[FU_MAX * FU_MAX];     /* 0 = empty, else value */
    signed char h[FU_MAX * FU_MAX]; /* relation cell -> right neighbour: 0, '<', '>' */
    signed char v[FU_MAX * FU_MAX]; /* relation cell -> cell below:     0, '<', '>' */
} Futoshiki;
void gen_futoshiki(Futoshiki *f, int diff);
int  futoshiki_count(const Futoshiki *f, int limit);   /* solutions, up to limit */
int  futoshiki_check(const Futoshiki *f, const int *grid); /* 1 if grid is a valid solution */

/* ---- Zahlenpfad --------------------------------------------------- */
#define PF_MAX 7
typedef struct {
    int w, h;
    int sol[PF_MAX * PF_MAX];       /* 1..w*h */
    int given[PF_MAX * PF_MAX];     /* 0 = empty */
} Pfad;
void gen_pfad(Pfad *p, int diff);
int  pfad_count(const Pfad *p, int limit);
int  pfad_check(const Pfad *p, const int *grid);

/* ---- Zahnräder ---------------------------------------------------- */
#define ZR_MAX 14
typedef struct {
    int n;
    int x[ZR_MAX], y[ZR_MAX], r[ZR_MAX];   /* virtual 1000 x 800 */
    int parent[ZR_MAX];                    /* -1 for the start gear */
    int start, target;
    int start_cw;                          /* 1 = clockwise */
    int target_cw;                         /* answer */
} Zahnrad;
void gen_zahnrad(Zahnrad *z, int diff);

/* ---- Figurenreihen ------------------------------------------------ */
enum { SH_CIRCLE, SH_SQUARE, SH_TRIANGLE, SH_DIAMOND, SH_STAR, NSHAPES };
typedef struct { int shape, fill, count, mark; } Figure;   /* fill 0..2, count 1..4, mark 0..7 */
typedef struct {
    Figure seq[4];
    Figure choice[4];
    int correct;
} Figuren;
void gen_figuren(Figuren *f, int diff);
int  figure_eq(const Figure *a, const Figure *b);

/* ---- Figuren zählen ----------------------------------------------- */
enum { Z_SQUARES, Z_TRIANGLES };
#define ZG_MAX 5
typedef struct {
    int kind;
    int m;                                     /* squares: m x m unit grid */
    unsigned char hseg[ZG_MAX + 1][ZG_MAX];    /* horizontal unit segments present */
    unsigned char vseg[ZG_MAX][ZG_MAX + 1];    /* vertical unit segments present */
    int cevians, levels;                       /* triangles */
    int answer;
} Zaehlen;
void gen_zaehlen(Zaehlen *z, int diff, int idx);

/* ---- Bildgedächtnis ----------------------------------------------- */
#define GD_COLS 4
#define GD_ROWS 3
enum { GQ_WHERE, GQ_COUNT_SHAPE, GQ_COUNT_FILL, GQ_WHAT };
typedef struct {
    int cols, rows;
    int has[GD_ROWS * GD_COLS];
    Figure obj[GD_ROWS * GD_COLS];         /* count is always 1, mark unused */
    int show_secs;
    int nq;
    struct {
        int type;
        int cell;          /* GQ_WHERE: answer cell; GQ_WHAT: asked cell */
        int shape, fill;   /* the thing asked about */
        int answer;        /* counts */
        Figure choice[4];  /* GQ_WHAT */
        int correct;
    } q[5];
} Gedaechtnis;
void gen_gedaechtnis(Gedaechtnis *g, int diff);

/* 0..100 for a finished round */
int  g_value(int puzzle, int diff, int secs, int errors);

#endif
