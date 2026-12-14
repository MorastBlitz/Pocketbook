#ifndef CARDS_H
#define CARDS_H

void card_draw(int x, int y, int w, int h, int card, int faceup, int selected);
void card_suit(int suit, int cx, int cy, int s, int bg);
void card_suit_shape(int suit, int cx, int cy, int s, int c);
const char *card_rank_str(int rank);

#endif
