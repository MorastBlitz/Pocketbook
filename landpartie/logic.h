/*
 * logic.h: "Landpartie" - a hex tile laying game (own design), no InkView.
 *
 * Pointy-top hexes in axial coordinates (q, r). Edge/sector i faces
 * direction i: 0 E, 1 NE, 2 NW, 3 W, 4 SW, 5 SE. Opposite edge = (i+3)%6.
 */
#ifndef LANDPARTIE_LOGIC_H
#define LANDPARTIE_LOGIC_H

enum { T_WIESE, T_WALD, T_FELD, T_DORF, T_WASSER, T_BAHN, NTERRAIN };

#define LP_MAXTILES 400
#define LP_MAXQUESTS 64

typedef struct { signed char e[6]; } Tile;

typedef struct {
    int tile;            /* index into placed[] */
    int sector;
    int terrain;
    int target;          /* region must cover at least this many tiles */
    int done;
} Quest;

typedef struct {
    int n;
    int q[LP_MAXTILES], r[LP_MAXTILES];
    Tile t[LP_MAXTILES];
    int nquests;
    Quest quest[LP_MAXQUESTS];
    Tile next;           /* tile in hand (unrotated) */
    int next_quest_sector, next_quest_target;   /* -1 if none */
    int stack;           /* tiles left after the one in hand */
    int score;
    int placed_count, perfect_count, quests_done;
    unsigned rng;
    /* last placement report */
    int last_matches, last_points, last_perfect, last_quests;
} Game;

extern const int DQ[6], DR[6];

void lp_new(Game *g, unsigned seed);
Tile lp_rotate(Tile t, int rot);                 /* rot steps counter-clockwise */
int  lp_find(const Game *g, int q, int r);       /* index or -1 */
int  lp_is_frontier(const Game *g, int q, int r);
int  lp_legal(const Game *g, int q, int r, Tile t);
int  lp_any_rotation_legal(const Game *g, int q, int r, Tile t);
int  lp_place(Game *g, int q, int r, int rot);   /* 1 if placed */
int  lp_has_legal_move(const Game *g);
void lp_discard(Game *g);                        /* skip the tile in hand */
int  lp_region_tiles(const Game *g, int tile, int sector);
int  lp_over(const Game *g);

#endif
