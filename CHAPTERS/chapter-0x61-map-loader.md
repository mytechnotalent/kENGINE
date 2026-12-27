# Lesson 0x61 - Map Loader

> **Before you start:** [Lesson 0x60 - Tiled Pipeline](chapter-0x60-tiled-pipeline.md)
>
> **Goal:** load the full Tiled schema into engine data: the sector grid, sector definitions from an object layer's custom properties, the wall, floor and ceiling tiles, named things including the player spawn, and the linedefs - then check it. The loader is tested against inline JSON, and the demo draws the shipped map top-down.
>
> **Files:** [`lessons/0x61-map-loader/`](../lessons/0x61-map-loader/)

By the end you will be able to explain Tiled's layer/object/property structure, how to look layers up by name, how properties are read, how pixel coordinates become cells, what validation a loader needs, and why borrowed JSON slices must be copied or kept alive.

## What you need

- Lessons `0x1B` (the JSON parser) and `0x60` (tilesets) finished
- `clang-format` for the format check

## The Tiled JSON schema

A map is one big object. `0x1B` parsed its shape; the parts this lesson consumes:

```json
{
  "width": 8, "height": 6, "tilewidth": 64,
  "properties": [ { "name": "schema_version", "value": 1 } ],
  "layers": [
    { "name": "sectors", "type": "tilelayer", "data": [1, 1, 2, ...] },
    { "name": "walls", "type": "tilelayer", "data": [1, 1, 1, ...] },
    { "name": "floors", "type": "tilelayer", "data": [2, 2, 3, ...] },
    { "name": "ceilings", "type": "tilelayer", "data": [4, 4, 4, ...] },
    { "name": "sector_defs", "type": "objectgroup",
      "objects": [
        { "x": 0, "y": 0, "type": "sector",
          "properties": [
            { "name": "id", "value": 1 },
            { "name": "floor", "value": 0 },
            { "name": "ceil", "value": 3 } ] } ] },
    { "name": "things", "type": "objectgroup",
      "objects": [ { "type": "player_start", "x": 96, "y": 96 } ] },
    { "name": "linedefs", "type": "objectgroup",
      "objects": [
        { "x": 320, "y": 192, "polyline": [ {"x": 0, "y": 0}, {"x": 0, "y": 64} ],
          "properties": [ { "name": "special", "value": 1 },
                          { "name": "tag", "value": 1 } ] } ] }
  ]
}
```

- **Tile layer:** `data` is the row-major GID array.
- **Object layer:** `objects` each with pixel `x`/`y`, a `type`/`name`, and a `properties` array.
- **Properties:** `{name, type, value}` triples - the mechanism for all custom data.

Our loader finds layers by name, so their order does not matter.

The seven names are the book's map format, the same in every lesson:

| Layer | Kind | What a cell or object says |
| --- | --- | --- |
| `sectors` | tile | which sector the cell belongs to, 0 for solid rock |
| `walls`, `floors`, `ceilings` | tile | which tile to put on that surface, 0 for the default |
| `sector_defs` | object | the heights and the tag of one sector |
| `things` | object | where the player, the enemies and the items start |
| `linedefs` | object | a line that does something when it is crossed or used |

A **tag** is a number that ties two things together. The line in the example has tag 1, and so does the low-ceiling sector: "this line works that sector". Lessons `0x6D` and `0x6E` use tags for real.

## The schema version

Formats change. If a later version of the engine stored heights in a different unit, an old map would still parse, and every room would be wrong. So the map carries the version of its format in a custom property, `schema_version`, and the loader refuses any number it does not know. In Tiled you set it under **Map > Map Properties**, as an `int` with the value 1.

## What the loader produces

```c
typedef struct {
  tiled_error_t error;        // Why the load failed, or TILED_OK.
  int width, height;
  float tile;
  int cells[MAP_MAX];         // Sector ids.
  int walls[MAP_MAX];         // Tile ids per surface.
  int floors[MAP_MAX];
  int ceilings[MAP_MAX];
  sector_def_t defs[DEF_MAX]; // Floor, ceiling and tag by id.
  bool defined[DEF_MAX];      // Which ids were defined.
  int def_count;
  thing_t things[THING_MAX];  // Named objects.
  int thing_count;
  linedef_t lines[LINEDEF_MAX];
  int line_count;
  int dropped;                // Objects that did not fit.
  Vector2 spawn;              // Player start cell.
  bool has_spawn;
} tiled_map_t;
```

Enough for geometry (`0x5B`), movement (`0x5F`) and entity spawning: the grid, the heights, the objects.

## Reading it

**Header:** width, height, tile size and `schema_version` from the root. The size check deserves a second look:

```c
return w > 0 && h > 0 && w <= MAP_MAX / h;
```

The obvious test, `w * h <= MAP_MAX`, has a hole. A file can claim to be 65536 by 65536. The true product is 4,294,967,296, which does not fit in an `int`; on a typical machine it wraps around to 0, and 0 is below 4096. The map would be accepted. Dividing instead of multiplying can never overflow: `4096 / 65536` is 0, and 65536 is not below 0.

**Tile layers:** find each of the four layers, require `data` to have exactly `width * height` numbers, and mask each GID with `0x1FFFFFFF`.

**Definitions:** for each object in `sector_defs`, read the `id`, `floor`, `ceil` and `tag` properties and store them at that index. The id is the link between the object layer and the cell values.

**Things:** for each object in `things`, read its `type` (or its `name` when the type is empty), convert `x`/`y` from pixels to cells by dividing by the tile size and rounding down, and route `player_start` to the spawn or store the rest with a copied name.

**Linedefs:** each object is a Tiled polyline. Its points are measured from the object's own position, so the first end is `(320 + 0, 192 + 0) / 64 = (5, 3)` and the second `(320 + 0, 192 + 64) / 64 = (5, 4)`, in cells.

**Validation:** the version is known, all four tile layers are complete, every nonzero sector cell has its own definition, and a spawn exists. The first check that fails is stored in `m->error`, and `tiled_error_name` turns it into words.

## Two lifetime details

- `json_t` holds a pool of 20,480 nodes of 56 bytes each, about 1.1 MB, so the document is `static` rather than a local. A stack is often 8 MB, and on Windows 1 MB. `tiled_map_t` itself is about 80 KB, which is why the demo and the tests keep it in a `static` too. Single-threaded, documented.
- JSON strings are **slices into the source text**. Storing a pointer to a `type` slice in `thing_t` would dangle as soon as the map text changes. The loader copies the name into a fixed `char type[32]` with `snprintf`. Spawn and heights are values, so they are safe.

That is the same borrowed-versus-owned distinction as `0x5B`'s line pointers and `0x1B`'s document.

## The demo

Loads `assets/sample.json` - an 8x6 map with three sector definitions, three things and one linedef - and draws it top-down:

- cells colored by their sector's floor height, brighter for higher,
- the floor and ceiling heights written in each cell, such as `1-3`,
- things as orange dots,
- the spawn as a red ring,
- the linedef as a yellow line,
- a HUD with dimensions, the counts and whether a spawn was found.

If the map cannot be loaded, the window shows the reason instead. Nothing of a refused map is ever drawn.

It is the data side of the level, made visible.

## New words

| Word | Meaning |
| --- | --- |
| tile layer | grid of GIDs |
| object layer | free objects with positions and properties |
| custom property | named typed value attached to Tiled data |
| object type | the string naming what an object is |
| spawn | where the player starts |
| schema validation | checking the data has what the engine needs |
| schema version | number that says which rules a file follows |
| linedef | a line in the map that can trigger something |
| tag | number shared by a linedef and the sectors it works |
| overflow | a result too large for its type |
| borrowed slice | pointer into the JSON text |
| owned copy | data copied out to its own storage |
| pixel coordinates | Tiled's object positions before cell conversion |

## The code

```
src/
  main.c      <- entry point
  game.c      <- loads and draws the sample map
  game.h
  tiledmap.c  <- layers, objects, properties and validation
  tiledmap.h
  json.c      <- parser, reused from 0x1B
  json.h
  textfile.c  <- file reading, reused from 0x12
  textfile.h
assets/
  sample.json <- the map
  tiles.png   <- the four tiles the map is painted with
tests/
  tiledmap_test.c <- a generated map with one thing wrong at a time
```

`json.c/.h` and `textfile.c/.h` are the same modules as Lessons `0x1B` and `0x12` and are not repeated here.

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
// src/tiledmap.h
#ifndef TILEDMAP_H
#define TILEDMAP_H

#include "raylib.h"
#include <stdbool.h>

// Schema version this loader understands.
#define MAP_SCHEMA 1
// Maximum cells.
#define MAP_MAX 4096
// Maximum named things.
#define THING_MAX 256
// Maximum name length including the terminator.
#define THING_NAME 32
// Maximum sector definitions.
#define DEF_MAX 64
// Maximum linedefs.
#define LINEDEF_MAX 128

/**
 * @brief Why a load failed, in the order the checks run
 */
typedef enum {
  TILED_OK,     // The map is complete.
  TILED_JSON,   // The text is empty, not JSON, or too large to parse.
  TILED_SCHEMA, // schema_version is missing or not MAP_SCHEMA.
  TILED_SIZE,   // The size is missing or needs more than MAP_MAX cells.
  TILED_LAYER,  // A tile layer is missing or has bad data.
  TILED_SECTOR, // A cell uses a sector with no definition.
  TILED_SPAWN,  // There is no player_start thing.
} tiled_error_t;

/**
 * @brief Heights and tag of one sector
 */
typedef struct {
  float floor; // Floor height.
  float ceil;  // Ceiling height.
  int tag;     // Group number for linedefs, 0 for none.
} sector_def_t;

/**
 * @brief One named object from the things layer
 */
typedef struct {
  int x, y;              // Cell.
  char type[THING_NAME]; // Copied type name.
} thing_t;

/**
 * @brief One line from the linedefs layer
 */
typedef struct {
  Vector2 a, b; // End points in cells.
  int special;  // What crossing or using the line does, 0 for nothing.
  int tag;      // Sectors the line acts on, 0 for none.
} linedef_t;

/**
 * @brief Everything loaded from one Tiled map
 */
typedef struct {
  tiled_error_t error;          // Result of the last load.
  int width, height;            // Grid size.
  float tile;                   // Tile size in pixels.
  int cells[MAP_MAX];           // Sector ids from the sectors layer.
  int walls[MAP_MAX];           // Wall tile ids, 0 for the default.
  int floors[MAP_MAX];          // Floor tile ids, 0 for the default.
  int ceilings[MAP_MAX];        // Ceiling tile ids, 0 for the default.
  sector_def_t defs[DEF_MAX];   // Definitions by id.
  bool defined[DEF_MAX];        // Which ids have a definition.
  int def_count;                // Highest defined id plus one.
  thing_t things[THING_MAX];    // Named things.
  int thing_count;              // Things stored.
  linedef_t lines[LINEDEF_MAX]; // Lines with their actions.
  int line_count;               // Lines stored.
  int dropped;                  // Objects that did not fit.
  Vector2 spawn;                // Player start cell.
  bool has_spawn;               // Spawn found.
} tiled_map_t;

/**
 * @brief Parse and check a Tiled map
 *
 * Requires schema_version, the four tile layers, a definition for every
 * nonzero sector cell and a player_start thing. The linedefs layer is
 * optional. After an error up to TILED_LAYER the size is 0, so no cell of a
 * half-read map can be used.
 *
 * @param m map, reset first
 * @param json map text, not needed after the call
 * @return true on success, m->error says why not
 */
bool tiled_load(tiled_map_t *m, const char *json);

/**
 * @brief Whether a sector id has a definition
 *
 * @param m map
 * @param id sector id
 * @return true when defined, false for 0 and out-of-range ids
 */
bool tiled_defined(const tiled_map_t *m, int id);

/**
 * @brief Short text for a load result
 *
 * @param e load result
 * @return text, "?" when out of range
 */
const char *tiled_error_name(tiled_error_t e);

#endif // TILEDMAP_H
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
  return size_ok(m->width, m->height) && m->tile > 0 ? TILED_OK : TILED_SIZE;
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
// src/game.c
#include "game.h"
#include "tiledmap.h"
#include "textfile.h"
#include "raylib.h"
#include "raymath.h"

// Map file, relative to the lesson folder.
#define MAP_PATH "assets/sample.json"
// Maximum file size.
#define TEXT_MAX 262144
// Cell size on screen.
#define CELL 40
// Screen row of the top of the map, below the text.
#define TOP 60

// Loaded map and its backing text.
static tiled_map_t map;
static char text[TEXT_MAX];

/**
 * @brief One color channel, brighter for higher floors
 *
 * @param base value at floor 0
 * @param floor floor height
 * @return channel value
 */
static unsigned char shade(float base, float floor) {
  return (unsigned char)Clamp(base + floor * 50.0f, 0.0f, 255.0f);
}

/**
 * @brief Color for a cell from its sector floor
 *
 * @param id sector id
 * @return fill color
 */
static Color cell_color(int id) {
  if (!tiled_defined(&map, id))
    return DARKGRAY;
  float f = map.defs[id].floor;
  return (Color){shade(60, f), shade(100, f), shade(150, f), 255};
}

/**
 * @brief Write the floor and ceiling heights in a cell
 *
 * @param id sector id
 * @param r cell on screen
 * @return none
 */
static void draw_heights(int id, Rectangle r) {
  if (!tiled_defined(&map, id))
    return;
  const sector_def_t *d = &map.defs[id];
  DrawText(TextFormat("%g-%g", d->floor, d->ceil), (int)r.x + 4, (int)r.y + 4,
           10, RAYWHITE);
}

/**
 * @brief Draw one cell with its color, border and heights
 *
 * @param x column
 * @param y row
 * @return none
 */
static void draw_cell(int x, int y) {
  int id = map.cells[y * map.width + x];
  Rectangle r = {(float)x * CELL, (float)y * CELL + TOP, CELL, CELL};
  DrawRectangleRec(r, cell_color(id));
  DrawRectangleLinesEx(r, 1.0f, Fade(RAYWHITE, 0.3f));
  draw_heights(id, r);
}

/**
 * @brief Draw the sector grid
 *
 * @param none
 * @return none
 */
static void draw_map(void) {
  for (int y = 0; y < map.height; ++y)
    for (int x = 0; x < map.width; ++x)
      draw_cell(x, y);
}

/**
 * @brief Draw things and the spawn
 *
 * @param none
 * @return none
 */
static void draw_things(void) {
  for (int i = 0; i < map.thing_count; ++i)
    DrawCircle(map.things[i].x * CELL + CELL / 2,
               map.things[i].y * CELL + CELL / 2 + TOP, 8.0f, ORANGE);
  if (map.has_spawn)
    DrawCircleLines((int)map.spawn.x * CELL + CELL / 2,
                    (int)map.spawn.y * CELL + CELL / 2 + TOP, 12.0f, RED);
}

/**
 * @brief Pixel position of a point in cells
 *
 * @param p point in cells
 * @return point on screen
 */
static Vector2 to_screen(Vector2 p) {
  return (Vector2){p.x * CELL, p.y * CELL + TOP};
}

/**
 * @brief Draw the linedefs
 *
 * @param none
 * @return none
 */
static void draw_lines(void) {
  for (int i = 0; i < map.line_count; ++i)
    DrawLineEx(to_screen(map.lines[i].a), to_screen(map.lines[i].b), 4.0f,
               YELLOW);
}

/**
 * @brief Draw the counters and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("%dx%d  defs %d  things %d  lines %d  spawn %s",
                      map.width, map.height, map.def_count - 1, map.thing_count,
                      map.line_count, map.has_spawn ? "yes" : "no"),
           10, 10, 16, DARKGRAY);
  DrawText("orange: thing   red ring: spawn   yellow: linedef   Esc quit", 10,
           30, 16, GRAY);
}

/**
 * @brief Draw the loaded map with its things and lines
 *
 * @param none
 * @return none
 */
static void draw_level(void) {
  draw_map();
  draw_things();
  draw_lines();
  draw_hud();
}

/**
 * @brief Say on screen why the map did not load
 *
 * @param none
 * @return none
 */
static void draw_failure(void) {
  DrawText(TextFormat("cannot load %s", MAP_PATH), 10, 10, 20, MAROON);
  DrawText(tiled_error_name(map.error), 10, 40, 20, MAROON);
}

/**
 * @brief Draw the level, or the reason there is none
 *
 * @param none
 * @return none
 */
static void draw_result(void) {
  if (map.error == TILED_OK)
    draw_level();
  else
    draw_failure();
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
  draw_result();
  EndDrawing();
}

/**
 * @brief Run the game loop until the window closes
 *
 * @param none
 * @return none
 */
static void loop(void) {
  while (!WindowShouldClose()) {
    draw();
  }
}

/**
 * @brief Read the map file, an unreadable file counts as empty text
 *
 * @param none
 * @return none
 */
static void load_map(void) {
  if (file_read(MAP_PATH, text, sizeof(text)) < 0)
    text[0] = '\0';
  if (!tiled_load(&map, text))
    TraceLog(LOG_ERROR, "%s: %s", MAP_PATH, tiled_error_name(map.error));
}

/**
 * @brief Open the window and load the map
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x61: Map Loader");
  load_map();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x61-map-loader
make run
```

The edge of the map is dark blue with `0-3` in every cell: floor 0, ceiling 3. The raised room inside is lighter, `1-3`. One cell reads `0-2`: back at floor 0, with a low ceiling and the imp inside, and the yellow linedef on its left side. The top line reads `8x6  defs 3  things 2  lines 1  spawn yes`. There are three objects in `things`, but `player_start` became the spawn.

You can also open `assets/sample.json` in Tiled. Hide the other layers with the eye icons to see one at a time.

## Line by line

### `name_is`

Reads an object's `name` string into a bounded buffer and compares it. Used for layers and properties alike.

### `first_of`, `next_of` and `named_child`

A JSON array is a chain: the array knows its first child, and each child knows the next. `first_of` and `next_of` follow the chain. `json_at(j, arr, i)` would work too, but it walks from the start every time, so reading 4096 numbers with it takes about 8 million steps instead of 4096.

`named_child` walks an array and returns the first child whose name matches, or `NULL`. It finds layers and properties alike, in any order.

### `number_of`

A JSON file may contain `1e999`, which is too large for a `double` and is read as infinity. Turning infinity into an `int` is undefined behavior: the C standard promises nothing about the result. So every number passes this gate. Anything outside plus or minus one billion becomes the fallback.

### `prop_num`

Find the property by name in an object's `properties` array, read its `value` as a number with a fallback. Missing properties fall back rather than failing the whole load.

### `size_ok`, `read_header` and `check_header`

Read the three numbers, then judge them: the version first, because nothing else means anything in an unknown format, then the size.

### `read_gid`

A GID needs all 32 bits, so the number is checked against 0 and 4,294,967,295 and converted to `uint32_t` before the flags are masked off. That avoids the double-to-int overflow from `0x1B`. A negative number is refused.

### `read_grid`

Walk the chain and the output array together. The loop stops at the end of either one, or at a bad number. The layer is good only when both ended at the same moment: `v == NULL && i == n`. A short layer leaves `i` too small, a long one leaves `v` pointing at the extra number, and a missing layer never starts.

### `grid_of` and `read_grids`

`GRID_NAMES` lists the four layer names and `grid_of` the matching arrays, so one loop reads all four.

### `add_def`

Property-driven definition: id, floor, ceiling with a default, and the tag. `defined[id]` remembers that this id really exists. `def_count` is the highest id plus one, which is not enough by itself: a map that defines only sector 3 has a `def_count` of 4, yet sectors 1 and 2 hold nothing.

### `each_object`

The three object layers differ only in what happens to one object. `each_object` does the walking and calls the function it was given: `add_def`, `add_thing` or `add_line`. A variable that holds a function, like `add` here, is a function pointer (`0x15`).

### `read_type`

Tries `type` first, then `name`. Tiled always writes a `type`, and writes `""` when the author left the box empty, so an empty type must count as missing.

### `position_of`

Pixel coordinates divided by tile size. `add_thing` rounds the result down with `floorf`. A cast to `int` would cut toward zero instead: `x = -10` with 64-pixel tiles is `-0.16`, which a cast turns into cell 0, inside the map. `floorf` gives cell -1, and the validator of `0x63` can see that the object is outside.

### `store_thing` and `handle_thing`

Copy the type name into owned storage (the slice would dangle), or set the spawn. When the list is full the object is counted in `dropped` and the walk goes on, so a `player_start` after 256 imps is still found.

### `line_point`, `read_line` and `add_line`

Add a polyline point to the object's position, for both ends, and store them with the `special` and the `tag`. An object without two points is not a line and counts as dropped.

### `tiled_defined` and `defs_ok`

Every nonzero cell must have its own definition - a referenced-but-undefined sector is a broken map, not a crash. `tiled_defined` is public, so games can ask before they index `defs`.

### `check_content`, `read_layers`, `read_map` and `tiled_load`

Each returns the first error it meets, so the reason travels up to `tiled_load`, which stores it. When the layers were never completed, the size is set back to 0: a loop over the cells of a refused map then runs zero times.

### The game

`load_map` treats a missing file as empty text, so there is one path for every failure. `shade` clamps a color channel to 0..255 before the cast. `draw_result` draws either the level or the reason there is none.

## Under the hood

- **Schema evolution.** Tiled adds fields; the loader reads only what it needs by name, so unknown fields are ignored - the chunk-skipping spirit of `0x1B`.
- **External tilesets and templates.** Real maps reference `.tsj` files and template objects; loading those means path handling and more JSON.
- **Infinite maps.** Tiled can store chunked data for infinite maps - a different `data` shape (`chunks` arrays) that the loader would need to branch on.
- **Layer order.** Object layers do not depend on order because we look them up by name; rendering does.
- **Validation strategy.** Fail fast on structural problems (bad JSON, wrong data size) and report which one, here with an enum and a text for it.
- **Property types.** Values can be strings, colors, or file paths, not only numbers - `prop_num` reads numbers and falls back otherwise.
- **Object types vs names.** Tiled's `type` field is the semantic one; `name` is the label.
- **Borrowed data.** The document's text must outlive every slice used; copying names and values at the boundary is the safe pattern.
- **The static document.** 1.1 MB of node pool is too much for a stack frame; a file-scope instance is the standard answer for single-threaded loading.
- **Beyond loading.** Geometry (`0x5B`) and entities (`0x31`) consume the loaded map - the data pipeline feeding the engine.

## Testing

`make test` runs `tests/tiledmap_test.c` against the real `tiledmap.c`:

- the good map loads with sizes, tile ids, heights and tag
- a missing or unknown `schema_version`, a missing layer and a short layer are refused
- a 65536 x 65536 map, an empty map and one of 4097 cells are refused
- a full 64 x 64 map with four layers loads, so the parser and the arrays agree on the limit
- flip flags are stripped, and negative or infinite GIDs are refused
- pixels become cells rounded down, also left of the map
- an empty type falls back to the name
- the player start is found after more things than fit
- a linedef keeps its ends, special and tag

The test builds its maps from a `spec_t`: a list of parts with one good default, `GOOD`. Each test copies it, breaks one part and checks the error. That way a test fails for the reason it names, and not because of another mistake in the same text.

The undefined-sector test is the important validation: its map uses sector 1 but defines only sector 3. Comparing with the highest id would let that through.

## Common mistakes

- **Storing borrowed JSON slices.** They dangle.
- **Forgetting the GID mask.** Huge sector ids.
- **Multiplying sizes from a file before checking them.** The product can overflow.
- **Checking only the highest sector id.** Gaps slip through.
- **Drawing after a failed load.**
- **Trusting `data` length.**
- **Not validating sector references.** Silent zeros or out-of-bounds reads later.
- **Assuming layer order.**
- **Ignoring the tile size when converting object pixels.**
- **A `json_t` on the stack.** Large frames.
- **Treating a missing property as fatal** when a default is fine.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The window shows one cell marked `0-2` with a yellow line on its left side.
- Change `"value": 1` of `schema_version` to 2 and run again: the window says `missing or unknown schema_version`. Change it back.
- Delete one number from the `walls` data: the window says `missing or bad tile layer`.
- You can explain why `w * h <= MAP_MAX` accepts a 65536 x 65536 map.
- `make test` prints no assertion message.

## Exercises

1. Load an external tileset file.
2. Support chunked infinite maps.
3. Report how many objects were dropped in the HUD.
4. Read string and color properties too.
5. Spawn entities from the things layer (`0x31`).
6. Build the 3D geometry from the loaded map (`0x5B`).
7. Color the cells by the `floors` layer instead of the height.
8. Write a map back out as JSON.

## Answers

1. Each entry of `tilesets` then holds `firstgid` and `source`. Read the `source` file with `file_read` and parse it with a second `json_t`. The path is relative to the map, so join it with the map's folder.
2. An infinite map has `chunks` instead of `data`. Each chunk has `x`, `y`, `width`, `height` and its own `data`. Find the smallest and largest corners first, then copy each number to `cells[(cy - miny) * width + (cx - minx)]`.
3. Add `map.dropped` to the `TextFormat` call in `draw_hud`. To see it change, add an object to `linedefs` without a `polyline`.
4. Write `prop_text` beside `prop_num`: same search, then `json_string` with a buffer. Tiled writes a color as text, `"#ffrrggbb"`: skip the `#` and read the rest with `strtoul(text, NULL, 16)`.
5. Loop over `map.things`, call `world_spawn` for each and set the position to the middle of its cell. Lesson `0x64` does this step by step.
6. Convert `defs` to the `sector_t` table of `0x5B` and call its span functions for every cell. Lesson `0x62` does it.
7. Use `map.floors[y * map.width + x]` as an index into a small color table, and draw index 0 as the default color.
8. Print the header, then the layers in a loop with `fprintf`. Write a comma before every number except the first. Load the result again and compare the two `tiled_map_t` field by field.

## What you learned

- Tiled maps are layered objects with typed custom properties.
- Layers are found by name, so order does not matter.
- Object pixel coordinates become cells by dividing by the tile size.
- Definitions are keyed by id properties, linking object layers to cell values.
- Validation - version, size, data length, defined sectors, a spawn - turns a file into engine data.
- Sizes from a file are checked by dividing, because multiplying can overflow.
- A failed load says why, and leaves nothing behind that could be drawn.
- Borrowed JSON slices must be copied before the document goes away.
- A large parser document belongs in static storage.

## Next

[Lesson 0x62 - Geometry from Map](chapter-0x62-geometry-from-map.md): turning the loaded sectors into walls and floors.
