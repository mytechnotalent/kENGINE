# Lesson 0xB7 - Content Milestone

> **Before you start:** [Lesson 0xB6 - Content Bundle](chapter-0xB6-content-bundle.md)
>
> **Goal:** finish block 23: one owner that packs the content, reads it back, checks it, puts it into use and follows every change of the file.
>
> **Files:** [`lessons/0xB7-content-milestone/`](../lessons/0xB7-content-milestone/)

Controls: edit and save `assets/content.txt` while the window is open, `S` writes `build/content.kpk`, `Esc` quits.

By the end you will be able to draw the path of a line of text from the file to the table, explain which step can stop it, and say what the game has in its hands after a failure.

## What you need

- Lessons `0xB0` to `0xB6` finished
- `clang-format` for the format check

## The assembly line

In a bottling plant a bottle passes stations: wash, fill, close, inspect. A bad bottle is taken off, and the ones already sold are not affected. Our content passes stations too:

```text
content.txt -> bundle -> bytes -> read back -> load -> validate -> in use
               0xB6      0xB5     0xB5         0xB2    0xB1        0xB3
```

Such a chain is called a **pipeline**. Every station was one lesson. This **milestone** connects them.

Why pack the text and unpack it again before loading it? Because the finished game will ship the package, not the text file. If the author always goes through the package, a mistake in the packing shows up today on the author's screen, and not later on the player's.

## Two ways in

| Function | Used when | After a failure |
| --- | --- | --- |
| `tooling_build` | starting fresh | nothing is loaded, `tooling_ready` is false |
| `tooling_update` | the file has changed | the old content stays in use |

Both answer `false` for bad content, and `tooling_error` says why.

## New words

| Word | Meaning |
| --- | --- |
| pipeline | steps that transform data |
| milestone | a lesson that integrates pieces |
| bundle | packaged content bytes |
| load | parse bytes into rows |
| validate | check rows against rules |
| gate | block bad data from use |
| ready | safe to use |
| station | one step of a pipeline |
| ship | deliver the finished files to players |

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
  reload.h        <- Swap in new content only when it is good
  reload.c        <- Swap in new content only when it is good
  textfile.h      <- Header for bounded file and string helpers
  textfile.c      <- Bounded file and string helpers
  tooling.h       <- The whole content pipeline behind one owner
  tooling.c       <- The whole content pipeline behind one owner
  validate.h      <- Header for content validation
  validate.c      <- Content validation
  game.c          <- the demo window
assets/content.txt
tests/tooling_test.c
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
static const char *const kind_names[CONTENT_KINDS] = {"item", "enemy",
                                                      "weapon"};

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
// src/reload.h
#ifndef RELOAD_H
#define RELOAD_H

#include "content.h"
#include <stdbool.h>

/**
 * @brief Hot reload state
 */
typedef struct {
  unsigned version;  // Version now in use, 0 before the first load.
  unsigned seen;     // Last version tried, good or bad.
  int loaded;        // Rows in use.
  int reloads;       // Successful loads.
  int bad_line;      // Line that failed, 0 when none.
  const char *error; // Result of the last try.
} reload_state_t;

/**
 * @brief Start reload state
 *
 * @param r state
 * @return none
 */
void reload_init(reload_state_t *r);

/**
 * @brief Mix a file's time and size into one version number
 *
 * @param mod_time modification time in seconds
 * @param size size in bytes
 * @return version, never 0
 */
unsigned reload_stamp(long mod_time, long size);

/**
 * @brief Load content if the version changed, keeping the old table on any
 * error
 *
 * @param r state
 * @param t table to replace
 * @param text new source text
 * @param version version of the text, not 0
 * @return true when the table was replaced
 */
bool reload_apply(reload_state_t *r, content_table_t *t, const char *text,
                  unsigned version);

#endif // RELOAD_H
```

```c
// src/reload.c
#include "reload.h"
#include "content_load.h"
#include "validate.h"

void reload_init(reload_state_t *r) {
  *r = (reload_state_t){0, 0, 0, 0, 0, "nothing loaded"};
}

unsigned reload_stamp(long mod_time, long size) {
  unsigned v = (unsigned)mod_time * 31u + (unsigned)size;
  return v != 0 ? v : 1;
}

/**
 * @brief Parse and validate new text into a spare table
 *
 * @param r state, receives the error
 * @param next spare empty table
 * @param text new source text
 * @return true when every line and the whole table are good
 */
static bool check_next(reload_state_t *r, content_table_t *next,
                       const char *text) {
  load_report_t rep = content_load_report(next, text);
  validate_result_t v = content_validate(next);
  r->bad_line = rep.first_bad;
  r->error = rep.bad > 0 ? "bad line" : v.error;
  return rep.bad == 0 && v.ok;
}

/**
 * @brief Replace the table in use
 *
 * @param r state
 * @param t table to replace
 * @param next checked table
 * @param version version of the new content
 * @return none
 */
static void commit(reload_state_t *r, content_table_t *t,
                   const content_table_t *next, unsigned version) {
  *t = *next;
  r->version = version;
  r->loaded = next->count;
  r->reloads++;
}

/**
 * @brief Try one new version and swap it in when it is good
 *
 * @param r state
 * @param t table to replace
 * @param text new source text
 * @param version version of the text
 * @return true when the table was replaced
 */
static bool try_version(reload_state_t *r, content_table_t *t, const char *text,
                        unsigned version) {
  content_table_t next = {.count = 0};
  bool good = check_next(r, &next, text);
  if (good)
    commit(r, t, &next, version);
  return good;
}

bool reload_apply(reload_state_t *r, content_table_t *t, const char *text,
                  unsigned version) {
  if (version == r->seen)
    return false;
  r->seen = version;
  return try_version(r, t, text, version);
}
```

```c
// src/tooling.h
#ifndef TOOLING_H
#define TOOLING_H

#include "content.h"
#include "pack.h"
#include "reload.h"
#include "validate.h"
#include <stdbool.h>

/**
 * @brief Content tooling state
 */
typedef struct {
  pack_t bundle;            // Package that holds the content text.
  content_table_t table;    // Loaded table.
  validate_result_t result; // Validation result of the table in use.
  reload_state_t reload;    // Which version is in use.
} tooling_t;

/**
 * @brief Start with nothing loaded, which is not ready
 *
 * @param t state
 * @return none
 */
void tooling_init(tooling_t *t);

/**
 * @brief Build everything from text, forgetting what was loaded before
 *
 * @param t state
 * @param text content text
 * @return true on success
 */
bool tooling_build(tooling_t *t, const char *text);

/**
 * @brief Send a changed text through the pipeline, keeping the old content on
 * any error
 *
 * @param t state
 * @param text content text
 * @param version version of the text, not 0
 * @return true when the content was replaced
 */
bool tooling_update(tooling_t *t, const char *text, unsigned version);

/**
 * @brief Whether checked content is loaded
 *
 * @param t state
 * @return true when ready
 */
bool tooling_ready(const tooling_t *t);

/**
 * @brief Why the last text was accepted or refused
 *
 * @param t state
 * @return message, "ok" when it was accepted
 */
const char *tooling_error(const tooling_t *t);

#endif // TOOLING_H
```

```c
// src/tooling.c
#include "tooling.h"
#include "bundle.h"
#include "content_load.h"
#include "pack_io.h"

// Entry name of the content text.
#define CONTENT_ENTRY "content.txt"

void tooling_init(tooling_t *t) {
  pack_init(&t->bundle);
  content_init(&t->table);
  t->result = content_validate(&t->table);
  reload_init(&t->reload);
}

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
 * @brief Unpack the text and load the table from it
 *
 * @param t state
 * @param p package read back from bytes
 * @param version version of the text
 * @return true when the table was replaced
 */
static bool load_packed(tooling_t *t, const pack_t *p, unsigned version) {
  char text[CONTENT_FILE_MAX];
  if (!bundle_get_text(p, CONTENT_ENTRY, text, sizeof(text)))
    return false;
  return reload_apply(&t->reload, &t->table, text, version);
}

/**
 * @brief Put a checked package and its table into use
 *
 * @param t state
 * @param next checked package
 * @return none
 */
static void commit(tooling_t *t, const pack_t *next) {
  t->bundle = *next;
  t->result = content_validate(&t->table);
}

/**
 * @brief Run one new text through every step
 *
 * @param t state
 * @param text content text
 * @param version version of the text
 * @return true when the content was replaced
 */
static bool run_steps(tooling_t *t, const char *text, unsigned version) {
  static pack_t next;
  t->reload.error = "text does not fit in the package";
  bool ok = round_trip(&next, text) && load_packed(t, &next, version);
  if (ok)
    commit(t, &next);
  return ok;
}

bool tooling_update(tooling_t *t, const char *text, unsigned version) {
  return version != t->reload.seen && run_steps(t, text, version);
}

bool tooling_build(tooling_t *t, const char *text) {
  tooling_init(t);
  return tooling_update(t, text, 1);
}

bool tooling_ready(const tooling_t *t) {
  return t->result.ok && t->table.count > 0;
}

const char *tooling_error(const tooling_t *t) { return t->reload.error; }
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
#include "pack_io.h"
#include "raylib.h"
#include "tooling.h"

// Title shown at the top of the window.
#define TITLE "Content Milestone"
// Key help shown at the bottom.
#define KEYS                                                                   \
  "Edit assets/content.txt and save  S ship build/content.kpk  Esc quit"

// Content file, relative to the lesson folder.
#define CONTENT_PATH "assets/content.txt"
// Package file written by the S key.
#define PACK_PATH "build/content.kpk"

// The pipeline and the answer to the last S key.
static tooling_t tool;
static const char *shipped = "not shipped yet";

/**
 * @brief Version of the content file as it is now
 *
 * @param none
 * @return version, or 0 when there is no file
 */
static unsigned file_version(void) {
  if (!FileExists(CONTENT_PATH))
    return 0;
  return reload_stamp(GetFileModTime(CONTENT_PATH),
                      GetFileLength(CONTENT_PATH));
}

/**
 * @brief Send the file through the pipeline
 *
 * @param version version of the file
 * @return none
 */
static void reload(unsigned version) {
  char text[CONTENT_FILE_MAX];
  if (content_read_file(CONTENT_PATH, text, sizeof(text)))
    tooling_update(&tool, text, version);
}

/**
 * @brief Load the file for the first time
 *
 * @param none
 * @return none
 */
static void setup(void) {
  tooling_init(&tool);
  reload(file_version());
}

/**
 * @brief Write the package when content is ready
 *
 * @param none
 * @return none
 */
static void ship(void) {
  bool ok = tooling_ready(&tool) && pack_save(&tool.bundle, PACK_PATH);
  shipped = ok ? "shipped" : "could not ship";
}

/**
 * @brief Watch the file and the S key
 *
 * @param none
 * @return none
 */
static void update(void) {
  unsigned version = file_version();
  if (version != 0 && version != tool.reload.seen)
    reload(version);
  if (IsKeyPressed(KEY_S))
    ship();
}

/**
 * @brief Draw one row
 *
 * @param i row index
 * @return none
 */
static void draw_row(int i) {
  const content_entry_t *e = content_get(&tool.table, i);
  int y = 80 + i * 24;
  DrawText(content_kind_name(e->kind), 40, y, 20, MAROON);
  DrawText(e->name, 180, y, 20, DARKGRAY);
  DrawText(TextFormat("%d", e->value), 360, y, 20, DARKGRAY);
}

/**
 * @brief Draw the state of the pipeline
 *
 * @param none
 * @return none
 */
static void draw_status(void) {
  bool good = tool.reload.version == tool.reload.seen;
  const char *text = TextFormat("last try: %s, bad line %d",
                                tooling_error(&tool), tool.reload.bad_line);
  DrawText(text, 40, 340, 20, good ? DARKGREEN : MAROON);
  DrawText(TextFormat("reloads %d  package %s", tool.reload.reloads, shipped),
           40, 370, 20, DARKGRAY);
}

/**
 * @brief Draw the rows and the state
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < tool.table.count; ++i)
    draw_row(i);
  draw_status();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xB7");
  setup();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xB7-content-milestone
make run
```

Six rows appear with `last try: ok, bad line 0`. Edit the file: a good change shows at once, a bad one turns the line red and keeps the rows. Press `S`, and the text changes to `package shipped`.

## Line by line

### `tooling_t`

The struct holds the package, the table, the result of the last check of that table, and the reload state. A package is about 65 KiB, so a `tooling_t` belongs in a `static` variable.

### `tooling_init`

```c
void tooling_init(tooling_t *t) {
  pack_init(&t->bundle);
  content_init(&t->table);
  t->result = content_validate(&t->table);
  reload_init(&t->reload);
}
```

An empty table is checked right away. The answer is "empty table", so `tooling_ready` is `false` from the first moment. If `result` were left unset, `ready` would depend on whatever happened to be in memory.

### `tooling_build`

```c
bool tooling_build(tooling_t *t, const char *text) {
  tooling_init(t);
  return tooling_update(t, text, 1);
}
```

Clear everything, then treat the text as version 1. Because of the clearing, a failed build can never be confused with an earlier good one.

### `tooling_update` and `run_steps`

```c
bool tooling_update(tooling_t *t, const char *text, unsigned version) {
  return version != t->reload.seen && run_steps(t, text, version);
}
```

```c
static bool run_steps(tooling_t *t, const char *text, unsigned version) {
  static pack_t next;
  t->reload.error = "text does not fit in the package";
  bool ok = round_trip(&next, text) && load_packed(t, &next, version);
  if (ok)
    commit(t, &next);
  return ok;
}
```

A version already seen is skipped. Then the message is set to the reason that fits if the *next* step fails. If the text passes through the package but fails in the table, `reload_apply` writes a better message over it. `&&` runs the second step only if the first one worked.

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

Text into a package, package into bytes, bytes into another package. The table is later loaded from that second package, so it can only contain what survived the trip.

### `load_packed`

```c
static bool load_packed(tooling_t *t, const pack_t *p, unsigned version) {
  char text[CONTENT_FILE_MAX];
  if (!bundle_get_text(p, CONTENT_ENTRY, text, sizeof(text)))
    return false;
  return reload_apply(&t->reload, &t->table, text, version);
}
```

The text is taken out and handed to `reload_apply` from Lesson `0xB3`. That function builds a second table, checks lines and rules, and swaps only if all is good.

### `commit`

```c
static void commit(tooling_t *t, const pack_t *next) {
  t->bundle = *next;
  t->result = content_validate(&t->table);
}
```

Only now does the new package replace the old one, so package and table always belong together. That matters for the `S` key: it ships what you see.

### `ship` in the demo

```c
static void ship(void) {
  bool ok = tooling_ready(&tool) && pack_save(&tool.bundle, PACK_PATH);
  shipped = ok ? "shipped" : "could not ship";
}
```

Without checked content, nothing is written. Bad content cannot leave the building.

## Under the hood

- **Sizes.** The file has 112 bytes. The package adds 6 for the start, 5 for the lengths and 11 for the name `content.txt`: 134 bytes.
- **Limits.** A table holds 16 rows, and a content file at most 8190 bytes. Going over either limit gives an error, not a silent loss.
- **Two copies of the package** exist for a moment, the old and the new. That is the price for a swap that cannot fail halfway.
- **Adding a station**, for example a spell checker for names, means one more call in the chain and no change anywhere else.

## Testing

`make test` runs `tests/tooling_test.c`:

- good text is built, loaded and ready, and the bundle has one entry
- a bad line and a duplicate name fail
- a failed build after a good one is not ready
- an update replaces the content, a bad update keeps the old content and names line 1
- 16 rows, the most a table holds, pass through the package
- a text larger than a content file is refused

## Common mistakes

- **Skipping validation.** Bad content reaches the game.
- **No round trip.** Packaging bugs hide.
- **One giant function.** Steps become hard to test.
- **Mutating on failure.** Bad data leaks in.
- **No ready check.** Partial state is used.
- **Mixing IO and parsing.** Tests get harder.
- **No tests.** Pipeline regressions hide.
- **Skipping milestones.** Pieces never meet.

## Checkpoint

1. `make test` ends without an error.
2. `make run`, press `S`, then `wc -c build/content.kpk` prints 134.
3. Misspell a kind and save. The rows stay, and pressing `S` still ships the last good content.
4. Repair the line and save. `reloads` goes up by 1.

## Exercises

1. Which station stops `enemy imp -5`?
2. Show how many milliseconds an update takes.
3. Start from `build/content.kpk` when `content.txt` is missing.
4. Put a second file, the credits, into the same package.
5. Write a log line to the terminal for every update, good or bad.

## Answers

1. The loader (Lesson `0xB2`): `parse_value` refuses numbers below 0, so the line is bad.
2. Call `GetTime()` before and after and show the difference times 1000.
3. `pack_load`, then `bundle_get_text`, then `tooling_build` with that text.
4. A second `bundle_add_file` in `round_trip`. The table loader ignores entries it does not ask for.
5. In `reload`, print the result of `tooling_update` and `tooling_error` with `TraceLog`.

## What you learned

- A pipeline is a chain of small steps, each with its own tests.
- Loading through the package tests the package every day.
- A fresh build clears first, an update keeps the old content until the new one is good.
- "Ready" must be false before anything was loaded.
- Only checked content is shipped.
- Block 23 is complete.

## Next

[Lesson 0xB8 - Add a Weapon](chapter-0xB8-add-a-weapon.md): block 24 uses the pipeline to put real content into play.
