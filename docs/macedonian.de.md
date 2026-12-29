# Der Mazedonischkurs

[English](macedonian.md) · Deutsch · [Zurück zur Übersicht](../README.de.md)

Für Deutschsprachige ohne Vorkenntnisse, Standardsprache Nordmazedoniens, vom Alphabet bis etwa B2.

| Neue Wörter | Buchstaben schreiben | Üben |
| --- | --- | --- |
| <img src="images/makedonisch-words.png" width="270" alt="Drei neue mazedonische Wörter mit Lautschrift und Übersetzung"> | <img src="images/makedonisch-write.png" width="270" alt="Schreibfeld mit grauem A zum Nachspuren"> | <img src="images/makedonisch-practice.png" width="270" alt="Übungsseite mit sechs Bereichen"> |

## Lernpfad

<img src="images/makedonisch.png" width="270" alt="Lernpfad mit Tagesziel, Serie und den ersten Einheiten, die meisten noch gesperrt">

Der Kurs beginnt mit fünf Einheiten zum Alphabet (Azbuka). Danach folgen Themen in den Stufen A1, A2, B1 und B2. Jede Einheit hat vier
Lektionen und Hinweise zu Grammatik und Kultur, jede Stufe endet mit einem Abschlusstest. Die nächste Einheit öffnet sich nach zwei
geschafften Lektionen. Im Menü lassen sich auch alle Einheiten auf einmal freischalten.

| Einheit | Lektionen |
| --- | --- |
| Alphabet | Buchstaben kennenlernen, Buchstaben schreiben, Wörter lesen, Test |
| Thema | Wörter 1, Wörter 2, Sätze und Grammatik, Test |

Zu den Übungen gehören Karteikarten, Auswahlfragen in beide Richtungen, Lückensätze, Sätze aus Wortkacheln, Tippen auf einer
kyrillischen Bildschirmtastatur und das Schreiben mit dem Finger. Ton gibt es nicht.

## Wiederholen, Herzen und Ziele

- **Wiederholung:** Richtig beantwortete Wörter kommen nach 1, 3, 7, 14 und 30 Tagen wieder. Nach einem Fehler sind sie sofort fällig
  und fallen zwei Stufen zurück.
- **Herzen:** Fünf je Lektion, jeder Fehler kostet eines. Ohne Herzen musst du die Lektion wiederholen. Abschaltbar im Menü.
- **Serie:** Wer jeden Tag lernt, verlängert sie. Alle sieben Tage gibt es einen Eisschutz, der einen verpassten Tag verzeiht.
- **Ziele:** Tagesziel von 10, 20, 30 oder 50 Punkten (XP), drei Tagesaufgaben und 37 Auszeichnungen.
- **Üben:** Wörter wiederholen, Blitzrunde (60 Sekunden), Buchstaben schreiben, Lesetraining, Wörter tippen und die
  Alphabet-Tabelle. Manche Bereiche öffnen sich erst, wenn du einige Wörter gelernt hast.

## Strumica-Dialekt

Wo bekannt, steht unter dem Wort eine graue Zeile „Струмица: …“ mit der Form aus dem Strumica-Dialekt. Das betrifft 101 von
1.047 Wörtern und Sätzen. Die Formen entstehen nach Regeln aus Merkmalen, die in der
[mazedonischen](https://mk.wikipedia.org/wiki/Струмички_дијалект) und
[englischen](https://en.wikipedia.org/wiki/Strumica_dialect) Wikipedia beschrieben sind, etwa он/она/оно/они, у oder уф statt во und der
Artikel -о. Das ist eine Näherung und **nicht von Muttersprachlern geprüft**.

Korrekturen stehen in `makedonisch/data/strumica.tsv`: Standardform, Tabulator, Strumica-Form. Sie haben Vorrang vor den Regeln. Im Menü
lässt sich die Anzeige abschalten.

## Kyrillische Schrift

Die App benutzt die Schrift des Readers. Wer lieber DejaVu Sans möchte, kopiert `DejaVuSans.ttf` und `DejaVuSans-Bold.ttf` nach
`system/fonts/` auf dem Reader. Danach erscheint im Menü der Eintrag „Kyrillische Schrift“. Die Schriftdateien sind nicht im
Repository; es gibt sie bei [DejaVu Fonts](https://dejavu-fonts.github.io/).

## Kurs erweitern

Die Inhalte stehen in `makedonisch/data/*.txt`, eine Angabe je Zeile:

```
@ id | A1 | Deutscher Titel | Македонски наслов [| alpha]
L: А Б В
N: Hinweistext
W: македонски | Deutsch
S: Македонска реченица. | Deutscher Satz.
G: Реченица со ___ празно место. | richtig | falsch1 | falsch2 | Deutsche Übersetzung
```

| Zeile | Bedeutung |
| --- | --- |
| `@` | Neue Einheit mit Stufe A1 bis B2; `alpha` kennzeichnet eine Alphabet-Einheit |
| `L:` | Buchstaben einer Alphabet-Einheit |
| `N:` | Eine Zeile Hinweis zu Grammatik oder Kultur |
| `W:` | Vokabel |
| `S:` | Satz, höchstens 11 Wörter |
| `G:` | Lückenübung |

Danach die Daten neu erzeugen, die [Tests](building.de.md#tests) laufen lassen und die App neu bauen. Lautschrift und Dialektformen
entstehen dabei automatisch.

```sh
python3 -I tools/make_mk.py
```

Die Handschrifterkennung in `recog.c` vergleicht den Strich mit den Vorlagen aus `tools/mk_glyphs.py`.
