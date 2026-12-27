# Lesson 0xFB - Appendix: Tiled

> **Before you start:** [Lesson 0xFA - Appendix: Aseprite](chapter-0xFA-appendix-aseprite.md)
>
> **Goal:** look up everything a map of this book may contain, build a small level by hand, and let a program find the mistakes in it. By the end you will be able to make a level of your own that the game can load and a player can finish.
>
> **Files:** [`lessons/0xFB-appendix-tiled/`](../lessons/0xFB-appendix-tiled/)

This is a reference chapter. It adds nothing to the game. Its program is called `mapcheck`.

## What you need

- Lesson `0x60`: Tiled and its layers
- Lesson `0x61`: loading a map
- Lesson `0xCF`: the last form of the map format, described here
- Tiled 1.12 to draw; the checker works without it

## New words

| Word | Meaning |
| --- | --- |
| tile layer | a grid with one number in every cell |
| object layer | a layer with points, lines and boxes at any place |
| polyline | a line with corners; ours have only two points |
| special | the number on a line that says what the line does |
| tag | a number that joins a line with the sectors it acts on |
| solid cell | a cell with sector 0: rock, nobody can go there |
| spawn | the place where the player starts |

## The map format

The six levels of the game were carved by a script, but they are normal Tiled files. You can open them, change them and save them. A map in this book is a `.json` file with these parts.

**The map itself**

| Setting | Value |
| --- | --- |
| orientation | orthogonal, which means square cells |
| tile size | 128 x 128 pixels; one cell is one unit in the game |
| size | at most 4,096 cells, for example 64 x 64 |
| infinite | off |
| map property `schema_version` | the whole number 1 |

**The four tile layers.** All must be there, with exactly these names.

| Layer | Number in a cell |
| --- | --- |
| `sectors` | 0 for solid rock, otherwise the number of a sector |
| `walls` | tile for the walls you see in and around this cell, 0 for the standard one |
| `floors` | tile for the floor, 0 for the standard one |
| `ceilings` | tile for the ceiling, 0 for the standard one |

**The tiles** in `assets/tiles.png`, 4 in a row:

| Number | Tile |
| --- | --- |
| 1 to 4 | walls |
| 5 to 8 | floors |
| 9 to 12 | ceilings |
| 13 | door |
| 14, 15, 16 | red, blue and yellow door |

The layer `sectors` uses the same pictures, but there only the number counts. Paint tile 1 for sector 1, and tile 2 for sector 2. It looks odd and is right.

**The three object layers**

| Layer | Objects | What each one needs |
| --- | --- | --- |
| `sector_defs` | points anywhere | properties `id` (1 to 63), `floor`, `ceil`, `tag` |
| `things` | points in the middle of a cell | class or name: one of the types below |
| `linedefs` | polylines with two points | properties `special` and `tag` |

`linedefs` may be missing, but then the level has no exit. A sector without `ceil` gets the height 3. A map holds at most 256 things and 128 lines.

**The specials**, from `level.h`:

| Number | Name | How it starts | What it does |
| --- | --- | --- | --- |
| 0 | `SP_NONE` | - | nothing |
| 1 | `SP_DOOR` | use | opens the sector with this tag |
| 2 | `SP_LIFT` | use or walk | lowers the sector with this tag |
| 3 | `SP_EXIT` | use or walk | ends the level |
| 4, 5, 6 | `SP_DOOR_RED`, `_BLUE`, `_YELLOW` | use | like 1, but needs the key |
| 7 | `SP_SECRET` | walk | counts a secret once |
| 8 | `SP_TELEPORT` | walk | moves the player to the sector with this tag |

**The types of things**, from `defs.c`:

| Type | Numbers |
| --- | --- |
| `player_start` | exactly one |
| `enemy_grunt` | 30 health |
| `enemy_hound` | 40 health, fast, bites |
| `enemy_imp` | 55 health, throws fireballs |
| `enemy_gunner` | 70 health, shoots quickly |
| `enemy_brute` | 160 health, close range |
| `enemy_warlock` | 110 health, fast fireballs |
| `enemy_boss` | 900 health, guards the exit |
| `item_health`, `item_armor` | 25 and 50 points |
| `item_bullets`, `item_shells`, `item_rockets` | 20, 8 and 4 rounds |
| `item_shotgun`, `item_chaingun`, `item_launcher` | the weapon with 8, 40 and 6 rounds |
| `key_red`, `key_blue`, `key_yellow` | one key each |

These are the numbers of lesson `0xCF`. Later lessons tune some of them.

## A small level by hand

The level has two rooms and a door between them. `#` is rock, `D` the door:

```text
##########
#S...#...#      S shells, G grunt
#....#.G.#      P player
#.P..D...#      D door, sector 2
#....#...#      H health
#...H#..E#      E exit line along the top of this cell
##########
```

The steps in Tiled 1.12:

1. **Map.** Choose File, New, New Map. Orthogonal, 10 wide, 7 high, tiles of 128 x 128. Save it as `assets/maps/small.json`.
2. **Version.** Click on the empty area so that the map is selected. Add a property `schema_version` of type int with the value 1.
3. **Tiles.** Choose New Tileset, Based on Tileset Image, and take `assets/tiles.png`. Switch on "Embed in map". Our loader does not read separate tileset files.
4. **Layers.** Make four tile layers and three object layers with the names from above.
5. **Sectors.** On `sectors`, paint tile 1 into both rooms and tile 2 into the door cell. Leave the rock empty.
6. **Pictures.** On `walls`, paint tile 1 on the rock and 13 on the door. On `floors`, paint tile 5 into the rooms and the door, on `ceilings` tile 9. Hide `ceilings`, or you see nothing else. The game does not care about hidden layers.
7. **Sector definitions.** On `sector_defs`, insert two points anywhere, for example above the map. The first gets `id` 1, `floor` 0, `ceil` 3, `tag` 0. The second gets `id` 2, `floor` 0, `ceil` 0, `tag` 1. A ceiling at height 0 touches the floor: the door is closed.
8. **Things.** On `things`, insert a point in the middle of a cell and write the type into the field "Class".
9. **Lines.** Switch on "Snap to Grid". On `linedefs`, draw a line on the left and on the right side of the door cell. Both get `special` 1 and `tag` 1. Draw a third line where the exit is, with `special` 3.

Why two lines for one door? The player uses the line in front of them. With only one, the door would open from one side.

To be honest about step 1 to 9: we typed `small.json` as a text file, the way you see it below, and then let Tiled 1.12.2 read it, draw it and write it again. We did not click through the steps on this page ourselves. The names of the commands come from the program.

This is how the lines look in the file. `x` and `y` are pixels: the door is in column 5, and 5 x 128 = 640.

```text
  {"id": 7, "name": "linedefs", "type": "objectgroup", "draworder": "topdown", "x": 0, "y": 0, "opacity": 1, "visible": true, "objects": [
    {"id": 7, "name": "door", "type": "", "x": 640, "y": 384, "width": 0, "height": 0, "rotation": 0, "visible": true, "polyline": [{"x": 0, "y": 0}, {"x": 0, "y": 128}], "properties": [{"name": "special", "type": "int", "value": 1}, {"name": "tag", "type": "int", "value": 1}]},
    {"id": 8, "name": "door", "type": "", "x": 768, "y": 384, "width": 0, "height": 0, "rotation": 0, "visible": true, "polyline": [{"x": 0, "y": 0}, {"x": 0, "y": 128}], "properties": [{"name": "special", "type": "int", "value": 1}, {"name": "tag", "type": "int", "value": 1}]},
    {"id": 9, "name": "exit", "type": "", "x": 1024, "y": 640, "width": 0, "height": 0, "rotation": 0, "visible": true, "polyline": [{"x": 0, "y": 0}, {"x": 128, "y": 0}], "properties": [{"name": "special", "type": "int", "value": 3}, {"name": "tag", "type": "int", "value": 0}]}
```

## The code

```c
// src/mapcheck.h
#ifndef MAPCHECK_H
#define MAPCHECK_H

#include "level.h"
#include <stdbool.h>

// Most problems kept for one map.
#define PROBLEM_MAX 32
// Longest problem text in bytes.
#define PROBLEM_LEN 96

/**
 * @brief Problems found in one map
 */
typedef struct {
  char text[PROBLEM_MAX][PROBLEM_LEN]; // One line per problem.
  int count;                           // Problems found, also those not kept.
} problems_t;

/**
 * @brief Check everything the loader does not check
 *
 * @param p problems, replaced
 * @param l level that was loaded without an error
 * @return true when no problem was found
 */
bool map_check(problems_t *p, const level_t *l);

/**
 * @brief Load a map, check it and print the result
 *
 * @param path map file
 * @return true when the map can be played
 */
bool map_file(const char *path);

#endif // MAPCHECK_H
```

```c
// src/mapcheck.c
#include "mapcheck.h"
#include "defs.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief Note one problem
 *
 * @param p problems
 * @param format text in the style of printf
 * @param ... values for the format
 * @return none
 */
static void add(problems_t *p, const char *format, ...) {
  va_list args;
  va_start(args, format);
  if (p->count < PROBLEM_MAX)
    vsnprintf(p->text[p->count], PROBLEM_LEN, format, args);
  va_end(args);
  ++p->count;
}

/**
 * @brief Whether a type of thing means something to the game
 *
 * @param type type of a map object
 * @return true for the player start and every enemy and item
 */
static bool known(const char *type) {
  return strcmp(type, "player_start") == 0 || kind_find(type) != K_NONE;
}

/**
 * @brief Check one thing: a known type, and not inside a wall
 *
 * @param p problems
 * @param t thing
 * @param v sectors of the level
 * @return none
 */
static void check_thing(problems_t *p, const thing_t *t, sectormap_t v) {
  if (!known(t->type))
    add(p, "thing \"%s\" at %d, %d: unknown type", t->type, t->x, t->y);
  if (sector_id(&v, t->x, t->y) == 0)
    add(p, "%s at %d, %d: not in an open cell", t->type, t->x, t->y);
}

/**
 * @brief Whether a special acts on the sectors with its tag
 *
 * @param special special number
 * @return true for doors, lifts and teleports
 */
static bool needs_tag(int special) {
  return special == SP_DOOR || special == SP_LIFT || special == SP_TELEPORT ||
         (special >= SP_DOOR_RED && special <= SP_DOOR_YELLOW);
}

/**
 * @brief Check the special and the tag of one line
 *
 * @param p problems
 * @param l level
 * @param i index of the line
 * @return none
 */
static void check_line(problems_t *p, const level_t *l, int i) {
  Vector2 center;
  int special = l->map.lines[i].special, tag = l->map.lines[i].tag;
  if (special < SP_NONE || special > SP_TELEPORT)
    add(p, "line %d: no special %d", i, special);
  if (needs_tag(special) && !level_tag_center(l, tag, &center))
    add(p, "line %d: no sector has tag %d", i, tag);
}

/**
 * @brief Whether a line with a special exists
 *
 * @param m map
 * @param special special number
 * @return true when there is at least one
 */
static bool has_line(const tiled_map_t *m, int special) {
  for (int i = 0; i < m->line_count; ++i)
    if (m->lines[i].special == special)
      return true;
  return false;
}

/**
 * @brief Whether a thing with a type exists
 *
 * @param m map
 * @param type type
 * @return true when there is at least one
 */
static bool has_thing(const tiled_map_t *m, const char *type) {
  for (int i = 0; i < m->thing_count; ++i)
    if (strcmp(m->things[i].type, type) == 0)
      return true;
  return false;
}

/**
 * @brief Check that every colored door has its key
 *
 * @param p problems
 * @param m map
 * @return none
 */
static void check_keys(problems_t *p, const tiled_map_t *m) {
  const char *keys[] = {"key_red", "key_blue", "key_yellow"};
  for (int i = 0; i < 3; ++i)
    if (has_line(m, SP_DOOR_RED + i) && !has_thing(m, keys[i]))
      add(p, "a door needs %s, but the map has none", keys[i]);
}

/**
 * @brief Check that the level can be finished and nothing was lost
 *
 * @param p problems
 * @param m map
 * @return none
 */
static void check_goal(problems_t *p, const tiled_map_t *m) {
  check_keys(p, m);
  if (!has_line(m, SP_EXIT))
    add(p, "no line has special %d, the exit", SP_EXIT);
  if (m->dropped > 0)
    add(p, "%d objects did not fit", m->dropped);
}

bool map_check(problems_t *p, const level_t *l) {
  p->count = 0;
  for (int i = 0; i < l->map.thing_count; ++i)
    check_thing(p, &l->map.things[i], level_view(l));
  for (int i = 0; i < l->map.line_count; ++i)
    check_line(p, l, i);
  return check_goal(p, &l->map), p->count == 0;
}

/**
 * @brief Print the size of a map and its problems
 *
 * @param m map
 * @param p problems
 * @return none
 */
static void print_map(const tiled_map_t *m, const problems_t *p) {
  printf("  %d x %d cells, %d sectors, %d things, %d lines\n", m->width,
         m->height, m->def_count - 1, m->thing_count, m->line_count);
  for (int i = 0; i < p->count && i < PROBLEM_MAX; ++i)
    printf("  problem: %s\n", p->text[i]);
  if (p->count == 0)
    printf("  ok\n");
}

bool map_file(const char *path) {
  static level_t level;
  static problems_t problems;
  bool loaded = level_load(&level, path);
  printf("%s: %s\n", path, tiled_error_name(level.map.error));
  bool ok = loaded && map_check(&problems, &level);
  return loaded ? (print_map(&level.map, &problems), ok) : false;
}
```

```c
// src/main.c
#include "mapcheck.h"

int main(int argc, char **argv) {
  bool ok = argc > 1;
  SetTraceLogLevel(LOG_NONE);
  for (int i = 1; i < argc; ++i)
    ok = map_file(argv[i]) && ok;
  return ok ? 0 : 1;
}
```

These files are unchanged. They are the real loader of the game:

| File | What it does | Explained in |
| --- | --- | --- |
| `src/tiledmap.h`, `src/tiledmap.c` | reads a map and checks its form | `0x61` |
| `src/level.h`, `src/level.c` | a loaded level: heights, steps, lines | `0x5F` |
| `src/sectors.h`, `src/sectors.c` | sector under a place, walking rules | `0x5B` |
| `src/defs.h`, `src/defs.c` | tables of weapons, enemies and items | `0xC0` |
| `src/json.h`, `src/json.c` | reads JSON | `0x1B` |
| `src/textfile.h`, `src/textfile.c` | reads a text file | `0x12` |

## Build and run

```sh
cd lessons/0xFB-appendix-tiled
make run
```

```text
assets/maps/small.json: ok
  10 x 7 cells, 2 sectors, 3 things, 3 lines
  ok
```

The first "ok" is from the loader: the file has the right form. The second is from the checker: the level makes sense. The player start is not counted as a thing.

Try it with the levels of the game:

```sh
./mapcheck ../0xCF-shell-milestone/assets/maps/*.json
```

All six are fine. And this is a copy of the small map in which we made three mistakes on purpose:

```text
bad.json: ok
  10 x 7 cells, 2 sectors, 3 things, 3 lines
  problem: thing "item_shell" at 1, 1: unknown type
  problem: item_health at 4, 7: not in an open cell
  problem: no line has special 3, the exit
```

## Line by line

### mapcheck.c

- `add` notes one problem. It takes a format and values, like `printf`. It keeps the first 32 texts but counts them all.
- `known` accepts `player_start` and every type that `kind_find` knows.
- `check_thing` asks two questions about a thing. Is its type known? Is its cell open? `sector_id` gives 0 for rock and for places off the map, so a thing at column 99 is found, too.
- `needs_tag` is true for doors, lifts and teleporters. An exit and a secret need no tag.
- `check_line` tests the number of the special and then looks for a sector with the tag. Example: a door line with tag 7, but no sector with tag 7. In the game you would press the key and nothing would happen.
- `has_line` and `has_thing` look for one line or thing of a kind.
- `check_keys` goes through red, blue and yellow. `SP_DOOR_RED + 1` is `SP_DOOR_BLUE`, so one loop serves all three. A blue door without a blue key can never be opened.
- `check_goal` wants a line with special 3, and it reports objects that the loader had to drop.
- `map_check` calls them all. `print_map` prints the result.
- `map_file` loads one map and stops when the loader refuses it. The checks need a complete level.

## Under the hood

### Two kinds of wrong

The loader and the checker answer different questions. The loader asks: can I read this without breaking? No `schema_version`, a missing layer, a cell with sector 5 but no definition of sector 5: such a map cannot be played, and the game refuses it.

The checker asks: is this a good level? A shotgun inside a wall does no harm to the program. The game loads it and nobody ever finds the gun. Such mistakes need a separate tool, because the game itself will never complain.

### What the checker cannot see

It does not walk. A level can pass every test here and still have an exit behind a wall. To be sure about our small map, we gave it to the game of lesson `0xCF` and let its bot play. The bot shot the soldier, opened the door and left after 261 steps, which is 4.35 seconds.

### What Tiled changes when you save

Tiled writes the same facts with other line breaks and in another order. We let it export our map and loaded the result: the same cells, things and lines. For this reason a loader must search for names such as `"layers"` and never rely on the order in the file.

## Testing

`make test` ends with:

```text
mapcheck: good, things, lines, goal, files: ok
```

- **good:** the small map has no problem, and its numbers are exact.
- **things:** a misspelled type, a thing in the rock and a thing off the map.
- **lines:** special 9, special -1 and a tag that no sector has.
- **goal:** no exit, a blue door without a key, and two lost objects. With a blue key added, the same map passes.

Every test damages a fresh copy and expects exactly one problem with the right words. So a check that complains about everything would fail as well.

Broken on purpose, each version was caught: things in walls allowed, tags not checked, keys not checked.

## Common mistakes

- **A tileset in its own file.** The map then holds only a reference. Switch on "Embed in map".
- **Layers with other names.** `Sectors` is not `sectors`. The loader says which kind of thing is wrong, but it cannot guess what you meant.
- **A line that is not on the grid.** It works, but the player may cross it earlier or later than you think. Snap to the grid.
- **A closed door without a tag.** Tag 0 means "no tag", so a door with tag 0 never opens.

## Checkpoint

You are done when

- `mapcheck` says "ok" to the small map,
- you can say what the numbers 1 and 2 in the layer `sectors` mean,
- you know why a door has a tag and an exit does not need one.

## Exercises

1. A door in column 12, row 4 needs a line on its left side. At which pixels does the line start and end?
2. Turn the door into a red door. Which numbers change, and what else does the map need?
3. Add a step: a third sector with its floor at 0.5. Can the player walk up?
4. Move the health pack into the rock and run `mapcheck`.

## Answers

1. It starts at x = 12 x 128 = 1,536, y = 4 x 128 = 512, and ends at x = 1,536, y = 640.
2. `special` 4 on both lines, tile 14 on the layer `walls`, and a thing `key_red` in the first room.
3. Yes. `STEP_UP` in `level.h` is 0.55, and 0.5 is less. A floor at 0.6 would need a lift.
4. For a pack in row 5, column 0, it prints `problem: item_health at 0, 5: not in an open cell`.

## What you learned

- A map is four grids, three lists of objects and one version number.
- A tag joins a line with a sector, a special says what happens.
- A loader refuses what cannot be read, a checker reports what makes no sense.
- Only playing shows that a level can be finished.

## Next

When a program does not do what you want, look inside while it runs: [0xFC - Appendix: lldb](chapter-0xFC-appendix-lldb.md).
