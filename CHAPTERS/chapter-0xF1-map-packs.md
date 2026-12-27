# Lesson 0xF1 - Map Packs

> **Before you start:** [Lesson 0xF0 - Mod Support](chapter-0xF0-mod-support.md)
>
> **Goal:** play campaigns that other people made. A map pack is a folder with maps and a small text list. Before the first step the game checks every map from start to exit, and a bad pack is refused with a sentence that says what is wrong. The game comes with a pack of its own, *The Annex*, with two levels.
>
> **Files:** [`lessons/0xF1-map-packs/`](../lessons/0xF1-map-packs/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. `F3` shows and hides the measurements.

## What you need

- Lesson `0xF0` finished
- Python 3 only if you want to make maps from text plans. Tiled works as well

## New words

| Word | Meaning |
| --- | --- |
| map pack | a folder with a campaign: several maps and a list |
| untrusted input | data from somebody we do not know, which may be wrong or made to harm |
| to validate | to check that data follows the rules before using it |
| reachable | there is a way to it |
| flood fill | marking all cells that can be reached, like water that spreads |
| par | the time in which a good player finishes a level |
| escape code | secret letters that change colors or clear a terminal |

## A list in plain text

This is the whole list of The Annex, `assets/packs/annex/pack.cfg`:

```text
kengine-pack 1
# A small campaign that comes with the game.
name The Annex
level store.json 30 The Store Room
level stair.json 60 The Long Stair
```

The first line says what kind of file this is, and in which version of the format. After `level` come the file, the par time in seconds and the title. Lines with `#` are notes for people. Everything else is an error, and the message names the line: `line 3: unknown word`.

Why no more than that? Every feature of a format must be checked, and every check can be wrong. Eight levels, 32 letters for a title and 2,048 bytes for the list are enough.

## The campaign becomes a choice

So far the six levels were a fixed table that every module read. Now `campaign_now()` answers the question "which campaign?", and the menu can change the answer with `campaign_use`. The Keep is the answer as long as nobody chooses.

Saves need the same care. Slot 1 of The Annex must not write over slot 1 of The Keep. So the name of the pack goes into the file name: `slot1.sav` and `annex-slot1.sav`. For that reason the folder of a pack may have only small letters, digits, `-` and `_` in its name.

## What can be wrong with a map?

`level_load` already refuses files that are no maps. But a map can be read without a mistake and still be impossible to play:

| Problem | What would happen without the check |
| --- | --- |
| picture number 99 | walls with a wrong picture |
| ceiling at 900,000,000 | the drawing code stacks wall pieces without an end |
| start inside a wall | the player cannot move |
| a door that no line opens | the player is stuck |
| the key behind its own door | the player is stuck, but only after ten minutes |

`mapcheck.c` has one small function for each of these. The first one that finds something stops the check and says where, for example `player_start at 0,1: no room to stand`.

## Is there a way out?

The last problem in the table is the hardest. A map can be perfect in every detail and still have no way to the exit. `reach.c` finds out with a flood fill that knows about keys:

1. Mark the cell of the start.
2. From each marked cell go to the four neighbors. Mark a neighbor when the step is at most 0.55 units high and there is room for the body. Doors open, lifts carry you.
3. Is there a key on a marked cell? Remember it. Is there a teleporter? Mark the place where it leads.
4. If anything new was found in 2 or 3, begin again at 2.
5. Nothing new? Then look whether a line of the exit touches a marked cell.

The red door of the store room shows why step 4 is needed. In the first round the water stops at the door, but it finds the red key in the south. In the second round it flows through the door and reaches the exit.

The check is friendly in one way: it ignores enemies. It proves that a way exists, not that you survive it.

## The code

```text
src/
  mapcheck.h, mapcheck.c       <- new: can this map be played?
  packs.h, packs.c             <- new: reads and checks the packs
  reach.h, reach.c             <- new: is there a way to the exit?
  campaign.h, campaign.c       <- changed: the campaign can be exchanged
  flow.h, flow.c               <- changed: asks for the campaign
  game.h, game.c               <- changed: choosing a pack, --packs
  modcheck.h, modcheck.c       <- changed: maps of mods go through mapcheck
  savegame.h, savegame.c       <- changed: a file name for each campaign
  selfcheck.h, selfcheck.c     <- changed: the bot plays the packs, too
  shell.h, shell.c             <- changed: a menu for packs
  tiledmap.c                   <- changed: refuses impossible tile sizes
tests/
  mapcheck_test.c              <- new: one damaged map for each rule
  packs_test.c                 <- new: lists, names, and the bot
  manifest_test.c              <- changed: counts the new files
  selfcheck_test.c             <- changed: knows about campaigns
tools/
  annex.txt                    <- new: the plans of the two maps
  carve.py                     <- new: turns plans into Tiled maps
  manifest.c                   <- changed: knows the ending .cfg
assets/packs/annex/
  store.json                   <- new: made by carve.py
  pack.cfg                     <- new: the list
  stair.json                   <- new: made by carve.py
assets/
  manifest.txt                 <- changed: made with make manifest
Makefile                       <- changed: the number of the lesson
changes.txt                    <- changed: one more line
```

The two maps are long files that a program writes, so we show their plans in `tools/annex.txt` instead.

These files in `src/` did not change. Each one was explained in the lesson on the right:

| Files in `src/` | What they do | Lesson |
| --- | --- | --- |
| `json.h`, `json.c` | turns JSON text into values | `0x62` |
| `textfile.h`, `textfile.c` | reads a whole text file | `0x62` |
| `tiledmap.h` | reads a Tiled map | `0x62` |
| `sectors.h`, `sectors.c` | floor and ceiling heights per cell | `0x62` |
| `path.h`, `path.c` | shortest ways on a grid | `0x36` |
| `rng.h`, `rng.c` | random numbers from a seed | `0x0E` |
| `health.h`, `health.c` | health, armor and damage | `0x8A` |
| `ticker.h`, `ticker.c` | fixed steps from frame times | `0x0B` |
| `defs.h`, `defs.c` | tables of weapons, enemies and items | `0xC0` |
| `level.h`, `level.c` | a map in play: heights, collisions, sight | `0xC0` |
| `sim.h`, `sim.c` | the whole state of a level and its step | `0xC1`, complete in `0xC6` |
| `player.h`, `player.c` | walking, looking, falling | `0xC1` |
| `mover.h`, `mover.c` | doors and lifts | `0xC1` |
| `lines.h`, `lines.c` | what happens when a line is used or crossed | `0xC1` |
| `world.h`, `world.c` | draws walls, floors and ceilings | `0xC1`, `0xF0` |
| `item.h`, `item.c` | picking things up | `0xC2` |
| `sprites.h`, `sprites.c` | draws enemies and items | `0xC2`, `0xF0` |
| `arms.h`, `arms.c` | weapons and ammunition | `0xC3` |
| `shot.h`, `shot.c` | bullets, rockets, fireballs | `0xC3` |
| `hud.h`, `hud.c` | status bar and weapon picture | `0xC3`, `0xF0` |
| `view.h`, `view.c` | camera and the order of drawing | `0xC3` |
| `enemy.h`, `enemy.c` | what enemies do | `0xC4` |
| `audio.h`, `audio.c` | plays the sounds | `0xC5`, `0xF0` |
| `bot.h`, `bot.c` | a program that plays | `0xC5` |
| `intro.h`, `intro.c` | the typed story | `0xC8` |
| `menu.h`, `menu.c` | moving through and drawing menus | `0xC8`, `0xC9` |
| `settings.h`, `settings.c` | the options and their file | `0xCA` |
| `binds.h`, `binds.c` | the keys and their file | `0xCB` |
| `codec.h`, `codec.c` | numbers to bytes and back, checksum | `0xCC` |
| `ending.h`, `ending.c` | results of a level and of the run | `0xCD` |
| `main.c` | hands the command line to `game_run` | `0xC0`, `0xEA` |
| `polish.h`, `polish.c` | shaking, flashes, sparks and footsteps | `0xDA` |
| `polish_draw.h`, `polish_draw.c` | draws and plays them | `0xDA`, `0xF0` |
| `notes.h`, `notes.c` | turns the changes into release notes | `0xDD` |
| `version.h` | the one version number | `0xDE`, `0xF0` |
| `credits.h`, `credits.c` | names after the ending | `0xDF` |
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
| `safepath.h`, `safepath.c` | finds files inside a folder and refuses every way out | `0xF0` |
| `mods.h`, `mods.c` | lists the mods and chooses between their files and ours | `0xF0` |

```c
// src/mapcheck.h
#ifndef MAPCHECK_H
#define MAPCHECK_H

#include <stdbool.h>

// Longest explanation with its end.
#define MAPCHECK_TEXT 128

/**
 * @brief Whether a map can be played from the start to the exit
 *
 * @param path Tiled map file, from anybody
 * @param why receives the first problem, MAPCHECK_TEXT bytes, or nothing
 * @return true when the map is fine
 */
bool mapcheck_file(const char *path, char *why);

#endif // MAPCHECK_H
```

```c
// src/mapcheck.c
#include "mapcheck.h"
#include "reach.h"
#include "sim.h"
#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>

// Longest side of a map, because enemies find their way on 64 by 64 cells.
#define SIDE_MAX 64
// Highest and lowest floor or ceiling in units.
#define HEIGHT_MAX 64.0f
// Number of pictures in assets/tiles.png.
#define PICTURES 16

// Map that is being checked, and the place for the explanation.
static level_t level;
static char *reason;

/**
 * @brief Replace every letter that could confuse a terminal
 *
 * @param text text that may contain names from the file
 * @return none
 */
static void clean(char *text) {
  for (; *text != '\0'; ++text)
    *text = isprint((unsigned char)*text) ? *text : '?';
}

/**
 * @brief Write down a problem
 *
 * @param format text as for printf
 * @param ... values
 * @return false, so that a check can end with it
 */
static bool fail(const char *format, ...) {
  va_list args;
  va_start(args, format);
  vsnprintf(reason, MAPCHECK_TEXT, format, args);
  va_end(args), clean(reason);
  return false;
}

/**
 * @brief The map is not too large and nothing in it was left out
 *
 * @param m map
 * @return true when all is well
 */
static bool check_size(const tiled_map_t *m) {
  if (m->width > SIDE_MAX || m->height > SIDE_MAX)
    return fail("%d by %d cells, at most 64 by 64", m->width, m->height);
  return m->dropped == 0 ||
         fail("%d objects have no type or are too many", m->dropped);
}

/**
 * @brief Every sector has its floor below its ceiling, at a sensible height
 *
 * @param m map
 * @return true when all is well
 */
static bool check_sectors(const tiled_map_t *m) {
  for (int i = 1; i < m->def_count; ++i) {
    float low = m->defs[i].floor, high = m->defs[i].ceil;
    if (low < -HEIGHT_MAX || high > HEIGHT_MAX || high < low)
      return fail("sector %d: floor %g and ceiling %g", i, low, high);
  }
  return true;
}

/**
 * @brief Every cell of a layer uses a picture that exists
 *
 * @param m map
 * @param layer walls, floors or ceilings
 * @return true when all is well
 */
static bool check_pictures(const tiled_map_t *m, const int *layer) {
  int w = m->width;
  for (int i = 0; i < w * m->height; ++i)
    if (layer[i] < 1 || layer[i] > PICTURES)
      return fail("cell %d,%d: there is no picture %d", i % w, i / w, layer[i]);
  return true;
}

/**
 * @brief Whether the player can stand in the middle of a cell
 *
 * @param at any point of the cell
 * @return true when there is a floor and enough room
 */
static bool standing(Vector2 at) {
  Vector2 p = {floorf(at.x) + 0.5f, floorf(at.y) + 0.5f};
  float z = level_floor(&level, p, PLAYER_RADIUS);
  return level_fits(&level, p, z, PLAYER_RADIUS, PLAYER_HEIGHT);
}

/**
 * @brief The player can stand where the level begins
 *
 * @param m map
 * @return true when all is well
 */
static bool check_start(const tiled_map_t *m) {
  int x = (int)m->spawn.x, y = (int)m->spawn.y;
  return standing(m->spawn) ||
         fail("player_start at %d,%d: no room to stand", x, y);
}

/**
 * @brief A thing is known and stands on a floor
 *
 * @param t thing
 * @return true when all is well
 */
static bool check_thing(const thing_t *t) {
  sectormap_t v = level_view(&level);
  if (kind_find(t->type) == K_NONE)
    return fail("thing at %d,%d: unknown type %s", t->x, t->y, t->type);
  return sector_id(&v, t->x, t->y) != 0 ||
         fail("%s at %d,%d: not on a floor", t->type, t->x, t->y);
}

/**
 * @brief Whether a point is inside the map or on its edge
 *
 * @param p point
 * @return true inside
 */
static bool inside(Vector2 p) {
  return p.x >= 0.0f && p.y >= 0.0f && p.x <= (float)level.map.width &&
         p.y <= (float)level.map.height;
}

/**
 * @brief Whether a line acts on a sector
 *
 * @param special what the line does
 * @return true for doors, lifts and teleporters
 */
static bool needs_tag(int special) {
  return special != SP_NONE && special != SP_EXIT && special != SP_SECRET;
}

/**
 * @brief A line that needs a sector finds one, a teleporter finds room
 *
 * @param n number of the line, from 1
 * @param l line
 * @return true when all is well
 */
static bool check_tag(int n, const linedef_t *l) {
  Vector2 to;
  bool found = level_tag_center(&level, l->tag, &to);
  if (needs_tag(l->special) && !found)
    return fail("line %d: no sector has the tag %d", n, l->tag);
  bool room = l->special != SP_TELEPORT || standing(to);
  return room || fail("line %d: no room to land", n);
}

/**
 * @brief A line lies on the map and does something we know
 *
 * @param n number of the line, from 1
 * @param l line
 * @return true when all is well
 */
static bool check_line(int n, const linedef_t *l) {
  if (!inside(l->a) || !inside(l->b))
    return fail("line %d: not on the map", n);
  if (l->special < SP_NONE || l->special > SP_TELEPORT)
    return fail("line %d: unknown special %d", n, l->special);
  return check_tag(n, l);
}

/**
 * @brief Every thing and every line is fine
 *
 * @param m map
 * @return true when all is well
 */
static bool check_objects(const tiled_map_t *m) {
  bool ok = true;
  for (int i = 0; ok && i < m->thing_count; ++i)
    ok = check_thing(&m->things[i]);
  for (int i = 0; ok && i < m->line_count; ++i)
    ok = check_line(i + 1, &m->lines[i]);
  return ok;
}

/**
 * @brief The cells of the map make sense
 *
 * @param m map
 * @return true when all is well
 */
static bool check_cells(const tiled_map_t *m) {
  return check_size(m) && check_sectors(m) && check_pictures(m, m->walls) &&
         check_pictures(m, m->floors) && check_pictures(m, m->ceilings);
}

bool mapcheck_file(const char *path, char *why) {
  const tiled_map_t *m = &level.map;
  reason = why, why[0] = '\0';
  if (!level_load(&level, path))
    return fail("%s", tiled_error_name(m->error));
  return check_cells(m) && check_start(m) && check_objects(m) &&
         (reach_exit(&level) || fail("no way from the start to an exit"));
}
```

```c
// src/packs.h
#ifndef PACKS_H
#define PACKS_H

#include "campaign.h"
#include "mapcheck.h"
#include "safepath.h"
#include <stdio.h>

// Folder of the packs inside the user folder, and those of the game.
#define PACKS_FOLDER "packs"
#define PACKS_SHIPPED "assets/packs"
// The list inside a pack.
#define PACK_FILE "pack.cfg"
// Most packs, and most levels in one of them.
#define PACKS_MAX 5
#define PACK_LEVELS 8
// Longest folder name and longest title, with their ends.
#define PACK_ID 24
#define PACK_TITLE 32

/**
 * @brief One map pack
 */
typedef struct {
  char id[PACK_ID];                     // Name of the folder.
  char name[PACK_TITLE];                // Name for the player.
  char titles[PACK_LEVELS][PACK_TITLE]; // Names of the levels.
  char folder[SAFE_PATH];               // Full name of the folder.
  char files[PACK_LEVELS][SAFE_PATH];   // Full names of the maps.
  stage_t stages[PACK_LEVELS];          // The levels for the campaign.
  campaign_t campaign;                  // What campaign_use receives.
  char why[MAPCHECK_TEXT * 2];          // First problem, empty when it is fine.
} pack_t;

/**
 * @brief Read the list of a pack and check every map in it
 *
 * @param p pack, filled in, must stay where it is as long as it is played
 * @param home folder that holds the folder of the pack
 * @param id name of the folder
 * @return true when the pack can be played, otherwise p->why says why not
 */
bool pack_load(pack_t *p, const char *home, const char *id);

/**
 * @brief Find the packs of the game, then those of the player
 *
 * @param shipped folder with the packs of the game
 * @param user folder with the packs of the player, need not exist
 * @return number of packs, the damaged ones included
 */
int packs_open(const char *shipped, const char *user);

/**
 * @brief One pack
 *
 * @param i number from 0
 * @return pack, NULL when there is none
 */
const pack_t *packs_get(int i);

/**
 * @brief Print every pack with its levels or its problem
 *
 * @param out receives the lines
 * @return number of packs that cannot be played
 */
int packs_report(FILE *out);

#endif // PACKS_H
```

```c
// src/packs.c
#include "packs.h"
#include "raylib.h"
#include "textfile.h"
#include <ctype.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

// Largest list in bytes, and most lines in it.
#define LIST_MAX 2048
#define LINES_MAX 64
// First line of every list. The number changes when the format changes.
#define MAGIC "kengine-pack 1"
// Longest time a level may ask for, in seconds.
#define PAR_MAX 3600

// All packs.
static pack_t packs[PACKS_MAX];
static int count;
// Text of the list that is being read, with room for one byte too many.
static char text[LIST_MAX + 2];
static char *lines[LINES_MAX];

/**
 * @brief Write down a problem
 *
 * @param p pack
 * @param format text as for printf
 * @param ... values
 * @return false, so that a check can end with it
 */
static bool fail(pack_t *p, const char *format, ...) {
  va_list args;
  va_start(args, format);
  vsnprintf(p->why, sizeof(p->why), format, args);
  va_end(args);
  return false;
}

/**
 * @brief Whether a folder name can be part of the name of a save file
 *
 * Only small letters, because some disks do not tell "Annex" from "annex".
 *
 * @param id name of the folder
 * @return true for small letters, digits, '-' and '_'
 */
static bool good_id(const char *id) {
  size_t n = strspn(id, "abcdefghijklmnopqrstuvwxyz0123456789-_");
  return n > 0 && n < PACK_ID && id[n] == '\0';
}

/**
 * @brief Copy a title when it is short and has only letters we can draw
 *
 * @param to receives the title, PACK_TITLE bytes
 * @param from text from the list
 * @return true when it was copied
 */
static bool copy_title(char *to, const char *from) {
  size_t n = strlen(from);
  bool ok = n > 0 && n < PACK_TITLE;
  for (size_t i = 0; ok && i < n; ++i)
    ok = isprint((unsigned char)from[i]);
  return ok && strcpy(to, from) == to;
}

/**
 * @brief Find a map inside a pack
 *
 * @param folder folder of the pack
 * @param file name of the map
 * @param out receives the full name, SAFE_PATH bytes
 * @return NULL, or what is wrong
 */
static const char *find_map(const char *folder, const char *file, char *out) {
  safe_t s = safepath_file(folder, file, out);
  return s == SAFE_OK ? NULL : TextFormat("level %s", safepath_text(s));
}

/**
 * @brief Store the next level after its line was taken apart
 *
 * @param p pack
 * @param file name of the map inside the pack
 * @param par seconds a good run takes
 * @param title name of the level
 * @return NULL, or what is wrong
 */
static const char *add_level(pack_t *p, const char *file, int par,
                             const char *title) {
  int i = p->campaign.count++;
  p->stages[i] = (stage_t){p->titles[i], p->files[i], par, ""};
  if (par < 1 || par > PAR_MAX || !copy_title(p->titles[i], title))
    return "level has a bad time or title";
  return find_map(p->folder, file, p->files[i]);
}

/**
 * @brief Read "file seconds title"
 *
 * @param p pack
 * @param rest text after the word level
 * @return NULL, or what is wrong
 */
static const char *read_level(pack_t *p, const char *rest) {
  char file[SAFE_NAME];
  int par = 0, at = 0, n = sscanf(rest, "%95s %5d %n", file, &par, &at);
  if (n != 2 || at == 0)
    return "write: level, file, seconds, title";
  return p->campaign.count < PACK_LEVELS ? add_level(p, file, par, rest + at)
                                         : "more than 8 levels";
}

/**
 * @brief Read one line after the first
 *
 * @param p pack
 * @param line line without spaces at its ends
 * @return NULL, or what is wrong
 */
static const char *read_line(pack_t *p, const char *line) {
  if (strncmp(line, "level ", 6) == 0)
    return read_level(p, line + 6);
  if (strncmp(line, "name ", 5) == 0)
    return copy_title(p->name, line + 5) ? NULL : "bad name";
  return line[0] == '\0' || line[0] == '#' ? NULL : "unknown word";
}

/**
 * @brief Read every line of the list
 *
 * @param p pack
 * @return true when all are fine
 */
static bool read_lines(pack_t *p) {
  int n = text_lines(text, lines, LINES_MAX), i = 1;
  bool ok = n > 0 && strcmp(lines[0], MAGIC) == 0;
  const char *why = ok ? NULL : "must be " MAGIC;
  while (why == NULL && i < n)
    why = read_line(p, lines[i++]);
  return why == NULL || fail(p, "line %d: %s", i, why);
}

/**
 * @brief Read a file that must be a text of at most LIST_MAX bytes
 *
 * @param path full name
 * @return false when it is larger, cannot be read or has a zero byte in it
 */
static bool slurp(const char *path) {
  int n = file_read(path, text, sizeof(text));
  return n >= 0 && n <= LIST_MAX && (int)strlen(text) == n;
}

/**
 * @brief Read the list of a pack into the memory
 *
 * @param p pack with its folder
 * @return true when it is a text that is not too large
 */
static bool read_text(pack_t *p) {
  char path[SAFE_PATH];
  safe_t s = safepath_file(p->folder, PACK_FILE, path);
  if (s != SAFE_OK)
    return fail(p, PACK_FILE " %s", safepath_text(s));
  return slurp(path) || fail(p, PACK_FILE " is too large or is no text");
}

/**
 * @brief The list named the pack and at least one level
 *
 * @param p pack
 * @return true when all is well
 */
static bool check_complete(pack_t *p) {
  if (p->name[0] == '\0')
    return fail(p, PACK_FILE " has no line with the name");
  return p->campaign.count > 0 || fail(p, PACK_FILE " has no level");
}

/**
 * @brief Check every map of a pack
 *
 * @param p pack
 * @return true when all can be played
 */
static bool check_maps(pack_t *p) {
  char why[MAPCHECK_TEXT];
  for (int i = 0; i < p->campaign.count; ++i)
    if (!mapcheck_file(p->files[i], why))
      return fail(p, "%s: %s", GetFileName(p->files[i]), why);
  return true;
}

/**
 * @brief Find the folder of a pack
 *
 * @param p pack
 * @param home folder that holds the folder of the pack
 * @param id name of the folder
 * @return true when it is a real folder with a good name
 */
static bool find_folder(pack_t *p, const char *home, const char *id) {
  snprintf(p->id, sizeof(p->id), "%s", id);
  if (!good_id(id))
    return fail(p, "the folder needs a short name in small letters");
  safe_t s = safepath_folder(home, id, p->folder);
  return s == SAFE_OK || fail(p, "the folder %s", safepath_text(s));
}

bool pack_load(pack_t *p, const char *home, const char *id) {
  memset(p, 0, sizeof(*p));
  bool ok = find_folder(p, home, id) && read_text(p) && read_lines(p) &&
            check_complete(p) && check_maps(p);
  p->campaign = (campaign_t){p->id, p->name, p->stages, p->campaign.count};
  return ok;
}

/**
 * @brief Whether an earlier pack has the same name
 *
 * @param id name of the folder
 * @return true when one has
 */
static bool taken(const char *id) {
  for (int i = 0; i < count; ++i)
    if (strcmp(packs[i].id, id) == 0)
      return true;
  return false;
}

/**
 * @brief Add one pack, damaged or not
 *
 * @param home folder that holds the folder of the pack
 * @param id name of the folder
 * @return none
 */
static void add(const char *home, const char *id) {
  if (id[0] == '.' || count == PACKS_MAX)
    return;
  if (pack_load(&packs[count], home, id) && taken(id))
    fail(&packs[count], "another pack has the same name");
  ++count;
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
 * @brief Add every pack in a folder
 *
 * @param home folder that exists
 * @return none
 */
static void add_all(const char *home) {
  FilePathList l = LoadDirectoryFiles(home);
  qsort(l.paths, l.count, sizeof(l.paths[0]), by_name);
  for (unsigned i = 0; i < l.count; ++i)
    add(home, GetFileName(l.paths[i]));
  UnloadDirectoryFiles(l);
}

int packs_open(const char *shipped, const char *user) {
  campaign_use(NULL), count = 0;
  if (DirectoryExists(shipped))
    add_all(shipped);
  if (DirectoryExists(user))
    add_all(user);
  return count;
}

const pack_t *packs_get(int i) {
  return i >= 0 && i < count ? &packs[i] : NULL;
}

/**
 * @brief Print one pack
 *
 * @param p pack
 * @param out receives the lines
 * @return 1 when it cannot be played, 0 otherwise
 */
static int print_pack(const pack_t *p, FILE *out) {
  bool bad = p->why[0] != '\0';
  fprintf(out, "pack %s: %s\n", p->id, bad ? p->why : p->name);
  for (int i = 0; !bad && i < p->campaign.count; ++i)
    fprintf(out, "  %d. %s, %d s\n", i + 1, p->titles[i], p->stages[i].par);
  return bad;
}

int packs_report(FILE *out) {
  int bad = 0;
  for (int i = 0; i < count; ++i)
    bad += print_pack(&packs[i], out);
  return fprintf(out, "packs: %d, cannot be played: %d\n", count, bad), bad;
}
```

```c
// src/reach.h
#ifndef REACH_H
#define REACH_H

#include "level.h"

/**
 * @brief Whether there is a way from the start to an exit
 *
 * The search walks from cell to cell. It opens doors, takes keys, rides lifts
 * and uses teleporters. Enemies are not considered.
 *
 * @param l level at rest, with every thing and every line on the map
 * @return true when an exit can be reached
 */
bool reach_exit(const level_t *l);

#endif // REACH_H
```

```c
// src/reach.c
#include "reach.h"
#include "defs.h"
#include "sim.h"
#include <math.h>
#include <string.h>

// How far beside a line a cell is looked up, in cells.
#define BESIDE 0.1f

// Neighbor steps.
static const int DIRS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
// Cells that can be reached, and keys that were found on the way.
static bool seen[MAP_MAX];
static bool keys[3];

/**
 * @brief First action of a line on a sector
 *
 * @param l level
 * @param id sector id
 * @return special, SP_NONE when no line moves the sector
 */
static int action_on(const level_t *l, int id) {
  int tag = l->map.defs[id].tag;
  for (int i = 0; tag != 0 && i < l->map.line_count; ++i)
    if (l->map.lines[i].tag == tag && l->map.lines[i].special != SP_TELEPORT)
      return l->map.lines[i].special;
  return SP_NONE;
}

/**
 * @brief Whether a door can be opened with the keys found so far
 *
 * @param special action
 * @return false for a locked door without its key
 */
static bool unlocked(int special) {
  int key = special - SP_DOOR_RED;
  return key < 0 || key > 2 || keys[key];
}

/**
 * @brief Ceiling of a sector as somebody meets it who walks through
 *
 * A door opens as high as the sector next to it.
 *
 * @param l level
 * @param id sector id
 * @param next sector id on the other side
 * @return height
 */
static float open_ceiling(const level_t *l, int id, int next) {
  int s = action_on(l, id);
  bool door = s == SP_DOOR || (s >= SP_DOOR_RED && s <= SP_DOOR_YELLOW);
  return l->live[door ? next : id].ceil;
}

/**
 * @brief Whether a body fits through from one sector to the next
 *
 * @param l level
 * @param a sector id that is left
 * @param b sector id that is entered
 * @return true when an open door, a lift or a low step allows it
 */
static bool passes(const level_t *l, int a, int b) {
  bool lift = action_on(l, a) == SP_LIFT || action_on(l, b) == SP_LIFT;
  float top = fminf(open_ceiling(l, a, b), open_ceiling(l, b, a));
  float from = l->live[a].floor, to = l->live[b].floor;
  bool room = top - fmaxf(from, to) >= PLAYER_HEIGHT;
  return unlocked(action_on(l, b)) && (lift || (to - from <= STEP_UP && room));
}

/**
 * @brief Mark a cell
 *
 * @param cell cell index
 * @return 1 when it is new, 0 otherwise
 */
static int mark(int cell) {
  int fresh = !seen[cell];
  seen[cell] = true;
  return fresh;
}

/**
 * @brief Mark one neighbor when it can be entered
 *
 * @param l level
 * @param from sector id that is left
 * @param x column of the neighbor
 * @param y row of the neighbor
 * @return 1 when it is new, 0 otherwise
 */
static int enter(const level_t *l, int from, int x, int y) {
  sectormap_t v = level_view(l);
  int to = sector_id(&v, x, y);
  return to != 0 && passes(l, from, to) ? mark(y * v.width + x) : 0;
}

/**
 * @brief Mark every neighbor that can be entered from one cell
 *
 * @param l level
 * @param x column
 * @param y row
 * @return number of new cells
 */
static int spread(const level_t *l, int x, int y) {
  int found = 0, here = l->map.cells[y * l->map.width + x];
  for (int d = 0; d < 4; ++d)
    found += enter(l, here, x + DIRS[d][0], y + DIRS[d][1]);
  return found;
}

/**
 * @brief Spread from every cell found so far
 *
 * @param l level
 * @return number of new cells
 */
static int walk(const level_t *l) {
  int found = 0, w = l->map.width;
  for (int i = 0; i < w * l->map.height; ++i)
    found += seen[i] ? spread(l, i % w, i / w) : 0;
  return found;
}

/**
 * @brief Take a thing when it is a new key on a cell found so far
 *
 * @param l level
 * @param t thing
 * @return 1 for a new key, 0 otherwise
 */
static int take(const level_t *l, const thing_t *t) {
  int key = (int)kind_find(t->type) - K_KEY_RED;
  if (key < 0 || key > 2 || keys[key] || !seen[t->y * l->map.width + t->x])
    return 0;
  return keys[key] = true, 1;
}

/**
 * @brief Whether the cell at a point was found
 *
 * @param l level
 * @param x column with its fraction
 * @param y row with its fraction
 * @return false in walls and outside
 */
static bool seen_at(const level_t *l, float x, float y) {
  sectormap_t v = level_view(l);
  int cx = (int)floorf(x), cy = (int)floorf(y);
  return sector_id(&v, cx, cy) != 0 && seen[cy * v.width + cx];
}

/**
 * @brief Whether the player can get to the middle of a line
 *
 * @param l level
 * @param i line
 * @return true when a cell on one of its sides was found
 */
static bool touched(const level_t *l, const linedef_t *i) {
  float x = (i->a.x + i->b.x) / 2.0f, y = (i->a.y + i->b.y) / 2.0f;
  return seen_at(l, x + BESIDE, y) || seen_at(l, x - BESIDE, y) ||
         seen_at(l, x, y + BESIDE) || seen_at(l, x, y - BESIDE);
}

/**
 * @brief Go through a line when it is a teleporter that was found
 *
 * @param l level
 * @param i line
 * @return 1 when it led to a new cell, 0 otherwise
 */
static int jump(const level_t *l, const linedef_t *i) {
  Vector2 to;
  bool ok = i->special == SP_TELEPORT && touched(l, i) &&
            level_tag_center(l, i->tag, &to);
  return ok ? mark((int)to.y * l->map.width + (int)to.x) : 0;
}

/**
 * @brief Walk, take keys and use teleporters once
 *
 * @param l level
 * @return true when something new was found
 */
static bool explore(const level_t *l) {
  int found = walk(l);
  for (int i = 0; i < l->map.thing_count; ++i)
    found += take(l, &l->map.things[i]);
  for (int i = 0; i < l->map.line_count; ++i)
    found += jump(l, &l->map.lines[i]);
  return found > 0;
}

/**
 * @brief Whether an exit is among the cells that were found
 *
 * @param l level
 * @return true when there is one
 */
static bool found_exit(const level_t *l) {
  for (int i = 0; i < l->map.line_count; ++i)
    if (l->map.lines[i].special == SP_EXIT && touched(l, &l->map.lines[i]))
      return true;
  return false;
}

bool reach_exit(const level_t *l) {
  memset(seen, 0, sizeof(seen)), memset(keys, 0, sizeof(keys));
  mark((int)l->map.spawn.y * l->map.width + (int)l->map.spawn.x);
  while (explore(l))
    continue;
  return found_exit(l);
}
```

```c
// src/campaign.h
#ifndef CAMPAIGN_H
#define CAMPAIGN_H

// Number of levels of the main campaign.
#define CAMPAIGN_COUNT 6

/**
 * @brief One level of the campaign
 */
typedef struct {
  const char *name; // Name for the player.
  const char *file; // Tiled map.
  int par;          // Seconds a good run takes.
  const char *idea; // What the level teaches.
} stage_t;

/**
 * @brief Levels that belong together
 */
typedef struct {
  const char *id;        // Short name for files, empty for the main campaign.
  const char *name;      // Name for the player.
  const stage_t *stages; // Levels in playing order.
  int count;             // Number of levels.
} campaign_t;

/**
 * @brief The levels of the main campaign in playing order
 */
extern const stage_t CAMPAIGN[CAMPAIGN_COUNT];

/**
 * @brief The campaign that is being played
 *
 * @param none
 * @return campaign, the main one until another one is chosen
 */
const campaign_t *campaign_now(void);

/**
 * @brief Choose the campaign to play
 *
 * @param c campaign that stays in memory, NULL for the main one
 * @return none
 */
void campaign_use(const campaign_t *c);

#endif // CAMPAIGN_H
```

```c
// src/campaign.c
#include "campaign.h"
#include <stddef.h>

const stage_t CAMPAIGN[CAMPAIGN_COUNT] = {
    {"The Gatehouse", "assets/maps/level1.json", 60, "walk, doors, a key"},
    {"The Cisterns", "assets/maps/level2.json", 105, "pits and a lift"},
    {"The Foundry", "assets/maps/level3.json", 135, "two keys, crossfire"},
    {"The Archive", "assets/maps/level4.json", 175, "shelves, a teleporter"},
    {"The Pit", "assets/maps/level5.json", 210, "three keys, big fights"},
    {"The Warden", "assets/maps/level6.json", 90, "the last guard"},
};

// The campaign that comes with the game, and the one that is played.
static const campaign_t MAIN = {"", "The Keep", CAMPAIGN, CAMPAIGN_COUNT};
static const campaign_t *now = &MAIN;

const campaign_t *campaign_now(void) { return now; }

void campaign_use(const campaign_t *c) { now = c != NULL ? c : &MAIN; }
```

```c
// src/flow.h
#ifndef FLOW_H
#define FLOW_H

#include "campaign.h"
#include "sim.h"

/**
 * @brief A run through the campaign
 */
typedef struct {
  int level;      // Current level, from 0, the count when finished.
  int skill;      // Difficulty.
  bool carrying;  // False before the first level is finished.
  player_t carry; // Player at the end of the last level.
  tally_t total;  // Counters of all finished levels.
  int ticks;      // Steps of all finished levels.
} flow_t;

/**
 * @brief Start a new run at the first level
 *
 * @param f run
 * @param skill 0 easy, 1 normal, 2 hard
 * @return none
 */
void flow_new(flow_t *f, int skill);

/**
 * @brief Load the current level and hand over the carried player
 *
 * Also used to try a level again: the player gets back what they had when
 * the level began.
 *
 * @param f run
 * @param s simulation to fill
 * @return false when the map cannot be loaded or the run is over
 */
bool flow_enter(const flow_t *f, sim_t *s);

/**
 * @brief Count a finished level and move to the next one
 *
 * @param f run
 * @param s simulation at the exit
 * @return true when there is another level
 */
bool flow_finish(flow_t *f, const sim_t *s);

#endif // FLOW_H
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

/**
 * @brief Load the map of a level, or the one a mod has for it
 *
 * @param level number in the campaign that is being played
 * @param skill difficulty
 * @param s simulation to fill
 * @return false when there is no such level or it cannot be loaded
 */
static bool load(int level, int skill, sim_t *s) {
  const campaign_t *c = campaign_now();
  return level >= 0 && level < c->count &&
         sim_load(s, mods_file(c->stages[level].file), skill);
}

bool flow_enter(const flow_t *f, sim_t *s) {
  if (!load(f->level, f->skill, s))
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
  return ++f->level < campaign_now()->count;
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
 * they replace, and with --packs the map packs and what is wrong with them.
 * With --no-mods it plays without mods.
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
#include "packs.h"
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
  const campaign_t *c = campaign_now();
  return flow.level < c->count ? c->stages[flow.level].file : "no level";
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
 * @brief Choose the campaign of a row, and say why when it cannot be played
 *
 * @param row row, 0 for the main campaign
 * @return none
 */
static void choose_pack(int row) {
  const pack_t *p = packs_get(row - 1);
  bool ok = row == 0 || (p != NULL && p->why[0] == '\0');
  if (ok)
    campaign_use(row == 0 ? NULL : &p->campaign);
  note = ok ? "Chosen. Now start a new game." : p != NULL ? p->why : "No pack";
}

/**
 * @brief Do what a menu row asks for when it concerns the level in play
 *
 * The story belongs to the main campaign, so a pack begins with its level.
 *
 * @param command command
 * @param row row it belongs to
 * @return none
 */
static void execute_level(command_t command, int row) {
  bool pack = campaign_now()->id[0] != '\0';
  if (command == CMD_RETRY || (command == CMD_NEW && pack))
    enter_level();
  if (command == CMD_LOAD || command == CMD_SAVE)
    use_slot(command, paths_user(save_path(row)));
  command == CMD_PACK ? choose_pack(row) : (void)0;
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
 * @brief Name of the pack in a row
 *
 * @param row row, 0 for the main campaign
 * @return name, or a word when there is no pack to play
 */
static const char *pack_value(int row) {
  const pack_t *p = packs_get(row - 1);
  if (p == NULL)
    return row == 0 ? "The Keep" : "-";
  return p->why[0] == '\0' ? p->name : "damaged";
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
  return shell.screen == SCR_PACKS ? pack_value(row) : "";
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
  const stage_t *stages = campaign_now()->stages;
  ending_draw(stages[flow.level - 1].name, &sim.tally, sim.tick);
  menu_note(0.8f, TextFormat("Next: %s", stages[flow.level].name));
}

/**
 * @brief Draw the results of the whole run
 *
 * @param none
 * @return none
 */
static void draw_ending(void) {
  const campaign_t *c = campaign_now();
  ending_draw(c->id[0] == '\0' ? "The keep is dark again" : c->name,
              &flow.total, flow.ticks);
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
 * @brief Find the mods and the packs
 *
 * @param mods false plays without mods
 * @return none
 */
static void open_extras(bool mods) {
  if (mods)
    mods_open(paths_user(MODS_FOLDER), stderr);
  packs_open(PACKS_SHIPPED, paths_user(PACKS_FOLDER));
}

/**
 * @brief List the packs or the mods when the command line asks for it
 *
 * @param argc number of words
 * @param argv words
 * @return exit code, -1 when it does not
 */
static int list_extras(int argc, char **argv) {
  if (asked(argc, argv, "--packs"))
    return packs_report(stdout) == 0 ? 0 : 1;
  return asked(argc, argv, "--mods") ? mods_report(stdout), 0 : -1;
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
  open_extras(!asked(argc, argv, "--no-mods"));
  return list_extras(argc, argv);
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
 * map must pass the same check as the maps of a pack.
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
#include "mapcheck.h"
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
  static char why[MAPCHECK_TEXT];
  return mapcheck_file(path, why) ? NULL : why;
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
// src/savegame.h
#ifndef SAVEGAME_H
#define SAVEGAME_H

#include "flow.h"
#include "version.h"

// Version of the file format: the major version of the game.
#define SAVE_VERSION VERSION_MAJOR
// Number of slots.
#define SAVE_SLOTS 3
// Largest file in bytes.
#define SAVE_MAX 65536

/**
 * @brief Write the whole game, keeping the old file if anything fails
 *
 * @param path file
 * @param f run
 * @param s simulation
 * @return true on success
 */
bool save_write(const char *path, const flow_t *f, const sim_t *s);

/**
 * @brief Read a game
 *
 * The level comes from its map file. Everything that moves comes from the
 * save. A missing, damaged or impossible file changes nothing.
 *
 * @param path file
 * @param f run, untouched on failure
 * @param s simulation, untouched on failure
 * @return true on success
 */
bool save_read(const char *path, flow_t *f, sim_t *s);

/**
 * @brief File name of a slot of the campaign that is being played
 *
 * Every map pack has files of its own, such as "annex-slot1.sav".
 *
 * @param slot 0 to SAVE_SLOTS - 1
 * @return path, valid until the next call
 */
const char *save_path(int slot);

#endif // SAVEGAME_H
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
  static char path[64];
  const char *id = campaign_now()->id, *dash = id[0] != '\0' ? "-" : "";
  snprintf(path, sizeof(path), "%s%sslot%d.sav", id, dash, slot + 1);
  return path;
}
```

```c
// src/selfcheck.h
#ifndef SELFCHECK_H
#define SELFCHECK_H

#include "campaign.h"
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
 * @brief Let the bot play a campaign from the first level on
 *
 * @param c campaign, NULL for the main one, which is chosen again at the end
 * @return number of levels it finished before one failed
 */
int selfcheck_play(const campaign_t *c);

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
#include "packs.h"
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

int selfcheck_play(const campaign_t *c) {
  int done = 0;
  campaign_use(c), flow_new(&flow, 1);
  while (done < campaign_now()->count && finish_level())
    flow_finish(&flow, &sim), ++done;
  return campaign_use(NULL), done;
}

/**
 * @brief Let the bot play a campaign and print how far it came
 *
 * @param c campaign, NULL for the main one
 * @param name word for the output
 * @param count number of levels
 * @return true when it finished the campaign
 */
static bool check_play(const campaign_t *c, const char *name, int count) {
  int done = selfcheck_play(c);
  printf("%s: %d of %d levels finished in %d steps\n", name, done, count,
         flow.ticks);
  return done == count;
}

/**
 * @brief Let the bot play one pack
 *
 * @param p pack
 * @return true when nothing is wrong with it and all levels were finished
 */
static bool check_pack(const pack_t *p) {
  bool ok = p->why[0] == '\0';
  ok ? (void)0 : (void)printf("%s: %s\n", p->id, p->why);
  return ok && check_play(&p->campaign, p->id, p->campaign.count);
}

/**
 * @brief Check the packs that come with the game
 *
 * @param none
 * @return true when there is one and all can be finished
 */
static bool check_packs(void) {
  int n = packs_open(PACKS_SHIPPED, "");
  bool ok = n > 0;
  for (int i = 0; i < n; ++i)
    ok = check_pack(packs_get(i)) && ok;
  return ok;
}

/**
 * @brief Let the bot play everything that comes with the game
 *
 * @param none
 * @return true when all levels can be finished
 */
static bool check_plays(void) {
  bool ok = check_play(NULL, "campaign", CAMPAIGN_COUNT);
  return check_packs() && ok;
}

int selfcheck_run(void) {
  printf("%s\nworking folder: %s\n", VERSION_TITLE, GetWorkingDirectory());
  bool ok = check_files();
  ok = check_saves() && ok;
  ok = check_plays() && ok;
  puts(ok ? "check: ok" : "check: FAILED");
  return ok ? 0 : 1;
}
```

```c
// src/shell.h
#ifndef SHELL_H
#define SHELL_H

#include <stdbool.h>

// Most rows in one menu.
#define ROWS_MAX 10

/**
 * @brief Screens
 */
typedef enum {
  SCR_TITLE,   // First menu.
  SCR_SKILL,   // Choice of difficulty.
  SCR_LOAD,    // Slots to load.
  SCR_SAVE,    // Slots to save.
  SCR_OPTIONS, // Options.
  SCR_KEYS,    // Keys.
  SCR_PAUSE,   // Menu over a stopped game.
  SCR_DEAD,    // The player lost.
  SCR_PACKS,   // Choice of the campaign.
  SCR_INTRO,   // Story.
  SCR_PLAY,    // The game.
  SCR_TALLY,   // Results of a level.
  SCR_ENDING,  // Results of the run.
  SCR_CREDITS, // Who made the game.
  SCR_COUNT,   // Number of screens.
} screen_t;

/**
 * @brief Work the game must do after an input
 */
typedef enum {
  CMD_NONE,   // Nothing.
  CMD_NEW,    // Start a run, the row is the difficulty.
  CMD_LOAD,   // Load the slot of the row.
  CMD_SAVE,   // Save to the slot of the row.
  CMD_RETRY,  // Start the level again.
  CMD_CHANGE, // Change the option of the row by step.
  CMD_BIND,   // Wait for a new key for the row.
  CMD_PACK,   // Choose the campaign of the row, 0 is the main one.
  CMD_QUIT,   // Close the program.
} command_t;

/**
 * @brief Menu keys pressed on one frame
 */
typedef struct {
  int move;   // 1 down, -1 up.
  int step;   // 1 right, -1 left.
  bool enter; // Confirm.
  bool back;  // Go back.
} press_t;

/**
 * @brief One row of a menu
 */
typedef struct {
  const char *text;  // Text, NULL ends the menu.
  screen_t to;       // Screen after Enter.
  command_t command; // Work after Enter.
} row_t;

/**
 * @brief Current screen and row
 */
typedef struct {
  screen_t screen; // Current screen.
  int pick;        // Current row.
  bool playing;    // A game is running behind the menus.
} shell_t;

/**
 * @brief Go to a screen and pick its first row
 *
 * @param s shell
 * @param to screen
 * @return none
 */
void shell_go(shell_t *s, screen_t to);

/**
 * @brief Handle one frame of input on a menu screen
 *
 * @param s shell
 * @param p keys
 * @param row receives the row the command belongs to
 * @return command for the game
 */
command_t shell_input(shell_t *s, press_t p, int *row);

/**
 * @brief Screen that follows a page without a menu
 *
 * @param s intro, results, ending or credits
 * @return SCR_PLAY, SCR_CREDITS or SCR_TITLE
 */
screen_t shell_next(screen_t s);

/**
 * @brief Rows of a screen
 *
 * @param s screen
 * @param count receives the number of rows, 0 for screens without a menu
 * @return first row
 */
const row_t *shell_rows(screen_t s, int *count);

/**
 * @brief Title of a screen
 *
 * @param s screen
 * @return text, empty for screens without a menu
 */
const char *shell_title(screen_t s);

#endif // SHELL_H
```

```c
// src/shell.c
#include "shell.h"
#include "menu.h"
#include <stddef.h>

// Rows of every menu screen.
static const row_t ROWS[SCR_COUNT][ROWS_MAX + 1] = {
    [SCR_TITLE] = {{"New game", SCR_SKILL, CMD_NONE},
                   {"Load game", SCR_LOAD, CMD_NONE},
                   {"Map packs", SCR_PACKS, CMD_NONE},
                   {"Options", SCR_OPTIONS, CMD_NONE},
                   {"Credits", SCR_CREDITS, CMD_NONE},
                   {"Quit", SCR_TITLE, CMD_QUIT}},
    [SCR_SKILL] = {{"Easy", SCR_INTRO, CMD_NEW},
                   {"Normal", SCR_INTRO, CMD_NEW},
                   {"Hard", SCR_INTRO, CMD_NEW}},
    [SCR_LOAD] = {{"Slot 1", SCR_LOAD, CMD_LOAD},
                  {"Slot 2", SCR_LOAD, CMD_LOAD},
                  {"Slot 3", SCR_LOAD, CMD_LOAD}},
    [SCR_SAVE] = {{"Slot 1", SCR_SAVE, CMD_SAVE},
                  {"Slot 2", SCR_SAVE, CMD_SAVE},
                  {"Slot 3", SCR_SAVE, CMD_SAVE}},
    [SCR_OPTIONS] = {{"Volume", SCR_OPTIONS, CMD_NONE},
                     {"Mouse speed", SCR_OPTIONS, CMD_NONE},
                     {"View angle", SCR_OPTIONS, CMD_NONE},
                     {"Fullscreen", SCR_OPTIONS, CMD_NONE},
                     {"Keys", SCR_KEYS, CMD_NONE}},
    [SCR_KEYS] = {{"Forward", SCR_KEYS, CMD_BIND},
                  {"Backward", SCR_KEYS, CMD_BIND},
                  {"Step left", SCR_KEYS, CMD_BIND},
                  {"Step right", SCR_KEYS, CMD_BIND},
                  {"Turn left", SCR_KEYS, CMD_BIND},
                  {"Turn right", SCR_KEYS, CMD_BIND},
                  {"Fire", SCR_KEYS, CMD_BIND},
                  {"Use", SCR_KEYS, CMD_BIND}},
    [SCR_PAUSE] = {{"Resume", SCR_PLAY, CMD_NONE},
                   {"Save game", SCR_SAVE, CMD_NONE},
                   {"Load game", SCR_LOAD, CMD_NONE},
                   {"Options", SCR_OPTIONS, CMD_NONE},
                   {"Leave game", SCR_TITLE, CMD_NONE}},
    [SCR_DEAD] = {{"Try again", SCR_PLAY, CMD_RETRY},
                  {"Load game", SCR_LOAD, CMD_NONE},
                  {"Leave game", SCR_TITLE, CMD_NONE}},
    [SCR_PACKS] = {{"Main campaign", SCR_PACKS, CMD_PACK},
                   {"Pack 1", SCR_PACKS, CMD_PACK},
                   {"Pack 2", SCR_PACKS, CMD_PACK},
                   {"Pack 3", SCR_PACKS, CMD_PACK},
                   {"Pack 4", SCR_PACKS, CMD_PACK},
                   {"Pack 5", SCR_PACKS, CMD_PACK}},
};
// Titles of the menu screens.
static const char *const TITLES[SCR_COUNT] = {
    [SCR_TITLE] = "kENGINE",   [SCR_SKILL] = "How brave?",
    [SCR_LOAD] = "Load game",  [SCR_SAVE] = "Save game",
    [SCR_OPTIONS] = "Options", [SCR_KEYS] = "Keys",
    [SCR_PAUSE] = "Paused",    [SCR_DEAD] = "You died",
    [SCR_PACKS] = "Map packs"};

const row_t *shell_rows(screen_t s, int *count) {
  *count = 0;
  while (ROWS[s][*count].text != NULL)
    ++*count;
  return ROWS[s];
}

const char *shell_title(screen_t s) {
  return TITLES[s] == NULL ? "" : TITLES[s];
}

screen_t shell_next(screen_t s) {
  if (s == SCR_ENDING)
    return SCR_CREDITS;
  return s == SCR_CREDITS ? SCR_TITLE : SCR_PLAY;
}

void shell_go(shell_t *s, screen_t to) {
  s->screen = to, s->pick = 0;
  if (to == SCR_PLAY || to == SCR_TITLE || to == SCR_DEAD)
    s->playing = to == SCR_PLAY;
}

/**
 * @brief Screen that Escape leads to
 *
 * @param s shell
 * @return screen
 */
static screen_t parent(const shell_t *s) {
  if (s->screen == SCR_KEYS)
    return SCR_OPTIONS;
  if (s->screen == SCR_PAUSE)
    return SCR_PLAY;
  return s->playing ? SCR_PAUSE : SCR_TITLE;
}

/**
 * @brief Follow the picked row
 *
 * @param s shell
 * @param r row
 * @return command of the row
 */
static command_t follow(shell_t *s, const row_t *r) {
  if (r->to != s->screen)
    shell_go(s, r->to);
  return r->command;
}

/**
 * @brief Whether the left and right keys change an option
 *
 * @param s shell
 * @param p keys
 * @return CMD_CHANGE or CMD_NONE
 */
static command_t change(const shell_t *s, press_t p) {
  return s->screen == SCR_OPTIONS && p.step != 0 ? CMD_CHANGE : CMD_NONE;
}

command_t shell_input(shell_t *s, press_t p, int *row) {
  int count;
  const row_t *rows = shell_rows(s->screen, &count);
  *row = s->pick = menu_move(s->pick, count, p.move);
  if (p.back)
    shell_go(s, parent(s));
  return p.enter && !p.back ? follow(s, &rows[s->pick]) : change(s, p);
}
```

```c
// src/tiledmap.c
#include "tiledmap.h"
#include "json.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// Tiled's GID flag bits.
#define GID_MASK 0x1FFFFFFFu
// Largest raw GID.
#define GID_MAX 4294967295.0
// Default ceiling when a definition omits it.
#define DEFAULT_CEIL 3.0f
// Largest number the loader accepts, far inside the range of an int.
#define NUM_LIMIT 1.0e9
// Smallest and largest tile in pixels. Positions are divided by it, so a value
// close to 0 would give positions that no int can hold.
#define TILE_MIN 1.0f
#define TILE_LIMIT 4096.0f
// Number of tile layers.
#define GRIDS 4

// Document of the map being read, kept alive for the load.
static json_t doc;
// Tile layers in the order grid_of returns them.
static const char *const GRID_NAMES[GRIDS] = {"sectors", "walls", "floors",
                                              "ceilings"};
// Text by load result.
static const char *const ERRORS[] = {"ok",
                                     "missing, not JSON, or too large",
                                     "missing or unknown schema_version",
                                     "bad map size",
                                     "missing or bad tile layer",
                                     "cell uses an undefined sector",
                                     "no player_start"};

/**
 * @brief First child of an array that may be missing
 *
 * @param j document
 * @param arr array node, or NULL
 * @return first child, or NULL
 */
static const json_node_t *first_of(const json_t *j, const json_node_t *arr) {
  return arr && arr->first >= 0 ? &j->nodes[arr->first] : NULL;
}

/**
 * @brief Next child after this one
 *
 * @param j document
 * @param n child node
 * @return next child, or NULL
 */
static const json_node_t *next_of(const json_t *j, const json_node_t *n) {
  return n->next >= 0 ? &j->nodes[n->next] : NULL;
}

/**
 * @brief Read a number, refusing infinite, not-a-number and huge values
 *
 * @param v node, or NULL
 * @param fallback value when absent or refused
 * @return number
 */
static double number_of(const json_node_t *v, double fallback) {
  double n = json_number(v, fallback);
  return n >= -NUM_LIMIT && n <= NUM_LIMIT ? n : fallback;
}

/**
 * @brief Whether an object's name equals a string
 *
 * @param j document
 * @param obj object node
 * @param want expected name
 * @return true on a match
 */
static bool name_is(const json_t *j, const json_node_t *obj, const char *want) {
  char buf[THING_NAME];
  return json_string(json_get(j, obj, "name"), buf, sizeof(buf)) != NULL &&
         strcmp(buf, want) == 0;
}

/**
 * @brief First child of an array with a given name
 *
 * @param j document
 * @param arr array node, or NULL
 * @param name wanted name
 * @return child, or NULL
 */
static const json_node_t *named_child(const json_t *j, const json_node_t *arr,
                                      const char *name) {
  for (const json_node_t *n = first_of(j, arr); n; n = next_of(j, n))
    if (name_is(j, n, name))
      return n;
  return NULL;
}

/**
 * @brief Read a numeric custom property
 *
 * @param j document
 * @param obj object with a properties array
 * @param key property name
 * @param fallback value when absent
 * @return number
 */
static double prop_num(const json_t *j, const json_node_t *obj, const char *key,
                       double fallback) {
  const json_node_t *p = named_child(j, json_get(j, obj, "properties"), key);
  return number_of(json_get(j, p, "value"), fallback);
}

/**
 * @brief Whether the grid is positive and fits MAP_MAX
 *
 * @param w width
 * @param h height
 * @return true when usable
 */
static bool size_ok(int w, int h) { return w > 0 && h > 0 && w <= MAP_MAX / h; }

/**
 * @brief Read the grid size and the tile size
 *
 * @param m map
 * @param j document
 * @param root root object
 * @return none
 */
static void read_header(tiled_map_t *m, const json_t *j,
                        const json_node_t *root) {
  m->width = (int)number_of(json_get(j, root, "width"), 0);
  m->height = (int)number_of(json_get(j, root, "height"), 0);
  m->tile = (float)number_of(json_get(j, root, "tilewidth"), 1);
}

/**
 * @brief Check the schema version, the size and the tile size
 *
 * @param m map with its header read
 * @param j document
 * @param root root object
 * @return TILED_OK, TILED_SCHEMA or TILED_SIZE
 */
static tiled_error_t check_header(const tiled_map_t *m, const json_t *j,
                                  const json_node_t *root) {
  if ((int)prop_num(j, root, "schema_version", 0) != MAP_SCHEMA)
    return TILED_SCHEMA;
  bool tile = m->tile >= TILE_MIN && m->tile <= TILE_LIMIT;
  return size_ok(m->width, m->height) && tile ? TILED_OK : TILED_SIZE;
}

/**
 * @brief Read one GID and strip its flip flags
 *
 * @param v node
 * @param out receives the tile id
 * @return true when the node is a number a GID can hold
 */
static bool read_gid(const json_node_t *v, int *out) {
  double n = json_number(v, -1);
  if (!(n >= 0 && n <= GID_MAX))
    return false;
  *out = (int)((uint32_t)n & GID_MASK);
  return true;
}

/**
 * @brief Copy a tile layer's data
 *
 * @param out receives the ids
 * @param n cells expected
 * @param j document
 * @param layer layer node, or NULL
 * @return true when the layer has exactly n valid GIDs
 */
static bool read_grid(int *out, int n, const json_t *j,
                      const json_node_t *layer) {
  const json_node_t *v = first_of(j, json_get(j, layer, "data"));
  int i = 0;
  for (; v && i < n && read_gid(v, &out[i]); ++i)
    v = next_of(j, v);
  return v == NULL && i == n;
}

/**
 * @brief Destination of a tile layer
 *
 * @param m map
 * @param i index into GRID_NAMES
 * @return cell array
 */
static int *grid_of(tiled_map_t *m, int i) {
  int *const grids[GRIDS] = {m->cells, m->walls, m->floors, m->ceilings};
  return grids[i];
}

/**
 * @brief Read the four tile layers
 *
 * @param m map
 * @param j document
 * @param layers layers array
 * @return true when all are present and complete
 */
static bool read_grids(tiled_map_t *m, const json_t *j,
                       const json_node_t *layers) {
  int n = m->width * m->height;
  for (int i = 0; i < GRIDS; ++i)
    if (!read_grid(grid_of(m, i), n, j, named_child(j, layers, GRID_NAMES[i])))
      return false;
  return true;
}

/**
 * @brief Build a sector definition from an object
 *
 * @param j document
 * @param o object
 * @return definition
 */
static sector_def_t read_def(const json_t *j, const json_node_t *o) {
  return (sector_def_t){(float)prop_num(j, o, "floor", 0),
                        (float)prop_num(j, o, "ceil", DEFAULT_CEIL),
                        (int)prop_num(j, o, "tag", 0)};
}

/**
 * @brief Add one sector definition object
 *
 * @param m map
 * @param j document
 * @param o object
 * @return none
 */
static void add_def(tiled_map_t *m, const json_t *j, const json_node_t *o) {
  int id = (int)prop_num(j, o, "id", 0);
  if (id <= 0 || id >= DEF_MAX)
    return;
  m->defs[id] = read_def(j, o), m->defined[id] = true;
  if (id >= m->def_count)
    m->def_count = id + 1;
}

/**
 * @brief Copy a string member when it is present and not empty
 *
 * @param v node, or NULL
 * @param buf destination
 * @param cap capacity
 * @return true when copied
 */
static bool read_text(const json_node_t *v, char *buf, int cap) {
  return json_string(v, buf, cap) != NULL && buf[0] != '\0';
}

/**
 * @brief Copy an object's type, or its name when the type is empty
 *
 * @param j document
 * @param o object
 * @param buf destination
 * @param cap capacity
 * @return true when one was found
 */
static bool read_type(const json_t *j, const json_node_t *o, char *buf,
                      int cap) {
  return read_text(json_get(j, o, "type"), buf, cap) ||
         read_text(json_get(j, o, "name"), buf, cap);
}

/**
 * @brief Position of an object in cells
 *
 * @param j document
 * @param o object with x and y in pixels
 * @param tile tile size in pixels
 * @return position, with its fraction
 */
static Vector2 position_of(const json_t *j, const json_node_t *o, float tile) {
  return (Vector2){(float)number_of(json_get(j, o, "x"), 0) / tile,
                   (float)number_of(json_get(j, o, "y"), 0) / tile};
}

/**
 * @brief Store one named thing
 *
 * @param m map
 * @param cell cell
 * @param type type name
 * @return none
 */
static void store_thing(tiled_map_t *m, Vector2 cell, const char *type) {
  thing_t *t = &m->things[m->thing_count++];
  t->x = (int)cell.x, t->y = (int)cell.y;
  snprintf(t->type, sizeof(t->type), "%s", type);
}

/**
 * @brief Route one thing to the spawn or the list, or count it as dropped
 *
 * @param m map
 * @param cell cell
 * @param type type name
 * @return none
 */
static void handle_thing(tiled_map_t *m, Vector2 cell, const char *type) {
  if (strcmp(type, "player_start") == 0)
    m->spawn = cell, m->has_spawn = true;
  else if (m->thing_count < THING_MAX)
    store_thing(m, cell, type);
  else
    ++m->dropped;
}

/**
 * @brief Add one object from the things layer
 *
 * @param m map
 * @param j document
 * @param o object
 * @return none
 */
static void add_thing(tiled_map_t *m, const json_t *j, const json_node_t *o) {
  char type[THING_NAME];
  Vector2 p = position_of(j, o, m->tile);
  if (read_type(j, o, type, sizeof(type)))
    handle_thing(m, (Vector2){floorf(p.x), floorf(p.y)}, type);
  else
    ++m->dropped;
}

/**
 * @brief End point of a line, relative to the object's position
 *
 * @param at object position in cells
 * @param j document
 * @param point polyline point
 * @param tile tile size in pixels
 * @return point in cells
 */
static Vector2 line_point(Vector2 at, const json_t *j, const json_node_t *point,
                          float tile) {
  Vector2 p = position_of(j, point, tile);
  return (Vector2){at.x + p.x, at.y + p.y};
}

/**
 * @brief Build a line from a polyline object
 *
 * @param m map
 * @param j document
 * @param o object
 * @param p first polyline point
 * @return line
 */
static linedef_t read_line(const tiled_map_t *m, const json_t *j,
                           const json_node_t *o, const json_node_t *p) {
  Vector2 at = position_of(j, o, m->tile);
  return (linedef_t){
      line_point(at, j, p, m->tile), line_point(at, j, next_of(j, p), m->tile),
      (int)prop_num(j, o, "special", 0), (int)prop_num(j, o, "tag", 0)};
}

/**
 * @brief Add one object from the linedefs layer
 *
 * @param m map
 * @param j document
 * @param o polyline object with two points
 * @return none
 */
static void add_line(tiled_map_t *m, const json_t *j, const json_node_t *o) {
  const json_node_t *p = first_of(j, json_get(j, o, "polyline"));
  if (p && next_of(j, p) && m->line_count < LINEDEF_MAX)
    m->lines[m->line_count++] = read_line(m, j, o, p);
  else
    ++m->dropped;
}

// Function that adds one object to the map.
typedef void (*add_fn_t)(tiled_map_t *, const json_t *, const json_node_t *);

/**
 * @brief Hand every object of a layer to an add function
 *
 * @param m map
 * @param j document
 * @param layer object layer, or NULL
 * @param add function to call
 * @return none
 */
static void each_object(tiled_map_t *m, const json_t *j,
                        const json_node_t *layer, add_fn_t add) {
  const json_node_t *o = first_of(j, json_get(j, layer, "objects"));
  for (; o; o = next_of(j, o))
    add(m, j, o);
}

/**
 * @brief Whether every used cell has a definition
 *
 * @param m map
 * @return true when defined
 */
static bool defs_ok(const tiled_map_t *m) {
  for (int i = 0; i < m->width * m->height; ++i)
    if (m->cells[i] != 0 && !tiled_defined(m, m->cells[i]))
      return false;
  return true;
}

/**
 * @brief Read the three object layers
 *
 * @param m map
 * @param j document
 * @param layers layers array
 * @return none
 */
static void read_objects(tiled_map_t *m, const json_t *j,
                         const json_node_t *layers) {
  each_object(m, j, named_child(j, layers, "sector_defs"), add_def);
  each_object(m, j, named_child(j, layers, "things"), add_thing);
  each_object(m, j, named_child(j, layers, "linedefs"), add_line);
}

/**
 * @brief Check that the layers agree with each other
 *
 * @param m map with every layer read
 * @return TILED_OK, TILED_SECTOR or TILED_SPAWN
 */
static tiled_error_t check_content(const tiled_map_t *m) {
  if (!defs_ok(m))
    return TILED_SECTOR;
  return m->has_spawn ? TILED_OK : TILED_SPAWN;
}

/**
 * @brief Read every layer and check them
 *
 * @param m map with a checked header
 * @param j document
 * @param layers layers array
 * @return load result
 */
static tiled_error_t read_layers(tiled_map_t *m, const json_t *j,
                                 const json_node_t *layers) {
  if (!read_grids(m, j, layers))
    return TILED_LAYER;
  read_objects(m, j, layers);
  return check_content(m);
}

/**
 * @brief Read the header, then the layers when the header is good
 *
 * @param m map
 * @param j document
 * @param root root object
 * @return load result
 */
static tiled_error_t read_map(tiled_map_t *m, const json_t *j,
                              const json_node_t *root) {
  read_header(m, j, root);
  tiled_error_t e = check_header(m, j, root);
  return e == TILED_OK ? read_layers(m, j, json_get(j, root, "layers")) : e;
}

bool tiled_load(tiled_map_t *m, const char *json) {
  *m = (tiled_map_t){0};
  bool parsed = json_parse(&doc, json);
  m->error = parsed ? read_map(m, &doc, json_root(&doc)) : TILED_JSON;
  if (m->error != TILED_OK && m->error <= TILED_LAYER)
    m->width = 0, m->height = 0;
  return m->error == TILED_OK;
}

bool tiled_defined(const tiled_map_t *m, int id) {
  return id > 0 && id < DEF_MAX && m->defined[id];
}

const char *tiled_error_name(tiled_error_t e) {
  if ((int)e < 0 || e > TILED_SPAWN)
    return "?";
  return ERRORS[e];
}
```

```c
// tests/mapcheck_test.c
#include "campaign.h"
#include "mapcheck.h"
#include "raylib.h"
#include "tiledmap.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Good map that the tests damage, and the damaged copy.
#define GOOD "assets/packs/annex/store.json"
#define BAD "build/bad.json"
// Maps with one random letter.
#define CHANGES 400

// A number among the properties of an object, as Tiled writes it.
#define PROP(name, value)                                                      \
  "\"name\": \"" name "\",\n       \"type\": \"int\",\n"                       \
  "       \"value\": " value "\n"
// The kind of a thing.
#define TYPE(name) "\"type\": \"" name "\""
// The place of the start.
#define START "\"x\": 192.0,\n     \"y\": 192.0"

// Explanation of the last check.
static char why[MAPCHECK_TEXT];

/**
 * @brief One change to a good map and the explanation it must cause
 */
typedef struct {
  const char *from; // Text in the good map, its first place is changed.
  const char *to;   // New text.
  const char *why;  // Part of the explanation.
} damage_t;

// Every rule of the check, broken once.
static const damage_t DAMAGE[] = {
    {"{", "[", "not JSON"},
    {"schema_version", "other_version", "schema_version"},
    {"\"tilewidth\": 128,\n \"type\"", "\"tilewidth\": 1e-9,\n \"type\"",
     "bad map size"},
    {"\"walls\"", "\"wells\"", "tile layer"},
    {TYPE("player_start"), TYPE("item_armor"), "no player_start"},
    {TYPE("enemy_grunt"), TYPE("ghost"), "thing at 9,2: unknown type ghost"},
    {START, "\"x\": 64.0, \"y\": 192.0", "player_start at 0,1: no room"},
    {"\"x\": 1088.0", "\"x\": 99999.0", "at 781,4: not on a floor"},
    {"\"x\": 1088.0", "\"x\": -500.0", "at -4,4: not on a floor"},
    {"\"value\": 3.0", "\"value\": -3.0", "sector 1: floor 0 and ceiling -3"},
    {"\"value\": 3.0", "\"value\": 9e8", "sector 1: floor 0 and ceiling 9e"},
    {"    1,1,1", "    1,99,1", "cell 1,0: there is no picture 99"},
    {PROP("special", "1"), PROP("special", "77"), "unknown special 77"},
    {PROP("tag", "1"), PROP("tag", "9"), "no sector has the tag 1"},
    {TYPE("key_red"), TYPE("item_armor"), "no way from the start"},
    {PROP("special", "3"), PROP("special", "0"), "no way from the start"},
};

/**
 * @brief Write a copy of a map with one text exchanged
 *
 * @param d change
 * @return none
 */
static void spoil(const damage_t *d) {
  char *text = LoadFileText(GOOD), *at = strstr(text, d->from);
  FILE *f = fopen(BAD, "wb");
  assert(at != NULL && f != NULL);
  fwrite(text, 1, (size_t)(at - text), f), fputs(d->to, f);
  fputs(at + strlen(d->from), f), UnloadFileText(text);
  assert(fclose(f) == 0);
}

/**
 * @brief Every map of the game passes
 *
 * @param none
 * @return none
 */
static void test_good(void) {
  assert(mapcheck_file(GOOD, why) && why[0] == '\0');
  assert(!mapcheck_file("build/none.json", why));
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    assert(mapcheck_file(CAMPAIGN[i].file, why));
}

/**
 * @brief Every rule finds its damage and explains it
 *
 * @param none
 * @return none
 */
static void test_damage(void) {
  for (size_t i = 0; i < sizeof(DAMAGE) / sizeof(DAMAGE[0]); ++i) {
    spoil(&DAMAGE[i]);
    bool ok = mapcheck_file(BAD, why);
    printf("  %s\n", why);
    assert(!ok && strstr(why, DAMAGE[i].why) != NULL);
  }
}

/**
 * @brief Names from the file cannot send commands to the terminal
 *
 * @param none
 * @return none
 */
static void test_escape(void) {
  spoil(&(damage_t){TYPE("enemy_grunt"), TYPE("\x1b[2J"), ""});
  assert(!mapcheck_file(BAD, why));
  assert(strstr(why, "unknown type ?[2J") != NULL);
}

/**
 * @brief Change one letter, check the map and change it back
 *
 * @param data bytes of the good map
 * @param size number of bytes
 * @return 1 when the map is still fine, 0 otherwise
 */
static int change_one(unsigned char *data, int size) {
  int at = rand() % size;
  unsigned char old = data[at];
  data[at] = (unsigned char)(32 + rand() % 95);
  assert(SaveFileData(BAD, data, size));
  data[at] = old;
  return mapcheck_file(BAD, why);
}

/**
 * @brief Random letters never break the check
 *
 * @param none
 * @return none
 */
static void test_noise(void) {
  int size, fine = 0;
  unsigned char *data = LoadFileData(GOOD, &size);
  for (int i = 0; i < CHANGES; ++i)
    fine += change_one(data, size);
  printf("mapcheck: %d letters changed, %d maps still fine\n", CHANGES, fine);
  UnloadFileData(data);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_good(), test_damage(), test_escape(), test_noise();
  puts("mapcheck: good maps pass, every damage is explained");
  return 0;
}
```

```c
// tests/packs_test.c
#include "flow.h"
#include "packs.h"
#include "raylib.h"
#include "savegame.h"
#include "selfcheck.h"
#include "shell.h"
#include <assert.h>
#include <string.h>

// Folder with the packs of the test.
#define HOME "build/packs"
#define GOOD_LIST "kengine-pack 1\nname Mine\nlevel a.json 30 First\n"

// Pack that is being read.
static pack_t pack;

/**
 * @brief A list and what must be said about it
 */
typedef struct {
  const char *list; // Content of pack.cfg.
  const char *why;  // Part of the explanation, empty for a good list.
} example_t;

// Lists somebody could send us.
static const example_t LISTS[] = {
    {GOOD_LIST, ""},
    {"kengine-pack 1\n\n# hello\nname A\r\nlevel a.json 30 First\r\n", ""},
    {"", "line 1: must be kengine-pack 1"},
    {"kengine-pack 2\nname Mine\nlevel a.json 30 First\n", "line 1"},
    {"kengine-pack 1\nlevel a.json 30 First\n", "no line with the name"},
    {"kengine-pack 1\nname Mine\n", "has no level"},
    {"kengine-pack 1\nname Mine\nrun a.sh\n", "line 3: unknown word"},
    {"kengine-pack 1\nname 0123456789012345678901234567890123\n", "bad name"},
    {"kengine-pack 1\nname \x1b[2J\n", "line 2: bad name"},
    {"kengine-pack 1\nname Mine\nlevel a.json First\n", "line 3: write"},
    {"kengine-pack 1\nname Mine\nlevel a.json 0 First\n", "bad time"},
    {"kengine-pack 1\nname Mine\nlevel a.json 99999999999 First\n", "line 3"},
    {"kengine-pack 1\nname Mine\nlevel a.json 30\n", "line 3"},
    {"kengine-pack 1\nname Mine\nlevel b.json 30 B\n", "level is missing"},
    {"kengine-pack 1\nname Mine\nlevel ../a.json 30 A\n", "not allowed"},
    {"kengine-pack 1\nname Mine\nlevel /etc/passwd 30 A\n", "not allowed"},
    {"kengine-pack 1\nname Mine\nlevel pack.cfg 30 A\n", "pack.cfg: missing"},
};

/**
 * @brief Write the list of the pack "mine" and read it
 *
 * @param list content of pack.cfg
 * @return true when the pack can be played
 */
static bool read(const char *list) {
  FILE *f = fopen(HOME "/mine/pack.cfg", "wb");
  assert(f != NULL && fwrite(list, 1, strlen(list), f) == strlen(list));
  assert(fclose(f) == 0);
  return pack_load(&pack, HOME, "mine");
}

/**
 * @brief Every example is read or refused with the right words
 *
 * @param none
 * @return none
 */
static void test_lists(void) {
  for (size_t i = 0; i < sizeof(LISTS) / sizeof(LISTS[0]); ++i) {
    bool ok = read(LISTS[i].list);
    printf("  %s\n", ok ? "fine" : pack.why);
    assert(ok == (LISTS[i].why[0] == '\0'));
    assert(strstr(pack.why, LISTS[i].why) != NULL);
  }
}

/**
 * @brief Eight levels fit, nine do not
 *
 * @param none
 * @return none
 */
static void test_levels(void) {
  static char list[1024] = "kengine-pack 1\nname Mine\n";
  for (int i = 0; i < PACK_LEVELS; ++i)
    strcat(list, "level a.json 30 Again\n");
  assert(read(list) && pack.campaign.count == PACK_LEVELS);
  assert(!read(strcat(list, "level a.json 30 Again\n")));
}

/**
 * @brief A huge list is refused
 *
 * @param none
 * @return none
 */
static void test_huge(void) {
  static char list[3001];
  memset(list, '#', 3000), memcpy(list, "kengine-pack 1\n", 15);
  assert(!read(list) && strstr(pack.why, "too large") != NULL);
}

/**
 * @brief Folder names become part of file names, so they must be harmless
 *
 * @param none
 * @return none
 */
static void test_ids(void) {
  const char *bad[] = {
      "", "..", "a/b", "Annex", "a b", "/etc", "0123456789012345678901234"};
  for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i)
    assert(!pack_load(&pack, HOME, bad[i]) && pack.why[0] != '\0');
  assert(!pack_load(&pack, HOME, "none"));
  assert(strcmp(pack.why, "the folder is missing") == 0);
}

/**
 * @brief Packs of the game come first, a second one with the name is refused
 *
 * @param none
 * @return none
 */
static void test_open(void) {
  assert(read(GOOD_LIST) && packs_open(PACKS_SHIPPED, HOME) == 3);
  assert(strcmp(packs_get(0)->id, "annex") == 0 && packs_get(3) == NULL);
  assert(packs_get(0)->why[0] == '\0' && packs_get(-1) == NULL);
  assert(strcmp(packs_get(1)->why, "another pack has the same name") == 0);
  assert(strcmp(packs_get(2)->id, "mine") == 0);
  assert(packs_report(stdout) == 1);
}

/**
 * @brief A pack has save files of its own
 *
 * @param none
 * @return none
 */
static void test_names(void) {
  assert(strcmp(save_path(0), "slot1.sav") == 0);
  campaign_use(&packs_get(0)->campaign);
  assert(strcmp(save_path(0), "annex-slot1.sav") == 0);
}

/**
 * @brief A pack is played from its first to its last level
 *
 * @param none
 * @return none
 */
static void test_play(void) {
  static flow_t f;
  static sim_t s;
  flow_new(&f, 1), assert(flow_enter(&f, &s) && s.level.map.width == 20);
  assert(flow_finish(&f, &s) && flow_enter(&f, &s) && !flow_finish(&f, &s));
}

/**
 * @brief The bot finishes the pack of the game
 *
 * @param none
 * @return none
 */
static void test_bot(void) {
  assert(selfcheck_play(&packs_get(0)->campaign) == 2);
  assert(strcmp(campaign_now()->id, "") == 0);
}

/**
 * @brief The menu has a row for the main campaign and for every pack
 *
 * @param none
 * @return none
 */
static void test_menu(void) {
  press_t down = {1, 0, true, false}, back = {0, 0, false, true};
  shell_t s = {SCR_PACKS, 0, false};
  int count, row;
  shell_rows(SCR_PACKS, &count), assert(count == 1 + PACKS_MAX);
  assert(shell_input(&s, down, &row) == CMD_PACK && row == 1);
  assert(shell_input(&s, back, &row) == CMD_NONE && s.screen == SCR_TITLE);
}

/**
 * @brief Make the folders of the test
 *
 * @param none
 * @return none
 */
static void build(void) {
  int size;
  MakeDirectory(HOME "/mine"), MakeDirectory(HOME "/annex");
  unsigned char *map = LoadFileData("assets/packs/annex/store.json", &size);
  assert(SaveFileData(HOME "/mine/a.json", map, size)), UnloadFileData(map);
  assert(SaveFileText(HOME "/annex/pack.cfg", GOOD_LIST));
  assert(FileCopy(HOME "/mine/a.json", HOME "/annex/a.json") == 0);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  build(), test_lists(), test_levels(), test_huge(), test_ids(), test_open();
  test_names();
  test_play(), test_bot(), test_menu();
  puts("packs: lists checked, own save files, and the bot wins");
  return 0;
}
```

```c
// tests/manifest_test.c
#include "campaign.h"
#include "manifest.h"
#include "raylib.h"
#include "textfile.h"
#include <assert.h>
#include <string.h>

// Files written by the tests.
#define ROOT "build"
#define SAMPLE "manifest_test.dat"
#define LIST "build/manifest_test.txt"

// List under test.
static manifest_t m;

/**
 * @brief Write the sample file
 *
 * @param text text
 * @return none
 */
static void put(const char *text) { assert(file_write(ROOT "/" SAMPLE, text)); }

/**
 * @brief Missing, longer and changed files are told apart from good ones
 *
 * @param none
 * @return none
 */
static void test_state(void) {
  const asset_t *a = m.list;
  put("walls"), assert(manifest_add(&m, ROOT, SAMPLE) && a->size == 5);
  assert(manifest_state(a, ROOT) == ASSET_GOOD);
  put("wells"), assert(manifest_state(a, ROOT) == ASSET_CHANGED);
  put("walls!"), assert(manifest_state(a, ROOT) == ASSET_CHANGED);
  remove(ROOT "/" SAMPLE), assert(manifest_state(a, ROOT) == ASSET_MISSING);
}

/**
 * @brief The message names the missing file
 *
 * @param none
 * @return none
 */
static void test_message(void) {
  char text[200];
  FILE *f = fopen(LIST, "w");
  assert(f != NULL && manifest_check(&m, ROOT, f) == 1 && fclose(f) == 0);
  assert(file_read(LIST, text, sizeof(text)) > 0);
  assert(strcmp(text, "missing: " SAMPLE "\n") == 0);
}

/**
 * @brief Whether a list with this text can be loaded
 *
 * @param text text
 * @return answer of manifest_load
 */
static bool loads(const char *text) {
  assert(file_write(LIST, text));
  bool ok = manifest_load(&m, LIST);
  return remove(LIST), ok;
}

/**
 * @brief A list survives the way through a file
 *
 * @param none
 * @return none
 */
static void test_list(void) {
  assert(loads("0000000a 5 assets/a.png\nffffffff 7 assets/b.png\n"));
  assert(m.count == 2 && m.list[0].crc == 10 && m.list[1].size == 7);
  assert(manifest_save(&m, LIST) && manifest_load(&m, LIST) && m.count == 2);
  assert(m.list[1].crc == 0xffffffffu);
  assert(strcmp(m.list[1].path, "assets/b.png") == 0 && remove(LIST) == 0);
}

/**
 * @brief A list that is empty, damaged or not there is refused
 *
 * @param none
 * @return none
 */
static void test_bad_list(void) {
  assert(!loads("") && !loads("0000000a assets/a.png\n") && !loads("?\n"));
  assert(!manifest_load(&m, "no/such/file"));
}

/**
 * @brief Whether the list has a path
 *
 * @param path path
 * @return true when it is there
 */
static bool listed(const char *path) {
  for (int i = 0; i < m.count; ++i)
    if (strcmp(m.list[i].path, path) == 0)
      return true;
  return false;
}

/**
 * @brief Every file in the folder and every level is in the list
 *
 * @param none
 * @return none
 */
static void test_complete(void) {
  assert(manifest_load(&m, MANIFEST_FILE));
  FilePathList l = LoadDirectoryFilesEx("assets", ".png;.ogg;.json;.cfg", true);
  assert((int)l.count == m.count);
  for (unsigned i = 0; i < l.count; ++i)
    assert(listed(l.paths[i]));
  UnloadDirectoryFiles(l);
}

/**
 * @brief The files of the game fit their list, other folders do not
 *
 * @param none
 * @return none
 */
static void test_game(void) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    assert(listed(CAMPAIGN[i].file));
  assert(manifest_ready(".", stdout) && !manifest_ready("tests", stdout));
  printf("manifest: %d files are listed and good\n", m.count);
}

int main(void) {
  SetTraceLogLevel(LOG_WARNING);
  test_state(), test_message(), test_list(), test_bad_list();
  test_complete(), test_game();
  puts("manifest: every test passed");
  return 0;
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
  assert(selfcheck_play(NULL) == selfcheck_needed().levels);
  assert(ChangeDirectory("/") == 0 && selfcheck_play(NULL) == 0);
  assert(ChangeDirectory(home) == 0);
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_lists(), test_here(), test_elsewhere(), test_play();
  puts("selfcheck: 36 files here, none from the folder /, and the bot wins");
  return 0;
}
```

`tools/annex.txt`:

```text
# Plans of The Annex. A letter is a cell, see tools/carve.py.
map store.json walls 1 floor 5 ceiling 9
####################
#P...#......#......#
#....#...g..#...g..#
#..n.D......1......#
#....#..S...#..+...#
###D##......#......#
#....#..h...####X###
#.R..#......########
####################
map stair.json walls 3 floor 7 ceiling 11
########################
#P....#......;;;;;;;;;;#
#.....#..g...;;;i;;;;;;#
#.....D......=;;;;;;;+;#
#.n...#..s...;;;;;;;;;;#
#.....#......;;;;;;;;;;#
####Z##########:########
####?##########,########
#.....##...............#
#.a.r.##....G......h..##
#.....##..............X#
########################
```

```python
#!/usr/bin/env python3
# tools/carve.py
"""Turn text plans into Tiled maps.

Usage: python3 tools/carve.py tools/annex.txt assets/packs/annex

  #        wall                  P        start of the player
  . , : ;  floor at 0, 0.5, 1 and 1.5 units
  D        door                  1 2 3    red, blue and yellow door
  Z        door that looks like a wall, for secrets
  =        lift from 0 to 1.5    X        exit
  ?        line that counts a secret

Every other letter is a thing. It stands on the floor to its left.
"""

import json
import pathlib
import re
import sys

TILE = 128
HEIGHTS = {".": (0, 3), ",": (0.5, 3.5), ":": (1, 4), ";": (1.5, 4.5)}
THINGS = {
    "P": "player_start", "g": "enemy_grunt", "h": "enemy_hound",
    "i": "enemy_imp", "G": "enemy_gunner", "+": "item_health",
    "a": "item_armor", "n": "item_bullets", "s": "item_shells",
    "r": "item_rockets", "S": "item_shotgun", "R": "key_red",
    "U": "key_blue", "Y": "key_yellow",
}
# Letter: heights at rest, what its lines do, picture on the wall.
MOVERS = {
    "D": ((0, 0), 1, 13), "1": ((0, 0), 4, 14), "2": ((0, 0), 5, 15),
    "3": ((0, 0), 6, 16), "Z": ((0, 0), 1, None), "=": ((1.5, 4.5), 2, None),
}
LINES = {"X": ("exit", 3), "?": ("secret", 7)}
SIDES = [(-1, 0, 0, 0, 0, 1), (1, 0, 1, 0, 1, 1), (0, -1, 0, 0, 1, 0),
         (0, 1, 0, 1, 1, 1)]


class Carver:
    """Builds one map from the rows of its plan."""

    def __init__(self, rows, tiles):
        self.rows, self.w, self.h = rows, len(rows[0]), len(rows)
        if any(len(row) != self.w for row in rows):
            sys.exit(f"rows of different length: {rows[0]}")
        n = self.w * self.h
        self.cells, self.walls = [0] * n, [tiles[0]] * n
        self.floors, self.ceilings = [tiles[1]] * n, [tiles[2]] * n
        self.sectors, self.defs, self.things, self.lines = {}, [], [], []
        self.objects = 0
        for i in range(n):
            self.cell(i % self.w, i // self.w)

    def at(self, x, y):
        """Letter of a cell, a wall outside."""
        inside = 0 <= x < self.w and 0 <= y < self.h
        return self.rows[y][x] if inside else "#"

    def sector(self, key, heights, tag):
        """Number of a sector, made when it is new."""
        if key not in self.sectors:
            self.sectors[key] = len(self.sectors) + 1
            self.defs.append(self.thing("sector", len(self.defs) + 0.5, -0.5, {
                "id": self.sectors[key], "floor": float(heights[0]),
                "ceil": float(heights[1]), "tag": tag}))
        return self.sectors[key]

    def cell(self, x, y):
        """Carve one cell."""
        c, i = self.at(x, y), y * self.w + x
        if c == "#":
            return
        if c in MOVERS:
            return self.mover(c, x, y)
        floor = c
        while floor in THINGS:
            x, floor = x - 1, self.at(x - 1, y)
        floor = floor if floor in HEIGHTS else "."
        self.cells[i] = self.sector(floor, HEIGHTS[floor], 0)
        x = i % self.w
        if c in THINGS:
            self.things.append(self.thing(THINGS[c], x + 0.5, y + 0.5))
        elif c in LINES:
            self.cross(c, x, y)

    def mover(self, c, x, y):
        """A door or a lift, with a line on every open side."""
        heights, special, picture = MOVERS[c]
        tag, i = 1 + sum(k[0] in MOVERS for k in self.sectors), y * self.w + x
        self.cells[i] = self.sector((c, x, y), heights, tag)
        self.walls[i] = picture or self.walls[i]
        for dx, dy, *line in SIDES:
            if self.at(x + dx, y + dy) != "#":
                self.line("lift" if c == "=" else "door", special, tag, x, y, line)

    def cross(self, c, x, y):
        """A line through the middle of a cell, from wall to wall."""
        name, special = LINES[c]
        across = self.at(x - 1, y) == "#" and self.at(x + 1, y) == "#"
        self.line(name, special, 0, x, y,
                  (0, 0.5, 1, 0.5) if across else (0.5, 0, 0.5, 1))
        if c == "X":
            self.floors[y * self.w + x] = 13

    def thing(self, kind, x, y, values=None):
        """One object of Tiled."""
        self.objects += 1
        o = {"height": 0, "id": self.objects, "name": kind, "point": True,
             "rotation": 0, "type": kind, "visible": True, "width": 0,
             "x": x * TILE, "y": y * TILE}
        if values:
            o["properties"] = [
                {"name": k, "type": type(v).__name__, "value": v}
                for k, v in values.items()]
        return o

    def line(self, name, special, tag, x, y, ends):
        """One line with two ends, seen from the corner of the cell."""
        ax, ay, bx, by = ends
        o = self.thing(name, x + ax, y + ay, {"special": special, "tag": tag})
        o["type"] = ""
        del o["point"]
        o["polyline"] = [{"x": 0, "y": 0},
                         {"x": (bx - ax) * TILE, "y": (by - ay) * TILE}]
        self.lines.append(o)

    def layers(self):
        """The four layers of cells and the three of objects."""
        grids = {"sectors": self.cells, "walls": self.walls,
                 "floors": self.floors, "ceilings": self.ceilings}
        for name, data in grids.items():
            yield {"data": data, "height": self.h, "name": name, "opacity": 1,
                   "type": "tilelayer", "visible": True, "width": self.w,
                   "x": 0, "y": 0}
        groups = {"sector_defs": self.defs, "things": self.things,
                  "linedefs": self.lines}
        for name, objects in groups.items():
            yield {"draworder": "topdown", "name": name, "objects": objects,
                   "opacity": 1, "type": "objectgroup", "visible": True,
                   "x": 0, "y": 0}

    def document(self):
        """The whole map as Tiled 1.11 writes it."""
        layers = [dict(l, id=i + 1) for i, l in enumerate(self.layers())]
        tiles = {"columns": 4, "firstgid": 1, "image": "../../tiles.png",
                 "imageheight": 512, "imagewidth": 512, "margin": 0,
                 "name": "tiles", "spacing": 0, "tilecount": 16,
                 "tileheight": TILE, "tilewidth": TILE}
        return {
            "compressionlevel": -1, "height": self.h, "infinite": False,
            "layers": layers, "nextlayerid": 8,
            "nextobjectid": self.objects + 1, "orientation": "orthogonal",
            "properties": [
                {"name": "schema_version", "type": "int", "value": 1}],
            "renderorder": "right-down", "tiledversion": "1.11.0",
            "tileheight": TILE, "tilesets": [tiles], "tilewidth": TILE,
            "type": "map", "version": "1.10", "width": self.w}


def tidy(text, width):
    """Put each layer of cells into rows as wide as the map."""

    def rows(match):
        v = re.findall(r"\d+", match.group(1))
        lines = [",".join(v[i : i + width]) for i in range(0, len(v), width)]
        return '"data": [\n    ' + ",\n    ".join(lines) + "\n   ]"

    return re.sub(r'"data": \[([\d,\s]+)\]', rows, text)


def plans(text):
    """Every plan of a file as (name, tiles, rows)."""
    for block in re.split(r"^map ", text, flags=re.M)[1:]:
        head, *rows = block.strip().splitlines()
        name, _, wall, _, floor, _, ceiling = head.split()
        yield name, (int(wall), int(floor), int(ceiling)), rows


def main():
    """Write every map of a file of plans into a folder."""
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    folder = pathlib.Path(sys.argv[2])
    folder.mkdir(parents=True, exist_ok=True)
    for name, tiles, rows in plans(pathlib.Path(sys.argv[1]).read_text()):
        carver = Carver(rows, tiles)
        text = tidy(json.dumps(carver.document(), indent=1), carver.w)
        (folder / name).write_text(text + "\n")
        print(f"{folder / name}: {carver.w} by {carver.h} cells")


if __name__ == "__main__":
    main()
```

```c
// tools/manifest.c
#include "manifest.h"
#include "raylib.h"
#include <stdlib.h>
#include <string.h>

// Endings of the files that belong to the game.
#define ENDINGS ".png;.ogg;.json;.cfg"

/**
 * @brief Order for qsort: by the alphabet, so that the list is always the same
 *
 * @param a first path
 * @param b second path
 * @return negative when a comes first
 */
static int by_name(const void *a, const void *b) {
  return strcmp(*(char *const *)a, *(char *const *)b);
}

/**
 * @brief Measure every file below the folder assets
 *
 * @param m list
 * @return true when all files fit
 */
static bool collect(manifest_t *m) {
  FilePathList l = LoadDirectoryFilesEx("assets", ENDINGS, true);
  bool ok = l.count > 0;
  qsort(l.paths, l.count, sizeof(l.paths[0]), by_name);
  for (unsigned i = 0; i < l.count; ++i)
    ok = manifest_add(m, ".", l.paths[i]) && ok;
  return UnloadDirectoryFiles(l), ok;
}

/**
 * @brief Write a new list
 *
 * @param none
 * @return 0 on success
 */
static int write_list(void) {
  static manifest_t m;
  bool ok = collect(&m) && manifest_save(&m, MANIFEST_FILE);
  return printf("%s: %d files\n", ok ? "written" : "FAILED", m.count), !ok;
}

/**
 * @brief Check the files of a folder, or write the list
 *
 * @param argc number of words
 * @param argv "write", or the folder to check, "." without a word
 * @return 0 on success and when every file is good
 */
int main(int argc, char **argv) {
  SetTraceLogLevel(LOG_WARNING);
  const char *root = argc > 1 ? argv[1] : ".";
  if (strcmp(root, "write") == 0)
    return write_list();
  bool ok = manifest_ready(root, stdout);
  return puts(ok ? "every file is there" : "files are not right"), !ok;
}
```

`assets/packs/annex/pack.cfg`:

```text
kengine-pack 1
# A small campaign that comes with the game.
name The Annex
level store.json 30 The Store Room
level stair.json 60 The Long Stair
```

`changes.txt`:

```text
# What changed for the player. The newest version comes first.
# Every change begins with new, changed or fixed.
version 1.1.0
new: A folder with mods can replace pictures, sounds and maps.
new: Map packs bring campaigns of their own, and The Annex is the first.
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

```sh
make
./kengine --packs
```

```text
pack annex: The Annex
  1. The Store Room, 30 s
  2. The Long Stair, 60 s
packs: 1, cannot be played: 0
```

Now `make run`, choose "Map packs", then "The Annex", go back and start a new game. After the last level the main campaign is still there: choose "The Keep" in the same menu.

Next, be a stranger with bad ideas. This pack wants to read a file outside of its folder:

```sh
PACKS="$HOME/Library/Application Support/kENGINE/packs"
mkdir -p "$PACKS/mine"
cp assets/packs/annex/store.json "$PACKS/mine/"
printf 'kengine-pack 1\nname My Pack\nlevel ../../secret.json 30 Boo\n' > "$PACKS/mine/pack.cfg"
./kengine --packs
```

```text
pack annex: The Annex
  1. The Store Room, 30 s
  2. The Long Stair, 60 s
pack mine: line 3: level has a name that is not allowed
packs: 2, cannot be played: 1
```

Then we corrected the list, but turned the red key of the map into an armor:

```text
pack mine: store.json: no way from the start to an exit
packs: 2, cannot be played: 1
```

To make maps from the plans again, run `python3 tools/carve.py tools/annex.txt assets/packs/annex` and then `make manifest`.

## Line by line

### `packs.c`: reading the list

`packs_open` first goes back to The Keep, because the pack that was chosen may be gone. Then it adds the packs of the game and those of the player. `add_all` lists a folder, `by_name` sorts it, `add` loads one pack, and `taken` refuses a second pack with the same name. Damaged packs stay in the list, so that the player can see the reason.

`pack_load` is a chain of steps with `&&`. The first step that fails ends it:

- `find_folder` checks the name of the folder with `good_id`. `strspn` counts how many letters from the start are allowed. For `my-pack` that is 7, the whole name. For `My` it is 0.
- `read_text` finds `pack.cfg` with the guard from `0xF0`, and `slurp` reads it. The memory has two bytes more than we allow. So a file that is one byte too long is noticed and not silently cut. A zero in the middle would make `strlen` shorter than the file, and is refused, too.
- `read_lines` compares the first line and calls `read_line` for the others.
- `check_complete` wants a name and at least one level.
- `check_maps` sends each map through `mapcheck_file`.

`read_level` takes a line apart. In `%95s %5d %n` the numbers are limits: at most 95 letters and 5 digits. Without the 95, a long word would write past the end of `file`. `%n` stores how many letters were read, so the title begins there. `add_level` checks time and title, and `find_map` looks for the file. `copy_title` refuses letters that cannot be printed.

`fail` writes down the reason with the same rules as `printf`. `packs_get` returns one pack, or `NULL` for a row that has none. `packs_report` and `print_pack` print the list.

### `mapcheck.c`

`mapcheck_file` loads the map and calls the checks from cheap to expensive. `check_cells` groups three of them:

- `check_size`: at most 64 by 64 cells, because the path finding of the enemies has room for that many. It also refuses maps where objects were left out while loading.
- `check_sectors`: floor below ceiling, both between -64 and 64.
- `check_pictures`: only the numbers 1 to 16.

`standing` asks whether a body fits into the middle of a cell. `check_start` uses it for the player, and `check_tag` for the place where a teleporter lands. `check_thing` wants a known type on a floor. `inside` tests a point, `needs_tag` says which lines act on a sector, and `check_line` puts that together. `check_objects` runs over all things and lines.

`fail` writes the reason, and `clean` replaces letters that cannot be printed. The type of a thing comes from the file, and somebody could hide an escape code in it that clears your terminal.

### `reach.c`

`reach_exit` clears the marks, marks the start and calls `explore` until nothing new is found. `explore` does one round: `walk` goes over all cells and calls `spread` for the marked ones, `take` collects keys, `jump` uses teleporters. `enter` marks one neighbor, and `mark` returns 1 only when the cell is new. The sum of all these ones is 0 when the water stands still.

`passes` is the heart. From floor 0 to floor 0.5 is a step of 0.5, which is less than 0.55, so it is fine. From 0 to 1 is too high, unless one of the two sectors is a lift. `open_ceiling` treats a closed door as if it were open. `action_on` finds out what a sector does, and `unlocked` whether we have the key for it.

`touched` asks for a line whether one of the cells beside its middle is marked, a tenth of a cell in each direction. `seen_at` does that for one point. `found_exit` uses it for all exit lines.

### `carve.py`

A letter in the plan is a cell. `P` is the start, `D` a door, `R` the red key, `1` the red door. The class `Carver` goes over the cells and collects sectors, things and lines, and `document` writes them in the format of Tiled. Doors get a line on every open side. You can open the result in Tiled and go on drawing there.

### What changed in the old files

`flow.c` has a new function `load` that asks `campaign_now()` for the level. In `game.c`, `choose_pack` switches the campaign, and `pack_value` writes the names into the menu. `list_extras` prints the lists for `--mods` and `--packs`. In `selfcheck.c`, `check_pack` and `check_packs` let the bot finish every pack that comes with the game.

## Under the hood

- **An old bug.** While we wrote bad maps for the tests, one map had tiles of 0.000000001 pixels. The loader from `0x62` accepted any size above 0 and divided by it. The start was then at cell 2,147,483,647, the largest number an `int` can hold, and C does not say what happens when a number is too large for the type. `tiledmap.c` now accepts 1 to 4,096 pixels.
- **A heavy pack takes time.** Every pack is checked at each start. Eight maps of 64 by 64 cells are the most a pack can have, so the work has a limit.
- **Mods profit as well.** Maps in a mod went through `level_load` only. Now they go through the same check.
- **The player can still lose.** A level may be unfair. The check looks for a way, and whether it is fun only people can say.

## Testing

```text
mapcheck: 400 letters changed, 82 maps still fine
mapcheck: good maps pass, every damage is explained
packs: lists checked, own save files, and the bot wins
```

`mapcheck_test.c` takes a good map, exchanges one text in it and expects a certain sentence, 16 times. Then it changes a random letter 400 times. In 82 cases the map was still fine, for example when a letter in an unimportant name changed. The other 318 were refused, and none of them crashed the check.

`packs_test.c` does the same with 17 lists. At the end the bot plays The Annex: 2 of 2 levels in 1,944 steps, about 32 seconds of play. `./kengine --check` does that, too, in every release.

We also opened both maps in Tiled 1.12.2, let it write them again, and the check accepted the results.

Six broken versions of the code failed the tests: tile size, line numbers, two packs with one name, shared save files, forgotten keys, and escape codes in messages.

## Common mistakes

- **Checking a map only when its level begins.** Then level 5 fails after an hour of play.
- **"Bad map" as the only message.** The person who made it needs the place and the reason.
- **`%s` without a number in `sscanf`.** It writes as much as the file holds.
- **One save slot for all campaigns.** Level 3 of one campaign is not level 3 of the other.
- **Printing text from a stranger as it is.** A terminal obeys escape codes.

## Checkpoint

Before moving on, check that you can say yes to each line:

- You finished The Annex, or at least its first level.
- `./kengine --packs` refuses a pack with `../` and names the line.
- You can explain why the flood fill needs a second round for the red key.
- `make test` passes.

## Exercises

1. A plan has the row `#P..D...X#`. Add a second row of the same length so that the player must find a red key first. Which letters do you need?
2. The start is on a floor at 0, and the next cell has its floor at 1.5 and its ceiling at 4.5. Does `passes` say yes? What if the next cell is a lift?
3. Write a pack with two levels of your own and let `--packs` check it.
4. The check ignores ammunition. Why is it hard to prove that a level can be won?

## Answers

1. `R` for the key and `1` instead of `D` for the door. The key must be on the side of the start, for example `#..R######` below a complete frame of walls.
2. No, because 1.5 is more than 0.55. For a lift yes: it comes down and carries the player.
3. Copy `tools/annex.txt`, change the letters, and run `carve.py` with your folder as the second word.
4. It depends on how well somebody aims, dodges and saves shots. A bot that wins is a good hint: then at least one way to win exists.

## What you learned

- Data from strangers is checked completely, before it is used.
- A good error message names the place, the value and the rule.
- A flood fill that collects keys can tell whether a level has a way out.
- Bad examples find old bugs.

## Next

The game now has parts that know nothing about it: maps, paths, sounds of a click, safe files. In [Lesson 0xF2](chapter-0xF2-engine-library.md) we cut them out and make a library of them.
