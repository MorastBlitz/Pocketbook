# The Macedonian course

English · [Deutsch](macedonian.de.md) · [Back to the overview](../README.md)

For **German speakers** without previous knowledge: standard Macedonian from the alphabet to about level B2. All explanations and
translations in the app are in German.

| New words | Writing letters | Practice |
| --- | --- | --- |
| <img src="images/makedonisch-words.png" width="270" alt="Three new Macedonian words with transliteration and German translation"> | <img src="images/makedonisch-write.png" width="270" alt="Writing field with a grey letter A to trace"> | <img src="images/makedonisch-practice.png" width="270" alt="Practice page with six areas"> |

## Learning path

<img src="images/makedonisch.png" width="270" alt="Learning path with daily goal, streak and the first units, most of them still locked">

The course starts with five units on the alphabet (azbuka), followed by topics in the levels A1, A2, B1 and B2. Each unit has four
lessons and notes on grammar and culture, and each level ends with a final test. The next unit opens after two completed lessons. You can
also unlock all units at once in the menu.

| Unit | Lessons |
| --- | --- |
| Alphabet | Getting to know the letters, writing letters, reading words, test |
| Topic | Words 1, words 2, sentences and grammar, test |

Exercises include flash cards, multiple choice in both directions, gap sentences, building sentences from word tiles, typing on a cyrillic
on-screen keyboard and writing with your finger. There is no sound.

## Review, hearts and goals

- **Review:** words you answer correctly come back after 1, 3, 7, 14 and 30 days. After a mistake they are due at once and drop two steps.
- **Hearts:** five per lesson, and every mistake costs one. Without hearts you have to repeat the lesson. Can be turned off in the menu.
- **Streak:** grows when you learn every day. Every seven days you earn a freeze that forgives one missed day.
- **Goals:** a daily goal of 10, 20, 30 or 50 points (XP), three daily tasks and 37 awards.
- **Practice:** review words, quick round (60 seconds), write letters, reading, typing and the alphabet table. Some areas open only after
  you have learned a few words.

## Strumica dialect

Where known, a grey line "Струмица: …" below the word shows the form used in the Strumica dialect. This covers 101 of 1,047 words and
sentences. The forms are derived by rules from features described in the
[Macedonian](https://mk.wikipedia.org/wiki/Струмички_дијалект) and [English](https://en.wikipedia.org/wiki/Strumica_dialect) Wikipedia, such
as он/она/оно/они, у or уф instead of во, and the article -о. This is an approximation and **has not been checked by native speakers**.

Corrections go into `makedonisch/data/strumica.tsv`: standard form, tab, Strumica form. They take precedence over the rules. The line can be
turned off in the menu.

## Cyrillic font

The app uses the reader's own font. If you prefer DejaVu Sans, copy `DejaVuSans.ttf` and `DejaVuSans-Bold.ttf` to `system/fonts/` on the
reader. The menu then shows the entry "Kyrillische Schrift". The font files are not in this repository; get them from
[DejaVu Fonts](https://dejavu-fonts.github.io/).

## Extending the course

The content is in `makedonisch/data/*.txt`, one item per line:

```
@ id | A1 | German title | Македонски наслов [| alpha]
L: А Б В
N: note
W: македонски | German
S: Македонска реченица. | German sentence.
G: Реченица со ___ празно место. | right | wrong1 | wrong2 | German translation
```

| Line | Meaning |
| --- | --- |
| `@` | New unit with a level from A1 to B2; `alpha` marks an alphabet unit |
| `L:` | Letters of an alphabet unit |
| `N:` | One line of notes on grammar or culture |
| `W:` | Word |
| `S:` | Sentence, 11 words at most |
| `G:` | Gap exercise |

Then generate the data again, run the [tests](building.md#tests) and rebuild the app. Transliteration and dialect forms are created
automatically.

```sh
python3 -I tools/make_mk.py
```

The handwriting recognition in `recog.c` compares your strokes with the templates from `tools/mk_glyphs.py`.
