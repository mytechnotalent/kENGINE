# Lesson 0xEE - Code Signing and Release

> **Before you start:** [Lesson 0xED - Self-Contained Libraries](chapter-0xED-self-contained-libraries.md)
>
> **Goal:** seal the app so that every change is noticed, pack it into one file that can be handed out, and write down its checksum. We also ask the guard of macOS what it thinks of our app, and we do not hide the answer: it says no. You will learn why, and what it takes to change that.
>
> **Files:** [`lessons/0xEE-code-signing-and-release/`](../lessons/0xEE-code-signing-and-release/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. `F3` shows and hides the measurements.

## What you need

- Lesson `0xED` finished
- A Mac for `make sign` and `make zip`. No account and no money are needed for this lesson

## New words

| Word | Meaning |
| --- | --- |
| checksum, or hash | a short number calculated from a whole file; change one letter, and it is a different number |
| SHA-256 | a way to calculate a checksum with 256 bits, written as 64 characters |
| code signature | a seal: checksums of everything in the app, stored inside the app |
| ad-hoc signature | a seal without a name on it |
| Developer ID | a seal with a name that Apple has checked |
| notarization | sending an app to Apple, where a program looks for harmful code |
| Gatekeeper | the guard of macOS that decides whether a downloaded app may start |
| quarantine | a mark that browsers put on downloaded files |
| zip file | many files packed into one and made smaller |

## A seal is not a name

Think of a jar of jam. The lid clicks when it is opened for the first time. If it does not click, somebody was there before you. That is a **seal**: it tells you whether something was changed. The label with the name of the cook is another thing: it tells you **who** made it.

A code signature can be both. `codesign` calculates checksums of the program and of every file in the bundle and stores them. If one map is changed later, its checksum does not fit any more. With a Developer ID there is a name on the seal as well. Ours has none. It is called ad-hoc, and the command for it uses a minus sign where a name would be:

```sh
codesign --force --sign - build/kENGINE.app
```

On a Mac with an Apple chip every program needs at least this. The linker does it without being asked, so our program had a tiny seal since the first lesson. But that one covers only the program. We want the maps and pictures under the seal, too.

## Breaking the seal on purpose

We made a copy of the app and added one letter to a map. Then we asked again:

```text
t.app: a sealed resource is missing or invalid
file modified: t.app/Contents/Resources/assets/maps/level1.json
```

One letter in 37 files, and it is found by name. This is why `0xEC` moved the saves out of the app. A game that saves into its own bundle breaks its own seal.

For the same reason signing comes last. Whatever you change afterwards makes the seal invalid.

## What the guard says

A seal without a name is good enough for your own Mac. For other people there is Gatekeeper. We can ask it for its opinion:

```text
spctl --assess --verbose=2 build/kENGINE.app
build/kENGINE.app: rejected
```

**Rejected.** That is the honest result of this lesson, and no trick in the `Makefile` changes it. Here is what it means:

| Situation | What happens |
| --- | --- |
| You built the app on your Mac | it starts |
| Somebody downloads it with a browser | the browser marks it with quarantine, and Gatekeeper refuses to open it |
| They still want it | they must allow it themselves in the system settings, under "Privacy & Security" |

That is not mean. macOS cannot know whether an app without a name was made by you or by a thief. It is right to be careful, and you should be, too: allow only apps from people you trust.

To make Gatekeeper say yes, two things are needed:

1. A **Developer ID**. Apple gives it to members of its developer program. Membership costs money every year.
2. **Notarization**. You upload the signed app to Apple, a program there checks it, and you attach the answer to the app.

Both need a paid account. We have not done either of them, and nothing in this book pretends that we did. If you go that way one day, only the target `sign` changes: your name takes the place of the minus sign, two options are added (`--options runtime` and `--timestamp`), and the upload follows.

## One file to hand out

A bundle is a folder, and a folder cannot be downloaded. In `0xE9` the script `build.sh` packed the plain game into a `.tar.gz`. Mac players expect an app in a zip file, which the Finder opens with a double-click. So we make one of those. The name says what is inside: `kENGINE-1.0.0-macos-arm64.zip` is the game, the version, the system and the kind of processor. Somebody with five files in a folder can tell them apart.

Next to it lies a small text file with the checksum. Whoever downloads the zip can calculate the checksum again and compare. If both are the same, nothing was lost on the way. It does not prove who made the file, because a thief could replace both. Again: a seal, not a name.

## The code

```text
src/
  parcel.h, parcel.c   <- new: name and checksum of a release
tools/
  parcel.c             <- new: "parcel name" and "parcel check"
tests/
  parcel_test.c        <- new
pack/
  zip.sh               <- new: packs the app and writes the checksum
Makefile               <- changed: sign, gatekeeper, zip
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
| `selfcheck.h`, `selfcheck.c` | tries the program without a window | `0xEA`, `0xEC` |
| `appicon.h`, `appicon.c` | icon in the Dock or the taskbar | `0xEB` |
| `icns.h`, `icns.c` | lists the pictures in an icon file | `0xEB` |
| `paths.h`, `paths.c` | finds the assets and the user folder | `0xEC` |
| `libs.h`, `libs.c` | finds libraries other computers lack | `0xED` |

```c
// src/parcel.h
#ifndef PARCEL_H
#define PARCEL_H

#include <stdbool.h>
#include <stddef.h>

// Room for a checksum: 64 characters and the end of the text.
#define PARCEL_HASH 65

/**
 * @brief Name of a release, such as "kENGINE-1.0.0-macos-arm64"
 *
 * @param out receives the name without an ending
 * @param size room in out
 * @param system system it runs on
 * @param machine kind of processor
 * @return false when the name does not fit
 */
bool parcel_name(char *out, size_t size, const char *system,
                 const char *machine);

/**
 * @brief SHA-256 checksum of a file
 *
 * @param path file
 * @param out receives 64 characters, room for PARCEL_HASH
 * @return false when the file cannot be read or is empty
 */
bool parcel_hash(const char *path, char *out);

/**
 * @brief Whether a file still has the checksum written next to it
 *
 * The checksum is in a file with the same name and ".sha256" at the end.
 *
 * @param path file
 * @return true when both agree
 */
bool parcel_check(const char *path);

#endif // PARCEL_H
```

```c
// src/parcel.c
#include "parcel.h"
#include "raylib.h"
#include "version.h"
#include <stdio.h>
#include <string.h>

bool parcel_name(char *out, size_t size, const char *system,
                 const char *machine) {
  int n =
      snprintf(out, size, "kENGINE-%s-%s-%s", VERSION_TEXT, system, machine);
  return n > 0 && (size_t)n < size;
}

/**
 * @brief Write a checksum as hexadecimal characters
 *
 * @param part eight numbers of 32 bits
 * @param out receives 64 characters, room for PARCEL_HASH
 * @return none
 */
static void write_hex(const unsigned int *part, char *out) {
  for (int i = 0; i < 8; ++i)
    snprintf(out + 8 * i, 9, "%08x", part[i]);
}

bool parcel_hash(const char *path, char *out) {
  int size = 0;
  unsigned char *bytes = LoadFileData(path, &size);
  bool ok = bytes != NULL;
  if (ok)
    write_hex(ComputeSHA256(bytes, size), out);
  return UnloadFileData(bytes), ok;
}

bool parcel_check(const char *path) {
  char hash[PARCEL_HASH];
  char *line = LoadFileText(TextFormat("%s.sha256", path));
  bool ok = line != NULL && parcel_hash(path, hash) &&
            strcmp(line, TextFormat("%s  %s\n", hash, GetFileName(path))) == 0;
  UnloadFileText(line);
  return ok;
}
```

```c
// tools/parcel.c
#include "parcel.h"
#include "raylib.h"
#include <stdio.h>
#include <string.h>

/**
 * @brief Print the name of a release
 *
 * @param system system it runs on
 * @param machine kind of processor
 * @return 0 on success, 1 when the name is too long
 */
static int name(const char *system, const char *machine) {
  char text[128];
  bool ok = parcel_name(text, sizeof(text), system, machine);
  return ok ? puts(text), 0 : 1;
}

/**
 * @brief Compare a release with its checksum
 *
 * @param path file
 * @return 0 when both agree, 1 otherwise
 */
static int check(const char *path) {
  bool ok = parcel_check(path);
  puts(ok ? "checksum: ok" : "checksum: FAILED");
  return ok ? 0 : 1;
}

/**
 * @brief Run "parcel name macos arm64" or "parcel check file.zip"
 *
 * @param argc number of words
 * @param argv words
 * @return 0 on success, 1 on failure, 2 when the words make no sense
 */
int main(int argc, char **argv) {
  SetTraceLogLevel(LOG_NONE);
  if (argc == 4 && strcmp(argv[1], "name") == 0)
    return name(argv[2], argv[3]);
  if (argc == 3 && strcmp(argv[1], "check") == 0)
    return check(argv[2]);
  return puts("usage: parcel name SYSTEM MACHINE, or parcel check FILE"), 2;
}
```

```c
// tests/parcel_test.c
#include "parcel.h"
#include "raylib.h"
#include "version.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// File the test writes, and the file with its checksum.
#define DATA "build/parcel.bin"
#define SUMS "build/parcel.bin.sha256"
// Published SHA-256 checksum of the three letters abc.
#define ABC "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"

/**
 * @brief The name has the version, the system and the processor
 *
 * @param none
 * @return none
 */
static void test_name(void) {
  char name[64];
  assert(parcel_name(name, sizeof(name), "macos", "arm64"));
  assert(strcmp(name, "kENGINE-" VERSION_TEXT "-macos-arm64") == 0);
  assert(!parcel_name(name, 10, "macos", "arm64"));
}

/**
 * @brief The checksum is the published one, and one bit changes it
 *
 * @param none
 * @return none
 */
static void test_hash(void) {
  char hash[PARCEL_HASH];
  SaveFileText(DATA, "abc");
  assert(parcel_hash(DATA, hash) && strcmp(hash, ABC) == 0);
  SaveFileText(DATA, "abb");
  assert(parcel_hash(DATA, hash) && strcmp(hash, ABC) != 0);
  assert(!parcel_hash("build/none.bin", hash));
}

/**
 * @brief Write a file and a line about it, then compare them
 *
 * @param text content of the file
 * @param line line of the checksum file
 * @return result of the check
 */
static bool agree(const char *text, const char *line) {
  SaveFileText(DATA, text), SaveFileText(SUMS, line);
  return parcel_check(DATA);
}

/**
 * @brief Only the right checksum with the right name is accepted
 *
 * @param none
 * @return none
 */
static void test_check(void) {
  assert(agree("abc", ABC "  parcel.bin\n"));
  assert(!agree("abd", ABC "  parcel.bin\n"));
  assert(!agree("abc", ABC "  other.bin\n"));
  assert(!agree("abc", "") && !agree("abc", "0" ABC "  parcel.bin\n"));
  remove(SUMS), assert(!parcel_check(DATA));
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_name(), test_hash(), test_check();
  puts("parcel: name and checksum are right, a changed file is noticed");
  return 0;
}
```

```sh
#!/bin/sh
# pack/zip.sh
# Pack the signed app and write its checksum (macOS).
# Usage: sh pack/zip.sh build/kENGINE.app build/mac
set -e
APP=$1
OUT=$2
ZIP="$(./build/parcel name macos "$(uname -m)").zip"

rm -rf "$OUT"
mkdir -p "$OUT"
ditto -c -k --norsrc --noextattr --keepParent "$APP" "$OUT/$ZIP"
(cd "$OUT" && shasum -a 256 "$ZIP" >"$ZIP.sha256" && cat "$ZIP.sha256")
./build/parcel check "$OUT/$ZIP"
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

# Release target: build, test, pack and try
release:
	sh build.sh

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

Seal the app and check the seal:

```sh
make sign
```

The last lines are:

```text
codesign --force --sign - build/kENGINE.app
build/kENGINE.app: replacing existing signature
codesign --verify --strict --verbose=2 build/kENGINE.app
build/kENGINE.app: valid on disk
build/kENGINE.app: satisfies its Designated Requirement
```

The "existing signature" is the small one from the linker. Now ask Gatekeeper, and do not be afraid of the answer:

```sh
make gatekeeper
```

```text
build/kENGINE.app: rejected
make: [gatekeeper] Error 3 (ignored)
```

And pack it:

```sh
make zip
```

```text
de6aa6e19ec2641ee1b7baf6e1cb2dbc134e22817a9f505870b4014ce14da9d0  kENGINE-1.0.0-macos-arm64.zip
checksum: ok
```

Your checksum is another one, and it changes with every build, because the zip also stores the time of each file. The zip had 2,811,656 bytes. Both files are in `build/mac`. The folder `build/release` belongs to `build.sh`, which empties it at every start.

Nothing is uploaded. Whether and where you publish the zip is your decision.

## Line by line

### `parcel_name`

It puts the name together from the version in `version.h`, the system and the processor. `snprintf` returns the length the text wants to have. If that is not smaller than the room, the name was cut, and the function says false.

### `write_hex` and `parcel_hash`

`ComputeSHA256` from raylib takes the whole file and returns eight numbers of 32 bits. 8 * 32 = 256, and that is where the name comes from. `%08x` writes one number as eight characters in hexadecimal, the way we number our lessons. The zeros in front are kept. `snprintf` gets room for 9, because it puts a 0 at the end of the text, and the next part writes over that 0. Eight times eight is 64 characters, and with the 0 at the end the text needs 65.

In the loop, part number `i` starts at character `8 * i`. Part 3 starts at character 24.

### `parcel_check`

The program `shasum` writes lines in this form: checksum, two spaces, file name. We calculate our own checksum, build the same line, and compare the two texts. So two programs that know nothing of each other must agree: `shasum` and raylib.

`GetFileName` cuts the folder off, because the line has only the name. A checksum that belongs to another file is refused, even if the number is right.

### `tools/parcel.c`

One tool with two jobs. `parcel name macos arm64` prints the name, and `parcel check file.zip` compares. If the words make no sense, it explains itself and returns 2.

### `zip.sh`

`uname -m` prints the kind of processor, `arm64` on a new Mac. `$( ... )` puts what a command prints into the line.

`ditto` is the copy program of macOS, and it knows bundles. `-c -k` means "create a zip", and `--keepParent` puts the folder `kENGINE.app` itself into it and not only its content. `--norsrc` and `--noextattr` leave out notes that macOS attaches to files. Players do not need them.

The line in brackets runs in its own small shell, so that `cd` is forgotten afterwards. It goes into the folder first, because otherwise `build/mac/` would be part of the name in the checksum file.

### The targets `sign` and `gatekeeper`

`--force` replaces the old signature. `--verify --strict` reads everything back and compares, and `make` stops if something is wrong. In `gatekeeper` there is a minus sign before the command. It tells `make` to go on after an error, because here "rejected" is the answer we expect.

`doubleclick` now needs `sign` instead of `app`, so what we try is what we hand out.

## Under the hood

- **What is inside the seal?** `Contents/_CodeSignature/CodeResources` is a list with a checksum for each file. The signature in the program covers that list and `Info.plist`. So everything hangs on one number.
- **`codesign -dv` shows the seal.** For our app it prints `Signature=adhoc`, `TeamIdentifier=not set` and `Identifier=com.example.kengine`. The identifier comes from `Info.plist`.
- **Why not a disk image?** Many Mac apps come as a `.dmg`, a file that opens like a USB stick. `hdiutil` makes them. A zip is enough for one app, and it is smaller work.
- **Linux and Windows have other customs.** Linux players look at the checksum. Windows has signatures of its own, which cost money as well, and a guard called SmartScreen. We tried neither.

## Testing

`tests/parcel_test.c` checks:

- the name has the version, the system and the processor, and a name that does not fit is refused
- the checksum of the letters `abc` is the one that is printed in the standard for SHA-256
- `abb` has a different one, and a missing file has none
- a changed file, a checksum for another name, an empty line and a line with a character too many are refused

We broke it: when only the number was compared and not the name, the test failed. And we broke the seal with one letter, as shown above.

**What was not tested:** we did not download the zip with a browser on a second Mac, and we have no Developer ID. What the table says about downloads follows from the answer of `spctl` and from the way Apple describes Gatekeeper. The exact words on the screen depend on the version of macOS.

## Common mistakes

- **Changing the app after signing.** Sign last.
- **Believing that a valid seal means a trusted app.** It means "not changed since".
- **Telling players to switch Gatekeeper off.** They would lose the guard for every app. Allowing one app is enough.
- **Sending your secret key around.** If you ever get a Developer ID, its key belongs to you alone and never into a project folder.
- **Printing a checksum and never comparing it.** Read it back once.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make sign` says "valid on disk", and `make gatekeeper` says "rejected". You can explain why both are right.
- You can say what a checksum proves and what it does not prove.
- You know which two things a paid account is needed for.
- The name of your zip tells the version, the system and the processor.

## Exercises

1. Add a letter to a map in a copy of the app and run `codesign --verify --strict` on the copy. Which file is named?
2. How many different checksums can 64 hexadecimal characters write? A power of 2 is enough as an answer.
3. Put the release notes from `0xDD` into the folder `build/mac`, next to the zip.
4. A friend says: "The checksum is right, so the game has no virus." What do you answer?

## Answers

1. The map you changed. Work on a copy, or run `make sign` again afterwards.
2. Each character stands for 4 bits, and 64 * 4 = 256. So there are 2 to the power of 256.
3. Let `zip` depend on `build/relnotes`, start that tool, and copy `build/RELEASE_NOTES.md` in `zip.sh` after the folder was made.
4. The checksum only says that the file is the same one that was published. If it was harmful then, it still is.

## What you learned

- A signature is a seal, and with a Developer ID also a name.
- Gatekeeper refuses our app on other Macs, and only a paid account changes that.
- A checksum finds every change and names no author.
- Two independent programs that agree are a good test.

## Next

[Lesson 0xEF - Packaging Milestone](chapter-0xEF-packaging-milestone.md): six lessons, many commands. Now one command does all of it and then tries the result like a stranger.
