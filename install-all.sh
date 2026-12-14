#!/bin/sh
# Build all games, copy them with icons to the PocketBook and register them on the desktop.
set -e
cd "$(dirname "$0")"
DEV="/Volumes/NO NAME"
CC="arm-obreey-linux-gnueabi-gcc -O2 -std=gnu99 -Wall -I../common"
ST="arm-obreey-linux-gnueabi-strip"
UI="../common/ui.c"
PUZZLES="gleitpfeile:Gleitpfeile formsortierer:Formsortierer flotte:Flottenduell suchbild:Suchbild kartenduell:Kartenduell kisten:Kistenschieber minen:Minensucher muster:Musterreihe ringe:Ringe schiebepuzzle:Schiebepuzzle tangram:Tangram zahlenschloss:Zahlenschloss"
./build.sh "set -e
cd /src/solitaire  && $CC -o Solitaer.app   main.c logic.c $UI -linkview -lm && $ST Solitaer.app
cd /src/match3     && $CC -o Juwelen.app    main.c logic.c $UI -linkview -lm && $ST Juwelen.app
cd /src/mahjong    && $CC -o Mahjong.app    main.c logic.c $UI -linkview -lm && $ST Mahjong.app
cd /src/denksport  && $CC -o Denksport.app  main.c gen.c   $UI -linkview -lm && $ST Denksport.app
cd /src/muehle     && $CC -o Muehle.app     main.c logic.c $UI -linkview -lm && $ST Muehle.app
cd /src/blackjack  && $CC -o BlackJack.app  main.c logic.c $UI ../common/cards.c -linkview -lm && $ST BlackJack.app
cd /src/sudoku     && $CC -o Sudoku.app     main.c logic.c $UI -linkview -lm && $ST Sudoku.app
cd /src/landpartie && $CC -o Landpartie.app main.c logic.c $UI -linkview -lm && $ST Landpartie.app
cd /src/makedonisch && $CC -o Makedonisch.app main.c logic.c recog.c data.c glyphs.c $UI -linkview -lm && $ST Makedonisch.app
for g in gleitpfeile:Gleitpfeile formsortierer:Formsortierer flotte:Flottenduell suchbild:Suchbild kartenduell:Kartenduell kisten:Kistenschieber minen:Minensucher muster:Musterreihe ringe:Ringe schiebepuzzle:Schiebepuzzle tangram:Tangram zahlenschloss:Zahlenschloss; do d=\${g%:*}; n=\${g#*:}; cd /src/\$d
    $CC -o \$n.app \$(ls *.c | grep -v '^test_') $UI ../common/app.c ../common/art.c -linkview -lm && $ST \$n.app
done"
[ -d "$DEV" ] || { python3 -I icons/make_icons.py; echo "Gebaut. PocketBook ist nicht angeschlossen - nichts kopiert."; exit 0; }
python3 -I icons/make_icons.py
mkdir -p "$DEV/applications/icons"
cp solitaire/Solitaer.app match3/Juwelen.app mahjong/Mahjong.app denksport/Denksport.app \
   muehle/Muehle.app blackjack/BlackJack.app sudoku/Sudoku.app landpartie/Landpartie.app makedonisch/Makedonisch.app "$DEV/applications/"
for g in $PUZZLES; do cp "${g%:*}/${g#*:}.app" "$DEV/applications/"; done
for n in solitaer juwelen mahjong denksport muehle blackjack sudoku landpartie \
    gleitpfeile formsortierer flotte suchbild kartenduell kisten minen muster ringe schiebepuzzle tangram zahlenschloss makedonisch; do
    cp "icons/$n.bmp" "icons/${n}_f.bmp" "$DEV/applications/icons/"
done
python3 -I icons/register.py "$DEV"
find "$DEV/applications" "$DEV/system/config/desktop" -name '._*' -delete
sync
echo "Fertig. Ger\xC3\xA4t auswerfen; die Spiele stehen unter Anwendungen > Spiele."
