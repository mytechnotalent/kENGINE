# Lesson 0xBB - Document the Pipeline

> **Before you start:** [Lesson 0xBA - Add a Level](chapter-0xBA-add-a-level.md)
>
> **Goal:** let the pipeline describe itself: run load, validate, convert and bundle, and report for each step whether it was really done.
>
> **Files:** [`lessons/0xBB-document-the-pipeline/`](../lessons/0xBB-document-the-pipeline/)

Controls: `R` runs again, `Esc` quits.

By the end you will be able to name the four steps in order, read a report and find the step that failed, and explain why documentation made by the program cannot go out of date.

## What you need

- Lesson `0xBA` (add a level) finished
- `clang-format` for the format check

## The list on the kitchen wall

In a large kitchen a list hangs on the wall: wash, cut, cook, serve. Every new helper reads it. But a list on paper has a weakness. If the cook changes the order, the paper does not notice.

This lesson makes a list that notices. The program knows its steps by name, *runs* them, and ticks off only what was done:

| Step | What happens | Done when |
| --- | --- | --- |
| load | lines become rows | at least one row, no bad line |
| validate | the table is checked | no broken rule |
| convert | rows become weapons, enemies, levels | every such row was converted |
| bundle | the text is packed | the package has bytes |

A step runs only after the one before it. If `validate` fails, `convert` and `bundle` stay open. The first step that is not done is the place to look.

## Numbers of the real file

For the `assets/content.txt` of this lesson:

- 9 rows: 2 items, 2 enemies, 2 weapons, 3 levels
- 7 converted, because items have no definition of their own yet
- 177 bytes: 155 bytes of text, 6 for the start of the package, 5 for the lengths and 11 for the name `content.txt`

## New words

| Word | Meaning |
| --- | --- |
| pipeline | ordered steps that transform data |
| step | one stage in the pipeline |
| workflow | the path content follows |
| summary | key numbers at a glance |
| audit | check what happened |
| report | a summary of what happened, made by the program itself |
| document | write down how something works |

## The code

```text
src/
  main.c          <- entry point
  game.h          <- window size and game_run
  bundle.h        <- Put text and files into a package
  bundle.c        <- Put text and files into a package
  content_load.h  <- Read content rows from text and files
  content_load.c  <- Read content rows from text and files
  content.h       <- A table of named game content
  content.c       <- A table of named game content
  enemy_def.h     <- Turn content rows into enemy definitions
  enemy_def.c     <- Turn content rows into enemy definitions
  level_def.h     <- Turn content rows into level definitions
  level_def.c     <- Turn content rows into level definitions
  pack_io.h       <- Turn a package into bytes and back
  pack_io.c       <- Read and write packages as bytes
  pack.h          <- Named blobs held in one block of memory
  pack.c          <- Named blobs held in one block of memory
  pipeline_doc.h  <- A content pipeline that reports every step
  pipeline_doc.c  <- A content pipeline that reports every step
  textfile.h      <- Header for bounded file and string helpers
  textfile.c      <- Bounded file and string helpers
  validate.h      <- Header for content validation
  validate.c      <- Content validation
  weapon_def.h    <- Turn content rows into weapon definitions
  weapon_def.c    <- Turn content rows into weapon definitions
  game.c          <- the demo window
assets/content.txt
tests/pipeline_doc_test.c
```

`textfile.h`, `textfile.c` come unchanged from [Lesson 0x1B](chapter-0x1B-tiled-basics.md), which prints and explains every line, so they are not printed again here. Copy them into `src/`.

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
// src/enemy_def.h
#ifndef ENEMY_DEF_H
#define ENEMY_DEF_H

#include "content.h"
#include <stdbool.h>

/**
 * @brief An enemy definition
 */
typedef struct {
  char name[CONTENT_TEXT]; // Enemy name.
  int hp;                  // Hit points.
} enemy_def_t;

/**
 * @brief Build one enemy from a content row
 *
 * @param e row, may be NULL
 * @param out receives the enemy
 * @return true for an enemy row with a value above zero
 */
bool enemy_from_entry(const content_entry_t *e, enemy_def_t *out);

/**
 * @brief Build every enemy of a table, only when the whole table is valid
 *
 * @param t table
 * @param out receives the enemies
 * @param max capacity of out
 * @return number built, 0 when validation fails
 */
int enemy_defs_from(const content_table_t *t, enemy_def_t *out, int max);

#endif // ENEMY_DEF_H
```

```c
// src/enemy_def.c
#include "enemy_def.h"
#include "validate.h"
#include <stdio.h>

bool enemy_from_entry(const content_entry_t *e, enemy_def_t *out) {
  if (e == NULL || out == NULL || e->kind != CONTENT_ENEMY || e->value <= 0)
    return false;
  snprintf(out->name, CONTENT_TEXT, "%s", e->name);
  out->hp = e->value;
  return true;
}

int enemy_defs_from(const content_table_t *t, enemy_def_t *out, int max) {
  int n = 0;
  int rows = content_validate(t).ok ? t->count : 0;
  for (int i = 0; i < rows && n < max; ++i)
    if (enemy_from_entry(content_get(t, i), &out[n]))
      n++;
  return n;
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
// src/pipeline_doc.h
#ifndef PIPELINE_DOC_H
#define PIPELINE_DOC_H

#include "content.h"
#include "validate.h"
#include <stdbool.h>
#include <stddef.h>

// Number of pipeline steps.
#define PIPELINE_STEPS 4

/**
 * @brief Pipeline report
 */
typedef struct {
  bool done[PIPELINE_STEPS]; // Whether each step ran and passed.
  int loaded;                // Rows loaded.
  int valid;                 // 1 when valid.
  int items;                 // Item count.
  int enemies;               // Enemy count.
  int weapons;               // Weapon count.
  int levels;                // Level count.
  int converted;             // Rows turned into typed definitions.
  size_t bytes;              // Size of the bundle in bytes.
} pipeline_report_t;

/**
 * @brief Count what a table holds
 *
 * @param t table
 * @param r validation result
 * @return report with the counts, no step marked done
 */
pipeline_report_t pipeline_report(const content_table_t *t,
                                  const validate_result_t *r);

/**
 * @brief Run every step in order, stopping at the first failure
 *
 * @param t receives the table
 * @param text content text
 * @return report
 */
pipeline_report_t pipeline_run(content_table_t *t, const char *text);

/**
 * @brief Step name by index
 *
 * @param index index
 * @return name, or "unknown" when out of range
 */
const char *pipeline_step_name(int index);

/**
 * @brief Number of steps
 *
 * @param none
 * @return count
 */
int pipeline_step_count(void);

#endif // PIPELINE_DOC_H
```

```c
// src/pipeline_doc.c
#include "pipeline_doc.h"
#include "bundle.h"
#include "content_load.h"
#include "enemy_def.h"
#include "level_def.h"
#include "pack_io.h"
#include "weapon_def.h"

/**
 * @brief Count the rows of every kind
 *
 * @param rep report
 * @param t table
 * @return none
 */
static void count_kinds(pipeline_report_t *rep, const content_table_t *t) {
  rep->items = content_count_kind(t, CONTENT_ITEM);
  rep->enemies = content_count_kind(t, CONTENT_ENEMY);
  rep->weapons = content_count_kind(t, CONTENT_WEAPON);
  rep->levels = content_count_kind(t, CONTENT_LEVEL);
}

pipeline_report_t pipeline_report(const content_table_t *t,
                                  const validate_result_t *r) {
  pipeline_report_t rep = {0};
  rep.loaded = t->count;
  rep.valid = r->ok ? 1 : 0;
  count_kinds(&rep, t);
  return rep;
}

/**
 * @brief Build every typed definition
 *
 * @param t valid table
 * @return number of definitions built
 */
static int convert(const content_table_t *t) {
  weapon_def_t weapons[CONTENT_MAX];
  enemy_def_t enemies[CONTENT_MAX];
  level_def_t levels[CONTENT_MAX];
  int n = weapon_defs_from(t, weapons, CONTENT_MAX);
  n += enemy_defs_from(t, enemies, CONTENT_MAX);
  return n + level_defs_from(t, levels, CONTENT_MAX);
}

/**
 * @brief Pack the text and turn the package into bytes
 *
 * @param text content text
 * @return size in bytes, or 0 on failure
 */
static size_t bundle_size(const char *text) {
  static uint8_t bytes[PACK_FILE_MAX];
  static pack_t p;
  pack_init(&p);
  bool ok = bundle_add_text(&p, "content.txt", text);
  return ok ? pack_write(&p, bytes, sizeof(bytes)) : 0;
}

/**
 * @brief Run convert and bundle
 *
 * @param rep report of a valid table
 * @param t table
 * @param text content text
 * @return none
 */
static void run_rest(pipeline_report_t *rep, const content_table_t *t,
                     const char *text) {
  int typed = rep->weapons + rep->enemies + rep->levels;
  rep->converted = convert(t);
  rep->done[2] = rep->converted == typed;
  rep->bytes = rep->done[2] ? bundle_size(text) : 0;
  rep->done[3] = rep->bytes > 0;
}

/**
 * @brief Mark load and validate, then run the rest when both passed
 *
 * @param rep report with its counts
 * @param t table
 * @param text content text
 * @param load what the loader reported
 * @return none
 */
static void run_steps(pipeline_report_t *rep, const content_table_t *t,
                      const char *text, load_report_t load) {
  rep->done[0] = load.rows > 0 && load.bad == 0;
  rep->done[1] = rep->done[0] && rep->valid;
  if (rep->done[1])
    run_rest(rep, t, text);
}

pipeline_report_t pipeline_run(content_table_t *t, const char *text) {
  content_init(t);
  load_report_t load = content_load_report(t, text);
  validate_result_t v = content_validate(t);
  pipeline_report_t rep = pipeline_report(t, &v);
  run_steps(&rep, t, text, load);
  return rep;
}

const char *pipeline_step_name(int index) {
  const char *steps[PIPELINE_STEPS] = {"load", "validate", "convert", "bundle"};
  if (index < 0 || index >= PIPELINE_STEPS)
    return "unknown";
  return steps[index];
}

int pipeline_step_count(void) { return PIPELINE_STEPS; }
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
// src/weapon_def.h
#ifndef WEAPON_DEF_H
#define WEAPON_DEF_H

#include "content.h"
#include <stdbool.h>

/**
 * @brief A weapon definition
 */
typedef struct {
  char name[CONTENT_TEXT]; // Weapon name.
  int damage;              // Damage per shot.
} weapon_def_t;

/**
 * @brief Build one weapon from a content row
 *
 * @param e row, may be NULL
 * @param out receives the weapon
 * @return true for a weapon row with a value above zero
 */
bool weapon_from_entry(const content_entry_t *e, weapon_def_t *out);

/**
 * @brief Build every weapon of a table, only when the whole table is valid
 *
 * @param t table
 * @param out receives the weapons
 * @param max capacity of out
 * @return number built, 0 when validation fails
 */
int weapon_defs_from(const content_table_t *t, weapon_def_t *out, int max);

#endif // WEAPON_DEF_H
```

```c
// src/weapon_def.c
#include "weapon_def.h"
#include "validate.h"
#include <stdio.h>

bool weapon_from_entry(const content_entry_t *e, weapon_def_t *out) {
  if (e == NULL || out == NULL || e->kind != CONTENT_WEAPON || e->value <= 0)
    return false;
  snprintf(out->name, CONTENT_TEXT, "%s", e->name);
  out->damage = e->value;
  return true;
}

int weapon_defs_from(const content_table_t *t, weapon_def_t *out, int max) {
  int n = 0;
  int rows = content_validate(t).ok ? t->count : 0;
  for (int i = 0; i < rows && n < max; ++i)
    if (weapon_from_entry(content_get(t, i), &out[n]))
      n++;
  return n;
}
```

```c
// src/game.c
#include "content.h"
#include "content_load.h"
#include "game.h"
#include "pipeline_doc.h"
#include "raylib.h"

// Title shown at the top of the window.
#define TITLE "Document the Pipeline"
// Key help shown at the bottom.
#define KEYS "R run again  Esc quit"

// Content file, relative to the lesson folder.
#define CONTENT_PATH "assets/content.txt"

// The table and the report of the last run.
static content_table_t table;
static pipeline_report_t report;

/**
 * @brief Read the file and run every step
 *
 * @param none
 * @return none
 */
static void run(void) {
  char text[CONTENT_FILE_MAX];
  bool read = content_read_file(CONTENT_PATH, text, sizeof(text));
  report = pipeline_run(&table, read ? text : NULL);
}

/**
 * @brief Run again when R is pressed
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_R))
    run();
}

/**
 * @brief Draw one step
 *
 * @param i step index
 * @return none
 */
static void draw_step(int i) {
  int y = 100 + i * 34;
  DrawText(TextFormat("%d  %s", i + 1, pipeline_step_name(i)), 40, y, 20,
           DARKGRAY);
  DrawText(report.done[i] ? "done" : "stopped", 220, y, 20,
           report.done[i] ? DARKGREEN : MAROON);
}

/**
 * @brief Draw one number with its label
 *
 * @param i position in the list
 * @param label label
 * @param n number
 * @return none
 */
static void draw_count(int i, const char *label, int n) {
  int x = 40 + i / 4 * 300, y = 260 + i % 4 * 28;
  DrawText(TextFormat("%s: %d", label, n), x, y, 20, DARKGRAY);
}

/**
 * @brief Draw the numbers of the run
 *
 * @param none
 * @return none
 */
static void draw_counts(void) {
  draw_count(0, "items", report.items);
  draw_count(1, "enemies", report.enemies);
  draw_count(2, "weapons", report.weapons);
  draw_count(3, "levels", report.levels);
  draw_count(4, "converted", report.converted);
  draw_count(5, "bundle bytes", (int)report.bytes);
}

/**
 * @brief Draw every step and the numbers
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < pipeline_step_count(); ++i)
    draw_step(i);
  draw_counts();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xBB");
  run();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xBB-document-the-pipeline
make run
```

Four steps with `done` in green, and below them the counts 2, 2, 2, 3, then `converted: 7` and `bundle bytes: 177`.

## Line by line

### `pipeline_report_t`

`done` is an array with one yes or no per step. The rest are the numbers from above.

### `pipeline_run`

```c
pipeline_report_t pipeline_run(content_table_t *t, const char *text) {
  content_init(t);
  load_report_t load = content_load_report(t, text);
  validate_result_t v = content_validate(t);
  pipeline_report_t rep = pipeline_report(t, &v);
  run_steps(&rep, t, text, load);
  return rep;
}
```

The table is emptied, the text loaded, the table checked. `pipeline_report` counts. Then `run_steps` decides how far the run gets. The caller receives both the filled table and the report.

### `run_steps`

```c
static void run_steps(pipeline_report_t *rep, const content_table_t *t,
                      const char *text, load_report_t load) {
  rep->done[0] = load.rows > 0 && load.bad == 0;
  rep->done[1] = rep->done[0] && rep->valid;
  if (rep->done[1])
    run_rest(rep, t, text);
}
```

Step 0 is done when there are rows and no bad line. Step 1 needs step 0 *and* a valid table. Only then do the last two steps run. Because the report started with zeros, a step that did not run says "not done" without extra code.

### `run_rest`

```c
static void run_rest(pipeline_report_t *rep, const content_table_t *t,
                     const char *text) {
  int typed = rep->weapons + rep->enemies + rep->levels;
  rep->converted = convert(t);
  rep->done[2] = rep->converted == typed;
  rep->bytes = rep->done[2] ? bundle_size(text) : 0;
  rep->done[3] = rep->bytes > 0;
}
```

`typed` is the number of rows that *should* be converted: 2 weapons + 2 enemies + 3 levels = 7. If a weapon has the damage 0, the table is still valid, but `weapon_from_entry` refuses the row. Then 6 is not 7, and the step is not done. This is a mistake that neither the loader nor the validator can see.

### `convert`

```c
static int convert(const content_table_t *t) {
  weapon_def_t weapons[CONTENT_MAX];
  enemy_def_t enemies[CONTENT_MAX];
  level_def_t levels[CONTENT_MAX];
  int n = weapon_defs_from(t, weapons, CONTENT_MAX);
  n += enemy_defs_from(t, enemies, CONTENT_MAX);
  return n + level_defs_from(t, levels, CONTENT_MAX);
}
```

The three functions of Lessons `0xB8`, `0xB9` and `0xBA` are called, and their counts added. The definitions are thrown away here, because the report only needs to know whether it works.

### `bundle_size`

```c
static size_t bundle_size(const char *text) {
  static uint8_t bytes[PACK_FILE_MAX];
  static pack_t p;
  pack_init(&p);
  bool ok = bundle_add_text(&p, "content.txt", text);
  return ok ? pack_write(&p, bytes, sizeof(bytes)) : 0;
}
```

The text is really packed and really turned into bytes. 0 means failure.

### `pipeline_step_name`

```c
const char *pipeline_step_name(int index) {
  const char *steps[PIPELINE_STEPS] = {"load", "validate", "convert", "bundle"};
  if (index < 0 || index >= PIPELINE_STEPS)
    return "unknown";
  return steps[index];
}
```

The names have one home. The window, the test and this chapter use the same four words.

## Under the hood

- **Documentation next to code** has the best chance to stay right. Documentation *made by* code cannot be wrong about what was run.
- **A report is a value.** It has no pointers, so it can be copied, compared or written to a log.
- **Order of the checks.** The cheapest and most basic come first. Checking definitions of rows that did not load would only produce confusing messages.
- **In a team** such a report runs on a server after every change. If a step is not done, the author gets a message.

## Testing

`make test` runs `tests/pipeline_doc_test.c`:

- rows and kinds are counted, and the names of the steps are fixed
- a good text gets through all four steps, with 2 definitions and the exact number of bytes
- a bad line stops the run at step 1, and nothing after it is done
- a duplicate name stops it at step 2
- a weapon with 0 damage stops it at step 3

## Common mistakes

- **No pipeline name.** Steps become folklore.
- **No report.** Failures are mysterious.
- **Manual counts.** Reports drift.
- **Hidden workflow.** New content breaks.
- **No tests.** Step names change silently.
- **Mixing report and game.** Modules tangle.
- **No validation in report.** Bad data looks fine.
- **Undocumented format.** Tools guess.

## Checkpoint

1. `make test` ends without an error.
2. `make run` shows four times `done`.
3. Change `weapon pistol 12` to `weapon pistol 0` and press `R`. `load` and `validate` are done, `convert` and `bundle` are not, and `converted` is 6.
4. Undo it and press `R`.

## Exercises

1. The text has one bad line and one duplicate name. Which step is the first that is not done?
2. Add the message of the validator to the report.
3. Add a step "maps" that uses `level_map_check`.
4. Print the report to the terminal as a Markdown table.
5. Measure how long each step takes.

## Answers

1. `load`. The validator is not reached.
2. Add `const char *error;` and copy `r->error` in `pipeline_report`.
3. Raise `PIPELINE_STEPS` to 5, add the name, and set `done` when every level has the verdict "ok".
4. Loop over the steps with `printf("| %s | %s |\n", ...)`.
5. Read `GetTime()` before and after each step and keep the differences in an array next to `done`.

## What you learned

- The pipeline has four steps, and each depends on the one before.
- A step counts as done only if it was run and succeeded.
- The first open step shows where to look.
- Converting finds mistakes that loading and validating cannot see.
- A report made by the program stays true.

## Next

[Lesson 0xBC - Content Tooling Review](chapter-0xBC-content-tooling-review.md): a strict yes or no for a content file.
