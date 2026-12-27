# Lesson 0xB4 - Content Packaging

> **Before you start:** [Lesson 0xB3 - Hot Reload](chapter-0xB3-hot-reload.md)
>
> **Goal:** put several files into one package: a list of names, and all their bytes one after another.
>
> **Files:** [`lessons/0xB4-content-packaging/`](../lessons/0xB4-content-packaging/)

Controls: `Esc` quits.

By the end you will be able to explain offset and size, find the bytes of an entry by hand, and say why the package copies what it is given.

## What you need

- Lesson `0xB3` (hot reload) finished
- `clang-format` for the format check

## A binder instead of loose sheets

Loose sheets get lost. A binder holds them together, and on the first page there is a table of contents: "Maths, page 1. History, page 30." A **package** is such a binder for files. It has two parts:

- the **directory**, a list of entries with name, place and length
- the **data**, all bytes of all files, back to back

The two files of this lesson, `items.txt` with 29 bytes and `enemies.txt` with 28, are packed like this:

| Entry | Offset | Size | Bytes it uses |
| --- | --- | --- | --- |
| items.txt | 0 | 29 | 0 to 28 |
| enemies.txt | 29 | 28 | 29 to 56 |

The **offset** says how many bytes to skip from the start of the data. The second file starts where the first one ended. 57 bytes are used.

The package does not care what the bytes mean. Text, a picture, a sound: to the package it is a row of bytes, often called a **blob**.

## Shared room

All entries share 65536 bytes (64 KiB). An alternative would be a fixed amount per entry. With 16 entries of 4096 bytes each, a sound of 4133 bytes would not fit, while a text of 29 bytes would waste nearly all of its share. Sharing one large room is both roomier and thriftier.

In this lesson the package lives in memory only. The next lesson writes it to disk.

## New words

| Word | Meaning |
| --- | --- |
| package | a bundle of named entries |
| entry | one named blob in a package |
| blob | raw bytes |
| bundle | group files into one unit |
| lookup | find an entry by name |
| size limit | maximum allowed bytes |
| manifest | a list of what is inside |
| directory | the list of entries in a package |
| offset | how many bytes to skip from the start |
| KiB | 1024 bytes |

## The code

```text
src/
  main.c  <- entry point
  game.h  <- window size and game_run
  pack.h  <- Named blobs held in one block of memory
  pack.c  <- Named blobs held in one block of memory
  game.c  <- the demo window
assets/enemies.txt
assets/items.txt
tests/pack_test.c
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
#include "raylib.h"

// Title shown at the top of the window.
#define TITLE "Content Packaging"
// Key help shown at the bottom.
#define KEYS "Esc quit"

// The package; static because it is too large for the stack.
static pack_t bundle;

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
    pack_add(&bundle, GetFileName(path), bytes, (size_t)size);
  UnloadFileData(bytes);
}

/**
 * @brief Build the package from two files
 *
 * @param none
 * @return none
 */
static void build_pack(void) {
  pack_init(&bundle);
  add_file("assets/items.txt");
  add_file("assets/enemies.txt");
}

/**
 * @brief Draw one directory row
 *
 * @param i entry index
 * @return none
 */
static void draw_entry(int i) {
  const pack_entry_t *e = pack_get(&bundle, i);
  int y = 110 + i * 34;
  DrawText(e->name, 40, y, 20, DARKGRAY);
  DrawText(TextFormat("offset %d", (int)e->offset), 260, y, 20, GRAY);
  DrawText(TextFormat("%d bytes", (int)e->size), 460, y, 20, MAROON);
}

/**
 * @brief Draw the directory and the total
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < bundle.count; ++i)
    draw_entry(i);
  DrawText(
      TextFormat("data used: %d of %d bytes", (int)bundle.used, PACK_BYTES), 40,
      320, 20, DARKGRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xB4");
  build_pack();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xB4-content-packaging
make run
```

The window lists both files with offset and size, and below them `data used: 57 of 65536 bytes`.

## Line by line

### `pack_t`

`entries` is the directory with room for 16 names, `data` is the shared room, and `used` says how many bytes of it are taken. A `pack_t` is about 65 KiB large, so the demo makes it `static`. Local variables live on the **stack**, a small memory area, and a few such packages would fill a good part of it.

### `pack_add`

```c
bool pack_add(pack_t *p, const char *name, const void *data, size_t size) {
  if (p->count >= PACK_MAX || data == NULL || !name_ok(p, name))
    return false;
  if (size > PACK_BYTES - p->used)
    return false;
  store_entry(p, name, data, size);
  return true;
}
```

First the reasons that need no arithmetic: the directory is full, there is no data, the name is not usable. Then the room: `PACK_BYTES - p->used` is what is left. In this form the subtraction can never go below 0, because `used` is never larger than `PACK_BYTES`. The other form, `p->used + size > PACK_BYTES`, could overflow for a gigantic `size` and wrongly say "fits".

`size_t` is C's type for sizes. An earlier version of this lesson used a 16-bit number, where 65541 becomes 5. A size must never pass through a type that is too small for it.

### `name_ok`

```c
static bool name_ok(const pack_t *p, const char *name) {
  if (name == NULL || name[0] == '\0' || strlen(name) >= PACK_NAME)
    return false;
  return pack_find(p, name) < 0;
}
```

The name must exist, fit in its field, and be new. Two entries called `items.txt` would leave the second one unreachable, because the search stops at the first.

### `store_entry`

```c
static void store_entry(pack_t *p, const char *name, const void *data,
                        size_t size) {
  pack_entry_t *e = &p->entries[p->count++];
  snprintf(e->name, PACK_NAME, "%s", name);
  e->offset = p->used, e->size = size;
  memcpy(p->data + p->used, data, size);
  p->used += size;
}
```

The offset of the new entry is the number of bytes used so far. `memcpy` copies `size` bytes to that place, and `used` grows by the same amount. For `enemies.txt`: offset 29, copy 28 bytes, `used` becomes 57.

The bytes are **copied**. The caller may release its own buffer right after the call, and the demo does exactly that.

### `pack_get` and `pack_data`

```c
const pack_entry_t *pack_get(const pack_t *p, int index) {
  if (index < 0 || index >= p->count)
    return NULL;
  return &p->entries[index];
}
```

```c
const uint8_t *pack_data(const pack_t *p, const pack_entry_t *e) {
  return e != NULL ? p->data + e->offset : NULL;
}
```

`p->data + e->offset` is the address of the first byte of the entry. Always use `e->size` with it. There is no terminator at the end of the entry, and the next file begins right behind it.

### The demo

```c
static void add_file(const char *path) {
  int size = 0;
  unsigned char *bytes = LoadFileData(path, &size);
  if (bytes != NULL)
    pack_add(&bundle, GetFileName(path), bytes, (size_t)size);
  UnloadFileData(bytes);
}
```

`LoadFileData` from raylib reads a whole file and tells its size. `GetFileName` cuts `assets/items.txt` down to `items.txt`. If the file is missing, `bytes` is `NULL` and nothing is packed.

## Under the hood

- **Why pack at all?** One file is easier to ship, to copy and to check than 500. On many systems, opening a file is slow compared to reading a few more bytes.
- **Doom did this.** Its WAD files have the same two parts, a directory with offset, size and name, and the data.
- **Removing an entry** would leave a hole. The usual answer is to build a new package without it.
- **Alignment.** Entries start at any byte. For text that is fine. Numbers of 4 bytes should be read byte by byte, as the next lesson does.

## Testing

`make test` runs `tests/pack_test.c`:

- an empty package has no entry 0
- an entry can be added and found, and its size is right
- a missing name, an empty name and missing data are refused
- the second entry starts right after the first one, and its bytes are its own
- a name that is taken and a name of 32 letters are refused
- 65536 bytes fit, 65537 do not
- entry 17 is refused

## Common mistakes

- **No size limit.** Large data overflows buffers.
- **No name.** Entries cannot be found.
- **Trusting pointers.** Data must be copied.
- **No null checks.** Bad input crashes.
- **Mixing format and gameplay.** Modules tangle.
- **No lookup.** Callers depend on indices.
- **No tests.** Package bugs corrupt content.
- **Ignoring return values.** Failed adds disappear.

## Checkpoint

1. `make test` ends without an error.
2. `make run` shows `offset 29` for `enemies.txt`.
3. Run `wc -c assets/*.txt`. It prints 28, 29 and the total 57, the number on screen.
4. Add a line to `items.txt` and run again: the offset of the second file grows by the length of that line. Undo it.

## Exercises

1. A third file of 100 bytes is added. What are its offset and the new value of `used`?
2. Show the first ten bytes of every entry.
3. Write `pack_free_bytes`.
4. Pack `shot.ogg` from Lesson `0xAC` as well.
5. Write a function that builds a new package without one entry.

## Answers

1. Offset 57, and `used` becomes 157.
2. `pack_data` gives the address. Print each byte with `%02x`, but no more than `e->size` bytes.
3. `return PACK_BYTES - p->used;`
4. Copy the file to `assets/` and add one `add_file` line. It has 4133 bytes and fits easily.
5. Start an empty package. Loop over the old entries and call `pack_add` for all but the unwanted one.

## What you learned

- A package is a directory and one block of data.
- Offset and size are enough to find any entry.
- Entries share the room, so large and small files both fit.
- Sizes are kept in `size_t` and checked before copying.
- Names are unique, or entries could not be found.
- The package owns a copy of every byte.

## Next

[Lesson 0xB5 - Pack Reader](chapter-0xB5-pack-reader.md): write the package to disk and read it back safely.
