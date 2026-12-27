# Lesson 0x66 - Asset Packing

> **Before you start:** [Lesson 0x65 - Tiled Objects as Entities](chapter-0x65-tiled-objects-as-entities.md)
>
> **Goal:** bundle several assets into one blob with a name directory, then fetch them by name and use them as their real types. The pack - add, lookup, duplicates, capacities - is tested, and the demo draws a palette, a tile grid and a string all read back out of one pack.
>
> **Files:** [`lessons/0x66-asset-packing/`](../lessons/0x66-asset-packing/)

By the end you will be able to explain why games pack assets, the directory-plus-blob format, lookup semantics, the alignment trap, and how this in-memory pack extends to a file format.

## What you need

- Lesson `0x65` finished
- `clang-format` for the format check

## Why pack

A game has hundreds of small files: textures, maps, sounds, data. Loading them one by one means hundreds of opens, path handling, and a fragile folder that must ship exactly. Packing them:

- **one file to open** (or mmap),
- **faster lookup** - a directory in memory, no filesystem calls,
- **easy distribution** - copy one blob,
- **embedded assets** - the pack can live in the binary or beside it,
- **deterministic layout** - offsets depend on add order, useful for tests.

DOOM's WADs, Quake's PAKs, Valve's VPKs and ZIP all do this.

## Directory plus blob

```
+-------------------------------+
| entries: name, offset, size  |  the directory
+-------------------------------+
| data: asset0 | asset1 | ...  |  concatenated bytes
+-------------------------------+
```

A lookup searches the directory by name and returns `data + offset` with the size. The assets are only bytes; the caller decides what they mean.

```c
typedef struct {
  char name[PACK_NAME];
  int offset;
  int size;
} pack_entry_t;

typedef struct {
  pack_entry_t entries[PACK_MAX];
  int count;
  unsigned char data[PACK_BYTES];
  int used;
} pack_t;
```

The pack owns a fixed blob buffer here - an arena-backed asset store (`0x0F`) with a directory.

## Adding

```c
int pack_add(pack_t *p, const char *name, const void *bytes, int size) {
  if (!can_add(p, name, size))
    return -1;
  pack_entry_t *e = new_entry(p, name, size);
  memcpy(p->data + p->used, bytes, (size_t)size);
  p->used += size;
  return e->offset;
}
```

- `can_add` enforces the entry cap, the byte cap, a valid name and a length limit. The byte test is `size <= PACK_BYTES - p->used`, room needed against room left. Written as `p->used + size <= PACK_BYTES` it has a hole: with 2 bytes used and a size of 2,147,483,647, the sum is too large for an `int`, wraps around to a negative number and passes.
- `new_entry` fills the directory and returns it: the name is copied (the caller's string may not outlive the pack), the offset is the current end, the size recorded.
- The bytes are copied and `used` advances - append-only, like the arena in `0x0F`.

The return is the offset (or -1), so a caller can know where its asset landed.

## Getting

```c
const void *pack_get(const pack_t *p, const char *name, int *size) {
  for (int i = 0; i < p->count; ++i)
    if (strcmp(p->entries[i].name, name) == 0)
      return *size = p->entries[i].size, p->data + p->entries[i].offset;
  return NULL;
}
```

Linear search over at most eight entries. A real pack uses a hash map (`0x11`) for thousands. Missing returns `NULL` and leaves `size` untouched; duplicates return the first.

## The alignment trap

`pack_get` returns a pointer into a byte buffer, and the demo casts it to `Color *` and `int *`. A cast to a wider type is only safe if the address is aligned for it - otherwise it is undefined behavior (and can fault on strict CPUs).

The pack concatenates assets with no padding, so an `int` asset placed after a 3-byte asset would be misaligned. Our demo's order (32-byte palette, then 96-byte tiles, then the string) keeps everything aligned by luck of the sizes.

Real packs fix this by aligning each offset to 4 or 16 bytes (`offset = (used + 15) & ~15`), or by storing an alignment per asset. That one-line padding is the correct fix, and an exercise.

## Types by convention

The pack is type-erased: bytes in, bytes out. The caller must know that `"palette"` is `Color[8]` and `"tiles"` is `int[24]`. Options:

- naming conventions (`palette.rgba`, `tiles.i32`),
- a manifest declaring types,
- a cast at the call site, as the demo does.

Type tags in the directory would make the pack self-describing.

## The demo

Packs three generated assets - an 8-color palette, a 24-tile grid and a greeting string - then draws all three by fetching and casting. The right panel lists the directory: each name, size and offset, plus the total bytes packed. It is a miniature asset system: build once, fetch by name, use as a type.

## New words

| Word | Meaning |
| --- | --- |
| asset pack | many assets in one container |
| directory | the table of names, offsets and sizes |
| blob | the concatenated asset bytes |
| offset | where an asset starts |
| lookup | finding an entry by name |
| type erasure | storing bytes without a type |
| alignment | address constraints of a type |
| padding | filler to reach an aligned offset |
| manifest | description of what an asset is |
| streaming | reading assets on demand instead of all at once |

## The code

```
src/
  main.c      <- entry point
  game.c      <- packs assets and draws them
  game.h
  pack.c      <- add, lookup and size
  pack.h
tests/
  pack_test.c <- init, roundtrip, missing, duplicate, limits,
                   entry cap, byte cap, huge size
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

// Maximum assets.
#define PACK_MAX 8
// Maximum name length including terminator.
#define PACK_NAME 16
// Maximum packed bytes.
#define PACK_BYTES 4096

/**
 * @brief One packed asset
 */
typedef struct {
  char name[PACK_NAME]; // Asset name.
  int offset;           // Start in data.
  int size;             // Bytes.
} pack_entry_t;

/**
 * @brief Assets packed into one blob buffer
 */
typedef struct {
  pack_entry_t entries[PACK_MAX]; // Directory.
  int count;                      // Assets.
  unsigned char data[PACK_BYTES]; // Concatenated bytes.
  int used;                       // Bytes used.
} pack_t;

/**
 * @brief Empty the pack
 *
 * @param p pack
 * @return none
 */
void pack_init(pack_t *p);

/**
 * @brief Add one asset
 *
 * @param p pack
 * @param name unique asset name, shorter than PACK_NAME
 * @param bytes data to copy
 * @param size byte count
 * @return offset in the blob, or -1 on failure
 */
int pack_add(pack_t *p, const char *name, const void *bytes, int size);

/**
 * @brief Find an asset by name
 *
 * @param p pack
 * @param name asset name
 * @param size receives the byte count
 * @return pointer into the blob, or NULL
 */
const void *pack_get(const pack_t *p, const char *name, int *size);

/**
 * @brief Bytes packed so far
 *
 * @param p pack
 * @return used bytes
 */
int pack_used(const pack_t *p);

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
 * @brief Whether another asset fits
 *
 * @param p pack
 * @param name asset name
 * @param size byte count
 * @return true when it fits
 */
static bool can_add(const pack_t *p, const char *name, int size) {
  return name != NULL && size >= 0 && p->count < PACK_MAX &&
         size <= PACK_BYTES - p->used && strlen(name) < PACK_NAME;
}

/**
 * @brief Reserve and describe a new entry
 *
 * @param p pack
 * @param name asset name
 * @param size byte count
 * @return entry
 */
static pack_entry_t *new_entry(pack_t *p, const char *name, int size) {
  pack_entry_t *e = &p->entries[p->count++];
  snprintf(e->name, PACK_NAME, "%s", name);
  e->offset = p->used, e->size = size;
  return e;
}

int pack_add(pack_t *p, const char *name, const void *bytes, int size) {
  if (!can_add(p, name, size))
    return -1;
  pack_entry_t *e = new_entry(p, name, size);
  memcpy(p->data + p->used, bytes, (size_t)size);
  p->used += size;
  return e->offset;
}

const void *pack_get(const pack_t *p, const char *name, int *size) {
  for (int i = 0; i < p->count; ++i)
    if (strcmp(p->entries[i].name, name) == 0)
      return *size = p->entries[i].size, p->data + p->entries[i].offset;
  return NULL;
}

int pack_used(const pack_t *p) { return p->used; }
```

```c
// src/game.c
#include "game.h"
#include "pack.h"
#include "raylib.h"

// Palette size.
#define SWATCHES 8
// Tile grid size.
#define TILE_COLS 8
#define TILE_ROWS 3

// The pack.
static pack_t pack;
// Palette stored in the pack.
static const Color PALETTE[SWATCHES] = {
    MAROON, ORANGE, GOLD, DARKGREEN, SKYBLUE, DARKBLUE, DARKPURPLE, GRAY};
// Tile ids stored in the pack.
static int TILES[TILE_COLS * TILE_ROWS];

/**
 * @brief Pack the generated assets
 *
 * @param none
 * @return none
 */
static void build(void) {
  pack_init(&pack);
  pack_add(&pack, "palette", PALETTE, (int)sizeof PALETTE);
  for (int i = 0; i < TILE_COLS * TILE_ROWS; ++i)
    TILES[i] = i % SWATCHES;
  pack_add(&pack, "tiles", TILES, (int)sizeof TILES);
  pack_add(&pack, "hello", "kENGINE pack", 13);
}

/**
 * @brief Draw the palette read back from the pack
 *
 * @param none
 * @return none
 */
static void draw_swatches(void) {
  int n;
  const Color *pal = pack_get(&pack, "palette", &n);
  for (int i = 0; i < n / (int)sizeof(Color); ++i)
    DrawRectangle(20 + i * 40, 80, 32, 32, pal[i]);
}

/**
 * @brief Draw the tile grid with tiles and colors from the pack
 *
 * @param none
 * @return none
 */
static void draw_grid(void) {
  int n, colors;
  const int *tiles = pack_get(&pack, "tiles", &n);
  const Color *pal = pack_get(&pack, "palette", &colors);
  for (int i = 0; i < n / (int)sizeof(int); ++i)
    DrawRectangle(20 + (i % TILE_COLS) * 40, 140 + (i / TILE_COLS) * 40, 36, 36,
                  pal[tiles[i]]);
}

/**
 * @brief Draw the packed string
 *
 * @param none
 * @return none
 */
static void draw_greeting(void) {
  int n;
  const char *s = pack_get(&pack, "hello", &n);
  DrawText(TextFormat("%.*s (%d bytes)", n, s, n), 20, 290, 20, DARKGRAY);
}

/**
 * @brief Draw every asset
 *
 * @param none
 * @return none
 */
static void draw_assets(void) {
  draw_swatches();
  draw_grid();
  draw_greeting();
}

/**
 * @brief List the pack directory
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  for (int i = 0; i < pack.count; ++i)
    DrawText(TextFormat("%s  %d bytes at %d", pack.entries[i].name,
                        pack.entries[i].size, pack.entries[i].offset),
             380, 80 + i * 20, 16, GRAY);
  DrawText(TextFormat("%d bytes packed", pack_used(&pack)), 380, 160, 16,
           DARKGRAY);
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
  draw_assets();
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
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x66: Packing");
  build();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x66-asset-packing
make run
```

The swatches, grid and text all come from `pack_get` - the pack is the only copy of the data the drawing code touches.

## Line by line

### `pack_entry_t` and `pack_t`

The directory records and the owned blob with its used count. Fixed capacities everywhere.

### `pack_init`

Reset the counts; the bytes stay but are unreachable.

### `can_add`

The four conditions: a name, a non-negative size, an entry slot and byte room, plus a name length limit so the copy is not truncated. The subtraction can not overflow, because `used` is always between 0 and `PACK_BYTES`.

### `new_entry`

Takes the next slot, copies the name (bounded), records the offset at the current end and the size, and returns the entry. `count++` happens here because the entry is committed by the caller's copy.

### `pack_add`

Validate, reserve, copy, advance, return the offset. The append-only discipline of `0x0F` with a directory on top.

### `pack_get`

Linear name search; on a match write the size and return the pointer. Missing names return `NULL` without touching `size`.

### `pack_used`

The blob's high-water mark.

### The demo

`build` packs a palette, a tile grid (generated into a static array first) and a string. Each draw function fetches by name, casts, and uses - `Color*`, `int*`, `char*` - the type convention lives at the call sites. `draw_grid` fetches two assets: the tile numbers and the palette those numbers point into.

## Under the hood

- **WAD files.** DOOM's container: a 12-byte header, a directory of `(offset, size, 8-char name)`, then lumps. Exactly this format at file scale, with no alignment guarantees either.
- **Alignment.** Real formats pad entries to 4/16 bytes or store an alignment per asset. Casting a misaligned pointer is undefined behavior - the trap this lesson names.
- **Endianness.** The directory is little-endian on disk (`0x17`); the in-memory struct is native. Serialization converts.
- **Compression and checksums.** The file version would add a magic, a version, a CRC (`0x17`) and optionally compressed entries.
- **Streaming.** Loading the whole pack is fine for small assets; a huge texture pack wants `mmap` or per-asset reads.
- **Type information.** A manifest or type tags make the pack self-describing instead of relying on the caller's casts.
- **Hash lookup.** Linear search is fine for 8; a hash map (`0x11`) for thousands.
- **IDs versus names.** Runtime code often uses integer asset ids resolved once from names, avoiding string compares in hot paths.
- **Hot reload.** Rebuilding the pack when an asset changes (`0x39`) and re-fetching is the natural live workflow.
- **Embedding.** A pack can be linked into the binary as a byte array - the ultimate "one file".

## Testing

`make test` runs `tests/pack_test.c` against the real `pack.c`:

- a new pack is empty
- bytes added come back unchanged by name, with the right size
- a missing name returns NULL and leaves size untouched
- duplicates return the first entry
- long names, NULL names, oversized and negative sizes are refused
- the entry table stops at capacity
- the blob stops at capacity
- a size of `INT_MAX` is refused when the pack already holds something

The duplicate and capacity tests pin the lookup order and the bounds checks.

## Common Mistakes

- **Casting to a wider type at an unaligned offset.**
- **Assuming a missing name leaves size zero.** It is untouched.
- **Truncating a long name silently.** Reject instead.
- **Overflowing the byte count.** Check before copying, and compare with the room left instead of adding first.
- **Not copying the name.** The caller's string may die.
- **Assuming unique names.** First wins.
- **Assuming the pack knows types.**
- **Ignoring the return offset.**

## Checkpoint

Before moving on, check that you can say yes to each line:

- The right side lists `palette 32 bytes at 0`, `tiles 96 bytes at 32` and `hello 13 bytes at 128`.
- The total says `141 bytes packed`, which is 32 + 96 + 13.
- You can explain what would go wrong if a 3-byte asset were packed before `tiles`.
- `make test` passes.

## Exercises

1. Align each asset to 16 bytes and assert the returned pointers are aligned.
2. Add type tags to the directory.
3. Serialize the pack to a file with a magic, count, size and CRC (`0x17`).
4. Load a pack with `file_read` (`0x12`) and validate it.
5. Add a hash map for lookup.
6. Compress entries with a simple RLE.
7. Embed a pack in the binary as a byte array.
8. Hot-reload a pack when its file changes (`0x39`).

## Answers

1. In `new_entry`, use `offset = (used + 15) & ~15` and set `used` to `offset + size`; test the room with the rounded offset. The buffer itself needs `_Alignas(16) unsigned char data[PACK_BYTES];`. With a 3-byte asset first, the second one starts at 16.
2. Add `char type[4]` to the entry and a parameter to `pack_add`. `pack_get` takes the expected type and returns `NULL` when it differs.
3. Write `KPAK`, the count, then per entry the 16-byte name, offset and size, then the data, then the CRC of everything before it. Write each number byte by byte, low byte first.
4. Check in this order: the magic, the CRC, the count against `PACK_MAX`, and for every entry `offset >= 0`, `size >= 0` and `offset <= used - size`.
5. Store the entry index under the name with the map of `0x11`. Keep the array, since the map only answers "which index".
6. Write pairs of count and value: `AAAAB` becomes `4 A 1 B`. Random data doubles in size, so store a flag and keep the raw bytes when packing does not help.
7. `xxd -i game.pak > pack_data.c` writes a C array with the bytes and one with the length. Compile it in and read from the array instead of a file.
8. Compare `GetFileModTime` with the stored time every second. When it changed, load into a second `pack_t`, and swap only if that succeeded.

## What you learned

- Asset packs combine many files into one blob with a name directory.
- Entries store name, offset and size; lookup returns a pointer and size.
- Appending is bounded and copies data and names.
- A missing lookup returns NULL and leaves outputs alone; duplicates return the first.
- Type erasure means callers cast - and casts require alignment.
- Padding for alignment, type tags and a file header are the real-world extensions.
- The in-memory pack is a miniature of WAD, PAK and VPK containers.

## Next

[Lesson 0x67 - Map Tests](chapter-0x67-map-tests.md): a test harness for the map pipeline, the last lesson of block 13.
