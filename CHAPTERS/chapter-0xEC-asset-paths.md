# Lesson 0xEC - Asset Paths

> **Before you start:** [Lesson 0xEB - App Icon](chapter-0xEB-app-icon.md)
>
> **Goal:** make the game find its files no matter who starts it and from where, and give saves, options and keys a proper home. One new module does all of it, for macOS, Linux and Windows, and the tests check all three systems on one computer.
>
> **Files:** [`lessons/0xEC-asset-paths/`](../lessons/0xEC-asset-paths/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. `F3` shows and hides the measurements.

## What you need

- Lessons `0xEA` and `0xEB` finished
- The save files from `0xCC`, the options from `0xCA` and the keys from `0xCB`

## New words

| Word | Meaning |
| --- | --- |
| asset | a file the game brings along: a picture, a sound, a map |
| user folder | the folder in which our game keeps the files of one player |
| environment variable | a named text that the system hands to every program, such as `HOME` |
| home folder | the folder that belongs to one person, such as `/Users/ana` |
| absolute path | a file name that begins at the top of the disk |
| function pointer | a variable that holds a function, so that a test can hand in another one |
| atomic | done completely or not at all, with nothing in between |

## Two kinds of files

In `0xEA` the game stood in the folder `/` and found none of its 35 files. Before we repair that, let us sort the files:

| Kind | Examples | Who writes them | Where they belong |
| --- | --- | --- | --- |
| assets | `tiles.png`, `level1.json` | we do, before the release | with the program |
| files of the player | `slot1.sav`, `settings.cfg`, `keys.cfg` | the game, while it runs | in the user folder |

They must not share a folder. In `0xEE` we will seal the app, and a program that writes into its own app breaks that seal. Two people who use one computer need two sets of saves. And whoever throws the app away to install a newer one wants to keep the saves.

## Finding the assets

The working folder cannot be trusted. But a program can ask the system where its own file is. raylib does that with `GetApplicationDirectory`. From there we know the way, and there are two cases:

```text
in an app:    kENGINE.app/Contents/MacOS/   -> ../Resources/assets
in a folder:  lessons/0xEC-asset-paths/     -> assets
```

`..` means "one folder up". The game tries the first way, then the second. When it finds `assets/tiles.png` it makes that folder the working folder. From then on every relative path in the game is right again, and we do not have to change a single `LoadTexture`.

If neither works, the old working folder gets a last chance. Our test programs need that: they are in `build`, and the assets are not.

## Finding the user folder

Every system has a place for such files, and a variable that leads to it:

| System | Variable | Added to it |
| --- | --- | --- |
| macOS | `HOME` | `/Library/Application Support/kENGINE` |
| Linux | `XDG_DATA_HOME` | `/kENGINE` |
| Linux, if that is not set | `HOME` | `/.local/share/kENGINE` |
| Windows | `APPDATA` | `\kENGINE` |

An example: on a Mac `HOME` is `/Users/ana`, so her saves are in `/Users/ana/Library/Application Support/kENGINE`.

On most Linux computers `XDG_DATA_HOME` is not set. The rules for it say what to do then: use `.local/share` in the home folder. The same rules say that a value which is not an absolute path must be ignored, and an empty one counts as not set.

What if there is no variable at all? Then the game still runs. Only saving does not work, and the menu says "Not saved!". A game that cannot save is annoying, but a game that does not start is worse.

## Testing three systems on one computer

You have one computer, and it runs one system. How can you test the other two?

The trick is to separate thinking from doing. "What is the name of the folder?" is a question about texts, and texts are the same everywhere. So `paths_user_folder` gets the system as an argument, and even the function that looks up variables. The test hands in a function of its own, in which `HOME` is `/home/ana`. The function under test cannot tell the difference.

What cannot be tested that way is the doing: creating a folder on a real Windows disk. We say at the end what was tried and what was not.

## Replacing a file

Since `0xCC` a save is written to `slot1.sav.tmp` first and then renamed to `slot1.sav`. On macOS and Linux the rename replaces the old file in one step. On Windows, `rename` refuses when the target exists. The first save would work, and every later one into the same slot would fail.

So we need a second way for the case that the first one is refused:

```text
1. slot1.sav      ->  slot1.sav.old     the old save steps aside
2. slot1.sav.tmp  ->  slot1.sav         the new one takes its place
3. slot1.sav.old  is deleted
```

If step 2 fails, the old save goes back to its place. At no point are both saves gone.

## The code

```text
src/
  paths.h, paths.c           <- new: assets, user folder, replacing files
  savegame.c                 <- changed: replaces the old save with paths_replace
  selfcheck.h, selfcheck.c   <- changed: tries to save, too
  game.c                     <- changed: starts with paths_start, uses paths_user
tests/
  paths_test.c               <- new
pack/
  doubleclick.sh             <- changed: a home of its own, and it demands ok
Makefile                     <- changed: check gets a home of its own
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
| `plist.h`, `plist.c` | turns name, version and icon into an `Info.plist` | `0xEA` |
| `appicon.h`, `appicon.c` | icon in the Dock or the taskbar | `0xEB` |
| `icns.h`, `icns.c` | lists the pictures in an icon file | `0xEB` |
| `savegame.h` | names the functions of `savegame.c` | `0xCC`, `0xDE` |

```c
// src/paths.h
#ifndef PATHS_H
#define PATHS_H

#include <stdbool.h>
#include <stddef.h>

// Longest folder name we accept, with the end of the text.
#define PATHS_MAX 512

/**
 * @brief Systems the game is made for
 */
typedef enum {
  OS_MACOS,   // Apple computers.
  OS_LINUX,   // Linux and similar systems.
  OS_WINDOWS, // Windows.
} os_t;

// Function that looks up an environment variable, NULL when it is not set.
typedef const char *(*env_fn)(const char *name);
// Function that renames a file and returns 0 on success.
typedef int (*rename_fn)(const char *from, const char *to);

/**
 * @brief System this program was built for
 *
 * @param none
 * @return system
 */
os_t paths_os(void);

/**
 * @brief Work out the folder for saves, options and keys
 *
 * Nothing is created. Any system can be asked for on any other.
 *
 * @param os system
 * @param env looks up environment variables
 * @param out receives the folder without a slash at the end
 * @param size room in out
 * @return false when no variable helps or the name is too long
 */
bool paths_user_folder(os_t os, env_fn env, char *out, size_t size);

/**
 * @brief Go to the assets and remember where the user folder belongs
 *
 * No folder is created yet.
 *
 * @param os system
 * @param env looks up environment variables
 * @param program folder of the program, with a slash at the end
 * @return true when the assets were found
 */
bool paths_begin(os_t os, env_fn env, const char *program);

/**
 * @brief The same for the system and the program that are running
 *
 * @param none
 * @return true when the assets were found
 */
bool paths_start(void);

/**
 * @brief Full name of a file in the user folder
 *
 * The folder is created if it does not exist.
 *
 * @param name name such as "slot1.sav"
 * @return path, valid until the next call, empty when there is no folder
 */
const char *paths_user(const char *name);

/**
 * @brief Give a new file the name of an old one, which it replaces
 *
 * @param from new file
 * @param to name of the old file, which may exist or not
 * @return true on success, on failure the old file is still there
 */
bool paths_replace(const char *from, const char *to);

/**
 * @brief The same with another function for renaming, for tests
 *
 * @param move renames one file
 * @param from new file
 * @param to name of the old file
 * @return true on success
 */
bool paths_replace_with(rename_fn move, const char *from, const char *to);

#endif // PATHS_H
```

```c
// src/paths.c
#include "paths.h"
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// System this program was built for. Only one of the three lines is used.
#if defined(_WIN32)
#define OS_HERE OS_WINDOWS
#elif defined(__APPLE__)
#define OS_HERE OS_MACOS
#else
#define OS_HERE OS_LINUX
#endif
// A file that is there when the assets are there.
#define PROOF "assets/tiles.png"
// Number of rows in the table of user folders.
#define PLACES 4

/**
 * @brief One way to find the user folder
 */
typedef struct {
  os_t os;              // System it belongs to.
  const char *variable; // Environment variable with a folder.
  const char *rest;     // What comes after that folder.
} place_t;

// User folders. The first row that fits the system and has a value wins.
static const place_t PLACE[PLACES] = {
    {OS_MACOS, "HOME", "/Library/Application Support/kENGINE"},
    {OS_LINUX, "XDG_DATA_HOME", "/kENGINE"},
    {OS_LINUX, "HOME", "/.local/share/kENGINE"},
    {OS_WINDOWS, "APPDATA", "\\kENGINE"},
};
// The user folder, empty when there is none.
static char user[PATHS_MAX];

os_t paths_os(void) { return OS_HERE; }

/**
 * @brief Whether a folder name is complete, from the root of the disk on
 *
 * @param os system
 * @param path folder name, NULL when there is none
 * @return true for names such as "/home/ana" or "C:\\Users\\Ana"
 */
static bool absolute(os_t os, const char *path) {
  if (path == NULL || path[0] == '\0')
    return false;
  if (os != OS_WINDOWS)
    return path[0] == '/';
  return path[1] == ':' || strncmp(path, "\\\\", 2) == 0;
}

bool paths_user_folder(os_t os, env_fn env, char *out, size_t size) {
  for (const place_t *p = PLACE; p < PLACE + PLACES; ++p) {
    const char *base = p->os == os ? env(p->variable) : NULL;
    if (absolute(os, base))
      return (size_t)snprintf(out, size, "%s%s", base, p->rest) < size;
  }
  return false;
}

/**
 * @brief Make a folder the working folder if the assets are in it
 *
 * @param program folder of the program
 * @param rest way from there to the folder to try
 * @return true when the assets were found
 */
static bool enter(const char *program, const char *rest) {
  const char *folder = TextFormat("%s%s", program, rest);
  return FileExists(TextFormat("%s%s", folder, PROOF)) &&
         ChangeDirectory(folder) == 0;
}

bool paths_begin(os_t os, env_fn env, const char *program) {
  if (!paths_user_folder(os, env, user, sizeof(user)))
    user[0] = '\0';
  return enter(program, "../Resources/") || enter(program, "") ||
         FileExists(PROOF);
}

/**
 * @brief Look up an environment variable
 *
 * @param name name
 * @return value, NULL when it is not set
 */
static const char *lookup(const char *name) { return getenv(name); }

bool paths_start(void) {
  return paths_begin(paths_os(), lookup, GetApplicationDirectory());
}

const char *paths_user(const char *name) {
  static char path[PATHS_MAX + 32];
  int n = snprintf(path, sizeof(path), "%s/%s", user, name);
  bool ok = user[0] != '\0' && n < (int)sizeof(path);
  return ok && MakeDirectory(user) == 0 ? path : "";
}

/**
 * @brief Swap two files in three steps, and undo the first if a later one fails
 *
 * @param move renames one file
 * @param from new file
 * @param to name of the old file
 * @return true on success
 */
static bool swap(rename_fn move, const char *from, const char *to) {
  const char *old = TextFormat("%s.old", to);
  remove(old);
  if (move(to, old) != 0)
    return false;
  bool ok = move(from, to) == 0;
  return (ok ? remove(old) : move(old, to)) == 0 && ok;
}

bool paths_replace_with(rename_fn move, const char *from, const char *to) {
  return move(from, to) == 0 || swap(move, from, to);
}

bool paths_replace(const char *from, const char *to) {
  return paths_replace_with(rename, from, to);
}
```

```c
// src/savegame.c
#include "savegame.h"
#include "codec.h"
#include "paths.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Number of chunks in a file.
#define CHUNKS 5
// Fastest believable projectile in units per second.
#define SPEED_MAX 100.0f

/**
 * @brief Everything one file describes
 */
typedef struct {
  flow_t flow; // Run.
  sim_t sim;   // Level in play.
} game_t;

// Function that transfers the content of one chunk.
typedef void (*chunk_fn)(codec_t *c, game_t *g);

// Game while it is written or read.
static game_t work;
// File content.
static uint8_t bytes[SAVE_MAX];

/**
 * @brief Transfer weapons, ammunition and keys
 *
 * @param c codec
 * @param p player
 * @return none
 */
static void io_belongings(codec_t *c, player_t *p) {
  codec_int(c, &p->weapon);
  for (int i = 0; i < WEAPON_COUNT; ++i)
    codec_bool(c, &p->owned[i]);
  for (int i = 0; i < 3; ++i)
    codec_int(c, &p->ammo[i]), codec_bool(c, &p->keys[i]);
}

/**
 * @brief Transfer a player
 *
 * @param c codec
 * @param p player
 * @return none
 */
static void io_player(codec_t *c, player_t *p) {
  codec_float(c, &p->pos.x), codec_float(c, &p->pos.y), codec_float(c, &p->z);
  codec_float(c, &p->vz), codec_float(c, &p->yaw), codec_float(c, &p->pitch);
  codec_float(c, &p->health.hp), codec_float(c, &p->health.armor);
  codec_float(c, &p->health.absorb), codec_float(c, &p->cooldown);
  io_belongings(c, p);
}

/**
 * @brief Transfer counters
 *
 * @param c codec
 * @param t counters
 * @return none
 */
static void io_tally(codec_t *c, tally_t *t) {
  codec_int(c, &t->kills), codec_int(c, &t->enemies);
  codec_int(c, &t->items), codec_int(c, &t->item_total);
  codec_int(c, &t->secrets), codec_int(c, &t->secret_total);
  codec_int(c, &t->score);
}

/**
 * @brief PLYR: the player now and the player carried into the level
 *
 * @param c codec
 * @param g game
 * @return none
 */
static void io_plyr(codec_t *c, game_t *g) {
  io_player(c, &g->sim.player);
  codec_bool(c, &g->flow.carrying);
  io_player(c, &g->flow.carry);
}

/**
 * @brief Transfer the walking field, so enemies keep their way
 *
 * Steps are stored plus one, which turns "no way" from -1 into 0.
 *
 * @param c codec
 * @param f field
 * @return none
 */
static void io_nav(codec_t *c, field_t *f) {
  for (int i = 0; i < PATH_MAX; ++i) {
    uint16_t steps = (uint16_t)(f->dist[i] + 1);
    codec_u16(c, &steps);
    f->dist[i] = (int)steps - 1;
  }
}

/**
 * @brief WRLD: level, difficulty, time, chance and found secrets
 *
 * @param c codec
 * @param g game
 * @return none
 */
static void io_wrld(codec_t *c, game_t *g) {
  codec_int(c, &g->flow.level), codec_int(c, &g->flow.skill);
  codec_int(c, &g->sim.tick);
  codec_u32(c, &g->sim.rng.state);
  for (int i = 0; i < LINEDEF_MAX; ++i)
    codec_bool(c, &g->sim.found[i]);
  io_nav(c, &g->sim.nav);
}

/**
 * @brief Transfer the movement of one sector
 *
 * @param c codec
 * @param m mover
 * @return none
 */
static void io_mover(codec_t *c, mover_t *m) {
  int state = (int)m->state;
  codec_int(c, &state), m->state = (move_t)state;
  codec_bool(c, &m->lift);
  codec_float(c, &m->goal), codec_float(c, &m->wait);
}

/**
 * @brief SECT: heights and movement of every sector
 *
 * @param c codec
 * @param g game
 * @return none
 */
static void io_sect(codec_t *c, game_t *g) {
  for (int i = 0; i < DEF_MAX; ++i) {
    codec_float(c, &g->sim.level.live[i].floor);
    codec_float(c, &g->sim.level.live[i].ceil);
    io_mover(c, &g->sim.level.movers[i]);
  }
}

/**
 * @brief Transfer a direction or speed
 *
 * @param c codec
 * @param v vector
 * @return none
 */
static void io_vector(codec_t *c, Vector3 *v) {
  codec_float(c, &v->x), codec_float(c, &v->y), codec_float(c, &v->z);
}

/**
 * @brief Transfer one enemy, item or projectile
 *
 * @param c codec
 * @param e thing
 * @return none
 */
static void io_ent(codec_t *c, ent_t *e) {
  int kind = (int)e->kind;
  codec_int(c, &kind), e->kind = (kind_t)kind;
  codec_float(c, &e->pos.x), codec_float(c, &e->pos.y), codec_float(c, &e->z);
  io_vector(c, &e->vel), codec_float(c, &e->hp), codec_float(c, &e->damage);
  codec_float(c, &e->timer), codec_float(c, &e->wind), codec_float(c, &e->hurt);
  codec_bool(c, &e->awake), codec_bool(c, &e->dead);
}

/**
 * @brief ENTS: every enemy, item and projectile
 *
 * @param c codec
 * @param g game
 * @return none
 */
static void io_ents(codec_t *c, game_t *g) {
  for (int i = 0; i < ENT_MAX; ++i)
    io_ent(c, &g->sim.ents[i]);
}

/**
 * @brief STAT: level counters and totals of the run
 *
 * @param c codec
 * @param g game
 * @return none
 */
static void io_stat(codec_t *c, game_t *g) {
  io_tally(c, &g->sim.tally);
  io_tally(c, &g->flow.total);
  codec_int(c, &g->flow.ticks);
}

// Chunk names and their functions, in file order.
static const char NAMES[CHUNKS][5] = {"PLYR", "WRLD", "SECT", "ENTS", "STAT"};
static const chunk_fn FUNCS[CHUNKS] = {io_plyr, io_wrld, io_sect, io_ents,
                                       io_stat};

/**
 * @brief Transfer four letters and check them when reading
 *
 * @param c codec
 * @param name expected letters
 * @return none
 */
static void io_name(codec_t *c, const char *name) {
  uint32_t want = 0;
  for (int i = 0; i < 4; ++i)
    want |= (uint32_t)(unsigned char)name[i] << (8 * i);
  uint32_t got = want;
  codec_u32(c, &got);
  c->ok = c->ok && got == want;
}

/**
 * @brief Transfer the header: magic, version, flags and chunk count
 *
 * @param c codec
 * @return none
 */
static void io_header(codec_t *c) {
  uint16_t version = SAVE_VERSION, flags = 0;
  uint32_t count = CHUNKS;
  io_name(c, "KENG");
  codec_u16(c, &version), codec_u16(c, &flags), codec_u32(c, &count);
  c->ok = c->ok && version == SAVE_VERSION && count == CHUNKS;
}

/**
 * @brief Fill in the size of a chunk, or compare it when reading
 *
 * @param c codec after the content
 * @param mark codec at the size field
 * @param size size found in the file, used when reading
 * @return none
 */
static void close_chunk(codec_t *c, codec_t *mark, uint32_t size) {
  uint32_t used = (uint32_t)(c->pos - mark->pos - 4);
  if (c->writing)
    codec_u32(mark, &used);
  else
    c->ok = c->ok && used == size;
}

/**
 * @brief Transfer one chunk: name, size and content
 *
 * The size is written as 0 first and filled in when the content is known.
 *
 * @param c codec
 * @param g game
 * @param i chunk number
 * @return none
 */
static void io_chunk(codec_t *c, game_t *g, int i) {
  io_name(c, NAMES[i]);
  codec_t mark = *c;
  uint32_t size = 0;
  codec_u32(c, &size), FUNCS[i](c, g);
  close_chunk(c, &mark, size);
}

/**
 * @brief Transfer a whole file without its checksum
 *
 * @param g game
 * @param size bytes that may be used
 * @param writing direction
 * @return bytes used, 0 on failure
 */
static size_t io_game(game_t *g, size_t size, bool writing) {
  codec_t c = {bytes, size, 0, writing, true};
  io_header(&c);
  for (int i = 0; i < CHUNKS; ++i)
    io_chunk(&c, g, i);
  return c.ok ? c.pos : 0;
}

/**
 * @brief Write the buffer to a new file and put it in place of the old one
 *
 * @param path file
 * @param size bytes to write
 * @return true on success
 */
static bool store(const char *path, size_t size) {
  const char *temp = TextFormat("%s.tmp", path);
  FILE *f = path[0] != '\0' ? fopen(temp, "wb") : NULL;
  if (f == NULL)
    return false;
  bool ok = fwrite(bytes, 1, size, f) == size;
  return fclose(f) == 0 && ok && paths_replace(temp, path);
}

bool save_write(const char *path, const flow_t *f, const sim_t *s) {
  work.flow = *f, work.sim = *s;
  size_t n = io_game(&work, SAVE_MAX - 4, true);
  codec_t end = {bytes, SAVE_MAX, n, true, n > 0};
  uint32_t crc = codec_crc(bytes, n);
  codec_u32(&end, &crc);
  return end.ok && store(path, end.pos);
}

/**
 * @brief Read a file into the buffer
 *
 * @param path file
 * @return bytes read, 0 when missing
 */
static size_t slurp(const char *path) {
  FILE *f = fopen(path, "rb");
  if (f == NULL)
    return 0;
  size_t n = fread(bytes, 1, SAVE_MAX, f);
  return fclose(f) == 0 ? n : 0;
}

/**
 * @brief Read a file and check its checksum
 *
 * @param path file
 * @return bytes before the checksum, 0 when missing or damaged
 */
static size_t fetch(const char *path) {
  size_t n = slurp(path);
  codec_t end = {bytes, n, n - 4, false, n > 4};
  uint32_t crc = 0;
  codec_u32(&end, &crc);
  return end.ok && crc == codec_crc(bytes, n - 4) ? n - 4 : 0;
}

/**
 * @brief Whether a player can exist
 *
 * @param p player
 * @return false for numbers that would index outside a table
 */
static bool sane_player(const player_t *p) {
  bool ok = p->weapon >= 0 && p->weapon < WEAPON_COUNT;
  for (int i = 0; i < AMMO_COUNT; ++i)
    ok = ok && p->ammo[i] >= 0 && p->ammo[i] <= AMMO_MAX[i];
  return ok && p->health.hp >= 0.0f && p->health.hp <= HEALTH_MAX &&
         p->health.armor >= 0.0f && p->health.armor <= ARMOR_MAX;
}

/**
 * @brief Whether a point lies on the map
 *
 * @param m map
 * @param p point
 * @return true inside
 */
static bool on_map(const tiled_map_t *m, Vector2 p) {
  return p.x >= 0.0f && p.y >= 0.0f && p.x < (float)m->width &&
         p.y < (float)m->height;
}

/**
 * @brief Whether one thing can exist
 *
 * @param m map
 * @param e thing
 * @return false for unknown kinds, places off the map and absurd speeds
 */
static bool sane_ent(const tiled_map_t *m, const ent_t *e) {
  return e->kind >= K_NONE && e->kind < K_COUNT && on_map(m, e->pos) &&
         fabsf(e->vel.x) <= SPEED_MAX && fabsf(e->vel.y) <= SPEED_MAX &&
         fabsf(e->vel.z) <= SPEED_MAX;
}

/**
 * @brief Whether every thing in the level can exist
 *
 * @param s simulation
 * @return true when all are fine
 */
static bool sane_ents(const sim_t *s) {
  for (const ent_t *e = s->ents; e < s->ents + ENT_MAX; ++e)
    if (!sane_ent(&s->level.map, e))
      return false;
  return true;
}

/**
 * @brief Whether every sector moves in a known way
 *
 * @param l level
 * @return true when all are fine
 */
static bool sane_movers(const level_t *l) {
  for (int i = 0; i < DEF_MAX; ++i)
    if (l->movers[i].state < MOVE_NONE || l->movers[i].state > MOVE_BACK)
      return false;
  return true;
}

/**
 * @brief Whether a decoded game can be played
 *
 * @param g game
 * @return true when nothing is impossible
 */
static bool sane(const game_t *g) {
  return sane_player(&g->sim.player) && sane_ents(&g->sim) &&
         (!g->flow.carrying || sane_player(&g->flow.carry)) &&
         on_map(&g->sim.level.map, g->sim.player.pos) &&
         sane_movers(&g->sim.level) && g->sim.tick >= 0;
}

/**
 * @brief Decode the buffer into the work game
 *
 * The first pass finds the level number, then the map is loaded, and the
 * second pass puts everything that moves into it.
 *
 * @param n bytes before the checksum
 * @return true when the game can be played
 */
static bool decode(size_t n) {
  memset(&work, 0, sizeof(work));
  if (io_game(&work, n, false) != n || !flow_enter(&work.flow, &work.sim))
    return false;
  return io_game(&work, n, false) == n && sane(&work);
}

bool save_read(const char *path, flow_t *f, sim_t *s) {
  size_t n = fetch(path);
  if (n == 0 || !decode(n))
    return false;
  *f = work.flow, *s = work.sim;
  return true;
}

const char *save_path(int slot) {
  static char path[32];
  snprintf(path, sizeof(path), "slot%d.sav", slot + 1);
  return path;
}
```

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

int selfcheck_run(void) {
  printf("%s\nworking folder: %s\n", VERSION_TITLE, GetWorkingDirectory());
  bool ok = check_files();
  ok = check_saves() && ok;
  puts(ok ? "check: ok" : "check: FAILED");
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
#include "paths.h"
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
  SetTraceLogLevel(LOG_NONE), paths_start();
  if (argc > 1 && strcmp(argv[1], "--check") == 0)
    return selfcheck_run();
  SetTraceLogLevel(LOG_INFO);
  return play();
}
```

```c
// tests/paths_test.c
#include "paths.h"
#include "raylib.h"
#include "savegame.h"
#include "selfcheck.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Folder of the lesson, with a slash at the end.
static char lesson[1024];
// Values of the three variables in the pretended environment.
static const char *home, *xdg, *appdata;
// Number of renames that still work, for a disk that fails.
static int luck;
// Level for the save files.
static flow_t flow;
static sim_t sim;

/**
 * @brief Look up a variable in the pretended environment
 *
 * @param name name
 * @return value, NULL when it is not set
 */
static const char *fake_env(const char *name) {
  if (strcmp(name, "HOME") == 0)
    return home;
  return strcmp(name, "APPDATA") == 0 ? appdata : xdg;
}

/**
 * @brief Ask for the user folder of a system
 *
 * @param os system
 * @return folder, empty when there is none
 */
static const char *folder(os_t os) {
  static char out[PATHS_MAX];
  return paths_user_folder(os, fake_env, out, sizeof(out)) ? out : "";
}

/**
 * @brief Whether a system uses a folder
 *
 * @param os system
 * @param want expected folder
 * @return true when it does
 */
static bool uses(os_t os, const char *want) {
  return strcmp(folder(os), want) == 0;
}

/**
 * @brief Every system has its own place
 *
 * @param none
 * @return none
 */
static void test_systems(void) {
  home = "/home/ana", xdg = "/data/ana", appdata = "C:\\Users\\Ana";
  assert(uses(OS_LINUX, "/data/ana/kENGINE"));
  assert(uses(OS_WINDOWS, "C:\\Users\\Ana\\kENGINE"));
  assert(uses(OS_MACOS, "/home/ana/Library/Application Support/kENGINE"));
  xdg = NULL;
  assert(uses(OS_LINUX, "/home/ana/.local/share/kENGINE"));
}

/**
 * @brief Empty and incomplete values are not used
 *
 * @param none
 * @return none
 */
static void test_bad_values(void) {
  home = "/home/ana", xdg = "", appdata = "Roaming";
  assert(uses(OS_LINUX, "/home/ana/.local/share/kENGINE"));
  xdg = "data", assert(uses(OS_LINUX, "/home/ana/.local/share/kENGINE"));
  assert(uses(OS_WINDOWS, ""));
  appdata = "\\\\server\\ana";
  assert(uses(OS_WINDOWS, "\\\\server\\ana\\kENGINE"));
}

/**
 * @brief Without any variable there is no folder
 *
 * @param none
 * @return none
 */
static void test_no_values(void) {
  home = xdg = appdata = NULL;
  assert(uses(OS_MACOS, "") && uses(OS_LINUX, "") && uses(OS_WINDOWS, ""));
}

/**
 * @brief A name that does not fit is refused instead of cut
 *
 * @param none
 * @return none
 */
static void test_long(void) {
  char out[18];
  xdg = "/data/ana";
  assert(paths_user_folder(OS_LINUX, fake_env, out, 18));
  assert(!paths_user_folder(OS_LINUX, fake_env, out, 17));
}

/**
 * @brief Start with the user folder inside build/
 *
 * @param program folder of the program
 * @return true when the assets were found
 */
static bool begin(const char *program) {
  static char data[1100];
  snprintf(data, sizeof(data), "%sbuild/data dir", lesson), xdg = data;
  return paths_begin(OS_LINUX, fake_env, program);
}

/**
 * @brief Without a place for files the game still starts, but cannot save
 *
 * @param none
 * @return none
 */
static void test_no_folder(void) {
  home = xdg = NULL;
  assert(paths_begin(OS_LINUX, fake_env, lesson));
  assert(paths_user("slot1.sav")[0] == '\0' && !selfcheck_saves());
  assert(!FileExists(".tmp"));
}

/**
 * @brief From the folder "/" the assets next to the program are found
 *
 * @param none
 * @return none
 */
static void test_beside(void) {
  assert(ChangeDirectory("/") == 0 && !begin("/nowhere/"));
  assert(begin(lesson) && FileExists("assets/tiles.png"));
  assert(strstr(paths_user("slot1.sav"), "/data dir/kENGINE/slot1.sav"));
  assert(DirectoryExists(TextFormat("%sbuild/data dir/kENGINE", lesson)));
  assert(selfcheck_saves() && !FileExists(paths_user("check.sav")));
}

/**
 * @brief Make a small app with one picture in build/
 *
 * @param none
 * @return none
 */
static void make_app(void) {
  assert(MakeDirectory("build/t.app/Contents/MacOS") == 0);
  assert(MakeDirectory("build/t.app/Contents/Resources/assets") == 0);
  FileCopy("assets/tiles.png",
           "build/t.app/Contents/Resources/assets/tiles.png");
}

/**
 * @brief Starting alone creates no folder
 *
 * @param none
 * @return none
 */
static void test_late(void) {
  char data[1100];
  snprintf(data, sizeof(data), "%sbuild/never", lesson), xdg = data;
  assert(paths_begin(OS_LINUX, fake_env, lesson));
  assert(!DirectoryExists("build/never"));
}

/**
 * @brief Inside an app the assets in Resources are found first
 *
 * @param none
 * @return none
 */
static void test_bundle(void) {
  make_app();
  assert(begin(TextFormat("%sbuild/t.app/Contents/MacOS/", lesson)));
  assert(strstr(GetWorkingDirectory(), "/t.app/Contents/Resources") != NULL);
  assert(ChangeDirectory(lesson) == 0);
}

/**
 * @brief Rename as Windows does it: an existing file is never replaced
 *
 * @param from old name
 * @param to new name
 * @return 0 on success
 */
static int windows_rename(const char *from, const char *to) {
  return FileExists(to) || luck-- <= 0 ? -1 : rename(from, to);
}

/**
 * @brief Write a word into two files and replace the second by the first
 *
 * @param renames number of renames that work
 * @return true when the replacement says it worked
 */
static bool replace(int renames) {
  luck = renames;
  SaveFileText("build/r.tmp", "new"), SaveFileText("build/r.sav", "old");
  return paths_replace_with(windows_rename, "build/r.tmp", "build/r.sav");
}

/**
 * @brief Whether the saved file has a text, and no old file lies around
 *
 * @param text expected text
 * @return true when both are right
 */
static bool holds(const char *text) {
  char *have = LoadFileText("build/r.sav");
  bool ok = have != NULL && strcmp(have, text) == 0;
  UnloadFileText(have);
  return ok && !FileExists("build/r.sav.old");
}

/**
 * @brief The old file is replaced, or kept when something goes wrong
 *
 * @param none
 * @return none
 */
static void test_replace(void) {
  assert(replace(9) && holds("new") && !FileExists("build/r.tmp"));
  assert(!replace(0) && holds("old"));
  assert(!FileExists("build/r.sav.old") && FileExists("build/r.tmp"));
}

/**
 * @brief A missing new file changes nothing, a missing old one is no problem
 *
 * @param none
 * @return none
 */
static void test_missing(void) {
  replace(0), remove("build/r.tmp"), luck = 9;
  assert(!paths_replace_with(windows_rename, "build/r.tmp", "build/r.sav"));
  assert(holds("old"));
  SaveFileText("build/r.tmp", "new"), remove("build/r.sav");
  assert(paths_replace_with(windows_rename, "build/r.tmp", "build/r.sav"));
  assert(holds("new"));
}

/**
 * @brief Saving twice into the same slot works and leaves one file
 *
 * @param none
 * @return none
 */
static void test_save(void) {
  assert(begin(lesson) && flow_enter(&flow, &sim));
  const char *path = paths_user(save_path(0));
  assert(save_write(path, &flow, &sim) && save_write(path, &flow, &sim));
  assert(save_read(path, &flow, &sim));
  assert(!FileExists(TextFormat("%s.tmp", path)));
  assert(!FileExists(TextFormat("%s.old", path)));
}

/**
 * @brief Everything about the name of the user folder
 *
 * @param none
 * @return none
 */
static void test_names(void) {
  test_systems(), test_bad_values(), test_no_values(), test_long();
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  snprintf(lesson, sizeof(lesson), "%s/", GetWorkingDirectory());
  test_names(), test_no_folder(), test_beside(), test_late();
  test_bundle(), test_replace(), test_missing(), test_save();
  puts("paths: three systems, assets from anywhere, files replaced safely");
  return 0;
}
```

```sh
#!/bin/sh
# pack/doubleclick.sh
# Let macOS open the app, as a double-click does, and show what it printed.
# Usage: sh pack/doubleclick.sh build/kENGINE.app
set -e
# A home of its own, outside of folders such as Desktop, which macOS guards.
HOUSE=$(mktemp -d)
trap 'rm -rf "$HOUSE"' EXIT
OUT="$HOUSE/open.txt"

open -n -g --env HOME="$HOUSE" --stdout "$OUT" "$1" --args --check
for i in 1 2 3 4 5 6 7 8 9 10; do
  grep -qs "^check:" "$OUT" && break
  sleep 1
done
cat "$OUT"
grep -q "^check: ok" "$OUT"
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

# A home folder for checks, so that no file of the player is touched
HOUSE := $(CURDIR)/build/home
TRIAL := env HOME="$(HOUSE)" XDG_DATA_HOME= APPDATA="$(HOUSE)"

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

# Check target: try files and saving without a window, in a home of its own
check: $(BIN) | build
	mkdir -p "$(HOUSE)"
	$(TRIAL) ./$(BIN) --check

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

Ask macOS to open the app again. In `0xEA` this ended with FAILED:

```sh
make doubleclick
```

```text
kENGINE 1.0.0
working folder: /Users/ana/kENGINE/lessons/0xEC-asset-paths/build/kENGINE.app/Contents/Resources
pictures: 14 of 14
sounds: 16 of 16
levels: 6 of 6
user folder: /var/folders/qg/.../T/tmp.87C2BYFZyn/Library/Application Support/kENGINE/
saving: ok
check: ok
```

The app moved itself to `Resources`, and everything is there. The user folder in this run is not a real one: the script gives the program a new, empty home and deletes it afterwards. `make check` does the same with `build/home`. **No check and no test in this book touches your saves.**

`make run` plays the game, and that one uses your real user folder. If you saved a game in an earlier lesson, the file is still in the folder of that lesson. Copy it if you want to keep it.

## Line by line

### `OS_HERE` and `paths_os`

`#if defined(_WIN32)` is decided while the program is built. Compilers for Windows set the name `_WIN32`, and those for Apple set `__APPLE__`. Only one of the three definitions is used, and `paths_os` returns it. In the whole game this is the only place that asks for the system.

### `absolute`

On macOS and Linux an absolute path begins with `/`. On Windows it has a letter and a colon, as in `C:\Users`, or it begins with two backslashes for a folder on another computer. In C a backslash inside a text is written twice, so `"\\\\"` in the code means two of them.

### `paths_user_folder`

It walks through the table. `env(p->variable)` is asked only when the row belongs to the system, and the first row with a good value wins. That is how Linux gets its second chance.

`snprintf` returns how long the text wants to be. `/data/ana/kENGINE` has 17 characters and needs room for 18, because every text in C has a 0 at its end. With room for 17 it would be cut, so the function says false. A cut folder name would be another folder.

### `enter` and `paths_begin`

`enter` puts the folder and the way together, looks for `assets/tiles.png`, and moves there if it exists. `||` stops at the first success, so the three places are tried in order.

`paths_begin` also remembers the name of the user folder. If there is none, `user` is empty.

### `paths_start` and `paths_user`

`paths_start` is what the game calls: the real system, the real variables, the real program. `paths_user("slot1.sav")` returns the full name. This is also the moment when the folder is created: `MakeDirectory` of raylib makes it together with every folder above it that is missing, and returns 0 when all is well, also when it was there before. Without a user folder the function returns an empty text, and no file can be opened under that name, so the caller sees a normal error.

Why so late? A program that ends at once, because a file is missing, should leave no traces on the computer.

### `paths_replace_with` and `swap`

The first line tries the plain rename. On macOS and Linux that is the end of it. If it fails, `swap` takes the three steps. `remove(old)` at the beginning clears away an old file from a crash.

The last line does one of two things: after a success it deletes the old save, and after a failure it moves it back. The function that renames is an argument, and that is how a Mac can pretend to be Windows.

### The changes in `savegame.c` and `game.c`

In `store`, `rename` became `paths_replace`, and an empty name is refused. Without that question the game would write a file called `.tmp` into the working folder. We found out because such a file was lying in our lesson. In `game.c` every file name of the player is now wrapped in `paths_user`: the options, the keys and the slot. `take_key` is new only because `update_binding` became too long. `game_run` calls `paths_start` before anything else, with the messages of raylib switched off. If the assets are missing, the manifest check says so a moment later.

### `selfcheck_saves`

It saves twice into `check.sav`, loads it, and deletes it. Twice, because the second time there is an old file to replace. The name is one that the game never uses, so no slot is in danger.

### The home for checks

`env HOME=... ./kengine --check` starts the program with another `HOME`. In `doubleclick.sh` the option `--env` of `open` does the same. `mktemp -d` makes an empty folder with a new name, and `trap` deletes it when the script ends.

## Under the hood

- **macOS guards some folders.** The first version of `doubleclick.sh` put the pretended home inside the lesson, which lay on the Desktop. The app stood still and never answered: macOS wanted to ask the user whether this app may use the Desktop. `Application Support` and temporary folders need no such question. That is one more reason to use the place the system gives you.
- **Three steps are not atomic.** If the power goes out between step 1 and step 2, the slot is empty, and the save is still there under the name `slot1.sav.old`. The plain rename on macOS and Linux has no such gap. Windows has a function of its own, `MoveFileEx`, that can replace a file. It would be the next improvement for somebody who can test it.
- **Forward slashes work on Windows.** We put `/` between the folder and the file name everywhere, and Windows accepts it.
- **`GetApplicationDirectory` ends with a slash.** That is why `enter` puts nothing in between.

## Testing

`tests/paths_test.c` pretends a lot:

- the folder is right for all three systems, with and without `XDG_DATA_HOME`
- empty and incomplete values are ignored, and without any variable there is no folder
- a name that needs 18 bytes fits into 18 and is refused for 17
- without a user folder the game starts, saving fails politely, and no stray file is left behind
- starting the game creates no folder yet
- from the folder `/` the assets next to the program are found, and those in an app before all others
- with a rename that behaves as on Windows a file is replaced, and when the rename fails, the old file is back
- saving twice into one slot works and leaves no `.tmp` and no `.old`

We broke it three times. We accepted relative folders, we did not move the old save back, and we took the second way out completely. The test failed every time.

**What was not tested:** this lesson was run on macOS only. All files in `src/` were also compiled for Linux and Windows without a warning, but the program was never started there. The way of replacing a file on Windows was tried with a pretended rename, not on a real Windows computer.

## Common mistakes

- **Saving next to the program.** It works for you and fails for a player who may not write there.
- **Asking for the system in ten files.** Keep it in one module.
- **Trusting a variable.** It can be missing, empty or nonsense.
- **Deleting the old save before the new one is in place.** One crash, and both are gone.
- **Testing with real saves.** Give the test a home of its own.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make doubleclick` ends with `check: ok`.
- You can say where the saves are on macOS, Linux and Windows.
- You can explain how a test on a Mac checks a Windows path.
- You know why the new save is not renamed directly on Windows.

## Exercises

1. `XDG_DATA_HOME` is `data/ana` and `HOME` is `/home/ana`. Which folder does the game use on Linux?
2. Add a row for a system of your own that keeps files in `$HOME/games/kENGINE`. Which places change?
3. After a crash there is `slot1.sav.old` and no `slot1.sav`. Write `paths_rescue`, which puts it back.
4. Show the user folder in the options menu, so that players can find their saves.

## Answers

1. `/home/ana/.local/share/kENGINE`. The first value is not absolute, so it is ignored.
2. A name in `os_t`, a row in the table and the number `PLACES`, and a line in `paths_os`.
3. If the slot does not exist and the old file does, rename the old file to the slot. Call it before a slot is read, and test it with two small text files.
4. Call `menu_note` with `paths_user("")` when the options are on the screen.

## What you learned

- A program can find its files from its own place on the disk.
- Files of the player live in a folder that the system names.
- Code that only thinks about texts can be tested for every system.
- Replace a file so that one good copy exists at every moment.

## Next

[Lesson 0xED - Self-Contained Libraries](chapter-0xED-self-contained-libraries.md): the app finds its own files now. But it still borrows raylib from Homebrew, and your friends do not have that.
