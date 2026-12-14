/* logic.h: progress, lessons, exercises, awards and daily quests (no UI, host-testable). */
#ifndef MK_LOGIC_H
#define MK_LOGIC_H

#include "data.h"

#define MK_MAXW 1600
#define MK_MAXU 64
#define MK_MAXAW 40
#define MK_SAVE_MAGIC 0x4D4B3031u

/* counters */
enum { C_LESSONS, C_PERFECT, C_CORRECT, C_WRONG, C_TYPED, C_WRITTEN, C_REVIEWED, C_GOALS, C_QUESTS,
       C_DAYQUESTS, C_READ, C_NIGHT, C_EARLY, C_BLITZ, C_N };
/* quest types */
enum { Q_XP, Q_LESSONS, Q_TYPED, Q_WRITTEN, Q_REVIEW, Q_PERFECT, Q_BLITZ, Q_READ, Q_NTYPES };

typedef struct {
    unsigned magic;
    int version, size;
    int xp, goal, day, day_xp, last_day, streak, best_streak, freezes, goal_hit;
    unsigned act;                        /* bit i: active i days ago (bit 0 = today) */
    unsigned char box[MK_MAXW];
    unsigned short due[MK_MAXW];         /* day number - 20000; 0 = never seen */
    unsigned char lbox[MK_NLET], lwrote[MK_NLET];
    unsigned char les[MK_MAXU];          /* bit 0..3 lesson done, bit 4..7 lesson without mistakes */
    int aw[MK_MAXAW];                    /* day the award was earned (0 = not earned) */
    int c[C_N];
    int qday;
    unsigned char qtype[3], qdone[3];
    short qtarget[3], qprog[3];
    int blitz_best, unlock_all;
    int set_translit, set_hearts, set_font;
    int started;                         /* day of the first lesson */
    int set_nodia;                       /* 1 = hide the Strumica dialect line (appended later; old saves read 0) */
} Save;

/* ---- save game ---------------------------------------------------- */
void sv_init(Save *s, int today);
int  sv_load(Save *s, const char *path);
int  sv_save(const Save *s, const char *path);
void sv_roll(Save *s, int today);                    /* new day: streak, quests, counters */

/* ---- notifications (shown by the UI) -------------------------------- */
int  note_pop(char *buf, int n);                     /* 1 if a message was returned */
void note_push(const char *fmt, ...);

/* ---- statistics --------------------------------------------------------- */
int  sv_words_known(const Save *s);                  /* box >= 1 */
int  sv_words_strong(const Save *s);                 /* box >= 3 */
int  sv_words_due(const Save *s, int today);
int  sv_streak_now(const Save *s, int today);        /* 0 if broken */
const char *sv_rank(int xp, int *next_xp, int *prev_xp);
int  sv_accuracy(const Save *s);                     /* percent */

/* ---- course structure --------------------------------------------------- */
int  unit_nlessons(int u);
const char *unit_lesson_name(int u, int l);          /* l = 0..nlessons-1 */
int  unit_done(const Save *s, int u);                /* number of finished lessons */
int  unit_gold(const Save *s, int u);                /* all lessons without mistakes */
int  unit_unlocked(const Save *s, int u);
int  unit_next(const Save *s, int *lesson);          /* recommended unit/lesson */
void level_progress(const Save *s, int lv, int *done, int *total);
int  level_exam_passed(const Save *s, int lv);
int  letter_index(const char *upper);                /* 0..30 or -1 */
int  unit_letters(int u, int *out);                  /* letter indices taught in unit u */

/* ---- exercises ------------------------------------------------------------ */
enum { X_CARD, X_PICK, X_TILES, X_TYPE, X_WRITE };
enum { PK_MK2DE, PK_DE2MK, PK_TR, PK_LSOUND, PK_LFIND, PK_SENT, PK_DRILL };
typedef struct {
    unsigned char kind, sub, nopt, correct, retry, lower, ngrp, rest;
    short item;
    short opt[4];
    short grp[4];
    unsigned char guide;
} Ex;

enum { LM_UNIT, LM_REVIEW, LM_BLITZ, LM_LETTERS, LM_READ, LM_TYPE };
#define LM_NPRACTICE 6
#define LQ_MAX 96
typedef struct {
    Ex q[LQ_MAX];
    int n, pos, mode, unit, lesson;
    int hearts, maxhearts, errors, correct, firsttry, answered;
    int xp, passed, done_perfect;
    int need_correct;
    unsigned rng;
} Lesson;

void les_unit(Lesson *l, const Save *s, int unit, int lesson, int hearts_on, unsigned seed, int today);
int  les_practice(Lesson *l, const Save *s, int mode, unsigned seed, int today);   /* 0 if not enough material */
/* the learner answered the current exercise; returns 1 if there are more exercises */
int  les_answer(Lesson *l, Save *s, int ok, int today);
int  les_next(Lesson *l);                                  /* advance; 0 when the lesson is over */
const Ex *les_cur(const Lesson *l);
/* end of lesson: xp, unit progress, awards. hour = local hour (0-23). */
void les_finish(Lesson *l, Save *s, int today, int hour, int score);
int  les_total(const Lesson *l);

/* tile helpers for X_TILES: shuffled tiles (sentence tokens + two decoys) */
int  tokens(const char *sentence, char out[][48], int max);
int  ex_tiles(const Ex *e, char tiles[][48], int max);
/* typed answers: compares case-insensitively and ignores punctuation */
int  type_match(const char *typed, const char *target);
int  word_typeable(int w);
int  unit_of_word(int w);
int  unit_of_sent(int s);
/* number of words/sentences of a whole level */
void level_range(int lv, int *w0, int *w1);

/* ---- awards ----------------------------------------------------------- */
typedef struct { const char *name, *desc; } AwardInfo;
int  award_count(void);
const AwardInfo *award_info(int i);
void award_progress(const Save *s, int i, int *cur, int *max);
int  awards_check(Save *s, int today);                    /* returns number of new awards (notes pushed) */

/* quests */
const char *quest_text(const Save *s, int i, char *buf, int n);

/* rng */
unsigned rnd_next(unsigned *st);

#endif
