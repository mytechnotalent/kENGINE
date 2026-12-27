# Lesson 0x1B - Tiled Basics

> **Before you start:** [Lesson 0x1A - Aseprite Basics](chapter-0x1A-aseprite-basics.md)
>
> **Goal:** learn the level editor and read its JSON export. Build a small JSON parser, then a Tiled map loader on top of it, and draw the map as a grid.
>
> **Files:** [`lessons/0x1B-tiled-basics/`](../lessons/0x1B-tiled-basics/)

Controls: `R` reloads the map, `Esc` exits.

By the end you will be able to explain what Tiled stores, how JSON is structured, how a tokenizer and a recursive parser cooperate, why Tiled GIDs need masking, and why a `double` must be converted to `uint32_t` before `int`.

## What you need

- Lesson `0x1A` finished
- Tiled (the editor; the lesson runs without it because the sample map is included)
- `clang-format` for the format check

## Tiled in one page

Tiled is a 2D level editor. A map is a grid of **tiles** organized in **layers**, plus **object layers** for things that are not grid cells: spawn points, doors, triggers, lights.

The vocabulary:

- **Map:** width, height, tile size, orientation.
- **Tileset:** an image sliced into tiles, each with a **GID** (global id).
- **Tile layer:** a grid of GIDs, one number per cell. `0` means empty.
- **Object layer:** free-floating rectangles, points and polygons with custom properties.
- **Properties:** named values attached to the map, a layer, an object or a tile.

The book's map schema, the same in every lesson, is:

- Tiled JSON, orthogonal, finite, 1 tile = 1 world unit.
- Tile layers: `sectors` (sector id per cell, 0 solid), `walls`, `floors`, `ceilings`.
- Object layers: `sector_defs` (floor/ceiling heights and textures), `things` (spawns), `linedefs` (later).

In Tiled you create a tileset from an Aseprite export, paint the `sectors` layer with tiles whose GIDs are the sector ids, add objects, and export with **File > Export As > JSON**.

The exported JSON contains, among much else:

```json
"layers": [
  {
    "name": "sectors",
    "type": "tilelayer",
    "width": 8, "height": 6,
    "data": [1, 1, 1, 1, 1, 1, 1, 1, 1, 2, ...]
  }
]
```

`data` is row-major: the first `width` numbers are row 0, and so on. That matches the screen's y-down coordinates.

One subtlety: Tiled stores the horizontal flip, vertical flip, diagonal flip and hex rotation in the top four bits of each GID. A tile id of 2 flipped horizontally becomes `0x80000002`. Always mask with `0x1FFFFFFF` before using the id. That mask has the top three bits clear and the other 29 set. The fourth flag, bit 28, is used only by hexagonal maps, so on our square maps it is always 0.

## JSON

**JSON** (JavaScript Object Notation) is a text format for structured data. It has exactly six kinds of value:

```
object  {"key": value, ...}     curly braces, string keys
array   [value, value, ...]     square brackets
string  "text"
number  42, -1.5, 2e10
true / false
null
```

The grammar is recursive - values contain values:

```
value  := object | array | string | number | true | false | null
object := '{' (pair (',' pair)*)? '}'
pair   := string ':' value
array  := '[' (value (',' value)*)? ']'
```

Whitespace between tokens is ignored.

That is the whole format. It is popular because it is simple, readable and every language can parse it.

## The JSON module

The parser has two stages, like the compiler in `0x04`:

1. **Tokenize** - turn characters into tokens: `{`, `}`, `[`, `]`, `:`, `,`, `"text"`, `42`, `true`, `false`, `null`.
2. **Parse** - walk the tokens with the grammar above and build a tree of nodes.

A token is:

```c
typedef struct {
  tok_kind_t kind; // Kind.
  double num;      // Number value.
  const char *str; // String bytes in the source.
  int len;         // String length.
} token_t;
```

The tokenizer moves a cursor through the text. Whitespace is skipped, a quote starts a string, a digit or minus starts a number, a letter starts `true`/`false`/`null`, and the punctuation maps through a table. Strings are stored as *slices*: a pointer into the source and a length, no copy, no escape decoding. A backslash still matters for finding the end. In `"a\"b"` the middle quote is part of the text, so `string_end` steps over a backslash and the character after it. The slice is the raw `a\"b`; turning it into `a"b` is an exercise.

The parser consumes tokens and fills a pool of nodes:

```c
typedef struct {
  json_type_t type; // Kind.
  int first;        // First child, -1 when none.
  int next;         // Next sibling, -1 when none.
  double num;       // Number, or 1/0 for booleans.
  const char *str;  // String bytes in the source.
  int len;          // String length.
  const char *key;  // Member key bytes, NULL outside objects.
  int key_len;      // Member key length.
} json_node_t;
```

Children are a linked list through `next`; a container holds only `first`. Object members also carry their key slice on the value node. Nothing is allocated: the pool is a fixed array, and the source text must outlive the document.

The parsing functions mirror the grammar:

```c
static bool parse_value(parser_t *ps, int *out) {
  const token_t *t = take(ps);
  if (t->kind == TOK_LBRACE || t->kind == TOK_LBRACKET)
    return parse_container(ps, t, out);
  if (t->kind >= TOK_STRING && t->kind <= TOK_NULL)
    return parse_prim(ps, out, t);
  return false;
}
```

That is **recursive descent**: one function per grammar rule, calling each other. `parse_container` calls `parse_object` or `parse_array`, which call `parse_value` again for what is inside.

Every level of nesting uses a little of the program's stack. A hostile file made of a hundred thousand `[` characters would use all of it and crash the game, so `parse_container` counts how many containers are open and gives up at 64 (`JSON_DEPTH`). A Tiled map stays far below that. The key detail is the separator rule. A comma belongs *before* the next element, not after the previous one:

```c
static bool parse_item(parser_t *ps, int parent, int *last) {
  if (*last >= 0 && !accept(ps, TOK_COMMA))
    return false;
  int value;
  if (!parse_value(ps, &value))
    return false;
  return link_child(ps, parent, value, last);
}
```

With the comma checked at the start of the next element, `[1,]` fails (a comma is consumed, then `]` is not a value), and `[1 2]` fails (no comma). An earlier version checked the comma *after* an element, and both trailing commas and missing commas slipped through - the tests caught it.

The public interface is small:

- `json_parse(&doc, text)` - parse a whole document, rejecting trailing garbage.
- `json_root(&doc)` - the root node, or `NULL` after a failed parse.
- `json_get(&doc, obj, "key")` - a member by key.
- `json_at(&doc, arr, i)` - an array element by index.
- `json_child_count`, `json_number`, `json_string`.

All of them accept `NULL` as a node and answer "nothing". So `json_get(&doc, json_get(&doc, root, "a"), "b")` is safe even when `"a"` is missing.

## The map loader

`map_load_text` parses the JSON, reads `width` and `height`, validates them, then walks the `layers` array looking for the layer named `sectors`:

- width and height must be whole numbers from 1 up, and their product must fit `MAP_MAX`.
- the layer's `data` array must have exactly `width * height` entries.
- each GID is masked to strip Tiled's flip bits.

```c
double v = json_number(json_at(&doc, data, i), 0);
if (!(v >= 0 && v <= UINT32_MAX))
  return 0;
return (int)((uint32_t)v & GID_MASK);
```

Why the intermediate `uint32_t`? A flipped GID is larger than `INT_MAX`. Converting a `double` that does not fit into an `int` is undefined behavior; converting it to `uint32_t` is defined as long as it fits in 32 bits, which the `if` checks, and the mask then makes it small. For the flipped tile 2: 2147483650 is `0x80000002`, the mask leaves `0x00000002`, and the result is 2. A number that cannot be a GID, such as -5, becomes the empty tile 0.

## New words

| Word | Meaning |
| --- | --- |
| Tiled | the 2D level editor |
| tileset | an image sliced into tiles with ids |
| GID | global tile id, with flip flags in high bits |
| tile layer | a grid of GIDs |
| object layer | free shapes with properties |
| JSON | text format for objects, arrays and scalars |
| token | one lexical unit: brace, string, number |
| tokenizer | turns text into tokens |
| parser | turns tokens into a tree using a grammar |
| recursive descent | one function per grammar rule |
| node pool | a fixed array of tree nodes |
| slice | pointer plus length into existing text |
| double | 64-bit float used for every JSON number |
| mask | bitwise AND keeping chosen bits |

## The code

```
src/
  main.c      <- entry point
  game.c      <- draws the map grid
  game.h
  json.c      <- tokenizer and parser
  json.h
  map.c       <- Tiled map loader
  map.h
  textfile.c  <- file reading, reused from 0x12
  textfile.h
tests/
  json_test.c <- scalars, strings, arrays, objects, malformed
  map_test.c  <- size, tiles, flip mask, bad maps, 64x64 file
assets/
  sample.json <- an 8x6 Tiled map
```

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
// src/json.h
#ifndef JSON_H
#define JSON_H

#include <stdbool.h>

// Maximum nodes in one document.
#define JSON_MAX 20480

/**
 * @brief Kinds of JSON value
 */
typedef enum {
  JSON_NULL, // null
  JSON_BOOL, // true or false
  JSON_NUM,  // number
  JSON_STR,  // string
  JSON_ARR,  // array
  JSON_OBJ,  // object
} json_type_t;

/**
 * @brief One parsed value
 */
typedef struct {
  json_type_t type; // Kind.
  int first;        // First child, -1 when none.
  int next;         // Next sibling, -1 when none.
  double num;       // Number, or 1/0 for booleans.
  const char *str;  // String bytes in the source.
  int len;          // String length.
  const char *key;  // Member key bytes, NULL outside objects.
  int key_len;      // Member key length.
} json_node_t;

/**
 * @brief A parsed document, borrowing the source text
 */
typedef struct {
  json_node_t nodes[JSON_MAX]; // Node pool.
  int count;                   // Nodes used.
  int root;                    // Root node index.
  const char *text;            // Source text.
  bool ok;                     // False after any error.
} json_t;

/**
 * @brief Parse a whole document
 *
 * Strings are stored as slices of the source; escape sequences are not
 * decoded.
 *
 * @param j document
 * @param text source text, must outlive the document
 * @return true on success
 */
bool json_parse(json_t *j, const char *text);

/**
 * @brief Root value
 *
 * @param j document
 * @return root, or NULL after a failed parse
 */
const json_node_t *json_root(const json_t *j);

/**
 * @brief Member of an object by key
 *
 * @param j document
 * @param obj object node, NULL finds nothing
 * @param key member name
 * @return member value, or NULL
 */
const json_node_t *json_get(const json_t *j, const json_node_t *obj,
                            const char *key);

/**
 * @brief Element of an array by index
 *
 * @param j document
 * @param arr array node, NULL has no elements
 * @param i index
 * @return element, or NULL when out of range
 */
const json_node_t *json_at(const json_t *j, const json_node_t *arr, int i);

/**
 * @brief Number of children of an array or object
 *
 * @param j document
 * @param v array or object, NULL counts as empty
 * @return child count
 */
int json_child_count(const json_t *j, const json_node_t *v);

/**
 * @brief Number value with a fallback
 *
 * @param v node
 * @param fallback value when v is not a number
 * @return number
 */
double json_number(const json_node_t *v, double fallback);

/**
 * @brief Copy a string value into a buffer
 *
 * @param v node
 * @param buf destination
 * @param cap buffer capacity
 * @return buf, or NULL when v is not a string or does not fit
 */
const char *json_string(const json_node_t *v, char *buf, int cap);

#endif // JSON_H
```

The full `json.c` is in the lesson source; the excerpts above are its core.

```c
// src/map.h
#ifndef MAP_H
#define MAP_H

#include <stdbool.h>

// Maximum tiles in one map.
#define MAP_MAX 4096

/**
 * @brief A loaded tile grid
 */
typedef struct {
  int width;          // Width in tiles.
  int height;         // Height in tiles.
  int count;          // Tiles stored.
  int tiles[MAP_MAX]; // Sector ids, row-major.
} map_t;

/**
 * @brief Load a Tiled JSON map from text
 *
 * @param m receives the map, untouched on failure
 * @param text JSON text
 * @return true on success
 */
bool map_load_text(map_t *m, const char *text);

/**
 * @brief Load a Tiled JSON map from a file
 *
 * @param m receives the map, untouched on failure
 * @param path file path
 * @return true on success
 */
bool map_load_file(map_t *m, const char *path);

/**
 * @brief Tile at a grid position
 *
 * @param m map
 * @param x column
 * @param y row
 * @return sector id, 0 outside the map
 */
int map_tile(const map_t *m, int x, int y);

#endif // MAP_H
```

```c
// src/map.c
#include "map.h"
#include "json.h"
#include "textfile.h"
#include <math.h>
#include <stdint.h>
#include <string.h>

// Maximum JSON size in bytes, terminator included.
#define MAP_TEXT 262144
// Tiled's GID flag bits (flip and rotate).
#define GID_MASK 0x1FFFFFFFu

// Text of the file being read. doc keeps slices into it.
static char text_buf[MAP_TEXT];
// Document of the map being read.
static json_t doc;
// Map being built, copied to the caller once it is complete.
static map_t next;

/**
 * @brief Read one side of the map
 *
 * @param root root node
 * @param key member name
 * @return whole number from 1 to MAP_MAX, or 0 for anything else
 */
static int read_side(const json_node_t *root, const char *key) {
  double v = json_number(json_get(&doc, root, key), 0);
  return v >= 1 && v <= MAP_MAX && v == floor(v) ? (int)v : 0;
}

/**
 * @brief Read width and height from the root object
 *
 * @param m map
 * @param root root node
 * @return true when the size is usable
 */
static bool read_size(map_t *m, const json_node_t *root) {
  m->width = read_side(root, "width");
  m->height = read_side(root, "height");
  m->count = 0;
  return m->width > 0 && m->height > 0 && m->width <= MAP_MAX / m->height;
}

/**
 * @brief Tile id at an index, masked
 *
 * @param data array node
 * @param i index
 * @return tile id, 0 for a number that is not a GID
 */
static int tile_at(const json_node_t *data, int i) {
  double v = json_number(json_at(&doc, data, i), 0);
  if (!(v >= 0 && v <= UINT32_MAX))
    return 0;
  return (int)((uint32_t)v & GID_MASK);
}

/**
 * @brief Copy one layer's data into the grid
 *
 * @param m map
 * @param data array node
 * @return true when there is exactly one number per cell
 */
static bool copy_tiles(map_t *m, const json_node_t *data) {
  int n = json_child_count(&doc, data);
  if (n != m->width * m->height)
    return false;
  for (int i = 0; i < n; ++i)
    m->tiles[i] = tile_at(data, i);
  return m->count = n, true;
}

/**
 * @brief Whether a layer is named sectors
 *
 * @param layer layer object
 * @return true when it is the sectors layer
 */
static bool is_sectors(const json_node_t *layer) {
  char name[32];
  if (json_string(json_get(&doc, layer, "name"), name, sizeof(name)) == NULL)
    return false;
  return strcmp(name, "sectors") == 0;
}

/**
 * @brief Read one layer when it is the sectors layer
 *
 * @param m map
 * @param layer layer object
 * @return true when the sectors layer was copied
 */
static bool read_layer(map_t *m, const json_node_t *layer) {
  if (!is_sectors(layer))
    return false;
  const json_node_t *data = json_get(&doc, layer, "data");
  return data && copy_tiles(m, data);
}

/**
 * @brief Find and read the sectors layer
 *
 * @param m map
 * @param root root node
 * @return true when the layer was found
 */
static bool read_layers(map_t *m, const json_node_t *root) {
  const json_node_t *layers = json_get(&doc, root, "layers");
  for (int i = 0; layers && i < json_child_count(&doc, layers); ++i)
    if (read_layer(m, json_at(&doc, layers, i)))
      return true;
  return false;
}

bool map_load_text(map_t *m, const char *text) {
  const json_node_t *root = json_parse(&doc, text) ? json_root(&doc) : NULL;
  if (!read_size(&next, root) || !read_layers(&next, root))
    return false;
  *m = next;
  return true;
}

bool map_load_file(map_t *m, const char *path) {
  if (file_read(path, text_buf, sizeof(text_buf)) < 0)
    return false;
  return map_load_text(m, text_buf);
}

int map_tile(const map_t *m, int x, int y) {
  if (x < 0 || y < 0 || x >= m->width || y >= m->height)
    return 0;
  return m->tiles[y * m->width + x];
}
```

```c
// src/game.c
#include "game.h"
#include "map.h"
#include "raylib.h"

// Map file, relative to the lesson folder.
#define MAP_PATH "assets/sample.json"

// Loaded map.
static map_t map;
// Whether the last load failed.
static bool failed;

/**
 * @brief Load the map file, keeping the current map when it is broken
 *
 * @param none
 * @return none
 */
static void load(void) { failed = !map_load_file(&map, MAP_PATH); }

/**
 * @brief Color for one sector id
 *
 * @param id sector id
 * @return fill color
 */
static Color tile_color(int id) {
  if (id == 0)
    return (Color){235, 235, 235, 255};
  Color c = (Color){70, 130, 190, 255};
  return Fade(c, 0.4f + 0.6f * (float)(id % 4) / 3.0f);
}

/**
 * @brief Draw one grid cell
 *
 * @param x column
 * @param y row
 * @param cell cell size in pixels
 * @param id sector id
 * @return none
 */
static void draw_cell(int x, int y, int cell, int id) {
  Rectangle r = {(float)(x * cell), 60.0f + (float)(y * cell), (float)cell,
                 (float)cell};
  DrawRectangleRec(r, tile_color(id));
  DrawRectangleLinesEx(r, 1.0f, Fade(LIGHTGRAY, 0.6f));
}

/**
 * @brief Draw every cell of the map
 *
 * @param none
 * @return none
 */
static void draw_grid(void) {
  int cw = SCREEN_W / map.width;
  int ch = (SCREEN_H - 60) / map.height;
  int cell = cw < ch ? cw : ch;
  for (int y = 0; y < map.height; ++y)
    for (int x = 0; x < map.width; ++x)
      draw_cell(x, y, cell, map_tile(&map, x, y));
}

/**
 * @brief Draw the map or an error message
 *
 * @param none
 * @return none
 */
static void draw_content(void) {
  if (map.width <= 0) {
    DrawText("cannot load map", 10, 70, 20, RED);
    return;
  }
  draw_grid();
}

/**
 * @brief Draw the map statistics and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(
      TextFormat("map: %dx%d   tiles: %d", map.width, map.height, map.count),
      10, 10, 16, DARKGRAY);
  DrawText("R: reload   Esc: quit", 10, 30, 16, GRAY);
  if (failed)
    DrawText("load failed, check " MAP_PATH, 400, 10, 16, RED);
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
  draw_content();
  draw_hud();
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
    if (IsKeyPressed(KEY_R))
      load();
    draw();
  }
}

/**
 * @brief Load the map and set the frame cap
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  load();
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x1B: Tiled");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x1B-tiled-basics
make run
```

## Line by line

### `json_t` and the node pool

The document owns a fixed array of nodes, a count, the root index and the borrowed text. Parsing never calls `malloc`; running out of nodes is a parse error. `ok` records failure without exceptions.

### `json_get`

Walks the member list with the `next` index and compares key slices by length and bytes:

```c
if ((size_t)j->nodes[i].key_len == n && j->nodes[i].key &&
    memcmp(j->nodes[i].key, key, n) == 0)
  return &j->nodes[i];
```

`memcmp` because the key is a slice, not a terminated string.

### `json_at`

Starts at `first` and follows `next` `i` times. O(i), which is fine for map layers with a handful of entries.

### `read_side` and `read_size`

```c
double v = json_number(json_get(&doc, root, key), 0);
return v >= 1 && v <= MAP_MAX && v == floor(v) ? (int)v : 0;
```

The range is checked while the number is still a `double`, because converting 1e300 to `int` is undefined behavior. `floor` rounds down, so `v == floor(v)` is true only for whole numbers: 1.5 becomes 0 and the map is refused.

`read_size` then asks `m->width <= MAP_MAX / m->height` instead of `m->width * m->height <= MAP_MAX`. A division cannot overflow. In general a product can: 65536 times 65536 is 2^32, which does not fit in an `int`.

### `copy_tiles`

Walks the `data` array, converts each number through `uint32_t`, masks Tiled's flags, and stores it. Before copying anything it compares the number of entries with `width * height`, so neither a short nor a long array gets in.

### `read_layer`

Checks the layer's `name`, skips anything that is not `sectors`, and requires a `data` array of the right length. Other layers are ignored for now; object layers come later.

### `read_layers`

Iterates the `layers` array and returns on the first matching layer. The `layers &&` in the condition handles a missing member.

### `map_load_text`

```c
if (!read_size(&next, root) || !read_layers(&next, root))
  return false;
*m = next;
return true;
```

Parse, size, layers - three stages, each failing with `false`. They fill `next`, a map that belongs to this file. Only a complete map is copied to `*m`. Suppose you play an 8x6 map, break the JSON while editing, and press `R`: the load fails, the old map stays on screen, and the game prints a message. It is the same parse-then-commit idea as the palette in `0x1A`.

### `map_tile`

Bounds-checked, row-major: `y * width + x`. Outside the map is sector 0.

### `draw_grid`

Cell size is the smaller of the width and height fits, so the map always fits the window. `draw_cell` paints the rectangle and an outline.

## Under the hood

- **Tiled GIDs.** The low 29 bits are the tile id; bits 31-29 are H-flip, V-flip and D-flip (and bit 28 rotates hex maps). Masking keeps the id.
- **Numbers as doubles.** JSON has one number type. A double holds integers exactly up to 2^53, far beyond any tile count, but a GID with flags is above `INT_MAX` - hence the `uint32_t` step.
- **Node size.** `json_node_t` is about 56 bytes with padding; 20,480 nodes (`JSON_MAX`) are 1.1 MB in `__bss`. The token array is 40,960 entries of 32 bytes, another 1.3 MB. That is cheap for a desktop game, and it keeps parsing allocation-free. The numbers follow from the maps: a full 64x64 layer is 4096 numbers and 4096 commas, and a map has several layers.
- **Single-threaded token scratch.** The token array is a file-scope static, so two parses at the same time would collide. Documented and acceptable; a thread-safe version would put it in the document or on the stack.
- **String slices.** No copies, no escapes decoded. The document borrows the source text, so the text must live at least as long as the document. In `map.c` both are `static`: `text_buf` holds the file and `doc` holds slices into it. If the buffer were a local array in `map_load_file`, it would be gone when the function returned, and every slice in the static `doc` would point at memory that now belongs to something else. The buffer is 256 KB, which is also too much for comfort on the stack.

- **Map units.** One tile is one world unit. Tiled's tile size in pixels (64x64 in the sample) is editor-only; the game treats a cell as a unit.
- **Object layers.** Objects carry `x`, `y`, `width`, `height` in pixels and custom `properties`. Converting to grid coordinates means dividing by the tile size. Later.
- **Layer order.** Layers draw bottom to top in the array order. Our schema names layers so order does not matter for loading, only for rendering.
- **Tiled's own saves.** `.tmx` is XML, `.tmj` is JSON. We locked JSON; the editor's "Export As JSON" writes the same structure.

## Testing

`make test` runs two suites:

`json_test`:
- a bare number is the root
- a string is copied out
- array elements by index, out of range is NULL
- object members by key, nested arrays included
- malformed input is rejected: unclosed object, `[1,]`, trailing garbage, unterminated string, empty
- escaped quotes do not end a string, and `0x10` and `-nan` are not JSON numbers
- missing nodes are safe to ask about, and nesting stops at 64 levels

`map_test`:
- a valid map loads with its size and count
- tiles are row-major and a flipped GID `0x80000002` becomes 2
- oversized maps, maps with no layers, and non-JSON are rejected
- a sectors layer shorter or longer than width times height is rejected
- sides that are huge, negative, fractional or text are rejected
- numbers that cannot be a GID become empty tiles
- a failed load leaves the old map as it was
- a full 64x64 map loads from a file

The malformed cases found two real parser bugs while this lesson was built: `[1,]` was accepted because the comma was checked after an element, and the same hole existed for objects.

## Common mistakes

- **Forgetting to mask GIDs.** A flipped tile becomes a giant number.
- **Casting a big double straight to `int`.** Undefined behavior above `INT_MAX`; go through `uint32_t`.
- **Trusting width and height.** Validate against your capacity before indexing.
- **Assuming `data` has the right count.** Compare with `width * height`.
- **Keeping slices after the text dies.** The document borrows; the text must outlive it.
- **Assuming layer order.** Look layers up by name.
- **Treating object coordinates as tiles.** They are pixels; divide by tile size.
- **Expecting escaped strings to decode.** This parser slices them raw.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The map is drawn as a colored grid.
- Put a typing error in `assets/sample.json`, press `R`, and you see the failure message while the old map stays.
- `make test` runs the JSON and the map tests without an assertion message.

## Exercises

1. Decode escape sequences (`\"`, `\\`, `\n`, `\uXXXX`) in strings.
2. Parse the `things` object layer into an array of spawns with properties.
3. Read `sector_defs` for floor and ceiling heights.
4. Make `json_t` own a copy of its text, so the caller may reuse the buffer right after `json_parse`. What does that cost in memory?
5. Write a JSON writer and round-trip the sample map.
6. Report parse errors with a byte offset and context.
7. Support Tiled's "infinite" maps with chunked tile data.
8. Build 3D geometry from the sectors layer in a later lesson.

## Answers

1. The tokenizer already steps over escapes. Decode when copying: `\n` is one byte, and `\uXXXX` is a codepoint that becomes 1 to 3 bytes of UTF-8, or 4 for a surrogate pair.
2. An object layer has an `objects` array. Read `name`, `x`, `y` and the `properties` array, and divide the pixel position by the tile size.
3. It is an array too: read each entry into a struct and check that every sector id in the map has one.
4. Copy the text with `strlen + 1` bytes and point `text` to the copy. Memory use grows by the file size, and you need a `json_free`.
5. Walk the tree recursively and print each kind. Compare the parsed values, not the texts, because spaces may differ.
6. Store the position of the first error in `json_t`. Count the newlines before it to get a line number.
7. Such a layer has `chunks`, each with `x`, `y`, `width`, `height` and `data`. Positions can be negative, so find the smallest first.
8. Give every cell a floor and a ceiling, and add a wall where two neighbors have different heights. Lessons `0x61` and `0x62` do this.

## What you learned

- Tiled stores maps as layered grids of GIDs plus objects and properties, exported as JSON.
- JSON is six value kinds with a small recursive grammar.
- A tokenizer and a recursive-descent parser turn text into a node tree, and the separator placement decides whether trailing commas are accepted.
- A fixed node pool parses without allocation, and strings can be slices of the source.
- Tiled GIDs carry flip flags in high bits and must be masked.
- A double above `INT_MAX` goes through `uint32_t` before `int`.
- Borrowed text must outlive the document that slices it.

## Next

[Lesson 0x1C - LMMS Basics](chapter-0x1C-lmms-basics.md): making sound effects
with a synth and exporting them as OGG.
