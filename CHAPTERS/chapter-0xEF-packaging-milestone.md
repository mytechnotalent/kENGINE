# Lesson 0xEF - Packaging Milestone

> **Before you start:** [Lesson 0xEE - Code Signing and Release](chapter-0xEE-code-signing-and-release.md)
>
> **Goal:** bring the whole part together. One command tests the game, builds it, puts it into an app, seals it, packs it, unpacks it in a strange place and starts it there. If that works, you hold a release in your hands. And to make sure that it is not only complete but can be played, the packed program plays the whole campaign by itself.
>
> **Files:** [`lessons/0xEF-packaging-milestone/`](../lessons/0xEF-packaging-milestone/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. `F3` shows and hides the measurements.

## What you need

- Lessons `0xEA` to `0xEE` finished
- A Mac for `make release`. The tests and `make check` run everywhere

## New words

| Word | Meaning |
| --- | --- |
| milestone | a point where everything built so far must work together |
| pipeline | steps in a fixed order, where each one works on the result of the one before |
| release | a version that is given to other people |
| trial | here: starting the packed game the way a stranger would |
| exit code | the number a program returns when it ends; 0 means "all is well" |
| temporary folder | a folder that is deleted afterwards |
| bot | our program from `0xC5` that plays the game |

## Six lessons in one line

Each lesson of this part repaired one reason why the game would fail on another computer:

| Lesson | Problem | Answer |
| --- | --- | --- |
| `0xEA` | a program in a terminal is no app | a bundle with `Info.plist` |
| `0xEB` | no face | an icon in seven sizes |
| `0xEC` | files are not found, saves have no home | `paths.c` |
| `0xED` | raylib is missing on other Macs | raylib inside the program |
| `0xEE` | changes go unnoticed, no file to hand out | seal, zip, checksum |

By now there are many commands, and they must run in the right order. People forget steps, above all on the day of the release. So we write the order down once, and the computer keeps to it:

```text
test -> build -> libraries -> icon -> app -> sign -> zip -> trial
```

This is a pipeline. If one step fails, the next one never starts. In a `Makefile` that costs almost nothing: every step names the one before it, and `make` stops at the first exit code that is not 0.

## Test the parcel, not the workshop

Until now we tried the app in the folder where it was built. That is a poor test. Everything is lying around there: the assets, the libraries, the files of the last build. A mistake can hide behind them.

So the last step behaves like a stranger. It takes only the zip and nothing else:

1. Compare the checksum.
2. Unpack the zip into a new temporary folder.
3. Check the seal.
4. Go to the folder `/`, as after a double-click.
5. Start the game with an empty environment and an empty home.
6. Check the seal again. If the game had written into its own folder, it would be broken now.

At the end the temporary folder is deleted, whether it went well or not.

## Complete is not the same as playable

The self-check from `0xEA` loads all 36 files, the new icon included. That proves that they are there. Can the game be won with them?

We already have somebody who can answer that. The bot from `0xC5` plays with the same commands as a person, and it needs no window. So the self-check now lets it play from the first level to the last, inside the packed program and with the packed maps.

It takes 23,826 steps. At 60 steps per second that is 397 seconds, more than six and a half minutes of play. The computer needs only a few seconds for it, because nothing has to be drawn and nobody has to wait.

## The code

```text
src/
  selfcheck.h, selfcheck.c   <- changed: the bot plays the campaign
tests/
  selfcheck_test.c           <- changed: the bot must win
pack/
  trial.sh                   <- new: tries the zip like a stranger
Makefile                     <- changed: the target release
```

These files did not change. Each one was explained in the lesson on the right:

| Files in `src/` | What they do | Lesson |
| --- | --- | --- |
| `json.h`, `json.c` | turns JSON text into values | `0x62` |
| `textfile.h`, `textfile.c` | reads a whole text file | `0x62` |
| `tiledmap.h`, `tiledmap.c` | reads a Tiled map | `0x62` |
| `sectors.h`, `sectors.c` | floor and ceiling heights per cell | `0x62` |
| `path.h`, `path.c` | shortest ways on a grid | `0x36` |
| `rng.h`, `rng.c` | random numbers from a seed | `0x0E` |
| `health.h`, `health.c` | health, armor and damage | `0x8A` |
| `ticker.h`, `ticker.c` | fixed steps from frame times | `0x0B` |
| `defs.h`, `defs.c` | tables of weapons, enemies and items | `0xC0` |
| `level.h`, `level.c` | a map in play: heights, collisions, sight | `0xC0` |
| `campaign.h`, `campaign.c` | the list of the six levels | `0xC0` |
| `sim.h`, `sim.c` | the whole state of a level and its step | `0xC1`, complete in `0xC6` |
| `player.h`, `player.c` | walking, looking, falling | `0xC1` |
| `mover.h`, `mover.c` | doors and lifts | `0xC1` |
| `lines.h`, `lines.c` | what happens when a line is used or crossed | `0xC1` |
| `world.h`, `world.c` | draws walls, floors and ceilings | `0xC1` |
| `item.h`, `item.c` | picking things up | `0xC2` |
| `sprites.h`, `sprites.c` | draws enemies and items | `0xC2` |
| `arms.h`, `arms.c` | weapons and ammunition | `0xC3` |
| `shot.h`, `shot.c` | bullets, rockets, fireballs | `0xC3` |
| `hud.h`, `hud.c` | status bar and weapon picture | `0xC3` |
| `view.h`, `view.c` | camera and the order of drawing | `0xC3` |
| `enemy.h`, `enemy.c` | what enemies do | `0xC4` |
| `audio.h`, `audio.c` | plays the sounds | `0xC5` |
| `bot.h`, `bot.c` | a program that plays | `0xC5` |
| `flow.h`, `flow.c` | the run through the levels | `0xC7` |
| `intro.h`, `intro.c` | the typed story | `0xC8` |
| `menu.h`, `menu.c` | moving through and drawing menus | `0xC8`, `0xC9` |
| `settings.h`, `settings.c` | the options and their file | `0xCA` |
| `binds.h`, `binds.c` | the keys and their file | `0xCB` |
| `codec.h`, `codec.c` | numbers to bytes and back, checksum | `0xCC` |
| `savegame.h`, `savegame.c` | the whole game as a file | `0xCC`, `0xDE`, `0xEC` |
| `ending.h`, `ending.c` | results of a level and of the run | `0xCD` |
| `main.c` | hands the command line to `game_run` | `0xC0`, `0xEA` |
| `game.h` | names `game_run` | `0xC0`, `0xEA` |
| `polish.h`, `polish.c` | shaking, flashes, sparks and footsteps | `0xDA` |
| `polish_draw.h`, `polish_draw.c` | draws and plays them | `0xDA` |
| `notes.h`, `notes.c` | turns the changes into release notes | `0xDD` |
| `version.h` | the one version number | `0xDE` |
| `credits.h`, `credits.c` | names after the ending | `0xDF` |
| `shell.h`, `shell.c` | the screens and menus as one list | `0xCE`, credits in `0xDF` |
| `game.c` | the game loop | `0xCE`, `0xE0` to `0xE8`, `0xEC` |
| `stopwatch.h`, `stopwatch.c` | milliseconds on a steady clock | `0xE0` |
| `frametime.h`, `frametime.c` | average, slow and worst time | `0xE0` |
| `panel.h`, `panel.c` | lines of text over the picture | `0xE0` |
| `meter.h`, `meter.c` | measures the running game, `F3` | `0xE0`, grows until `0xE6` |
| `memuse.h`, `memuse.c` | most memory in use | `0xE1` |
| `laps.h`, `laps.c` | times of one job after the other | `0xE2` |
| `budget.h`, `budget.c` | the parts of a frame | `0xE3` |
| `prof.h`, `prof.c` | named zones that measure | `0xE4` |
| `shape.h`, `shape.c` | the level as triangles | `0xE5` |
| `goals.h`, `goals.c` | the limits the game keeps | `0xE6` |
| `review.h`, `review.c` | compares two measurements | `0xE7` |
| `manifest.h`, `manifest.c` | the list of all files | `0xE8` |
| `plist.h`, `plist.c` | turns name, version and icon into an `Info.plist` | `0xEA` |
| `appicon.h`, `appicon.c` | icon in the Dock or the taskbar | `0xEB` |
| `icns.h`, `icns.c` | lists the pictures in an icon file | `0xEB` |
| `paths.h`, `paths.c` | finds the assets and the user folder | `0xEC` |
| `libs.h`, `libs.c` | finds libraries other computers lack | `0xED` |
| `parcel.h`, `parcel.c` | name and checksum of a release | `0xEE` |

```c
// src/selfcheck.h
#ifndef SELFCHECK_H
#define SELFCHECK_H

#include <stdbool.h>

/**
 * @brief How many files of each kind there should be, or were found
 */
typedef struct {
  int pictures; // PNG files.
  int sounds;   // OGG files.
  int levels;   // Maps of the campaign.
} files_t;

/**
 * @brief Number of files the game needs
 *
 * @param none
 * @return counts
 */
files_t selfcheck_needed(void);

/**
 * @brief Load every file the game needs and count what worked
 *
 * @param none
 * @return counts
 */
files_t selfcheck_found(void);

/**
 * @brief Write a file into the user folder twice, read it and remove it
 *
 * The file is called check.sav, so no save of the player is touched.
 *
 * @param none
 * @return true when all of it works
 */
bool selfcheck_saves(void);

/**
 * @brief Let the bot play the campaign from the first level on
 *
 * @param none
 * @return number of levels it finished before one failed
 */
int selfcheck_play(void);

/**
 * @brief Check the program and print the result
 *
 * @param none
 * @return 0 when everything works, 1 otherwise
 */
int selfcheck_run(void);

#endif // SELFCHECK_H
```

```c
// src/selfcheck.c
#include "selfcheck.h"
#include "bot.h"
#include "manifest.h"
#include "paths.h"
#include "raylib.h"
#include "savegame.h"
#include "version.h"
#include <stdio.h>
#include <string.h>

// Number of pictures and sounds the game loads.
#define PICTURES 14
#define SOUNDS 16

// Most steps in one level: ten minutes with 60 steps per second.
#define STEPS_MAX (10 * 60 * 60)

// Their names, without folder and ending.
static const char *const PICTURE[PICTURES] = {
    "tiles",   "items", "grunt",  "hound",   "imp",      "gunner",   "brute",
    "warlock", "boss",  "pistol", "shotgun", "chaingun", "launcher", "icon"};
static const char *const SOUND[SOUNDS] = {
    "pistol", "shotgun",  "chaingun", "launcher", "empty",  "hit",
    "kill",   "hurt",     "pickup",   "door",     "denied", "boom",
    "secret", "teleport", "click",    "step"};
// Run and level that are loaded to try a map and a save.
static flow_t flow;
static sim_t sim;
// The player of the check.
static bot_t bot;

/**
 * @brief Try to load a picture
 *
 * @param name name without folder and ending
 * @return 1 when it worked, 0 otherwise
 */
static int try_picture(const char *name) {
  Image image = LoadImage(TextFormat("assets/%s.png", name));
  int ok = IsImageValid(image) ? 1 : 0;
  UnloadImage(image);
  return ok;
}

/**
 * @brief Try to load a sound
 *
 * @param name name without folder and ending
 * @return 1 when it worked, 0 otherwise
 */
static int try_sound(const char *name) {
  Wave wave = LoadWave(TextFormat("assets/sfx/%s.ogg", name));
  int ok = IsWaveValid(wave) ? 1 : 0;
  UnloadWave(wave);
  return ok;
}

/**
 * @brief Try to load every map of the campaign
 *
 * @param none
 * @return number of maps that worked
 */
static int try_levels(void) {
  int ok = 0;
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    ok += sim_load(&sim, CAMPAIGN[i].file, 1) ? 1 : 0;
  return ok;
}

files_t selfcheck_needed(void) {
  return (files_t){PICTURES, SOUNDS, CAMPAIGN_COUNT};
}

files_t selfcheck_found(void) {
  files_t f = {0, 0, try_levels()};
  for (int i = 0; i < PICTURES; ++i)
    f.pictures += try_picture(PICTURE[i]);
  for (int i = 0; i < SOUNDS; ++i)
    f.sounds += try_sound(SOUND[i]);
  return f;
}

/**
 * @brief Load every file and print the counts
 *
 * @param none
 * @return true when nothing is missing
 */
static bool check_files(void) {
  files_t need = selfcheck_needed(), have = selfcheck_found();
  printf("pictures: %d of %d\n", have.pictures, need.pictures);
  printf("sounds: %d of %d\n", have.sounds, need.sounds);
  printf("levels: %d of %d\n", have.levels, need.levels);
  return manifest_ready(".", stdout) && memcmp(&need, &have, sizeof(need)) == 0;
}

bool selfcheck_saves(void) {
  const char *path = paths_user("check.sav");
  flow_new(&flow, 1);
  bool ok = flow_enter(&flow, &sim) && save_write(path, &flow, &sim) &&
            save_write(path, &flow, &sim) && save_read(path, &flow, &sim);
  return remove(path) == 0 && ok;
}

/**
 * @brief Try to save and print the user folder and the result
 *
 * @param none
 * @return true when saving works
 */
static bool check_saves(void) {
  bool ok = selfcheck_saves();
  printf("user folder: %s\nsaving: %s\n", paths_user(""), ok ? "ok" : "FAILED");
  return ok;
}

/**
 * @brief Let the bot decide and play one step
 *
 * @param none
 * @return none
 */
static void play_step(void) {
  cmd_t c = bot_think(&bot, &sim);
  sim_tick(&sim, &c);
}

/**
 * @brief Let the bot play the current level of the run
 *
 * @param none
 * @return true when it reached the exit
 */
static bool finish_level(void) {
  bool ok = flow_enter(&flow, &sim);
  bot = (bot_t){0};
  while (ok && sim.status == SIM_PLAYING && sim.tick < STEPS_MAX)
    play_step();
  return ok && sim.status == SIM_DONE;
}

int selfcheck_play(void) {
  int done = 0;
  flow_new(&flow, 1);
  while (done < CAMPAIGN_COUNT && finish_level())
    flow_finish(&flow, &sim), ++done;
  return done;
}

/**
 * @brief Let the bot play and print how far it came
 *
 * @param none
 * @return true when it finished the campaign
 */
static bool check_play(void) {
  int done = selfcheck_play();
  printf("campaign: %d of %d levels finished in %d steps\n", done,
         CAMPAIGN_COUNT, flow.ticks);
  return done == CAMPAIGN_COUNT;
}

int selfcheck_run(void) {
  printf("%s\nworking folder: %s\n", VERSION_TITLE, GetWorkingDirectory());
  bool ok = check_files();
  ok = check_saves() && ok;
  ok = check_play() && ok;
  puts(ok ? "check: ok" : "check: FAILED");
  return ok ? 0 : 1;
}
```

```c
// tests/selfcheck_test.c
#include "selfcheck.h"
#include "raylib.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief Count the files in a folder
 *
 * @param folder folder
 * @param ending ending with its dot
 * @return number of files
 */
static int count(const char *folder, const char *ending) {
  FilePathList list = LoadDirectoryFilesEx(folder, ending, false);
  int n = (int)list.count;
  UnloadDirectoryFiles(list);
  return n;
}

/**
 * @brief The lists in the check are as long as the folders are full
 *
 * @param none
 * @return none
 */
static void test_lists(void) {
  files_t need = selfcheck_needed();
  assert(need.pictures == count("assets", ".png"));
  assert(need.sounds == count("assets/sfx", ".ogg"));
  assert(need.levels == count("assets/maps", ".json"));
}

/**
 * @brief In the folder of the lesson every file is found
 *
 * @param none
 * @return none
 */
static void test_here(void) {
  files_t need = selfcheck_needed(), have = selfcheck_found();
  assert(memcmp(&need, &have, sizeof(need)) == 0);
}

/**
 * @brief In the folder "/" nothing is found
 *
 * @param none
 * @return none
 */
static void test_elsewhere(void) {
  char home[1024];
  snprintf(home, sizeof(home), "%s", GetWorkingDirectory());
  assert(ChangeDirectory("/") == 0);
  files_t have = selfcheck_found();
  assert(have.pictures == 0 && have.sounds == 0 && have.levels == 0);
  assert(ChangeDirectory(home) == 0);
}

/**
 * @brief The bot finishes the campaign here, and nothing in the folder "/"
 *
 * @param none
 * @return none
 */
static void test_play(void) {
  char home[1024];
  snprintf(home, sizeof(home), "%s", GetWorkingDirectory());
  assert(selfcheck_play() == selfcheck_needed().levels);
  assert(ChangeDirectory("/") == 0 && selfcheck_play() == 0);
  assert(ChangeDirectory(home) == 0);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_lists(), test_here(), test_elsewhere(), test_play();
  puts("selfcheck: 36 files here, none from the folder /, and the bot wins");
  return 0;
}
```

```sh
#!/bin/sh
# pack/trial.sh
# Try a release as a player would: unpack it somewhere else and start it.
# Usage: sh pack/trial.sh build/mac/kENGINE-1.0.0-macos-arm64.zip
set -e
FOLDER=$(cd "$(dirname "$1")" && pwd)
ZIP=$(basename "$1")
PLACE=$(mktemp -d)
trap 'rm -rf "$PLACE"' EXIT
APP="$PLACE/unpacked/kENGINE.app"

cd "$FOLDER"
shasum -a 256 -c "$ZIP.sha256"
mkdir "$PLACE/unpacked" "$PLACE/home"
ditto -x -k "$ZIP" "$PLACE/unpacked"
codesign --verify --strict "$APP"

# Start in the folder / with an empty environment and a home of its own.
cd /
env -i HOME="$PLACE/home" "$APP/Contents/MacOS/kengine" --check

# The game must not have written into its own folder.
codesign --verify --strict "$APP"
echo "release: ok, $ZIP"
```

```make
# Makefile
# Compiler: clang when available, otherwise the system C compiler
CC := $(if $(shell command -v clang 2>/dev/null),clang,cc)
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic

# raylib location: Homebrew on macOS, pkg-config elsewhere
RAYLIB ?= $(shell brew --prefix raylib 2>/dev/null)
INCLUDES := $(if $(RAYLIB),-I$(RAYLIB)/include,$(shell pkg-config --cflags raylib))
LDFLAGS := $(if $(RAYLIB),-L$(RAYLIB)/lib -lraylib,$(shell pkg-config --libs raylib)) -lm

# On macOS: put raylib into the program, and name the parts of macOS it uses
ifeq ($(shell uname -s),Darwin)
  ARCHIVE := $(wildcard $(RAYLIB)/lib/libraylib.a)
  PARTS := OpenGL Cocoa IOKit QuartzCore CoreAudio CoreVideo
endif
ifneq ($(ARCHIVE),)
  LDFLAGS := $(ARCHIVE) $(foreach p,$(PARTS),-framework $(p))
  # Oldest macOS that this raylib was built for
  MACOS_MIN ?= $(shell otool -l $(ARCHIVE) | awk '/minos/ {print $$2; exit}')
endif
ifneq ($(MACOS_MIN),)
  LDFLAGS += -mmacosx-version-min=$(MACOS_MIN)
endif

# On macOS: the icon in the Dock is set through the Objective-C library
ifeq ($(shell uname -s),Darwin)
  LDFLAGS += -lobjc
endif

# Sources; LIB is everything a test may use, without the window code
SRC := $(wildcard src/*.c)
HEADERS := $(wildcard src/*.h)
LIB := $(filter-out src/main.c src/game.c,$(SRC))

# Programs that are not the game. HELPERS are parts of every tool.
HELPERS := tools/canvas.c tools/replay.c tools/oldwalls.c
TESTS := $(patsubst tests/%.c,build/%,$(wildcard tests/*_test.c))
TOOLS := $(patsubst tools/%.c,build/%,$(filter-out $(HELPERS),$(wildcard tools/*.c)))
CANVAS_LIBS := $(if $(filter Darwin,$(shell uname -s)),-framework OpenGL)

# Tools that measure this computer; they need up to a minute
MEASURE := build/frames build/memory build/loadtime \
  build/shares build/profile build/compare build/goals

# Executable (Windows needs the .exe suffix)
ifeq ($(OS),Windows_NT)
  BIN := kengine.exe
else
  BIN := kengine
endif

# The application folder, and the folders inside it
APP := build/kENGINE.app
CONTENTS := $(APP)/Contents
# Tools that belong to packing
PACKING := build/mkplist build/iconinfo build/libcheck build/parcel

# The icon, and the picture it is made from
ICON := build/kENGINE.icns
PICTURE ?= ../../kENGINE.png

# A home folder for checks, so that no file of the player is touched
HOUSE := $(CURDIR)/build/home
TRIAL := env HOME="$(HOUSE)" XDG_DATA_HOME= APPDATA="$(HOUSE)"

# Phony targets
.PHONY: all clean run test report measure before review manifest release \
	check app doubleclick icon libs \
	sign gatekeeper zip

# Default target
all: $(BIN)

# Executable rule
$(BIN): $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) $(INCLUDES) $(SRC) -o $(BIN) $(LDFLAGS)

# Folder for tests and tools
build:
	mkdir -p build

# Test rule (no window is opened)
build/%_test: tests/%_test.c $(LIB) $(HEADERS) | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc $< $(LIB) -o $@ $(LDFLAGS)

# Tool rule (no window is opened)
build/%: tools/%.c $(HELPERS) $(LIB) $(HEADERS) | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc -Itools $< $(HELPERS) $(LIB) -o $@ $(LDFLAGS) $(CANVAS_LIBS)

# Test target: every test, the real program without some files, the script
test: $(TESTS) $(BIN) build/manifest build/relnotes
	@for t in $(TESTS); do ./$$t || exit 1; done
	@sh tests/missing_test.sh
	@sh tests/build_test.sh

# Manifest target: write the list of files again after a change in assets/
manifest: build/manifest
	./build/manifest write

# Report target: run every tool that does not measure or pack
report: $(filter-out $(MEASURE) $(PACKING) build/review,$(TOOLS))
	@for t in $^; do ./$$t || exit 1; done

# Measure target: how fast is the game on this computer?
measure: $(MEASURE)
	@for t in $(MEASURE); do ./$$t || exit 1; done

# Before target: keep the results of today
before: build/review
	./build/review save

# Review target: compare the game with the results that were kept
review: build/review
	./build/review

# Release target. On a Mac: test, build, sign, zip, unpack elsewhere and start.
# On other systems build.sh makes the package.
ifeq ($(shell uname -s),Darwin)
release: test zip
	sh pack/trial.sh build/mac/*.zip
else
release:
	sh build.sh
endif

# Check target: try files and saving without a window, in a home of its own
check: $(BIN) | build
	mkdir -p "$(HOUSE)"
	$(TRIAL) ./$(BIN) --check

# Library target: no library may come from outside macOS (macOS)
libs: $(BIN) build/libcheck
	otool -L $(BIN) | ./build/libcheck

# Icon rule: ten pictures in one file (macOS)
$(ICON): $(PICTURE) pack/icon.sh | build
	sh pack/icon.sh $(PICTURE) $(ICON)

# Icon target: make the icon and list what is inside
icon: $(ICON) build/iconinfo
	./build/iconinfo

# App target: put program, assets and Info.plist into one folder (macOS)
app: $(BIN) build/mkplist icon libs
	rm -rf $(APP)
	mkdir -p $(CONTENTS)/MacOS $(CONTENTS)/Resources
	cp $(BIN) $(CONTENTS)/MacOS/kengine
	cp -R assets $(CONTENTS)/Resources/
	rm -f $(CONTENTS)/Resources/assets/sfx/build.sh
	cp $(ICON) $(CONTENTS)/Resources/
	./build/mkplist > $(CONTENTS)/Info.plist
	plutil -replace LSMinimumSystemVersion -string \
	  "$$(otool -l $(BIN) | awk '/minos/ {print $$2; exit}')" $(CONTENTS)/Info.plist
	plutil -lint $(CONTENTS)/Info.plist

# Sign target: seal the app without an identity, and check the seal
sign: app
	codesign --force --sign - $(APP)
	codesign --verify --strict --verbose=2 $(APP)

# Gatekeeper target: ask what another Mac would say; it says rejected
gatekeeper: sign
	-spctl --assess --verbose=2 $(APP)

# Zip target: one file to hand out, and its checksum
zip: sign build/parcel
	sh pack/zip.sh $(APP) build/mac

# Double-click target: let macOS open the app, and show what it printed
doubleclick: sign
	sh pack/doubleclick.sh $(APP)

# Run target
run: $(BIN)
	./$(BIN)

# Clean target
clean:
	rm -rf build $(BIN)
```

## Build and run

```sh
make release
```

There is a lot to read. It took 45 seconds on our Mac. These are the last lines:

```text
sh pack/trial.sh build/mac/*.zip
kENGINE-1.0.0-macos-arm64.zip: OK
kENGINE 1.0.0
working folder: /private/var/folders/qg/.../T/tmp.5wM7NPhGzC/unpacked/kENGINE.app/Contents/Resources
pictures: 14 of 14
sounds: 16 of 16
levels: 6 of 6
user folder: /var/folders/qg/.../T/tmp.5wM7NPhGzC/home/Library/Application Support/kENGINE/
saving: ok
campaign: 6 of 6 levels finished in 23826 steps
check: ok
release: ok, kENGINE-1.0.0-macos-arm64.zip
```

(We shortened the long folder names.) The release is in `build/mac`: the zip and its checksum.

Now do what no script can do for you:

1. Copy the zip to your desktop and double-click it, then double-click the app.
2. Is the icon there? Does the window open? Do you see the title and hear the menu click?
3. Start a level, save, quit, start again and load.

If you have a second Mac, take the zip there. Gatekeeper will stop you, as `0xEE` explained.

## Line by line

### `play_step` and `finish_level`

`flow_enter` loads the level the run is in. `bot = (bot_t){0}` makes the bot forget the last map. Then the loop plays one step after the other: the bot looks at the game and answers with a command, and the simulation does one step with it.

The loop needs an end for the case that the bot gets stuck. `STEPS_MAX` is 10 * 60 * 60 = 36,000 steps, ten minutes of play for one level. The slowest level needs far less, because all six together take 23,826. The function says true only when the exit was reached.

### `selfcheck_play`

It starts a run with difficulty 1, which is normal, and plays level after level. `&&` asks for the next level only if the last one was finished. `flow_finish` adds up the steps and carries health and weapons into the next level, as in the real game. The result is the number of finished levels.

### `check_play`

It prints how far the bot came. "4 of 6" in a broken release tells you where to look: level five.

### `trial.sh`

`FOLDER=$(cd "$(dirname "$1")" && pwd)` turns the folder of the zip into an absolute path. The script changes its folder later, and a relative path would then point to nowhere.

`trap 'rm -rf "$PLACE"' EXIT` is an order for later: "when you end, delete the folder". It also runs when a step fails.

`shasum -c` reads the checksum file, calculates again and prints `OK`. `ditto -x -k` unpacks a zip.

`env -i` starts a program with an empty environment. Only `HOME` is set, and it points into the temporary folder. So the game cannot get help from anything in your terminal, and it cannot touch your saves.

`set -e` at the top makes the script stop at the first command that fails. The last line with `release: ok` is reached only if everything before it worked.

### The target `release`

`release: test zip` names two things that must be done first. `zip` needs `sign`, `sign` needs `app`, and `app` needs the program, the icon and the library check. One word starts the whole chain.

This is true on a Mac. On other systems the `Makefile` takes the other branch, and `make release` runs `build.sh` from `0xE9` as before.

## Under the hood

- **The same game everywhere.** The bot needs exactly 23,826 steps in every run on this Mac, because all chance in the game comes from one seed. If the number changes, the game has changed.
- **Why not test with `open`?** `make doubleclick` still does that, and it is the nearest thing to a real double-click. The trial starts the program directly, so it also works without a desktop, for example on a computer far away.
- **A release is a promise.** Keep the zip of every version you give away. When somebody reports a bug in 1.0.0, you need exactly that file.
- **Other systems.** On Linux, `make release` still makes the `.tar.gz` of `0xE9`: a folder with the program and the assets side by side. Since `paths.c` it can be started from anywhere. We ran neither Linux nor Windows for this chapter.

## Testing

`make test` now also lets the bot win: all six levels in the folder of the lesson, and not even one in the folder `/`, where no map is found.

A pipeline must be tested as well. Does it stop when it should? We broke it twice:

- We removed one map while the app was being built. The app was sealed, packed and unpacked without a complaint, because nobody had changed it afterwards. The trial then found the hole, named the file and `make release` ended with an error.
- We let the game write a file into its own bundle. All files were there and all levels were won, but the second look at the seal failed.

**What was not tested:** when this chapter was written, the screen of our Mac was asleep, and without a screen no window opens. So the packed game was started and played without a window only. Nobody has looked at its picture or heard its sound in this packed form. The steps under "Build and run" are the missing test, and they are yours.

## Common mistakes

- **Doing the release by hand.** Step seven of nine will be forgotten.
- **Testing the build folder.** Test the file that you hand out.
- **A script without `set -e`.** It says "ok" at the end, whatever happened before.
- **Taking a green check for the whole truth.** Know what it cannot see, and look at that yourself.
- **Changing something small after the trial.** Then it is another release. Run the command again.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make release` ends with `release: ok`.
- You can name the steps from the source code to the zip in the right order.
- You can say why the seal is checked twice.
- You started the unpacked app with a double-click and played it.
- You know what your release cannot do: it runs on Macs with Apple chips only, not on older versions of macOS, and Gatekeeper refuses it elsewhere.

## Exercises

1. The bot finished in 23,826 steps. How long is that in minutes and seconds?
2. Let the self-check fail when the number of steps differs from 23,826. What is good about that, and what is bad?
3. Remove `music.ogg` from the assets and explain what `make release` says. (Look closely before you start.)
4. Write a target `clean-release` that deletes only `build/mac`.

## Answers

1. 23,826 / 60 = 397.1 seconds, which is 6 minutes and 37 seconds.
2. Good: every change of the game is noticed, even one you did not want. Bad: you must change the number after every wanted change, and another processor could round differently.
3. There is no `music.ogg`, because the game has no music. Nothing changes. Try it with `step.ogg`: the tests fail first, and nothing is packed.
4. A target with the line `rm -rf build/mac`, and its name added to `.PHONY`.

## What you learned

- A pipeline keeps the order and stops at the first mistake.
- Test what you hand out, in a place where nothing helps it.
- A game that can play itself can check its own release.
- An honest list of what was not tested is part of the work.

## Next

The packaging is done: kENGINE is a real app that you can give to a friend. The next part of the book, `0xF0` to `0xF7`, goes beyond this one game: new maps from other people, a second game on the same engine, and how to look after a project for years.
