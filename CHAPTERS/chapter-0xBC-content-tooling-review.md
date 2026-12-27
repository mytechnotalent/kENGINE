# Lesson 0xBC - Content Tooling Review

> **Before you start:** [Lesson 0xBB - Document the Pipeline](chapter-0xBB-document-the-pipeline.md)
>
> **Goal:** review a content file with a checklist, and give one clear verdict: may it ship or not?
>
> **Files:** [`lessons/0xBC-content-tooling-review/`](../lessons/0xBC-content-tooling-review/)

Controls: `Space` switches between a good and a broken file, `Esc` quits.

By the end you will be able to explain why one failed check makes the whole verdict "bad", why the text is compared after its trip through the package, and what a count tells you that a green tick does not.

## What you need

- Lesson `0xBB` (document the pipeline) finished
- `clang-format` for the format check

## Before take-off

A pilot goes through a **checklist** before every flight, even after a thousand flights. Not "the plane looks fine", but one question after another, each with yes or no. One "no" and the plane stays on the ground.

Our checklist for a content file has three questions:

| Check | Question |
| --- | --- |
| loaded | did *every* line become a row? |
| valid | does the table follow the rules? |
| bundled | does the text come out of a package exactly as it went in? |

The **verdict** is good only if all three are.

## Every line, not some lines

"Loaded" could also mean "at least one row". An earlier version of this lesson had that idea, together with a loader that did not know the word `level`. The result: the level row disappeared, and the checklist was green. A checklist that says yes to missing content is worse than none, because people rely on it.

So one bad line is enough for "bad", and the number of rows is shown as well. If you wrote 9 lines and it says 8, you know something without any tick.

## Two files

`assets/content.txt` is good. `assets/broken.txt` is the same with one letter missing: `enmy brute 90` in line 5.

## New words

| Word | Meaning |
| --- | --- |
| review | check the whole workflow |
| checklist | a list of pass/fail checks |
| pipeline | ordered steps |
| gate | block bad data |
| bundle | packaged content |
| validate | check rules |
| ready | all checks passed |
| verdict | the final answer after all checks |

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
  pack_io.h       <- Turn a package into bytes and back
  pack_io.c       <- Read and write packages as bytes
  pack.h          <- Named blobs held in one block of memory
  pack.c          <- Named blobs held in one block of memory
  review.h        <- A checklist for one content text
  review.c        <- A checklist for one content text
  textfile.h      <- Header for bounded file and string helpers
  textfile.c      <- Bounded file and string helpers
  validate.h      <- Header for content validation
  validate.c      <- Content validation
  game.c          <- the demo window
assets/broken.txt
assets/content.txt
tests/review_test.c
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
#include "content_load.h"
#include "game.h"
#include "raylib.h"
#include "review.h"
#include <stddef.h>

// Title shown at the top of the window.
#define TITLE "Tooling Review"
// Key help shown at the bottom.
#define KEYS "Space switch file  Esc quit"

// The two files to review; the second has a typing mistake on purpose.
static const char *const paths[] = {"assets/content.txt", "assets/broken.txt"};

// The file shown, its review and the verdict.
static int shown;
static review_t rev;
static bool passed;

/**
 * @brief Review the file that is shown
 *
 * @param none
 * @return none
 */
static void review(void) {
  char text[CONTENT_FILE_MAX];
  bool read = content_read_file(paths[shown], text, sizeof(text));
  passed = review_run(&rev, read ? text : NULL);
}

/**
 * @brief Switch files when Space is pressed
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (!IsKeyPressed(KEY_SPACE))
    return;
  shown = 1 - shown;
  review();
}

/**
 * @brief Draw one check
 *
 * @param label name of the check
 * @param ok result
 * @param y top
 * @return none
 */
static void draw_check(const char *label, bool ok, int y) {
  DrawText(label, 40, y, 20, DARKGRAY);
  DrawText(ok ? "ok" : "bad", 220, y, 20, ok ? DARKGREEN : MAROON);
}

/**
 * @brief Draw the checklist
 *
 * @param none
 * @return none
 */
static void draw_checks(void) {
  draw_check("loaded", rev.loaded, 150);
  draw_check("valid", rev.valid, 180);
  draw_check("bundled", rev.bundled, 210);
  draw_check("verdict", passed, 260);
}

/**
 * @brief Draw the file name, the checklist and the numbers
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  DrawText(paths[shown], 40, 100, 20, DARKBLUE);
  draw_checks();
  DrawText(TextFormat("rows %d  first bad line %d", rev.count, rev.bad_line),
           40, 310, 20, DARKGRAY);
  DrawText(rev.error, 40, 340, 20, DARKGRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xBC");
  review();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xBC-content-tooling-review
make run
```

The good file shows four times `ok` and `rows 9  first bad line 0`. Press `Space`: `loaded` and `verdict` are `bad`, and the last lines say `rows 8  first bad line 5`. `valid` stays `ok`, because the eight rows that did load break no rule.

## Line by line

### `review_run`

```c
bool review_run(review_t *out, const char *text) {
  content_table_t t = {.count = 0};
  check_lines(out, &t, text);
  check_table(out, &t);
  out->bundled = bundle_ok(text);
  return out->loaded && out->valid && out->bundled;
}
```

Three checks, three results. All of them run, even if the first one fails, because the author wants the whole list. Only the last line joins them with "and".

### `check_lines`

```c
static void check_lines(review_t *out, content_table_t *t, const char *text) {
  load_report_t load = content_load_report(t, text);
  out->loaded = load.rows > 0 && load.bad == 0;
  out->count = load.rows;
  out->bad_line = load.first_bad;
}
```

`load.bad == 0` is the strict part. The number of rows and the first bad line go into the result for the screen.

### `check_table`

```c
static void check_table(review_t *out, const content_table_t *t) {
  validate_result_t v = content_validate(t);
  out->valid = v.ok;
  out->error = v.error;
}
```

The validator of Lesson `0xB1` gives a yes or no and a message.

### `round_trip`

```c
static bool round_trip(pack_t *out, const char *text) {
  static uint8_t bytes[PACK_FILE_MAX];
  pack_init(out);
  if (!bundle_add_text(out, CONTENT_ENTRY, text))
    return false;
  size_t n = pack_write(out, bytes, sizeof(bytes));
  return n > 0 && pack_read(out, bytes, n);
}
```

Pack the text, turn the package into bytes, read the bytes back. `pack_read` checks every length on the way.

### `bundle_ok`

```c
static bool bundle_ok(const char *text) {
  static pack_t p;
  char copy[CONTENT_FILE_MAX];
  if (!round_trip(&p, text))
    return false;
  bool out = bundle_get_text(&p, CONTENT_ENTRY, copy, sizeof(copy));
  return out && strcmp(copy, text) == 0;
}
```

It is not enough that a package came back. `strcmp` compares the text that came out with the text that went in, letter by letter. If the package stored zeros instead of the text, the lengths would all be right, and only this comparison would notice.

If the text is `NULL`, `round_trip` returns `false` before `strcmp` is reached.

### `review` in the demo

```c
static void review(void) {
  char text[CONTENT_FILE_MAX];
  bool read = content_read_file(paths[shown], text, sizeof(text));
  passed = review_run(&rev, read ? text : NULL);
}
```

A file that cannot be read is reviewed as "no text", and every check says "bad".

## Under the hood

- **Three independent answers.** `valid` can be good while `loaded` is bad. The combination tells you where to look.
- **`static` package and bytes.** Both are about 65 KiB and would be too much for the stack in some environments.
- **As a tool.** Replace the window by a `main` that returns 0 or 1, and a script can refuse to build the game from bad content. That is how most studios use such checks.
- **What a review cannot see.** Whether a brute with 90 hit points is fun. For that somebody has to play.

## Testing

`make test` runs `tests/review_test.c`:

- one good row passes, one bad line fails
- item, weapon and level rows are all counted: 3 of 3
- a bad line between two good ones fails and is named as line 2, although two rows were loaded
- the real file passes with 9 rows, the broken one names line 5
- no text at all fails all three checks

## Common mistakes

- **No end-to-end check.** Parts pass, whole fails.
- **Hidden failures.** No checklist.
- **Skipping bundle step.** Shipping breaks.
- **Skipping validation.** Bad data ships.
- **No tests.** Regressions hide.
- **Mixing review and game.** Modules tangle.
- **No counts.** Empty content slips by.
- **No review step.** Tools drift.

## Checkpoint

1. `make test` ends without an error.
2. Press `Space` in the demo. The verdict must become `bad` with line 5.
3. Open `assets/broken.txt` and count to line 5. The comment is line 1.
4. Repair the word and start again. Both files are now good. Undo it, because a test needs the mistake.

## Exercises

1. A file has the row `item medkit 25` twice. What do the three checks say?
2. Show all bad line numbers, not only the first.
3. Turn the review into a command line tool that returns 1 for a bad file.
4. Add a check "maps" with `level_map_check` from Lesson `0xBA`.
5. Warn when the table is nearly full.

## Answers

1. loaded ok, valid bad (`duplicate name`), bundled ok. The verdict is bad.
2. Keep an array of 8 numbers in `load_report_t` and fill it in `note_bad`.
3. A `main` that reads `argv[1]` with `content_read_file`, calls `review_run`, prints the result and returns `ok ? 0 : 1`.
4. Copy `level_map`, `level_def` and `schema` and add a fourth field to `review_t`.
5. `rev.count >= CONTENT_MAX - 2` draws an orange line.

## What you learned

- A checklist asks one clear question at a time.
- One "no" makes the verdict "no".
- "Loaded" means every line, not some lines.
- A round trip is proved by comparing the content.
- Show counts next to ticks, because numbers reveal what is missing.

## Next

[Lesson 0xBD - Campaign Content](chapter-0xBD-campaign-content.md): the level rows become a campaign.
