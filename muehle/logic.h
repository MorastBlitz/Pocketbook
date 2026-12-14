/*
 * logic.h: Mühle (nine men's morris) rules and computer player, no InkView.
 *
 * Points 0..23: outer square 0-7, middle 8-15, inner 16-23, each counted
 * clockwise from the top left corner (corner, edge middle, corner, ...).
 */
#ifndef MUEHLE_LOGIC_H
#define MUEHLE_LOGIC_H

#define NPOINTS 24
enum { EMPTY = 0, WHITE_P = 1, BLACK_P = 2 };      /* white = human, black = computer */

typedef struct {
    signed char board[NPOINTS];
    int in_hand[3];            /* stones not yet placed, per player */
    int on_board[3];
    int turn;                  /* 1 or 2 */
    int quiet_moves;           /* moves without capture (draw at 50 in moving phase) */
} Pos;

typedef struct {
    signed char from, to, remove;   /* from = -1 when placing, remove = -1 if none */
} Move;

extern const int adj[NPOINTS][4];          /* -1 terminated */
extern const int mills[16][3];

void pos_init(Pos *p);
int  gen_moves(const Pos *p, Move *out);   /* returns count (max 600) */
void make_move(Pos *p, const Move *m);
int  forms_mill(const Pos *p, int from, int to, int player);
int  game_over(const Pos *p);              /* 0 running, 1 white won, 2 black won, 3 draw */
int  in_mill(const Pos *p, int point);
int  can_remove(const Pos *p, int point);  /* may the side to move remove this stone? */
int  flying(const Pos *p, int player);

/* computer: level 0..2 */
Move ai_move(const Pos *p, int level, unsigned *rng);

#endif
