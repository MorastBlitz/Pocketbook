#include "logic.h"
#include "app.h"
#include <stdio.h>
#include <string.h>

const Card cards[NCARD] = {
    /* name              cost atk life ability     spell           amount copies */
    { "Sp\xC3\xA4her",      1, 1, 2, AB_RANGED, 0, 0, 3 },
    { "Igel",               2, 1, 4, AB_THICK,  0, 0, 3 },
    { "Moosfrosch",         2, 2, 3, AB_REGROW, 0, 0, 3 },
    { "Wolf",               3, 3, 3, 0, 0, 0, 2 },
    { "Keiler",             4, 5, 3, 0, 0, 0, 2 },
    { "Hirsch",             4, 3, 5, AB_REGROW, 0, 0, 2 },
    { "H\xC3\xB6hlenb\xC3\xA4r", 5, 5, 6, 0, 0, 0, 2 },
    { "Baumhirte",          7, 6, 8, AB_REGROW, 0, 0, 1 },
    { "Heiltrieb",          2, 0, 0, 0, SP_HEAL, 6, 1 },
    { "Wildwuchs",          3, 0, 0, 0, SP_BUFF, 2, 1 },

    { "Wichtel",            1, 2, 1, 0, 0, 0, 3 },
    { "Salamander",         2, 2, 3, 0, 0, 0, 3 },
    { "Glutfuchs",          3, 3, 3, AB_RANGED, 0, 0, 2 },
    { "Echse",              3, 4, 3, 0, 0, 0, 2 },
    { "Lavastier",          5, 6, 5, 0, 0, 0, 2 },
    { "Drache",             7, 7, 7, AB_RANGED, 0, 0, 1 },
    { "Funken",             1, 0, 0, 0, SP_HIT_CREATURE, 2, 2 },
    { "Feuerball",          4, 0, 0, 0, SP_HIT_ANY, 5, 2 },
    { "Glutstrahl",         2, 0, 0, 0, SP_HIT_ANY, 3, 2 },
    { "Meteor",             6, 0, 0, 0, SP_HIT_ALL_FOE, 3, 1 },

    { "Krabbe",             1, 1, 3, AB_THICK,  0, 0, 3 },
    { "Qualle",             2, 2, 2, AB_RANGED, 0, 0, 3 },
    { "Panzerkr\xC3\xB6te", 3, 2, 6, AB_WARDEN, 0, 0, 2 },
    { "Nixe",               3, 3, 3, AB_RANGED, 0, 0, 2 },
    { "Krake",              4, 4, 4, 0, 0, 0, 2 },
    { "Anglerfisch",        5, 5, 5, 0, 0, 0, 2 },
    { "Seeschlange",        7, 7, 7, AB_REGROW, 0, 0, 1 },
    { "Wissen",             2, 0, 0, 0, SP_DRAW, 2, 2 },
    { "Strudel",            2, 0, 0, 0, SP_BOUNCE, 0, 2 },
    { "Sturmflut",          6, 0, 0, 0, SP_HIT_ALL_FOE, 3, 1 },

    { "Flatterer",          1, 1, 2, AB_RANGED, 0, 0, 3 },
    { "G\xC3\xBCrteltier",  2, 2, 3, AB_THICK,  0, 0, 3 },
    { "Zwerg",              2, 2, 4, AB_WARDEN, 0, 0, 2 },
    { "Gargoyle",           3, 3, 4, 0, 0, 0, 2 },
    { "Golem",              5, 4, 7, AB_THICK,  0, 0, 2 },
    { "Troll",              6, 6, 7, AB_REGROW, 0, 0, 1 },
    { "Bollwerk",           3, 0, 8, AB_WARDEN, 0, 0, 2 },
    { "Steinhaut",          2, 0, 0, 0, SP_BUFF, 0, 2 },
    { "Steinschlag",        3, 0, 0, 0, SP_HIT_CREATURE, 4, 2 },
    { "Erdbeben",           5, 0, 0, 0, SP_QUAKE, 3, 1 },
};
const char *const deck_names[4] = { "Wald", "Feuer", "Wasser", "Stein" };
const char *const ability_names[5] = { "", "W\xC3\xA4" "chter", "Fernkampf", "Dickhaut", "Nachwachsen" };

static void note(Duel *d, const char *who, const char *text)
{
    if (!who) return;
    memmove(d->log[0], d->log[1], sizeof d->log - sizeof d->log[0]);
    snprintf(d->log[3], sizeof d->log[3], "%s: %s", who, text);
}

static void draw_card(Side *s)
{
    int i;
    if (s->nhand >= HAND) return;
    if (!s->ndeck) {
        memcpy(s->deck, s->disc, s->ndisc);
        s->ndeck = s->ndisc; s->ndisc = 0;
        for (i = s->ndeck - 1; i > 0; i--) {
            int j = app_rnd(i + 1);
            unsigned char t = s->deck[i]; s->deck[i] = s->deck[j]; s->deck[j] = t;
        }
    }
    if (s->ndeck) s->hand[s->nhand++] = s->deck[--s->ndeck];
}

static void begin_turn(Duel *d)
{
    Side *s = &d->s[d->turn];
    int i;
    s->power += d->turns ? 3 : 2;
    if (s->power > 9) s->power = 9;
    draw_card(s);
    for (i = 0; i < s->nb; i++) s->b[i].ready = 1;
}

void cd_start(Duel *d, int deck0, int deck1)
{
    int p, i, k;
    memset(d, 0, sizeof *d);
    d->winner = -1;
    for (p = 0; p < 2; p++) {
        Side *s = &d->s[p];
        s->deckid = p ? deck1 : deck0;
        s->life = 20;
        for (i = 0; i < 10; i++)
            for (k = 0; k < cards[s->deckid * 10 + i].copies; k++)
                if (s->ndisc < DECK) s->disc[s->ndisc++] = (unsigned char)(s->deckid * 10 + i);
        for (i = 0; i < 4; i++) draw_card(s);      /* shuffles the pile first */
    }
    d->starter = d->turn = app_rnd(2);
    d->s[d->starter].life = 17;
    begin_turn(d);
}

int cd_needs_target(int c)
{
    int s = cards[c].spell;
    return s == SP_HIT_ANY || s == SP_HIT_CREATURE || s == SP_BUFF || s == SP_BOUNCE;
}

int cd_target_ok(const Duel *d, Act a)
{
    const Side *me = &d->s[d->turn], *foe = &d->s[!d->turn];
    if (d->winner >= 0) return 0;
    if (a.type == A_ATTACK) {
        if (a.a < 0 || a.a >= me->nb || !me->b[a.a].ready || !me->b[a.a].atk) return 0;
        return a.t == T_MAGE || (a.t >= 0 && a.t < foe->nb);
    }
    if (a.type == A_PLAY) {
        int c;
        if (a.a < 0 || a.a >= me->nhand) return 0;
        c = me->hand[a.a];
        if (cards[c].cost > me->power) return 0;
        switch (cards[c].spell) {
          case SP_NONE: return me->nb < BOARD && a.t == -1;
          case SP_HIT_ANY: return a.t == T_MAGE || (a.t >= 0 && a.t < foe->nb);
          case SP_HIT_CREATURE: case SP_BOUNCE: return a.t >= 0 && a.t < foe->nb;
          case SP_BUFF: return a.t >= 10 && a.t < 10 + me->nb;
          case SP_HIT_ALL_FOE: return a.t == -1 && foe->nb > 0;
          case SP_QUAKE: return a.t == -1 && foe->nb + me->nb > 0;
          default: return a.t == -1;
        }
    }
    return 1;
}

int cd_actions(const Duel *d, Act *out)
{
    static const signed char tg[14] = { -1, 0, 1, 2, 3, 4, 5, 10, 11, 12, 13, 14, 15, T_MAGE };
    int n = 0, i, k;
    for (i = 0; i < d->s[d->turn].nhand; i++)
        for (k = 0; k < 14; k++) {
            Act a = { A_PLAY, (signed char)i, tg[k] };
            if (cd_target_ok(d, a)) out[n++] = a;
        }
    for (i = 0; i < d->s[d->turn].nb; i++)
        for (k = 0; k < 14; k++) {
            Act a = { A_ATTACK, (signed char)i, tg[k] };
            if ((tg[k] == T_MAGE || (tg[k] >= 0 && tg[k] < 6)) && cd_target_ok(d, a)) out[n++] = a;
        }
    return n;
}

int cd_can_play(const Duel *d, int hand)
{
    Act all[160];
    int n = cd_actions(d, all), i;
    for (i = 0; i < n; i++) if (all[i].type == A_PLAY && all[i].a == hand) return 1;
    return 0;
}

static void hit_mage(Duel *d, int p, int dmg)
{
    int i;
    for (i = 0; i < d->s[p].nb; i++)
        if (cards[d->s[p].b[i].card].ability == AB_WARDEN) { dmg--; break; }
    if (dmg > 0) d->s[p].life -= dmg;
    if (d->s[p].life <= 0 && d->winner < 0) { d->s[p].life = 0; d->winner = !p; }
}

static void hit_mon(Mon *m, int dmg)
{
    if (cards[m->card].ability == AB_THICK) dmg--;
    if (dmg > 0) m->life = dmg >= m->life ? 0 : m->life - dmg;
}

static void bury(Side *s)
{
    int i, k = 0;
    for (i = 0; i < s->nb; i++) {
        if (s->b[i].life) s->b[k++] = s->b[i];
        else if (s->ndisc < DECK) s->disc[s->ndisc++] = s->b[i].card;
    }
    s->nb = k;
}

void cd_apply(Duel *d, Act a, const char *who)
{
    Side *me = &d->s[d->turn], *foe = &d->s[!d->turn];
    char text[100];
    int i;
    if (!cd_target_ok(d, a)) return;
    if (a.type == A_END) {
        for (i = 0; i < me->nb; i++)
            if (cards[me->b[i].card].ability == AB_REGROW) {
                int l = me->b[i].life + 2;
                me->b[i].life = (unsigned char)(l > me->b[i].max ? me->b[i].max : l);
            }
        note(d, who, "beendet den Zug");
        d->turn = !d->turn;
        d->turns++;
        begin_turn(d);
        return;
    }
    if (a.type == A_ATTACK) {
        Mon *m = &me->b[a.a];
        m->ready = 0;
        if (a.t == T_MAGE) {
            int before = foe->life;
            hit_mage(d, !d->turn, m->atk);
            snprintf(text, sizeof text, "%s trifft den Magier (%d)", cards[m->card].name, before - foe->life);
        } else {
            Mon *o = &foe->b[(int)a.t];
            snprintf(text, sizeof text, "%s greift %s an", cards[m->card].name, cards[o->card].name);
            if (cards[m->card].ability != AB_RANGED) hit_mon(m, o->atk);
            hit_mon(o, me->b[a.a].atk);
        }
        note(d, who, text);
        bury(me); bury(foe);
        return;
    }
    {
        int c = me->hand[(int)a.a];
        const Card *k = &cards[c];
        me->power -= k->cost;
        memmove(me->hand + a.a, me->hand + a.a + 1, me->nhand - a.a - 1);
        me->nhand--;
        if (!k->spell) {
            Mon *m = &me->b[me->nb++];
            m->card = (unsigned char)c; m->atk = k->atk; m->life = m->max = k->life; m->ready = 1;
            snprintf(text, sizeof text, "spielt %s", k->name);
            note(d, who, text);
            return;
        }
        if (a.t >= 0 && a.t < 6) snprintf(text, sizeof text, "%s auf %s", k->name, cards[foe->b[(int)a.t].card].name);
        else if (a.t >= 10 && a.t < 16) snprintf(text, sizeof text, "%s auf %s", k->name, cards[me->b[a.t - 10].card].name);
        else snprintf(text, sizeof text, "wirkt %s", k->name);
        note(d, who, text);
        switch (k->spell) {
          case SP_HIT_ANY:
          case SP_HIT_CREATURE:
            if (a.t == T_MAGE) hit_mage(d, !d->turn, k->amount);
            else hit_mon(&foe->b[(int)a.t], k->amount);
            break;
          case SP_QUAKE:
            for (i = 0; i < me->nb; i++) hit_mon(&me->b[i], k->amount);
            /* fall through */
          case SP_HIT_ALL_FOE:
            for (i = 0; i < foe->nb; i++) hit_mon(&foe->b[i], k->amount);
            break;
          case SP_HEAL:
            me->life += k->amount;
            if (me->life > 20) me->life = 20;
            break;
          case SP_BUFF: {
            Mon *m = &me->b[a.t - 10];
            int life = k->amount ? k->amount : 4;
            m->atk += k->amount; m->life += life; m->max += life;
            break;
          }
          case SP_DRAW:
            for (i = 0; i < k->amount; i++) draw_card(me);
            break;
          case SP_BOUNCE: {
            unsigned char back = foe->b[(int)a.t].card;
            memmove(foe->b + a.t, foe->b + a.t + 1, (foe->nb - a.t - 1) * sizeof(Mon));
            foe->nb--;
            if (foe->nhand < HAND) foe->hand[foe->nhand++] = back;
            else if (foe->ndisc < DECK) foe->disc[foe->ndisc++] = back;
            break;
          }
        }
        if (me->ndisc < DECK) me->disc[me->ndisc++] = (unsigned char)c;
        bury(me); bury(foe);
    }
}

/* ---- computer ------------------------------------------------------- */
static double value(const Duel *d, int p)
{
    double v = 0;
    int q, i;
    if (d->winner >= 0) return d->winner == p ? 1e6 : -1e6;
    for (q = 0; q < 2; q++) {
        const Side *s = &d->s[q];
        double x = (q == p ? 1.0 : 1.4) * s->life + 1.4 * s->nhand + 0.5 * s->power;
        for (i = 0; i < s->nb; i++) {
            const Mon *m = &s->b[i];
            x += 1.0 + 1.6 * m->atk + 1.1 * m->life + (cards[m->card].ability ? 1.2 : 0);
        }
        if (s->life < 8) x -= (8 - s->life) * 1.0;
        v += q == p ? x : -x;
    }
    return v;
}

static Act greedy(const Duel *d, int mine)
{
    Act all[160], best = { A_END, 0, -1 };
    int n = cd_actions(d, all), i;
    double top = value(d, mine) + 0.01;
    for (i = 0; i < n; i++) {
        Duel w = *d;
        double v;
        cd_apply(&w, all[i], NULL);
        v = value(&w, mine);
        if (v > top) { top = v; best = all[i]; }
    }
    return best;
}

static void play_out(Duel *d, int p)
{
    int guard = 0;
    while (d->winner < 0 && d->turn == p && guard++ < 30) {
        Act a = greedy(d, p);
        cd_apply(d, a, NULL);
    }
}

Act cd_ai(const Duel *d, int level)
{
    Act all[160], end = { A_END, 0, -1 }, best = end;
    int n = cd_actions(d, all), i, me = d->turn;
    unsigned keep;
    double top = -1e18;
    if (level == 0 && app_rnd(100) < 55) {
        if (!n || app_rnd(100) < 12) return end;
        return all[app_rnd(n)];
    }
    if (level < 2) return greedy(d, me);
    keep = app_rand();
    for (i = 0; i <= n; i++) {
        Duel w = *d;
        double v;
        if (i < n) { cd_apply(&w, all[i], NULL); play_out(&w, me); }
        else cd_apply(&w, end, NULL);
        if (w.winner < 0) {                     /* the answer: only what lies on the table */
            w.s[!me].nhand = 0;
            play_out(&w, !me);
        }
        v = value(&w, me);
        if (v > top + 0.001) { top = v; best = i < n ? all[i] : end; }
    }
    app_srand(keep);
    return best;
}
