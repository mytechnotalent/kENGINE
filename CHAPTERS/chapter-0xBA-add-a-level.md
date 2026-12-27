# Lesson 0xBA - Add a Level

> **Before you start:** [Lesson 0xB9 - Add an Enemy](chapter-0xB9-add-an-enemy.md)
>
> **Goal:** add a new kind of content, the level, and check that each level row has a map file that keeps its promise.
>
> **Files:** [`lessons/0xBA-add-a-level/`](../lessons/0xBA-add-a-level/)

Controls: `R` reads the files again, `Esc` quits.

By the end you will be able to add a kind to the content table in two places, find the map file of a level by its name, and explain why two files that belong together must be compared.

## What you need

- Lesson `0xB9` (add an enemy) finished
- Lesson `0xAA` (map schema): the same check reads the maps here
- `clang-format` for the format check

## A new kind

Until now there were items, enemies and weapons. A game also has levels:

```text
level dungeon 3
level ruins 4
level boss 2
```

The value is the number of rooms. Two places must learn the new word: the `enum` in `content.h` and the list of names in `content.c`. The loader needs *no* change, because it asks `content_kind_name` for every kind it knows. In an older version of this lesson the loader had its own list of names. Copies of it that nobody updated then dropped every level row without a word. One list, one truth.

## The row and the map

A weapon is complete with one number. A level is not: its walls and rooms are in a map file. The rule is

```text
level dungeon 3   ->   assets/maps/dungeon.json   ->   3 sectors
```

Two files now describe one thing, like a shopping list and a shopping bag. They can disagree: a map is missing, a name is misspelled, or somebody added a room to the map and forgot the row. So we compare them:

1. Is there a file with this name, and is it JSON?
2. Does it follow the schema of Lesson `0xAA`?
3. Does it have as many sectors as the row says?

The three maps in `assets/maps/` were written by a small script in the format Tiled exports. They have 10x8, 12x9 and 12x8 tiles.

## New words

| Word | Meaning |
| --- | --- |
| level def | a typed level definition |
| room count | how many rooms a level has |
| extend | add a new case to existing code |
| kind | the category of a content row |
| convert | turn generic data into a typed value |
| pipeline | load, validate, convert |
| workflow | the steps to add content |
| cross-check | compare two sources that should say the same |
| sector | a room with one floor and one ceiling height |

## The code

```text
src/
  main.c          <- entry point
  game.h          <- window size and game_run
  content_load.h  <- Read content rows from text and files
  content_load.c  <- Read content rows from text and files
  content.h       <- A table of named game content
  content.c       <- A table of named game content
  json.h          <- Header for the small JSON parser
  json.c          <- The small JSON parser
  level_def.h     <- Turn content rows into level definitions
  level_def.c     <- Turn content rows into level definitions
  level_map.h     <- Match a level row with its map file
  level_map.c     <- Match a level row with its map file
  schema_read.h   <- Fill a schema description from a Tiled JSON file
  schema_read.c   <- Fill a schema description from a Tiled JSON file
  schema.h        <- The rules a kENGINE Tiled map must follow
  schema.c        <- The rules a kENGINE Tiled map must follow
  textfile.h      <- Header for bounded file and string helpers
  textfile.c      <- Bounded file and string helpers
  validate.h      <- Header for content validation
  validate.c      <- Content validation
  game.c          <- the demo window
assets/content.txt
assets/maps/boss.json
assets/maps/dungeon.json
assets/maps/ruins.json
tests/level_def_test.c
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
// src/content_load.h
#ifndef CONTENT_LOAD_H
#define CONTENT_LOAD_H

#include "content.h"
#include <stdbool.h>

// Longest line accepted, terminator included.
#define CONTENT_LINE 128
// Largest content file, terminator included.
#define CONTENT_FILE_MAX 8192

/**
 * @brief What happened while loading
 */
typedef struct {
  int rows;      // Rows added.
  int bad;       // Lines rejected.
  int first_bad; // First rejected line number, 0 when none.
} load_report_t;

/**
 * @brief Load content rows from text and report every rejected line
 *
 * @param t table, rows are appended
 * @param text source text, may be NULL
 * @return counts and the first bad line
 */
load_report_t content_load_report(content_table_t *t, const char *text);

/**
 * @brief Load content rows from text
 *
 * @param t table, rows are appended
 * @param text source text, may be NULL
 * @return number of rows loaded
 */
int content_load_text(content_table_t *t, const char *text);

/**
 * @brief Read a whole text file, refusing one that does not fit
 *
 * @param path file path
 * @param buf destination
 * @param cap buffer capacity
 * @return true when the whole file was read
 */
bool content_read_file(const char *path, char *buf, int cap);

/**
 * @brief Replace a table with the rows of a file
 *
 * @param t table, emptied first
 * @param path file path
 * @param r receives the report
 * @return true when the file was read, has rows and has no bad line
 */
bool content_load_file(content_table_t *t, const char *path, load_report_t *r);

#endif // CONTENT_LOAD_H
```

```c
// src/content_load.c
#include "content_load.h"
#include "textfile.h"
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Turn a word into a kind
 *
 * @param text word from the file
 * @param out receives the kind
 * @return true when the word names a kind
 */
static bool parse_kind(const char *text, content_kind_t *out) {
  for (int i = 0; i < CONTENT_KINDS; ++i)
    if (strcmp(text, content_kind_name((content_kind_t)i)) == 0) {
      *out = (content_kind_t)i;
      return true;
    }
  return false;
}

/**
 * @brief Turn a word into a whole number from 0 to INT_MAX
 *
 * @param text word from the file
 * @param out receives the number
 * @return true when every character was used
 */
static bool parse_value(const char *text, int *out) {
  char *end = NULL;
  errno = 0;
  long v = strtol(text, &end, 10);
  if (end == text || *end != '\0' || errno == ERANGE || v < 0 || v > INT_MAX)
    return false;
  return *out = (int)v, true;
}

/**
 * @brief Check the kind and value words, then store the row
 *
 * @param t table
 * @param kind first word
 * @param name second word
 * @param num third word
 * @return true when a row was added
 */
static bool store_words(content_table_t *t, const char *kind, const char *name,
                        const char *num) {
  int value = 0;
  content_kind_t k = CONTENT_ITEM;
  if (!parse_kind(kind, &k) || !parse_value(num, &value))
    return false;
  return content_add(t, name, k, value);
}

/**
 * @brief Parse one line of exactly three words
 *
 * @param t table
 * @param line one line
 * @return true when a row was added
 */
static bool parse_line(content_table_t *t, const char *line) {
  char kind[CONTENT_TEXT], name[CONTENT_TEXT], num[CONTENT_TEXT], more[2];
  int words = sscanf(line, "%31s %31s %31s %1s", kind, name, num, more);
  return words == 3 && store_words(t, kind, name, num);
}

/**
 * @brief Copy one line and find the next
 *
 * @param p start of the line
 * @param line destination of CONTENT_LINE bytes
 * @return start of the next line, or the final terminator
 */
static const char *copy_line(const char *p, char *line) {
  size_t n = strcspn(p, "\n");
  bool fits = n < CONTENT_LINE;
  snprintf(line, CONTENT_LINE, "%.*s", fits ? (int)n : 1, fits ? p : "?");
  return p[n] == '\n' ? p + n + 1 : p + n;
}

/**
 * @brief Whether a line is blank or a comment
 *
 * @param line one line
 * @return true when there is nothing to load
 */
static bool skip_line(const char *line) {
  char c = line[strspn(line, " \t\r")];
  return c == '\0' || c == '#';
}

/**
 * @brief Remember a rejected line
 *
 * @param r report to update
 * @param number line number from 1
 * @return none
 */
static void note_bad(load_report_t *r, int number) {
  if (r->bad++ == 0)
    r->first_bad = number;
}

/**
 * @brief Parse one line and count the result
 *
 * @param t table
 * @param line one line
 * @param number line number from 1
 * @param r report to update
 * @return none
 */
static void count_line(content_table_t *t, const char *line, int number,
                       load_report_t *r) {
  if (!skip_line(line) && !parse_line(t, line))
    note_bad(r, number);
  else if (!skip_line(line))
    r->rows++;
}

load_report_t content_load_report(content_table_t *t, const char *text) {
  load_report_t r = {0, 0, 0};
  char line[CONTENT_LINE];
  const char *p = text != NULL ? text : "";
  for (int number = 1; *p != '\0'; ++number)
    p = copy_line(p, line), count_line(t, line, number, &r);
  return r;
}

int content_load_text(content_table_t *t, const char *text) {
  return content_load_report(t, text).rows;
}

bool content_read_file(const char *path, char *buf, int cap) {
  int n = file_read(path, buf, cap);
  return n >= 0 && n < cap - 1;
}

bool content_load_file(content_table_t *t, const char *path, load_report_t *r) {
  char text[CONTENT_FILE_MAX];
  content_init(t), *r = (load_report_t){0, 0, 0};
  if (!content_read_file(path, text, sizeof(text)))
    return false;
  *r = content_load_report(t, text);
  return r->bad == 0 && r->rows > 0;
}
```

```c
// src/content.h
#ifndef CONTENT_H
#define CONTENT_H

#include <stdbool.h>

// Maximum entries.
#define CONTENT_MAX 16
// Maximum text length.
#define CONTENT_TEXT 32

/**
 * @brief Content kinds, in the same order as the names in content.c
 */
typedef enum {
  CONTENT_ITEM,   // Pickup item.
  CONTENT_ENEMY,  // Enemy type.
  CONTENT_WEAPON, // Weapon type.
  CONTENT_LEVEL,  // Level definition.
  CONTENT_KINDS,  // Number of kinds.
} content_kind_t;

/**
 * @brief One content entry
 */
typedef struct {
  char name[CONTENT_TEXT]; // Entry name.
  content_kind_t kind;     // Kind.
  int value;               // Main value.
} content_entry_t;

/**
 * @brief A content table
 */
typedef struct {
  content_entry_t entries[CONTENT_MAX]; // Entries.
  int count;                            // Number used.
} content_table_t;

/**
 * @brief Start an empty table
 *
 * @param t table
 * @return none
 */
void content_init(content_table_t *t);

/**
 * @brief Add an entry
 *
 * @param t table
 * @param name name, shorter than CONTENT_TEXT
 * @param kind kind
 * @param value value, zero or more
 * @return true when added
 */
bool content_add(content_table_t *t, const char *name, content_kind_t kind,
                 int value);

/**
 * @brief Find an entry by name
 *
 * @param t table
 * @param name name
 * @return index, or -1 when missing
 */
int content_find(const content_table_t *t, const char *name);

/**
 * @brief Get an entry
 *
 * @param t table
 * @param index index
 * @return pointer, or NULL when out of range
 */
const content_entry_t *content_get(const content_table_t *t, int index);

/**
 * @brief Count entries of a kind
 *
 * @param t table
 * @param kind kind
 * @return count
 */
int content_count_kind(const content_table_t *t, content_kind_t kind);

/**
 * @brief Name for a kind
 *
 * @param kind kind
 * @return name, or "unknown" when out of range
 */
const char *content_kind_name(content_kind_t kind);

#endif // CONTENT_H
```

```c
// src/content.c
#include "content.h"
#include <stdio.h>
#include <string.h>

// Kind names, indexed by content_kind_t.
static const char *const kind_names[CONTENT_KINDS] = {"item", "enemy", "weapon",
                                                      "level"};

void content_init(content_table_t *t) { t->count = 0; }

/**
 * @brief Whether an entry is valid
 *
 * @param t table
 * @param name name
 * @param value value
 * @return true when it can be stored
 */
static bool valid_entry(const content_table_t *t, const char *name, int value) {
  if (name == NULL || name[0] == '\0' || strlen(name) >= CONTENT_TEXT)
    return false;
  return t->count < CONTENT_MAX && value >= 0;
}

/**
 * @brief Write one entry into the next free slot
 *
 * @param t table with room
 * @param name checked name
 * @param kind kind
 * @param value value
 * @return none
 */
static void store_entry(content_table_t *t, const char *name,
                        content_kind_t kind, int value) {
  content_entry_t *e = &t->entries[t->count++];
  snprintf(e->name, CONTENT_TEXT, "%s", name);
  e->kind = kind;
  e->value = value;
}

bool content_add(content_table_t *t, const char *name, content_kind_t kind,
                 int value) {
  if (!valid_entry(t, name, value))
    return false;
  store_entry(t, name, kind, value);
  return true;
}

int content_find(const content_table_t *t, const char *name) {
  if (name == NULL)
    return -1;
  for (int i = 0; i < t->count; ++i)
    if (strcmp(t->entries[i].name, name) == 0)
      return i;
  return -1;
}

const content_entry_t *content_get(const content_table_t *t, int index) {
  if (index < 0 || index >= t->count)
    return NULL;
  return &t->entries[index];
}

int content_count_kind(const content_table_t *t, content_kind_t kind) {
  int n = 0;
  for (int i = 0; i < t->count; ++i)
    if (t->entries[i].kind == kind)
      n++;
  return n;
}

const char *content_kind_name(content_kind_t kind) {
  if ((int)kind < 0 || kind >= CONTENT_KINDS)
    return "unknown";
  return kind_names[kind];
}
```

```c
// src/level_def.h
#ifndef LEVEL_DEF_H
#define LEVEL_DEF_H

#include "content.h"
#include <stdbool.h>

/**
 * @brief A level definition
 */
typedef struct {
  char name[CONTENT_TEXT]; // Level name.
  int rooms;               // Number of rooms.
} level_def_t;

/**
 * @brief Build one level from a content row
 *
 * @param e row, may be NULL
 * @param out receives the level
 * @return true for a level row with a value above zero
 */
bool level_from_entry(const content_entry_t *e, level_def_t *out);

/**
 * @brief Build every level of a table, only when the whole table is valid
 *
 * @param t table
 * @param out receives the levels
 * @param max capacity of out
 * @return number built, 0 when validation fails
 */
int level_defs_from(const content_table_t *t, level_def_t *out, int max);

#endif // LEVEL_DEF_H
```

```c
// src/level_def.c
#include "level_def.h"
#include "validate.h"
#include <stdio.h>

bool level_from_entry(const content_entry_t *e, level_def_t *out) {
  if (e == NULL || out == NULL || e->kind != CONTENT_LEVEL || e->value <= 0)
    return false;
  snprintf(out->name, CONTENT_TEXT, "%s", e->name);
  out->rooms = e->value;
  return true;
}

int level_defs_from(const content_table_t *t, level_def_t *out, int max) {
  int n = 0;
  int rows = content_validate(t).ok ? t->count : 0;
  for (int i = 0; i < rows && n < max; ++i)
    if (level_from_entry(content_get(t, i), &out[n]))
      n++;
  return n;
}
```

```c
// src/level_map.h
#ifndef LEVEL_MAP_H
#define LEVEL_MAP_H

#include "level_def.h"
#include "schema.h"
#include <stdbool.h>

/**
 * @brief Path of the map file that belongs to a level
 *
 * @param d level
 * @param buf destination
 * @param cap buffer capacity
 * @return true when the path fits
 */
bool level_map_path(const level_def_t *d, char *buf, int cap);

/**
 * @brief Check that a level has a map that follows the schema and has the
 * promised rooms
 *
 * @param d level
 * @param m receives the map description
 * @return message, or "ok"
 */
const char *level_map_check(const level_def_t *d, schema_map_t *m);

#endif // LEVEL_MAP_H
```

```c
// src/level_map.c
#include "level_map.h"
#include "schema_read.h"
#include <stdio.h>

// Room for assets/maps/, the longest name and .json.
#define PATH_MAX_LEN 64

bool level_map_path(const level_def_t *d, char *buf, int cap) {
  int n = snprintf(buf, (size_t)cap, "assets/maps/%s.json", d->name);
  return n > 0 && n < cap;
}

/**
 * @brief Read the map of a level
 *
 * @param d level
 * @param m receives the map description
 * @return true when the file was read and is JSON
 */
static bool read_map(const level_def_t *d, schema_map_t *m) {
  char path[PATH_MAX_LEN];
  schema_init(m);
  return level_map_path(d, path, sizeof(path)) && schema_read_file(m, path);
}

const char *level_map_check(const level_def_t *d, schema_map_t *m) {
  if (!read_map(d, m))
    return "map file missing or not JSON";
  if (!schema_valid(m))
    return schema_error(m);
  return m->sector_count == d->rooms ? "ok" : "room count differs from the map";
}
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
// src/validate.h
#ifndef VALIDATE_H
#define VALIDATE_H

#include "content.h"
#include <stdbool.h>

/**
 * @brief Validation result
 */
typedef struct {
  bool ok;           // Overall result.
  int bad_index;     // First bad index, or -1.
  const char *error; // Error message.
} validate_result_t;

/**
 * @brief Validate a content table
 *
 * @param t table
 * @return result
 */
validate_result_t content_validate(const content_table_t *t);

#endif // VALIDATE_H
```

```c
// src/validate.c
#include "validate.h"
#include <string.h>

/**
 * @brief Make a failure result
 *
 * @param index bad index
 * @param error message
 * @return result
 */
static validate_result_t fail(int index, const char *error) {
  validate_result_t r;
  r.ok = false;
  r.bad_index = index;
  r.error = error;
  return r;
}

/**
 * @brief Make an ok result
 *
 * @param none
 * @return result
 */
static validate_result_t ok_result(void) {
  validate_result_t r;
  r.ok = true;
  r.bad_index = -1;
  r.error = "ok";
  return r;
}

/**
 * @brief Check for duplicate name
 *
 * @param t table
 * @param index index
 * @return true when duplicate
 */
static bool is_duplicate(const content_table_t *t, int index) {
  for (int i = 0; i < index; ++i)
    if (strcmp(t->entries[i].name, t->entries[index].name) == 0)
      return true;
  return false;
}

/**
 * @brief Validate one entry
 *
 * @param t table
 * @param i index
 * @return result
 */
static validate_result_t validate_entry(const content_table_t *t, int i) {
  if (t->entries[i].name[0] == '\0')
    return fail(i, "missing name");
  if (t->entries[i].value < 0)
    return fail(i, "negative value");
  return is_duplicate(t, i) ? fail(i, "duplicate name") : ok_result();
}

/**
 * @brief Scan all entries
 *
 * @param t table
 * @return result
 */
static validate_result_t scan_entries(const content_table_t *t) {
  for (int i = 0; i < t->count; ++i) {
    validate_result_t r = validate_entry(t, i);
    if (!r.ok)
      return r;
  }
  return ok_result();
}

validate_result_t content_validate(const content_table_t *t) {
  if (t->count <= 0)
    return fail(-1, "empty table");
  return scan_entries(t);
}
```

```c
// src/game.c
#include "content.h"
#include "content_load.h"
#include "game.h"
#include "level_def.h"
#include "level_map.h"
#include "raylib.h"
#include "schema.h"
#include "validate.h"
#include <string.h>

// Title shown at the top of the window.
#define TITLE "Add a Level"
// Key help shown at the bottom.
#define KEYS "R read the files again  Esc quit"

// Content file, relative to the lesson folder.
#define CONTENT_PATH "assets/content.txt"

// Levels from the file, their maps and the verdict on each map.
static level_def_t defs[CONTENT_MAX];
static schema_map_t maps[CONTENT_MAX];
static const char *verdicts[CONTENT_MAX];
static int count;
static const char *status;

/**
 * @brief Read the content file into a table
 *
 * @param table receives the rows
 * @return true when the file is good
 */
static bool read_table(content_table_t *table) {
  load_report_t report;
  bool good = content_load_file(table, CONTENT_PATH, &report);
  status = good ? content_validate(table).error : "bad or missing file";
  return good;
}

/**
 * @brief Take the levels from the file and check the map of each one
 *
 * @param none
 * @return none
 */
static void load(void) {
  content_table_t table;
  bool good = read_table(&table);
  count = good ? level_defs_from(&table, defs, CONTENT_MAX) : 0;
  for (int i = 0; i < count; ++i)
    verdicts[i] = level_map_check(&defs[i], &maps[i]);
}

/**
 * @brief Read everything again when R is pressed
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_R))
    load();
}

/**
 * @brief Draw one level
 *
 * @param i level index
 * @return none
 */
static void draw_level(int i) {
  int y = 100 + i * 60, w = maps[i].width, h = maps[i].height;
  bool ok = strcmp(verdicts[i], "ok") == 0;
  DrawText(defs[i].name, 40, y, 20, DARKGRAY);
  DrawText(TextFormat("%d rooms", defs[i].rooms), 180, y, 20, DARKGRAY);
  DrawText(TextFormat("map %dx%d", w, h), 320, y, 20, GRAY);
  DrawText(verdicts[i], 60, y + 26, 20, ok ? DARKGREEN : MAROON);
}

/**
 * @brief Draw every level and the file status
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < count; ++i)
    draw_level(i);
  DrawText(status, 40, 360, 20, count > 0 ? DARKGREEN : MAROON);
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
    update();
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xBA");
  load();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xBA-add-a-level
make run
```

Three levels appear with their number of rooms and the size of their maps. Below each stands `ok`.

## Line by line

### The new kind

```c
  CONTENT_LEVEL,  // Level.
  CONTENT_KINDS,  // Number of kinds.
```

`CONTENT_LEVEL` takes the number 3, and `CONTENT_KINDS` moves to 4 by itself. In `content.c` the word `"level"` is added at the end of `kind_names`. The order of both lists must be the same.

### `level_from_entry` and `level_defs_from`

```c
bool level_from_entry(const content_entry_t *e, level_def_t *out) {
  if (e == NULL || out == NULL || e->kind != CONTENT_LEVEL || e->value <= 0)
    return false;
  snprintf(out->name, CONTENT_TEXT, "%s", e->name);
  out->rooms = e->value;
  return true;
}
```

The third time you see this pattern: right kind, value above 0, copy. A level with 0 rooms has no place to stand.

### `level_map_path`

```c
bool level_map_path(const level_def_t *d, char *buf, int cap) {
  int n = snprintf(buf, (size_t)cap, "assets/maps/%s.json", d->name);
  return n > 0 && n < cap;
}
```

`snprintf` puts the name into the path: `assets/maps/dungeon.json`. It returns the length the whole text *would* have. If that is not less than `cap`, the path was cut off, and a cut path is never used.

### `read_map`

```c
static bool read_map(const level_def_t *d, schema_map_t *m) {
  char path[PATH_MAX_LEN];
  schema_init(m);
  return level_map_path(d, path, sizeof(path)) && schema_read_file(m, path);
}
```

The description is cleared first. If the path does not fit or the file cannot be read, the description stays empty, and an empty description is not a valid map.

### `level_map_check`

```c
const char *level_map_check(const level_def_t *d, schema_map_t *m) {
  if (!read_map(d, m))
    return "map file missing or not JSON";
  if (!schema_valid(m))
    return schema_error(m);
  return m->sector_count == d->rooms ? "ok" : "room count differs from the map";
}
```

The three questions in order. Each has its own message, and the message of the schema is passed on unchanged, for example `unknown layer name`. In the last line the two files are finally compared. `sector_count` was counted by `schema_read` from the objects in the layer `sector_defs`.

### `load` in the demo

```c
static void load(void) {
  content_table_t table;
  bool good = read_table(&table);
  count = good ? level_defs_from(&table, defs, CONTENT_MAX) : 0;
  for (int i = 0; i < count; ++i)
    verdicts[i] = level_map_check(&defs[i], &maps[i]);
}
```

First the table with its rules, then one verdict per level. A broken map does not stop the others, so you see all problems at once.

## Under the hood

- **Why keep the number of rooms twice?** The level list can show it without opening any map. The price of a copy is the duty to check it. Without a check, copies always drift apart sooner or later.
- **Name as key.** The name in the row *is* the file name. No third table connects them, so there is no third thing to keep in order.
- **Letters in names.** `Dungeon` and `dungeon` are different names on Linux and usually the same on macOS and Windows. Use small letters only, and it works everywhere.
- **Danger in names.** A name such as `../secret` would lead out of the folder. Our files are our own. A program that loads files from strangers must refuse `/` and `..` in names.

## Testing

`make test` runs `tests/level_def_test.c`:

- a level row becomes a level, an item row and 0 rooms are refused
- the real file gives 3 levels with 3, 4 and 2 rooms
- a table with a duplicate name gives none, an array with room for one receives one
- all three real maps are `ok`
- "dungeon" with 8 rooms reports `room count differs from the map`
- "attic" reports `map file missing or not JSON`

## Common mistakes

- **A second list of kind names.** One of them will be forgotten.
- **Different order in enum and names.** Every kind after the mistake gets the wrong word.
- **Believing the row.** The map may say something else.
- **Using a path that was cut off.** It names another file, or none.
- **Stopping at the first broken level.** The author repairs one file per run.
- **Zero rooms.** The player has no place to stand.

## Checkpoint

1. `make test` ends without an error.
2. Change `level dungeon 3` to `level dungeon 5` and press `R`: `room count differs from the map`.
3. Add `level attic 1`: `map file missing or not JSON`, while the other three stay `ok`.
4. Undo both. A test compares the file.

## Exercises

1. Which message do you get for `level Ruins 4` on Linux?
2. Add the kind `key`. How many files must change?
3. Show the title of each map with `meta_load` from Lesson `0xAB`.
4. Report maps in the folder that no level row uses.
5. Refuse level names that contain `/` or `..`.

## Answers

1. `map file missing or not JSON`, because there is no `Ruins.json`.
2. Two: `content.h` for the enum and `content.c` for the name.
3. Copy `meta_load` and `metadata`, build the path with `level_map_path`, and draw `meta.name`.
4. `LoadDirectoryFiles("assets/maps")`, then look up each file name without its ending with `content_find`.
5. In `level_map_path`, return `false` when `strchr(d->name, '/')` or `strstr(d->name, "..")` finds something.

## What you learned

- A new kind needs the enum and the name, and the loader follows.
- The level name leads to the map file.
- When two files describe one thing, compare them.
- The schema of Lesson `0xAA` is reused, not rewritten.
- One broken level does not hide the others.

## Next

[Lesson 0xBB - Document the Pipeline](chapter-0xBB-document-the-pipeline.md): let the program say what each step did.
