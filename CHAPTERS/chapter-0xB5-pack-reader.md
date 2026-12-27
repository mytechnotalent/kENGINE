# Lesson 0xB5 - Pack Reader

> **Before you start:** [Lesson 0xB4 - Content Packaging](chapter-0xB4-content-packaging.md)
>
> **Goal:** turn a package into bytes, save it as a file, and read it back without trusting a single number in it.
>
> **Files:** [`lessons/0xB5-pack-reader/`](../lessons/0xB5-pack-reader/)

Controls: `Esc` quits.

By the end you will be able to read a package file in a hex dump byte by byte, explain little-endian numbers, and say why every length is checked before it is used.

## What you need

- Lesson `0xB4` (content packaging) finished
- `clang-format` for the format check
- Optional: `xxd`, a tool that shows files as numbers. macOS has it, most Linux systems too.

## A letter to a stranger

In memory the package is a C struct. On disk it must be a row of bytes that another program, or our own next year, can understand. Turning a struct into bytes is called **serializing**, and the way back **deserializing**. Both sides need the same rules, the **file format**:

| Part | Bytes | Content |
| --- | --- | --- |
| magic | 4 | the letters `KPK2` |
| count | 2 | number of entries |
| *for each entry:* | | |
| name length | 1 | 1 to 31 |
| name | that many | without terminator |
| size | 4 | number of data bytes |
| data | that many | the file itself |

The **magic** says "this is a kENGINE package, version 2 of the format".

## Large numbers in small boxes

One byte holds 0 to 255. A size of 300 needs more. We split it: 300 = 1 x 256 + 44. The byte 44 is the small part and the byte 1 the large part. Writing the small part first is called **little-endian**. So 300 in four bytes is `2c 01 00 00` (44 is `2c` in base 16, called **hexadecimal** or hex).

## The real file

After `make run`, look at the package with `xxd build/content.kpk`. This is its output:

```text
00000000: 4b50 4b32 0200 0969 7465 6d73 2e74 7874  KPK2...items.txt
00000010: 1d00 0000 6974 656d 206d 6564 6b69 7420  ....item medkit 
00000020: 3235 0a69 7465 6d20 6172 6d6f 7220 3530  25.item armor 50
00000030: 0a0b 656e 656d 6965 732e 7478 741c 0000  ..enemies.txt...
00000040: 0065 6e65 6d79 2069 6d70 2033 300a 656e  .enemy imp 30.en
00000050: 656d 7920 6272 7574 6520 3930 0a         emy brute 90.
```

The left column counts bytes in hex, the middle shows the bytes, the right shows them as letters. Read it with the table:

| Bytes | Meaning |
| --- | --- |
| `4b 50 4b 32` | K P K 2, the magic |
| `02 00` | 2 entries |
| `09` | the first name has 9 letters |
| `69 74 65 6d 73 2e 74 78 74` | items.txt |
| `1d 00 00 00` | 1d is 1 x 16 + 13 = 29 bytes of data |
| `69 74 65 6d 20 ...` | "item medkit 25", a line break (`0a`), and so on |
| `0b` | the second name has 11 letters |
| ... `1c 00 00 00` | 1 x 16 + 12 = 28 bytes |

Count: 6 + (1 + 9 + 4 + 29) + (1 + 11 + 4 + 28) = 93 bytes, and `wc -c` says 93 as well.

## Do not trust the letter

A file can be damaged, cut off in a download, or made by somebody who wants to cause trouble. Suppose the size says 4 billion but only 20 bytes are left. A reader that believes it copies memory that is not part of the file. So before every step the question is: are there enough bytes left?

## New words

| Word | Meaning |
| --- | --- |
| serialize | turn data into bytes |
| deserialize | rebuild data from bytes |
| magic | fixed bytes that identify a format |
| little-endian | least significant byte first |
| round trip | write then read and compare |
| offset | current position in a buffer |
| hexadecimal | numbers in base 16, with the digits 0-9 and a-f |
| hex dump | the bytes of a file shown as hexadecimal numbers |
| trailing bytes | extra bytes after the end of the data |
| bounds check | is the place still inside the buffer? asked before reading |

## The code

```text
src/
  main.c     <- entry point
  game.h     <- window size and game_run
  pack_io.h  <- Turn a package into bytes and back
  pack_io.c  <- Read and write packages as bytes
  pack.h     <- Named blobs held in one block of memory
  pack.c     <- Named blobs held in one block of memory
  game.c     <- the demo window
assets/enemies.txt
assets/items.txt
tests/pack_io_test.c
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
// src/game.c
#include "game.h"
#include "pack.h"
#include "pack_io.h"
#include "raylib.h"

// Title shown at the top of the window.
#define TITLE "Pack Reader"
// Key help shown at the bottom.
#define KEYS "Esc quit"

// Package file written and read by this demo.
#define PACK_PATH "build/content.kpk"

// The package built from files and the one read back from disk.
static pack_t built;
static pack_t loaded;
// Whether the file was written, and whether it was read back.
static bool saved;
static bool was_read;

/**
 * @brief Copy one file into the package
 *
 * @param path file path
 * @return none
 */
static void add_file(const char *path) {
  int size = 0;
  unsigned char *bytes = LoadFileData(path, &size);
  if (bytes != NULL)
    pack_add(&built, GetFileName(path), bytes, (size_t)size);
  UnloadFileData(bytes);
}

/**
 * @brief Build a package, save it and load it again
 *
 * @param none
 * @return none
 */
static void setup(void) {
  pack_init(&built);
  add_file("assets/items.txt");
  add_file("assets/enemies.txt");
  saved = pack_save(&built, PACK_PATH);
  was_read = pack_load(&loaded, PACK_PATH);
}

/**
 * @brief Draw one directory row
 *
 * @param i entry index
 * @return none
 */
static void draw_entry(int i) {
  const pack_entry_t *e = pack_get(&loaded, i);
  int y = 110 + i * 34;
  DrawText(e->name, 40, y, 20, DARKGRAY);
  DrawText(TextFormat("offset %d", (int)e->offset), 260, y, 20, GRAY);
  DrawText(TextFormat("%d bytes", (int)e->size), 460, y, 20, MAROON);
}

/**
 * @brief Draw one result line
 *
 * @param label what was tried
 * @param ok result
 * @param y top
 * @return none
 */
static void draw_result(const char *label, bool ok, int y) {
  DrawText(label, 40, y, 20, DARKGRAY);
  DrawText(ok ? "yes" : "no", 260, y, 20, ok ? DARKGREEN : MAROON);
}

/**
 * @brief Draw the directory that came back from disk
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < loaded.count; ++i)
    draw_entry(i);
  DrawText(PACK_PATH, 40, 280, 20, DARKGRAY);
  draw_result("written to disk", saved, 310);
  draw_result("read back", was_read, 340);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xB5");
  setup();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xB5-pack-reader
make run
```

The window shows the directory that came back from disk, and `yes` for `written to disk` and for `read back`. The file `build/content.kpk` now exists.

## Line by line

### `put_le` and `get_le`

```c
static void put_le(uint8_t *buf, uint32_t v, int bytes) {
  for (int i = 0; i < bytes; ++i)
    buf[i] = (uint8_t)(v >> (8 * i));
}
```

`v >> (8 * i)` moves the number to the right by 0, 8, 16 and 24 bits, and `(uint8_t)` keeps the lowest 8. For 300: 300 >> 0 is 300, of which the lowest 8 bits are 44. 300 >> 8 is 1. Then 0 and 0. Result: 44, 1, 0, 0.

```c
static uint32_t get_le(const uint8_t *buf, int bytes) {
  uint32_t v = 0;
  for (int i = 0; i < bytes; ++i)
    v |= (uint32_t)buf[i] << (8 * i);
  return v;
}
```

The way back: 44, plus 1 moved left by 8 bits (256), gives 300. `|=` puts the pieces together. They never overlap, so it works like adding.

Why not copy the 4 bytes of the number directly? Because some computers store the large part first. With shifts, the file looks the same on every machine.

### `write_entry` and `copy_entry`

```c
static size_t write_entry(const pack_t *p, const pack_entry_t *e, uint8_t *buf,
                          size_t cap) {
  size_t nlen = strlen(e->name);
  size_t need = PACK_ENTRY + nlen + e->size;
  if (need <= cap)
    copy_entry(p, e, buf, nlen);
  return need <= cap ? need : 0;
}
```

```c
static void copy_entry(const pack_t *p, const pack_entry_t *e, uint8_t *buf,
                       size_t nlen) {
  put_le(buf, (uint32_t)nlen, 1);
  memcpy(buf + 1, e->name, nlen);
  put_le(buf + 1 + nlen, (uint32_t)e->size, 4);
  memcpy(buf + PACK_ENTRY + nlen, pack_data(p, e), e->size);
}
```

First the bytes needed are added up: 5 for the two lengths, the name, the data. For `items.txt` that is 5 + 9 + 29 = 43. Only if they fit are they written, and 0 means "did not fit". Then come name length, name, size, data, each at its own distance from the start.

### `write_entries` and `pack_write`

```c
static size_t write_entries(const pack_t *p, uint8_t *buf, size_t cap) {
  size_t off = PACK_HEADER;
  for (int i = 0; i < p->count && off > 0; ++i) {
    size_t n = write_entry(p, &p->entries[i], buf + off, cap - off);
    off = n > 0 ? off + n : 0;
  }
  return off;
}
```

`off` is the place in the buffer. It starts at 6, after magic and count, and moves on by the size of every entry. If one does not fit, `off` becomes 0 and the loop ends. The caller receives 0 and knows that the buffer is not usable.

### `name_length`

```c
static size_t name_length(const uint8_t *buf, size_t size, size_t off) {
  size_t nlen = off < size ? buf[off] : 0;
  bool whole = nlen < PACK_NAME && size - off >= PACK_ENTRY + nlen;
  return whole ? nlen : 0;
}
```

The first check when reading. Is there a byte to read at all (`off < size`)? Is the name shorter than 32? Are there enough bytes for name and size field? `size - off` is the number of bytes left, and it cannot go below 0 because of the first question. 0 means "not a good entry"; an empty name is not allowed either.

### `read_data`

```c
static size_t read_data(pack_t *p, const char *name, const uint8_t *buf,
                        size_t size, size_t at) {
  size_t len = get_le(buf + at, 4);
  size_t first = at + 4;
  bool ok = len <= size - first && pack_add(p, name, buf + first, len);
  return ok ? first + len : 0;
}
```

`first` is where the data begins. `len <= size - first` is the most important comparison of the lesson: the claimed length against what is really there. Writing `first + len <= size` instead could overflow on a machine with 32-bit sizes. Then `pack_add` has its own say: a double name or a full package is refused too.

### `read_entries` and `pack_read`

```c
static bool read_entries(pack_t *p, const uint8_t *buf, size_t size) {
  size_t off = PACK_HEADER;
  uint32_t count = get_le(buf + 4, 2);
  for (uint32_t i = 0; i < count && off > 0; ++i)
    off = read_entry(p, buf, size, off);
  return off == size;
}
```

After the last entry, `off` must be exactly the size of the file. One byte more and something is wrong, so the package is refused.

```c
bool pack_read(pack_t *p, const uint8_t *buf, size_t size) {
  pack_init(p);
  bool header = size >= PACK_HEADER && memcmp(buf, "KPK2", 4) == 0;
  if (header && read_entries(p, buf, size))
    return true;
  pack_init(p);
  return false;
}
```

If anything failed, the package is emptied. Otherwise a caller who forgets to look at the answer would work with half a package.

### `pack_save` and `pack_load`

```c
bool pack_save(const pack_t *p, const char *path) {
  static uint8_t buf[PACK_FILE_MAX];
  size_t n = pack_write(p, buf, sizeof(buf));
  return n > 0 && write_bytes(path, buf, n);
}
```

```c
bool pack_load(pack_t *p, const char *path) {
  static uint8_t buf[PACK_FILE_MAX + 1];
  size_t n = 0;
  pack_init(p);
  return pack_read_bytes(path, buf, sizeof(buf), &n) && pack_read(p, buf, n);
}
```

Bytes to disk and back. `pack_read_bytes` refuses a file larger than any package can be. The buffers are `static` because they are larger than 64 KiB.

## Under the hood

- **Why version 2 in the magic?** If the format changes, the number changes, and an old reader refuses the new file at once and does not misread it.
- **Signs of damage.** The reader finds wrong lengths, not wrong letters. A checksum, a number computed from all bytes, would find those too. Exercise 4 adds one.
- **`memcmp` or `strcmp`?** The magic has no terminator, so its four bytes are compared with `memcmp`.
- **`fclose` can fail.** A full disk may only be noticed when the last bytes are written. That is why its answer counts in `write_bytes`.

## Testing

`make test` runs `tests/pack_io_test.c`:

- a package survives the trip through memory, and count, names, sizes and every byte are compared, including a zero byte
- the same through a real file, and a missing file gives an empty package
- a wrong magic is refused, and a buffer of 4 bytes is too small to write to
- a package is cut off after 0, 1, 2, ... bytes: every one of these copies is refused and leaves an empty package
- one extra byte at the end is refused

The cutting test tries every possible length. It runs under the address sanitizer too, a tool that stops the program when it reads one byte too far.

## Common mistakes

- **No magic.** Random bytes look valid.
- **No bounds checks.** Bad lengths corrupt memory.
- **Trusting count.** Count can exceed buffer.
- **Endianness mismatch.** Bytes mean different numbers.
- **No round-trip test.** Format bugs hide.
- **Writing past capacity.** Buffer overflow.
- **Leaving half a package after a failure.** Empty it.
- **Ignoring extra bytes at the end.** They are a sign of damage.
- **No failure return.** Callers assume success.

## Checkpoint

1. `make test` ends without an error.
2. `make run`, then `wc -c build/content.kpk` prints 93.
3. `xxd build/content.kpk` prints the same lines as above.
4. Calculate the size of `enemies.txt` from the bytes `1c 00 00 00`.

## Exercises

1. Which four bytes store the size 4133?
2. Print the directory of a package file in a small command line program.
3. Which check refuses a file whose name length is 200?
4. Add a checksum of all data bytes at the end of the file.
5. Change one letter inside `build/content.kpk` with a hex editor. Does the reader notice?

## Answers

1. 4133 = 16 x 256 + 37, so `25 10 00 00` (37 is `25` in hex, 16 is `10`).
2. A `main` that calls `pack_load(&p, argv[1])` and prints name, offset and size of every entry. Keep `pack_t` static.
3. `nlen < PACK_NAME` in `name_length`.
4. Add up all bytes in a `uint32_t` and write it with `put_le`. Reading needs 4 more bytes, and the final check becomes `off + 4 == size`. Raise the magic to `KPK3`.
5. Not if it is inside the data. The lengths still fit. That is what the checksum of exercise 4 is for.

## What you learned

- A file format is a contract about every byte.
- Little-endian puts the small part of a number first, and shifts make it the same everywhere.
- Every length from a file is compared with what is left before it is used.
- After a failure the package is empty, never half full.
- A round-trip test compares the content, not only the count.

## Next

[Lesson 0xB6 - Content Bundle](chapter-0xB6-content-bundle.md): add whole files and texts with one call each.
