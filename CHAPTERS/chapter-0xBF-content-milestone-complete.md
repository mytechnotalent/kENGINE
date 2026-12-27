# Lesson 0xBF - Content Milestone Complete

> **Before you start:** [Lesson 0xBE - Level List](chapter-0xBE-level-list.md)
>
> **Goal:** finish block 24: from one content file, review the content, build the campaign, find the map of every level, and say with good reason "this can be played".
>
> **Files:** [`lessons/0xBF-content-milestone-complete/`](../lessons/0xBF-content-milestone-complete/)

Controls: `Up` and `Down` select, `R` reads the files again, `Esc` quits.

By the end you will be able to follow one level from its line in the text file to its map, name everything that must be true before the milestone passes, and find the first problem when it does not.

## What you need

- Lessons `0xB8` to `0xBE` finished
- `clang-format` for the format check

## The last inspection

A house is finished when the inspector has seen the wiring, the water *and* the roof, not when each builder says "my part is fine". Our parts are fine, each with its own tests. The **milestone** checks that they fit together.

It starts from a single file, `assets/content.txt`:

```text
content.txt -> review      every line good, rules kept, package works
            -> campaign    the level rows, in order
            -> maps        for each level: file there, schema kept,
                           rooms as promised
```

## All or nothing

| Must be true | Message if not |
| --- | --- |
| the review passes | `content review failed` |
| there is at least one level | `no level rows` |
| every level has a readable map | `map file missing or not JSON` |
| every map follows the schema | the message of the schema |
| the rooms match | `room count differs from the map` |

The first problem is kept and shown. Only if there is none does the screen say `milestone passed`.

Nothing in the code names a level. An earlier version had the three names written in C. It said "content: ok" even if the content file did not contain them. Now the names can come from one place only.

## New words

| Word | Meaning |
| --- | --- |
| milestone | a lesson that integrates pieces |
| campaign | ordered level names |
| review | content pipeline check |
| readiness | safe to use |
| navigation | moving selection |
| compose | combine modules |
| block | a group of lessons |
| inspection | a final check of all parts together |
| single source | one place that everything else is derived from |

## The code

```text
src/
  main.c            <- entry point
  game.h            <- window size and game_run
  bundle.h          <- Put text and files into a package
  bundle.c          <- Put text and files into a package
  campaign_build.h  <- Build a campaign from content rows
  campaign_build.c  <- Build a campaign from content rows
  campaign.h        <- Header for campaign content
  campaign.c        <- Campaign content
  content_load.h    <- Read content rows from text and files
  content_load.c    <- Read content rows from text and files
  content.h         <- A table of named game content
  content.c         <- A table of named game content
  json.h            <- Header for the small JSON parser
  json.c            <- The small JSON parser
  level_def.h       <- Turn content rows into level definitions
  level_def.c       <- Turn content rows into level definitions
  level_map.h       <- Match a level row with its map file
  level_map.c       <- Match a level row with its map file
  levellist.h       <- Header for level list navigation
  levellist.c       <- Level list navigation
  milestone.h       <- Content, campaign and maps checked together
  milestone.c       <- Content, campaign and maps checked together
  pack_io.h         <- Turn a package into bytes and back
  pack_io.c         <- Read and write packages as bytes
  pack.h            <- Named blobs held in one block of memory
  pack.c            <- Named blobs held in one block of memory
  review.h          <- A checklist for one content text
  review.c          <- A checklist for one content text
  schema_read.h     <- Fill a schema description from a Tiled JSON file
  schema_read.c     <- Fill a schema description from a Tiled JSON file
  schema.h          <- The rules a kENGINE Tiled map must follow
  schema.c          <- The rules a kENGINE Tiled map must follow
  textfile.h        <- Header for bounded file and string helpers
  textfile.c        <- Bounded file and string helpers
  validate.h        <- Header for content validation
  validate.c        <- Content validation
  game.c            <- the demo window
assets/content.txt
assets/maps/boss.json
assets/maps/dungeon.json
assets/maps/ruins.json
tests/milestone_test.c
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
// src/bundle.h
#ifndef BUNDLE_H
#define BUNDLE_H

#include "pack.h"
#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Add text as an entry
 *
 * @param p package
 * @param name entry name
 * @param text text, may be NULL
 * @return true when added
 */
bool bundle_add_text(pack_t *p, const char *name, const char *text);

/**
 * @brief Add the bytes of a file as an entry
 *
 * @param p package
 * @param name entry name
 * @param path file path
 * @return true when the whole file was added
 */
bool bundle_add_file(pack_t *p, const char *name, const char *path);

/**
 * @brief Copy an entry out as text
 *
 * @param p package
 * @param name entry name
 * @param dst destination, always terminated
 * @param cap destination capacity, at least 1
 * @return true when the entry exists and fits
 */
bool bundle_get_text(const pack_t *p, const char *name, char *dst, size_t cap);

#endif // BUNDLE_H
```

```c
// src/bundle.c
#include "bundle.h"
#include "pack_io.h"
#include <string.h>

bool bundle_add_text(pack_t *p, const char *name, const char *text) {
  return text != NULL && pack_add(p, name, text, strlen(text));
}

bool bundle_add_file(pack_t *p, const char *name, const char *path) {
  static uint8_t buf[PACK_BYTES + 1];
  size_t n = 0;
  return pack_read_bytes(path, buf, sizeof(buf), &n) &&
         pack_add(p, name, buf, n);
}

bool bundle_get_text(const pack_t *p, const char *name, char *dst, size_t cap) {
  const pack_entry_t *e = pack_get(p, pack_find(p, name));
  bool fits = e != NULL && e->size < cap;
  if (fits)
    memcpy(dst, pack_data(p, e), e->size);
  dst[fits ? e->size : 0] = '\0';
  return fits;
}
```

```c
// src/campaign_build.h
#ifndef CAMPAIGN_BUILD_H
#define CAMPAIGN_BUILD_H

#include "campaign.h"
#include "content.h"

/**
 * @brief Fill a campaign with the level rows of a table, in table order
 *
 * @param c campaign, started again
 * @param t table
 * @return number of levels added
 */
int campaign_from_table(campaign_t *c, const content_table_t *t);

#endif // CAMPAIGN_BUILD_H
```

```c
// src/campaign_build.c
#include "campaign_build.h"

int campaign_from_table(campaign_t *c, const content_table_t *t) {
  campaign_init(c);
  for (int i = 0; i < t->count; ++i)
    if (t->entries[i].kind == CONTENT_LEVEL)
      campaign_add(c, t->entries[i].name);
  return c->count;
}
```

```c
// src/campaign.h
#ifndef CAMPAIGN_H
#define CAMPAIGN_H

#include <stdbool.h>

// Maximum levels.
#define CAMPAIGN_MAX 16
// Maximum name length.
#define CAMPAIGN_NAME 32

/**
 * @brief A campaign level entry
 */
typedef struct {
  char name[CAMPAIGN_NAME]; // Level name.
} campaign_level_t;

/**
 * @brief A campaign
 */
typedef struct {
  campaign_level_t levels[CAMPAIGN_MAX]; // Levels in order.
  int count;                             // Number of levels.
} campaign_t;

/**
 * @brief Start an empty campaign
 *
 * @param c campaign
 * @return none
 */
void campaign_init(campaign_t *c);

/**
 * @brief Add a level name
 *
 * @param c campaign
 * @param name level name
 * @return true when added
 */
bool campaign_add(campaign_t *c, const char *name);

/**
 * @brief Get a level name
 *
 * @param c campaign
 * @param index index
 * @return name, or NULL
 */
const char *campaign_get(const campaign_t *c, int index);

/**
 * @brief Whether campaign is valid
 *
 * @param c campaign
 * @return true when valid
 */
bool campaign_valid(const campaign_t *c);

#endif // CAMPAIGN_H
```

```c
// src/campaign.c
#include "campaign.h"
#include <stdio.h>
#include <string.h>

void campaign_init(campaign_t *c) { c->count = 0; }

bool campaign_add(campaign_t *c, const char *name) {
  if (name == NULL || name[0] == '\0' || c->count >= CAMPAIGN_MAX)
    return false;
  snprintf(c->levels[c->count].name, CAMPAIGN_NAME, "%s", name);
  c->count++;
  return true;
}

const char *campaign_get(const campaign_t *c, int index) {
  if (index < 0 || index >= c->count)
    return NULL;
  return c->levels[index].name;
}

bool campaign_valid(const campaign_t *c) { return c->count > 0; }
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
// src/levellist.h
#ifndef LEVELLIST_H
#define LEVELLIST_H

#include "campaign.h"
#include <stdbool.h>

/**
 * @brief Level list state
 */
typedef struct {
  const campaign_t *camp; // Campaign.
  int selected;           // Selected index.
} levellist_t;

/**
 * @brief Start a level list
 *
 * @param l list
 * @param c campaign
 * @return none
 */
void levellist_init(levellist_t *l, const campaign_t *c);

/**
 * @brief Move selection down
 *
 * @param l list
 * @return none
 */
void levellist_next(levellist_t *l);

/**
 * @brief Move selection up
 *
 * @param l list
 * @return none
 */
void levellist_prev(levellist_t *l);

/**
 * @brief Selected name
 *
 * @param l list
 * @return name, or NULL
 */
const char *levellist_selected(const levellist_t *l);

/**
 * @brief Selected index
 *
 * @param l list
 * @return index
 */
int levellist_index(const levellist_t *l);

#endif // LEVELLIST_H
```

```c
// src/levellist.c
#include "levellist.h"
#include <stddef.h>

void levellist_init(levellist_t *l, const campaign_t *c) {
  l->camp = c;
  l->selected = 0;
}

void levellist_next(levellist_t *l) {
  if (l->camp == NULL || l->camp->count <= 0)
    return;
  l->selected = (l->selected + 1) % l->camp->count;
}

void levellist_prev(levellist_t *l) {
  if (l->camp == NULL || l->camp->count <= 0)
    return;
  l->selected--;
  if (l->selected < 0)
    l->selected = l->camp->count - 1;
}

const char *levellist_selected(const levellist_t *l) {
  if (l->camp == NULL)
    return NULL;
  return campaign_get(l->camp, l->selected);
}

int levellist_index(const levellist_t *l) { return l->selected; }
```

```c
// src/milestone.h
#ifndef MILESTONE_H
#define MILESTONE_H

#include "campaign.h"
#include "content.h"
#include "level_def.h"
#include "levellist.h"
#include "review.h"
#include "schema.h"
#include <stdbool.h>

/**
 * @brief Content milestone state; do not copy it, the list points at the
 * campaign
 */
typedef struct {
  review_t review;                 // Content review.
  content_table_t table;           // Content rows.
  campaign_t campaign;             // Levels in play order.
  levellist_t list;                // Level selection.
  level_def_t levels[CONTENT_MAX]; // One definition per campaign level.
  schema_map_t maps[CONTENT_MAX];  // Description of each level map.
  int maps_ok;                     // Levels whose map passed.
  const char *error;               // First problem, or "ok".
} content_milestone_t;

/**
 * @brief Review the content, build the campaign from it and check every level
 * map
 *
 * @param m state
 * @param text content text, may be NULL
 * @return true when everything passes
 */
bool milestone_build(content_milestone_t *m, const char *text);

/**
 * @brief Build from a content file
 *
 * @param m state
 * @param path file path
 * @return true when everything passes
 */
bool milestone_load(content_milestone_t *m, const char *path);

#endif // MILESTONE_H
```

```c
// src/milestone.c
#include "milestone.h"
#include "campaign_build.h"
#include "content_load.h"
#include "level_map.h"
#include <stddef.h>
#include <string.h>

/**
 * @brief Remember the first problem only
 *
 * @param m state
 * @param error message, "ok" is ignored
 * @return none
 */
static void note(content_milestone_t *m, const char *error) {
  if (strcmp(m->error, "ok") == 0)
    m->error = error;
}

/**
 * @brief Load the rows and take the level order from them
 *
 * @param m state
 * @param text content text
 * @return none
 */
static void build_campaign(content_milestone_t *m, const char *text) {
  content_init(&m->table);
  content_load_text(&m->table, text);
  if (campaign_from_table(&m->campaign, &m->table) == 0)
    note(m, "no level rows");
  levellist_init(&m->list, &m->campaign);
}

/**
 * @brief Check the map of one level
 *
 * @param m state
 * @param i level index
 * @return none
 */
static void check_map(content_milestone_t *m, int i) {
  const char *err = level_map_check(&m->levels[i], &m->maps[i]);
  if (strcmp(err, "ok") == 0)
    m->maps_ok++;
  note(m, err);
}

/**
 * @brief Check the map of every level
 *
 * @param m state with a table
 * @return true when every campaign level passed
 */
static bool check_maps(content_milestone_t *m) {
  int n = level_defs_from(&m->table, m->levels, CONTENT_MAX);
  for (int i = 0; i < n; ++i)
    check_map(m, i);
  if (m->maps_ok != m->campaign.count)
    note(m, "a level has no usable map");
  return m->maps_ok > 0 && strcmp(m->error, "ok") == 0;
}

bool milestone_build(content_milestone_t *m, const char *text) {
  *m = (content_milestone_t){.error = "ok"};
  if (!review_run(&m->review, text))
    note(m, "content review failed");
  build_campaign(m, text);
  return check_maps(m);
}

bool milestone_load(content_milestone_t *m, const char *path) {
  char text[CONTENT_FILE_MAX];
  bool read = content_read_file(path, text, sizeof(text));
  return milestone_build(m, read ? text : NULL);
}
```

```c
// src/pack_io.h
#ifndef PACK_IO_H
#define PACK_IO_H

#include "pack.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Bytes before the first entry: magic and count.
#define PACK_HEADER 6
// Bytes per entry besides name and data: name length and data length.
#define PACK_ENTRY 5
// Largest file a package can become.
#define PACK_FILE_MAX                                                          \
  (PACK_HEADER + PACK_MAX * (PACK_ENTRY + PACK_NAME) + PACK_BYTES)

/**
 * @brief Write a package to a buffer
 *
 * @param p package
 * @param buf destination
 * @param cap buffer capacity
 * @return bytes written, or 0 on failure
 */
size_t pack_write(const pack_t *p, uint8_t *buf, size_t cap);

/**
 * @brief Read a package from a buffer
 *
 * @param p package, empty after a failure
 * @param buf source
 * @param size exact number of source bytes
 * @return true on success
 */
bool pack_read(pack_t *p, const uint8_t *buf, size_t size);

/**
 * @brief Read a whole binary file, refusing one that does not fit
 *
 * @param path file path
 * @param buf destination
 * @param cap buffer capacity, one more than the largest file accepted
 * @param size receives the byte count
 * @return true when the whole file was read
 */
bool pack_read_bytes(const char *path, uint8_t *buf, size_t cap, size_t *size);

/**
 * @brief Save a package to a file
 *
 * @param p package
 * @param path file path
 * @return true when every byte was written
 */
bool pack_save(const pack_t *p, const char *path);

/**
 * @brief Load a package from a file
 *
 * @param p package, empty after a failure
 * @param path file path
 * @return true on success
 */
bool pack_load(pack_t *p, const char *path);

#endif // PACK_IO_H
```

```c
// src/pack_io.c
#include "pack_io.h"
#include <stdio.h>
#include <string.h>

/**
 * @brief Write a number as little-endian bytes
 *
 * @param buf destination
 * @param v value
 * @param bytes how many bytes
 * @return none
 */
static void put_le(uint8_t *buf, uint32_t v, int bytes) {
  for (int i = 0; i < bytes; ++i)
    buf[i] = (uint8_t)(v >> (8 * i));
}

/**
 * @brief Read a number from little-endian bytes
 *
 * @param buf source
 * @param bytes how many bytes
 * @return value
 */
static uint32_t get_le(const uint8_t *buf, int bytes) {
  uint32_t v = 0;
  for (int i = 0; i < bytes; ++i)
    v |= (uint32_t)buf[i] << (8 * i);
  return v;
}

/**
 * @brief Copy one entry into the buffer
 *
 * @param p package
 * @param e entry
 * @param buf destination with enough room
 * @param nlen name length
 * @return none
 */
static void copy_entry(const pack_t *p, const pack_entry_t *e, uint8_t *buf,
                       size_t nlen) {
  put_le(buf, (uint32_t)nlen, 1);
  memcpy(buf + 1, e->name, nlen);
  put_le(buf + 1 + nlen, (uint32_t)e->size, 4);
  memcpy(buf + PACK_ENTRY + nlen, pack_data(p, e), e->size);
}

/**
 * @brief Write one entry if it fits
 *
 * @param p package
 * @param e entry
 * @param buf destination
 * @param cap bytes left
 * @return bytes written, or 0
 */
static size_t write_entry(const pack_t *p, const pack_entry_t *e, uint8_t *buf,
                          size_t cap) {
  size_t nlen = strlen(e->name);
  size_t need = PACK_ENTRY + nlen + e->size;
  if (need <= cap)
    copy_entry(p, e, buf, nlen);
  return need <= cap ? need : 0;
}

/**
 * @brief Write the magic bytes and the entry count
 *
 * @param p package
 * @param buf destination with room for the header
 * @return none
 */
static void write_header(const pack_t *p, uint8_t *buf) {
  memcpy(buf, "KPK2", 4);
  put_le(buf + 4, (uint32_t)p->count, 2);
}

/**
 * @brief Write every entry after the header
 *
 * @param p package
 * @param buf destination
 * @param cap buffer capacity
 * @return total bytes, or 0 when one entry does not fit
 */
static size_t write_entries(const pack_t *p, uint8_t *buf, size_t cap) {
  size_t off = PACK_HEADER;
  for (int i = 0; i < p->count && off > 0; ++i) {
    size_t n = write_entry(p, &p->entries[i], buf + off, cap - off);
    off = n > 0 ? off + n : 0;
  }
  return off;
}

size_t pack_write(const pack_t *p, uint8_t *buf, size_t cap) {
  if (cap < PACK_HEADER)
    return 0;
  write_header(p, buf);
  return write_entries(p, buf, cap);
}

/**
 * @brief Length of the name at an offset
 *
 * @param buf source
 * @param size source bytes
 * @param off where the entry starts
 * @return name length, or 0 when the entry cannot be whole
 */
static size_t name_length(const uint8_t *buf, size_t size, size_t off) {
  size_t nlen = off < size ? buf[off] : 0;
  bool whole = nlen < PACK_NAME && size - off >= PACK_ENTRY + nlen;
  return whole ? nlen : 0;
}

/**
 * @brief Add an entry whose name is already read
 *
 * @param p package
 * @param name entry name
 * @param buf source
 * @param size source bytes
 * @param at where the data length starts
 * @return offset of the next entry, or 0
 */
static size_t read_data(pack_t *p, const char *name, const uint8_t *buf,
                        size_t size, size_t at) {
  size_t len = get_le(buf + at, 4);
  size_t first = at + 4;
  bool ok = len <= size - first && pack_add(p, name, buf + first, len);
  return ok ? first + len : 0;
}

/**
 * @brief Read one entry and add it
 *
 * @param p package
 * @param buf source
 * @param size source bytes
 * @param off where the entry starts
 * @return offset of the next entry, or 0
 */
static size_t read_entry(pack_t *p, const uint8_t *buf, size_t size,
                         size_t off) {
  char name[PACK_NAME] = "";
  size_t nlen = name_length(buf, size, off);
  if (nlen > 0)
    memcpy(name, buf + off + 1, nlen);
  return nlen > 0 ? read_data(p, name, buf, size, off + 1 + nlen) : 0;
}

/**
 * @brief Read every entry the header promises
 *
 * @param p package
 * @param buf source
 * @param size source bytes
 * @return true when the last entry ends at the last byte
 */
static bool read_entries(pack_t *p, const uint8_t *buf, size_t size) {
  size_t off = PACK_HEADER;
  uint32_t count = get_le(buf + 4, 2);
  for (uint32_t i = 0; i < count && off > 0; ++i)
    off = read_entry(p, buf, size, off);
  return off == size;
}

bool pack_read(pack_t *p, const uint8_t *buf, size_t size) {
  pack_init(p);
  bool header = size >= PACK_HEADER && memcmp(buf, "KPK2", 4) == 0;
  if (header && read_entries(p, buf, size))
    return true;
  pack_init(p);
  return false;
}

bool pack_read_bytes(const char *path, uint8_t *buf, size_t cap, size_t *size) {
  FILE *f = fopen(path, "rb");
  if (f == NULL)
    return false;
  *size = fread(buf, 1, cap, f);
  bool whole = ferror(f) == 0 && *size < cap;
  return fclose(f) == 0 && whole;
}

/**
 * @brief Write bytes to a new file
 *
 * @param path file path
 * @param buf bytes
 * @param n byte count
 * @return true when every byte was written
 */
static bool write_bytes(const char *path, const uint8_t *buf, size_t n) {
  FILE *f = fopen(path, "wb");
  if (f == NULL)
    return false;
  bool ok = fwrite(buf, 1, n, f) == n;
  return fclose(f) == 0 && ok;
}

bool pack_save(const pack_t *p, const char *path) {
  static uint8_t buf[PACK_FILE_MAX];
  size_t n = pack_write(p, buf, sizeof(buf));
  return n > 0 && write_bytes(path, buf, n);
}

bool pack_load(pack_t *p, const char *path) {
  static uint8_t buf[PACK_FILE_MAX + 1];
  size_t n = 0;
  pack_init(p);
  return pack_read_bytes(path, buf, sizeof(buf), &n) && pack_read(p, buf, n);
}
```

```c
// src/pack.h
#ifndef PACK_H
#define PACK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Maximum entries.
#define PACK_MAX 16
// Maximum name length, terminator included.
#define PACK_NAME 32
// Bytes shared by all entries.
#define PACK_BYTES 65536

/**
 * @brief Where one entry lives inside the package
 */
typedef struct {
  char name[PACK_NAME]; // Entry name.
  size_t offset;        // First byte in the package data.
  size_t size;          // Number of bytes.
} pack_entry_t;

/**
 * @brief A content package
 */
typedef struct {
  pack_entry_t entries[PACK_MAX]; // Directory.
  int count;                      // Entries used.
  uint8_t data[PACK_BYTES];       // Bytes of every entry, back to back.
  size_t used;                    // Bytes used.
} pack_t;

/**
 * @brief Start an empty package
 *
 * @param p package
 * @return none
 */
void pack_init(pack_t *p);

/**
 * @brief Add an entry by copying its bytes
 *
 * @param p package
 * @param name new name, shorter than PACK_NAME
 * @param data bytes
 * @param size byte count
 * @return true when added
 */
bool pack_add(pack_t *p, const char *name, const void *data, size_t size);

/**
 * @brief Find an entry by name
 *
 * @param p package
 * @param name name
 * @return index, or -1 when missing
 */
int pack_find(const pack_t *p, const char *name);

/**
 * @brief Get an entry
 *
 * @param p package
 * @param index index
 * @return pointer, or NULL when out of range
 */
const pack_entry_t *pack_get(const pack_t *p, int index);

/**
 * @brief Bytes of an entry
 *
 * @param p package that owns the entry
 * @param e entry, may be NULL
 * @return first byte, or NULL
 */
const uint8_t *pack_data(const pack_t *p, const pack_entry_t *e);

#endif // PACK_H
```

```c
// src/pack.c
#include "pack.h"
#include <stdio.h>
#include <string.h>

void pack_init(pack_t *p) {
  p->count = 0;
  p->used = 0;
}

/**
 * @brief Whether a name can be stored
 *
 * @param p package
 * @param name name
 * @return true when it is new, not empty and fits
 */
static bool name_ok(const pack_t *p, const char *name) {
  if (name == NULL || name[0] == '\0' || strlen(name) >= PACK_NAME)
    return false;
  return pack_find(p, name) < 0;
}

/**
 * @brief Copy one entry behind the bytes already stored
 *
 * @param p package with room
 * @param name checked name
 * @param data bytes
 * @param size byte count
 * @return none
 */
static void store_entry(pack_t *p, const char *name, const void *data,
                        size_t size) {
  pack_entry_t *e = &p->entries[p->count++];
  snprintf(e->name, PACK_NAME, "%s", name);
  e->offset = p->used, e->size = size;
  memcpy(p->data + p->used, data, size);
  p->used += size;
}

bool pack_add(pack_t *p, const char *name, const void *data, size_t size) {
  if (p->count >= PACK_MAX || data == NULL || !name_ok(p, name))
    return false;
  if (size > PACK_BYTES - p->used)
    return false;
  store_entry(p, name, data, size);
  return true;
}

int pack_find(const pack_t *p, const char *name) {
  if (name == NULL)
    return -1;
  for (int i = 0; i < p->count; ++i)
    if (strcmp(p->entries[i].name, name) == 0)
      return i;
  return -1;
}

const pack_entry_t *pack_get(const pack_t *p, int index) {
  if (index < 0 || index >= p->count)
    return NULL;
  return &p->entries[index];
}

const uint8_t *pack_data(const pack_t *p, const pack_entry_t *e) {
  return e != NULL ? p->data + e->offset : NULL;
}
```

```c
// src/review.h
#ifndef REVIEW_H
#define REVIEW_H

#include "content.h"
#include <stdbool.h>

/**
 * @brief Review result
 */
typedef struct {
  bool loaded;       // Every line became a row.
  bool valid;        // The table follows the rules.
  bool bundled;      // The text survived a trip through a package.
  int count;         // Rows loaded.
  int bad_line;      // First rejected line, 0 when none.
  const char *error; // Validation message.
} review_t;

/**
 * @brief Review a content text
 *
 * @param out result
 * @param text content text, may be NULL
 * @return true when every step passes
 */
bool review_run(review_t *out, const char *text);

#endif // REVIEW_H
```

```c
// src/review.c
#include "review.h"
#include "bundle.h"
#include "content_load.h"
#include "pack_io.h"
#include "validate.h"
#include <string.h>

// Entry name of the content text.
#define CONTENT_ENTRY "content.txt"

/**
 * @brief Pack the text, turn the package into bytes and read it back
 *
 * @param out receives the package
 * @param text content text
 * @return true when the bytes were a good package
 */
static bool round_trip(pack_t *out, const char *text) {
  static uint8_t bytes[PACK_FILE_MAX];
  pack_init(out);
  if (!bundle_add_text(out, CONTENT_ENTRY, text))
    return false;
  size_t n = pack_write(out, bytes, sizeof(bytes));
  return n > 0 && pack_read(out, bytes, n);
}

/**
 * @brief Whether the text comes out of a package unchanged
 *
 * @param text content text
 * @return true when equal
 */
static bool bundle_ok(const char *text) {
  static pack_t p;
  char copy[CONTENT_FILE_MAX];
  if (!round_trip(&p, text))
    return false;
  bool out = bundle_get_text(&p, CONTENT_ENTRY, copy, sizeof(copy));
  return out && strcmp(copy, text) == 0;
}

/**
 * @brief Parse the text into a table
 *
 * @param out result
 * @param t empty table
 * @param text content text
 * @return none
 */
static void check_lines(review_t *out, content_table_t *t, const char *text) {
  load_report_t load = content_load_report(t, text);
  out->loaded = load.rows > 0 && load.bad == 0;
  out->count = load.rows;
  out->bad_line = load.first_bad;
}

/**
 * @brief Validate the finished table
 *
 * @param out result
 * @param t loaded table
 * @return none
 */
static void check_table(review_t *out, const content_table_t *t) {
  validate_result_t v = content_validate(t);
  out->valid = v.ok;
  out->error = v.error;
}

bool review_run(review_t *out, const char *text) {
  content_table_t t = {.count = 0};
  check_lines(out, &t, text);
  check_table(out, &t);
  out->bundled = bundle_ok(text);
  return out->loaded && out->valid && out->bundled;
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
#include "game.h"
#include "levellist.h"
#include "milestone.h"
#include "raylib.h"

// Title shown at the top of the window.
#define TITLE "Content Milestone Complete"
// Key help shown at the bottom.
#define KEYS "Up/Down select  R read the files again  Esc quit"

// Content file, relative to the lesson folder.
#define CONTENT_PATH "assets/content.txt"

// The milestone and its verdict.
static content_milestone_t game;
static bool passed;

/**
 * @brief Build everything from the content file
 *
 * @param none
 * @return none
 */
static void load(void) { passed = milestone_load(&game, CONTENT_PATH); }

/**
 * @brief Read the keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_R))
    load();
  if (IsKeyPressed(KEY_DOWN))
    levellist_next(&game.list);
  if (IsKeyPressed(KEY_UP))
    levellist_prev(&game.list);
}

/**
 * @brief Draw one level, marked when it is selected
 *
 * @param i level index
 * @return none
 */
static void draw_level(int i) {
  const schema_map_t *m = &game.maps[i];
  Color color = i == levellist_index(&game.list) ? MAROON : DARKGRAY;
  DrawText(game.levels[i].name, 40, 100 + i * 30, 20, color);
  DrawText(
      TextFormat("map %dx%d, %d rooms", m->width, m->height, m->sector_count),
      200, 100 + i * 30, 20, GRAY);
}

/**
 * @brief Draw the review and the map count
 *
 * @param none
 * @return none
 */
static void draw_status(void) {
  int ok = game.maps_ok, all = game.campaign.count;
  DrawText(TextFormat("rows: %d", game.review.count), 40, 280, 20, DARKGRAY);
  DrawText(TextFormat("maps ok: %d of %d", ok, all), 40, 310, 20, DARKGRAY);
}

/**
 * @brief Draw the verdict
 *
 * @param none
 * @return none
 */
static void draw_verdict(void) {
  const char *text = passed ? "milestone passed" : game.error;
  DrawText(text, 40, 350, 20, passed ? DARKGREEN : MAROON);
}

/**
 * @brief Draw every level and the status
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  int n = passed ? game.campaign.count : 0;
  for (int i = 0; i < n; ++i)
    draw_level(i);
  draw_status();
  draw_verdict();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xBF");
  load();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xBF-content-milestone-complete
make run
```

Three levels are listed with map size and rooms, `dungeon` in red. Below: `rows: 9`, `maps ok: 3 of 3` and `milestone passed` in green.

## Line by line

### `content_milestone_t`

It holds the review, the table, the campaign, the list, one definition and one map description per level, the number of good maps and the first problem. The list contains a *pointer* to the campaign in the same struct. If you copied the struct, the pointer of the copy would still lead to the original. So there is one milestone, and functions receive its address.

### `milestone_load`

```c
bool milestone_load(content_milestone_t *m, const char *path) {
  char text[CONTENT_FILE_MAX];
  bool read = content_read_file(path, text, sizeof(text));
  return milestone_build(m, read ? text : NULL);
}
```

A file that cannot be read becomes "no text" (`NULL`), and the review refuses that.

### `milestone_build`

```c
bool milestone_build(content_milestone_t *m, const char *text) {
  *m = (content_milestone_t){.error = "ok"};
  if (!review_run(&m->review, text))
    note(m, "content review failed");
  build_campaign(m, text);
  return check_maps(m);
}
```

The first line clears everything and sets the message to "ok". Without it, a second build would still show the problem of the first. Then the three stages run. All of them run, even after a failure, so the screen can show as much as possible.

### `note`

```c
static void note(content_milestone_t *m, const char *error) {
  if (strcmp(m->error, "ok") == 0)
    m->error = error;
}
```

It writes a message only if there is none yet. Therefore the *first* problem stays. "ok" is a message too, and noting it changes nothing.

### `build_campaign`

```c
static void build_campaign(content_milestone_t *m, const char *text) {
  content_init(&m->table);
  content_load_text(&m->table, text);
  if (campaign_from_table(&m->campaign, &m->table) == 0)
    note(m, "no level rows");
  levellist_init(&m->list, &m->campaign);
}
```

The text is loaded into the table, the level rows become the campaign, and the list is set to the first level. These are Lessons `0xB2`, `0xBD` and `0xBE`, one line each.

### `check_map` and `check_maps`

```c
static void check_map(content_milestone_t *m, int i) {
  const char *err = level_map_check(&m->levels[i], &m->maps[i]);
  if (strcmp(err, "ok") == 0)
    m->maps_ok++;
  note(m, err);
}
```

```c
static bool check_maps(content_milestone_t *m) {
  int n = level_defs_from(&m->table, m->levels, CONTENT_MAX);
  for (int i = 0; i < n; ++i)
    check_map(m, i);
  if (m->maps_ok != m->campaign.count)
    note(m, "a level has no usable map");
  return m->maps_ok > 0 && strcmp(m->error, "ok") == 0;
}
```

`level_defs_from` gives name and rooms of every level, but only if the whole table is valid. `level_map_check` of Lesson `0xBA` gives a verdict per level.

The comparison of `maps_ok` with the number of levels closes a gap. If the table is not valid, there are no definitions and the loop does not run. Without the comparison, "no map failed" would sound like good news. For the same reason `maps_ok > 0` is asked: zero of zero is not a pass.

### `draw_body`

```c
static void draw_body(void) {
  int n = passed ? game.campaign.count : 0;
  for (int i = 0; i < n; ++i)
    draw_level(i);
  draw_status();
  draw_verdict();
}
```

The levels are listed only when the milestone passed. After a failure, name, map and definition of a row may not belong together, so only the numbers and the message are shown.

## Under the hood

- **The path of one word.** `dungeon` is typed once, in the content file. From there it becomes a row, a campaign entry, a line in the list and the file name of the map. Rename it in the file, and the milestone tells you that the map must be renamed too.
- **Size.** Text of up to 8 KiB, 16 levels and their map descriptions. The struct is `static` in the demo and in the tests.
- **What is not covered.** The maps here are checked, not played. The loader of Lesson `0x61` reads the same format, and Lesson `0x63` checks start position and reachable rooms.
- **For kDOOM.** The next course has the same chain in another form: a WAD file with a directory, a list of maps, and checks before a level starts.

## Testing

`make test` runs `tests/milestone_test.c`:

- a weapon row and one level row give a campaign with exactly that level
- a bad line fails, even next to a good level
- the list starts at the first level row of the text
- the real file passes: 9 rows, 3 levels, 3 good maps
- "dungeon" with 8 rooms fails with `room count differs from the map`
- content without levels fails with `no level rows`
- a missing file fails with `content review failed`

One old test had expected three levels from a text with only one level row. It was wrong and passed only because the names were fixed in the code. It has been corrected.

## Common mistakes

- **Ignoring the answer of a check.** A review that nobody listens to protects nothing.
- **Names in the code and in the file.** They will disagree one day.
- **"Nothing failed" when nothing ran.** Compare the number of passes with the number expected.
- **Keeping the last problem.** The first one is usually the cause of the others.
- **Copying a struct that points into itself.** The copy points at the original.
- **Not clearing before a second build.** Old results mix with new ones.

## Checkpoint

1. `make test` ends without an error.
2. `make run` says `milestone passed`.
3. Change `level ruins 4` to `level ruins 5` and press `R`: `maps ok: 2 of 3` and `room count differs from the map`.
4. Change `level ruins 4` to `level ruin 4`: `map file missing or not JSON`.
5. Undo everything and press `R`. Green again.

## Exercises

1. The file has two rows named `imp` and three good levels. Which message appears, and what is `maps ok`?
2. Add a fourth level: a row and a copy of a map.
3. Show title and par time of the selected map.
4. Open the selected map with the loader of Lesson `0x61` when `Enter` is pressed.
5. Write the milestone as a command line check without a window.

## Answers

1. `content review failed`, because the review runs first and finds the duplicate. `maps ok: 0 of 3`, because no definitions are built from a table that is not valid.
2. Copy `boss.json` to `crypt.json` and add `level crypt 2`. No code changes.
3. Use `meta_load` from Lesson `0xAB` with the path from `level_map_path`.
4. Copy the loader's files and pass it the same path. The format is the same, because the schema was written for it.
5. A `main` that calls `milestone_load` and prints `error`. Return 0 if it passed and 1 if not.

## What you learned

- One content file is the source of the whole campaign.
- The milestone passes only if review, campaign and every map agree.
- The first problem is kept, because it is the most useful one.
- Count the passes. Zero of zero is not a success.
- Blocks 22 to 24 are complete: assets, tools and content.

## Next

[Lesson 0xC0 - Campaign Design](chapter-0xC0-campaign-design.md): plan the campaign that these levels belong to.
