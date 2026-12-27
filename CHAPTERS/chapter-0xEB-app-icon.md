# Lesson 0xEB - App Icon

> **Before you start:** [Lesson 0xEA - App Bundle](chapter-0xEA-app-bundle.md)
>
> **Goal:** make the icon that players click on. One picture of 1024 x 1024 pixels becomes ten pictures in one file, and macOS shows the one that fits. By the end you will have built `kENGINE.icns` with one command, and a program of yours will look inside and prove that no size is missing. The running game shows the same picture in the Dock or in the taskbar.
>
> **Files:** [`lessons/0xEB-app-icon/`](../lessons/0xEB-app-icon/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. `F3` shows and hides the measurements.

## What you need

- Lesson `0xEA` finished
- A Mac for `make icon`. The programs `sips` and `iconutil` are part of macOS
- `kENGINE.png` in the main folder of the book, two folders above the lesson

## New words

| Word | Meaning |
| --- | --- |
| icon | the small picture that stands for a program |
| iconset | a folder with the same picture in several sizes |
| `.icns` | the file format of macOS for icons, many pictures in one file |
| sips | a program of macOS that changes the size of pictures |
| iconutil | a program of macOS that packs an iconset into an `.icns` file |
| Retina screen | a screen with twice as many pixels in each direction |
| `@2x` | an ending that means "for a Retina screen" |
| big-endian | writing a number with its biggest part first, as we write 742 |

## One picture is not enough

An icon is shown at many sizes: large when you look for the app, small in a list of files. macOS could shrink the big picture every time, but that costs work, and the author has no say in how it looks. So an icon file holds the picture in every size that is needed.

There are five sizes: 16, 32, 128, 256 and 512. For Retina screens each one exists a second time with twice the pixels:

| Name in the iconset | Pixels |
| --- | --- |
| `icon_16x16.png` | 16 |
| `icon_16x16@2x.png` | 32 |
| `icon_32x32.png` | 32 |
| `icon_32x32@2x.png` | 64 |
| `icon_128x128.png` | 128 |
| `icon_128x128@2x.png` | 256 |
| `icon_256x256.png` | 256 |
| `icon_256x256@2x.png` | 512 |
| `icon_512x512.png` | 512 |
| `icon_512x512@2x.png` | 1024 |

That is ten files with seven different sizes, because 32, 256 and 512 appear twice. The biggest one tells us how large the source must be: 1024. Making a picture smaller loses details. Making it bigger cannot invent any.

## What survives at 16 pixels?

Our source is `kENGINE.png`, a robot in a dark hood with a yellow K on the chest and the name below. It has 1024 * 1024 = 1,048,576 pixels. The smallest icon has 16 * 16 = 256. For every 4,096 pixels only one is left.

We enlarged the small one to look at it. The face is gone, and so is the name. What is left is a dark shape, a yellow spot in the middle and a yellow bar below. That is not much, but the yellow spot can still be found in a list of files. If you draw an icon of your own, plan for this: one simple shape, one strong color, no small letters.

## The icon of a running program

The icon file is for the app. But `make run` starts the bare program, and there macOS shows a gray sheet or a folder in the Dock. Windows and Linux show a symbol of their own in the taskbar. So the game sets its icon itself, as soon as the window is open.

It needs one picture for that, `assets/icon.png`, with 256 x 256 pixels. We made it from the big one, in the folder of the lesson:

```sh
sips -z 256 256 ../../kENGINE.png --out assets/icon.png
make manifest
```

The second command puts the new file into the list from `0xE8`, which now has 36 files.

On Windows and Linux the rest is easy: raylib has `SetWindowIcon`. On a Mac this function does nothing, because there the icon belongs to the program and not to the window. We have to ask macOS. Its functions for windows and icons are made for the language Objective-C, but C can call them too. You send a **message**, such as "use this picture as your icon", to an object.

## Boxes inside a file

How do ten pictures fit into one file? They stand in a row, and each has a label in front. The label has 8 bytes: four letters for the type, and four bytes for the size, label included.

```text
icns [size of the file]
ic12 [6548]  ... 6540 bytes of picture ...
ic07 [22815] ... 22807 bytes of picture ...
...
```

To list them you do not need to understand pictures. Read a label, write it down, jump forward by its size, and read the next label. The save file from `0xCC` works in the same way, and so do many formats.

The size is stored big-endian. The four bytes 0, 0, 25, 148 mean 25 * 256 + 148 = 6,548.

## The code

```text
src/
  appicon.h, appicon.c <- new: icon in the Dock or the taskbar
  icns.h, icns.c      <- new: lists the pictures in an icon file
  game.c              <- changed: sets the icon after opening the window
  selfcheck.c         <- changed: knows one more picture
  plist.c             <- changed: one more pair, the icon
tools/
  iconinfo.c          <- new: prints the list for our icon
tests/
  icns_test.c         <- new
  appicon_test.c      <- new
  plist_test.c        <- changed: one line more
pack/
  icon.sh             <- new: one picture becomes an icon file
Makefile              <- changed: the target icon, and app copies it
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
| `savegame.h`, `savegame.c` | the whole game as a file | `0xCC`, version in `0xDE` |
| `ending.h`, `ending.c` | results of a level and of the run | `0xCD` |
| `main.c` | hands the command line to `game_run` | `0xC0`, `0xEA` |
| `game.h` | names `game_run` | `0xC0`, `0xEA` |
| `polish.h`, `polish.c` | shaking, flashes, sparks and footsteps | `0xDA` |
| `polish_draw.h`, `polish_draw.c` | draws and plays them | `0xDA` |
| `notes.h`, `notes.c` | turns the changes into release notes | `0xDD` |
| `version.h` | the one version number | `0xDE` |
| `credits.h`, `credits.c` | names after the ending | `0xDF` |
| `shell.h`, `shell.c` | the screens and menus as one list | `0xCE`, credits in `0xDF` |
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
| `selfcheck.h`, `selfcheck.c` | tries the program without a window | `0xEA`, `0xEC` |
| `plist.h` | names the functions of `plist.c` | `0xEA` |

```c
// src/appicon.h
#ifndef APPICON_H
#define APPICON_H

#include <stdbool.h>

/**
 * @brief Show a picture as the icon of the running program
 *
 * Call it after the window is open. On macOS the icon is in the Dock, on
 * Windows and Linux in the taskbar.
 *
 * @param path PNG file
 * @return false when the picture could not be read; the icon stays as it was
 */
bool appicon_set(const char *path);

#endif // APPICON_H
```

```c
// src/appicon.c
#include "appicon.h"
#ifdef __APPLE__
#include <objc/message.h>
#include <objc/runtime.h>

// How a message without a value, and one with a value, is sent to an object.
typedef id (*ask_fn)(id, SEL);
typedef id (*tell_fn)(id, SEL, const void *);

/**
 * @brief Send a message to a class or an object
 *
 * @param to receiver
 * @param name name of the message
 * @return answer
 */
static id ask(id to, const char *name) {
  return ((ask_fn)objc_msgSend)(to, sel_registerName(name));
}

/**
 * @brief Send a message with one value
 *
 * @param to receiver
 * @param name name of the message, with a colon at the end
 * @param value value
 * @return answer
 */
static id tell(id to, const char *name, const void *value) {
  return ((tell_fn)objc_msgSend)(to, sel_registerName(name), value);
}

/**
 * @brief Load a picture the way macOS keeps it
 *
 * @param path picture file
 * @return picture, or NULL when there is none
 */
static id load_picture(const char *path) {
  id text = ask((id)objc_getClass("NSString"), "alloc");
  text = tell(text, "initWithUTF8String:", path);
  id picture = ask((id)objc_getClass("NSImage"), "alloc");
  picture = tell(picture, "initWithContentsOfFile:", text);
  return ask(text, "release"), picture;
}

bool appicon_set(const char *path) {
  id picture = load_picture(path);
  if (picture == NULL)
    return false;
  id app = ask((id)objc_getClass("NSApplication"), "sharedApplication");
  return tell(app, "setApplicationIconImage:", picture), true;
}
#else
#include "raylib.h"

// Four bytes for each pixel, as SetWindowIcon wants it.
#define FORMAT PIXELFORMAT_UNCOMPRESSED_R8G8B8A8

bool appicon_set(const char *path) {
  Image image = LoadImage(path);
  bool ok = IsImageValid(image);
  if (ok)
    ImageFormat(&image, FORMAT), SetWindowIcon(image);
  return UnloadImage(image), ok;
}
#endif
```

```c
// src/icns.h
#ifndef ICNS_H
#define ICNS_H

#include <stdbool.h>
#include <stddef.h>

// Most pictures in one icon file that we list.
#define ICNS_MAX 16

/**
 * @brief One picture in an icon file
 */
typedef struct {
  char type[5]; // Four letters such as "ic07", and the end of the text.
  int pixels;   // Width and height, 0 for an entry that is no picture.
  size_t bytes; // Size of the entry with its 8 bytes in front.
} icon_t;

/**
 * @brief Width of the picture behind a type
 *
 * @param type four letters
 * @return pixels, 0 for a type that is no picture
 */
int icns_pixels(const char *type);

/**
 * @brief List the pictures in an icon file
 *
 * @param b the whole file
 * @param n number of bytes
 * @param out receives the pictures
 * @param max room in out
 * @return number of pictures, -1 for a damaged file
 */
int icns_read(const unsigned char *b, size_t n, icon_t *out, int max);

/**
 * @brief Whether every size from 16 to 1024 pixels is there
 *
 * @param icons pictures
 * @param count number of pictures
 * @return true when no size is missing
 */
bool icns_complete(const icon_t *icons, int count);

#endif // ICNS_H
```

```c
// src/icns.c
#include "icns.h"
#include <string.h>

// Bytes in front of the file, and in front of every entry.
#define HEAD 8

/**
 * @brief A type and the size it stands for
 */
typedef struct {
  const char *type; // Four letters.
  int pixels;       // Width and height.
} size_row_t;

// Types that iconutil writes. Two types can have the same number of pixels.
static const size_row_t SIZES[] = {
    {"ic04", 16},  {"ic05", 32},  {"ic11", 32},  {"ic12", 64},  {"ic07", 128},
    {"ic08", 256}, {"ic13", 256}, {"ic09", 512}, {"ic14", 512}, {"ic10", 1024}};

int icns_pixels(const char *type) {
  for (size_t i = 0; i < sizeof(SIZES) / sizeof(SIZES[0]); ++i)
    if (strcmp(SIZES[i].type, type) == 0)
      return SIZES[i].pixels;
  return 0;
}

/**
 * @brief Read a number of four bytes, the biggest part first
 *
 * @param b first byte
 * @return number
 */
static size_t number(const unsigned char *b) {
  return (size_t)b[0] << 24 | (size_t)b[1] << 16 | (size_t)b[2] << 8 | b[3];
}

/**
 * @brief Read one entry
 *
 * @param b first byte of the entry
 * @param left bytes from there to the end of the file
 * @param e receives the entry
 * @return false when the entry does not fit into the file
 */
static bool entry(const unsigned char *b, size_t left, icon_t *e) {
  if (left < HEAD)
    return false;
  memcpy(e->type, b, 4), e->type[4] = '\0';
  e->pixels = icns_pixels(e->type), e->bytes = number(b + 4);
  return e->bytes >= HEAD && e->bytes <= left;
}

/**
 * @brief Put a picture at the end of the list, if it is one and fits
 *
 * @param out list
 * @param count pictures in the list
 * @param max room in the list
 * @param e entry
 * @return new number of pictures
 */
static int keep(icon_t *out, int count, int max, const icon_t *e) {
  if (e->pixels == 0 || count >= max)
    return count;
  out[count] = *e;
  return count + 1;
}

int icns_read(const unsigned char *b, size_t n, icon_t *out, int max) {
  bool ok = n >= HEAD && memcmp(b, "icns", 4) == 0 && number(b + 4) == n;
  int count = ok ? 0 : -1;
  icon_t e = {"", 0, HEAD};
  for (size_t at = HEAD; count >= 0 && at < n; at += e.bytes)
    count = entry(b + at, n - at, &e) ? keep(out, count, max, &e) : -1;
  return count;
}

bool icns_complete(const icon_t *icons, int count) {
  int seen = 0;
  for (int i = 0; i < count; ++i)
    seen |= icons[i].pixels;
  return seen == (16 | 32 | 64 | 128 | 256 | 512 | 1024);
}
```

```c
// src/plist.c
#include "plist.h"
#include "version.h"
#include <string.h>

// Lines before the entries: XML, and the kind of XML.
static const char HEAD[] =
    "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
    "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" "
    "\"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
    "<plist version=\"1.0\">\n<dict>\n";
// Lines after the entries.
static const char TAIL[] = "</dict>\n</plist>\n";
// The entries.
static const plist_row_t ROWS[] = {
    {"CFBundleName", "kENGINE"},
    {"CFBundleExecutable", "kengine"},
    {"CFBundleIconFile", "kENGINE"},
    {"CFBundleIdentifier", "com.example.kengine"},
    {"CFBundlePackageType", "APPL"},
    {"CFBundleShortVersionString", VERSION_TEXT},
    {"CFBundleVersion", VERSION_TEXT},
};

const plist_row_t *plist_rows(int *count) {
  *count = (int)(sizeof(ROWS) / sizeof(ROWS[0]));
  return ROWS;
}

const char *plist_value(const char *key) {
  int count;
  const plist_row_t *rows = plist_rows(&count);
  for (int i = 0; i < count; ++i)
    if (strcmp(rows[i].key, key) == 0)
      return rows[i].value;
  return "";
}

/**
 * @brief Write one entry as two lines of XML
 *
 * @param out open file
 * @param row entry
 * @return none
 */
static void print_row(FILE *out, const plist_row_t *row) {
  fprintf(out, "  <key>%s</key>\n", row->key);
  fprintf(out, "  <string>%s</string>\n", row->value);
}

void plist_print(FILE *out) {
  int count;
  const plist_row_t *rows = plist_rows(&count);
  fputs(HEAD, out);
  for (int i = 0; i < count; ++i)
    print_row(out, &rows[i]);
  fputs(TAIL, out);
}
```

```c
// tools/iconinfo.c
#include "icns.h"
#include "raylib.h"
#include <stdio.h>

// The icon that make icon builds.
#define ICON "build/kENGINE.icns"

/**
 * @brief Print one line for every picture
 *
 * @param icons pictures
 * @param count number of pictures
 * @return none
 */
static void print(const icon_t *icons, int count) {
  for (int i = 0; i < count; ++i)
    printf("%s  %4d pixels  %7zu bytes\n", icons[i].type, icons[i].pixels,
           icons[i].bytes);
}

/**
 * @brief Read the icon
 *
 * @param icons receives the pictures, room for ICNS_MAX
 * @return number of pictures, -1 when the file is missing or damaged
 */
static int load(icon_t *icons) {
  int size = 0;
  unsigned char *b = LoadFileData(ICON, &size);
  int count = b == NULL ? -1 : icns_read(b, (size_t)size, icons, ICNS_MAX);
  UnloadFileData(b);
  return count;
}

/**
 * @brief List the pictures and say whether a size is missing
 *
 * @param none
 * @return 0 when the icon is complete, 1 otherwise
 */
int main(void) {
  icon_t icons[ICNS_MAX];
  SetTraceLogLevel(LOG_NONE);
  int count = load(icons);
  bool ok = icns_complete(icons, count);
  print(icons, count), puts(ok ? "icon: ok" : "icon: FAILED");
  return ok ? 0 : 1;
}
```

```c
// src/game.c
#include "game.h"
#include "appicon.h"
#include "audio.h"
#include "binds.h"
#include "credits.h"
#include "ending.h"
#include "flow.h"
#include "hud.h"
#include "intro.h"
#include "manifest.h"
#include "menu.h"
#include "meter.h"
#include "polish_draw.h"
#include "prof.h"
#include "savegame.h"
#include "selfcheck.h"
#include "settings.h"
#include "shell.h"
#include "sprites.h"
#include "ticker.h"
#include "version.h"
#include "view.h"
#include "world.h"
#include "rlgl.h"
#include <stdio.h>
#include <string.h>

// Window size at the start.
#define WIDTH 1280
#define HEIGHT 720
// Most steps in one frame, so a long pause does not freeze the game.
#define MAX_TICKS 5
// Files next to the program.
#define SETTINGS_FILE "settings.cfg"
#define KEYS_FILE "keys.cfg"

// Level in play.
static sim_t sim;
// Run through the campaign.
static flow_t flow;
// Menus.
static shell_t shell;
// Options.
static settings_t settings;
// Keys.
static binds_t binds;
// Story.
static intro_t intro;
// Names after the ending.
static credits_t credits;
// Fixed steps.
static ticker_t ticker;
// Shaking, flashes, sparks and footsteps.
static polish_t polish;
// Input collected since the last step.
static cmd_t pending;
// Eyes one step earlier.
static Vector3 last_eye;
// True while the keys screen waits for a key.
static bool waiting;
// False after the player chose to quit.
static bool running;
// True after a level could not be loaded.
static bool failed;
// Line below the menus.
static const char *note = "";

/**
 * @brief Make the options take effect and store them
 *
 * @param none
 * @return none
 */
static void apply_settings(void) {
  audio_volume(settings.value[OPT_VOLUME]);
  polish_volume(settings.value[OPT_VOLUME]);
  if (IsWindowFullscreen() != (settings.value[OPT_FULLSCREEN] == 1))
    ToggleFullscreen();
  settings_save(&settings, SETTINGS_FILE);
}

/**
 * @brief Show the game with a clean clock and no old input
 *
 * @param none
 * @return none
 */
static void resume(void) {
  ticker_init(&ticker, SIM_DT), polish_reset(&polish, &sim);
  pending = (cmd_t){0}, last_eye = sim_eye(&sim), note = "";
  shell_go(&shell, SCR_PLAY);
}

/**
 * @brief Map file of the current level
 *
 * @param none
 * @return path
 */
static const char *level_file(void) {
  return flow.level < CAMPAIGN_COUNT ? CAMPAIGN[flow.level].file : "no level";
}

/**
 * @brief Load the current level of the run and play it
 *
 * A level that cannot be loaded ends the game with an error, and says why.
 *
 * @param none
 * @return none
 */
static void enter_level(void) {
  meter_load(), running = flow_enter(&flow, &sim), meter_loaded("level");
  resume();
  if (!running)
    failed = true, fprintf(stderr, "cannot load: %s\n", level_file());
}

/**
 * @brief Load or save the slot of a row
 *
 * @param command CMD_LOAD or CMD_SAVE
 * @param row slot number
 * @return none
 */
static void use_slot(command_t command, int row) {
  if (command == CMD_SAVE)
    note = save_write(save_path(row), &flow, &sim) ? "Saved" : "Not saved!";
  else if (save_read(save_path(row), &flow, &sim))
    resume();
  else
    note = "This slot is empty or damaged";
}

/**
 * @brief Do what a menu row asks for when it concerns the level in play
 *
 * @param command command
 * @param row row it belongs to
 * @return none
 */
static void execute_level(command_t command, int row) {
  if (command == CMD_RETRY)
    enter_level();
  if (command == CMD_LOAD || command == CMD_SAVE)
    use_slot(command, row);
}

/**
 * @brief Do what a menu row asks for when it concerns the program
 *
 * @param command command
 * @param row row it belongs to
 * @param step direction of a change
 * @return none
 */
static void execute(command_t command, int row, int step) {
  if (command == CMD_NEW)
    flow_new(&flow, row), intro = (intro_t){0};
  if (command == CMD_CHANGE && row < OPT_COUNT)
    settings_change(&settings, (option_t)row, step), apply_settings();
  waiting = command == CMD_BIND, running = running && command != CMD_QUIT;
}

/**
 * @brief Read the menu keys
 *
 * @param none
 * @return keys pressed on this frame
 */
static press_t read_press(void) {
  return (press_t){IsKeyPressed(KEY_DOWN) - IsKeyPressed(KEY_UP),
                   IsKeyPressed(KEY_RIGHT) - IsKeyPressed(KEY_LEFT),
                   IsKeyPressed(KEY_ENTER), IsKeyPressed(KEY_ESCAPE)};
}

/**
 * @brief Give the picked action the next key that goes down
 *
 * @param none
 * @return none
 */
static void update_binding(void) {
  int key = GetKeyPressed();
  if (key == 0)
    return;
  if (key != KEY_ESCAPE)
    binds_set(&binds, (action_t)shell.pick, key), binds_save(&binds, KEYS_FILE);
  waiting = false;
}

/**
 * @brief Update a menu screen
 *
 * @param none
 * @return none
 */
static void update_menu(void) {
  int row;
  press_t p = read_press();
  command_t command = shell_input(&shell, p, &row);
  if (p.move != 0 || p.step != 0 || p.enter || p.back)
    audio_click(), note = "";
  execute(command, row, p.step), execute_level(command, row);
}

/**
 * @brief Add the input of one frame to what the next step will get
 *
 * @param none
 * @return none
 */
static void collect_input(void) {
  cmd_t c = binds_read(&binds, settings.value[OPT_SENSITIVITY], GetFrameTime());
  c.turn += pending.turn, c.tilt += pending.tilt;
  c.use = c.use || pending.use;
  c.weapon = c.weapon != 0 ? c.weapon : pending.weapon;
  pending = c;
}

/**
 * @brief Run one simulation step
 *
 * @param none
 * @return none
 */
static void step(void) {
  rng_t chance = sim.rng;
  last_eye = sim_eye(&sim);
  sim_tick(&sim, &pending), polish_step(&polish, &sim, chance);
  audio_events(sim.events, sim.player.weapon), polish_sound(&polish);
  pending.turn = pending.tilt = 0.0f;
  pending.use = false, pending.weapon = 0;
}

/**
 * @brief Leave the level when it is won or lost
 *
 * @param none
 * @return none
 */
static void check_end(void) {
  if (sim.status == SIM_DEAD)
    shell_go(&shell, SCR_DEAD);
  if (sim.status == SIM_DONE)
    shell_go(&shell, flow_finish(&flow, &sim) ? SCR_TALLY : SCR_ENDING);
}

/**
 * @brief Update the running game
 *
 * @param none
 * @return none
 */
static void update_play(void) {
  collect_input();
  for (int n = ticker_update(&ticker, GetFrameTime(), MAX_TICKS); n > 0; --n)
    step();
  if (IsKeyPressed(KEY_ESCAPE) || !IsWindowFocused())
    shell_go(&shell, SCR_PAUSE);
  check_end();
}

/**
 * @brief Move the story or the credits
 *
 * @param press true on the frame Enter went down
 * @return true when the page is over
 */
static bool turn_page(bool press) {
  if (shell.screen == SCR_INTRO)
    return intro_tick(&intro, press, GetFrameTime());
  if (shell.screen != SCR_CREDITS)
    return press;
  return credits_tick(&credits, IsKeyDown(KEY_DOWN), GetFrameTime()) || press ||
         IsKeyPressed(KEY_ESCAPE);
}

/**
 * @brief Update the screens that wait for Enter
 *
 * @param none
 * @return none
 */
static void update_pages(void) {
  if (!turn_page(IsKeyPressed(KEY_ENTER)))
    return;
  screen_t to = shell_next(shell.screen);
  credits = (credits_t){0};
  to == SCR_PLAY ? enter_level() : shell_go(&shell, to);
}

/**
 * @brief Update the current screen
 *
 * @param none
 * @return none
 */
static void update_screen(void) {
  if (shell.screen < SCR_INTRO)
    waiting ? update_binding() : update_menu();
  else
    shell.screen == SCR_PLAY ? update_play() : update_pages();
}

/**
 * @brief Text on the right side of a menu row
 *
 * @param row row number
 * @return value, empty for rows without one
 */
static const char *row_value(int row) {
  if (shell.screen == SCR_OPTIONS && row < OPT_COUNT)
    return TextFormat("%d", settings.value[row] * (row == OPT_VIEW ? 5 : 1));
  if (shell.screen == SCR_KEYS)
    return waiting && row == shell.pick ? "press a key"
                                        : binds_key(binds.key[row]);
  return "";
}

/**
 * @brief Draw a menu
 *
 * @param none
 * @return none
 */
static void draw_menu(void) {
  int count;
  const row_t *rows = shell_rows(shell.screen, &count);
  menu_title(shell_title(shell.screen));
  for (int i = 0; i < count; ++i)
    menu_row(i, rows[i].text, row_value(i), i == shell.pick);
  menu_note(0.92f, note);
}

/**
 * @brief Draw the results of a level
 *
 * @param none
 * @return none
 */
static void draw_tally(void) {
  ending_draw(CAMPAIGN[flow.level - 1].name, &sim.tally, sim.tick);
  menu_note(0.8f, TextFormat("Next: %s", CAMPAIGN[flow.level].name));
}

/**
 * @brief Draw the results of the whole run
 *
 * @param none
 * @return none
 */
static void draw_ending(void) {
  ending_draw("The keep is dark again", &flow.total, flow.ticks);
  menu_note(0.8f, TextFormat("Rank: %s", ending_rank(&flow.total)));
}

/**
 * @brief Draw the level, the sparks, the HUD and the flashes
 *
 * @param c camera that already shakes
 * @return none
 */
static void draw_level(Camera3D c) {
  BeginMode3D(c), prof_begin("walls"), world_draw(&sim.level, c.position);
  prof_next("sprites"), sprites_draw(&sim, c.position);
  polish_sparks(&polish), EndMode3D();
  prof_next("hud"), hud_draw(&sim), polish_flash(&polish);
  prof_end();
}

/**
 * @brief Draw the level behind the menus while a run is going on
 *
 * @param none
 * @return none
 */
static void draw_game(void) {
  float angle = (float)settings.value[OPT_VIEW] * 5.0f;
  float alpha = shell.screen == SCR_PLAY ? ticker_alpha(&ticker) : 1.0f;
  Camera3D c = view_camera(&sim, last_eye, alpha, angle);
  if (sim.tick > 0 && (shell.playing || shell.screen == SCR_DEAD))
    draw_level(polish_camera(&polish, c));
}

/**
 * @brief Draw a page without a menu
 *
 * @param none
 * @return none
 */
static void draw_page(void) {
  if (shell.screen == SCR_INTRO)
    intro_draw(&intro);
  if (shell.screen == SCR_TALLY)
    draw_tally();
  if (shell.screen >= SCR_ENDING)
    shell.screen == SCR_ENDING ? draw_ending() : credits_draw(&credits);
}

/**
 * @brief Draw the menu, story, results or credits of the current screen
 *
 * @param none
 * @return none
 */
static void draw_screen(void) {
  if (shell.screen < SCR_INTRO)
    draw_menu();
  else
    draw_page();
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing(), ClearBackground(BLACK);
  draw_game(), draw_screen(), meter_draw();
  rlDrawRenderBatchActive(), meter_part(PART_DRAW);
  EndDrawing(), meter_part(PART_WAIT);
}

/**
 * @brief Hide the mouse while playing and show it in menus
 *
 * @param none
 * @return none
 */
static void update_cursor(void) {
  bool play = shell.screen == SCR_PLAY;
  if (play && !IsCursorHidden())
    DisableCursor();
  if (!play && IsCursorHidden())
    EnableCursor();
}

/**
 * @brief Everything that happens before the picture is drawn
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_screen(), update_cursor();
  meter_part(PART_UPDATE);
}

/**
 * @brief Read the options and keys, or use the start values
 *
 * @param none
 * @return none
 */
static void load_options(void) {
  settings_reset(&settings), settings_load(&settings, SETTINGS_FILE);
  binds_reset(&binds), binds_load(&binds, KEYS_FILE);
  apply_settings();
}

/**
 * @brief Open the window
 *
 * @param none
 * @return none
 */
static void open_window(void) {
  SetConfigFlags(FLAG_VSYNC_HINT);
  InitWindow(WIDTH, HEIGHT, VERSION_TITLE), SetExitKey(KEY_NULL);
  appicon_set("assets/icon.png");
  meter_loaded("window");
}

/**
 * @brief Open the window and load everything
 *
 * @param none
 * @return true when every file was found
 */
static bool start(void) {
  meter_load(), open_window();
  bool ok = audio_load();
  ok = polish_load() && ok, meter_loaded("sounds");
  ok = world_load() && ok, ok = sprites_load() && ok, ok = hud_load() && ok;
  meter_loaded("pictures"), load_options();
  return meter_loaded("options"), ok;
}

/**
 * @brief Free everything and close the window
 *
 * @param none
 * @return none
 */
static void stop(void) {
  hud_unload(), sprites_unload(), world_unload();
  polish_unload(), audio_unload();
  CloseWindow();
}

/**
 * @brief Remember the length of the last frame and look at the F3 key
 *
 * @param none
 * @return none
 */
static void measure(void) {
  meter_frame(GetFrameTime() * 1000.0f);
  if (IsKeyPressed(KEY_F3) && !waiting)
    meter_toggle();
}

/**
 * @brief Show one picture after the other until the player leaves
 *
 * @param none
 * @return none
 */
static void loop(void) {
  shell_go(&shell, SCR_TITLE);
  while (running && !WindowShouldClose())
    measure(), update(), draw();
}

/**
 * @brief Open the window and play until the player quits
 *
 * @param none
 * @return 0 on success, 1 when a file is missing
 */
static int play(void) {
  if (!manifest_ready(".", stderr))
    return 1;
  bool ok = running = start();
  loop();
  return stop(), ok && !failed ? 0 : 1;
}

int game_run(int argc, char **argv) {
  if (argc > 1 && strcmp(argv[1], "--check") == 0)
    return selfcheck_run();
  return play();
}
```

```c
// tests/appicon_test.c
#include "appicon.h"
#include "raylib.h"
#include <assert.h>
#include <stdio.h>

/**
 * @brief The picture has the right size, and the yellow K is in it
 *
 * @param none
 * @return none
 */
static void test_picture(void) {
  Image icon = LoadImage("assets/icon.png");
  assert(IsImageValid(icon) && icon.width == 256 && icon.height == 256);
  assert(GetImageColor(icon, 122, 170).r > 200);
  UnloadImage(icon);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_picture();
  assert(!appicon_set("assets/no-icon.png"));
  puts("appicon: the picture is right, a missing one is refused");
  return 0;
}
```

```c
// tests/icns_test.c
#include "icns.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Types in the test file, the last one is no picture.
#define TYPES 11
// Bytes of one entry in the test file: 8 in front and 4 of content.
#define ENTRY 12
// Bytes of the whole test file.
#define SIZE (8 + TYPES * ENTRY)

static const char *const TYPE[TYPES] = {"ic04", "ic05", "ic07", "ic08",
                                        "ic09", "ic10", "ic11", "ic12",
                                        "ic13", "ic14", "info"};
// The test file, and what was read from it.
static unsigned char bytes[SIZE];
static icon_t icons[ICNS_MAX];

/**
 * @brief Write four letters and a small number
 *
 * @param at place in the file
 * @param name four letters
 * @param size number below 256
 * @return none
 */
static void put(int at, const char *name, int size) {
  memcpy(bytes + at, name, 4);
  bytes[at + 7] = (unsigned char)size;
}

/**
 * @brief Make a correct file with eleven small entries
 *
 * @param none
 * @return none
 */
static void make(void) {
  memset(bytes, 0, SIZE);
  put(0, "icns", SIZE);
  for (int i = 0; i < TYPES; ++i)
    put(8 + i * ENTRY, TYPE[i], ENTRY);
}

/**
 * @brief Read the test file
 *
 * @param none
 * @return number of pictures, -1 for a damaged file
 */
static int read_all(void) { return icns_read(bytes, SIZE, icons, ICNS_MAX); }

/**
 * @brief Every picture is listed, and the entry "info" is not
 *
 * @param none
 * @return none
 */
static void test_good(void) {
  make(), assert(read_all() == 10);
  assert(strcmp(icons[0].type, "ic04") == 0 && icons[0].pixels == 16);
  assert(icons[5].pixels == 1024 && icons[5].bytes == ENTRY);
  assert(icns_complete(icons, 10) && icns_pixels("info") == 0);
}

/**
 * @brief A missing size is noticed, a missing double is not a problem
 *
 * @param none
 * @return none
 */
static void test_missing(void) {
  make(), put(8 + 7 * ENTRY, "none", ENTRY);
  assert(read_all() == 9 && !icns_complete(icons, 9));
  make(), put(8 + 6 * ENTRY, "none", ENTRY);
  assert(read_all() == 9 && icns_complete(icons, 9));
  assert(!icns_complete(icons, 0) && !icns_complete(icons, -1));
}

/**
 * @brief Wrong letters, wrong sizes and cut files are refused
 *
 * @param none
 * @return none
 */
static void test_damaged(void) {
  make(), bytes[0] = 'x', assert(read_all() == -1);
  make(), bytes[7] = SIZE - 1, assert(read_all() == -1);
  make(), bytes[8 + 7] = 0, assert(read_all() == -1);
  make(), bytes[8 + 7] = 255, assert(read_all() == -1);
  for (size_t n = 0; n < SIZE; ++n)
    make(), assert(icns_read(bytes, n, icons, ICNS_MAX) == -1);
}

/**
 * @brief The list is never filled past its end
 *
 * @param none
 * @return none
 */
static void test_room(void) {
  make(), strcpy(icons[3].type, "end");
  assert(icns_read(bytes, SIZE, icons, 3) == 3);
  assert(strcmp(icons[3].type, "end") == 0);
}

int main(void) {
  test_good(), test_missing(), test_damaged(), test_room();
  puts("icns: seven sizes, and damaged files are refused");
  return 0;
}
```

```c
// tests/plist_test.c
#include "plist.h"
#include "raylib.h"
#include "version.h"
#include <assert.h>
#include <string.h>

// File that the test writes.
#define PLIST "build/test_plist.txt"

/**
 * @brief The entries that macOS needs are there and fit the Makefile
 *
 * @param none
 * @return none
 */
static void test_values(void) {
  assert(strcmp(plist_value("CFBundleExecutable"), "kengine") == 0);
  assert(strcmp(plist_value("CFBundleIconFile"), "kENGINE") == 0);
  assert(strcmp(plist_value("CFBundlePackageType"), "APPL") == 0);
  assert(strcmp(plist_value("CFBundleVersion"), VERSION_TEXT) == 0);
  assert(strcmp(plist_value("CFBundleShortVersionString"), VERSION_TEXT) == 0);
  assert(strcmp(plist_value("NoSuchKey"), "") == 0);
}

/**
 * @brief The identifier has only letters, digits, dots and minus signs
 *
 * @param none
 * @return none
 */
static void test_identifier(void) {
  const char *all = "abcdefghijklmnopqrstuvwxyz"
                    "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-";
  const char *id = plist_value("CFBundleIdentifier");
  assert(strchr(id, '.') != NULL && strspn(id, all) == strlen(id));
}

/**
 * @brief No text has a character that means something in XML
 *
 * @param none
 * @return none
 */
static void test_plain(void) {
  int count;
  const plist_row_t *rows = plist_rows(&count);
  for (int i = 0; i < count; ++i)
    assert(strpbrk(rows[i].value, "<>&") == NULL && rows[i].value[0] != '\0');
}

/**
 * @brief Write the file
 *
 * @param none
 * @return none
 */
static void write_file(void) {
  FILE *f = fopen(PLIST, "w");
  assert(f != NULL);
  plist_print(f), fclose(f);
}

/**
 * @brief The file has every entry and is closed at the end
 *
 * @param none
 * @return none
 */
static void test_file(void) {
  write_file();
  char *text = LoadFileText(PLIST);
  assert(strstr(text, "<key>CFBundleName</key>\n  <string>kENGINE</string>"));
  assert(strcmp(strstr(text, "</dict>"), "</dict>\n</plist>\n") == 0);
  UnloadFileText(text);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_values(), test_identifier(), test_plain(), test_file();
  puts("plist: names, version and file are right");
  return 0;
}
```

```sh
#!/bin/sh
# pack/icon.sh
# Make an icon file from one picture of 1024 x 1024 pixels (macOS).
# Usage: sh pack/icon.sh picture.png build/kENGINE.icns
set -e
PICTURE=$1
ICON=$2
FOLDER="${ICON%.icns}.iconset"

shrink() {
  sips -z "$1" "$1" "$PICTURE" --out "$FOLDER/$2" >/dev/null
}

rm -rf "$FOLDER"
mkdir -p "$FOLDER"
for size in 16 32 128 256 512; do
  shrink "$size" "icon_${size}x${size}.png"
  shrink "$((size * 2))" "icon_${size}x${size}@2x.png"
done
iconutil -c icns "$FOLDER" -o "$ICON"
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
PACKING := build/mkplist build/iconinfo

# The icon, and the picture it is made from
ICON := build/kENGINE.icns
PICTURE ?= ../../kENGINE.png

# Phony targets
.PHONY: all clean run test report measure before review manifest release \
	check app doubleclick icon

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

# Check target: try every file without a window
check: $(BIN)
	./$(BIN) --check

# Icon rule: ten pictures in one file (macOS)
$(ICON): $(PICTURE) pack/icon.sh | build
	sh pack/icon.sh $(PICTURE) $(ICON)

# Icon target: make the icon and list what is inside
icon: $(ICON) build/iconinfo
	./build/iconinfo

# App target: put program, assets and Info.plist into one folder (macOS)
app: $(BIN) build/mkplist icon
	rm -rf $(APP)
	mkdir -p $(CONTENTS)/MacOS $(CONTENTS)/Resources
	cp $(BIN) $(CONTENTS)/MacOS/kengine
	cp -R assets $(CONTENTS)/Resources/
	rm -f $(CONTENTS)/Resources/assets/sfx/build.sh
	cp $(ICON) $(CONTENTS)/Resources/
	./build/mkplist > $(CONTENTS)/Info.plist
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
make icon
```

```text
ic12    64 pixels     6548 bytes
ic07   128 pixels    22815 bytes
ic13   256 pixels    80220 bytes
ic08   256 pixels    80220 bytes
ic04    16 pixels      634 bytes
ic14   512 pixels   297909 bytes
ic09   512 pixels   297909 bytes
ic05    32 pixels     2100 bytes
ic10  1024 pixels  1203216 bytes
ic11    32 pixels     2068 bytes
icon: ok
```

The order is the choice of `iconutil`. The whole file has 1,993,965 bytes, and more than half of them belong to the biggest picture.

`make app` now puts the icon into the bundle. Open the folder `build` in the Finder and look at `kENGINE.app`.

If your picture is somewhere else, say so: `make icon PICTURE=/path/to/picture.png`.

## Line by line

### `icon.sh`

`set -e` stops the script at the first command that fails. `${ICON%.icns}` is the name of the icon without its ending, so `build/kENGINE.icns` leads to the folder `build/kENGINE.iconset`.

`shrink` calls `sips`. The option `-z` wants the height and then the width, and both are the same here. The loop runs five times and calls `shrink` twice: once with the size and once with `size * 2` for the Retina picture. Five times two are the ten files of the table. `iconutil` packs them. It knows the names of the files and refuses a folder in which they are wrong.

### `appicon.c`

`#ifdef __APPLE__` splits the file. The first half is compiled on a Mac, the second one everywhere else. This is the kind of file where that is allowed: small, and with one job.

On a Mac, `objc_msgSend` sends every message. It must be told which values go in, so `ask_fn` and `tell_fn` describe the two forms we use. `ask` sends a message without a value and `tell` one with a value. `load_picture` makes a text from the path and a picture from the text. If there is no such picture, the answer is `NULL`, and `appicon_set` leaves the icon as it was. Otherwise the program itself, `NSApplication`, gets the message `setApplicationIconImage:`.

The other half loads the picture and gives it to raylib. `SetWindowIcon` wants four bytes for each pixel, and `ImageFormat` makes sure of that.

`open_window` in `game.c` calls `appicon_set` right after `InitWindow`. Without a window there is nothing that could have an icon.

The self-check from `0xEA` has to know the new picture too. In `selfcheck.c`, `PICTURES` is now 14, and `"icon"` stands at the end of the list `PICTURE`. We forgot this at first, and `tests/selfcheck_test.c` told us: it compares the list with the files that are really in `assets`.

### `icns_pixels`

`SIZES` says which type stands for which size. The letters are Apple's, and there is no rule behind them. A type that is not in the table gives 0. Our file has one of those: `info`, an entry with notes and no picture.

### `number`

It puts four bytes together. `<< 8` moves a number up by one byte, which multiplies it by 256. For the bytes 0, 0, 25, 148: 25 moved up by 8 is 6,400, and together with 148 that is 6,548.

### `entry`

It reads one label. `left` is the number of bytes from here to the end of the file. If fewer than 8 are left, there is no room for a label. Then come two questions about the size. It must be at least 8, because the label itself has 8 bytes. It must be at most `left`, because an entry cannot be longer than the rest of the file.

The first question looks harmless and is not. With a size of 0 the loop would jump forward by 0 bytes and read the same label forever.

### `keep` and `icns_read`

`keep` puts a picture at the end of the list. It skips entries without a picture and stops at `max`, so it never writes past the end of the list.

`icns_read` first looks at the 8 bytes in front: the letters `icns` and the size of the whole file. `count` is -1 for "damaged". The loop starts at byte 8 and moves on by `e.bytes`. One bad entry sets `count` to -1, and that ends the loop.

### `icns_complete`

The sizes are powers of two: 16, 32, 64 and so on. In binary each of them is a single 1 at its own place. `|=` collects those places in `seen`. At the end all seven must be there, and 16 + 32 + 64 + 128 + 256 + 512 + 1024 is 2032. A size that appears twice does no harm.

### `iconinfo.c`

`load` reads the file. The tool prints one line for each picture and returns 1 when a size is missing. `make icon` then stops, and so does `make app`, which needs the icon.

### The new pair in `plist.c`

`CFBundleIconFile` tells macOS which file in `Resources` is the icon. The ending `.icns` may be left out.

## Under the hood

- **Not all entries are PNG files.** The two smallest types, `ic04` and `ic05`, begin with the letters `ARGB` in our file. They hold raw colors that `iconutil` packed in its own way. Our reader does not mind, because it only reads labels.
- **The corners are not ours.** Our picture is a full square. We asked macOS 27 for the icon of the finished app, and it came back with round corners and a thin edge. The system does that by itself.
- **macOS remembers icons.** After a change the Finder may show the old one for a while. Copying the app to a new place helps.
- **Linux and Windows use other formats.** Linux takes PNG files, and Windows takes `.ico`. The taskbar gets its picture from `SetWindowIcon`, see above. Setting the icon of the file `kengine.exe` itself takes one more step that this book does not do.
- **The picture is not from Aseprite.** All pictures inside the game are. The icon is the title picture of the book.

## Testing

`tests/icns_test.c` needs no real icon. It builds a tiny file of 140 bytes with eleven entries and then breaks it in many ways:

- ten pictures are found, and `info` is not counted
- without the 64 pixel picture the icon is incomplete, and without one of the two 32 pixel pictures it is still complete
- wrong letters, a wrong file size, and entries of size 0 or 255 are refused
- the file is cut off after every possible number of bytes, 0 to 139, and each time it is refused
- a list with room for three gets three and not one more

`tests/appicon_test.c` checks that the picture for the Dock is there, has 256 x 256 pixels and a bright spot where the yellow K is, and that a missing picture is refused. We also tried it in a real window on the Mac and asked macOS for the icon before and after: first the general one, then the robot. The Windows and Linux half was compiled and not run.

We broke the icon reader twice. When a size of 0 was accepted, the test did not come to its end. When the size 64 was no longer demanded, the test failed.

## Common mistakes

- **Starting with a small picture.** 256 pixels blown up to 1024 look soft.
- **Fine details.** They turn into gray at 16 pixels.
- **Wrong names in the iconset.** `iconutil` wants exactly the names in the table.
- **Forgetting `CFBundleIconFile`.** The icon is in the bundle, and nobody looks at it.
- **Trusting a size that was read from a file.** Check it before you jump.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make icon` ends with `icon: ok`.
- You can say why ten files have only seven sizes.
- You know what the four letters and four bytes in front of each picture mean.
- The app in the Finder shows the robot.
- `make run` shows the robot in the Dock or in the taskbar.

## Exercises

1. The four size bytes of an entry are 0, 1, 0, 8. How long is it?
2. Change `icon.sh` so that the 512 sizes are missing. What does `make icon` say?
3. Print how many percent of the file each picture takes.
4. Make a second source picture for the small sizes, with a big K and nothing else, and use it for 16 and 32.

## Answers

1. 1 * 65,536 + 0 * 256 + 8 = 65,544 bytes, label included.
2. The sizes 16 to 256 are there, and 512 is still there as the Retina picture of 256. 1024 is missing, so it says `icon: FAILED`.
3. In `print`, add `100.0 * icons[i].bytes / size` and give the function `size` as an argument.
4. Give `icon.sh` a third argument and let `shrink` choose the picture by its size. Remember that `icon_16x16@2x.png` has 32 pixels.

## What you learned

- An icon file is a row of pictures with labels.
- Retina screens need every size twice.
- A format with labels can be read without understanding the content.
- Sizes that come from a file must be checked first.

## Next

[Lesson 0xEC - Asset Paths](chapter-0xEC-asset-paths.md): now the app has a face, and it still cannot find its own files. We repair that, and we give saves a proper home.
