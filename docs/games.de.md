# Die Spiele

[English](games.md) · Deutsch · [Zurück zur Übersicht](../README.de.md)

## Für alle Spiele

Oben stehen der Titel, bis zu zwei Knöpfe und **Menü**. Im Menü findest du immer:

| Eintrag | Wirkung |
| --- | --- |
| Neues Spiel | Beginnt neu. Viele Spiele haben darüber eigene Einträge für Schwierigkeit oder Variante. |
| Spielregeln | Die Regeln in Kurzform |
| Statistik | Gespielte und gewonnene Partien, Bestwerte |
| Info | Adresse dieses Repositorys (noch nicht im Release v1.0) |
| Beenden | Speichert und schließt das Spiel |

Beim Beenden wird gespeichert, beim nächsten Start geht es an derselben Stelle weiter. Spielstände liegen auf dem Reader unter
`system/state/`.

## Karten und Klassiker

| Solitär | Black Jack | Mahjong | Mühle |
| --- | --- | --- | --- |
| <img src="images/solitaire.png" width="200" alt="Solitär mit sieben Spalten und vier leeren Ablagestapeln"> | <img src="images/blackjack.png" width="200" alt="Black Jack mit Karten der Bank und des Spielers und den Knöpfen Karte, Halten, Verdoppeln, Teilen"> | <img src="images/mahjong.png" width="200" alt="Mahjong-Pyramide aus gestapelten Steinen"> | <img src="images/muehle.png" width="200" alt="Leeres Mühlebrett mit je neun Steinen am Rand"> |

**Solitär.** Lege alle Karten nach Farben von Ass bis König auf die vier Ablagestapel oben rechts. In den Spalten legst du
absteigend und abwechselnd rot und schwarz an, auf leere Spalten passt nur ein König. Karte antippen, dann das Ziel. Dieselbe Karte
zweimal antippen legt sie von selbst ab, „Auto“ legt alles ab, was passt. Pik und Kreuz sind ausgefüllt, Herz und Karo umrandet. Im
Menü wählst du, ob eine oder drei Karten gezogen werden.

**Black Jack.** Komm näher an 21 als die Bank, ohne darüber zu gehen. Zahlkarten zählen ihren Wert, Bilder 10, das Ass 1 oder 11.
Zur Wahl stehen Karte, Halten, Verdoppeln (genau eine weitere Karte) und Teilen (zwei gleichwertige Karten werden zwei Hände). Die
Bank zieht bis 17. Ein Gewinn zahlt 1:1, Black Jack 3:2. Gespielt wird mit sechs Decks und 1.000 Chips Startguthaben.

**Mahjong.** Entferne alle Steine paarweise. Ein Stein ist frei, wenn keiner auf ihm liegt und er links oder rechts nicht
eingeklemmt ist. Alle Blumen passen zueinander, ebenso alle Jahreszeiten. Es gibt drei Aufbauten: Pyramide (leicht), Festung (mittel)
und Schildkröte (schwer). Steckst du fest, hilft Menü > Restliche Steine mischen.

**Mühle.** Setzt abwechselnd neun Steine und zieht sie dann entlang der Linien. Drei eigene Steine in einer Linie sind eine Mühle: Du
nimmst einen gegnerischen Stein weg, aber keinen aus einer Mühle, solange es andere gibt. Mit drei Steinen darfst du springen. Wer
weniger als drei Steine hat oder nicht mehr ziehen kann, verliert. Der letzte Zug des Computers ist umrandet.

## Zahlen, Steine und Rätsel

| Sudoku | Juwelen | Landpartie | Denksport |
| --- | --- | --- | --- |
| <img src="images/sudoku.png" width="200" alt="Sudoku-Gitter mit Zifferntasten"> | <img src="images/match3.png" width="200" alt="Juwelen mit einem Feld aus Formen in Schwarz, Weiß und Grau"> | <img src="images/landpartie.png" width="200" alt="Landpartie mit einer Landschaft aus Sechseck-Plättchen"> | <img src="images/denksport.png" width="200" alt="Startseite von Denksport mit acht Rätselarten und Tagestraining"> |

**Sudoku.** Jede Ziffer von 1 bis 9 steht in jeder Zeile, jeder Spalte und jedem Block genau einmal, bei der Variante Diagonal auch auf
beiden Diagonalen. Feld antippen, dann die Ziffer. Mit „Notizen“ trägst du Kandidaten ein. Falsche Einträge werden durchgestrichen,
das lässt sich im Menü abschalten. Jedes Sudoku hat genau eine Lösung.

**Juwelen.** Tausche zwei benachbarte Steine durch Wischen oder Antippen, sodass drei oder mehr gleiche in einer Reihe liegen. Erreiche
die Punkte, bevor die Züge ausgehen. Vier in einer Reihe ergeben einen Streifenstein (räumt eine Zeile oder Spalte), eine L- oder
T-Form eine Bombe (räumt 3×3 Felder), fünf einen Sternstein (räumt alle Steine einer Sorte). Zwei Spezialsteine lassen sich
kombinieren. Es gibt 100 Level.

**Landpartie.** Lege Sechseck-Plättchen an deine Landschaft. Jede passende Kante bringt 10 Punkte, Flüsse und Schienen müssen
durchgehen. Passt ein Plättchen an mindestens drei Seiten perfekt, gibt es 20 Punkte und ein Plättchen extra. Eine Zahl auf Wald, Feld
oder Dorf ist eine Aufgabe: So groß soll das Gebiet werden. Gestricheltes Feld antippen, mit „Drehen“ ausrichten, mit „Legen“ ablegen.
Wischen verschiebt die Karte. Das Spiel endet, wenn der Stapel leer ist.

**Denksport.** Acht Rätselarten in drei Schwierigkeiten. Jede Runde bringt 0 bis 100 Punkte, je nach Tempo und Fehlern. Das
Tagestraining stellt täglich drei Rätsel aus verschiedenen Bereichen zusammen.

| Rätsel | Aufgabe |
| --- | --- |
| Zahlenmauer | Jeder Stein ist die Summe der beiden darunter. |
| Symbolrätsel | Jedes Symbol steht für eine Zahl. Punkt vor Strich. |
| Futoshiki | Jede Zahl einmal je Zeile und Spalte, die Zeichen < und > müssen stimmen. |
| Zahlenpfad | 1, 2, 3 … bilden einen Weg über benachbarte Felder. |
| Zahnräder | In welche Richtung dreht sich das Rad mit dem Fragezeichen? |
| Figurenreihen | Welche Figur kommt als Nächstes? |
| Figuren zählen | Wie viele Quadrate oder Dreiecke stecken in der Figur? |
| Bildgedächtnis | Bild einprägen, danach Fragen dazu beantworten. |

## Gegner und Taktik

| Flottenduell | Kartenduell | Minensucher | Kistenschieber |
| --- | --- | --- | --- |
| <img src="images/flotte.png" width="200" alt="Flottenduell mit dem gegnerischen Feld oben und der eigenen Flotte unten"> | <img src="images/kartenduell.png" width="200" alt="Kartenduell mit einer ausgewählten Wolfskarte und fünf Karten auf der Hand"> | <img src="images/minen.png" width="200" alt="Minensucher mit teilweise aufgedecktem Feld"> | <img src="images/kisten.png" width="200" alt="Kistenschieber mit drei Kisten, drei Zielen und Mauern"> |

**Flottenduell.** Jede Seite hat fünf Schiffe mit 5, 4, 3, 3 und 2 Feldern, die sich nicht berühren dürfen, auch nicht über Eck. Zum
Aufstellen ein Schiff antippen, dann das Feld für sein linkes oder oberes Ende; nochmal antippen dreht es. Danach schießt ihr
abwechselnd je einmal. Drei Stufen.

**Kartenduell.** Bringe das Leben des anderen Magiers auf 0. Jedes Deck hat 20 Karten. Zu Beginn deines Zuges bekommst du 3 Kraft
(höchstens 9) und ziehst eine Karte. Wer beginnt, startet mit 17 statt 20 Leben und 2 Kraft. Karte antippen, dann „Spielen“. Jede
Kreatur greift einmal je Zug an, auch gleich im ersten: erst die Kreatur antippen, dann das Ziel. Im Menü wählst du für beide Seiten
eines der Decks Wald, Feuer, Wasser und Stein oder den Zufall. Gespielt wird gegen den Computer in drei Stufen oder zu zweit.

| Fähigkeit | Wirkung |
| --- | --- |
| Wächter | Dein Magier nimmt 1 Schaden weniger. |
| Fernkampf | Kein Gegenschlag |
| Dickhaut | Jeder Treffer richtet 1 Schaden weniger an. |
| Nachwachsen | 2 Leben mehr am Ende des Zuges |

**Minensucher.** Decke alle Felder ohne Mine auf. Der erste Tipp ist immer sicher, und fast alle Felder gehen ohne Raten auf. Fahnen
setzt du durch langes Drücken oder mit „Fahne: an“. Tippst du eine Zahl an, neben der schon genug Fahnen stehen, werden die übrigen
Nachbarn aufgedeckt. Drei Größen: 9×9, 16×16 und 16×22. Dazu eine Tagesaufgabe.

**Kistenschieber.** Schiebe alle Kisten auf die Zielfelder. Es geht immer nur eine Kiste, Ziehen geht nicht. Ein Tipp auf ein
Nachbarfeld geht oder schiebt, ein Tipp weiter weg läuft dorthin, ohne etwas zu verschieben. „Tipp“ zeigt den ersten Schub eines
kürzesten Weges. Drei bis fünf Kisten, dazu eine Tagesaufgabe.

## Knobelspiele

| Formsortierer | Gleitpfeile | Ringe lösen | Schiebepuzzle |
| --- | --- | --- | --- |
| <img src="images/formsortierer.png" width="200" alt="Formsortierer mit vier gefüllten und zwei leeren Röhren"> | <img src="images/gleitpfeile.png" width="200" alt="Gleitpfeile mit sieben geknickten und geraden Pfeilen"> | <img src="images/ringe.png" width="200" alt="Drei ineinander verhakte Ringe mit Lücken"> | <img src="images/schiebepuzzle.png" width="200" alt="Schiebepuzzle mit 4×4 Feldern"> |

**Formsortierer.** Sortiere, bis jede Röhre leer ist oder nur eine Form enthält. Eine Röhre antippen hebt die obersten gleichen Steine
an, die zweite Röhre nimmt sie auf, wenn sie leer ist oder oben dieselbe Form liegt. Im Menü stellst du 4 bis 10 Steine je Röhre ein.

**Gleitpfeile.** Schicke alle Pfeile aus dem Feld. Ein Pfeil gleitet in Richtung seiner Spitze hinaus, wenn der Weg frei ist. Ab
„Schwer“ gleitet ein versperrter Pfeil bis zum Hindernis und kann dort andere blockieren. „Meister“ und „Großmeister“ zählen jeden
vergeblichen Tipp als Fehler.

**Ringe lösen.** Jeder Ring hat eine Lücke. Er ist frei, wenn die Lücke dort sitzt, wo der verhakte Ring oben liegt. Antippen nimmt
einen freien Ring heraus oder dreht ihn eine Vierteldrehung nach rechts, eingehakte Ringe drehen sich gegenläufig mit. Hängt ein Ring
noch an zwei oder mehr Nachbarn, kommt er nicht frei.

**Schiebepuzzle.** Ordne die Zahlen zeilenweise, die Lücke gehört nach unten rechts. Tippst du weiter entfernt in derselben Zeile oder
Spalte, rutschen alle Plättchen dazwischen mit. „Tipp“ markiert das nächste Plättchen. 3×3, 4×4 und 5×5.

| Tangram | Suchbild | Musterreihe | Zahlenschloss |
| --- | --- | --- | --- |
| <img src="images/tangram.png" width="200" alt="Tangram mit halb gefülltem Umriss"> | <img src="images/suchbild.png" width="200" alt="Suchbild mit zwei fast gleichen Bildern"> | <img src="images/muster.png" width="200" alt="Musterreihe mit sechs Zeichen und drei Antworten"> | <img src="images/zahlenschloss.png" width="200" alt="Zahlenschloss mit fünf Hinweisen und Zifferntasten"> |

**Tangram.** Fülle den Umriss mit allen sieben Teilen. Teil unten antippen, dann die Stelle im Umriss; es rastet ein, wo es ganz
hineinpasst. „Drehen“ dreht um 90°, „Spiegeln“ braucht nur das Parallelogramm. „Leicht“ zeigt die Lösung mit feinen Linien, „Figuren“
enthält 40 benannte Bilder.

**Suchbild.** Bei „Unterschiede“ tippst du die Stellen an, an denen sich die Bilder unterscheiden: Etwas fehlt, hat ein anderes Muster,
ist gespiegelt oder verschoben. Bei „Bildersuche“ findest du die oben gezeigten Dinge, mit gleichem Muster und gleicher Richtung. Den
Raum wählst du im Menü. Es gibt keine Zeitgrenze.

**Musterreihe.** In jeder Reihe wiederholt sich ein Muster. Tippe das Zeichen an, das auf den letzten Platz gehört. Ein Spiel hat sechs
Reihen. Bei „Schwer“ folgen Form und Füllung je einem eigenen Muster.

**Zahlenschloss.** Jeder Hinweis nennt, wie viele seiner Ziffern im Code vorkommen, am richtigen oder am falschen Platz. Keine Ziffer
kommt doppelt vor, raten musst du nie. Ziffern in den Hinweisen lassen sich als Notiz durchstreichen. „Tipp“ nennt eine Folgerung,
„Lösung“ zeigt den Code.
