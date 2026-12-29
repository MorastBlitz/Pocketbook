# The games

English · [Deutsch](games.de.md) · [Back to the overview](../README.md)

## For all games

The top bar shows the title, up to two buttons and **Menü** (menu). The menu always contains:

| Entry | What it does |
| --- | --- |
| Neues Spiel (new game) | Starts again. Many games list their own entries for difficulty or variant above it. |
| Spielregeln (rules) | The rules in short, in German |
| Statistik (statistics) | Games played and won, best results |
| Info | Address of this repository (not yet in release v1.0) |
| Beenden (quit) | Saves and closes the game |

Games are saved when you quit and continue at the same point next time. Saved games are on the reader in `system/state/`.

These German words appear in many games:

| German | English |
| --- | --- |
| Tipp | Hint |
| Rückgängig | Undo |
| Leicht, Mittel, Schwer | Easy, medium, hard |
| Tagesaufgabe | Puzzle of the day |
| Drehen, Spiegeln | Turn, mirror |
| Aufgeben | Give up |

## Cards and classics

| Solitär | Black Jack | Mahjong | Mühle |
| --- | --- | --- | --- |
| <img src="images/solitaire.png" width="200" alt="Solitaire with seven columns and four empty foundations"> | <img src="images/blackjack.png" width="200" alt="Black Jack with the cards of the bank and the player and four buttons"> | <img src="images/mahjong.png" width="200" alt="Mahjong pyramid of stacked tiles"> | <img src="images/muehle.png" width="200" alt="Empty nine men's morris board with nine pieces for each side"> |

**Solitär (solitaire).** Move all cards to the four foundations at the top right, by suit from ace to king. Build the columns downwards in
alternating red and black; only a king fits on an empty column. Tap a card, then its destination. Tapping the same card twice puts it
away by itself, "Auto" puts away everything that fits. Spades and clubs are filled, hearts and diamonds are outlined. B is the jack, D
the queen, K the king. The menu switches between drawing one and three cards.

**Black Jack.** Get closer to 21 than the bank without going over. Number cards count their value, face cards 10, the ace 1 or 11. The
buttons are Karte (hit), Halten (stand), Verdoppeln (double, exactly one more card) and Teilen (split two cards of equal value). The bank
draws to 17. A win pays 1:1, a black jack 3:2. You play with six decks and start with 1,000 chips.

**Mahjong.** Remove all tiles in pairs. A tile is free if nothing lies on it and its left or right side is open. All flowers match each
other, and so do all seasons. There are three layouts: Pyramide (easy), Festung (fortress, medium) and Schildkröte (turtle, hard). If you
are stuck, use Menü > Restliche Steine mischen to shuffle the remaining tiles.

**Mühle (nine men's morris).** Take turns placing nine pieces, then move them along the lines. Three of your own in a line form a mill:
you remove one of the opponent's pieces, but none from a mill while there are others. With three pieces left you may jump. Whoever has
fewer than three pieces or cannot move loses. The computer's last move is outlined.

## Numbers, tiles and puzzles

| Sudoku | Juwelen | Landpartie | Denksport |
| --- | --- | --- | --- |
| <img src="images/sudoku.png" width="200" alt="Sudoku grid with a number pad"> | <img src="images/match3.png" width="200" alt="Juwelen with a grid of shapes in black, white and grey"> | <img src="images/landpartie.png" width="200" alt="Landpartie with a landscape of hexagon tiles"> | <img src="images/denksport.png" width="200" alt="Start page of Denksport with eight kinds of puzzles and the daily training"> |

**Sudoku.** Each digit from 1 to 9 appears exactly once in every row, column and block, and in the diagonal variant also on both
diagonals. Tap a cell, then the digit. "Notizen" (notes) lets you enter candidates. Wrong entries are crossed out; you can turn this off
in the menu. Every sudoku has exactly one solution.

**Juwelen (jewels).** Swap two neighbouring gems by swiping or tapping so that three or more of a kind line up. Reach the score before you
run out of moves. Four in a line make a striped gem (clears a row or column), an L or T shape makes a bomb (clears 3×3 cells), five make a
star (clears all gems of one kind). Two special gems can be combined. There are 100 levels.

**Landpartie (a trip to the country).** Add hexagon tiles to your landscape. Every matching edge scores 10 points; rivers and railways must
continue. A tile that fits perfectly on at least three sides earns 20 points and an extra tile. A number on a forest, field or village
is a task: the area should grow to that size. Tap a dashed cell, turn the tile with "Drehen" and place it with "Legen". Swipe to move the
map. The game ends when the stack is empty.

**Denksport (brain training).** Eight kinds of puzzles in three difficulties. Each round scores 0 to 100 points, depending on speed and
mistakes. The daily training picks three puzzles from different areas every day.

| Puzzle | Task |
| --- | --- |
| Zahlenmauer | Every brick is the sum of the two below it. |
| Symbolrätsel | Every symbol stands for a number. Multiplication comes before addition. |
| Futoshiki | Each number once per row and column, and the < and > signs must be right. |
| Zahlenpfad | 1, 2, 3 … form a path through neighbouring cells. |
| Zahnräder | Which way does the gear with the question mark turn? |
| Figurenreihen | Which figure comes next? |
| Figuren zählen | How many squares or triangles are in the figure? |
| Bildgedächtnis | Memorise a picture, then answer questions about it. |

## Opponents and tactics

| Flottenduell | Kartenduell | Minensucher | Kistenschieber |
| --- | --- | --- | --- |
| <img src="images/flotte.png" width="200" alt="Flottenduell with the enemy grid at the top and your own fleet below"> | <img src="images/kartenduell.png" width="200" alt="Kartenduell with a wolf card selected and five cards in hand"> | <img src="images/minen.png" width="200" alt="Minesweeper with a partly uncovered field"> | <img src="images/kisten.png" width="200" alt="Kistenschieber with three boxes, three targets and walls"> |

**Flottenduell (battleships).** Each side has five ships of 5, 4, 3, 3 and 2 cells, which may not touch, not even at the corners. To place
one, tap the ship and then the cell for its left or top end; tap again to turn it. Then you take turns with one shot each. Three
levels.

**Kartenduell (card duel).** Bring the other mage's life down to 0. Each deck has 20 cards. At the start of your turn you get 3 power (9 at
most) and draw a card. Whoever begins has 17 life instead of 20 and 2 power. Tap a card, then "Spielen" (play). Every creature attacks
once per turn, even in its first: tap the creature, then the target. In the menu you choose a deck for each side: Wald (forest), Feuer
(fire), Wasser (water), Stein (stone) or random. Play against the computer in three levels or with two players.

| Ability | Effect |
| --- | --- |
| Wächter (guard) | Your mage takes 1 less damage. |
| Fernkampf (ranged) | No counterattack |
| Dickhaut (thick skin) | Every hit does 1 less damage. |
| Nachwachsen (regrow) | 2 more life at the end of the turn |

**Minensucher (minesweeper).** Uncover all cells without a mine. The first tap is always safe, and almost all fields can be solved without
guessing. Set flags with a long press or by switching to "Fahne: an" (flag: on). Tapping a number that already has enough flags uncovers
its other neighbours. Three sizes: 9×9, 16×16 and 16×22, plus a puzzle of the day.

**Kistenschieber (box pusher).** Push all boxes onto the targets. You can only push one box at a time, and you cannot pull. Tapping a
neighbouring cell walks or pushes; tapping further away walks there without pushing anything. The hint shows the first push of a shortest
solution. Three to five boxes, plus a puzzle of the day.

## Brain teasers

| Formsortierer | Gleitpfeile | Ringe lösen | Schiebepuzzle |
| --- | --- | --- | --- |
| <img src="images/formsortierer.png" width="200" alt="Formsortierer with four filled and two empty tubes"> | <img src="images/gleitpfeile.png" width="200" alt="Gleitpfeile with seven bent and straight arrows"> | <img src="images/ringe.png" width="200" alt="Three interlocked rings with gaps"> | <img src="images/schiebepuzzle.png" width="200" alt="Sliding puzzle with 4×4 cells"> |

**Formsortierer (shape sorter).** Sort until every tube is empty or holds only one shape. Tapping a tube lifts the matching pieces on top;
the second tube takes them if it is empty or has the same shape on top. In the menu you set 4 to 10 pieces per tube.

**Gleitpfeile (sliding arrows).** Send all arrows out of the field. An arrow slides out in the direction of its tip if the way is clear.
From "Schwer" on, a blocked arrow slides up to the obstacle and may block others there. "Meister" and "Großmeister" (master, grandmaster)
count every wasted tap as a mistake.

**Ringe lösen (free the rings).** Every ring has a gap. A ring is free when its gap is where the ring hooked into it lies on top. Tapping
takes out a free ring or turns it a quarter to the right; rings hooked into it turn the other way. A ring still linked to two or
more others cannot come free.

**Schiebepuzzle (sliding puzzle).** Put the numbers in order row by row, with the gap at the bottom right. Tapping further away in the same
row or column moves all tiles in between. The hint marks the next tile. 3×3, 4×4 and 5×5.

| Tangram | Suchbild | Musterreihe | Zahlenschloss |
| --- | --- | --- | --- |
| <img src="images/tangram.png" width="200" alt="Tangram with a half-filled outline"> | <img src="images/suchbild.png" width="200" alt="Suchbild with two almost identical pictures"> | <img src="images/muster.png" width="200" alt="Musterreihe with six symbols and three answers"> | <img src="images/zahlenschloss.png" width="200" alt="Zahlenschloss with five clues and a number pad"> |

**Tangram.** Fill the outline with all seven pieces. Tap a piece, then the place in the outline; it snaps in where it fits completely.
"Drehen" turns it by 90°; only the parallelogram needs "Spiegeln". "Leicht" shows the solution with thin lines, "Figuren" has 40 named
pictures.

**Suchbild (picture search).** In "Unterschiede" (differences) you tap the places where the pictures differ: something is missing, has
another pattern, is mirrored or has moved. In "Bildersuche" (object search) you find the things shown at the top, with the same pattern
and facing the same way. Choose the room in the menu. There is no time limit.

**Musterreihe (pattern row).** A pattern repeats in every row. Tap the symbol that belongs in the last place. A game has six rows. In
"Schwer", shape and filling each follow their own pattern.

**Zahlenschloss (combination lock).** Each clue says how many of its digits are in the code, in the right or in the wrong place. No digit
appears twice, and you never have to guess. You can cross out digits in the clues as a note. The hint gives you one conclusion, "Lösung"
shows the code.
