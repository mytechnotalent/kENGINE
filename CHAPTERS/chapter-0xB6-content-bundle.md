# Lesson 0xB6 - Content Bundle

> **Before you start:** [Lesson 0xB5 - Pack Reader](chapter-0xB5-pack-reader.md)
>
> **Goal:** bundle different files, texts and a sound, into one package with one call per file, and read a text back out.
>
> **Files:** [`lessons/0xB6-content-bundle/`](../lessons/0xB6-content-bundle/)

Controls: `Esc` quits.

By the end you will be able to explain what the small helpers add to the package, why a text needs its terminator back, and what happens to a text that is too long.

## What you need

- Lesson `0xB5` (pack reader) finished
- `clang-format` for the format check

## Handles for a heavy box

The package of the last two lessons can do everything, but it speaks in bytes. The rest of the game thinks in *files* and *texts*. This lesson adds three handles to the box:

| Function | Does |
| --- | --- |
| `bundle_add_text` | puts a C text in |
| `bundle_add_file` | puts a file from disk in |
| `bundle_get_text` | takes a text out, ready to use |

Such a thin layer is called a **helper** or **wrapper**. It adds no new format. It saves every caller from repeating the same four lines, and from making the same mistake in one of them.

## The lost terminator

A text in C ends with a zero byte. In the package there is no such byte: the entry has a size, so it is not needed, and the next file starts right behind it. When the text comes out again, the terminator must be put back. Without it, printing `enemies.txt` would go on into the sound that follows.

## What goes into this bundle

Two text files and `shot.ogg` from Lesson `0xAC`, 4133 bytes. The sound contains zero bytes and everything else a byte can be. It shows that the bundle does not care about content.

## New words

| Word | Meaning |
| --- | --- |
| bundle | a group of content files |
| entry | one named file in the bundle |
| round trip | write then read back |
| helper | a small function that simplifies a task |
| ship | deliver content with the game |
| buffer | memory holding bytes |
| manifest | what is inside the bundle |
| wrapper | a thin layer that makes something easier to use |

## The code

```text
src/
  main.c     <- entry point
  game.h     <- window size and game_run
  bundle.h   <- Put text and files into a package
  bundle.c   <- Put text and files into a package
  pack_io.h  <- Turn a package into bytes and back
  pack_io.c  <- Read and write packages as bytes
  pack.h     <- Named blobs held in one block of memory
  pack.c     <- Named blobs held in one block of memory
  game.c     <- the demo window
assets/enemies.txt
assets/items.txt
assets/sfx/shot.ogg
tests/bundle_test.c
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
#include "bundle.h"
#include "game.h"
#include "pack.h"
#include "pack_io.h"
#include "raylib.h"

// Title shown at the top of the window.
#define TITLE "Content Bundle"
// Key help shown at the bottom.
#define KEYS "Esc quit"

// Package file written and read by this demo.
#define PACK_PATH "build/bundle.kpk"

// Files to bundle.
static const char *const files[] = {"items.txt", "enemies.txt", "sfx/shot.ogg"};
// Number of files.
#define FILES ((int)(sizeof(files) / sizeof(files[0])))

// The bundle read back from disk, and the text of one entry.
static pack_t loaded;
static char enemies[256];

/**
 * @brief Bundle the files, save the bundle and load it again
 *
 * @param none
 * @return none
 */
static void setup(void) {
  static pack_t built;
  pack_init(&built);
  for (int i = 0; i < FILES; ++i)
    bundle_add_file(&built, files[i], TextFormat("assets/%s", files[i]));
  if (pack_save(&built, PACK_PATH) && pack_load(&loaded, PACK_PATH))
    bundle_get_text(&loaded, "enemies.txt", enemies, sizeof(enemies));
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
 * @brief Draw the directory and the text of one entry
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < loaded.count; ++i)
    draw_entry(i);
  DrawText("enemies.txt says:", 40, 270, 20, DARKGRAY);
  DrawText(enemies, 40, 300, 20, MAROON);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xB6");
  setup();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xB6-content-bundle
make run
```

Three entries appear: 29, 28 and 4133 bytes. Below them you can read the text of `enemies.txt`, which made the trip through `build/bundle.kpk`.

## Line by line

### `bundle_add_text`

```c
bool bundle_add_text(pack_t *p, const char *name, const char *text) {
  return text != NULL && pack_add(p, name, text, strlen(text));
}
```

`text != NULL` comes first, because `strlen` of a missing text would crash. `&&` stops there when it is false. `strlen` counts the letters without the terminator, and the count goes to `pack_add` as a `size_t`, unchanged.

That last part has a history. An earlier version converted the length to a 16-bit number first. A 16-bit number ends at 65535 and starts over: 65541 became 5. The package then stored 5 letters of a long text and reported success. Now the full length reaches `pack_add`, which refuses it.

### `bundle_add_file`

```c
bool bundle_add_file(pack_t *p, const char *name, const char *path) {
  static uint8_t buf[PACK_BYTES + 1];
  size_t n = 0;
  return pack_read_bytes(path, buf, sizeof(buf), &n) &&
         pack_add(p, name, buf, n);
}
```

The file is read into a buffer, then packed. The buffer has one byte more than a package can hold: if the buffer is filled completely, the file is too large, and `pack_read_bytes` says no.

### `bundle_get_text`

```c
bool bundle_get_text(const pack_t *p, const char *name, char *dst, size_t cap) {
  const pack_entry_t *e = pack_get(p, pack_find(p, name));
  bool fits = e != NULL && e->size < cap;
  if (fits)
    memcpy(dst, pack_data(p, e), e->size);
  dst[fits ? e->size : 0] = '\0';
  return fits;
}
```

`pack_find` gives -1 for an unknown name, and `pack_get` of -1 is `NULL`, so `e != NULL` covers "not there". `e->size < cap` must be *less than*, not "less or equal": one byte must remain for the terminator. A text of 5 letters needs a buffer of 6.

If it does not fit, `dst` becomes the empty text. The caller has a valid text in every case.

### The demo

```c
static void setup(void) {
  static pack_t built;
  pack_init(&built);
  for (int i = 0; i < FILES; ++i)
    bundle_add_file(&built, files[i], TextFormat("assets/%s", files[i]));
  if (pack_save(&built, PACK_PATH) && pack_load(&loaded, PACK_PATH))
    bundle_get_text(&loaded, "enemies.txt", enemies, sizeof(enemies));
}
```

`built` is written to disk and `loaded` is read from disk. Everything on screen comes from `loaded`, so you see what really survived.

## Under the hood

- **Names with folders.** `sfx/shot.ogg` is only a name with a slash in it. The package has no folders, but the names can look as if it had.
- **A text with a zero byte inside** would seem to end early after coming out. Use `pack_data` with the size for anything that is not plain text.
- **Room.** Three files use 4190 of 65536 bytes. A game with more content raises `PACK_BYTES`. The file format allows up to 4 GiB per entry.
- **Compression.** Text shrinks well, OGG hardly at all, because it is already packed.

## Testing

`make test` runs `tests/bundle_test.c`:

- a text is stored with its exact length, a missing text is refused
- a text goes in and comes out equal
- a buffer of 5 is too small for "hello", an unknown name is refused
- a text of 65541 letters is refused and the bundle stays empty
- real files go in, the sound still begins with `OggS`, and a missing file is refused
- a bundle survives the trip through bytes

## Common mistakes

- **No round trip.** Writer and reader drift.
- **Forgetting size.** Text length must be stored.
- **Null text.** Crashes or bad data.
- **Hard-coded paths.** Bundle should use names.
- **No limits.** Large entries overflow.
- **Mixing bundle and game logic.** Modules tangle.
- **No tests.** Format bugs hide.
- **Skipping validation.** Bad content ships.

## Checkpoint

1. `make test` ends without an error.
2. `make run` shows `4133 bytes` for the sound.
3. `wc -c build/bundle.kpk` prints 4243. By hand: 6 for the start, 5 + 9 + 29, 5 + 11 + 28 and 5 + 12 + 4133 for the three entries.
4. Change `enemies.txt` and run again. The new text is shown.

## Exercises

1. How large must a buffer be for `enemies.txt`?
2. Bundle every file of a folder with raylib's `LoadDirectoryFiles`.
3. Write `bundle_extract`, which writes one entry back to a file.
4. Play `shot.ogg` straight from the bundle.
5. Write a command line tool: first argument the package, the others the files.

## Answers

1. 28 letters and the terminator: 29 bytes.
2. Loop over `list.paths` and call `bundle_add_file` with `GetFileName(path)`. Stop at the first `false`.
3. Find the entry, open a file with `"wb"`, and `fwrite` `e->size` bytes from `pack_data`.
4. `LoadWaveFromMemory(".ogg", pack_data(&loaded, e), (int)e->size)`, then continue as in Lesson `0xAD`.
5. `pack_init`, one `bundle_add_file` per argument, then `pack_save`. Return 1 if any step fails.

## What you learned

- Small helpers let the game speak in files and texts.
- A text that leaves the package needs its terminator back.
- A buffer needs one byte more than the text has letters.
- Never squeeze a length into a smaller type.
- A bundle holds any kind of file.

## Next

[Lesson 0xB7 - Content Milestone](chapter-0xB7-content-milestone.md): join table, checks, loading, reload and package.
