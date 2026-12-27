# Lesson 0x74 - Palette Swap Sprites

> **Before you start:** [Lesson 0x73 - Sprite Sheets](chapter-0x73-sprite-sheets.md)
>
> **Goal:** recolor one piece of art into many variants. A remap table maps source indices to destination indices; applying it between the pixel and the palette gives every variant from the same image. The remap operations are tested; the demo shows one index image under four remaps while the shared palette rotates.
>
> **Files:** [`lessons/0x74-palette-swap-sprites/`](../lessons/0x74-palette-swap-sprites/)

By the end you will be able to explain palette swapping, remap tables, how a swap composes with the palette lookup, and why indexed art makes variants nearly free.

## What you need

- Lessons `0x70` (palette shader) and `0x73` (sprite sheets) finished
- `clang-format` for the format check

## One image, many looks

A sprite's color is `palette[index]`. If you store indices instead of colors, you get a second knob: `palette[remap[index]]`.

```
pixel index -> remap -> palette -> color
```

Change the remap and the same pixels become a different variant - a red player and a blue player, an imp and a fiery imp, a normal enemy and a flashing damaged one - with one small table and no new art.

This is DOOM's translation table trick, Quake's colored player shirts, and every game with palette-swapped enemies.

## The remap table

```c
typedef struct {
  unsigned char map[REMAP_MAX]; // Destination per source index.
  int count;                   // Entries tracked.
} remap_t;
```

- **Identity:** `map[i] = i`.
- **Set:** point one index at another.
- **Swap:** exchange two entries - its own inverse.
- **Rotate:** shift a range left by one - a cycle that wraps.

All operations are bounds-checked, and `remap_get` on an untracked index returns it unchanged, so a remap never makes an index invalid.

```c
int remap_get(const remap_t *r, int index) {
  if (index < 0 || index >= r->count)
    return index;
  return (int)r->map[index];
}
```

## Composing with the palette

The rendering is two lookups per pixel:

```c
int idx = remap_get(&REMAPS[v], ART[y][x]);
DrawRectangle(..., BASE[idx % PAL_N]);
```

The art stores indices, the remap selects a variant index, the palette gives the color. Any of the three can change independently:

- new art: redraw the index image,
- new variant: change the remap,
- new mood: rotate the palette.

The demo does all three at once - one art image, four remaps, and a palette that rotates every 0.15 seconds.

## Why indexed art

From `0x70`: an index image is one byte per pixel and the palette is the color source. Remapping is the payoff of that design - a variant costs a 16-byte table, not a copy of the sprite. True-color art would need a shader (or a new image) for each variant.

## The demo

A 16x16 banded disc of indices, drawn four times with identity, a swap, a rotation and a custom remap. The shared palette rotates over time, so all four variants shimmer together while staying distinct.

## New words

| Word | Meaning |
| --- | --- |
| palette swap | changing colors by changing the palette or index map |
| remap table | index-to-index mapping |
| identity map | every index to itself |
| translation table | DOOM's term for a remap |
| variant | one recolored version of an asset |
| palette animation | rotating palette entries over time |
| team color | a variant per player team |
| damage flash | a variant shown briefly on hit |
| colorblind palette | a variant for accessibility |

## The code

```
src/
  main.c      <- entry point
  game.c      <- art, palette and four variants
  game.h
  remap.c     <- identity, get, set, swap and rotate
  remap.h
tests/
  remap_test.c <- identity, bounds, set, swap, rotate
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
// src/remap.h
#ifndef REMAP_H
#define REMAP_H

#include <stdbool.h>

// Maximum entries in a remap table.
#define REMAP_MAX 16

/**
 * @brief Index-to-index mapping
 */
typedef struct {
  unsigned char map[REMAP_MAX]; // Destination per source index.
  int count;                    // Entries tracked.
} remap_t;

/**
 * @brief Fill the table with the identity
 *
 * @param r remap
 * @param n entries, capped at REMAP_MAX
 * @return none
 */
void remap_identity(remap_t *r, int n);

/**
 * @brief Destination of one index
 *
 * @param r remap
 * @param index source index
 * @return mapped index, or index unchanged when out of range
 */
int remap_get(const remap_t *r, int index);

/**
 * @brief Point one index at another
 *
 * @param r remap
 * @param from source index
 * @param to destination index
 * @return false when either is out of range
 */
bool remap_set(remap_t *r, int from, int to);

/**
 * @brief Exchange two entries
 *
 * @param r remap
 * @param a first index
 * @param b second index
 * @return none
 */
void remap_swap(remap_t *r, int a, int b);

/**
 * @brief Rotate a range of entries left by one
 *
 * @param r remap
 * @param start first entry
 * @param len entries to rotate
 * @return none
 */
void remap_rotate(remap_t *r, int start, int len);

#endif // REMAP_H
```

```c
// src/remap.c
#include "remap.h"

void remap_identity(remap_t *r, int n) {
  r->count = n < REMAP_MAX ? n : REMAP_MAX;
  for (int i = 0; i < r->count; ++i)
    r->map[i] = (unsigned char)i;
}

int remap_get(const remap_t *r, int index) {
  if (index < 0 || index >= r->count)
    return index;
  return (int)r->map[index];
}

bool remap_set(remap_t *r, int from, int to) {
  if (from < 0 || to < 0 || from >= r->count || to >= r->count)
    return false;
  r->map[from] = (unsigned char)to;
  return true;
}

void remap_swap(remap_t *r, int a, int b) {
  if (a < 0 || b < 0 || a >= r->count || b >= r->count)
    return;
  unsigned char t = r->map[a];
  r->map[a] = r->map[b], r->map[b] = t;
}

void remap_rotate(remap_t *r, int start, int len) {
  if (start < 0 || len <= 1 || start + len > r->count)
    return;
  unsigned char first = r->map[start];
  for (int i = 0; i < len - 1; ++i)
    r->map[start + i] = r->map[start + i + 1];
  r->map[start + len - 1] = first;
}
```

```c
// src/game.c
#include "game.h"
#include "remap.h"
#include "raylib.h"
#include <math.h>

// Sprite size in index pixels.
#define SPR 16
// Screen pixels per index pixel.
#define PX 6
// Palette entries.
#define PAL_N 8
// Seconds between palette rotations.
#define TICK 0.15f
// Variants shown.
#define VARIANTS 4

// Shared palette, rotated over time.
static Color BASE[PAL_N] = {{30, 30, 40, 255},   {200, 60, 60, 255},
                            {240, 140, 40, 255}, {240, 220, 70, 255},
                            {80, 200, 80, 255},  {60, 180, 200, 255},
                            {70, 100, 230, 255}, {200, 120, 200, 255}};
// The index art.
static unsigned char ART[SPR][SPR];
// One remap per variant.
static remap_t REMAPS[VARIANTS];
// Palette rotation timer.
static float timer;

/**
 * @brief Fill the index art with a banded disc
 *
 * @param none
 * @return none
 */
static void fill_art(void) {
  for (int y = 0; y < SPR; ++y)
    for (int x = 0; x < SPR; ++x) {
      float d = hypotf((float)x - 7.5f, (float)y - 7.5f);
      ART[y][x] = d < 7.0f ? (unsigned char)((x + y) % PAL_N) : 0;
    }
}

/**
 * @brief Set up the four remap variants
 *
 * @param none
 * @return none
 */
static void setup_remaps(void) {
  for (int i = 0; i < VARIANTS; ++i)
    remap_identity(&REMAPS[i], PAL_N);
  remap_swap(&REMAPS[1], 1, 4);
  remap_rotate(&REMAPS[2], 1, 5);
  remap_set(&REMAPS[3], 1, 7), remap_set(&REMAPS[3], 2, 6);
  remap_set(&REMAPS[3], 3, 5), remap_set(&REMAPS[3], 4, 3);
}

/**
 * @brief Rotate the shared palette left by one
 *
 * @param none
 * @return none
 */
static void rotate_palette(void) {
  Color first = BASE[1];
  for (int i = 1; i < PAL_N - 1; ++i)
    BASE[i] = BASE[i + 1];
  BASE[PAL_N - 1] = first;
}

/**
 * @brief Draw one variant of the art
 *
 * @param v variant index
 * @return none
 */
/**
 * @brief Draw one remapped sprite pixel
 *
 * @param v variant
 * @param x column
 * @param y row
 * @param ox sprite left
 * @return none
 */
static void draw_px(int v, int x, int y, int ox) {
  int idx = remap_get(&REMAPS[v], ART[y][x]);
  DrawRectangle(ox + x * PX, 80 + y * PX, PX, PX, BASE[idx % PAL_N]);
}

/**
 * Draw one remapped sprite
 *
 * @param v variant index
 * @return none
 */
static void draw_variant(int v) {
  int ox = 40 + v * 190;
  for (int y = 0; y < SPR; ++y)
    for (int x = 0; x < SPR; ++x)
      draw_px(v, x, y, ox);
  DrawText(TextFormat("remap %d", v), ox, 60, 16, GRAY);
}

/**
 * @brief Draw every variant
 *
 * @param none
 * @return none
 */
static void draw_variants(void) {
  for (int v = 0; v < VARIANTS; ++v)
    draw_variant(v);
}

/**
 * @brief Advance the palette animation
 *
 * @param none
 * @return none
 */
static void update(void) {
  timer += GetFrameTime();
  if (timer < TICK)
    return;
  timer = 0.0f;
  rotate_palette();
}

/**
 * @brief Draw the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText("One index image, four remaps, one rotating palette   Esc quit", 10,
           10, 16, GRAY);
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
  draw_variants();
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
    update();
    draw();
  }
}

/**
 * @brief Open the window and set up the art
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x74: Palette Swap");
  fill_art();
  setup_remaps();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x74-palette-swap-sprites
make run
```

Four discs from the same indices, different remaps, all shimmering as the palette rotates.

## Line by line

### `remap_t`

A table of 16 bytes and a count. `sizeof(remap_t)` is 20, because the `int` takes 4 bytes.

### `remap_identity`

`map[i] = i` for the requested entries, capped.

### `remap_get`

The lookup with pass-through outside the table - a remap can never produce an invalid index from an untracked one.

### `remap_set`

Validates both ends, stores the mapping.

### `remap_swap`

Exchange two entries with range checks - the operation behind team-color variants and its own inverse.

### `remap_rotate`

Shift a range left and move the first entry to the end, wrapping the cycle. This is how a "fire" or "ice" variant cycles a hue band.

### `BASE` and `rotate_palette`

The palette is mutable now; rotation shifts entries 1..7 left each tick, animating every variant at once.

### `fill_art`

A banded disc of indices - simple art that shows the remaps clearly.

### `setup_remaps`

Four tables: identity, a two-entry swap, a five-entry rotation, and a custom mapping built with four `set` calls.

### `draw_variant`

The two-lookup render: remap the index, then the palette. One square per index pixel.

### `draw_variants`, `update`, `draw_hud`, `draw`, `loop`, `game_run`

All variants, the timed palette rotation, and the frame.

## Under the hood

- **DOOM's translation tables.** In multiplayer, green player armor becomes gray, brown or red through a table of 256 bytes that is applied before the palette. That is this lesson's remap. DOOM's red damage flash works differently: it switches the whole screen to another palette from `PLAYPAL`. A table called `TRANMAP`, which you will meet in ports based on Boom, is for see-through walls and mixes two colors.
- **Quake's player colors.** A shirt and pants color pair indexes into a palette grid - a remap assembled from two parameters.
- **Shader-based swaps.** The palette shader from `0x70` can take the remap as a second uniform array, doing the two lookups per fragment on the GPU.
- **Variants versus tinting.** A tint (`0x4A`) multiplies colors; a remap *substitutes* them, keeping the palette exactly - much better for pixel art.
- **Colorblind palettes.** A remap or alternate palette is the standard accessibility route.
- **Damage flash.** Swap all entries to white for a frame or two, or blend - the simplest remap effect.
- **Metadata.** Which remap a sprite uses is per-entity data (`0x31`), often from the map (`0x65`).
- **Multiple palettes per sheet.** `0x73` could store a palette index per tag; the remap is the lighter-weight version.

## Testing

`make test` runs `tests/remap_test.c` against the real `remap.c`:

- identity maps every index to itself and caps at `REMAP_MAX`
- out-of-range indices pass through
- setting validates both ends
- swapping exchanges and undoes itself
- rotating shifts the chosen range and wraps, leaving outside entries alone

The rotate test is the one that pins the wrap and the range boundaries.

## Common mistakes

- **Remapping after the palette lookup.** It must be index-first.
- **A remap that can produce an invalid index.** Guard or wrap.
- **Out-of-range access without pass-through.**
- **Forgetting the identity baseline.** Uninitialized entries map to garbage.
- **Mutating the art instead of the remap.** You lose the original.
- **Rotating the palette and remap in conflicting directions.** They compose but can cancel.
- **Using tint where a substitution is wanted.**

## Checkpoint

Before moving on, check that you can say yes to each line:

- The four discs have the same bands in different colors.
- All four change at the same moment, about seven times per second.
- You can say which of the three tables changes when the colors move.
- `make test` passes.

## Exercises

1. Put the remap in the palette shader from `0x70`.
2. Build team-color variants from a two-parameter remap.
3. Add a damage-flash remap that lasts 0.1 seconds.
4. Add a colorblind palette variant.
5. Load remaps from a file with `0x17`.
6. Combine remaps with the sheet tags from `0x73`.
7. Animate a fire variant by rotating a red band.
8. Compare a remap with a tint on the same art.

## Answers

1. Add `uniform int remap[16]` and use `palette[remap[index]]`. Upload it once per sprite.
2. Start from the identity and point the shirt entries at the colors of the first number and the trouser entries at those of the second.
3. Build a remap whose entries all point at the brightest color, keep a timer per sprite, and use that remap while the timer runs.
4. Choose a second `BASE` with colors of clearly different brightness. The remaps stay as they are.
5. Write one line per remap with its 16 numbers. Load with `remap_set`, which refuses numbers outside the table.
6. Keep a remap index next to the tag in each enemy. The tag picks the frame, the remap picks the colors.
7. Call `remap_rotate(&r, start, len)` on a timer with the range of the red entries.
8. A red tint turns white into red and green into nearly black. A remap changes only the entries you chose.

## What you learned

- Indexed art separates the pixel, the remap and the palette.
- A remap table is an index-to-index map with identity, set, swap and rotate operations.
- Out-of-range indices pass through so remaps stay safe.
- Variants cost a tiny table, not new art.
- Remaps compose with palette animation and differ from tinting.
- Bounds checks and an identity baseline keep the system predictable.

## Next

[Lesson 0x75 - Aseprite Export](chapter-0x75-aseprite-export.md): the JSON and sheet formats the art tool produces, and the engine side that reads them.
