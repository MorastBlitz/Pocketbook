# PocketBook Verse Pro – Spielesammlung und Mazedonisch-Lernapp

Eigene Spiele und eine Lern-App für den **PocketBook Verse Pro (PB634, Firmware 6.x, SDK B288)**, geschrieben in C
gegen das InkView-SDK. Alle Apps teilen sich dieselbe Bedienoberfläche (`common/ui.c`): Kopfzeile mit Titel,
Aktionen und **Menü**, dazu Dialoge, Schaltflächen und ein einheitliches Menü (App-Einträge, Neues Spiel,
Spielregeln, Statistik, Beenden). Die Oberfläche ist auf E-Ink ausgelegt: Schwarz-Weiß-Grau, große Touch-Flächen,
wenig Neuzeichnen.

> Die fertig gebauten `.app`-Dateien liegen unter **Releases**. Wer nur installieren will, braucht den Quellcode nicht.

## Inhalt

| App | Ordner | Beschreibung |
|---|---|---|
| Solitär | `solitaire/` | Klassisches Kartensolitär |
| Juwelen | `match3/` | Match-3 |
| Mahjong | `mahjong/` | Mahjong-Solitär |
| Denksport | `denksport/` | Rätselsammlung mit Generator (`gen.c`) |
| Mühle | `muehle/` | Mühle gegen Alpha-Beta-KI |
| Black Jack | `blackjack/` | Black Jack (Karten aus `common/cards.c`) |
| Sudoku | `sudoku/` | Klassisch und Diagonal |
| Landpartie | `landpartie/` | Eigenes Legespiel auf Sechseckfeldern |
| Mazedonisch lernen | `makedonisch/` | Duolingo-artiger Kurs, siehe unten |
| Gleitpfeile, Formsortierer, Flottenduell, Suchbild, Kartenduell, Kistenschieber, Minensucher, Musterreihe, Ringe lösen, Schiebepuzzle, Tangram, Zahlenschloss | `gleitpfeile/`, `formsortierer/`, `flotte/`, `suchbild/`, `kartenduell/`, `kisten/`, `minen/`, `muster/`, `ringe/`, `schiebepuzzle/`, `tangram/`, `zahlenschloss/` | Zwölf Denk- und Knobelspiele auf dem gemeinsamen Rahmen `common/app.c` (Speichern, Rückgängig, Statistik, Menü) |

Jede App hat ihre eigene Logik in `logic.c` bzw. `gen.c`, getrennt von der Oberfläche in `main.c`. Dadurch lässt sich
die Logik ohne Gerät auf dem Mac testen (`test_logic.c` pro App).

## Mazedonisch lernen

Ein Kurs für Anfänger ohne Vorkenntnisse (Nordmazedonien, Standardsprache) von **A1 bis B2** mit Wortschatz,
Kyrillisch-Schrift und Grammatik. Kerndaten: 49 Einheiten, 735 Wörter, 312 Sätze, 162 Lückenübungen.

**Lernpfad.** Fünf Azbuka-Einheiten (Alphabet) und danach Themeneinheiten pro Stufe. Jede Einheit hat vier Lektionen
(Wörter 1, Wörter 2, Sätze und Grammatik, Test), am Ende jeder Stufe steht ein Abschlusstest. Die Alphabet-Einheiten
haben Buchstaben, Schreiben, Wörter lesen und Test. Zu jeder Einheit gibt es Hinweise (Grammatik und Kultur).

**Übungsarten.** Karteikarten, Auswahlfragen (Mazedonisch → Deutsch, Deutsch → Mazedonisch, Lautschrift,
Buchstabenlaut, Buchstabe finden, Satz verstehen, Lückensatz), Wortkacheln, Tippen auf einer kyrillischen
Bildschirmtastatur und **Buchstaben mit dem Finger schreiben**. Die Handschrifterkennung (`recog.c`) vergleicht den
Strich mit hinterlegten Strichskeletten (`tools/mk_glyphs.py`) per Chamfer-Distanz.

**Lernlogik und Spielelemente.** Wiederholung nach Leitner-Kästen mit Fälligkeitsdaten, 5 Herzen (abschaltbar),
Erfahrungspunkte, Tagesziel, Serie mit Eisschutz, Ränge, drei Tagesaufgaben (Herausforderungen), 37
Auszeichnungen, Blitzrunde sowie die Bereiche Üben, Lesen, Tippen und Buchstaben.

**Strumica-Dialekt.** Zu Wörtern und Sätzen wird, wo bekannt, parallel die Form des Strumica-Dialekts angezeigt
(graue Zeile „Струмица: …“), im Menü abschaltbar. Die Formen entstehen **regelbasiert** aus den auf der
mazedonischen und englischen Wikipedia dokumentierten Merkmalen (он/она/оно/они, нии/вии, у/уф statt во, Artikel -о,
нејн). Das ist eine Näherung und deckt nur einen Teil der Einträge ab (rund 105 von etwa 1050). Eigene
Korrekturen stehen in `makedonisch/data/strumica.tsv` (Standardform, Tabulator, Strumica-Form) und haben Vorrang.
Sie sind nicht von Muttersprachlern geprüft.

**Kyrillische Schrift.** Standardmäßig wird die Gerätschrift benutzt. Optional lässt sich im Menü DejaVu Sans
umschalten. Dafür müssen `DejaVuSans.ttf` und `DejaVuSans-Bold.ttf` nach `/mnt/ext1/system/fonts/` auf dem Gerät
kopiert werden (`install-all.sh` erledigt das nicht automatisch; die Schriftdateien liegen nicht im Repository).

### Kursdaten erweitern

Der Kurs steht in `makedonisch/data/*.txt`; `tools/make_mk.py` erzeugt daraus `makedonisch/data.c` und
`glyphs.c` (Lautschrift entsteht automatisch).

```
@ id | A1 | Deutscher Titel | Македонски наслов [| alpha]   Einheit (Stufe A1–B2)
L: А Б В                                                     Buchstaben einer Alphabet-Einheit
N: Hinweistext                                               eine Zeile Grammatik/Kultur
W: македонски | Deutsch                                       Vokabel
S: Македонска реченица. | Deutscher Satz.                     Satz (höchstens 11 Wörter)
G: Реченица со ___ празно место. | richtig | falsch1 | falsch2 | Deutsche Übersetzung    Lückenübung
```

Danach `python3 tools/make_mk.py` ausführen, die Host-Tests laufen lassen und neu bauen.

## Bauen und Installieren

Voraussetzungen: macOS mit Docker (zum Beispiel Colima), das PocketBook-SDK **SDK_6.3.0 Release 6.8, SDK-B288**
im Docker-Volume `pbsdk` und das Image `pbdev` (`docker/Dockerfile`). Das SDK selbst liegt nicht im Repository.

```sh
colima start                      # falls Docker nicht läuft
docker build -t pbdev docker      # einmalig
./install-all.sh                  # baut alle Apps, erzeugt Icons und kopiert alles auf das Gerät
```

`install-all.sh` baut jede App im Container (`build.sh`), erzeugt die Symbole (`icons/make_icons.py`), kopiert
Apps und Symbole auf das eingehängte Gerät (`/Volumes/NO NAME`) und trägt sie über `icons/register.py` in
`system/config/desktop/view.json` ein (idempotent, mit einmaliger Sicherung `view.json.vor-eigenen-apps`).
Ohne angeschlossenes Gerät wird nur gebaut. Danach das Gerät auswerfen; die Spiele erscheinen unter
Anwendungen.

Hinweise:
- In `view.json` müssen die Pfade absolut sein (`/mnt/ext1/applications/...`), sonst starten die Apps nicht.
- Wenn Docker „Bad file descriptor“ meldet (veralteter SMB-Mount), hilft `colima restart`.
- Jede App schreibt ihren Start in `system/state/apps.log`.

### Nur die fertigen Apps installieren

Aus dem Release die `.app`-Dateien in den Ordner `applications/` des Geräts kopieren. Die Symbole liegen im
Release-Archiv unter `applications/icons/`; damit die Apps mit Symbol auf dem Startbildschirm erscheinen, braucht es
den Eintrag in `view.json` (`icons/register.py <Gerätepfad>`).

## Mac-Simulator

`sim/` enthält eine kleine InkView-Nachbildung, mit der sich jede App am Mac ohne Gerät ausführen lässt.
Sie liest Befehle von der Standardeingabe (`tap x y`, `drag x1 y1 x2 y2`, `down`/`move`/`up`, `key`, `menu id`,
`run`, `shot name`, `quit`) und schreibt Bildschirmfotos als PGM.

```sh
sim/build.sh makedonisch /pfad/zum/ausgabeordner
```

Benötigt FreeType (`pkg-config freetype2`).

## Tests

Die Logik jeder App lässt sich am Mac testen, ohne SDK:

```sh
cd makedonisch
cc -std=gnu99 -Wall -o /tmp/tl test_logic.c logic.c data.c && /tmp/tl      # „all checks passed“
cc -std=gnu99 -Wall -o /tmp/tr test_recog.c recog.c glyphs.c data.c && /tmp/tr
```

Die übrigen Apps haben jeweils eine `test_logic.c` (bei Denksport `test_gen.c`), die mit der `logic.c` der App
übersetzt wird.

## Aufbau des Repositorys

```
common/        gemeinsame Oberfläche (ui.c), App-Rahmen (app.c), Karten (cards.c), Grafiken (art.c)
<app>/         main.c (Oberfläche), logic.c (Spiellogik), test_logic.c (Host-Test)
makedonisch/   Lernapp: main.c, logic.c, recog.c, data/*.txt, generierte data.c und glyphs.c
tools/         make_mk.py (Kursdaten), mk_glyphs.py (Strichskelette), make_art.py (Grafiken), Tangram-Figuren
icons/         Symbole und Vorschaubilder, make_icons.py, register.py
sim/           Mac-Simulator
docker/        Dockerfile des Build-Images
build.sh, install-all.sh
```

## Lizenzen und Quellen

- Symbole für Kartenduell und Suchbild stammen von [game-icons.net](https://game-icons.net) (CC BY 3.0). Urheber und
  Details stehen in [CREDITS.md](CREDITS.md).
- Spielideen der zwölf Knobelspiele: Regelbeschreibungen von
  [PaperGames](https://github.com/YourChaosChris/PaperGames) (PolyForm Noncommercial 1.0.0); Code und Grafik sind neu
  erstellt.
- Die Dialektmerkmale für Strumica stammen aus der
  [mazedonischen](https://mk.wikipedia.org/wiki/Струмички_дијалект) und der
  [englischen](https://en.wikipedia.org/wiki/Strumica_dialect) Wikipedia.
- Für die Lernapp ist die DejaVu-Schrift optional und nicht Teil dieses Repositorys.

Der Quellcode dieses Repositorys steht unter der [MIT-Lizenz](LICENSE). Für die oben genannten Fremdanteile
(Symbole, Spielideen) gelten deren eigene Bedingungen.
