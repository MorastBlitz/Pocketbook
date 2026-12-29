# Bauen, Testen, Erweitern

[English](building.md) · Deutsch · [Zurück zur Übersicht](../README.de.md)

Zum bloßen Installieren brauchst du das alles nicht, siehe [Installieren](../README.de.md#installieren).

## Voraussetzungen

- macOS mit Docker, zum Beispiel über [Colima](https://github.com/abiosoft/colima)
- Python 3 mit Pillow (zeichnet die App-Symbole)
- Das [PocketBook-SDK](https://github.com/pocketbook/SDK_6.3.0/releases/tag/6.8), Datei `SDK-B288-6.8.7z` (1,3 GB)

## Einmalig einrichten

Der Compiler läuft in einem Container, das SDK liegt im Docker-Volume `pbsdk`.

1. Docker starten und das Image bauen:

   ```sh
   colima start
   docker build -t pbdev docker
   ```

2. Im Ordner mit dem heruntergeladenen SDK das Archiv in das Volume entpacken:

   ```sh
   docker run --rm --platform linux/amd64 -v pbsdk:/opt -v "$PWD:/in" pbdev 7zz x -y -o/opt /in/SDK-B288-6.8.7z
   ```

## Bauen und installieren

```sh
./install-all.sh
```

Das Skript baut alle Apps und zeichnet die Symbole. Ist der Reader unter `/Volumes/NO NAME` eingehängt, kopiert es beides dorthin und
trägt die Apps über `icons/register.py` in `system/config/desktop/view.json` ein. Vor der ersten Änderung sichert es die Datei als
`view.json.vor-eigenen-apps`. Danach den Reader auswerfen. Ohne Reader wird nur gebaut.

Einen einzelnen Befehl im Container führt `build.sh` aus, der Projektordner liegt dort unter `/src`:

```sh
./build.sh "cd kisten && arm-obreey-linux-gnueabi-gcc -O2 -std=gnu99 -I../common -o Kistenschieber.app main.c logic.c ../common/ui.c ../common/app.c ../common/art.c -linkview -lm"
```

### Wenn etwas nicht klappt

| Problem | Abhilfe |
| --- | --- |
| `can't cd to /src/…` | Colima sieht den Projektordner nicht. Seinen Pfad in `~/.colima/default/colima.yaml` unter `mounts` eintragen, dann `colima restart`. Das ist auch nach einem Umzug des Ordners nötig. |
| `Bad file descriptor` | Die Verbindung zu einem Netzlaufwerk ist veraltet: `colima restart` |
| App startet nicht vom Startbildschirm | In `view.json` müssen die Pfade absolut sein: `/mnt/ext1/applications/…` |
| App startet gar nicht | Jede App schreibt ihren Start in `system/state/apps.log` auf dem Reader. |

## Mac-Simulator

`sim/` bildet den benötigten Teil von InkView nach und führt jede App am Mac aus, ohne Reader und ohne Docker. Nötig sind die
Xcode-Befehlszeilenwerkzeuge und FreeType (`brew install freetype pkg-config`).

```sh
mkdir -p /tmp/sim
sim/build.sh kisten /tmp/sim
printf 'tap 700 40\nshot /tmp/sim/kisten.pgm\nquit\n' | /tmp/sim/kisten
```

Der Bildschirm hat 1072 × 1448 Punkte. Befehle kommen zeilenweise über die Standardeingabe:

| Befehl | Wirkung |
| --- | --- |
| `tap X Y`, `long X Y` | Tippen, lange drücken |
| `drag X1 Y1 X2 Y2 [N]` | Wischen in N Schritten |
| `down X Y`, `move X Y`, `up X Y` | Einzelne Berührungsereignisse |
| `key N` | Taste (Nummern in `sim/inkview.h`) |
| `menu ID` | Menü öffnen, Einträge auflisten und einen auswählen |
| `run` | Laufende Timer ausführen, zum Beispiel den Zug des Computers |
| `shot DATEI` | Bildschirmfoto als PGM |
| `time` | Zeit seit dem letzten `time` |
| `quit` | Beenden |

Dialoge und Menüs erscheinen als Text im Terminal, nicht im Bild.

## Tests

Die Regeln lassen sich am Mac prüfen, ohne SDK:

```sh
cd kisten
cc -O2 -std=gnu99 -I../common -I../sim -o /tmp/t test_logic.c logic.c -lm && /tmp/t
```

Das gilt für alle Ordner mit `test_logic.c`. Zwei Apps weichen ab:

| App | Dateien |
| --- | --- |
| `denksport` | `test_gen.c gen.c` |
| `makedonisch` | `test_logic.c logic.c data.c` und `test_recog.c recog.c glyphs.c data.c` |

`muster` und `suchbild` haben keine eigenen Tests.

## Ein Spiel ergänzen

`common/app.c` übernimmt Speichern, Rückgängig, Statistik und Menü. Ein neues Spiel füllt nur die Struktur `AppDef` aus
`common/app.h` und ruft `app_run()` auf. Ein kurzes Vorbild ist `schiebepuzzle/`.

1. Ordner mit `main.c`, `logic.c` und `test_logic.c` anlegen.
2. In `install-all.sh` eintragen: in der Liste `PUZZLES`, in der Bauschleife und in der Liste der Symbole.
3. In `icons/make_icons.py` ein Symbol zeichnen und das Spiel in `icons/register.py` eintragen.

Der Menüeintrag „Info“ kommt aus `common/ui.c` und ist automatisch dabei. Die Adresse steht als `UI_REPO_URL` in `common/ui.h`.
