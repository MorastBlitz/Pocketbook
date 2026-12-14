#include <string.h>
#include "logic.h"

/* ring r (0 outer,1 middle,2 inner), index i 0..7 clockwise from top-left:
 * 0 TL, 1 T, 2 TR, 3 R, 4 BR, 5 B, 6 BL, 7 L */
const int adj[NPOINTS][4] = {
    { 1, 7, -1, -1 }, { 0, 2, 9, -1 }, { 1, 3, -1, -1 }, { 2, 4, 11, -1 },
    { 3, 5, -1, -1 }, { 4, 6, 13, -1 }, { 5, 7, -1, -1 }, { 6, 0, 15, -1 },
    { 9, 15, -1, -1 }, { 8, 10, 1, 17 }, { 9, 11, -1, -1 }, { 10, 12, 3, 19 },
    { 11, 13, -1, -1 }, { 12, 14, 5, 21 }, { 13, 15, -1, -1 }, { 14, 8, 7, 23 },
    { 17, 23, -1, -1 }, { 16, 18, 9, -1 }, { 17, 19, -1, -1 }, { 18, 20, 11, -1 },
    { 19, 21, -1, -1 }, { 20, 22, 13, -1 }, { 21, 23, -1, -1 }, { 22, 16, 15, -1 },
};

const int mills[16][3] = {
    { 0, 1, 2 }, { 2, 3, 4 }, { 4, 5, 6 }, { 6, 7, 0 },
    { 8, 9, 10 }, { 10, 11, 12 }, { 12, 13, 14 }, { 14, 15, 8 },
    { 16, 17, 18 }, { 18, 19, 20 }, { 20, 21, 22 }, { 22, 23, 16 },
    { 1, 9, 17 }, { 3, 11, 19 }, { 5, 13, 21 }, { 7, 15, 23 },
};

void pos_init(Pos *p)
{
    memset(p, 0, sizeof *p);
    p->in_hand[1] = p->in_hand[2] = 9;
    p->turn = WHITE_P;
}

int flying(const Pos *p, int pl)
{
    return p->in_hand[pl] == 0 && p->on_board[pl] == 3;
}

int in_mill(const Pos *p, int pt)
{
    int k, pl = p->board[pt];
    if (!pl) return 0;
    for (k = 0; k < 16; k++)
        if ((mills[k][0] == pt || mills[k][1] == pt || mills[k][2] == pt) &&
            p->board[mills[k][0]] == pl && p->board[mills[k][1]] == pl && p->board[mills[k][2]] == pl)
            return 1;
    return 0;
}

int forms_mill(const Pos *p, int from, int to, int pl)
{
    int k;
    for (k = 0; k < 16; k++) {
        int i, ok = 1, has = 0;
        for (i = 0; i < 3; i++) {
            int q = mills[k][i];
            if (q == to) { has = 1; continue; }
            if (q == from || p->board[q] != pl) ok = 0;
        }
        if (has && ok) return 1;
    }
    return 0;
}

int can_remove(const Pos *p, int pt)
{
    int opp = 3 - p->turn, i, all_in_mills = 1;
    if (p->board[pt] != opp) return 0;
    if (!in_mill(p, pt)) return 1;
    for (i = 0; i < NPOINTS; i++)
        if (p->board[i] == opp && !in_mill(p, i)) { all_in_mills = 0; break; }
    return all_in_mills;
}

static int add_with_removals(const Pos *p, int from, int to, Move *out, int n)
{
    int pl = p->turn, i;
    if (forms_mill(p, from, to, pl)) {
        Pos t = *p;
        int any = 0;
        if (from >= 0) t.board[from] = EMPTY;
        t.board[to] = pl;
        for (i = 0; i < NPOINTS; i++)
            if (can_remove(&t, i)) {
                out[n].from = from; out[n].to = to; out[n].remove = i; n++; any = 1;
            }
        if (any) return n;
    }
    out[n].from = from; out[n].to = to; out[n].remove = -1;
    return n + 1;
}

int gen_moves(const Pos *p, Move *out)
{
    int pl = p->turn, n = 0, i, k;
    if (p->in_hand[pl] > 0) {
        for (i = 0; i < NPOINTS; i++)
            if (!p->board[i]) n = add_with_removals(p, -1, i, out, n);
        return n;
    }
    for (i = 0; i < NPOINTS; i++) {
        if (p->board[i] != pl) continue;
        if (flying(p, pl)) {
            for (k = 0; k < NPOINTS; k++)
                if (!p->board[k]) n = add_with_removals(p, i, k, out, n);
        } else {
            for (k = 0; k < 4 && adj[i][k] >= 0; k++)
                if (!p->board[adj[i][k]]) n = add_with_removals(p, i, adj[i][k], out, n);
        }
    }
    return n;
}

void make_move(Pos *p, const Move *m)
{
    int pl = p->turn;
    if (m->from < 0) { p->in_hand[pl]--; p->on_board[pl]++; }
    else p->board[m->from] = EMPTY;
    p->board[m->to] = pl;
    if (m->remove >= 0) {
        p->board[m->remove] = EMPTY;
        p->on_board[3 - pl]--;
        p->quiet_moves = 0;
    } else if (p->in_hand[1] == 0 && p->in_hand[2] == 0) {
        p->quiet_moves++;
    }
    p->turn = 3 - pl;
}

int game_over(const Pos *p)
{
    Move buf[600];
    int pl = p->turn;
    if (p->in_hand[pl] == 0 && p->on_board[pl] < 3) return 3 - pl;
    if (gen_moves(p, buf) == 0) return 3 - pl;
    if (p->quiet_moves >= 50) return 3;
    return 0;
}

/* ------------------------------------------------------------------ */
/* computer player: alpha-beta search                                  */

static int eval(const Pos *p, int me)
{
    int opp = 3 - me, s = 0, k;
    s += 100 * ((p->on_board[me] + p->in_hand[me]) - (p->on_board[opp] + p->in_hand[opp]));
    for (k = 0; k < 16; k++) {
        int a = p->board[mills[k][0]], b = p->board[mills[k][1]], c = p->board[mills[k][2]];
        int cm = (a == me) + (b == me) + (c == me), co = (a == opp) + (b == opp) + (c == opp);
        if (cm == 3) s += 12;
        else if (cm == 2 && co == 0) s += 6;     /* open two: threat */
        if (co == 3) s -= 12;
        else if (co == 2 && cm == 0) s -= 7;
    }
    if (p->in_hand[me] == 0 && p->in_hand[opp] == 0) {
        Pos t = *p;
        Move buf[600];
        int mob_me, mob_opp;
        t.turn = me; mob_me = gen_moves(&t, buf);
        t.turn = opp; mob_opp = gen_moves(&t, buf);
        s += 2 * (mob_me - mob_opp);
        if (mob_opp == 0 && !flying(p, opp)) s += 5000;
        if (mob_me == 0 && !flying(p, me)) s -= 5000;
    }
    return s;
}

static int search(const Pos *p, int depth, int alpha, int beta, int me)
{
    Move moves[600];
    int n, i, r = game_over(p);
    if (r == me) return 100000 + depth;
    if (r == 3 - me) return -100000 - depth;
    if (r == 3) return 0;
    if (depth == 0) return eval(p, me);
    n = gen_moves(p, moves);
    if (p->turn == me) {
        int best = -1000000;
        for (i = 0; i < n; i++) {
            Pos t = *p;
            int v;
            make_move(&t, &moves[i]);
            v = search(&t, depth - 1, alpha, beta, me);
            if (v > best) best = v;
            if (best > alpha) alpha = best;
            if (alpha >= beta) break;
        }
        return best;
    } else {
        int best = 1000000;
        for (i = 0; i < n; i++) {
            Pos t = *p;
            int v;
            make_move(&t, &moves[i]);
            v = search(&t, depth - 1, alpha, beta, me);
            if (v < best) best = v;
            if (best < beta) beta = best;
            if (alpha >= beta) break;
        }
        return best;
    }
}

static unsigned xr(unsigned *s) { unsigned x = *s ? *s : 1; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return *s = x; }

Move ai_move(const Pos *p, int level, unsigned *rng)
{
    static const int depth_by_level[3] = { 1, 2, 3 };
    Move moves[600], best[600];
    int n = gen_moves(p, moves), nb = 0, i, me = p->turn, bestv = -10000000;
    int depth = depth_by_level[level];
    if (n == 0) { Move m = { -1, -1, -1 }; return m; }
    /* fewer stones in the moving phase: we can look deeper */
    if (level == 2 && n <= 12) depth = 4;
    for (i = 0; i < n; i++) {
        Pos t = *p;
        int v;
        make_move(&t, &moves[i]);
        v = search(&t, depth - 1, -1000000, 1000000, me);
        if (level == 0) v += (int)(xr(rng) % 120);       /* make "leicht" beatable */
        if (v > bestv) { bestv = v; nb = 0; }
        if (v == bestv) best[nb++] = moves[i];
    }
    return best[xr(rng) % nb];
}
