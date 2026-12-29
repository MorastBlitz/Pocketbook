# PocketBook games and Macedonian course

[![MIT license](https://img.shields.io/badge/license-MIT-blue)](LICENSE)

English · [Deutsch](README.de.md)

20 games and puzzles and a Macedonian course for the PocketBook Verse Pro e-reader, written in C for e-ink: black, white and grey,
large touch areas, few screen updates. **The apps are in German**; the course teaches Macedonian to German speakers.

<img src="docs/images/overview.png" width="100%" alt="Four apps side by side: the hexagon tile game Landpartie, a card duel with a wolf card selected, new Macedonian words with German translations, and a Mahjong pyramid">

<sub>Landpartie, Kartenduell, Mazedonisch lernen and Mahjong. All screenshots come from the Mac simulator, so the font differs from the one on the device.</sub>

**Tested only on a PocketBook Verse Pro** (PB634, firmware 6.x). The apps may run on other PocketBook models, but we have not tried it.

**Unofficial hobby project**, not affiliated with or endorsed by PocketBook.

## What you need

| | |
| --- | --- |
| **E-reader** | PocketBook Verse Pro (PB634) with firmware 6.x, the only model tested |
| **To install** | A computer and a USB cable. Python 3 if you want the apps with icons on the home screen. |
| **To build it yourself** | A Mac with Docker and the PocketBook SDK, see [Building](docs/building.md). Not needed for installing. |

## Installing

1. Download `PocketBook-Apps.zip` from the [latest release](../../releases/latest) and unpack it.
2. Connect the reader by USB and choose the mode for transferring files.
3. Copy the contents of the unpacked `applications` folder into the `applications` folder on the reader. You can also pick
   single `.app` files.
4. Optional, for icons on the home screen: open a terminal in the unpacked folder and run the script with the path to your
   reader. On a Mac that is usually:

   ```sh
   python3 register.py "/Volumes/NO NAME"
   ```

   The script expects all apps and icons to be installed. It adds them to `system/config/desktop/view.json` and first saves the
   original as `view.json.vor-eigenen-apps`.
5. Eject the reader. The games are now under applications.

To remove an app, delete its `.app` file. If you used the script, also copy the saved `view.json` back.

## What is included

| Game | What it is |
| --- | --- |
| **Solitär** | Klondike solitaire, drawing one or three cards |
| **Juwelen** | Match three gems, 100 levels |
| **Mahjong** | Mahjong solitaire with three layouts |
| **Denksport** | Eight kinds of puzzles for maths, logic, perception and memory, with daily training |
| **Mühle** | Nine men's morris against the computer, three levels |
| **Black Jack** | Against the bank, with doubling and splitting |
| **Sudoku** | Classic and diagonal, three levels |
| **Landpartie** | Build a landscape from hexagon tiles |
| **Gleitpfeile** | Send every arrow out of the field |
| **Formsortierer** | Sort shapes into tubes |
| **Flottenduell** | Sink the computer's fleet |
| **Suchbild** | Spot the differences or find objects, in twelve rooms |
| **Kartenduell** | Duel of two mages with cards, against the computer or for two players |
| **Kistenschieber** | Push boxes onto their targets |
| **Minensucher** | Minesweeper, almost always solvable without guessing |
| **Musterreihe** | Which symbol comes next? |
| **Ringe lösen** | Turn interlocked rings until they come apart |
| **Schiebepuzzle** | Sliding number puzzle, 3×3 to 5×5 |
| **Tangram** | Fill outlines with seven pieces, including 40 named pictures |
| **Zahlenschloss** | Work out the code from clues |

Rules and controls for each game, with screenshots: [The games](docs/games.md).

| Juwelen | Sudoku | Suchbild | Tangram |
| --- | --- | --- | --- |
| <img src="docs/images/match3.png" width="200" alt="Juwelen: a grid of diamonds, circles, triangles and squares in black, white and grey"> | <img src="docs/images/sudoku.png" width="200" alt="Sudoku grid with a number pad below"> | <img src="docs/images/suchbild.png" width="200" alt="Suchbild: two almost identical pictures of office objects, one above the other"> | <img src="docs/images/tangram.png" width="200" alt="Tangram: a half-filled outline and the remaining pieces below"> |

All games share the same header and menu, save by themselves and keep statistics. In versions built from the current source,
**Menü > Info** shows the address of this repository; release v1.0 does not have this entry yet.

## Mazedonisch lernen

A course from the alphabet to about level B2: 49 units, 735 words, 312 sentences and 162 gap exercises, with spaced repetition,
daily goals and a cyrillic keyboard. You also write the letters with your finger, and the app checks them. There is no sound; a
transliteration helps with pronunciation.

| New words | Writing letters | Practice |
| --- | --- | --- |
| <img src="docs/images/makedonisch-words.png" width="270" alt="Three new Macedonian words with transliteration and German translation, one with its Strumica dialect form"> | <img src="docs/images/makedonisch-write.png" width="270" alt="Writing field with a grey letter A to trace and numbered starting points"> | <img src="docs/images/makedonisch-practice.png" width="270" alt="Practice page with review, quick round, writing, reading, typing and the alphabet table"> |

Where known, the app also shows the form used in the Strumica dialect. These forms are derived by rules, are only an approximation
and **have not been checked by native speakers**. More about this and about adding your own words: [The Macedonian course](docs/macedonian.md).

## Documentation

| | |
| --- | --- |
| [The games](docs/games.md) | Rules, controls and menu entries |
| [The Macedonian course](docs/macedonian.md) | How learning works, dialect, font, extending the course |
| [Building](docs/building.md) | SDK, building, installing, simulator, tests, adding a game |

## How it works

Each app is one C program for InkView, PocketBook's own interface library. Rules and drawing are kept apart, so the rules can be
tested on a Mac without the reader.

| Folder | Contents |
| --- | --- |
| `common/` | Shared interface (`ui.c`), game framework (`app.c`), playing cards and pictures |
| `<game>/` | `main.c` (screen and input), usually `logic.c` (rules) and `test_logic.c` (test) |
| `makedonisch/` | The course, with its content in `data/*.txt` |
| `sim/` | Simulator that runs the apps on a Mac and takes screenshots |
| `icons/`, `tools/` | Icons, home screen entry and generators for course data and pictures |
| `docker/` | Build environment |

## Credits

- The symbols in Kartenduell and Suchbild come from [game-icons.net](https://game-icons.net) (CC BY 3.0). The artists are named in
  [CREDITS.md](CREDITS.md).
- The ideas for the twelve games from Gleitpfeile to Zahlenschloss come from the rule descriptions of
  [PaperGames](https://github.com/YourChaosChris/PaperGames) by Christopher Müller (PolyForm Noncommercial 1.0.0). Code and
  graphics are new.
- The features of the Strumica dialect come from the [Macedonian](https://mk.wikipedia.org/wiki/Струмички_дијалект) and
  [English](https://en.wikipedia.org/wiki/Strumica_dialect) Wikipedia.

## License

The code in this repository is under the [MIT License](LICENSE). The game-icons.net symbols keep their own license, also where they
appear in the screenshots. The PocketBook SDK is not included.
