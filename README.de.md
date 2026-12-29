# PocketBook-Spiele und Mazedonischkurs

[![MIT-Lizenz](https://img.shields.io/badge/Lizenz-MIT-blue)](LICENSE)

[English](README.md) · Deutsch

20 Spiele und Rätsel und ein Mazedonischkurs für den E-Reader PocketBook Verse Pro, geschrieben in C und gemacht für E-Ink:
Schwarz, Weiß und Grau, große Tippflächen, wenig Neuzeichnen.

<img src="docs/images/overview.png" width="100%" alt="Vier Apps nebeneinander: das Sechseck-Legespiel Landpartie, ein Kartenduell mit ausgewählter Wolfskarte, neue mazedonische Wörter mit Übersetzung und eine Mahjong-Pyramide">

<sub>Landpartie, Kartenduell, Mazedonisch lernen und Mahjong. Alle Bilder stammen aus dem Mac-Simulator, auf dem Gerät sieht die Schrift deshalb anders aus.</sub>

**Nur auf einem PocketBook Verse Pro getestet** (PB634, Firmware 6.x). Auf anderen PocketBook-Modellen laufen die Apps vielleicht auch, ausprobiert haben wir es nicht.

**Inoffizielles Hobbyprojekt**, ohne Verbindung zu PocketBook.

## Was du brauchst

| | |
| --- | --- |
| **E-Reader** | PocketBook Verse Pro (PB634) mit Firmware 6.x, das einzige getestete Modell |
| **Zum Installieren** | Einen Computer und ein USB-Kabel. Python 3, wenn die Apps mit Symbol auf dem Startbildschirm stehen sollen. |
| **Zum Selberbauen** | Einen Mac mit Docker und dem PocketBook-SDK, siehe [Bauen](docs/building.de.md). Zum Installieren nicht nötig. |

## Installieren

1. `PocketBook-Apps.zip` aus dem [neuesten Release](../../releases/latest) laden und entpacken.
2. Den Reader per USB anschließen und den Modus zur Dateiübertragung wählen.
3. Den Inhalt des entpackten Ordners `applications` in den Ordner `applications` auf dem Reader kopieren. Du kannst auch nur
   einzelne `.app`-Dateien nehmen.
4. Auf Wunsch, für Symbole auf dem Startbildschirm: ein Terminal im entpackten Ordner öffnen und das Skript mit dem Pfad zu
   deinem Reader starten. Auf dem Mac ist das meist:

   ```sh
   python3 register.py "/Volumes/NO NAME"
   ```

   Das Skript geht davon aus, dass alle Apps und Symbole kopiert sind. Es trägt sie in `system/config/desktop/view.json` ein und
   sichert vorher das Original als `view.json.vor-eigenen-apps`.
5. Den Reader auswerfen. Die Spiele stehen jetzt unter Anwendungen.

Zum Entfernen die `.app`-Datei löschen. Wer das Skript benutzt hat, kopiert außerdem die gesicherte `view.json` zurück.

## Was dabei ist

| Spiel | Worum es geht |
| --- | --- |
| **Solitär** | Klondike, wahlweise mit einer oder drei gezogenen Karten |
| **Juwelen** | Drei gleiche Steine in eine Reihe bringen, 100 Level |
| **Mahjong** | Mahjong-Solitär mit drei Aufbauten |
| **Denksport** | Acht Rätselarten für Mathe, Logik, Wahrnehmung und Gedächtnis, mit Tagestraining |
| **Mühle** | Gegen den Computer, drei Stufen |
| **Black Jack** | Gegen die Bank, mit Verdoppeln und Teilen |
| **Sudoku** | Klassisch und diagonal, drei Stufen |
| **Landpartie** | Eine Landschaft aus Sechseck-Plättchen legen |
| **Gleitpfeile** | Alle Pfeile aus dem Feld schicken |
| **Formsortierer** | Formen in Röhren sortieren |
| **Flottenduell** | Die Flotte des Computers versenken |
| **Suchbild** | Unterschiede oder Gegenstände finden, in zwölf Räumen |
| **Kartenduell** | Zwei Magier duellieren sich mit Karten, gegen den Computer oder zu zweit |
| **Kistenschieber** | Kisten auf ihre Zielfelder schieben |
| **Minensucher** | Minen finden, fast immer ohne Raten lösbar |
| **Musterreihe** | Welches Zeichen kommt als Nächstes? |
| **Ringe lösen** | Verhakte Ringe drehen, bis sie sich lösen |
| **Schiebepuzzle** | Zahlen ordnen, 3×3 bis 5×5 |
| **Tangram** | Umrisse mit sieben Teilen füllen, darunter 40 benannte Bilder |
| **Zahlenschloss** | Den Code aus Hinweisen erschließen |

Regeln und Bedienung jedes Spiels, mit Bildern: [Die Spiele](docs/games.de.md).

| Juwelen | Sudoku | Suchbild | Tangram |
| --- | --- | --- | --- |
| <img src="docs/images/match3.png" width="200" alt="Juwelen: ein Feld aus Rauten, Kreisen, Dreiecken und Quadraten in Schwarz, Weiß und Grau"> | <img src="docs/images/sudoku.png" width="200" alt="Sudoku-Gitter mit Zifferntasten darunter"> | <img src="docs/images/suchbild.png" width="200" alt="Suchbild: zwei fast gleiche Bilder mit Bürogegenständen übereinander"> | <img src="docs/images/tangram.png" width="200" alt="Tangram: ein halb gefüllter Umriss, darunter die übrigen Teile"> |

Alle Spiele haben dieselbe Kopfzeile und dasselbe Menü, speichern von selbst und führen eine Statistik. In Fassungen aus dem
aktuellen Quellcode zeigt **Menü > Info** die Adresse dieses Repositorys; im Release v1.0 fehlt der Eintrag noch.

## Mazedonisch lernen

Ein Kurs vom Alphabet bis etwa B2: 49 Einheiten, 735 Wörter, 312 Sätze und 162 Lückenübungen, mit Wiederholung in wachsenden
Abständen, Tageszielen und kyrillischer Tastatur. Die Buchstaben schreibst du auch mit dem Finger, und die App prüft sie. Ton gibt
es nicht; eine Lautschrift hilft bei der Aussprache.

| Neue Wörter | Buchstaben schreiben | Üben |
| --- | --- | --- |
| <img src="docs/images/makedonisch-words.png" width="270" alt="Drei neue mazedonische Wörter mit Lautschrift und Übersetzung, eines mit der Form aus dem Strumica-Dialekt"> | <img src="docs/images/makedonisch-write.png" width="270" alt="Schreibfeld mit grauem A zum Nachspuren und nummerierten Startpunkten"> | <img src="docs/images/makedonisch-practice.png" width="270" alt="Übungsseite mit Wiederholen, Blitzrunde, Schreiben, Lesen, Tippen und Alphabet-Tabelle"> |

Wo bekannt, zeigt die App auch die Form aus dem Strumica-Dialekt. Diese Formen sind nach Regeln gebildet, nur eine Näherung und
**nicht von Muttersprachlern geprüft**. Mehr dazu und zu eigenen Wörtern: [Der Mazedonischkurs](docs/macedonian.de.md).

## Dokumentation

| | |
| --- | --- |
| [Die Spiele](docs/games.de.md) | Regeln, Bedienung und Menüeinträge |
| [Der Mazedonischkurs](docs/macedonian.de.md) | Wie das Lernen abläuft, Dialekt, Schrift, Kurs erweitern |
| [Bauen](docs/building.de.md) | SDK, Bauen, Installieren, Simulator, Tests, eigenes Spiel ergänzen |

## Wie es funktioniert

Jede App ist ein C-Programm für InkView, die Oberflächenbibliothek von PocketBook. Regeln und Darstellung sind getrennt, deshalb
lassen sich die Regeln am Mac ohne Reader testen.

| Ordner | Inhalt |
| --- | --- |
| `common/` | Gemeinsame Oberfläche (`ui.c`), Spielrahmen (`app.c`), Spielkarten und Grafiken |
| `<spiel>/` | `main.c` (Anzeige und Eingabe), meist `logic.c` (Regeln) und `test_logic.c` (Test) |
| `makedonisch/` | Der Kurs, Inhalte in `data/*.txt` |
| `sim/` | Simulator, der die Apps am Mac ausführt und Bildschirmfotos macht |
| `icons/`, `tools/` | Symbole, Eintrag im Startbildschirm und Generatoren für Kursdaten und Grafiken |
| `docker/` | Build-Umgebung |

## Quellen

- Die Symbole in Kartenduell und Suchbild stammen von [game-icons.net](https://game-icons.net) (CC BY 3.0). Die Urheber stehen in
  [CREDITS.de.md](CREDITS.de.md).
- Die Ideen für die zwölf Spiele von Gleitpfeile bis Zahlenschloss stammen aus den Regelbeschreibungen von
  [PaperGames](https://github.com/YourChaosChris/PaperGames) von Christopher Müller (PolyForm Noncommercial 1.0.0). Code und Grafik
  sind neu.
- Die Merkmale des Strumica-Dialekts stammen aus der [mazedonischen](https://mk.wikipedia.org/wiki/Струмички_дијалект) und der
  [englischen](https://en.wikipedia.org/wiki/Strumica_dialect) Wikipedia.

## Lizenz

Der Code in diesem Repository steht unter der [MIT-Lizenz](LICENSE). Für die Symbole von game-icons.net gilt deren eigene Lizenz,
auch dort, wo sie auf den Bildern zu sehen sind. Das PocketBook-SDK ist nicht enthalten.
