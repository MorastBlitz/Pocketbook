#ifndef LOGIC_H
#define LOGIC_H
#define MAXCL 8
typedef struct {
    int len, ncl;
    unsigned char code[4], clue[MAXCL][4], hit[MAXCL], near[MAXCL];
} Lock;
void zs_generate(Lock *l, int level);
int  zs_count(const Lock *l, unsigned mask);      /* codes matching the clues in mask */
/* next conclusion from one or two clues; given[] remembers what was said. 0 if none */
int  zs_hint(const Lock *l, unsigned char *given, char *out, int size);
#endif
