/* Host test for the course data and the lesson logic. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "logic.h"
#include "recog.h"

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void check_data(void)
{
    int u, i;
    for (u = 0; u < mk_nunits; u++) {
        const Unit *x = &mk_units[u];
        if (x->kind == UK_EXAM) continue;
        if (x->kind == UK_NORMAL) {
            CHECK(x->w1 - x->w0 >= 12, "unit %s: only %d words", x->id, x->w1 - x->w0);
            CHECK(x->s1 - x->s0 >= 6, "unit %s: only %d sentences", x->id, x->s1 - x->s0);
            CHECK(x->g1 - x->g0 >= 3, "unit %s: only %d drills", x->id, x->g1 - x->g0);
            CHECK(x->note[0], "unit %s has no note", x->id);
        } else {
            int let[12];
            CHECK(unit_letters(u, let) >= 5, "alpha unit %s letters", x->id);
            CHECK(x->w1 - x->w0 >= 8, "alpha unit %s words", x->id);
        }
        for (i = x->s0; i < x->s1; i++) {
            char t[16][48];
            int n = tokens(mk_sents[i].mk, t, 16);
            CHECK(n >= 2 && n <= 11, "sentence '%s' has %d tokens", mk_sents[i].mk, n);
        }
    }
    for (i = 0; i < mk_ndrills; i++) {
        const Drill *d = &mk_drills[i];
        CHECK(strstr(d->txt, "___") != NULL, "drill %d without gap", i);
        CHECK(strcmp(d->ans, d->w1) && strcmp(d->ans, d->w2) && strcmp(d->w1, d->w2), "drill %d options equal", i);
    }
    for (i = 0; i < mk_nwords; i++) CHECK(mk_words[i].mk[0] && mk_words[i].de[0] && mk_words[i].tr[0], "word %d incomplete", i);
}

static void check_lesson(const Lesson *l, const char *what)
{
    int i, j;
    CHECK(l->n > 0 && l->n <= LQ_MAX, "%s: %d exercises", what, l->n);
    for (i = 0; i < l->n; i++) {
        const Ex *e = &l->q[i];
        if (e->kind == X_PICK) {
            CHECK(e->nopt >= 2 && e->nopt <= 4 && e->correct < e->nopt, "%s: bad pick %d", what, i);
            for (j = 0; j < e->nopt; j++) {
                int k;
                for (k = j + 1; k < e->nopt; k++) CHECK(e->opt[j] != e->opt[k], "%s: duplicate option in pick %d", what, i);
            }
            if (e->sub == PK_MK2DE || e->sub == PK_DE2MK || e->sub == PK_TR)
                CHECK(e->opt[e->correct] == e->item, "%s: correct option is not the item", what);
            if (e->sub == PK_DE2MK || e->sub == PK_MK2DE)
                for (j = 0; j < e->nopt; j++) {
                    int k;
                    for (k = j + 1; k < e->nopt; k++)
                        CHECK(strcmp(mk_words[e->opt[j]].de, mk_words[e->opt[k]].de), "%s: same German in options '%s'", what, mk_words[e->opt[j]].de);
                }
        } else if (e->kind == X_TILES) {
            char t[16][48];
            int n = ex_tiles(e, t, 16);
            CHECK(n >= 2 && n <= 14, "%s: %d tiles", what, n);
        } else if (e->kind == X_TYPE) {
            CHECK(word_typeable(e->item), "%s: word not typeable: %s", what, mk_words[e->item].mk);
        } else if (e->kind == X_CARD) {
            CHECK(e->ngrp >= 1 && e->ngrp <= 4, "%s: card group", what);
        }
    }
}

int main(void)
{
    static Save s;
    Lesson l;
    int u, k, seed, today = 25000, total_ex = 0, lessons = 0, guard = 0;
    char b[200];
    check_data();
    sv_init(&s, today);
    sv_roll(&s, today);
    CHECK(s.qtype[0] != s.qtype[1] && s.qtype[1] != s.qtype[2], "quests not distinct");
    /* typed answers */
    CHECK(type_match("Добар ден", "добар ден"), "type_match case");
    CHECK(type_match("како си", "како си?"), "type_match punctuation");
    CHECK(!type_match("како", "како си?"), "type_match false positive");
    /* every lesson of every unit builds and looks sane */
    for (u = 0; u < mk_nunits; u++)
        for (k = 0; k < unit_nlessons(u); k++)
            for (seed = 1; seed <= 12; seed++) {
                snprintf(b, sizeof b, "%s/%d seed %d", mk_units[u].id, k, seed);
                les_unit(&l, &s, u, k, 1, (unsigned)seed * 7919, today);
                check_lesson(&l, b);
                total_ex += l.n; lessons++;
            }
    printf("%d lessons built, %.1f exercises on average\n", lessons, total_ex / (double)lessons);
    /* a perfect learner walks through the whole course */
    while (guard++ < 400) {
        int lesson = 0, un = unit_next(&s, &lesson);
        if (un < 0) break;
        les_unit(&l, &s, un, lesson, 1, (unsigned)guard * 31 + 1, today);
        for (;;) {
            const Ex *e = les_cur(&l);
            if (e && e->kind != X_CARD) les_answer(&l, &s, 1, today);
            if (!les_next(&l)) break;
        }
        les_finish(&l, &s, today, 12, 0);
        CHECK(l.passed, "perfect lesson failed");
        if (guard % 20 == 0) { today++; sv_roll(&s, today); }
    }
    CHECK(unit_next(&s, NULL) < 0, "course not finished after %d lessons", guard);
    printf("course finished after %d lessons: xp=%d words known=%d strong=%d streak=%d\n", guard, s.xp, sv_words_known(&s), sv_words_strong(&s), s.best_streak);
    {   int i, got = 0;
        for (i = 0; i < award_count(); i++) if (s.aw[i]) got++;
        printf("awards %d / %d\n", got, award_count());
        for (i = 0; i < award_count(); i++) if (!s.aw[i]) { int c, m; award_progress(&s, i, &c, &m); printf("  open: %s (%d/%d)\n", award_info(i)->name, c, m); }
    }
    /* a failing learner loses hearts */
    les_unit(&l, &s, 1, 0, 1, 5, today);
    for (;;) {
        const Ex *e = les_cur(&l);
        if (e && e->kind != X_CARD) les_answer(&l, &s, 0, today);
        if (!les_next(&l)) break;
    }
    les_finish(&l, &s, today, 12, 0);
    CHECK(!l.passed && l.hearts <= 0, "failing lesson should end without hearts");
    /* practice modes */
    for (k = 1; k < LM_NPRACTICE; k++) {
        int ok = les_practice(&l, &s, k, 99, today);
        CHECK(ok, "practice mode %d empty", k);
        if (ok) check_lesson(&l, "practice");
    }
    /* save / load */
    CHECK(sv_save(&s, "/private/tmp/claude-501/-Volumes-home--Coding-Pocketbook-Verse-Pro/d42ede70-634a-4927-b2ce-59a5cb23d0eb/scratchpad/t.sav"), "save");
    { static Save t; CHECK(sv_load(&t, "/private/tmp/claude-501/-Volumes-home--Coding-Pocketbook-Verse-Pro/d42ede70-634a-4927-b2ce-59a5cb23d0eb/scratchpad/t.sav") && t.xp == s.xp, "load"); }
    /* streak rules */
    { static Save t; int d = 26000;
      sv_init(&t, d); sv_roll(&t, d);
      les_unit(&l, &t, 0, 0, 1, 3, d); l.pos = 1; les_answer(&l, &t, 1, d); les_finish(&l, &t, d, 10, 0);
      CHECK(t.streak == 1, "streak day 1");
      d++; sv_roll(&t, d); les_unit(&l, &t, 0, 0, 1, 3, d); l.pos = 1; les_answer(&l, &t, 1, d); les_finish(&l, &t, d, 10, 0);
      CHECK(t.streak == 2, "streak day 2");
      d += 3; sv_roll(&t, d);
      CHECK(t.streak == 0, "streak broken");
    }
    printf(fails ? "%d FAILURES\n" : "all checks passed\n", fails);
    return fails != 0;
}
