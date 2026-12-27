# Lesson 0xAA - Tiled Schema

> **Before you start:** [Lesson 0xA9 - Sheet Packing](chapter-0xA9-sheet-packing.md)
>
> **Goal:** write down what a valid Tiled map looks like, and check real map files against those rules before the game uses them.
>
> **Files:** [`lessons/0xAA-tiled-schema/`](../lessons/0xAA-tiled-schema/)

Controls: `Esc` quits.

By the end you will be able to explain a schema as a contract, read the message for a broken map, and find out which rule a map file breaks.

## What you need

- Lesson `0xA9` (sheet packing) finished
- Lessons `0x1B` (the JSON reader) and `0x61` (the map loader), whose format this lesson protects
- `clang-format` for the format check

## A contract for maps

**Tiled** is a program for drawing maps. It saves them as **JSON**, a text format made of names and values. Tiled lets you name a layer anything you like, but our game looks for exact names. If you type `wals` instead of `walls`, Tiled does not mind, and the game has a level without walls.

A **schema** is a list of rules that data must follow. Think of a form at the doctor: name, birthday, address. Somebody checks the form at the desk, before it goes into the cabinet. Our desk is a small program that reads the map and says "ok" or names the first broken rule.

## The rules

This is the map format of the whole book, the one the loader in Lesson `0x61` reads:

| Rule | Why |
| --- | --- |
| map property `schema_version` is 1 | an old map with other rules is recognised at once |
| orientation is orthogonal, not infinite | the game knows square grids with an end |
| tiles are square, size above 0 | one tile is one square of floor |
| tile layer `sectors` exists | it says which room each tile belongs to |
| object layer `sector_defs` exists | it holds floor and ceiling height of each room |
| object layer `things` exists | it holds the player start, enemies and items |
| `walls`, `floors`, `ceilings`, `linedefs` are optional | but if present they must have the right kind |
| no other layer names | a typing mistake is found |
| the `tag` of a linedef is also the `tag` of a sector | a door must open a room that exists |

A **tile layer** is a grid of numbers. An **object layer** is a list of things with a position. A **sector** is a room with one floor and one ceiling height, and a **linedef** is a line on the map that can do something, such as a door.

## What this check does not do

It checks the *form* of the map. Whether the player starts inside a wall, or whether every room can be reached, are questions about the *content*. Lesson `0x63` answers those.

## The two files

`assets/maps/dungeon.json` is a map of 10x8 tiles with three rooms. It was written by a small script in the format Tiled exports, not drawn in Tiled. `assets/maps/broken.json` is the same file with one letter missing in a layer name.

## New words

| Word | Meaning |
| --- | --- |
| schema | the rules data must follow |
| contract | an agreement between producer and consumer |
| validate | check that data follows the rules |
| metadata | data about the map, not the map cells |
| required | must be present |
| fail closed | invalid until proven valid |
| boundary | where outside data enters the program |
| layer | one sheet of a map: a grid of tiles or a list of objects |
| property | a name and value you add to a map in Tiled |
| optional | may be missing, but must be right when present |
| sector | a room with one floor and one ceiling height |
| linedef | a line on the map that can do something, such as a door |

## The code

```text
src/
  main.c         <- entry point
  game.h         <- window size and game_run
  json.h         <- Header for the small JSON parser
  json.c         <- The small JSON parser
  schema_read.h  <- Fill a schema description from a Tiled JSON file
  schema_read.c  <- Fill a schema description from a Tiled JSON file
  schema.h       <- The rules a kENGINE Tiled map must follow
  schema.c       <- The rules a kENGINE Tiled map must follow
  textfile.h     <- Header for bounded file and string helpers
  textfile.c     <- Bounded file and string helpers
  game.c         <- the demo window
assets/maps/broken.json
assets/maps/dungeon.json
tests/schema_test.c
```

`json.h`, `json.c`, `textfile.h`, `textfile.c` come unchanged from [Lesson 0x1B](chapter-0x1B-tiled-basics.md), which prints and explains every line, so they are not printed again here. Copy them into `src/`.

```c
// src/main.c
#include "game.h"

int main(void) { return game_run(); }
```

```c
// src/game.h
#ifndef GAME_H
#define GAME_H

// Window width in pixels.
#define SCREEN_W 800
// Window height in pixels.
#define SCREEN_H 450

/**
 * @brief Open the window, run the game loop and close it
 *
 * @param none
 * @return 0 on success
 */
int game_run(void);

#endif // GAME_H
```

```c
// src/schema_read.h
#ifndef SCHEMA_READ_H
#define SCHEMA_READ_H

#include "schema.h"
#include <stdbool.h>

/**
 * @brief Describe a map from its JSON text
 *
 * @param m map, started again
 * @param text Tiled JSON
 * @return true when the text is JSON; the rules are checked separately
 */
bool schema_read(schema_map_t *m, const char *text);

/**
 * @brief Describe a map from a file
 *
 * @param m map, started again
 * @param path file path
 * @return true when the file was read and is JSON
 */
bool schema_read_file(schema_map_t *m, const char *path);

#endif // SCHEMA_READ_H
```

```c
// src/schema_read.c
#include "schema_read.h"
#include "json.h"
#include "textfile.h"
#include <stddef.h>
#include <string.h>

// Largest map file, terminator included.
#define MAP_TEXT_MAX 32768
// Largest whole number accepted from a map.
#define WHOLE_MAX 1000000

/**
 * @brief Whole number member of an object
 *
 * @param j document
 * @param obj object
 * @param key member name
 * @return number, or 0 when missing or out of range
 */
static int whole(const json_t *j, const json_node_t *obj, const char *key) {
  double v = json_number(json_get(j, obj, key), 0);
  return v > 0 && v < WHOLE_MAX ? (int)v : 0;
}

/**
 * @brief Whether a text member has one exact value
 *
 * @param j document
 * @param obj object
 * @param key member name
 * @param want expected text
 * @return true when equal
 */
static bool text_is(const json_t *j, const json_node_t *obj, const char *key,
                    const char *want) {
  char buf[SCHEMA_NAME];
  const char *got = json_string(json_get(j, obj, key), buf, sizeof(buf));
  return got != NULL && strcmp(got, want) == 0;
}

/**
 * @brief Find the element of an array whose name matches
 *
 * @param j document
 * @param list array of objects
 * @param name wanted name
 * @return element, or NULL
 */
static const json_node_t *find_named(const json_t *j, const json_node_t *list,
                                     const char *name) {
  for (int i = 0; i < json_child_count(j, list); ++i)
    if (text_is(j, json_at(j, list, i), "name", name))
      return json_at(j, list, i);
  return NULL;
}

/**
 * @brief Whole number custom property
 *
 * @param j document
 * @param obj map, layer or object
 * @param name property name
 * @return number, or 0 when missing
 */
static int prop(const json_t *j, const json_node_t *obj, const char *name) {
  return whole(j, find_named(j, json_get(j, obj, "properties"), name), "value");
}

/**
 * @brief Whether a sector definition carries a tag
 *
 * @param j document
 * @param defs sector_defs objects
 * @param tag tag of a linedef
 * @return true when one does
 */
static bool has_sector(const json_t *j, const json_node_t *defs, int tag) {
  for (int i = 0; i < json_child_count(j, defs); ++i)
    if (prop(j, json_at(j, defs, i), "tag") == tag)
      return true;
  return false;
}

/**
 * @brief Tag of one linedef when no sector has it
 *
 * @param j document
 * @param line linedef object
 * @param defs sector_defs objects
 * @return tag, or 0 when it is good
 */
static int bad_tag(const json_t *j, const json_node_t *line,
                   const json_node_t *defs) {
  int tag = prop(j, line, "tag");
  return tag == 0 || has_sector(j, defs, tag) ? 0 : tag;
}

/**
 * @brief First linedef tag that names no sector
 *
 * @param j document
 * @param lines linedefs objects
 * @param defs sector_defs objects
 * @return tag, or 0 when all are good
 */
static int find_bad_tag(const json_t *j, const json_node_t *lines,
                        const json_node_t *defs) {
  int bad = 0;
  for (int i = 0; bad == 0 && i < json_child_count(j, lines); ++i)
    bad = bad_tag(j, json_at(j, lines, i), defs);
  return bad;
}

/**
 * @brief Count the sectors and check the linedef tags
 *
 * @param m map
 * @param j document
 * @param layers layers array
 * @return none
 */
static void read_tags(schema_map_t *m, const json_t *j,
                      const json_node_t *layers) {
  const json_node_t *d = find_named(j, layers, "sector_defs");
  const json_node_t *l = find_named(j, layers, "linedefs");
  const json_node_t *defs = json_get(j, d, "objects");
  m->sector_count = json_child_count(j, defs);
  m->bad_tag = find_bad_tag(j, json_get(j, l, "objects"), defs);
}

/**
 * @brief Record the name and kind of one layer
 *
 * @param m map
 * @param j document
 * @param layer layer object
 * @return none
 */
static void read_layer(schema_map_t *m, const json_t *j,
                       const json_node_t *layer) {
  char buf[SCHEMA_NAME];
  const char *name = json_string(json_get(j, layer, "name"), buf, sizeof(buf));
  bool tiles = text_is(j, layer, "type", "tilelayer");
  schema_add_layer(m, name != NULL ? name : "?", tiles);
}

/**
 * @brief Read the map numbers
 *
 * @param m map
 * @param j document
 * @param root map object
 * @return none
 */
static void read_size(schema_map_t *m, const json_t *j,
                      const json_node_t *root) {
  m->tile_w = whole(j, root, "tilewidth");
  m->tile_h = whole(j, root, "tileheight");
  m->width = whole(j, root, "width");
  m->height = whole(j, root, "height");
}

/**
 * @brief Read the map version, shape and size
 *
 * @param m map
 * @param j document
 * @param root map object
 * @return none
 */
static void read_map(schema_map_t *m, const json_t *j,
                     const json_node_t *root) {
  const json_node_t *inf = json_get(j, root, "infinite");
  m->infinite = inf != NULL && inf->num != 0;
  m->orthogonal = text_is(j, root, "orientation", "orthogonal");
  m->version = prop(j, root, "schema_version");
  read_size(m, j, root);
}

/**
 * @brief Read everything the schema needs from a parsed document
 *
 * @param m map
 * @param j document
 * @return none
 */
static void read_document(schema_map_t *m, const json_t *j) {
  const json_node_t *root = json_root(j);
  const json_node_t *layers = json_get(j, root, "layers");
  read_map(m, j, root);
  read_tags(m, j, layers);
  for (int i = 0; i < json_child_count(j, layers); ++i)
    read_layer(m, j, json_at(j, layers, i));
}

bool schema_read(schema_map_t *m, const char *text) {
  static json_t j;
  schema_init(m);
  if (!json_parse(&j, text))
    return false;
  read_document(m, &j);
  return true;
}

bool schema_read_file(schema_map_t *m, const char *path) {
  static char text[MAP_TEXT_MAX];
  int n = file_read(path, text, sizeof(text));
  schema_init(m);
  return n >= 0 && n < MAP_TEXT_MAX - 1 && schema_read(m, text);
}
```

```c
// src/schema.h
#ifndef SCHEMA_H
#define SCHEMA_H

#include <stdbool.h>

// Map schema version this book reads.
#define SCHEMA_VERSION 1
// Maximum layers.
#define SCHEMA_MAX_LAYERS 16
// Maximum name length, terminator included.
#define SCHEMA_NAME 32

/**
 * @brief One layer of a map
 */
typedef struct {
  char name[SCHEMA_NAME]; // Layer name.
  bool tiles;             // True for a tile layer, false for objects.
} schema_layer_t;

/**
 * @brief The parts of a map the schema looks at
 */
typedef struct {
  int version;        // schema_version property, 0 when missing.
  bool orthogonal;    // Square grid seen from above.
  bool infinite;      // Map without a fixed size.
  int tile_w, tile_h; // Tile size in pixels.
  int width, height;  // Map size in tiles.
  schema_layer_t layers[SCHEMA_MAX_LAYERS]; // Layers.
  int layer_count;                          // Layers used.
  int sector_count;                         // Objects in sector_defs.
  int bad_tag; // First linedef tag without a sector, 0 when none.
} schema_map_t;

/**
 * @brief Start an empty map description, which is not valid
 *
 * @param m map
 * @return none
 */
void schema_init(schema_map_t *m);

/**
 * @brief Record a layer
 *
 * @param m map
 * @param name layer name
 * @param tiles true for a tile layer
 * @return true when recorded
 */
bool schema_add_layer(schema_map_t *m, const char *name, bool tiles);

/**
 * @brief Whether a layer exists
 *
 * @param m map
 * @param name layer name
 * @return true when found
 */
bool schema_has_layer(const schema_map_t *m, const char *name);

/**
 * @brief Whether the map follows every rule
 *
 * @param m map
 * @return true when valid
 */
bool schema_valid(const schema_map_t *m);

/**
 * @brief The first broken rule
 *
 * @param m map
 * @return message, or "ok"
 */
const char *schema_error(const schema_map_t *m);

#endif // SCHEMA_H
```

```c
// src/schema.c
#include "schema.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief One layer name the format knows
 */
typedef struct {
  const char *name;    // Layer name.
  bool tiles;          // Tile layer or object layer.
  const char *missing; // Message when absent, NULL when optional.
} layer_rule_t;

// Every layer a map may contain.
static const layer_rule_t rules[] = {
    {"sectors", true, "missing sectors layer"},
    {"walls", true, NULL},
    {"floors", true, NULL},
    {"ceilings", true, NULL},
    {"sector_defs", false, "missing sector_defs layer"},
    {"things", false, "missing things layer"},
    {"linedefs", false, NULL},
};
// Number of layer rules.
#define RULES ((int)(sizeof(rules) / sizeof(rules[0])))

void schema_init(schema_map_t *m) { memset(m, 0, sizeof(*m)); }

bool schema_add_layer(schema_map_t *m, const char *name, bool tiles) {
  bool room = m->layer_count < SCHEMA_MAX_LAYERS;
  if (!room || name == NULL || strlen(name) >= SCHEMA_NAME)
    return false;
  schema_layer_t *l = &m->layers[m->layer_count++];
  l->tiles = tiles;
  return snprintf(l->name, SCHEMA_NAME, "%s", name) > 0;
}

bool schema_has_layer(const schema_map_t *m, const char *name) {
  for (int i = 0; name != NULL && i < m->layer_count; ++i)
    if (strcmp(m->layers[i].name, name) == 0)
      return true;
  return false;
}

/**
 * @brief Rule for a layer name
 *
 * @param name layer name
 * @return rule, or NULL when the name is unknown
 */
static const layer_rule_t *find_rule(const char *name) {
  for (int i = 0; i < RULES; ++i)
    if (strcmp(rules[i].name, name) == 0)
      return &rules[i];
  return NULL;
}

/**
 * @brief First problem with the size of the map
 *
 * @param m map
 * @return message, or NULL
 */
static const char *size_problem(const schema_map_t *m) {
  if (m->tile_w <= 0 || m->tile_w != m->tile_h)
    return "tiles must be square";
  return m->width > 0 && m->height > 0 ? NULL : "map size must be positive";
}

/**
 * @brief First problem with the map as a whole
 *
 * @param m map
 * @return message, or NULL
 */
static const char *map_problem(const schema_map_t *m) {
  if (m->version != SCHEMA_VERSION)
    return "schema_version must be 1";
  if (!m->orthogonal || m->infinite)
    return "map must be orthogonal and finite";
  return size_problem(m);
}

/**
 * @brief First layer with an unknown name or the wrong kind
 *
 * @param m map
 * @return message, or NULL
 */
static const char *layer_problem(const schema_map_t *m) {
  for (int i = 0; i < m->layer_count; ++i) {
    const layer_rule_t *r = find_rule(m->layers[i].name);
    if (r == NULL || r->tiles != m->layers[i].tiles)
      return r == NULL ? "unknown layer name" : "layer has the wrong kind";
  }
  return NULL;
}

/**
 * @brief First required layer that is absent
 *
 * @param m map
 * @return message, or NULL
 */
static const char *missing_layer(const schema_map_t *m) {
  for (int i = 0; i < RULES; ++i)
    if (rules[i].missing != NULL && !schema_has_layer(m, rules[i].name))
      return rules[i].missing;
  return NULL;
}

const char *schema_error(const schema_map_t *m) {
  const char *err = map_problem(m);
  err = err != NULL ? err : layer_problem(m);
  err = err != NULL ? err : missing_layer(m);
  if (err == NULL && m->bad_tag != 0)
    err = "linedef tag has no sector";
  return err != NULL ? err : "ok";
}

bool schema_valid(const schema_map_t *m) {
  return strcmp(schema_error(m), "ok") == 0;
}
```

```c
// src/game.c
#include "game.h"
#include "raylib.h"
#include "schema.h"
#include "schema_read.h"
#include <string.h>

// Title shown at the top of the window.
#define TITLE "Tiled Schema"
// Key help shown at the bottom.
#define KEYS "Esc quit"

// Title shown at the top of the window.
#define TITLE "Tiled Schema"
// Key help shown at the bottom.
#define KEYS "Esc quit"

// Maps to check, relative to the lesson folder.
static const char *const paths[] = {"assets/maps/dungeon.json",
                                    "assets/maps/broken.json",
                                    "assets/maps/missing.json"};
// Number of maps.
#define MAPS ((int)(sizeof(paths) / sizeof(paths[0])))

// What the schema saw in each map, and whether the file was JSON at all.
static schema_map_t maps[MAPS];
static bool was_read[MAPS];

/**
 * @brief Read every map file
 *
 * @param none
 * @return none
 */
static void load_maps(void) {
  for (int i = 0; i < MAPS; ++i)
    was_read[i] = schema_read_file(&maps[i], paths[i]);
}

/**
 * @brief Draw the size and the counts of one map
 *
 * @param m map
 * @param y top
 * @return none
 */
static void draw_counts(const schema_map_t *m, int y) {
  DrawText(TextFormat("%dx%d tiles of %d px", m->width, m->height, m->tile_w),
           60, y, 16, GRAY);
  DrawText(TextFormat("%d layers, %d sectors", m->layer_count, m->sector_count),
           320, y, 16, GRAY);
}

/**
 * @brief Draw the verdict for one map
 *
 * @param i map index
 * @return none
 */
static void draw_map(int i) {
  const char *err =
      was_read[i] ? schema_error(&maps[i]) : "missing or not JSON";
  Color color = strcmp(err, "ok") == 0 ? DARKGREEN : MAROON;
  DrawText(paths[i], 40, 100 + i * 90, 20, DARKGRAY);
  DrawText(err, 60, 126 + i * 90, 20, color);
  draw_counts(&maps[i], 152 + i * 90);
}

/**
 * @brief Draw every verdict
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < MAPS; ++i)
    draw_map(i);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(RAYWHITE);
  DrawText(TITLE, 40, 24, 36, MAROON);
  draw_body();
  DrawText(KEYS, 40, 416, 16, GRAY);
  EndDrawing();
}

/**
 * @brief Run the game loop until the window closes
 *
 * @param none
 * @return none
 */
static void loop(void) {
  SetTargetFPS(60);
  while (!WindowShouldClose()) {
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xAA");
  load_maps();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xAA-tiled-schema
make run
```

The window shows three verdicts. The dungeon is `ok` with 7 layers and 3 sectors. The second file reports `unknown layer name`. The third does not exist and reports `missing or not JSON`.

## Line by line

### The rule table

```c
static const layer_rule_t rules[] = {
    {"sectors", true, "missing sectors layer"},
    {"walls", true, NULL},
```

Each row is one layer name the format knows: the name, whether it is a tile layer, and the message when it is absent. `NULL` means "it may be absent". Keeping the names in one table means a new layer is one new line, not a change in five functions.

### `find_rule` and `layer_problem`

```c
static const layer_rule_t *find_rule(const char *name) {
  for (int i = 0; i < RULES; ++i)
    if (strcmp(rules[i].name, name) == 0)
      return &rules[i];
  return NULL;
}
```

`strcmp` returns 0 when two texts are equal. The function returns the address of the matching row, or `NULL` when nobody knows the name.

```c
static const char *layer_problem(const schema_map_t *m) {
  for (int i = 0; i < m->layer_count; ++i) {
    const layer_rule_t *r = find_rule(m->layers[i].name);
    if (r == NULL || r->tiles != m->layers[i].tiles)
      return r == NULL ? "unknown layer name" : "layer has the wrong kind";
  }
  return NULL;
}
```

Every layer of the map is looked up. `wals` has no row, so `r` is `NULL` and the message is `unknown layer name`. If the row exists but the map has an object layer where a tile layer belongs, the message says so. `||` checks `r == NULL` first, so `r->tiles` is never read through an empty pointer.

### `missing_layer`

```c
static const char *missing_layer(const schema_map_t *m) {
  for (int i = 0; i < RULES; ++i)
    if (rules[i].missing != NULL && !schema_has_layer(m, rules[i].name))
      return rules[i].missing;
  return NULL;
}
```

This is the opposite walk: over the rules, not over the map. For each required name it asks whether the map has it.

### `schema_error`

```c
const char *schema_error(const schema_map_t *m) {
  const char *err = map_problem(m);
  err = err != NULL ? err : layer_problem(m);
  err = err != NULL ? err : missing_layer(m);
  if (err == NULL && m->bad_tag != 0)
    err = "linedef tag has no sector";
  return err != NULL ? err : "ok";
}
```

Three groups of checks run in order, and the first message wins. A map of the wrong version is reported before anything else, because its other mistakes may not be mistakes at all under its own rules.

### Reading the file: `read_layer`

```c
static void read_layer(schema_map_t *m, const json_t *j,
                       const json_node_t *layer) {
  char buf[SCHEMA_NAME];
  const char *name = json_string(json_get(j, layer, "name"), buf, sizeof(buf));
  bool tiles = text_is(j, layer, "type", "tilelayer");
  schema_add_layer(m, name != NULL ? name : "?", tiles);
}
```

`json_get` finds a member of an object by name, and `json_string` copies its text into `buf` if it fits. A layer without a usable name is recorded as `?`, which no rule knows, so it is refused later and not skipped in silence. Tiled writes `"type": "tilelayer"` or `"type": "objectgroup"`.

### `prop` and `find_named`

```c
static const json_node_t *find_named(const json_t *j, const json_node_t *list,
                                     const char *name) {
  for (int i = 0; i < json_child_count(j, list); ++i)
    if (text_is(j, json_at(j, list, i), "name", name))
      return json_at(j, list, i);
  return NULL;
}
```

```c
static int prop(const json_t *j, const json_node_t *obj, const char *name) {
  return whole(j, find_named(j, json_get(j, obj, "properties"), name), "value");
}
```

Tiled stores your own properties as a list of small objects: `{"name": "schema_version", "type": "int", "value": 1}`. `find_named` walks a list until the `name` matches, and `prop` reads the `value` of that object. The same helper finds a layer by name, because layers are named objects in a list too.

### `find_bad_tag`

```c
static int bad_tag(const json_t *j, const json_node_t *line,
                   const json_node_t *defs) {
  int tag = prop(j, line, "tag");
  return tag == 0 || has_sector(j, defs, tag) ? 0 : tag;
}
```

A linedef with tag 0 does nothing special and is fine. Any other tag must also be the `tag` property of a sector. Note that this is not the `id`: the id is the number painted into the tiles, while a tag is a group name, so one switch can move several rooms that share a tag. The door of the dungeon has tag 1, and so does the sector with id 2. The first tag without a sector is remembered and turned into a message by `schema_error`.

### `schema_read_file`

```c
bool schema_read_file(schema_map_t *m, const char *path) {
  static char text[MAP_TEXT_MAX];
  int n = file_read(path, text, sizeof(text));
  schema_init(m);
  return n >= 0 && n < MAP_TEXT_MAX - 1 && schema_read(m, text);
}
```

`file_read` returns the number of bytes, or -1. If it filled the buffer to the last place, the file may be longer than the buffer, and a cut-off map must not be accepted, so the function refuses it.

## Under the hood

- **Fail closed.** `schema_init` fills the description with zeros. Zero is a wrong version, a wrong tile size and no layers, so a map nobody has filled in is invalid. Forgetting a step can never make a map look good.
- **`static json_t j`** keeps the parsed document outside the stack. A parsed document holds room for thousands of nodes, too much for the small memory area where local variables live. The price: the function must not be called from two threads at once.
- **Why a version number?** In a year the format may need a new layer. Then the number becomes 2, and old maps say clearly that they are old.
- **Where to run it.** In the game when a level is loaded, and also as a test over every map in the project. The second one finds mistakes before a player does.

## Testing

`make test` runs `tests/schema_test.c`:

- a description with the three required layers is valid
- a wrong tile size, a map size of 0, a missing layer, a wrong version, an isometric and an infinite map are each refused
- an unknown layer name and a known name of the wrong kind are refused
- the dungeon file passes and has 7 layers, 3 sectors and 10x8 tiles of 64 pixels
- the broken file reports `unknown layer name`
- a missing file and half a JSON text are not maps
- a linedef with tag 9 is refused when no sector has *tag* 9, even though a sector with *id* 9 exists

## Common mistakes

- **Trusting the file.** A bad map then fails somewhere deep in the game, far from its cause.
- **A check with other names than the loader.** Schema and loader must agree, or good maps are refused and bad ones pass.
- **"Bad map" as the only message.** The author needs to know which rule.
- **Ignoring unknown names.** They are nearly always typing mistakes.
- **Checking after use.** The damage is done by then.
- **Accepting a cut-off file.** Half a map can still look like a map.

## Checkpoint

1. `make test` ends without an error.
2. `make run` shows one green and two red verdicts.
3. Open `assets/maps/broken.json`, change `"wals"` to `"walls"` and run again. The second verdict turns green. Change it back, because a test uses the mistake.
4. In `dungeon.json` change the `tag` value of the linedef from 1 to 9. The verdict becomes `linedef tag has no sector`. Change it back.

## Exercises

1. Which message do you get when `tileheight` is 32 and `tilewidth` is 64?
2. Refuse maps larger than 256 tiles in either direction.
3. Refuse two layers with the same name.
4. Report every problem, not only the first.
5. Write a small command line program that checks every file you name.

## Answers

1. `tiles must be square`: the version, the orientation and the infinite flag are checked first and are fine.
2. Add a line to `size_problem`: if `m->width > 256 || m->height > 256`, return `"map too large"`.
3. In `layer_problem`, compare each name with the ones before it, as the duplicate check in Lesson `0xB1` does.
4. Give `schema_error` an array of messages to fill and a count. Every `return "..."` becomes "add to the list and go on".
5. A `main` that loops over `argv`, calls `schema_read_file` and prints the path and `schema_error`. Return 1 if any file failed, so scripts can notice.

## What you learned

- A schema is a contract between the map author and the game.
- The rules use the names the loader reads.
- Required, optional and unknown layers are three different cases.
- An empty description is invalid, so mistakes fail closed.
- A good message names the broken rule.
- Form is checked here, content in Lesson `0x63`.

## Next

[Lesson 0xAB - Map Metadata](chapter-0xAB-map-metadata.md): read the map's title, author and target time out of the same file.
