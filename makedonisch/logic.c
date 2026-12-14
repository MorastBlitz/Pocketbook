#include "logic.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ================================================================== */
/* random numbers                                                      */
/* ================================================================== */
unsigned rnd_next(unsigned *st)
{
    unsigned x = *st ? *st : 0x9e3779b9u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    *st = x;
    return x;
}

/* ================================================================== */
/* notifications                                                       */
/* ================================================================== */
static char notes[8][120];
static int nnotes;

void note_push(const char *fmt, ...)
{
    va_list ap;
    if (nnotes >= 8) { memmove(notes[0], notes[1], sizeof notes - sizeof notes[0]); nnotes = 7; }
    va_start(ap, fmt);
    vsnprintf(notes[nnotes], sizeof notes[0], fmt, ap);
    va_end(ap);
    nnotes++;
}

int note_pop(char *buf, int n)
{
    if (!nnotes) return 0;
    snprintf(buf, n, "%s", notes[0]);
    memmove(notes[0], notes[1], sizeof notes - sizeof notes[0]);
    nnotes--;
    return 1;
}

/* ================================================================== */
/* UTF-8 helpers                                                       */
/* ================================================================== */
static int u8next(const char **s)
{
    const unsigned char *p = (const unsigned char *)*s;
    int c = *p++, n = 0;
    if (!c) return 0;
    if (c >= 0xF0) { c &= 7; n = 3; } else if (c >= 0xE0) { c &= 15; n = 2; } else if (c >= 0xC0) { c &= 31; n = 1; }
    while (n-- && *p) c = (c << 6) | (*p++ & 63);
    *s = (const char *)p;
    return c;
}

static int lower_cp(int c)
{
    if (c >= 0x410 && c <= 0x42F) return c + 0x20;
    if (c >= 0x400 && c <= 0x40F) return c + 0x50;
    if (c >= 'A' && c <= 'Z') return c + 32;
    return c;
}

static int is_letter_cp(int c) { return (c >= 0x430 && c <= 0x45F) || (c >= 'a' && c <= 'z'); }

/* normalise: lower case letters, single spaces, no punctuation */
static int norm(const char *s, int *out, int max)
{
    int n = 0, c, space = 0;
    while ((c = u8next(&s)) != 0) {
        c = lower_cp(c);
        if (is_letter_cp(c)) {
            if (space && n) { if (n < max) out[n++] = ' '; }
            space = 0;
            if (n < max) out[n++] = c;
        } else if (c == ' ') space = 1;
    }
    return n;
}

int type_match(const char *typed, const char *target)
{
    int a[128], b[128], na = norm(typed, a, 128), nb = norm(target, b, 128);
    return na == nb && na > 0 && memcmp(a, b, (size_t)na * sizeof a[0]) == 0;
}

int word_typeable(int w)
{
    int a[128];
    const char *s = mk_words[w].mk;
    int n = norm(s, a, 128);
    return n >= 2 && n <= 16;
}

int tokens(const char *s, char out[][48], int max)
{
    int n = 0;
    while (*s && n < max) {
        int l = 0;
        while (*s == ' ') s++;
        if (!*s) break;
        while (*s && *s != ' ' && l < 47) out[n][l++] = *s++;
        out[n][l] = 0;
        n++;
    }
    return n;
}

/* ================================================================== */
/* save game                                                           */
/* ================================================================== */
void sv_init(Save *s, int today)
{
    memset(s, 0, sizeof *s);
    s->magic = MK_SAVE_MAGIC; s->version = 1; s->size = (int)sizeof *s;
    s->goal = 20; s->day = today;
    s->set_translit = 1; s->set_hearts = 1;
}

int sv_load(Save *s, const char *path)
{
    FILE *f = fopen(path, "rb");
    Save t;
    int ok, n;
    if (!f) return 0;
    memset(&t, 0, sizeof t);
    n = (int)fread(&t, 1, sizeof t, f);
    /* accept older, shorter save files: new trailing fields stay zero */
    ok = n >= 64 && n <= (int)sizeof t && t.magic == MK_SAVE_MAGIC && t.size == n;
    fclose(f);
    if (ok) { t.size = (int)sizeof t; *s = t; }
    return ok;
}

int sv_save(const Save *s, const char *path)
{
    char tmp[300];
    FILE *f;
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    if (!(f = fopen(tmp, "wb"))) return 0;
    if (fwrite(s, sizeof *s, 1, f) != 1) { fclose(f); return 0; }
    fclose(f);
    return rename(tmp, path) == 0;
}

/* ---- quests ---------------------------------------------------------- */
static const char *const qname[Q_NTYPES] = {
    "Sammle %d XP", "Schlie\xC3\x9F" "e %d Lektion(en) ab", "Tippe %d W\xC3\xB6rter auf der Tastatur",
    "Schreibe %d Buchstaben von Hand", "Wiederhole %d W\xC3\xB6rter",
    "Eine Lektion ohne Fehler", "Blitzrunde mit mindestens %d Punkten", "Lies %d W\xC3\xB6rter oder Buchstaben richtig"
};
static const short qtgt[Q_NTYPES][3] = {
    {30, 45, 60}, {1, 2, 3}, {4, 6, 8}, {6, 8, 12}, {8, 12, 16}, {1, 1, 2}, {6, 10, 14}, {8, 12, 16}
};

int sv_words_known(const Save *s)
{
    int i, n = 0;
    for (i = 0; i < mk_nwords && i < MK_MAXW; i++) if (s->box[i] >= 1) n++;
    return n;
}
int sv_words_strong(const Save *s)
{
    int i, n = 0;
    for (i = 0; i < mk_nwords && i < MK_MAXW; i++) if (s->box[i] >= 3) n++;
    return n;
}
int sv_words_due(const Save *s, int today)
{
    int i, n = 0, t = today - 20000;
    for (i = 0; i < mk_nwords && i < MK_MAXW; i++) if (s->due[i] && s->due[i] <= t) n++;
    return n;
}

static void gen_quests(Save *s, int today)
{
    unsigned r = (unsigned)today * 2654435761u + 77;
    int el[Q_NTYPES], ne = 0, i, tier, known = sv_words_known(s);
    for (i = 0; i < Q_NTYPES; i++) {
        if ((i == Q_TYPED) && known < 6) continue;
        if ((i == Q_REVIEW || i == Q_BLITZ) && known < 8) continue;
        el[ne++] = i;
    }
    for (i = ne - 1; i > 0; i--) { int j = (int)(rnd_next(&r) % (unsigned)(i + 1)), t = el[i]; el[i] = el[j]; el[j] = t; }
    tier = s->xp < 300 ? 0 : (s->xp < 1500 ? 1 : 2);
    s->qday = today;
    for (i = 0; i < 3; i++) {
        s->qtype[i] = (unsigned char)el[i];
        s->qtarget[i] = qtgt[el[i]][tier];
        s->qprog[i] = 0;
        s->qdone[i] = 0;
    }
}

const char *quest_text(const Save *s, int i, char *buf, int n)
{
    snprintf(buf, n, qname[s->qtype[i]], s->qtarget[i]);
    return buf;
}

static void add_xp_raw(Save *s, int n);

static void quest_add(Save *s, int type, int n)
{
    int i, all;
    for (i = 0; i < 3; i++) {
        if (s->qdone[i] || s->qtype[i] != type) continue;
        if (type == Q_BLITZ) { if (n > s->qprog[i]) s->qprog[i] = (short)n; }
        else s->qprog[i] = (short)(s->qprog[i] + n);
        if (s->qprog[i] >= s->qtarget[i]) {
            char b[100];
            s->qprog[i] = s->qtarget[i];
            s->qdone[i] = 1;
            s->c[C_QUESTS]++;
            quest_text(s, i, b, sizeof b);
            note_push("Tagesaufgabe geschafft: %s (+10 XP)", b);
            add_xp_raw(s, 10);
            all = s->qdone[0] && s->qdone[1] && s->qdone[2];
            if (all) {
                s->c[C_DAYQUESTS]++;
                note_push("Alle Tagesaufgaben erledigt! (+15 XP)");
                add_xp_raw(s, 15);
            }
        }
    }
}

static void add_xp_raw(Save *s, int n)
{
    if (n <= 0) return;
    s->xp += n;
    s->day_xp += n;
    quest_add(s, Q_XP, n);
    if (!s->goal_hit && s->day_xp >= s->goal) {
        s->goal_hit = 1;
        s->c[C_GOALS]++;
        note_push("Tagesziel erreicht: %d XP!", s->goal);
    }
}

void sv_roll(Save *s, int today)
{
    if (s->day != today) {
        int diff = today - s->day;
        if (diff > 0) {
            s->act = diff >= 32 ? 0 : s->act << diff;
            s->day_xp = 0;
            s->goal_hit = 0;
            if (s->last_day && today - s->last_day > 1) {
                int missed = today - s->last_day - 1;
                if (missed == 1 && s->freezes > 0 && s->streak > 0) {
                    s->freezes--;
                    s->last_day = today - 1;
                    s->act |= 2u;
                    note_push("Eisschutz verbraucht: Deine Serie bleibt erhalten.");
                } else s->streak = 0;
            }
        } else { s->day_xp = 0; s->goal_hit = 0; }
        s->day = today;
    }
    if (s->qday != today) gen_quests(s, today);
}

static void activity(Save *s, int today, int hour)
{
    s->act |= 1u;
    if (!s->started) s->started = today;
    if (s->last_day != today) {
        if (s->last_day == today - 1 && s->streak > 0) s->streak++;
        else s->streak = 1;
        s->last_day = today;
        if (s->streak > s->best_streak) s->best_streak = s->streak;
        if (s->streak % 7 == 0 && s->freezes < 2) { s->freezes++; note_push("Eisschutz erhalten! Er rettet dich vor einem verpassten Tag."); }
        if (s->streak > 1) note_push("Serie: %d Tage in Folge!", s->streak);
    }
    if (hour >= 22 || hour < 4) s->c[C_NIGHT]++;
    if (hour >= 4 && hour < 7) s->c[C_EARLY]++;
}

int sv_streak_now(const Save *s, int today)
{
    if (s->last_day == today || s->last_day == today - 1) return s->streak;
    if (s->last_day == today - 2 && s->freezes > 0) return s->streak;
    return 0;
}

static const struct { int xp; const char *name; } ranks[] = {
    { 0, "Neuling" }, { 100, "Sch\xC3\xBCler" }, { 300, "Entdecker" }, { 700, "Reisender" },
    { 1300, "Gespr\xC3\xA4" "chspartner" }, { 2200, "Kenner" }, { 3500, "K\xC3\xB6nner" },
    { 5500, "Meister" }, { 8000, "Gro\xC3\x9Fmeister" }
};

const char *sv_rank(int xp, int *next_xp, int *prev_xp)
{
    int i, n = (int)(sizeof ranks / sizeof ranks[0]), r = 0;
    for (i = 0; i < n; i++) if (xp >= ranks[i].xp) r = i;
    if (prev_xp) *prev_xp = ranks[r].xp;
    if (next_xp) *next_xp = r + 1 < n ? ranks[r + 1].xp : -1;
    return ranks[r].name;
}

int sv_accuracy(const Save *s)
{
    int t = s->c[C_CORRECT] + s->c[C_WRONG];
    return t ? s->c[C_CORRECT] * 100 / t : 0;
}

/* ================================================================== */
/* course structure                                                    */
/* ================================================================== */
enum { LK_WORDS_A, LK_WORDS_B, LK_SENT, LK_TEST, LK_LETTERS, LK_WRITE, LK_READ, LK_EXAM };

int unit_nlessons(int u)
{
    const Unit *x = &mk_units[u];
    if (x->kind == UK_EXAM) return 1;
    if (x->kind == UK_ALPHA) return 4;
    return x->w1 - x->w0 > 8 ? 4 : 3;
}

static int lkind(int u, int l)
{
    const Unit *x = &mk_units[u];
    if (x->kind == UK_EXAM) return LK_EXAM;
    if (x->kind == UK_ALPHA) return LK_LETTERS + (l > 3 ? 3 : l);   /* LETTERS, WRITE, READ, EXAM-like test below */
    if (unit_nlessons(u) == 4) return l == 0 ? LK_WORDS_A : l == 1 ? LK_WORDS_B : l == 2 ? LK_SENT : LK_TEST;
    return l == 0 ? LK_WORDS_A : l == 1 ? LK_SENT : LK_TEST;
}

const char *unit_lesson_name(int u, int l)
{
    int k = lkind(u, l);
    const Unit *x = &mk_units[u];
    if (x->kind == UK_ALPHA) { static const char *const n[4] = { "Buchstaben kennenlernen", "Buchstaben schreiben", "W\xC3\xB6rter lesen", "Test" }; return n[l > 3 ? 3 : l]; }
    switch (k) {
      case LK_WORDS_A: return unit_nlessons(u) == 4 ? "W\xC3\xB6rter 1" : "W\xC3\xB6rter";
      case LK_WORDS_B: return "W\xC3\xB6rter 2";
      case LK_SENT: return "S\xC3\xA4tze und Grammatik";
      case LK_EXAM: return "Abschlusstest";
      default: return "Test";
    }
}

int unit_done(const Save *s, int u)
{
    int i, n = 0;
    for (i = 0; i < unit_nlessons(u); i++) if (s->les[u] & (1 << i)) n++;
    return n;
}

int unit_gold(const Save *s, int u)
{
    int i, n = unit_nlessons(u);
    for (i = 0; i < n; i++) if (!(s->les[u] & (1 << (4 + i)))) return 0;
    return 1;
}

int unit_unlocked(const Save *s, int u)
{
    int p;
    if (s->unlock_all || u == 0) return 1;
    p = u - 1;
    if (mk_units[p].kind == UK_EXAM) return (s->les[p] & 1) != 0;
    return unit_done(s, p) >= (unit_nlessons(p) < 2 ? unit_nlessons(p) : 2);
}

int unit_next(const Save *s, int *lesson)
{
    int u, l;
    for (u = 0; u < mk_nunits; u++) {
        if (!unit_unlocked(s, u)) break;
        for (l = 0; l < unit_nlessons(u); l++)
            if (!(s->les[u] & (1 << l))) { if (lesson) *lesson = l; return u; }
    }
    return -1;
}

void level_progress(const Save *s, int lv, int *done, int *total)
{
    int u, d = 0, t = 0;
    for (u = 0; u < mk_nunits; u++) {
        if (mk_units[u].level != lv) continue;
        d += unit_done(s, u);
        t += unit_nlessons(u);
    }
    if (done) *done = d;
    if (total) *total = t;
}

int level_exam_passed(const Save *s, int lv)
{
    int u;
    for (u = 0; u < mk_nunits; u++) if (mk_units[u].level == lv && mk_units[u].kind == UK_EXAM) return (s->les[u] & 1) != 0;
    return 0;
}

void level_range(int lv, int *w0, int *w1)
{
    int u, a = mk_nwords, b = 0;
    for (u = 0; u < mk_nunits; u++) {
        if (mk_units[u].level != lv || mk_units[u].kind == UK_EXAM) continue;
        if (mk_units[u].w0 < a) a = mk_units[u].w0;
        if (mk_units[u].w1 > b) b = mk_units[u].w1;
    }
    if (a > b) a = b;
    *w0 = a; *w1 = b;
}

int unit_of_word(int w)
{
    int u;
    for (u = 0; u < mk_nunits; u++) if (w >= mk_units[u].w0 && w < mk_units[u].w1) return u;
    return 0;
}
int unit_of_sent(int sidx)
{
    int u;
    for (u = 0; u < mk_nunits; u++) if (sidx >= mk_units[u].s0 && sidx < mk_units[u].s1) return u;
    return 0;
}

int letter_index(const char *up)
{
    int i;
    for (i = 0; i < MK_NLET; i++) if (!strncmp(mk_letters[i].up, up, strlen(mk_letters[i].up))) return i;
    return -1;
}

int unit_letters(int u, int *out)
{
    const char *p = mk_units[u].letters;
    int n = 0;
    while (*p && n < 12) {
        int i = letter_index(p);
        p += 2;
        if (i >= 0) out[n++] = i;
    }
    return n;
}

/* letters taught up to and including alphabet unit u */
static int alpha_pool(int u, int *out)
{
    int k, n = 0;
    for (k = 0; k <= u && k < mk_nunits; k++) {
        if (mk_units[k].kind != UK_ALPHA) continue;
        n += unit_letters(k, out + n);
        if (n > 28) break;
    }
    return n;
}

/* ================================================================== */
/* exercise generation                                                 */
/* ================================================================== */
static unsigned R(Lesson *l) { return rnd_next(&l->rng); }
static int rn(Lesson *l, int n) { return n > 0 ? (int)(R(l) % (unsigned)n) : 0; }

static void shuffle(Lesson *l, int *a, int n)
{
    int i;
    for (i = n - 1; i > 0; i--) { int j = rn(l, i + 1), t = a[i]; a[i] = a[j]; a[j] = t; }
}

static void add(Lesson *l, const Ex *e) { if (l->n < LQ_MAX) l->q[l->n++] = *e; }

static Ex mkex(int kind, int sub, int item)
{
    Ex e;
    memset(&e, 0, sizeof e);
    e.kind = (unsigned char)kind; e.sub = (unsigned char)sub; e.item = (short)item;
    return e;
}

/* choose n distractor words from [lo, hi) (falls back to the whole vocabulary) */
static int distract_words(Lesson *l, int correct, int lo, int hi, int *out, int n, int by_tr)
{
    int got = 0, tries;
    for (tries = 0; tries < 400 && got < n; tries++) {
        int w = (tries < 120 && hi > lo) ? lo + rn(l, hi - lo) : rn(l, mk_nwords), i, bad = 0;
        if (w == correct) continue;
        if (!strcmp(mk_words[w].de, mk_words[correct].de) || !strcmp(mk_words[w].mk, mk_words[correct].mk)) continue;
        if (by_tr && !strcmp(mk_words[w].tr, mk_words[correct].tr)) continue;
        for (i = 0; i < got; i++)
            if (out[i] == w || !strcmp(mk_words[out[i]].de, mk_words[w].de)) bad = 1;
        if (!bad) out[got++] = w;
    }
    return got;
}

static void place_options(Lesson *l, Ex *e, int correct_val, const int *wrong, int nw)
{
    int arr[4], i, n = 0;
    arr[n++] = correct_val;
    for (i = 0; i < nw && n < 4; i++) arr[n++] = wrong[i];
    shuffle(l, arr, n);
    e->nopt = (unsigned char)n;
    for (i = 0; i < n; i++) { e->opt[i] = (short)arr[i]; if (arr[i] == correct_val) e->correct = (unsigned char)i; }
}

static void add_pick_word(Lesson *l, int sub, int w, int lo, int hi)
{
    int wr[3], n;
    Ex e = mkex(X_PICK, sub, w);
    n = distract_words(l, w, lo, hi, wr, 3, sub == PK_TR);
    if (n < 1) return;
    place_options(l, &e, w, wr, n);
    add(l, &e);
}

static void add_pick_sent(Lesson *l, int si, int lo, int hi)
{
    int wr[3], n = 0, tries, i;
    Ex e = mkex(X_PICK, PK_SENT, si);
    for (tries = 0; tries < 300 && n < 3; tries++) {
        int c = (tries < 100 && hi > lo) ? lo + rn(l, hi - lo) : rn(l, mk_nsents), bad = 0;
        if (c == si || !strcmp(mk_sents[c].de, mk_sents[si].de)) continue;
        for (i = 0; i < n; i++) if (wr[i] == c || !strcmp(mk_sents[wr[i]].de, mk_sents[c].de)) bad = 1;
        if (!bad) wr[n++] = c;
    }
    if (n < 1) return;
    place_options(l, &e, si, wr, n);
    add(l, &e);
}

static void add_tiles(Lesson *l, int si)
{
    Ex e = mkex(X_TILES, 0, si);
    e.opt[0] = (short)(R(l) & 0x7fff);
    add(l, &e);
}

static void add_type(Lesson *l, int w)
{
    Ex e = mkex(X_TYPE, 0, w);
    add(l, &e);
}

static void add_drill(Lesson *l, int g)
{
    int arr[3] = { 0, 1, 2 }, i;
    Ex e = mkex(X_PICK, PK_DRILL, g);
    shuffle(l, arr, 3);
    e.nopt = 3;
    for (i = 0; i < 3; i++) { e.opt[i] = (short)arr[i]; if (arr[i] == 0) e.correct = (unsigned char)i; }
    add(l, &e);
}

static void add_letter_pick(Lesson *l, int sub, int letter, const int *pool, int np)
{
    int wr[3], n = 0, tries, i;
    Ex e = mkex(X_PICK, sub, letter);
    e.lower = (unsigned char)(R(l) & 1);
    for (tries = 0; tries < 200 && n < 3; tries++) {
        int c = np > 0 ? pool[rn(l, np)] : rn(l, MK_NLET), bad = 0;
        if (tries > 100) c = rn(l, MK_NLET);
        if (c == letter || !strcmp(mk_letters[c].tr, mk_letters[letter].tr)) continue;
        for (i = 0; i < n; i++) if (wr[i] == c) bad = 1;
        if (!bad) wr[n++] = c;
    }
    place_options(l, &e, letter, wr, n);
    add(l, &e);
}

static void add_write(Lesson *l, int letter, int guide)
{
    Ex e = mkex(X_WRITE, 0, letter);
    e.guide = (unsigned char)guide;
    e.lower = (unsigned char)(R(l) & 1);
    add(l, &e);
}

static void add_card_words(Lesson *l, const int *w, int n)
{
    Ex e = mkex(X_CARD, 0, 0);
    int i;
    e.ngrp = (unsigned char)n;
    for (i = 0; i < n && i < 4; i++) e.grp[i] = (short)w[i];
    add(l, &e);
}

static void add_card_letters(Lesson *l, const int *a, int n)
{
    Ex e = mkex(X_CARD, 1, 0);
    int i;
    e.ngrp = (unsigned char)n;
    for (i = 0; i < n && i < 4; i++) e.grp[i] = (short)a[i];
    add(l, &e);
}

/* words [w0,w1) in groups of up to 4: card, then both directions */
static void block_words(Lesson *l, int w0, int w1, int lo, int hi, int reading)
{
    int g, n = w1 - w0, ng = (n + 3) / 4;
    for (g = 0; g < ng; g++) {
        int a = w0 + g * n / ng, b = w0 + (g + 1) * n / ng, i, k, ord[8], m = b - a, grp[8];
        for (i = 0; i < m; i++) { ord[i] = a + i; grp[i] = a + i; }
        add_card_words(l, grp, m > 4 ? 4 : m);
        shuffle(l, ord, m);
        for (i = 0; i < m; i++) add_pick_word(l, reading ? PK_TR : PK_MK2DE, ord[i], lo, hi);
        shuffle(l, ord, m);
        for (k = 0; k < m; k++) add_pick_word(l, reading ? PK_MK2DE : PK_DE2MK, ord[k], lo, hi);
    }
}

static int rand_typeable(Lesson *l, int lo, int hi)
{
    int t;
    for (t = 0; t < 60; t++) {
        int w = lo + rn(l, hi - lo);
        if (word_typeable(w)) return w;
    }
    return -1;
}

static void tail_type(Lesson *l, int count, int lo, int hi)
{
    int i;
    if (hi <= lo) return;
    for (i = 0; i < count; i++) { int w = rand_typeable(l, lo, hi); if (w >= 0) add_type(l, w); }
}

static int hearts_for(const Lesson *l, int on, int base) { (void)l; return on ? base : 99; }

void les_unit(Lesson *l, const Save *s, int unit, int lesson, int hearts_on, unsigned seed, int today)
{
    const Unit *u = &mk_units[unit];
    int k = lkind(unit, lesson), i;
    (void)s; (void)today;
    memset(l, 0, sizeof *l);
    l->rng = seed ? seed : 1;
    R(l); R(l);
    l->mode = LM_UNIT; l->unit = unit; l->lesson = lesson;
    l->maxhearts = l->hearts = hearts_for(l, hearts_on, 5);
    if (k == LK_WORDS_A || k == LK_WORDS_B) {
        int nw = u->w1 - u->w0, half = nw > 8 ? (nw + 1) / 2 : nw;
        int a = k == LK_WORDS_A ? u->w0 : u->w0 + half, b = k == LK_WORDS_A ? u->w0 + half : u->w1;
        if (nw <= 8) { a = u->w0; b = u->w1; }
        block_words(l, a, b, u->w0, u->w1, 0);
        tail_type(l, 2, a, b);
    } else if (k == LK_SENT) {
        int ns = u->s1 - u->s0, ord[24], m = ns > 7 ? 7 : ns, ng = u->g1 - u->g0, go[24];
        for (i = 0; i < ns && i < 24; i++) ord[i] = u->s0 + i;
        shuffle(l, ord, ns < 24 ? ns : 24);
        for (i = 0; i < m; i++) add_pick_sent(l, ord[i], u->s0, u->s1);
        for (i = 0; i < m; i++) add_tiles(l, ord[i]);
        for (i = 0; i < ng && i < 24; i++) go[i] = u->g0 + i;
        shuffle(l, go, ng < 24 ? ng : 24);
        for (i = 0; i < ng && i < 5; i++) add_drill(l, go[i]);
        tail_type(l, 2, u->w0, u->w1);
    } else if (k == LK_TEST) {
        int ns = u->s1 - u->s0, ng = u->g1 - u->g0, nw = u->w1 - u->w0;
        for (i = 0; i < 5 && nw > 0; i++) add_pick_word(l, i % 2 ? PK_MK2DE : PK_DE2MK, u->w0 + rn(l, nw), u->w0, u->w1);
        tail_type(l, 3, u->w0, u->w1);
        for (i = 0; i < 3 && ns > 0; i++) add_tiles(l, u->s0 + rn(l, ns));
        for (i = 0; i < 3 && ng > 0; i++) add_drill(l, u->g0 + rn(l, ng));
        for (i = 0; i < 2 && ns > 0; i++) add_pick_sent(l, u->s0 + rn(l, ns), u->s0, u->s1);
        /* shuffle the order a little but keep cards out */
        for (i = l->n - 1; i > 0; i--) { int j = rn(l, i + 1); Ex t = l->q[i]; l->q[i] = l->q[j]; l->q[j] = t; }
    } else if (k == LK_LETTERS) {
        int let[12], nl = unit_letters(unit, let), pool[40], np = alpha_pool(unit, pool);
        int ng = (nl + 3) / 4, g;
        for (g = 0; g < ng; g++) {
            int a = g * nl / ng, b = (g + 1) * nl / ng, ord[12], m = b - a;
            for (i = 0; i < m; i++) ord[i] = let[a + i];
            add_card_letters(l, ord, m);
            shuffle(l, ord, m);
            for (i = 0; i < m; i++) add_letter_pick(l, PK_LSOUND, ord[i], pool, np);
            shuffle(l, ord, m);
            for (i = 0; i < m; i++) add_letter_pick(l, PK_LFIND, ord[i], pool, np);
        }
    } else if (k == LK_WRITE) {
        int let[12], nl = unit_letters(unit, let);
        for (i = 0; i < nl; i++) add_write(l, let[i], 1);
        shuffle(l, let, nl);
        for (i = 0; i < nl; i++) add_write(l, let[i], 0);
    } else if (k == LK_READ) {
        block_words(l, u->w0, u->w1, u->w0, u->w1, 1);
        tail_type(l, 3, u->w0, u->w1);
    } else if (k == LK_EXAM || (u->kind == UK_ALPHA && k > LK_READ)) {
        if (u->kind == UK_ALPHA) {
            int let[40], nl = alpha_pool(unit, let), mine[12], nm = unit_letters(unit, mine), nw = u->w1 - u->w0;
            for (i = 0; i < 5; i++) add_letter_pick(l, PK_LSOUND, mine[rn(l, nm)], let, nl);
            for (i = 0; i < 4; i++) add_letter_pick(l, PK_LFIND, mine[rn(l, nm)], let, nl);
            for (i = 0; i < 3; i++) add_write(l, mine[rn(l, nm)], 0);
            for (i = 0; i < 3 && nw > 0; i++) add_pick_word(l, PK_TR, u->w0 + rn(l, nw), u->w0, u->w1);
            tail_type(l, 2, u->w0, u->w1);
            for (i = l->n - 1; i > 0; i--) { int j = rn(l, i + 1); Ex t = l->q[i]; l->q[i] = l->q[j]; l->q[j] = t; }
        } else {
            int w0, w1, s0 = mk_nsents, s1 = 0, g0 = mk_ndrills, g1 = 0, uu;
            level_range(u->level, &w0, &w1);
            for (uu = 0; uu < mk_nunits; uu++) {
                if (mk_units[uu].level != u->level) continue;
                if (mk_units[uu].s0 < s0) s0 = mk_units[uu].s0;
                if (mk_units[uu].s1 > s1) s1 = mk_units[uu].s1;
                if (mk_units[uu].g0 < g0) g0 = mk_units[uu].g0;
                if (mk_units[uu].g1 > g1) g1 = mk_units[uu].g1;
            }
            l->maxhearts = l->hearts = hearts_for(l, hearts_on, 4);
            for (i = 0; i < 6; i++) add_pick_word(l, PK_DE2MK, w0 + rn(l, w1 - w0), w0, w1);
            for (i = 0; i < 4; i++) add_pick_word(l, PK_MK2DE, w0 + rn(l, w1 - w0), w0, w1);
            tail_type(l, 4, w0, w1);
            for (i = 0; i < 3 && s1 > s0; i++) add_tiles(l, s0 + rn(l, s1 - s0));
            for (i = 0; i < 3 && g1 > g0; i++) add_drill(l, g0 + rn(l, g1 - g0));
            for (i = l->n - 1; i > 0; i--) { int j = rn(l, i + 1); Ex t = l->q[i]; l->q[i] = l->q[j]; l->q[j] = t; }
        }
    }
    l->need_correct = 0;
}

/* ---- practice ---------------------------------------------------------- */
static int seen_letters(const Save *s, int *out)
{
    int u, n = 0, i;
    for (u = 0; u < mk_nunits; u++) {
        if (mk_units[u].kind != UK_ALPHA) continue;
        if (s->les[u] & 1) n += unit_letters(u, out + n);
    }
    if (!n) n = unit_letters(0, out);
    for (i = 0; i < n; i++) (void)i;
    return n;
}

int les_practice(Lesson *l, const Save *s, int mode, unsigned seed, int today)
{
    int known[MK_MAXW], nk = 0, i, w, t = today - 20000;
    memset(l, 0, sizeof *l);
    l->rng = seed ? seed : 1;
    R(l); R(l);
    l->mode = mode; l->unit = -1;
    l->maxhearts = l->hearts = 99;
    for (w = 0; w < mk_nwords && w < MK_MAXW; w++) if (s->due[w] && s->box[w] >= 0 && s->due[w] > 0) known[nk++] = w;
    if (mode == LM_REVIEW) {
        int due[MK_MAXW], nd = 0, pick[16], np = 0;
        if (nk < 4) return 0;
        for (i = 0; i < nk; i++) if (s->due[known[i]] <= t) due[nd++] = known[i];
        /* due words first (random order), then the weakest of the rest */
        for (i = nd - 1; i > 0; i--) { int j = rn(l, i + 1), x = due[i]; due[i] = due[j]; due[j] = x; }
        for (i = 0; i < nd && np < 12; i++) pick[np++] = due[i];
        while (np < 8) {
            int best = -1, b;
            for (b = 0; b < nk; b++) {
                int c = known[b], dup = 0;
                for (i = 0; i < np; i++) if (pick[i] == c) dup = 1;
                if (dup) continue;
                if (best < 0 || s->box[c] < s->box[best] || (s->box[c] == s->box[best] && rn(l, 3) == 0)) best = c;
            }
            if (best < 0) break;
            pick[np++] = best;
        }
        for (i = 0; i < np; i++) {
            int wd = pick[i], u = unit_of_word(wd), kind = (int)(R(l) % 4);
            if (s->box[wd] >= 2 && kind == 0 && word_typeable(wd)) add_type(l, wd);
            else if (kind == 1) add_pick_word(l, PK_MK2DE, wd, mk_units[u].w0, mk_units[u].w1);
            else if (kind == 2) add_pick_word(l, PK_TR, wd, mk_units[u].w0, mk_units[u].w1);
            else add_pick_word(l, PK_DE2MK, wd, mk_units[u].w0, mk_units[u].w1);
        }
    } else if (mode == LM_BLITZ) {
        if (nk < 8) return 0;
        for (i = 0; i < 80; i++) {
            int wd = known[rn(l, nk)], wr[3], n, j, tries;
            Ex e = mkex(X_PICK, i % 2 ? PK_MK2DE : PK_DE2MK, wd);
            for (n = 0, tries = 0; tries < 100 && n < 3; tries++) {
                int c = known[rn(l, nk)], bad = 0;
                if (c == wd || !strcmp(mk_words[c].de, mk_words[wd].de) || !strcmp(mk_words[c].mk, mk_words[wd].mk)) continue;
                for (j = 0; j < n; j++) if (wr[j] == c || !strcmp(mk_words[wr[j]].de, mk_words[c].de)) bad = 1;
                if (!bad) wr[n++] = c;
            }
            if (n < 3) continue;
            place_options(l, &e, wd, wr, 3);
            add(l, &e);
        }
    } else if (mode == LM_LETTERS) {
        int let[40], nl = seen_letters(s, let), ord[40];
        for (i = 0; i < nl; i++) ord[i] = let[i];
        shuffle(l, ord, nl);
        for (i = 0; i < 8; i++) add_write(l, ord[i % nl], 0);
    } else if (mode == LM_READ) {
        int let[40], nl = seen_letters(s, let), n;
        for (i = 0; i < 6 && nl > 0; i++) add_letter_pick(l, PK_LSOUND, let[rn(l, nl)], let, nl);
        if (nk >= 4) {
            for (i = 0; i < 6; i++) {
                int wd = known[rn(l, nk)], u = unit_of_word(wd);
                add_pick_word(l, PK_TR, wd, mk_units[u].w0, mk_units[u].w1);
            }
        } else for (i = 0; i < 4 && nl > 0; i++) add_letter_pick(l, PK_LFIND, let[rn(l, nl)], let, nl);
        for (i = l->n - 1; i > 0; i--) { int j = rn(l, i + 1); Ex x = l->q[i]; l->q[i] = l->q[j]; l->q[j] = x; }
        n = l->n; (void)n;
    } else if (mode == LM_TYPE) {
        int tw[MK_MAXW], nt = 0;
        for (i = 0; i < nk; i++) if (word_typeable(known[i])) tw[nt++] = known[i];
        if (nt < 4) return 0;
        shuffle(l, tw, nt);
        for (i = 0; i < 8 && i < nt; i++) add_type(l, tw[i]);
    }
    return l->n > 0;
}

/* ---- running a lesson ------------------------------------------------------ */
const Ex *les_cur(const Lesson *l) { return l->pos < l->n ? &l->q[l->pos] : NULL; }
int les_total(const Lesson *l) { return l->n; }

static void word_srs(Save *s, int w, int ok, int first, int today)
{
    static const int ivl[6] = { 0, 1, 3, 7, 14, 30 };
    int t = today - 20000;
    if (w < 0 || w >= MK_MAXW) return;
    if (ok) {
        if (first && s->box[w] < 5) s->box[w]++;
        else if (s->box[w] == 0) s->box[w] = 1;
        s->due[w] = (unsigned short)(t + ivl[s->box[w]]);
    } else {
        s->box[w] = s->box[w] > 1 ? (unsigned char)(s->box[w] - 2) : 0;
        s->due[w] = (unsigned short)t;
    }
    if (s->due[w] == 0) s->due[w] = 1;
}

int les_answer(Lesson *l, Save *s, int ok, int today)
{
    Ex *e = &l->q[l->pos];
    int first = !e->retry;
    if (e->kind == X_CARD) return 1;
    l->answered++;
    if (ok) {
        l->correct++;
        if (first) l->firsttry++;
        s->c[C_CORRECT]++;
        if (e->kind == X_TYPE) { s->c[C_TYPED]++; quest_add(s, Q_TYPED, 1); }
        if (e->kind == X_WRITE) { s->c[C_WRITTEN]++; if (s->lwrote[e->item] < 255) s->lwrote[e->item]++; quest_add(s, Q_WRITTEN, 1); }
        if (e->kind == X_PICK && (e->sub == PK_TR || e->sub == PK_LSOUND || e->sub == PK_LFIND)) { s->c[C_READ]++; quest_add(s, Q_READ, 1); }
        if (l->mode == LM_REVIEW) { s->c[C_REVIEWED]++; quest_add(s, Q_REVIEW, 1); }
    } else {
        l->errors++;
        s->c[C_WRONG]++;
        if (e->kind != X_WRITE && l->hearts > 0 && l->hearts < 99) l->hearts--;
        if (!e->retry && l->n < LQ_MAX && l->mode != LM_BLITZ) {
            Ex c = *e;
            c.retry = 1;
            l->q[l->n++] = c;
        }
    }
    if (e->kind == X_PICK && (e->sub == PK_MK2DE || e->sub == PK_DE2MK || e->sub == PK_TR)) word_srs(s, e->item, ok, first, today);
    else if (e->kind == X_TYPE) word_srs(s, e->item, ok, first, today);
    if (e->kind == X_PICK && (e->sub == PK_LSOUND || e->sub == PK_LFIND) && ok && first && s->lbox[e->item] < 250) s->lbox[e->item]++;
    return l->hearts > 0;
}

int les_next(Lesson *l)
{
    if (l->hearts <= 0) return 0;
    l->pos++;
    return l->pos < l->n;
}

void les_finish(Lesson *l, Save *s, int today, int hour, int score)
{
    int xp = 0, perfect, passed = l->hearts > 0;
    l->passed = passed;
    perfect = passed && l->errors == 0;
    l->done_perfect = perfect;
    if (l->mode == LM_UNIT) {
        int kind = lkind(l->unit, l->lesson);
        if (passed) {
            int is_test = kind == LK_TEST || (mk_units[l->unit].kind == UK_ALPHA && l->lesson == 3);
            xp = 5 + (l->firsttry > 20 ? 20 : l->firsttry) + (perfect ? 5 : 0) + (is_test ? 5 : 0);
            if (mk_units[l->unit].kind == UK_EXAM) xp += 25;
            s->les[l->unit] |= (unsigned char)(1 << l->lesson);
            if (perfect) s->les[l->unit] |= (unsigned char)(1 << (4 + l->lesson));
            s->c[C_LESSONS]++;
            if (perfect) s->c[C_PERFECT]++;
        } else xp = l->firsttry / 3;
    } else if (l->mode == LM_BLITZ) {
        xp = score / 2;
        s->c[C_BLITZ]++;
        if (score > s->blitz_best) s->blitz_best = score;
    } else xp = l->firsttry;
    l->xp = xp;
    if (l->correct > 0) activity(s, today, hour);
    s->day = today;
    add_xp_raw(s, xp);
    if (l->mode == LM_UNIT && passed) { quest_add(s, Q_LESSONS, 1); if (perfect) quest_add(s, Q_PERFECT, 1); }
    if (l->mode == LM_BLITZ) quest_add(s, Q_BLITZ, score);
    awards_check(s, today);
}

/* ---- tiles ------------------------------------------------------------------ */
int ex_tiles(const Ex *e, char tiles[][48], int max)
{
    unsigned r = (unsigned)e->opt[0] * 2654435761u + (unsigned)e->item * 97 + 13;
    int n = tokens(mk_sents[e->item].mk, tiles, max), u = unit_of_sent(e->item), extra = 0, tries, i, j;
    for (tries = 0; tries < 60 && extra < 2 && n < max && n < 12; tries++) {
        int si = mk_units[u].s1 > mk_units[u].s0 ? mk_units[u].s0 + (int)(rnd_next(&r) % (unsigned)(mk_units[u].s1 - mk_units[u].s0)) : 0;
        char tk[16][48];
        int nt, pick, dup = 0;
        if (si == e->item) continue;
        nt = tokens(mk_sents[si].mk, tk, 16);
        if (!nt) continue;
        pick = (int)(rnd_next(&r) % (unsigned)nt);
        for (i = 0; i < n; i++) if (!strcmp(tiles[i], tk[pick])) dup = 1;
        if (dup) continue;
        strcpy(tiles[n++], tk[pick]);
        extra++;
    }
    for (i = n - 1; i > 0; i--) {
        char t[48];
        j = (int)(rnd_next(&r) % (unsigned)(i + 1));
        if (i == j) continue;
        strcpy(t, tiles[i]); strcpy(tiles[i], tiles[j]); strcpy(tiles[j], t);
    }
    return n;
}

/* ================================================================== */
/* awards                                                              */
/* ================================================================== */
enum { AK_CNT, AK_STREAK, AK_XP, AK_KNOWN, AK_STRONG, AK_UNITS, AK_EXAM, AK_ALPHA1, AK_ALPHA, AK_LETTERS, AK_BLITZ };
static const struct { const char *name, *desc; int kind, arg, cnt; } AW[] = {
    { "Erster Schritt", "Schlie\xC3\x9F" "e deine erste Lektion ab.", AK_CNT, 1, C_LESSONS },
    { "Flei\xC3\x9Fig", "Schlie\xC3\x9F" "e 10 Lektionen ab.", AK_CNT, 10, C_LESSONS },
    { "Lernmaschine", "Schlie\xC3\x9F" "e 50 Lektionen ab.", AK_CNT, 50, C_LESSONS },
    { "Marathon", "Schlie\xC3\x9F" "e 150 Lektionen ab.", AK_CNT, 150, C_LESSONS },
    { "Fehlerfrei", "Eine Lektion ohne einen einzigen Fehler.", AK_CNT, 1, C_PERFECT },
    { "Perfektionist", "10 Lektionen ohne Fehler.", AK_CNT, 10, C_PERFECT },
    { "Auf Kurs", "3 Tage in Folge gelernt.", AK_STREAK, 3, 0 },
    { "Wochenserie", "7 Tage in Folge gelernt.", AK_STREAK, 7, 0 },
    { "Zwei Wochen", "14 Tage in Folge gelernt.", AK_STREAK, 14, 0 },
    { "Monatsserie", "30 Tage in Folge gelernt.", AK_STREAK, 30, 0 },
    { "Hundert Tage", "100 Tage in Folge gelernt.", AK_STREAK, 100, 0 },
    { "Erste W\xC3\xB6rter", "25 W\xC3\xB6rter gelernt.", AK_KNOWN, 25, 0 },
    { "Wortsammler", "100 W\xC3\xB6rter gelernt.", AK_KNOWN, 100, 0 },
    { "Wortschatz", "250 W\xC3\xB6rter gelernt.", AK_KNOWN, 250, 0 },
    { "Wortk\xC3\xBCnstler", "500 W\xC3\xB6rter gelernt.", AK_KNOWN, 500, 0 },
    { "Gut verankert", "100 W\xC3\xB6rter sicher im Ged\xC3\xA4" "chtnis (Stufe 3).", AK_STRONG, 100, 0 },
    { "Kyrillisch-Entdecker", "Die erste Azbuka-Einheit gemeistert.", AK_ALPHA1, 1, 0 },
    { "Azbuka-Meister", "Alle f\xC3\xBCnf Azbuka-Einheiten abgeschlossen.", AK_ALPHA, 1, 0 },
    { "Sch\xC3\xB6nschreiber", "Alle 31 Buchstaben von Hand geschrieben.", AK_LETTERS, 31, 0 },
    { "Tastenakrobat", "50 W\xC3\xB6rter auf der Tastatur getippt.", AK_CNT, 50, C_TYPED },
    { "Schreibwerkstatt", "100 Buchstaben von Hand geschrieben.", AK_CNT, 100, C_WRITTEN },
    { "Leseratte", "200 W\xC3\xB6rter oder Buchstaben richtig gelesen.", AK_CNT, 200, C_READ },
    { "Blitzmerker", "Blitzrunde mit mindestens 10 Punkten.", AK_BLITZ, 10, 0 },
    { "Blitzmeister", "Blitzrunde mit mindestens 25 Punkten.", AK_BLITZ, 25, 0 },
    { "Wiederholer", "100 W\xC3\xB6rter wiederholt.", AK_CNT, 100, C_REVIEWED },
    { "Tagesziel", "Das Tagesziel an 7 Tagen erreicht.", AK_CNT, 7, C_GOALS },
    { "Aufgabenheld", "10 Tagesaufgaben erledigt.", AK_CNT, 10, C_QUESTS },
    { "Rundum erledigt", "An 5 Tagen alle drei Tagesaufgaben erf\xC3\xBCllt.", AK_CNT, 5, C_DAYQUESTS },
    { "Zertifikat A1", "Abschlusstest A1 bestanden.", AK_EXAM, 0, 0 },
    { "Zertifikat A2", "Abschlusstest A2 bestanden.", AK_EXAM, 1, 0 },
    { "Zertifikat B1", "Abschlusstest B1 bestanden.", AK_EXAM, 2, 0 },
    { "Zertifikat B2", "Abschlusstest B2 bestanden.", AK_EXAM, 3, 0 },
    { "Nachteule", "Eine Lektion nach 22 Uhr gelernt.", AK_CNT, 1, C_NIGHT },
    { "Fr\xC3\xBChaufsteher", "Eine Lektion zwischen 4 und 7 Uhr gelernt.", AK_CNT, 1, C_EARLY },
    { "1000 XP", "1000 Erfahrungspunkte gesammelt.", AK_XP, 1000, 0 },
    { "5000 XP", "5000 Erfahrungspunkte gesammelt.", AK_XP, 5000, 0 },
    { "Blitzrunden-Fan", "10 Blitzrunden gespielt.", AK_CNT, 10, C_BLITZ },
};

int award_count(void) { return (int)(sizeof AW / sizeof AW[0]); }
const AwardInfo *award_info(int i) { static AwardInfo ai; ai.name = AW[i].name; ai.desc = AW[i].desc; return &ai; }

void award_progress(const Save *s, int i, int *cur, int *max)
{
    int u, v = 0, m = AW[i].arg;
    switch (AW[i].kind) {
      case AK_CNT: v = s->c[AW[i].cnt]; break;
      case AK_STREAK: v = s->best_streak; break;
      case AK_XP: v = s->xp; break;
      case AK_KNOWN: v = sv_words_known(s); break;
      case AK_STRONG: v = sv_words_strong(s); break;
      case AK_EXAM: v = level_exam_passed(s, AW[i].arg); m = 1; break;
      case AK_BLITZ: v = s->blitz_best; break;
      case AK_LETTERS: { int k; for (k = 0; k < MK_NLET; k++) if (s->lwrote[k]) v++; break; }
      case AK_ALPHA1:
        for (u = 0; u < mk_nunits; u++) if (mk_units[u].kind == UK_ALPHA) { v = unit_done(s, u) >= 3; break; }
        m = 1; break;
      case AK_ALPHA: {
        int tot = 0, ok = 0;
        for (u = 0; u < mk_nunits; u++) if (mk_units[u].kind == UK_ALPHA) { tot++; if (unit_done(s, u) >= 3) ok++; }
        v = tot && ok == tot; m = 1; break;
      }
    }
    if (cur) *cur = v > m ? m : v;
    if (max) *max = m;
}

int awards_check(Save *s, int today)
{
    int i, n = 0;
    for (i = 0; i < award_count() && i < MK_MAXAW; i++) {
        int c, m;
        if (s->aw[i]) continue;
        award_progress(s, i, &c, &m);
        if (c >= m && m > 0) {
            s->aw[i] = today > 0 ? today : 1;
            note_push("Neue Auszeichnung: %s", AW[i].name);
            n++;
        }
    }
    return n;
}
