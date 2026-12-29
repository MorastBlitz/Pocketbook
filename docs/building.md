# Building, testing, extending

English · [Deutsch](building.de.md) · [Back to the overview](../README.md)

You do not need any of this just to install the apps, see [Installing](../README.md#installing).

## Requirements

- macOS with Docker, for example through [Colima](https://github.com/abiosoft/colima)
- Python 3 with Pillow (draws the app icons)
- The [PocketBook SDK](https://github.com/pocketbook/SDK_6.3.0/releases/tag/6.8), file `SDK-B288-6.8.7z` (1.3 GB)

## Setting up once

The compiler runs in a container, and the SDK lives in the Docker volume `pbsdk`.

1. Start Docker and build the image:

   ```sh
   colima start
   docker build -t pbdev docker
   ```

2. In the folder with the downloaded SDK, unpack the archive into the volume:

   ```sh
   docker run --rm --platform linux/amd64 -v pbsdk:/opt -v "$PWD:/in" pbdev 7zz x -y -o/opt /in/SDK-B288-6.8.7z
   ```

## Building and installing

```sh
./install-all.sh
```

The script builds all apps and draws the icons. If the reader is mounted at `/Volumes/NO NAME`, it copies both there and adds the apps to
`system/config/desktop/view.json` using `icons/register.py`. Before the first change it saves that file as `view.json.vor-eigenen-apps`.
Eject the reader afterwards. Without a reader the script only builds.

`build.sh` runs a single command in the container, where the project folder is `/src`:

```sh
./build.sh "cd kisten && arm-obreey-linux-gnueabi-gcc -O2 -std=gnu99 -I../common -o Kistenschieber.app main.c logic.c ../common/ui.c ../common/app.c ../common/art.c -linkview -lm"
```

### If something goes wrong

| Problem | What helps |
| --- | --- |
| `can't cd to /src/…` | Colima cannot see the project folder. Add its path under `mounts` in `~/.colima/default/colima.yaml`, then run `colima restart`. You also need this after moving the folder. |
| `Bad file descriptor` | The connection to a network drive is stale: `colima restart` |
| App does not start from the home screen | The paths in `view.json` must be absolute: `/mnt/ext1/applications/…` |
| App does not start at all | Every app logs its start in `system/state/apps.log` on the reader. |

## Mac simulator

`sim/` recreates the part of InkView the apps need and runs each app on a Mac, without the reader or Docker. You need the Xcode command
line tools and FreeType (`brew install freetype pkg-config`).

```sh
mkdir -p /tmp/sim
sim/build.sh kisten /tmp/sim
printf 'tap 700 40\nshot /tmp/sim/kisten.pgm\nquit\n' | /tmp/sim/kisten
```

The screen has 1072 × 1448 pixels. Commands are read from standard input, one per line:

| Command | What it does |
| --- | --- |
| `tap X Y`, `long X Y` | Tap, long press |
| `drag X1 Y1 X2 Y2 [N]` | Swipe in N steps |
| `down X Y`, `move X Y`, `up X Y` | Single touch events |
| `key N` | Key (numbers in `sim/inkview.h`) |
| `menu ID` | Open the menu, list its entries and choose one |
| `run` | Run pending timers, for example the computer's move |
| `shot FILE` | Screenshot as PGM |
| `time` | Time since the last `time` |
| `quit` | Quit |

Dialogs and menus appear as text in the terminal, not in the picture.

## Tests

The rules can be tested on a Mac without the SDK:

```sh
cd kisten
cc -O2 -std=gnu99 -I../common -I../sim -o /tmp/t test_logic.c logic.c -lm && /tmp/t
```

This works for every folder with a `test_logic.c`. Two apps differ:

| App | Files |
| --- | --- |
| `denksport` | `test_gen.c gen.c` |
| `makedonisch` | `test_logic.c logic.c data.c` and `test_recog.c recog.c glyphs.c data.c` |

`muster` and `suchbild` have no tests of their own.

## Adding a game

`common/app.c` takes care of saving, undo, statistics and the menu. A new game only fills in the `AppDef` structure from `common/app.h` and
calls `app_run()`. `schiebepuzzle/` is a short example.

1. Create a folder with `main.c`, `logic.c` and `test_logic.c`.
2. Add it to `install-all.sh`: in the list `PUZZLES`, in the build loop and in the list of icons.
3. Draw an icon in `icons/make_icons.py` and add the game to `icons/register.py`.

The menu entry "Info" comes from `common/ui.c` and is included automatically. The address is `UI_REPO_URL` in `common/ui.h`.
