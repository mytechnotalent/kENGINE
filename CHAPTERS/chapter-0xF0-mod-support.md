# Lesson 0xF0 - Mod Support

> **Before you start:** [Lesson 0xEF - Packaging Milestone](chapter-0xEF-packaging-milestone.md)
>
> **Goal:** let players change the game without touching our files. A folder with pictures, sounds or maps in it, put into the right place, replaces the originals. That folder may come from a stranger, so we also build a guard: no mod can make the game read a file outside of its own folder.
>
> **Files:** [`lessons/0xF0-mod-support/`](../lessons/0xF0-mod-support/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. `F3` shows and hides the measurements.

## What you need

- Lesson `0xEF` finished
- Any program that draws PNG pictures or saves OGG sounds, if you want to make a mod of your own

## New words

| Word | Meaning |
| --- | --- |
| mod | short for modification: files that change a game |
| user folder | the folder of the game in your home folder, with saves and options |
| absolute path | a file name that starts at the root of the disk, such as `/etc/hosts` |
| `..` | the name for "one folder up" |
| symbolic link | a small file that only says "look over there" |
| hard link | a second name for the same file |
| to trust | to use something without checking it |
| fallback | what is used when the first choice does not work |

## One question before every file

Until now `LoadTexture("assets/tiles.png")` loaded the picture of the walls. A mod wants another picture there. We could copy the picture of the mod over ours, but then ours would be lost, and the seal of the app from `0xEE` would break.

It is better to ask first. Before the game loads a file, it calls `mods_file("assets/tiles.png")`. The answer is the name of the file to load:

| Mods | Answer for `assets/tiles.png` |
| --- | --- |
| none | `assets/tiles.png` |
| `night` has a `tiles.png` | `.../mods/night/tiles.png` |
| `night` and `snow` both have one | `.../mods/night/tiles.png`, because n comes before s |
| `night` has one that is damaged | the one of `snow`, and without `snow` ours |

Our own file is always the fallback. So a bad mod can make the game look strange, but the game never stops because of it.

## Never leave the folder

A mod is a folder from a stranger. What could go wrong? Imagine a file name that comes from a mod, and the mod says:

```text
../../../../secret.txt
```

Each `..` goes up one folder. If the game glued that to the folder of the mod, it would open a file of yours. So we allow only names that can mean nothing but "inside":

- letters, digits, `_`, `-`, `.` and `/` and nothing else. That already removes `\\`, `:`, `~` and `%`
- no part of the name may be empty or begin with a dot. That removes `/etc/passwd` (the first part is empty), `..`, `./a`, `a//b` and hidden files
- at most 95 letters

Look at `maps/../../secret.txt`, letter by letter. `maps/` is fine. Then comes a `.` right after a `/`, and the check says no. It never has to understand what `..` does.

## Names are not enough: links

There is a second trick, and it needs no strange name. A mod could contain a *symbolic link* called `tiles.png` that points to your diary. The name is perfect, but opening it opens the diary.

So we also ask the disk. The usual question, `stat`, follows the link and describes the diary. `lstat` describes the link itself. We ask with `lstat` about each folder on the way and about the file at the end, and refuse every link.

A *hard link* is trickier. It is a second name for the same file, and no name is the "real" one. But the disk counts names. A normal file has 1. If the count is 2 or more, the file has another name somewhere, and we refuse it as well.

## The right shape

A file that is inside the folder can still be nonsense. The code cuts `grunt.png` into 8 by 4 pictures. With another size it would cut in the wrong places. So a picture must be a PNG with exactly the size of the original. A sound must be a real sound of at most 10 seconds, a map must load, and no file may be larger than 4 megabytes.

## The code

```text
src/
  modcheck.h, modcheck.c       <- new: does a file fit?
  mods.h, mods.c               <- new: the list of mods, and which file to use
  safepath.h, safepath.c       <- new: finds files inside a folder, never outside
  audio.c                      <- changed: sounds through mods_file
  flow.c                       <- changed: maps through mods_file
  game.h, game.c               <- changed: --mods, --no-mods, a note in the title
  hud.c                        <- changed: weapon pictures through mods_file
  polish_draw.c                <- changed: step sound through mods_file
  sprites.c                    <- changed: enemy pictures through mods_file
  version.h                    <- changed: 1.1.0
  world.c                      <- changed: wall pictures through mods_file
tests/
  loaders_test.sh              <- new: nobody forgets mods_file
  modrun_test.sh               <- new: the real program with a mod
  mods_test.c                  <- new: order, misfits and links
  safepath_test.c              <- new: every way out of the folder
  build_test.sh                <- changed: works with every version
  missing_test.sh              <- changed: uses a home of its own
Makefile                       <- changed: all tests run in a home of their own
build.sh                       <- changed: the trial run has a home of its own
changes.txt                    <- changed: version 1.1.0
```

These files in `src/` did not change. Each one was explained in the lesson on the right:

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
| `world.h` | draws walls, floors and ceilings | `0xC1` |
| `item.h`, `item.c` | picking things up | `0xC2` |
| `sprites.h` | draws enemies and items | `0xC2` |
| `arms.h`, `arms.c` | weapons and ammunition | `0xC3` |
| `shot.h`, `shot.c` | bullets, rockets, fireballs | `0xC3` |
| `hud.h` | status bar and weapon picture | `0xC3` |
| `view.h`, `view.c` | camera and the order of drawing | `0xC3` |
| `enemy.h`, `enemy.c` | what enemies do | `0xC4` |
| `audio.h` | plays the sounds | `0xC5` |
| `bot.h`, `bot.c` | a program that plays | `0xC5` |
| `flow.h` | the run through the levels | `0xC7` |
| `intro.h`, `intro.c` | the typed story | `0xC8` |
| `menu.h`, `menu.c` | moving through and drawing menus | `0xC8`, `0xC9` |
| `settings.h`, `settings.c` | the options and their file | `0xCA` |
| `binds.h`, `binds.c` | the keys and their file | `0xCB` |
| `codec.h`, `codec.c` | numbers to bytes and back, checksum | `0xCC` |
| `savegame.h`, `savegame.c` | the whole game as a file | `0xCC`, `0xDE`, `0xEC` |
| `ending.h`, `ending.c` | results of a level and of the run | `0xCD` |
| `main.c` | hands the command line to `game_run` | `0xC0`, `0xEA` |
| `polish.h`, `polish.c` | shaking, flashes, sparks and footsteps | `0xDA` |
| `polish_draw.h` | draws and plays them | `0xDA` |
| `notes.h`, `notes.c` | turns the changes into release notes | `0xDD` |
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
| `plist.h`, `plist.c` | turns name, version and icon into an `Info.plist` | `0xEA` |
| `appicon.h`, `appicon.c` | icon in the Dock or the taskbar | `0xEB` |
| `icns.h`, `icns.c` | lists the pictures in an icon file | `0xEB` |
| `paths.h`, `paths.c` | finds the assets and the user folder | `0xEC` |
| `libs.h`, `libs.c` | finds libraries other computers lack | `0xED` |
| `parcel.h`, `parcel.c` | name and checksum of a release | `0xEE` |
| `selfcheck.h`, `selfcheck.c` | checks the files, and lets the bot play | `0xEA`, `0xEF` |

```c
// src/modcheck.h
#ifndef MODCHECK_H
#define MODCHECK_H

// Largest picture, sound and map in bytes.
#define MOD_FILE_MAX (4 * 1024 * 1024)
// Longest sound in seconds.
#define MOD_SECONDS 10.0f

/**
 * @brief Whether a file can take the place of a file of the game
 *
 * A picture must have the size of the original, a sound must be short, and a
 * map must load.
 *
 * @param original file of the game
 * @param path file that wants to replace it
 * @return NULL when it fits, otherwise the reason
 */
const char *modcheck_problem(const char *original, const char *path);

#endif // MODCHECK_H
```

```c
// src/modcheck.c
#include "modcheck.h"
#include "level.h"
#include "raylib.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// Bytes at the start of a PNG file up to its height.
#define PNG_HEAD 24

/**
 * @brief Width and height in pixels
 */
typedef struct {
  uint32_t w; // Width.
  uint32_t h; // Height.
} size2_t;

// Map that is being tried.
static level_t level;

/**
 * @brief Read a number of four bytes, highest byte first, as PNG stores it
 *
 * @param b bytes
 * @return number
 */
static uint32_t big(const uint8_t *b) {
  return (uint32_t)b[0] << 24 | (uint32_t)b[1] << 16 | (uint32_t)b[2] << 8 |
         b[3];
}

/**
 * @brief Read the size of a picture from its first bytes
 *
 * Nothing is unpacked, so a small file cannot fill the memory.
 *
 * @param path PNG file
 * @return size, 0 by 0 when it is no PNG file
 */
static size2_t picture_size(const char *path) {
  uint8_t b[PNG_HEAD] = {0};
  FILE *f = fopen(path, "rb");
  size_t n = f != NULL ? fread(b, 1, sizeof(b), f) : 0;
  bool ok = f != NULL && fclose(f) == 0 && n == sizeof(b) &&
            memcmp(b, "\x89PNG\r\n\x1a\n", 8) == 0;
  return ok ? (size2_t){big(b + 16), big(b + 20)} : (size2_t){0, 0};
}

/**
 * @brief Check a picture
 *
 * @param original picture of the game
 * @param path picture of the mod
 * @return NULL or the reason
 */
static const char *check_picture(const char *original, const char *path) {
  size2_t want = picture_size(original), have = picture_size(path);
  if (have.w != want.w || have.h != want.h)
    return TextFormat("must be a PNG of %u by %u pixels", want.w, want.h);
  Image image = LoadImage(path);
  bool ok = IsImageValid(image);
  return UnloadImage(image), ok ? NULL : "is a damaged picture";
}

/**
 * @brief Length of a sound
 *
 * @param path sound file
 * @return seconds, 0 when it cannot be loaded
 */
static float seconds_of(const char *path) {
  Wave w = LoadWave(path);
  float s = IsWaveValid(w) ? (float)w.frameCount / (float)w.sampleRate : 0.0f;
  return UnloadWave(w), s;
}

/**
 * @brief Check a sound
 *
 * @param path sound of the mod
 * @return NULL or the reason
 */
static const char *check_sound(const char *path) {
  float s = seconds_of(path);
  if (s > MOD_SECONDS)
    return "is longer than 10 seconds";
  return s > 0.0f ? NULL : "is no sound in the OGG format";
}

/**
 * @brief Check a map
 *
 * @param path map of the mod
 * @return NULL or the reason
 */
static const char *check_map(const char *path) {
  return level_load(&level, path) ? NULL : tiled_error_name(level.map.error);
}

/**
 * @brief Check a file by the kind of the original
 *
 * @param original file of the game
 * @param path file of the mod
 * @return NULL or the reason
 */
static const char *check_kind(const char *original, const char *path) {
  if (IsFileExtension(original, ".png"))
    return check_picture(original, path);
  if (IsFileExtension(original, ".ogg"))
    return check_sound(path);
  return IsFileExtension(original, ".json") ? check_map(path) : "is not used";
}

const char *modcheck_problem(const char *original, const char *path) {
  if (GetFileLength(path) > MOD_FILE_MAX)
    return "is larger than 4 megabytes";
  return check_kind(original, path);
}
```

```c
// src/mods.h
#ifndef MODS_H
#define MODS_H

#include <stdio.h>

// Folder of the mods inside the user folder.
#define MODS_FOLDER "mods"
// Most mods, and longest name with its end.
#define MODS_MAX 16
#define MODS_NAME 32

/**
 * @brief Find the mods in a folder
 *
 * Every folder in it is one mod. They are used in the order of the alphabet,
 * and the first one that has a file wins. Nothing is ever written.
 *
 * @param folder folder with the mods, need not exist
 * @param log receives a line for everything that is refused, may be NULL
 * @return number of mods
 */
int mods_open(const char *folder, FILE *log);

/**
 * @brief Forget all mods, so that the game uses its own files
 *
 * @param none
 * @return none
 */
void mods_close(void);

/**
 * @brief Number of mods in use
 *
 * @param none
 * @return count
 */
int mods_count(void);

/**
 * @brief Name of a mod
 *
 * @param i number, 0 to mods_count() - 1
 * @return name of its folder
 */
const char *mods_name(int i);

/**
 * @brief File to load instead of a file of the game
 *
 * A file that leaves the folder of the mod, or does not fit, is refused and
 * named in the log. The next mod or the game itself takes its place.
 *
 * @param asset file of the game such as "assets/tiles.png"
 * @return the file to load, valid until the next call
 */
const char *mods_file(const char *asset);

/**
 * @brief Print every mod and every file of the game it replaces
 *
 * @param out receives the lines
 * @return number of replaced files
 */
int mods_report(FILE *out);

#endif // MODS_H
```

```c
// src/mods.c
#include "mods.h"
#include "manifest.h"
#include "modcheck.h"
#include "raylib.h"
#include "safepath.h"
#include <stdlib.h>
#include <string.h>

// Every file of the game begins with this. Mods leave it out.
#define ASSETS "assets/"

// Folder of all mods and the names of the mods in it.
static char home[SAFE_PATH];
static char names[MODS_MAX][MODS_NAME];
static int count;
// Receives what is refused.
static FILE *notes;

/**
 * @brief Say why something is not used
 *
 * @param mod name of the mod
 * @param file file in it, empty for the mod itself
 * @param why reason
 * @return none
 */
static void refuse(const char *mod, const char *file, const char *why) {
  if (notes != NULL)
    fprintf(notes, "mod %s: %s %s\n", mod, file, why);
}

/**
 * @brief Remember one mod
 *
 * @param name name of its folder
 * @return NULL, or why there is no room for it
 */
static const char *keep(const char *name) {
  if (count == MODS_MAX)
    return "is one too many";
  if (strlen(name) >= MODS_NAME)
    return "has a name that is too long";
  return strcpy(names[count++], name), NULL;
}

/**
 * @brief Take one folder as a mod
 *
 * @param name name of the folder
 * @return none
 */
static void take(const char *name) {
  char path[SAFE_PATH];
  safe_t s = safepath_folder(home, name, path);
  const char *why = s == SAFE_OK ? keep(name) : safepath_text(s);
  if (why != NULL)
    refuse(name, "it", why);
}

/**
 * @brief Order for qsort: by the alphabet
 *
 * @param a first path
 * @param b second path
 * @return negative when a comes first
 */
static int by_name(const void *a, const void *b) {
  return strcmp(*(char *const *)a, *(char *const *)b);
}

/**
 * @brief Look at everything in the folder, in the order of the alphabet
 *
 * @param none
 * @return none
 */
static void take_all(void) {
  FilePathList l = LoadDirectoryFiles(home);
  qsort(l.paths, l.count, sizeof(l.paths[0]), by_name);
  for (unsigned i = 0; i < l.count; ++i)
    if (GetFileName(l.paths[i])[0] != '.')
      take(GetFileName(l.paths[i]));
  UnloadDirectoryFiles(l);
}

int mods_open(const char *folder, FILE *log) {
  mods_close(), notes = log;
  snprintf(home, sizeof(home), "%s", folder);
  if (DirectoryExists(home))
    take_all();
  return count;
}

void mods_close(void) { count = 0, home[0] = '\0'; }

int mods_count(void) { return count; }

const char *mods_name(int i) { return names[i]; }

/**
 * @brief Find a file in one mod
 *
 * @param mod name of the mod
 * @param name name of the file in it
 * @param out receives the file, SAFE_PATH bytes
 * @return SAFE_OK, or why it cannot be used
 */
static safe_t find(const char *mod, const char *name, char *out) {
  char root[SAFE_PATH];
  safe_t s = safepath_folder(home, mod, root);
  return s == SAFE_OK ? safepath_file(root, name, out) : s;
}

/**
 * @brief Look for a file in one mod and check it
 *
 * @param mod name of the mod
 * @param asset file of the game
 * @param out receives the file of the mod, SAFE_PATH bytes
 * @return true when it is there and fits
 */
static bool offer(const char *mod, const char *asset, char *out) {
  const char *name = asset + strlen(ASSETS), *why = NULL;
  safe_t s = find(mod, name, out);
  if (s != SAFE_MISSING)
    why = s == SAFE_OK ? modcheck_problem(asset, out) : safepath_text(s);
  why != NULL ? refuse(mod, name, why) : (void)0;
  return s == SAFE_OK && why == NULL;
}

const char *mods_file(const char *asset) {
  static char path[SAFE_PATH];
  bool ours = strncmp(asset, ASSETS, strlen(ASSETS)) == 0;
  for (int i = 0; ours && i < count; ++i)
    if (offer(names[i], asset, path))
      return path;
  return asset;
}

/**
 * @brief Print one file when a mod replaces it
 *
 * @param asset file of the game
 * @param out receives the line
 * @return 1 when it is replaced, 0 otherwise
 */
static int print_file(const char *asset, FILE *out) {
  const char *file = mods_file(asset);
  if (file == asset)
    return 0;
  return fprintf(out, "%s <- %s\n", asset, file + strlen(home) + 1), 1;
}

/**
 * @brief Print the names of all mods
 *
 * @param out receives the lines
 * @return none
 */
static void print_mods(FILE *out) {
  for (int i = 0; i < count; ++i)
    fprintf(out, "mod %d: %s\n", i + 1, names[i]);
}

int mods_report(FILE *out) {
  static manifest_t m;
  int n = 0, files = manifest_load(&m, MANIFEST_FILE) ? m.count : 0;
  print_mods(out);
  for (int i = 0; i < files; ++i)
    n += print_file(m.list[i].path, out);
  return fprintf(out, "replaced: %d of %d files\n", n, files), n;
}
```

```c
// src/safepath.h
#ifndef SAFEPATH_H
#define SAFEPATH_H

#include <stdbool.h>
#include <stddef.h>

// Longest name inside a folder, and longest full name, with the end.
#define SAFE_NAME 96
#define SAFE_PATH 1024

/**
 * @brief What a name inside a folder leads to
 */
typedef enum {
  SAFE_OK,      // A normal file or folder that belongs to the root.
  SAFE_MISSING, // Nothing there.
  SAFE_BAD,     // The name itself is not allowed.
  SAFE_LINK,    // A link, which may lead anywhere.
  SAFE_KIND,    // A folder instead of a file, or the other way round.
} safe_t;

/**
 * @brief Whether a name can only mean something inside a folder
 *
 * Allowed are letters, digits, '_', '-', '.' and '/'. No part between two
 * slashes may be empty or begin with a dot. That excludes "/etc/passwd",
 * "../save", "C:\\file" and hidden files.
 *
 * @param name name such as "maps/level1.json"
 * @return true when the name is harmless on every system
 */
bool safepath_name(const char *name);

/**
 * @brief Find a file inside a folder without ever leaving it
 *
 * Every folder on the way is looked at. A link anywhere is refused.
 *
 * @param root folder that must not be left
 * @param name name inside of it
 * @param out receives the full name, SAFE_PATH bytes, empty unless SAFE_OK
 * @return SAFE_OK for a file that may be read
 */
safe_t safepath_file(const char *root, const char *name, char *out);

/**
 * @brief The same for a folder
 *
 * @param root folder that must not be left
 * @param name name inside of it
 * @param out receives the full name, SAFE_PATH bytes, empty unless SAFE_OK
 * @return SAFE_OK for a real folder
 */
safe_t safepath_folder(const char *root, const char *name, char *out);

/**
 * @brief Words for a result
 *
 * @param s result
 * @return text such as "is a link"
 */
const char *safepath_text(safe_t s);

#endif // SAFEPATH_H
```

```c
// src/safepath.c
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#include "safepath.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/stat.h>
#endif

/**
 * @brief What the disk has under a name
 */
typedef enum {
  FOUND_NOTHING, // No such name.
  FOUND_FILE,    // A normal file with one name.
  FOUND_FOLDER,  // A folder.
  FOUND_LINK,    // A link, or a file with a second name elsewhere.
} found_t;

// Words by safe_t.
static const char *const TEXT[] = {"is fine", "is missing",
                                   "has a name that is not allowed",
                                   "is a link", "is not the right kind"};

/**
 * @brief Whether a letter may stand in a name
 *
 * @param c letter
 * @return true for letters, digits, '_', '-', '.' and '/'
 */
static bool plain(char c) {
  return c != '\0' && (isalnum((unsigned char)c) || strchr("_-./", c) != NULL);
}

/**
 * @brief Whether a letter may follow another one
 *
 * @param before letter before it, '/' at the start of a name
 * @param c letter
 * @return false for an empty part and for a part that begins with a dot
 */
static bool follows(char before, char c) {
  return plain(c) && (before != '/' || (c != '/' && c != '.'));
}

bool safepath_name(const char *name) {
  size_t n = strlen(name);
  bool ok = n > 0 && n < SAFE_NAME && name[n - 1] != '/';
  for (size_t i = 0; ok && i < n; ++i)
    ok = follows(i == 0 ? '/' : name[i - 1], name[i]);
  return ok;
}

#ifdef _WIN32
/**
 * @brief Ask Windows about a name without following a link
 *
 * @param path full name
 * @return what is there
 */
static found_t look(const char *path) {
  DWORD a = GetFileAttributesA(path);
  if (a == INVALID_FILE_ATTRIBUTES)
    return FOUND_NOTHING;
  if (a & FILE_ATTRIBUTE_REPARSE_POINT)
    return FOUND_LINK;
  return a & FILE_ATTRIBUTE_DIRECTORY ? FOUND_FOLDER : FOUND_FILE;
}
#else
/**
 * @brief Ask the disk about a name without following a link
 *
 * @param path full name
 * @return what is there
 */
static found_t look(const char *path) {
  struct stat st;
  if (lstat(path, &st) != 0)
    return FOUND_NOTHING;
  if (S_ISDIR(st.st_mode))
    return FOUND_FOLDER;
  return S_ISREG(st.st_mode) && st.st_nlink == 1 ? FOUND_FILE : FOUND_LINK;
}
#endif

/**
 * @brief Compare what is there with what should be there
 *
 * @param have what the disk has
 * @param want FOUND_FILE or FOUND_FOLDER
 * @return result
 */
static safe_t judge(found_t have, found_t want) {
  if (have == FOUND_NOTHING || have == FOUND_LINK)
    return have == FOUND_LINK ? SAFE_LINK : SAFE_MISSING;
  return have == want ? SAFE_OK : SAFE_KIND;
}

/**
 * @brief Look at every folder on the way and at the end
 *
 * @param path full name, cut at each slash for a moment
 * @param from where the name inside the root begins
 * @param want FOUND_FILE or FOUND_FOLDER
 * @return first problem, or SAFE_OK
 */
static safe_t walk(char *path, size_t from, found_t want) {
  safe_t s = SAFE_OK;
  char *cut = strchr(path + from, '/');
  for (; s == SAFE_OK && cut != NULL; cut = strchr(cut + 1, '/'))
    *cut = '\0', s = judge(look(path), FOUND_FOLDER), *cut = '/';
  return s == SAFE_OK ? judge(look(path), want) : s;
}

/**
 * @brief Find a file or a folder
 *
 * @param root folder that must not be left
 * @param name name inside of it
 * @param out receives the full name
 * @param want FOUND_FILE or FOUND_FOLDER
 * @return result
 */
static safe_t find(const char *root, const char *name, char *out,
                   found_t want) {
  int n = snprintf(out, SAFE_PATH, "%s/%s", root, name);
  bool ok = root[0] != '\0' && safepath_name(name) && n < SAFE_PATH;
  safe_t s = ok ? walk(out, strlen(root) + 1, want) : SAFE_BAD;
  out[0] = s == SAFE_OK ? out[0] : '\0';
  return s;
}

safe_t safepath_file(const char *root, const char *name, char *out) {
  return find(root, name, out, FOUND_FILE);
}

safe_t safepath_folder(const char *root, const char *name, char *out) {
  return find(root, name, out, FOUND_FOLDER);
}

const char *safepath_text(safe_t s) { return TEXT[s]; }
```

```c
// src/audio.c
#include "audio.h"
#include "mods.h"
#include "raylib.h"

// Number of sounds: four weapons, ten events and the menu click.
#define SOUNDS 15
// First sound that belongs to an event.
#define FIRST_EVENT 4
// Sound of the menu.
#define CLICK 14

// Files. From FIRST_EVENT on, in the order of the event_t bits after EV_SHOT.
static const char *const FILES[SOUNDS] = {
    "assets/sfx/pistol.ogg",   "assets/sfx/shotgun.ogg",
    "assets/sfx/chaingun.ogg", "assets/sfx/launcher.ogg",
    "assets/sfx/empty.ogg",    "assets/sfx/hit.ogg",
    "assets/sfx/kill.ogg",     "assets/sfx/hurt.ogg",
    "assets/sfx/pickup.ogg",   "assets/sfx/door.ogg",
    "assets/sfx/denied.ogg",   "assets/sfx/boom.ogg",
    "assets/sfx/secret.ogg",   "assets/sfx/teleport.ogg",
    "assets/sfx/click.ogg"};
// Loaded sounds.
static Sound sounds[SOUNDS];

bool audio_load(void) {
  bool ok = true;
  InitAudioDevice();
  for (int i = 0; i < SOUNDS; ++i)
    sounds[i] = LoadSound(mods_file(FILES[i])),
    ok = ok && IsSoundValid(sounds[i]);
  return ok;
}

void audio_unload(void) {
  for (int i = 0; i < SOUNDS; ++i)
    UnloadSound(sounds[i]);
  CloseAudioDevice();
}

void audio_volume(int volume) {
  for (int i = 0; i < SOUNDS; ++i)
    SetSoundVolume(sounds[i], (float)volume / 10.0f);
}

void audio_events(unsigned events, int weapon) {
  if (events & 1u)
    PlaySound(sounds[weapon]);
  for (int i = FIRST_EVENT; i < CLICK; ++i)
    if (events >> (i - FIRST_EVENT + 1) & 1u)
      PlaySound(sounds[i]);
}

void audio_click(void) { PlaySound(sounds[CLICK]); }
```

```c
// src/flow.c
#include "flow.h"
#include "mods.h"
#include <string.h>

void flow_new(flow_t *f, int skill) {
  memset(f, 0, sizeof(*f));
  f->skill = skill;
}

bool flow_enter(const flow_t *f, sim_t *s) {
  if (f->level < 0 || f->level >= CAMPAIGN_COUNT ||
      !sim_load(s, mods_file(CAMPAIGN[f->level].file), f->skill))
    return false;
  if (f->carrying)
    sim_carry(s, &f->carry);
  return true;
}

/**
 * @brief Add the counters of one level to the totals
 *
 * @param t totals
 * @param l counters of the level
 * @return none
 */
static void add(tally_t *t, const tally_t *l) {
  t->kills += l->kills, t->enemies += l->enemies;
  t->items += l->items, t->item_total += l->item_total;
  t->secrets += l->secrets, t->secret_total += l->secret_total;
  t->score += l->score;
}

bool flow_finish(flow_t *f, const sim_t *s) {
  add(&f->total, &s->tally);
  f->ticks += s->tick;
  f->carry = s->player, f->carrying = true;
  return ++f->level < CAMPAIGN_COUNT;
}
```

```c
// src/game.h
#ifndef GAME_H
#define GAME_H

/**
 * @brief Run the game until the player quits, or only check it
 *
 * With the word --check no window opens. The program tries every file it
 * needs, prints the result and ends. With --mods it lists the mods and what
 * they replace. With --no-mods it plays without them.
 *
 * @param argc number of words on the command line
 * @param argv the words, the first one is the program
 * @return 0 on success, 1 when a file is missing
 */
int game_run(int argc, char **argv);

#endif // GAME_H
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
#include "paths.h"
#include "meter.h"
#include "mods.h"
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
// Files in the user folder.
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
  settings_save(&settings, paths_user(SETTINGS_FILE));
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
 * @param path file of the slot
 * @return none
 */
static void use_slot(command_t command, const char *path) {
  if (command == CMD_SAVE)
    note = save_write(path, &flow, &sim) ? "Saved" : "Not saved!";
  else if (save_read(path, &flow, &sim))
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
    use_slot(command, paths_user(save_path(row)));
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
 * @brief Give the picked action a key and store all keys
 *
 * @param key raylib key
 * @return none
 */
static void take_key(int key) {
  binds_set(&binds, (action_t)shell.pick, key);
  binds_save(&binds, paths_user(KEYS_FILE));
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
    take_key(key);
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
  settings_reset(&settings),
      settings_load(&settings, paths_user(SETTINGS_FILE));
  binds_reset(&binds), binds_load(&binds, paths_user(KEYS_FILE));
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
  appicon_set(mods_file("assets/icon.png"));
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
  note = mods_count() > 0 ? "Playing with mods" : "";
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
  bool ok = running = start();
  loop();
  return stop(), ok && !failed ? 0 : 1;
}

/**
 * @brief Whether the first word of the command line is a certain one
 *
 * @param argc number of words
 * @param argv words
 * @param word word to look for
 * @return true when it is there
 */
static bool asked(int argc, char **argv, const char *word) {
  return argc > 1 && strcmp(argv[1], word) == 0;
}

/**
 * @brief Find the mods, unless the command line forbids it
 *
 * @param argc number of words
 * @param argv words
 * @return none
 */
static void open_mods(int argc, char **argv) {
  if (!asked(argc, argv, "--no-mods"))
    mods_open(paths_user(MODS_FOLDER), stderr);
}

/**
 * @brief Do something without a window when the command line asks for it
 *
 * The files of the game are checked before anything in the user folder is
 * touched, so a broken game leaves no folder behind.
 *
 * @param argc number of words
 * @param argv words
 * @return exit code, -1 when the game should be played
 */
static int run_tool(int argc, char **argv) {
  if (asked(argc, argv, "--check"))
    return selfcheck_run();
  if (!manifest_ready(".", stderr))
    return 1;
  open_mods(argc, argv);
  return asked(argc, argv, "--mods") ? mods_report(stdout), 0 : -1;
}

int game_run(int argc, char **argv) {
  SetTraceLogLevel(LOG_NONE), paths_start();
  int code = run_tool(argc, argv);
  if (code >= 0)
    return code;
  SetTraceLogLevel(LOG_INFO);
  return play();
}
```

```c
// src/hud.c
#include "hud.h"
#include "mods.h"
#include <math.h>

// Seconds each kick picture stays.
#define KICK_TIME 0.07f
// Window height the sizes below are made for.
#define BASE_HEIGHT 720.0f
// Height of the status bar.
#define BAR 72.0f

// Files in the order of weapon_id_t.
static const char *const FILES[WEAPON_COUNT] = {
    "assets/pistol.png", "assets/shotgun.png", "assets/chaingun.png",
    "assets/launcher.png"};
// Colors of the red, blue and yellow key.
static const Color KEYS[3] = {
    {255, 0, 0, 255}, {0, 85, 255, 255}, {255, 255, 0, 255}};
// Weapon sheets.
static Texture2D sheets[WEAPON_COUNT];

bool hud_load(void) {
  bool ok = true;
  for (int i = 0; i < WEAPON_COUNT; ++i)
    sheets[i] = LoadTexture(mods_file(FILES[i])), ok = ok && sheets[i].id != 0;
  return ok;
}

void hud_unload(void) {
  for (int i = 0; i < WEAPON_COUNT; ++i)
    UnloadTexture(sheets[i]);
}

int hud_frame(const player_t *p) {
  float since = WEAPONS[p->weapon].cooldown - p->cooldown;
  int f = 1 + (int)(since / KICK_TIME);
  return p->cooldown <= 0.0f || f > 3 ? 0 : f;
}

/**
 * @brief Window size compared to the size the HUD is made for
 *
 * @param none
 * @return factor, 1 for a window 720 pixels high
 */
static float scale(void) { return (float)GetScreenHeight() / BASE_HEIGHT; }

/**
 * @brief Height of the weapon above the status bar while walking
 *
 * @param walk distance walked, doubled
 * @return offset in picture pixels, negative is up
 */
static float dip_at(float walk) { return fabsf(cosf(walk)) * 8.0f - 232.0f; }

/**
 * @brief Draw the weapon above the status bar
 *
 * @param s simulation
 * @return none
 */
static void draw_weapon(const sim_t *s) {
  float k = scale() * 1.5f, walk = (s->player.pos.x + s->player.pos.y) * 2.0f;
  float x = (float)GetScreenWidth() / 2.0f + (sinf(walk) * 10.0f - 256.0f) * k;
  float y = (float)GetScreenHeight() - BAR * scale(), dip = dip_at(walk);
  Rectangle from = {512.0f * (float)hud_frame(&s->player), 0, 512, 256};
  Rectangle to = {x, y + dip * k, 512.0f * k, 256.0f * k};
  DrawTexturePro(sheets[s->player.weapon], from, to, (Vector2){0}, 0, WHITE);
}

/**
 * @brief Draw a number with a label under it
 *
 * @param at position from the left, 0 to 1
 * @param label label
 * @param value number
 * @param c color of the number
 * @return none
 */
static void draw_value(float at, const char *label, int value, Color c) {
  float k = scale(), y = (float)GetScreenHeight() - BAR * k;
  int x = (int)(at * (float)GetScreenWidth());
  DrawText(TextFormat("%d", value), x, (int)(y + 8 * k), (int)(40 * k), c);
  DrawText(label, x, (int)(y + 50 * k), (int)(16 * k), LIGHTGRAY);
}

/**
 * @brief Draw the keys the player carries
 *
 * @param p player
 * @return none
 */
static void draw_keys(const player_t *p) {
  float k = scale(), y = (float)GetScreenHeight() - (BAR - 14.0f) * k;
  Rectangle r = {(float)GetScreenWidth() * 0.86f, y, 28.0f * k, 40.0f * k};
  for (int i = 0; i < 3; ++i, r.x += 40.0f * k)
    p->keys[i] ? DrawRectangleRec(r, KEYS[i])
               : DrawRectangleLinesEx(r, 2.0f, GRAY);
}

/**
 * @brief Draw the dark strip behind the numbers
 *
 * @param none
 * @return none
 */
static void draw_strip(void) {
  int h = (int)(BAR * scale()), y = GetScreenHeight() - h;
  DrawRectangle(0, y, GetScreenWidth(), h, (Color){20, 20, 24, 255});
}

/**
 * @brief Draw the numbers on the status bar
 *
 * @param s simulation
 * @param w weapon in hand
 * @return none
 */
static void draw_bar(const sim_t *s, const weapon_def_t *w) {
  const player_t *p = &s->player;
  int hp = (int)ceilf(p->health.hp);
  draw_value(0.04f, w->name, p->ammo[w->ammo], GOLD);
  draw_value(0.24f, "health", hp, hp > 25 ? RAYWHITE : RED);
  draw_value(0.44f, "armor", (int)p->health.armor, SKYBLUE);
  draw_value(0.64f, "score", s->tally.score, RAYWHITE);
}

/**
 * @brief Draw the crosshair and the message
 *
 * @param s simulation
 * @return none
 */
static void draw_view(const sim_t *s) {
  int x = GetScreenWidth() / 2, y = GetScreenHeight() / 2;
  int size = (int)(26 * scale()), left = x - MeasureText(s->message, size) / 2;
  DrawRectangle(x - 7, y - 1, 14, 2, Fade(WHITE, 0.7f));
  DrawRectangle(x - 1, y - 7, 2, 14, Fade(WHITE, 0.7f));
  if (s->message_time > 0.0f)
    DrawText(s->message, left, size, size, GOLD);
}

void hud_draw(const sim_t *s) {
  draw_weapon(s);
  draw_strip();
  draw_bar(s, &WEAPONS[s->player.weapon]);
  draw_keys(&s->player);
  draw_view(s);
}
```

```c
// src/polish_draw.c
#include "polish_draw.h"
#include "mods.h"

// Side of a new spark in units.
#define SPARK_SIZE 0.03f
// The flashes never cover more than this part of the picture.
#define RED_COVER 0.45f
#define WHITE_COVER 0.6f

// Sound of one foot.
static Sound foot;

bool polish_load(void) {
  foot = LoadSound(mods_file("assets/sfx/step.ogg"));
  return IsSoundValid(foot);
}

void polish_unload(void) { UnloadSound(foot); }

void polish_volume(int volume) { SetSoundVolume(foot, (float)volume / 10.0f); }

void polish_sound(const polish_t *p) {
  if (p->footstep)
    PlaySound(foot);
}

void polish_sparks(const polish_t *p) {
  for (const spark_t *k = p->sparks; k < p->sparks + SPARK_MAX; ++k) {
    float part = k->life / SPARK_TIME, size = part * SPARK_SIZE;
    if (part > 0.0f)
      DrawCube(k->pos, size, size, size, ColorLerp(RED, YELLOW, part));
  }
}

void polish_flash(const polish_t *p) {
  int w = GetScreenWidth(), h = GetScreenHeight();
  DrawRectangle(0, 0, w, h, Fade(RED, p->red * RED_COVER));
  DrawRectangle(0, 0, w, h, Fade(WHITE, p->white * WHITE_COVER));
}
```

```c
// src/sprites.c
#include "sprites.h"
#include "mods.h"
#include "raymath.h"
#include "rlgl.h"
#include "world.h"
#include <math.h>
#include <stdlib.h>

// Enemy pictures, one per kind from K_GRUNT to K_BOSS.
#define ENEMIES (K_BOSS - K_GRUNT + 1)
// Item pictures in one row.
#define ITEMS (K_ROCKET - K_MEDKIT + 1)
// Steps per walking picture.
#define WALK_TICKS 9
// How long the attack picture stays, in seconds.
#define FLASH_TIME 0.55f
// Part of an enemy picture that the body fills, and the space below it.
#define BODY_PART 0.8f
#define FOOT_PART 0.0625f

/**
 * @brief One thing to draw and how far away it is
 */
typedef struct {
  const ent_t *e; // Thing.
  float d;        // Distance.
} entry_t;

// Enemy files in the order of kind_t, then the items.
static const char *const FILES[ENEMIES + 1] = {
    "assets/grunt.png",  "assets/hound.png", "assets/imp.png",
    "assets/gunner.png", "assets/brute.png", "assets/warlock.png",
    "assets/boss.png",   "assets/items.png"};
// Corners of a picture: left or right, top or bottom.
static const float AT[4][2] = {{0, 1}, {1, 1}, {1, 0}, {0, 0}};
// Enemy sheets, then the item sheet.
static Texture2D sheets[ENEMIES + 1];
// Things of the current frame, sorted from far to near.
static entry_t order[ENT_MAX];

bool sprites_load(void) {
  bool ok = true;
  for (int i = 0; i <= ENEMIES; ++i)
    sheets[i] = LoadTexture(mods_file(FILES[i])), ok = ok && sheets[i].id != 0;
  return ok;
}

void sprites_unload(void) {
  for (int i = 0; i <= ENEMIES; ++i)
    UnloadTexture(sheets[i]);
}

int sprites_frame(const ent_t *e, int tick) {
  float since = KINDS[e->kind].cooldown - e->timer;
  if (e->dead || e->hurt > 0.0f)
    return e->dead ? 7 : 6;
  if (e->timer > 0.0f && since < FLASH_TIME)
    return e->wind > 0.0f ? 4 : 5;
  return e->awake ? tick / WALK_TICKS % 4 : 0;
}

/**
 * @brief Direction to the right of the line from the viewer to a thing
 *
 * @param base thing
 * @param eye viewer
 * @return unit direction, flat on the map
 */
static Vector3 right_of(Vector3 base, Vector3 eye) {
  Vector2 to = Vector2Normalize((Vector2){base.x - eye.x, base.z - eye.z});
  return (Vector3){-to.y, 0.0f, to.x};
}

/**
 * @brief Send one corner of an upright picture to the graphics card
 *
 * @param uv part of the sheet
 * @param base middle of the lower edge
 * @param right unit direction to the right
 * @param size width and height
 * @param at corner in the picture: 0 left or 1 right, 0 top or 1 bottom
 * @return none
 */
static void corner(Rectangle uv, Vector3 base, Vector3 right, float size,
                   const float at[2]) {
  Vector3 p = Vector3Add(base, Vector3Scale(right, (at[0] - 0.5f) * size));
  rlTexCoord2f(uv.x + at[0] * uv.width, uv.y + at[1] * uv.height);
  rlVertex3f(p.x, p.y + (1.0f - at[1]) * size, p.z);
}

/**
 * @brief Draw an upright picture that always faces the viewer
 *
 * @param t sheet
 * @param uv part of the sheet, 0 to 1
 * @param base middle of the lower edge
 * @param size width and height in units
 * @param eye viewer
 * @return none
 */
static void billboard(Texture2D t, Rectangle uv, Vector3 base, float size,
                      Vector3 eye) {
  float c = world_light(Vector3Distance(base, eye));
  rlSetTexture(t.id), rlBegin(RL_QUADS), rlColor4f(c, c, c, 1.0f);
  for (int i = 0; i < 4; ++i)
    corner(uv, base, right_of(base, eye), size, AT[i]);
  rlEnd(), rlSetTexture(0);
}

/**
 * @brief Draw one enemy
 *
 * @param s simulation
 * @param e enemy
 * @param eye viewer
 * @return none
 */
static void draw_enemy(const sim_t *s, const ent_t *e, Vector3 eye) {
  int f = sprites_frame(e, s->tick);
  float size = KINDS[e->kind].height / BODY_PART;
  Rectangle uv = {(float)(f % 4) / 4.0f, (float)(f / 4) / 2.0f, 0.25f, 0.5f};
  Vector3 base = {e->pos.x, e->z - size * FOOT_PART, e->pos.y};
  billboard(sheets[e->kind - K_GRUNT], uv, base, size, eye);
}

/**
 * @brief Draw one item or projectile
 *
 * @param e thing
 * @param eye viewer
 * @return none
 */
static void draw_item(const ent_t *e, Vector3 eye) {
  bool flies = e->kind >= K_FIREBALL;
  float size = flies ? 0.5f : 0.7f;
  Rectangle uv = {(float)(e->kind - K_MEDKIT) / ITEMS, 0, 1.0f / ITEMS, 1};
  Vector3 base = {e->pos.x, flies ? e->z - size / 2.0f : e->z, e->pos.y};
  billboard(sheets[ENEMIES], uv, base, size, eye);
}

/**
 * @brief Order for qsort: far things first
 *
 * @param a first entry
 * @param b second entry
 * @return negative when a is farther
 */
static int farther(const void *a, const void *b) {
  float x = ((const entry_t *)a)->d, y = ((const entry_t *)b)->d;
  return (x < y) - (x > y);
}

/**
 * @brief Collect everything to draw
 *
 * @param s simulation
 * @param eye viewer
 * @return number of entries
 */
static int collect(const sim_t *s, Vector3 eye) {
  int n = 0;
  for (const ent_t *e = s->ents; e < s->ents + ENT_MAX; ++e)
    if (e->kind != K_NONE)
      order[n++] = (entry_t){e, hypotf(e->pos.x - eye.x, e->pos.y - eye.z)};
  return n;
}

void sprites_draw(const sim_t *s, Vector3 eye) {
  int n = collect(s, eye);
  qsort(order, (size_t)n, sizeof(order[0]), farther);
  for (int i = 0; i < n; ++i)
    kind_is_enemy(order[i].e->kind) ? draw_enemy(s, order[i].e, eye)
                                    : draw_item(order[i].e, eye);
}
```

```c
// src/version.h
#ifndef VERSION_H
#define VERSION_H

// The version is written here and nowhere else.
// Major: raise it when old save files can no longer be loaded.
#define VERSION_MAJOR 1
// Minor: raise it for something new, and set the patch back to 0.
#define VERSION_MINOR 1
// Patch: raise it when a release only fixes bugs.
#define VERSION_PATCH 0

// Turn a number into text. Two steps, so that the macro is replaced first.
#define VERSION_QUOTE(n) #n
#define VERSION_WORD(n) VERSION_QUOTE(n)

// The version as text, such as "1.1.0".
#define VERSION_TEXT                                                           \
  VERSION_WORD(VERSION_MAJOR)                                                  \
  "." VERSION_WORD(VERSION_MINOR) "." VERSION_WORD(VERSION_PATCH)
// Title of the window.
#define VERSION_TITLE "kENGINE " VERSION_TEXT

#endif // VERSION_H
```

```c
// src/world.c
#include "world.h"
#include "mods.h"
#include "raymath.h"
#include "shape.h"
#include <string.h>

// Distance at which light has faded.
#define FADE 20.0f
// Smallest brightness.
#define DARKEST 0.12f
// Place of the colors among the buffers of a mesh.
#define COLORS 3

// Tile picture, drawn with the normal shader of raylib.
static Material material;
// Triangles of the level, and the level they were made from.
static shape_t shape;
static level_t drawn;
// The same triangles in the memory of the graphics card.
static Mesh mesh;

bool world_load(void) {
  Texture2D tiles = LoadTexture(mods_file("assets/tiles.png"));
  SetTextureFilter(tiles, TEXTURE_FILTER_POINT);
  material = LoadMaterialDefault();
  SetMaterialTexture(&material, MATERIAL_MAP_DIFFUSE, tiles);
  return tiles.id != 0;
}

/**
 * @brief Free the triangles on the graphics card
 *
 * The arrays belong to shape, so UnloadMesh must not free them.
 *
 * @param none
 * @return none
 */
static void unload_mesh(void) {
  mesh.vertices = mesh.texcoords = NULL, mesh.colors = NULL;
  if (mesh.vboId != NULL)
    UnloadMesh(mesh);
  mesh = (Mesh){0};
}

void world_unload(void) {
  unload_mesh(), shape_free(&shape);
  UnloadMaterial(material);
}

float world_light(float d) { return Clamp(1.0f - d / FADE, DARKEST, 1.0f); }

int world_corners(void) { return shape.count; }

/**
 * @brief Copy the triangles to the graphics card
 *
 * @param none
 * @return none
 */
static void send_mesh(void) {
  unload_mesh();
  mesh.vertexCount = shape.count, mesh.triangleCount = shape.count / 3;
  mesh.vertices = (float *)shape.pos, mesh.texcoords = (float *)shape.uv;
  mesh.colors = (unsigned char *)shape.color;
  UploadMesh(&mesh, true);
}

/**
 * @brief Whether the triangles fit the level as it is now
 *
 * @param l level
 * @return false after another level was loaded and while something moves
 */
static bool current(const level_t *l) {
  return memcmp(drawn.live, l->live, sizeof(l->live)) == 0 &&
         memcmp(&drawn.map, &l->map, sizeof(l->map)) == 0;
}

/**
 * @brief Collect all triangles of a level that has changed and send them
 *
 * @param l level
 * @param eye viewer
 * @return none
 */
static void renew(const level_t *l, Vector3 eye) {
  memcpy(&drawn, l, sizeof(drawn)), shape_build(&shape, l);
  shape_light(&shape, eye);
  shape.count > 0 ? send_mesh() : unload_mesh();
}

/**
 * @brief Send only the light, for a level that has not changed
 *
 * @param eye viewer
 * @return none
 */
static void relight(Vector3 eye) {
  shape_light(&shape, eye);
  int size = shape.count * (int)sizeof(Color);
  if (size > 0)
    UpdateMeshBuffer(mesh, COLORS, shape.color, size, 0);
}

void world_draw(const level_t *l, Vector3 eye) {
  current(l) ? relight(eye) : renew(l, eye);
  if (shape.count > 0)
    DrawMesh(mesh, material, MatrixIdentity());
}
```

```sh
#!/bin/sh
# tests/loaders_test.sh
# Every picture and sound must be loaded through mods_file, or a mod could not
# replace it. The checks in selfcheck.c and modcheck.c look at files directly.
set -eu
bad=$(grep -nE 'Load(Texture|Sound)\(' src/*.c | grep -v 'mods_file(' || true)
[ -z "$bad" ] || { echo "loaded without mods_file: $bad"; exit 1; }
echo "loaders: every picture and sound asks the mods first"
```

```sh
#!/bin/sh
# tests/modrun_test.sh
# Start the real program with a user folder of its own and ask it for the mods.
# No window opens. The real user folder is never touched.
set -eu
HOUSE=$PWD/build/modrun
rm -rf "$HOUSE" && mkdir -p "$HOUSE"
case $(uname -s) in
Darwin) USER_FOLDER="$HOUSE/Library/Application Support/kENGINE" ;;
Linux) USER_FOLDER="$HOUSE/.local/share/kENGINE" ;;
*) USER_FOLDER="$HOUSE/kENGINE" ;;
esac

ask() { env HOME="$HOUSE" XDG_DATA_HOME= APPDATA="$HOUSE" ./kengine --mods 2>&1; }

fail() {
  echo "mod run: $*"
  exit 1
}

ask | grep -q "^replaced: 0 of" || fail "mods out of nowhere"
mkdir -p "$USER_FOLDER/mods/swap/sfx"
cp assets/sfx/boom.ogg "$USER_FOLDER/mods/swap/sfx/click.ogg"
ln -s "$PWD/changes.txt" "$USER_FOLDER/mods/swap/tiles.png"
ask >build/modrun.txt
cat build/modrun.txt
grep -q "assets/sfx/click.ogg <- swap/sfx/click.ogg" build/modrun.txt ||
  fail "the sound is not replaced"
grep -q "mod swap: tiles.png is a link" build/modrun.txt ||
  fail "the link is not refused"
grep -q "replaced: 1 of" build/modrun.txt || fail "wrong number of files"
```

```c
// tests/mods_test.c
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#include "mods.h"
#include "flow.h"
#include "raylib.h"
#include <assert.h>
#include <string.h>
#ifndef _WIN32
#include <unistd.h>
#endif

// Folder with the mods of the test, and the file that receives complaints.
#define FOLDER "build/mods"
#define LOG "build/mods.log"

// Run and level for the test with a map.
static flow_t flow;
static sim_t sim;
// Receives complaints.
static FILE *complaints;

/**
 * @brief Copy a file into a mod
 *
 * @param from file
 * @param to name below the folder with the mods
 * @return none
 */
static void copy(const char *from, const char *to) {
  int size;
  char path[256];
  snprintf(path, sizeof(path), "%s/%s", FOLDER, to);
  unsigned char *data = LoadFileData(from, &size);
  assert(data != NULL && MakeDirectory(GetDirectoryPath(path)) == 0);
  assert(SaveFileData(path, data, size)), UnloadFileData(data);
}

/**
 * @brief Write a picture into a mod
 *
 * @param to name below the folder with the mods
 * @param w width
 * @param h height
 * @return none
 */
static void paint(const char *to, int w, int h) {
  Image i = GenImageColor(w, h, RED);
  MakeDirectory(FOLDER "/first/maps"), MakeDirectory(FOLDER "/second");
  assert(ExportImage(i, TextFormat("%s/%s", FOLDER, to))), UnloadImage(i);
}

/**
 * @brief Whether the file for an asset comes from a certain place
 *
 * @param asset file of the game
 * @param from name below the folder with the mods, NULL for the game itself
 * @return true when it does
 */
static bool comes(const char *asset, const char *from) {
  const char *file = mods_file(asset);
  if (from == NULL)
    return file == asset;
  return strcmp(file, TextFormat("%s/%s", FOLDER, from)) == 0;
}

/**
 * @brief Whether the complaints name a reason
 *
 * @param text words to look for
 * @return true when they do
 */
static bool said(const char *text) {
  fflush(complaints);
  char *all = LoadFileText(LOG);
  bool found = all != NULL && strstr(all, text) != NULL;
  return UnloadFileText(all), found;
}

/**
 * @brief Without mods every file is the one of the game
 *
 * @param none
 * @return none
 */
static void test_none(void) {
  assert(mods_open("build/no-such-folder", NULL) == 0);
  assert(comes("assets/tiles.png", NULL) && mods_count() == 0);
  assert(mods_open("", NULL) == 0 && comes("assets/tiles.png", NULL));
}

/**
 * @brief The first mod in the alphabet wins, the second fills the gaps
 *
 * @param none
 * @return none
 */
static void test_order(void) {
  paint("first/tiles.png", 512, 512), paint("second/tiles.png", 512, 512);
  copy("assets/items.png", "second/items.png");
  assert(mods_open(FOLDER, complaints) == 2 && comes("assets/boss.png", NULL));
  assert(strcmp(mods_name(0), "first") == 0);
  assert(comes("assets/tiles.png", "first/tiles.png"));
  assert(comes("assets/items.png", "second/items.png"));
}

/**
 * @brief Pictures that do not fit are refused, the next mod gets its turn
 *
 * @param none
 * @return none
 */
static void test_pictures(void) {
  paint("first/items.png", 64, 64), copy("changes.txt", "first/boss.png");
  assert(comes("assets/items.png", "second/items.png"));
  assert(said("first: items.png must be a PNG of"));
  assert(comes("assets/boss.png", NULL) && said("first: boss.png must be"));
}

/**
 * @brief Sounds and maps that do not fit are refused
 *
 * @param none
 * @return none
 */
static void test_misfits(void) {
  copy("changes.txt", "first/sfx/door.ogg");
  copy("changes.txt", "first/maps/level2.json");
  assert(comes("assets/sfx/door.ogg", NULL) && said("door.ogg is no sound"));
  assert(comes("assets/maps/level2.json", NULL) && said("level2.json missing"));
}

/**
 * @brief A sound and a map of a mod reach the game
 *
 * @param none
 * @return none
 */
static void test_play(void) {
  copy("assets/sfx/boom.ogg", "first/sfx/click.ogg");
  copy("assets/maps/level2.json", "first/maps/level1.json");
  assert(comes("assets/sfx/click.ogg", "first/sfx/click.ogg"));
  assert(flow_enter(&flow, &sim) && sim.level.map.width == 32);
  mods_close();
  assert(flow_enter(&flow, &sim) && sim.level.map.width == 28);
}

/**
 * @brief Nobody can ask for a file outside of a mod
 *
 * @param none
 * @return none
 */
static void test_outside(void) {
  copy("assets/tiles.png", "outside.png"), mods_open(FOLDER, complaints);
  assert(FileExists(FOLDER "/first/../outside.png"));
  assert(comes("assets/../outside.png", NULL) && said("not allowed"));
  assert(comes("/etc/passwd", NULL) && comes("changes.txt", NULL));
  assert(mods_count() == 2 && said("outside.png: it is not the right kind"));
}

#ifndef _WIN32
/**
 * @brief Links inside of a mod and a linked mod are refused
 *
 * @param none
 * @return none
 */
static void test_links(void) {
  assert(symlink("../../../assets/grunt.png", FOLDER "/first/grunt.png") == 0);
  assert(symlink("../../assets", FOLDER "/zlinked") == 0);
  assert(FileExists(FOLDER "/first/grunt.png"));
  assert(mods_open(FOLDER, complaints) == 2 && said("zlinked: it is a link"));
  assert(comes("assets/grunt.png", NULL) && said("grunt.png is a link"));
}
#else
/**
 * @brief Making links needs special rights on Windows, so nothing is tested
 *
 * @param none
 * @return none
 */
static void test_links(void) { puts("mods: links NOT TESTED"); }
#endif

/**
 * @brief The report names exactly the files that are replaced
 *
 * @param none
 * @return none
 */
static void test_report(void) {
  assert(mods_open(FOLDER, NULL) == 2);
  assert(mods_report(complaints) == 4);
  assert(said("assets/tiles.png <- first/tiles.png"));
  assert(said("assets/items.png <- second/items.png"));
}

/**
 * @brief Remove what an earlier run has left behind
 *
 * @param none
 * @return none
 */
static void sweep(void) {
  remove(FOLDER "/first/grunt.png"), remove(FOLDER "/zlinked");
  MakeDirectory(FOLDER);
  FilePathList l = LoadDirectoryFilesEx(FOLDER, NULL, true);
  for (unsigned i = 0; i < l.count; ++i)
    remove(l.paths[i]);
  UnloadDirectoryFiles(l);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE), sweep();
  complaints = fopen(LOG, "w"), assert(complaints != NULL);
  test_none(), test_order(), test_pictures(), test_misfits(), test_play();
  test_outside(), test_links(), test_report();
  puts("mods: right files replaced, misfits, outsiders and links refused");
  return fclose(complaints);
}
```

```c
// tests/safepath_test.c
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#include "safepath.h"
#include "raylib.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifndef _WIN32
#include <unistd.h>
#endif

// Folder that must not be left, and a file next to it.
#define BOX "build/safe"
#define ROOT "build/safe/root"
#define SECRET "build/safe/secret.txt"

// Names that must be refused, whatever the disk looks like.
static const char *const BAD[] = {"",
                                  "/etc/passwd",
                                  "//server/file",
                                  "..",
                                  "../secret.txt",
                                  "maps/../../secret.txt",
                                  "maps/..",
                                  "./a.txt",
                                  "maps/./a.txt",
                                  "maps//a.txt",
                                  "maps/",
                                  ".hidden",
                                  "..\\secret.txt",
                                  "maps\\a.txt",
                                  "C:/secret.txt",
                                  "C:secret.txt",
                                  "~/secret.txt",
                                  "a b.txt",
                                  "a\n.txt",
                                  "%2e%2e/secret.txt",
                                  "caf\xc3\xa9.txt"};
// Names that are fine.
static const char *const GOOD[] = {"a.txt", "maps/level1.json", "sfx/a-b_C.ogg",
                                   "a..b", "x/y/z"};

/**
 * @brief Every bad name is refused before the disk is asked
 *
 * @param none
 * @return none
 */
static void test_bad(void) {
  char out[SAFE_PATH];
  for (size_t i = 0; i < sizeof(BAD) / sizeof(BAD[0]); ++i) {
    assert(!safepath_name(BAD[i]));
    assert(safepath_file(ROOT, BAD[i], out) == SAFE_BAD && out[0] == '\0');
  }
}

/**
 * @brief Good names are accepted up to the longest one
 *
 * @param none
 * @return none
 */
static void test_good(void) {
  char full[SAFE_NAME + 1];
  for (size_t i = 0; i < sizeof(GOOD) / sizeof(GOOD[0]); ++i)
    assert(safepath_name(GOOD[i]));
  memset(full, 'a', SAFE_NAME), full[SAFE_NAME] = '\0';
  assert(!safepath_name(full) && safepath_name(full + 1));
}

/**
 * @brief Make the folder, a file inside and a secret outside
 *
 * @param none
 * @return none
 */
static void build(void) {
  assert(MakeDirectory(ROOT "/maps") == 0);
  assert(SaveFileText(ROOT "/maps/a.txt", "inside"));
  assert(SaveFileText(SECRET, "outside"));
}

/**
 * @brief Files and folders are told apart, and missing ones are noticed
 *
 * @param none
 * @return none
 */
static void test_disk(void) {
  char out[SAFE_PATH];
  assert(safepath_folder(ROOT, "maps", out) == SAFE_OK);
  assert(safepath_file(ROOT, "maps", out) == SAFE_KIND);
  assert(safepath_file(ROOT, "maps/b.txt", out) == SAFE_MISSING);
  assert(safepath_file(ROOT, "maps/a.txt/b", out) == SAFE_KIND);
  assert(safepath_file(ROOT, "maps/a.txt", out) == SAFE_OK);
}

/**
 * @brief Without a root nothing is found, not even in the folder "/"
 *
 * @param none
 * @return none
 */
static void test_root(void) {
  char out[SAFE_PATH], root[SAFE_PATH];
  assert(safepath_file("", "etc/passwd", out) == SAFE_BAD);
  memset(root, 'r', sizeof(root)), root[sizeof(root) - 1] = '\0';
  assert(safepath_file(root, "a.txt", out) == SAFE_BAD && out[0] == '\0');
}

#ifndef _WIN32
/**
 * @brief Expect a name inside the folder to be refused as a link
 *
 * @param name name
 * @return none
 */
static void expect_link(const char *name) {
  char out[SAFE_PATH];
  assert(safepath_name(name));
  assert(safepath_file(ROOT, name, out) == SAFE_LINK && out[0] == '\0');
}

/**
 * @brief A linked file and a linked folder are refused
 *
 * Both really lead to the secret, which the test proves first.
 *
 * @param none
 * @return none
 */
static void test_signs(void) {
  unlink(ROOT "/file"), unlink(ROOT "/up"), unlink(ROOT "/twin");
  assert(symlink("../secret.txt", ROOT "/file") == 0);
  assert(symlink("..", ROOT "/up") == 0);
  assert(FileExists(ROOT "/file") && FileExists(ROOT "/up/secret.txt"));
  expect_link("file"), expect_link("up/secret.txt");
}

/**
 * @brief A second name for the secret is refused, too
 *
 * It is made last. As long as it exists, the secret counts as linked, and the
 * other test could not fail.
 *
 * @param none
 * @return none
 */
static void test_links(void) {
  test_signs();
  assert(link(SECRET, ROOT "/twin") == 0);
  expect_link("twin"), unlink(ROOT "/twin");
}
#else
/**
 * @brief Making links needs special rights on Windows, so nothing is tested
 *
 * @param none
 * @return none
 */
static void test_links(void) { puts("safepath: links NOT TESTED"); }
#endif

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  build(), test_bad(), test_good(), test_disk(), test_root(), test_links();
  puts("safepath: 21 bad names, two kinds of links and a twin are refused");
  return 0;
}
```

```sh
#!/bin/sh
# tests/build_test.sh
# Test build.sh on what is already built: the package is complete, comes out the
# same twice, and is refused when something is wrong. Everything happens in a
# copy, so the files of the lesson are never touched.
set -eu

BOX=build/build_test
rm -rf "$BOX" && mkdir -p "$BOX/build" "$BOX/src"
cp -R assets kengine changes.txt build.sh "$BOX"
cp src/version.h "$BOX/src"
cp build/manifest build/relnotes "$BOX/build"
cd "$BOX"

fail() {
  echo "build script: $*"
  exit 1
}

sh build.sh pack >first.txt || fail "it does not pack"
package=$(echo build/release/kengine-*.tar.gz)
sum=$(echo build/release/kengine-*.sha256)
tar -tzf "$package" | sed 's|^[^/]*/||' | LC_ALL=C sort >packed.txt
{
  cut -d ' ' -f 3 assets/manifest.txt
  printf '%s\n' assets/manifest.txt kengine RELEASE_NOTES.md
} | LC_ALL=C sort >wanted.txt
cmp -s packed.txt wanted.txt || fail "wrong files in the package"

cp "$sum" first.sha256
sleep 1
touch assets/tiles.png
sh build.sh pack >/dev/null
cmp -s "$sum" first.sha256 || fail "two packages differ"

# refused <reason>: the script fails, says why and leaves no package.
refused() {
  code=0
  sh build.sh pack >refused.txt 2>&1 || code=$?
  [ "$code" -ne 0 ] || fail "it accepts: $1"
  grep -q "$1" refused.txt || fail "it does not say: $1"
  [ ! -e "$package" ] || fail "a package was left behind: $1"
}

cp assets/tiles.png kept.png
printf 'x' >>assets/tiles.png
refused "changed: assets/tiles.png"
cp kept.png assets/tiles.png
mv kengine good
printf '#!/bin/sh\nexit 0\n' >kengine
refused "the packaged program answers 0"
mv good kengine
sed 's/MINOR [0-9]*/MINOR 7/' src/version.h >other.h && mv other.h src/version.h
refused "the program was not built as version 1.7.0"

sh build.sh nonsense >/dev/null 2>&1 && fail "it accepts any word"
echo "build script: complete, repeatable, and strict"
```

```sh
#!/bin/sh
# tests/missing_test.sh
# Start the real program in a folder where files are missing or damaged. It must
# name the file and return a failure code. It never gets as far as a window.
set -eu

BOX=build/missing_test
rm -rf "$BOX" && mkdir -p "$BOX"
cp -R kengine assets "$BOX"
cd "$BOX"
# A home that does not exist yet. It must not exist afterwards either.
export HOME="$PWD/home" XDG_DATA_HOME= APPDATA="$PWD/home"

# expect <text>: the program fails and says exactly this.
expect() {
  code=0
  said=$(./kengine 2>&1) || code=$?
  if [ "$code" -ne 1 ] || [ "$said" != "$1" ]; then
    echo "missing: wanted code 1 and '$1', got code $code and '$said'"
    exit 1
  fi
  echo "missing: code $code, $said"
}

mv assets/maps/level3.json kept
expect "missing: assets/maps/level3.json"
printf ' ' >assets/maps/level3.json
expect "changed: assets/maps/level3.json"
mv kept assets/maps/level3.json
rm assets/manifest.txt
expect "missing or damaged: assets/manifest.txt"
if [ -e home ]; then
  echo "missing: a broken game made a folder in the home of the player"
  exit 1
fi
```

```sh
#!/bin/sh
# build.sh
# Make a release of the game: build it, test it, pack it, try the package.
#
#   sh build.sh         do everything
#   sh build.sh pack    only pack and try what is already built
#
# Any failure ends the script and leaves no package behind.
set -eu
cd "$(dirname "$0")"

# The version comes from the one place that knows it.
number() { sed -n "s/^#define VERSION_$1 //p" src/version.h; }
VERSION=$(number MAJOR).$(number MINOR).$(number PATCH)
NAME=kengine-$VERSION-$(uname -s)-$(uname -m)
OUT=build/release
STRICT="-std=c11 -O2 -Wall -Wextra -Wpedantic -Werror"
# Every file gets this date, so that equal files make equal packages.
DATE=202601010000

# A package exists only when all went well, whatever goes wrong.
trap '[ $? -eq 0 ] || rm -f "$OUT/$NAME.tar.gz"' EXIT

step() { echo "== $*"; }

stop() {
  echo "build: $*" >&2
  exit 1
}

check_tools() {
  step "tools"
  for tool in make tar gzip sed; do
    command -v "$tool" >/dev/null || stop "$tool is not installed"
  done
}

compile() {
  step "build and test with warnings as errors"
  make clean >/dev/null
  make CFLAGS="$STRICT" all test build/manifest build/relnotes >build.log 2>&1 ||
    { tail -20 build.log; stop "see build.log"; }
  rm build.log
}

# Copy the program and exactly the files of the manifest.
collect() {
  step "collect $NAME"
  rm -rf "$OUT" && mkdir -p "$OUT/$NAME/assets"
  cp kengine assets/manifest.txt "$OUT/$NAME"
  mv "$OUT/$NAME/manifest.txt" "$OUT/$NAME/assets"
  while read -r _ _ path; do
    mkdir -p "$OUT/$NAME/$(dirname "$path")"
    cp "$path" "$OUT/$NAME/$path"
  done <assets/manifest.txt
  ./build/relnotes >/dev/null || stop "changes.txt does not fit the version"
  grep -q "$VERSION" build/RELEASE_NOTES.md ||
    stop "the program was not built as version $VERSION"
  cp build/RELEASE_NOTES.md "$OUT/$NAME"
  ./build/manifest "$OUT/$NAME" || stop "assets do not fit the manifest"
}

# Same order, same date, same rights, no user name.
pack() {
  step "pack"
  find "$OUT/$NAME" -type d -exec chmod 755 {} +
  find "$OUT/$NAME" -type f -exec chmod 644 {} +
  chmod 755 "$OUT/$NAME/kengine"
  find "$OUT/$NAME" -exec env TZ=UTC touch -t "$DATE" {} +
  if tar --version | grep -q bsdtar; then
    nobody="--uid 0 --gid 0 --uname root --gname root"
  else
    nobody="--owner=root:0 --group=root:0"
  fi
  (cd "$OUT" && find "$NAME" -type f | LC_ALL=C sort >files.txt &&
    tar -cf "$NAME.tar" --format ustar $nobody -T files.txt &&
    gzip -n -9 "$NAME.tar" && rm files.txt)
}

# Unpack the package somewhere else, and start the program without one map. It
# has to complain, which proves that it starts at all, without a window.
try() {
  step "try the package"
  mkdir "$OUT/try" && tar -xzf "$OUT/$NAME.tar.gz" -C "$OUT/try"
  ./build/manifest "$OUT/try/$NAME" || stop "the package is damaged"
  rm "$OUT/try/$NAME/assets/maps/level1.json"
  code=0
  home=$PWD/$OUT/try/home # never the real one
  said=$(cd "$OUT/try/$NAME" &&
    env HOME="$home" XDG_DATA_HOME= APPDATA="$home" ./kengine 2>&1) || code=$?
  [ "$code" -eq 1 ] && [ "$said" = "missing: assets/maps/level1.json" ] ||
    stop "the packaged program answers $code: $said"
  rm -r "$OUT/try"
}

checksum() {
  step "checksum"
  (cd "$OUT" && if command -v shasum >/dev/null; then
    shasum -a 256 "$NAME.tar.gz"
  else
    sha256sum "$NAME.tar.gz"
  fi | tee "$NAME.sha256")
}

if [ "${1:-all}" = all ]; then
  check_tools
  compile
elif [ "$1" != pack ]; then
  stop "unknown word $1"
fi
collect
pack
try
checksum
step "done: $OUT/$NAME.tar.gz"
```

`changes.txt`:

```text
# What changed for the player. The newest version comes first.
# Every change begins with new, changed or fixed.
version 1.1.0
new: A folder with mods can replace pictures, sounds and maps.
version 1.0.0
new: The screen shakes and flashes red when you are hurt.
new: A short white flash shows that you picked something up.
new: Sparks fly where a shot lands.
new: You hear your own footsteps.
new: Credits roll after the ending and from the title menu.
changed: The window title shows the version.
fixed: A lift could rise under one shoulder and trap you.
version 0.9.0
new: Six levels, from The Gatehouse to The Warden.
new: Four weapons and seven kinds of enemies.
new: Three difficulties: easy, normal and hard.
new: Three save slots.
new: Options for volume, mouse speed, view angle and fullscreen.
new: Every key can be changed.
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

# Test target, in a home of its own: every test in C, then the scripts
test: $(TESTS) $(BIN) build/manifest build/relnotes
	@for t in $(TESTS); do $(TRIAL) ./$$t || exit 1; done
	@$(TRIAL) sh tests/missing_test.sh
	@$(TRIAL) sh tests/build_test.sh
	@$(TRIAL) sh tests/loaders_test.sh
	@$(TRIAL) sh tests/modrun_test.sh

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

Build the game and make your first mod: the click in the menu becomes an explosion. On macOS the folder is this one. On Linux use `~/.local/share/kENGINE`, on Windows `%APPDATA%\kENGINE`.

```sh
make
MODS="$HOME/Library/Application Support/kENGINE/mods"
mkdir -p "$MODS/loud/sfx"
cp assets/sfx/boom.ogg "$MODS/loud/sfx/click.ogg"
./kengine --mods
```

```text
mod 1: loud
assets/sfx/click.ogg <- loud/sfx/click.ogg
replaced: 1 of 36 files
```

`--mods` opens no window. It only says what would be replaced. Inside a mod the files have the same names as in `assets`, without the word `assets`. Now start the game with `make run`. The title screen says "Playing with mods", and every step through the menu goes boom. `./kengine --no-mods` plays without them.

Now a bad mod. It holds a link to a file of the system, and a picture with the wrong size:

```sh
mkdir -p "$MODS/bad"
ln -s /etc/hosts "$MODS/bad/tiles.png"
cp assets/items.png "$MODS/bad/grunt.png"
./kengine --mods
```

```text
mod bad: grunt.png must be a PNG of 1024 by 512 pixels
mod bad: tiles.png is a link
mod 1: bad
mod 2: loud
assets/sfx/click.ogg <- loud/sfx/click.ogg
replaced: 1 of 36 files
```

Both files are refused with a reason, and the good mod still works. Delete the two folders when you are done.

## Line by line

### `safepath.c`: the name

`plain` says whether a letter may stand in a name at all. `follows` looks at two neighbors: after a `/` there must be no second `/` and no dot.

`safepath_name` walks through the name once. For the first letter it pretends that a `/` came before. That one trick refuses `/etc` and `.hidden` with the same rule. For `a/.b` the pairs are `/a`, `a/`, `/.`, and the third one fails.

### `safepath.c`: the disk

`look` asks the disk what is there and does not follow links. There are two versions, one for Windows and one for all others. `S_ISREG` means "a normal file". `st_nlink` is the number of names.

`judge` compares what was found with what we want. `walk` goes down the path. For `maps/level1.json` it cuts the text at the first `/` by writing an end there, asks "is `maps` a folder?", and puts the `/` back. Then it asks "is `maps/level1.json` a file?".

`find` puts root and name together, checks both and clears the result when anything is wrong. So nobody can use the name by accident after a refusal. `safepath_file` and `safepath_folder` are the two ways to call it, and `safepath_text` turns the result into words.

### `modcheck.c`

`big` builds a number from four bytes. PNG stores the highest byte first: the bytes 0, 0, 4, 0 are 4 * 256 = 1024.

`picture_size` reads only the first 24 bytes. A PNG begins with 8 fixed bytes, and its width and height are at place 16 and 20. `check_picture` compares that with our original *before* it loads anything. That matters: a small file can claim to be 60,000 by 60,000 pixels, and loading it would need over 14 gigabytes of memory.

`seconds_of` divides the number of samples by the samples per second: 44,100 samples at 44,100 per second are 1 second. `check_sound` uses it. `check_map` tries to load the map. `check_kind` chooses the check by the ending of our original, and `modcheck_problem` looks at the size of the file first. All of them return `NULL` when the file is fine, otherwise the reason.

### `mods.c`

`mods_open` remembers the folder and calls `take_all`, which lists everything in it. The disk gives the names in any order, so `by_name` sorts them. Without that, the same mods could look different on two computers. `take` accepts real folders only, `keep` stores the name, and `refuse` writes a line with the reason.

`mods_file` asks one mod after the other. `offer` cuts `assets/` off the name, `find` looks for the rest inside the mod, and the check from above decides. The first good file wins. Notice that `find` checks the folder of the mod again each time: the folder could have been swapped since the start.

`mods_count` and `mods_name` tell others about the list, and `mods_close` empties it. `mods_report` goes through the manifest from `0xE8`, the list of all our files, and `print_file` prints a line for each one that is replaced. `print_mods` prints the names.

### What changed in the old files

Every `LoadTexture` and `LoadSound` has `mods_file` around its name now, and so has the map in `flow_enter` and the icon.

In `game.c`, `asked` compares the first word of the command line. `open_mods` finds the mods unless you said `--no-mods`. `run_tool` does the jobs without a window and keeps a strict order: first the list of our own files, then the folder of the player.

## Under the hood

- **We made the mistake that `run_tool` avoids.** In our first version the mods came first. Finding the user folder also creates it. So a test that starts a broken game made a real, empty folder in the real home of the author. Nothing was lost, but a test must not do that. Now the order is fixed, every test runs in a home folder inside `build`, and `missing_test.sh` fails if a broken game leaves a folder behind.
- **A gap between check and use.** Between `lstat` and loading, a fast program could swap the file for a link. Closing this gap needs special calls for opening files, which raylib does not use. We accept that. A program that runs on your computer and swaps files at the right moment can already read your files itself.
- **What a mod cannot do.** It holds no code. It can look ugly or be too loud, but it cannot run anything.
- **The decoders are part of the risk.** A picture that fits is still opened by raylib, and a bug in there would be our problem, too. That is one more reason to check size and kind first.

## Testing

```sh
make test
```

```text
safepath: 21 bad names, two kinds of links and a twin are refused
mods: right files replaced, misfits, outsiders and links refused
loaders: every picture and sound asks the mods first
```

`safepath_test.c` puts a file called `secret.txt` next to the allowed folder and tries to reach it with bad names, a linked file, a linked folder and a hard link. `loaders_test.sh` searches the source code for a picture or sound that is loaded without `mods_file`. It protects the lines that somebody writes next year.

We broke the code on purpose, seven times. Six versions failed at once. The seventh was interesting. We replaced `lstat` with `stat`, so links were followed, and all tests still passed! In the first test the secret file had a hard link as well, so its count was 2 and it was refused for that reason. The right answer for the wrong reason. Now the links are tested before the hard link exists, and the broken version fails.

On Windows the links are not tested, because making them needs special rights there. We ran this chapter on macOS only.

## Common mistakes

- **Searching for `..` in the text.** Then `a..b.png` is refused for nothing, and other tricks get through. Say what is allowed, not what is forbidden.
- **Checking the name only.** A link has a perfect name.
- **Copying mods over the originals.** Then nobody gets the game back.
- **Loading first and checking the size later.** By then the memory is already used.
- **Keeping silent about a refused file.** The person who made the mod needs the reason.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `./kengine --mods` lists your mod.
- You heard or saw your mod in the game, and `--no-mods` switched it off.
- You can say why `maps/../../secret.txt` is refused and at which letter.
- You can explain the difference between `stat` and `lstat`.
- `make test` passes.

## Exercises

1. Which of these names are allowed: `sfx/door.ogg`, `sfx/.door.ogg`, `a..b`, `C:door.ogg`?
2. Two mods, `alpha` and `beta`, both replace `tiles.png`. Which one wins? How can the player change that without a new program?
3. Make a mod that paints all walls. Copy `tiles.png`, change it in a drawing program and keep 512 by 512 pixels.
4. Should a mod be able to add a picture that the original game does not have? What would happen today?

## Answers

1. The first and the third. The second has a dot after a `/`, the fourth contains `:`.
2. `alpha`, because it comes first in the alphabet. Renaming the folder `beta` to `a-beta` puts it in front, because `-` comes before the letters.
3. Put it into `mods/paint/tiles.png`. If the size is wrong, `--mods` tells you the right one.
4. Nothing would happen. The game only asks for names it knows, so the new file is never opened. That is good: unknown files stay unread.

## What you learned

- One function that answers "which file?" makes a whole game changeable.
- Allow a short list of good things instead of forbidding a long list of bad ones.
- Names and links are two different doors, and both need a guard.
- A test can pass for the wrong reason. Broken versions show it.

## Next

A mod changes files that the game already has. In [Lesson 0xF1](chapter-0xF1-map-packs.md) players bring whole campaigns of their own.
