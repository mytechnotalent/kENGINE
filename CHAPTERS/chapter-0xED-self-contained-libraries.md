# Lesson 0xED - Self-Contained Libraries

> **Before you start:** [Lesson 0xEC - Asset Paths](chapter-0xEC-asset-paths.md)
>
> **Goal:** make an app that needs nothing but macOS. So far it starts only on a computer where raylib is installed. We put raylib inside the program, prove with `otool` that nothing from Homebrew is left, and find out on which versions of macOS it can run.
>
> **Files:** [`lessons/0xED-self-contained-libraries/`](../lessons/0xED-self-contained-libraries/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. `F3` shows and hides the measurements.

## What you need

- Lesson `0xEC` finished
- A Mac with raylib from Homebrew for `make libs`

## New words

| Word | Meaning |
| --- | --- |
| library | a collection of finished functions, such as raylib |
| linker | the program that joins compiled files and libraries into one program |
| dynamic library | a library in a file of its own, loaded when the program starts; the ending is `.dylib` on macOS |
| static library | a library whose code is copied into the program; the ending is `.a` |
| framework | a library that is part of macOS |
| Homebrew | the installer that many programmers use on a Mac |
| otool | a program that shows what is inside another program |
| deployment target | the oldest version of the system a program was built for |

## A program with a shopping list

Look at the game from the last lesson:

```sh
otool -L kengine
```

```text
kengine:
	/opt/homebrew/opt/raylib/lib/libraylib.620.dylib (compatibility version 620.0.0, current version 6.2.0)
	/usr/lib/libSystem.B.dylib (compatibility version 1.0.0, current version 1359.40.3)
```

This is a shopping list. Before the first line of our game runs, macOS fetches every file on it. The second one, `libSystem`, is on every Mac. The first one is in a folder of Homebrew. A friend without Homebrew does not have it, and there the game ends before it begins.

## Borrow or bring along

There are two ways to use a library:

| | dynamic | static |
| --- | --- | --- |
| Where is the code? | in a file of its own | inside our program |
| Size of `kengine` | 135,624 bytes | 1,502,792 bytes |
| Needs raylib on the player's Mac | yes | no |
| A repaired raylib | is used at the next start | needs a new build of the game |

It is like a cookbook. You can write "see page 40 of the big book", which is short, but the reader needs the book. Or you copy the recipe.

For a game that is given away, the copy is right. The program grows by a bit more than 1.3 megabytes, which is less than the icon. In a static library the linker finds many small compiled files, and it takes only those that the game needs.

May we copy somebody else's code into our program? That depends on the license. raylib has the zlib license: everybody may use it, also in finished programs, as long as nobody claims to have written it. Our credits name raylib.

## The parts of macOS

raylib itself needs help: a window, the graphics card, the loudspeaker. The dynamic library brought its own shopping list. With the static one we have to write it:

| Framework | Used for |
| --- | --- |
| `OpenGL` | drawing |
| `Cocoa` | windows, keyboard, mouse |
| `IOKit` | devices, such as game controllers |
| `QuartzCore` | putting pictures on the screen |
| `CoreAudio` | sound |
| `CoreVideo` | the rhythm of the screen |

They are all parts of macOS, so they are on every Mac. If a part that the linker needs is missing, it says so. This is what it says without `QuartzCore`:

```text
Undefined symbols for architecture arm64:
  "_OBJC_CLASS_$_CAMetalLayer", referenced from:
       in libraylib.a[27](cocoa_window.m.o)
ld: symbol(s) not found for architecture arm64
```

Read it from the back: a file inside `libraylib.a` wants something called `CAMetalLayer`, and nobody has it.

## How old may the Mac be?

Every program carries the oldest macOS it was built for, called `minos`. An older Mac refuses to start it. Without an order from us, the compiler takes the version of our own computer. In the last lesson that was 27.3, so a Mac with 27.2 would already say no, for no good reason.

The option `-mmacosx-version-min` sets another number. How far down may we go? Not below raylib. The raylib from Homebrew was built for 27.0, and when we ask for 26.0 the linker warns:

```text
ld: warning: object file (.../libraylib.a[2](rcore.c.o)) was built for newer
'macOS' version (27.0) than being linked (26.0)
```

The program is built anyway, and that is dangerous. It claims to run on 26, while the raylib inside may call something that 26 does not have. So the `Makefile` reads the number out of the library and uses the same one. If you want to support older Macs, you must build raylib yourself with the same option, and then try the game on such a Mac.

## The code

```text
src/
  libs.h, libs.c     <- new: judges the list that otool prints
tools/
  libcheck.c         <- new: reads the list and says ok or FAILED
tests/
  libs_test.c        <- new
Makefile             <- changed: static raylib, frameworks, target libs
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

```c
// src/libs.h
#ifndef LIBS_H
#define LIBS_H

#include <stdbool.h>
#include <stdio.h>

/**
 * @brief Whether a library is part of macOS
 *
 * @param path full name of the library
 * @return true when every Mac has it
 */
bool libs_system(const char *path);

/**
 * @brief Read what otool -L prints and name the libraries that are not system
 *
 * @param in text of otool -L
 * @param out receives one line for every foreign library
 * @return number of foreign libraries, -1 when there is no library at all
 */
int libs_foreign(FILE *in, FILE *out);

#endif // LIBS_H
```

```c
// src/libs.c
#include "libs.h"
#include <string.h>

// Longest library name we read.
#define NAME_MAX_LEN 1023

bool libs_system(const char *path) {
  return strncmp(path, "/usr/lib/", 9) == 0 ||
         strncmp(path, "/System/Library/", 16) == 0;
}

/**
 * @brief Take the name of a library out of one line
 *
 * Lines about a library begin with a tab. Other lines name the program.
 *
 * @param line line of otool -L
 * @param name receives the name, room for NAME_MAX_LEN + 1 characters
 * @return true when the line is about a library
 */
static bool library(const char *line, char *name) {
  return line[0] == '\t' && sscanf(line, " %1023[^(\n]", name) == 1;
}

int libs_foreign(FILE *in, FILE *out) {
  char line[NAME_MAX_LEN + 1], name[NAME_MAX_LEN + 1];
  int all = 0, foreign = 0;
  while (fgets(line, sizeof(line), in) != NULL)
    if (library(line, name) && ++all > 0 && !libs_system(name))
      ++foreign, fprintf(out, "not part of macOS: %s\n", name);
  return all == 0 ? -1 : foreign;
}
```

```c
// tools/libcheck.c
#include "libs.h"

/**
 * @brief Read the text of otool -L from the pipe and judge it
 *
 * @param none
 * @return 0 when only libraries of macOS are needed, 1 otherwise
 */
int main(void) {
  int foreign = libs_foreign(stdin, stdout);
  puts(foreign == 0 ? "libraries: ok" : "libraries: FAILED");
  return foreign == 0 ? 0 : 1;
}
```

```c
// tests/libs_test.c
#include "libs.h"
#include "raylib.h"
#include <assert.h>
#include <string.h>

// Files the test writes.
#define IN "build/libs_in.txt"
#define OUT "build/libs_out.txt"

// Text of otool -L for a program with raylib outside, and one with it inside.
static const char OUTSIDE[] =
    "kengine:\n"
    "\t/opt/homebrew/opt/raylib/lib/libraylib.620.dylib "
    "(compatibility version 620.0.0, current version 6.2.0)\n"
    "\t/usr/lib/libSystem.B.dylib (compatibility version 1.0.0)\n";
static const char INSIDE[] =
    "kengine:\n"
    "\t/System/Library/Frameworks/Cocoa.framework/Versions/A/Cocoa "
    "(compatibility version 1.0.0)\n"
    "\t/usr/lib/libSystem.B.dylib (compatibility version 1.0.0)\n";

/**
 * @brief Let the check read a text
 *
 * @param text text of otool -L
 * @return result of the check
 */
static int judge(const char *text) {
  FILE *f = fopen(IN, "w");
  assert(f != NULL && fputs(text, f) >= 0 && fclose(f) == 0);
  FILE *in = fopen(IN, "r"), *out = fopen(OUT, "w");
  assert(in != NULL && out != NULL);
  int n = libs_foreign(in, out);
  return fclose(in), fclose(out), n;
}

/**
 * @brief Only two folders belong to macOS
 *
 * @param none
 * @return none
 */
static void test_system(void) {
  assert(libs_system("/usr/lib/libSystem.B.dylib"));
  assert(libs_system("/System/Library/Frameworks/IOKit.framework/IOKit"));
  assert(!libs_system("/usr/local/lib/libraylib.dylib"));
  assert(!libs_system("/opt/homebrew/lib/libraylib.dylib"));
  assert(!libs_system("@rpath/libraylib.dylib"));
}

/**
 * @brief The foreign library is counted and named
 *
 * @param none
 * @return none
 */
static void test_outside(void) {
  assert(judge(OUTSIDE) == 1);
  char *text = LoadFileText(OUT);
  assert(strstr(text, "libraylib.620.dylib") && !strstr(text, "libSystem"));
  UnloadFileText(text);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_system(), test_outside();
  assert(judge(INSIDE) == 0);
  assert(judge("") == -1 && judge("kengine: is not an object file\n") == -1);
  puts("libs: a library from Homebrew is found, those of macOS are fine");
  return 0;
}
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
PACKING := build/mkplist build/iconinfo build/libcheck

# The icon, and the picture it is made from
ICON := build/kENGINE.icns
PICTURE ?= ../../kENGINE.png

# A home folder for checks, so that no file of the player is touched
HOUSE := $(CURDIR)/build/home
TRIAL := env HOME="$(HOUSE)" XDG_DATA_HOME= APPDATA="$(HOUSE)"

# Phony targets
.PHONY: all clean run test report measure before review manifest release \
	check app doubleclick icon libs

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

# Double-click target: let macOS open the app, and show what it printed
doubleclick: app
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
make libs
```

```text
otool -L kengine | ./build/libcheck
libraries: ok
```

This is the new shopping list. Every line begins with `/System/Library` or `/usr/lib` (we cut the versions off):

```text
kengine:
	/System/Library/Frameworks/OpenGL.framework/Versions/A/OpenGL
	/System/Library/Frameworks/Cocoa.framework/Versions/A/Cocoa
	/System/Library/Frameworks/IOKit.framework/Versions/A/IOKit
	/System/Library/Frameworks/QuartzCore.framework/Versions/A/QuartzCore
	/System/Library/Frameworks/CoreAudio.framework/Versions/A/CoreAudio
	/System/Library/Frameworks/CoreVideo.framework/Versions/A/CoreVideo
	/usr/lib/libSystem.B.dylib
	/System/Library/Frameworks/AppKit.framework/Versions/C/AppKit
	/System/Library/Frameworks/CoreFoundation.framework/Versions/A/CoreFoundation
	/System/Library/Frameworks/CoreGraphics.framework/Versions/A/CoreGraphics
	/System/Library/Frameworks/CoreServices.framework/Versions/A/CoreServices
	/System/Library/Frameworks/Foundation.framework/Versions/C/Foundation
	/usr/lib/libobjc.A.dylib
```

The program of the last lesson fails the same check:

```text
not part of macOS: /opt/homebrew/opt/raylib/lib/libraylib.620.dylib
libraries: FAILED
```

There is a second proof. macOS can report every library while it loads it:

```sh
DYLD_PRINT_LIBRARIES=1 ./kengine --check 2>&1 | grep -ci homebrew
```

The whole report had 719 lines, and the number of lines with Homebrew was `0`. In the last lesson it was `1`. Add `env HOME=/tmp/kengine` in front of `./kengine` if this check should not use your real user folder.

`make check`, `make app` and `make doubleclick` work as before, and `make app` now stops if a foreign library sneaks in.

## Line by line

### `libs_system`

Only two places belong to macOS: `/usr/lib/` and `/System/Library/`. `strncmp` compares the first 9 or 16 characters. The slash at the end matters. `/usr/local/lib` also begins with `/usr/l`, but it is the place where Homebrew lives on older Macs. A name that begins with `@rpath` means "look for it in a list of places", and we count it as foreign, too.

### `library`

`otool` prints the name of the program first, and then one line for each library with a tab in front. A tab is one character, written `\t`. So the first character tells us what kind of line it is.

`sscanf` with `%1023[^(\n]` reads everything up to an opening bracket or the end of the line, but never more than 1,023 characters. That leaves the file name and cuts off the versions.

### `libs_foreign`

It counts two things: all libraries, and the foreign ones. `++all > 0` counts and is always true, so the check goes on to the question after it. If there was no library at all, the result is -1. That happens when `otool` could not read the program, and then "no foreign library found" would be a lie.

### `libcheck.c`

The sign `|` in the `Makefile` is a pipe. What the left program prints is what the right one reads from `stdin`. The tool returns 1 for foreign libraries and also for an empty list.

### The new part of the `Makefile`

`uname -s` prints `Darwin` on a Mac. Only there we look for `libraylib.a`. If it exists, `LDFLAGS` gets the file itself instead of `-lraylib`. With `-lraylib` and both kinds in one folder, the linker would take the dynamic one.

`foreach` puts `-framework` in front of every name in `PARTS`. The next line lets `otool` read the number behind `minos` out of the library, and `awk` prints the first one. `?=` means that you can choose another number: `make MACOS_MIN=26.0`.

On Linux and Windows `ARCHIVE` stays empty, and everything is as it was.

### `LSMinimumSystemVersion` in the target `app`

The bundle should say the same number as the program. `plutil -replace` writes it into `Info.plist`, and it is read from the finished program and not typed. On a Mac that is too old, the player then sees a clear message.

## Under the hood

- **Why not copy the `.dylib` into the app?** That works as well, and big programs do it. The path on the shopping list must then be changed, and every library needs its own signature. One library for one program is not worth it.
- **The C library stays dynamic.** `libSystem` cannot be linked statically on macOS. Apple wants to be free to change what is below it.
- **arm64 only.** Our program runs on Macs with Apple chips. For older Macs with Intel chips you need a second build with a second raylib, and `lipo` can join both into one file.
- **Linux and Windows.** This lesson changes nothing there. On Windows, `raylib.dll` can lie next to the program. On Linux, players usually install raylib with their package manager, or you link it statically there, too. We did not try either.

## Testing

`tests/libs_test.c` needs neither `otool` nor a Mac. It writes two lists as text, one with raylib outside and one with raylib inside:

- the first has one foreign library, and it is named
- the second has none
- `/usr/local/lib` and `@rpath` do not count as macOS
- an empty list and an error message give -1 and not "all fine"

We broke it once: when everything below `/usr/` was allowed, the test failed.

**What was not tested:** we had no second Mac without Homebrew, and none with an older macOS. The list and the report of the loader say that nothing is missing. The first start on another Mac is still a moment to watch.

## Common mistakes

- **"It works on my computer."** Yours has Homebrew.
- **Writing `-lraylib` and hoping.** The linker prefers the dynamic library.
- **Setting the oldest macOS lower than that of a library.** The warning is quickly overlooked and the crash is far away.
- **Ignoring the license.** Read it before you copy code into your program.
- **Taking an empty answer for a good one.** A check that read nothing has proved nothing.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make libs` says ok.
- You can read the output of `otool -L` and point at a foreign line.
- You can say what the program gained and what it lost by static linking.
- You know why `minos` must not be lower than that of raylib.

## Exercises

1. Is `/usr/local/opt/raylib/lib/libraylib.dylib` part of macOS?
2. Remove `CoreAudio` from `PARTS` and build. Then put it back and remove `IOKit`. What is the difference?
3. Let `libcheck` also print how many libraries are part of macOS.
4. A friend has macOS 26 and your program says `minos 27.0`. List what you must do.

## Answers

1. No. It begins with `/usr/local/`, not with `/usr/lib/`.
2. Without `CoreAudio` the program builds: no file in raylib asks the linker for it. Without `IOKit` the linker names `_IODisplayCreateInfoDictionary` and the file that wants it. We keep the whole list, because the next version of raylib may ask for more.
3. Return the number through a second pointer argument, or count in the tool. Add a line to the test.
4. Build raylib yourself with `-mmacosx-version-min=26.0`, build the game with the same number, check both with `otool -l`, and try it on the friend's Mac.

## What you learned

- A program has a list of libraries, and `otool -L` shows it.
- Static linking copies a library into the program.
- A program carries the oldest system it was built for.
- A check must also notice that it had nothing to check.

## Next

[Lesson 0xEE - Code Signing and Release](chapter-0xEE-code-signing-and-release.md): the app is complete. Now we seal it, pack it, and learn what macOS thinks of apps from strangers.
