#ifndef LOGIC_H
#define LOGIC_H
#define NCARD 40
#define DECK 20
#define HAND 7
#define BOARD 6
enum { AB_NONE, AB_WARDEN, AB_RANGED, AB_THICK, AB_REGROW };
enum { SP_NONE, SP_HIT_ANY, SP_HIT_CREATURE, SP_HIT_ALL_FOE, SP_QUAKE, SP_HEAL, SP_BUFF, SP_DRAW, SP_BOUNCE };
typedef struct {
    const char *name;
    unsigned char cost, atk, life, ability, spell, amount, copies;
} Card;
extern const Card cards[NCARD];                   /* deck d owns cards d*10 .. d*10+9 */
extern const char *const deck_names[4];
extern const char *const ability_names[5];

typedef struct { unsigned char card, atk, life, max, ready; } Mon;
typedef struct {
    int life, power, deckid, ndeck, ndisc, nhand, nb;
    unsigned char deck[DECK], disc[DECK], hand[HAND];
    Mon b[BOARD];
} Side;
typedef struct { Side s[2]; int turn, starter, turns, winner; char log[4][100]; } Duel;

enum { A_END, A_PLAY, A_ATTACK };
/* targets: 0..5 enemy creature, 10..15 own creature, 20 enemy mage, -1 none */
#define T_MAGE 20
typedef struct { signed char type, a, t; } Act;

void cd_start(Duel *d, int deck0, int deck1);
int  cd_needs_target(int card);
int  cd_can_play(const Duel *d, int hand);
int  cd_target_ok(const Duel *d, Act a);
int  cd_actions(const Duel *d, Act *out);
void cd_apply(Duel *d, Act a, const char *who);   /* who: name for the log, NULL: no log */
Act  cd_ai(const Duel *d, int level);
#endif
