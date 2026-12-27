# Lesson 0x23 - Palette

> **Before you start:** [Lesson 0x22 - Error Handling](chapter-0x22-error-handling.md)
>
> **Goal:** treat the shared color palette as a real engine resource. Load it from Aseprite's `.gpl` export, find the nearest color, swap entries, blend and tint it - and watch one tint recolor every piece of art at once.
>
> **Files:** [`lessons/0x23-palette/`](../lessons/0x23-palette/)

Controls: arrows select a swatch, `T` toggles the damage tint, `X` swaps the selected color with index 0, `R` resets, `Esc` exits.

By the end you will be able to explain what a palette is, how indexed color differs from RGBA, why nearest-color search uses squared distance, why tinting the palette is cheaper than tinting every sprite, and what palette cycling is.

## What you need

- Lesson `0x22` finished
- `clang-format` for the format check

## One palette for the whole game

The book's locked art spec is a **single shared palette of 64 colors** used by every texture, sprite, the HUD and the icon. One palette means:

- **Cohesion.** Every asset draws from the same 64 colors, so they look like one game.
- **Small art.** Indexed pixels are one byte each, and the palette is 256 bytes total.
- **Cheap effects.** Change the palette and every drawing that uses it changes. Damage flashes, night tints, underwater hues - one operation, no per-pixel work.
- **Strictness.** Aseprite can enforce it in indexed mode; a validation tool can check exports.

A `palette_t` is an array of `Color` plus a count:

```c
typedef struct {
  Color colors[PALETTE_MAX]; // Entries in order.
  int count;                // Number used.
} palette_t;
```

`Color` is four bytes: red, green, blue, alpha. The array is fixed at 64, the count says how many are real.

## The GPL format

Aseprite (and GIMP) export palettes as text:

```
GIMP Palette
Name: kENGINE
Columns: 8
#
 24  24  24 near black
245 245 245 white
```

- First line: `GIMP Palette`.
- Metadata: `Name:`, `Columns:`.
- `#` starts a comment.
- Every other line: `red green blue name`, three integers 0-255.

Parsing is `sscanf("%d %d %d")` per line, rejecting lines that do not produce three numbers and channels outside 0-255. The palette is loaded into a temporary and committed only if at least one color was found - a failed parse must not wipe the palette in use.

## Indexed color versus RGBA

Two ways to store a picture:

```
RGBA:    pixel = (r, g, b, a)          4 bytes, any color
indexed: pixel = index into palette    1 byte, must be in the palette
```

Indexed images are smaller and impossible to drift off-palette. Their superpower is that the palette is a layer: swap two entries and every pixel using those indices changes at once. DOOM used exactly this - 14 palettes in `PLAYPAL` gave red pain flashes, gold pickups and green radiation suits with no extra art.

Modern games usually store RGBA and tint with a shader, but the palette trick remains useful for pixel art and is much simpler to reason about.

## Nearest color

When art must be reduced to the palette - after scaling, blending or importing - each color is matched to the closest entry:

```
distance = (r1-r2)^2 + (g1-g2)^2 + (b1-b2)^2
```

No square root: it preserves ordering (if `a < b` then `sqrt(a) < sqrt(b)`) and costs less. The search is O(n) over 64 entries - nothing.

RGB distance is not how the eye works. A green and a red of the same brightness are "far" numerically but may look equally light. Perceptual spaces (weighted RGB, CIELAB) improve matching; the simple version is enough for a first tool.

## Swap, copy, blend, tint

- **Swap** exchanges two entries. It is a remap: every pixel using index `a` now shows color `b`.
- **Copy** assigns the struct. C structs copy by value, so `*dst = *src` duplicates the whole palette - count and colors.
- **Blend** interpolates each channel: `a + (b - a) * t`, clamped to 0-255.
- **Tint** blends every entry toward one color. `amount = 0` changes nothing, `1` makes the palette uniform.

The tint is applied to a **copy** of the base palette every time it is toggled:

```c
palette_copy(&shown, &base);
if (tint)
  palette_tint(&shown, RED, TINT_AMOUNT);
```

Rebuilding from the base prevents effects from stacking - toggling twice would otherwise blend twice and darken progressively.

## The demo

Indexed 8x8 art is drawn by looking up each digit in the shown palette. The swatches show every entry. Press `T`: a red tint washes over the art and the swatches together. Press `X`: index 0 and the selected entry swap, so every pixel using 0 changes. Press `R`: back to the loaded palette.

## New words

| Word | Meaning |
| --- | --- |
| palette | the set of colors art may use |
| indexed color | pixels storing palette indices |
| RGBA | per-pixel red, green, blue, alpha |
| swatch | one color entry in the palette |
| nearest color | the entry with the smallest distance |
| squared distance | distance without the square root |
| tint | blend toward one color |
| blend | interpolate between two colors |
| remap | change which color an index shows |
| palette cycling | animating by rotating palette entries |
| PLAYPAL | DOOM's array of palettes |
| gamma | the nonlinear encoding of brightness |

## The code

```
src/
  main.c      <- entry point
  game.c      <- swatches, art and tint controls
  game.h
  palette.c   <- parse, load, query, swap, copy, blend, tint
  palette.h
  textfile.c  <- file reading, reused from 0x12
  textfile.h
tests/
  palette_test.c <- parse, bad lines, overflow, keep, query, load,
                    nearest, swap, copy, blend, tint
assets/
  palette.gpl <- the shared palette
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
// src/palette.h
#ifndef PALETTE_H
#define PALETTE_H

#include "raylib.h"
#include <stdbool.h>

// Maximum palette entries.
#define PALETTE_MAX 64

/**
 * @brief A list of colors
 */
typedef struct {
  Color colors[PALETTE_MAX]; // Entries in order.
  int count;                 // Number used.
} palette_t;

/**
 * @brief Parse a GIMP palette (.gpl) text
 *
 * @param p palette
 * @param text palette text
 * @return true when at least one color was found
 */
bool palette_parse(palette_t *p, const char *text);

/**
 * @brief Load a .gpl file
 *
 * @param p palette
 * @param path file path
 * @return true on success
 */
bool palette_load(palette_t *p, const char *path);

/**
 * @brief Color at an index
 *
 * @param p palette
 * @param i index
 * @return color, or BLANK when out of range
 */
Color palette_at(const palette_t *p, int i);

/**
 * @brief Index of an exact color
 *
 * @param p palette
 * @param c color
 * @return index, or -1 when missing
 */
int palette_find(const palette_t *p, Color c);

/**
 * @brief Nearest palette index by squared RGB distance
 *
 * @param p palette
 * @param c color
 * @return index, or -1 when the palette is empty
 */
int palette_nearest(const palette_t *p, Color c);

/**
 * @brief Swap two entries
 *
 * @param p palette
 * @param a first index
 * @param b second index
 * @return none
 */
void palette_swap(palette_t *p, int a, int b);

/**
 * @brief Copy one palette over another
 *
 * @param dst destination
 * @param src source
 * @return none
 */
void palette_copy(palette_t *dst, const palette_t *src);

/**
 * @brief Blend one color toward another
 *
 * @param a start color
 * @param b end color
 * @param t blend amount, 0 for a and 1 for b
 * @return blended color
 */
Color palette_blend(Color a, Color b, float t);

/**
 * @brief Blend every entry toward a color
 *
 * @param p palette
 * @param tint target color
 * @param amount blend amount, 0 leaves the palette unchanged
 * @return none
 */
void palette_tint(palette_t *p, Color tint, float amount);

#endif // PALETTE_H
```

```c
// src/palette.c
#include "palette.h"
#include "textfile.h"
#include "raylib.h"
#include <stdio.h>
#include <string.h>

// Longest palette file, in bytes: 64 lines of 100 letters fit with room.
#define TEXT_MAX 8192

/**
 * @brief Whether three channel values are legal
 *
 * @param r red
 * @param g green
 * @param b blue
 * @return true when all are in 0..255
 */
static bool rgb_ok(int r, int g, int b) {
  return r >= 0 && r <= 255 && g >= 0 && g <= 255 && b >= 0 && b <= 255;
}

/**
 * @brief Parse one palette line
 *
 * @param p palette
 * @param line line text
 * @return none
 */
static void palette_line(palette_t *p, const char *line) {
  int r = 0, g = 0, b = 0;
  if (p->count >= PALETTE_MAX || sscanf(line, "%d %d %d", &r, &g, &b) != 3 ||
      !rgb_ok(r, g, b))
    return;
  p->colors[p->count++] =
      (Color){(unsigned char)r, (unsigned char)g, (unsigned char)b, 255};
}

/**
 * @brief Parse text into a palette, modifying it in place
 *
 * @param p palette
 * @param text palette text
 * @return none
 */
static void parse_text(palette_t *p, const char *text) {
  char copy[TEXT_MAX];
  p->count = 0;
  if (snprintf(copy, sizeof(copy), "%s", text) >= TEXT_MAX)
    return;
  for (char *line = strtok(copy, "\n"); line; line = strtok(NULL, "\n"))
    palette_line(p, line);
}

bool palette_parse(palette_t *p, const char *text) {
  palette_t tmp = {0};
  parse_text(&tmp, text);
  if (tmp.count == 0)
    return false;
  *p = tmp;
  return true;
}

bool palette_load(palette_t *p, const char *path) {
  char text[TEXT_MAX];
  int n = file_read(path, text, TEXT_MAX);
  if (n < 0 || n == TEXT_MAX - 1)
    return false;
  return palette_parse(p, text);
}

Color palette_at(const palette_t *p, int i) {
  if (i < 0 || i >= p->count)
    return BLANK;
  return p->colors[i];
}

int palette_find(const palette_t *p, Color c) {
  for (int i = 0; i < p->count; ++i)
    if (p->colors[i].r == c.r && p->colors[i].g == c.g && p->colors[i].b == c.b)
      return i;
  return -1;
}

/**
 * @brief Squared RGB distance between two colors
 *
 * @param a first color
 * @param b second color
 * @return squared distance
 */
static long dist2(Color a, Color b) {
  long dr = (long)a.r - b.r, dg = (long)a.g - b.g, db = (long)a.b - b.b;
  return dr * dr + dg * dg + db * db;
}

/**
 * @brief Best candidate so far
 */
typedef struct {
  int index; // Best index, -1 before the first.
  long dist; // Best squared distance.
} nearest_t;

/**
 * @brief Consider one candidate
 *
 * @param n best so far
 * @param i candidate index
 * @param d candidate squared distance
 * @return none
 */
static void consider(nearest_t *n, int i, long d) {
  if (n->index < 0 || d < n->dist)
    n->index = i, n->dist = d;
}

int palette_nearest(const palette_t *p, Color c) {
  nearest_t n = {-1, 0};
  for (int i = 0; i < p->count; ++i)
    consider(&n, i, dist2(p->colors[i], c));
  return n.index;
}

void palette_swap(palette_t *p, int a, int b) {
  if (a < 0 || b < 0 || a >= p->count || b >= p->count)
    return;
  Color t = p->colors[a];
  p->colors[a] = p->colors[b], p->colors[b] = t;
}

void palette_copy(palette_t *dst, const palette_t *src) { *dst = *src; }

/**
 * @brief Blend one channel
 *
 * @param a start value
 * @param b end value
 * @param t blend amount
 * @return blended byte
 */
static unsigned char mix(unsigned char a, unsigned char b, float t) {
  float v = (float)a + ((float)b - (float)a) * t;
  return (unsigned char)(v < 0.0f ? 0.0f : (v > 255.0f ? 255.0f : v));
}

Color palette_blend(Color a, Color b, float t) {
  return (Color){mix(a.r, b.r, t), mix(a.g, b.g, t), mix(a.b, b.b, t), 255};
}

void palette_tint(palette_t *p, Color tint, float amount) {
  for (int i = 0; i < p->count; ++i)
    p->colors[i] = palette_blend(p->colors[i], tint, amount);
}
```

```c
// src/game.c
#include "game.h"
#include "palette.h"
#include "raylib.h"

// Palette file, relative to the lesson folder.
#define PALETTE_PATH "assets/palette.gpl"
// Swatch columns.
#define COLS 8
// Swatch cell size in pixels.
#define CELL 34
// Tint strength for the damage flash.
#define TINT_AMOUNT 0.6f
// Art size in cells.
#define ART_W 8
#define ART_H 8
// Art cell size in pixels.
#define ART_CELL 24

// 8x8 test art, each digit is a palette index.
static const char *ART[ART_H] = {"00111100", "01222210", "12333321",
                                 "12344321", "12344321", "12333321",
                                 "01222210", "00111100"};
// Palette as loaded from disk.
static palette_t base;
// Palette being shown.
static palette_t shown;
// Selected swatch.
static int selected;
// Damage tint on.
static bool tint;

/**
 * @brief Restore the shown palette from the loaded one
 *
 * @param none
 * @return none
 */
static void palette_reset(void) {
  palette_copy(&shown, &base);
  tint = false;
}

/**
 * @brief Rebuild the shown palette with or without the tint
 *
 * @param none
 * @return none
 */
static void palette_apply(void) {
  palette_copy(&shown, &base);
  if (tint)
    palette_tint(&shown, RED, TINT_AMOUNT);
}

/**
 * @brief Draw one swatch and its selection box
 *
 * @param i index
 * @return none
 */
static void draw_swatch(int i) {
  int x = 20 + (i % COLS) * CELL;
  int y = 60 + (i / COLS) * CELL;
  DrawRectangle(x, y, CELL - 6, CELL - 6, palette_at(&shown, i));
  if (i == selected)
    DrawRectangleLinesEx((Rectangle){x - 2, y - 2, CELL - 2, CELL - 2}, 2.0f,
                         MAROON);
}

/**
 * @brief Draw every swatch
 *
 * @param none
 * @return none
 */
static void draw_swatches(void) {
  for (int i = 0; i < shown.count; ++i)
    draw_swatch(i);
}

/**
 * @brief Rectangle of one art cell
 *
 * @param x column
 * @param y row
 * @return rectangle
 */
static Rectangle cell_rect(int x, int y) {
  return (Rectangle){520.0f + x * ART_CELL, 100.0f + y * ART_CELL, ART_CELL,
                     ART_CELL};
}

/**
 * @brief Draw the indexed test art through the shown palette
 *
 * @param none
 * @return none
 */
static void draw_art(void) {
  for (int y = 0; y < ART_H; ++y)
    for (int x = 0; x < ART_W; ++x)
      DrawRectangleRec(cell_rect(x, y), palette_at(&shown, ART[y][x] - '0'));
}

/**
 * @brief Move the swatch selection
 *
 * @param none
 * @return none
 */
static void update_select(void) {
  int dx = (int)(IsKeyPressed(KEY_RIGHT) - IsKeyPressed(KEY_LEFT));
  int dy = (int)(IsKeyPressed(KEY_DOWN) - IsKeyPressed(KEY_UP));
  if ((dx != 0 || dy != 0) && shown.count > 0)
    selected = (selected + dx + dy * COLS + shown.count) % shown.count;
}

/**
 * @brief Handle the tint, reset and swap keys
 *
 * @param none
 * @return none
 */
static void update_actions(void) {
  if (IsKeyPressed(KEY_T))
    tint = !tint, palette_apply();
  if (IsKeyPressed(KEY_R))
    palette_reset();
  if (IsKeyPressed(KEY_X))
    palette_swap(&shown, selected, 0);
}

/**
 * @brief Handle every key
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_select();
  update_actions();
}

/**
 * @brief Draw the index, the hex code and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  Color c = palette_at(&shown, selected);
  DrawText(TextFormat("index %d  #%02X%02X%02X  colors %d", selected, c.r, c.g,
                      c.b, shown.count),
           10, 10, 16, DARKGRAY);
  DrawText("arrows: select  T: tint  X: swap  R: reset  Esc: quit", 10, 400, 16,
           GRAY);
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
  draw_swatches();
  draw_art();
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
 * @brief Open the window and load the palette
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x23: Palette");
  if (!palette_load(&base, PALETTE_PATH))
    palette_parse(&base, "GIMP Palette\n 0 0 0 black\n255 255 255 white\n");
  palette_copy(&shown, &base);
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
cd lessons/0x23-palette
make run
```

## Line by line

### `palette_t`

A fixed array of 64 colors and a count. On arm64 it is 64 x 4 + 4 = 260 bytes with padding - small enough to copy freely.

### `rgb_ok`

Channels are bytes; values outside 0-255 would truncate on cast. Reject before casting.

### `palette_line`

`sscanf("%d %d %d")` returns how many numbers it read; metadata and comment lines read fewer than three. Capacity is checked before the write, the channels are validated, alpha is set opaque, and `count++` appends.

### `parse_text`

Copy into a mutable buffer (the input is `const`). `snprintf` returns the length it *wanted* to write, so a result of `TEXT_MAX` or more means the text did not fit, and we return with zero colors instead of using a cut copy. Then `strtok` by newline. `strtok` writes terminators into the copy and keeps hidden state between calls - the reason for `strtok_r` in threaded code.

### `palette_parse`

Parse into a temporary, commit only if something was found. On failure the caller's palette is untouched - the same parse-then-commit pattern as `0x1A`.

### `palette_load`

Bounded file read from `0x12`, then parse. A missing file is `false`, no change. `file_read` stops when the buffer is full, so a count of exactly `TEXT_MAX - 1` means the file may have been cut in half. We refuse it.

How big must the buffer be? A line such as ` 12  12 100<tab>Dungeon stone shade number 12` is about 41 bytes with its newline, so 64 of them need about 2,650 bytes. An earlier version of this lesson had a 2,048-byte buffer and lost the last colors of such a file without a word. `TEXT_MAX` is 8,192 bytes, which is 128 bytes for each of the 64 lines, and anything longer is reported as a failure instead of being cut.

### `palette_at` and `palette_find`

Bounds-checked lookup returns `BLANK` (all zeros) out of range. Exact search compares the three channels; alpha is ignored because palette entries are opaque.

### `dist2` and `consider`

The squared distance accumulates in `long` so 3 x 255^2 cannot overflow. The `nearest_t` record tracks the best index and distance so far - initialized to `-1` to mean "nothing yet".

### `palette_nearest`

One pass, O(n). Returns `-1` for an empty palette. Ties keep the first.

### `palette_swap`

Bounds-check both indices, then exchange. This is a remap: all art referencing those indices changes.

### `palette_copy`

`*dst = *src` copies the struct by value. The array beyond `count` is copied too - harmless, and it makes the copy exact.

### `mix` and `palette_blend`

Per-channel linear interpolation, clamped before the cast. Alpha is set opaque. Blending in sRGB is not physically accurate, but for a tint it looks fine.

### `palette_tint`

Every entry toward one color. Because it runs on a copy of the base, repeated toggles do not accumulate.

### `palette_reset` and `palette_apply`

`reset` copies the base and clears the flag. `apply` copies the base and re-applies the tint if on. Both rebuild `shown` from `base`, so a tint can never stack on top of an older tint. The `X` swap is the exception: it edits `shown` directly, so it lasts only until the next `T` or `R` rebuilds the palette from `base`.

### The art and swatches

`ART` stores palette indices as characters; `ART[y][x] - '0'` converts a digit to an index. Drawing looks each up in `shown`. Change `shown` and every cell changes - the palette is a layer over the art.

`update` wraps the selection with `(selected + d + count) % count` so it stays in `0..count-1` even for negative steps.

## Under the hood

- **Indexed color history.** VGA mode 13h was 320x200 with 256 palette entries. Games changed entries to make effects: DOOM's damage flashes, item pickup tints, and the radiation suit all swapped palettes.
- **Palette cycling.** Lava and water animate by rotating a range of palette entries each tick - the pixels never change, only their colors.
- **PLAPAL as data.** DOOM's `PLAYPAL` lump holds 14 full palettes; the engine picks one per frame based on the player's state.
- **RGBA today.** GPUs sample colors directly, so shaders apply tints instead. The palette remains an art constraint and a tool for pixel games.
- **Gamma.** Blending encoded sRGB values darkens more than physically correct blending in linear light would. For a 60% tint the difference is small; for careful gradients, convert to linear, blend, convert back.
- **Distance metrics.** RGB Euclidean is cheap and wrong perceptually. Weighted RGB (`0.299r, 0.587g, 0.114b`) approximates luminance; CIELAB approximates human vision better and costs more.
- **Remapping as a feature.** Swap-based palette effects can animate a whole scene, and the same table can drive a colorblind-friendly variant.
- **Transparency.** Index 0 is reserved for transparent in the final asset spec. In this demo it is an ordinary opaque color; the game layer decides which index alpha-blends.
- **Memory.** Two palettes are 520 bytes. The expensive thing is the art, not the palette.

## Testing

`make test` runs `tests/palette_test.c` against the real `palette.c`:

- two colors parse from a small GPL text
- broken lines and out-of-range channels are ignored
- 100 entries stop at `PALETTE_MAX`
- a failed parse keeps the previous palette
- `palette_at` is bounds-checked and `palette_find` is exact
- a file loads through the text reader
- nearest finds exact and close colors, and returns `-1` for an empty palette
- swap exchanges entries and ignores bad indices
- copy duplicates the palette
- blend hits both ends and the middle
- a full tint replaces every channel
- a full 64-color file with long color names keeps every color
- a file longer than the buffer is refused and the old palette stays

The "failed parse keeps the old palette" and "nearest on empty" tests are the ones that guard real crash-or-loss cases.

## Common mistakes

- **Tinting the tinted palette.** Always rebuild from the base or effects stack up.
- **Forgetting to clamp channel blends.** The cast wraps instead of saturating.
- **Using Euclidean distance where the square root is needed.** Only ordering matters, so squared is right - but do not mix squared and unsquared values.
- **Ignoring the directory dot in an extension** (from `0x1A`).
- **Assuming palette order is meaningful.** It is art-defined; indices are identifiers.
- **Editing the palette while iterating art that references it.** Indices can go stale.
- **Forgetting that `strtok` modifies its input.** Copy first.
- **Expecting 8-bit indexed assets to be RGBA PNGs.** Convert at export.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make run` shows the swatches, and the arrows move the selection.
- `T` tints everything towards red, and pressing it again brings the original colors back.
- `X` swaps the selected color with index 0; pressing `X` once more undoes it. `R` resets the palette.
- You can say why 64 colors fit in 256 bytes: each color takes 4 bytes.

## Exercises

1. Add channel editing: `+`/`-` change the selected color's red, green and blue.
2. Implement palette cycling over a range of indices and animate it.
3. Build a colorblind-friendly variant by remapping red and green entries.
4. Save the edited palette back as `.gpl` with `file_write`.
5. Add nearest-color matching to an imported image: reduce a PNG to the palette.
6. Draw the same art with RGBA colors and with the indexed palette, and compare.
7. Add a gamma-correct blend and compare the tint visually.
8. Use the palette from a shader uniform instead of CPU colors.

## Answers

1. Choose a channel, add or subtract 8, and stop at 0 and 255. Do the math in an `int` first: an `unsigned char` at 250 plus 8 wraps around to 2.
2. Save the last color of the range, move the others up by one, and put the saved one first. Do this about 10 times per second. Water and fire move although no pixel index changes.
3. Many people cannot tell red from green, but blue and orange stay apart for most of them. Copy the palette and replace red entries with orange and green entries with blue. Differ in brightness as well.
4. Write the line `GIMP Palette`, then one line per color with `%3d %3d %3d name`. Load the file again and compare: both palettes must be equal.
5. For each pixel call `palette_nearest` and store the color it points to. A 100x100 image with 64 colors needs 640,000 comparisons, which is fine at load time.
6. With exact palette colors both pictures look the same. The difference shows when you press `T`: the indexed art changes by editing 64 colors, the RGBA art would need every pixel changed.
7. Raise each channel (0 to 1) to the power 2.2, blend, and raise the result to 1/2.2. A half blend of black and white then gives about 186 instead of 127, which looks like the middle to your eyes.
8. Put the 64 colors into a texture of 64x1 pixels with point filtering, draw the index as a gray value, and let the shader look the color up. Lesson `0x70` does this.

## What you learned

- A palette is a shared project resource: one list of colors used by all art.
- Indexed pixels store palette indices; changing the palette recolors everything that uses it.
- GPL is a simple text format, parsed line by line into a bounded array.
- Nearest-color search uses squared RGB distance; the square root is unnecessary.
- Swap is a remap, copy is a struct assignment, blend interpolates, and tint blends the whole palette.
- Rebuild effects from a base palette so they do not accumulate.
- Palette tricks are historical and still useful for pixel art.

## Next

[Lesson 0x24 - Math Extensions](chapter-0x24-math-extensions.md): the extra
vector and geometry helpers the renderer will need.
