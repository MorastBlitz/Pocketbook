#ifndef LOGIC_H
#define LOGIC_H
#define FN 10
#define FC 100
#define NSHIP 5
extern const int ship_len[NSHIP];
extern const char *const ship_name[NSHIP];
typedef struct { signed char x, y, vert; } Ship;
typedef struct { Ship s[NSHIP]; unsigned char shot[FC]; } Fleet;   /* shot: fired at this fleet */
int  fl_ship_at(const Fleet *f, int c);
int  fl_fits(const Fleet *f, int i, Ship s);      /* inside and not touching the others (x < 0: unplaced) */
void fl_random(Fleet *f);
int  fl_sunk(const Fleet *f, int i);
int  fl_lost(const Fleet *f);
/* 0 water, 1 hit, 2 sunk (surrounding water is marked as fired at) */
int  fl_shoot(Fleet *f, int c);
/* where to fire next; uses only what the shooter can see. level 0..2 */
int  fl_target(const Fleet *f, int level);
#endif
