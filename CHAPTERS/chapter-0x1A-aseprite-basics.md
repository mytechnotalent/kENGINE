# Lesson 0x1A - Aseprite Basics

> **Before you start:** [Lesson 0x19 - Git and Asset Layout](chapter-0x19-git-and-asset-layout.md)
>
> **Goal:** learn the art tool that makes every visual in this game, and build the small C tool that reads its palette export. By the end you know how Aseprite files are organized, how to export what the game needs, and how a `.gpl` palette becomes drawable colors.
>
> **Files:** [`lessons/0x1A-aseprite-basics/`](../lessons/0x1A-aseprite-basics/)

Controls: arrows select a swatch, `R` reloads the palette file, `Esc` exits.

This lesson is different from the previous ones: it is half about an external tool and half about code. The code is a palette browser - 16 colors read from `assets/palette.gpl`, shown as swatches, with the selected color previewed and its hex code printed.

## What you need

- Lesson `0x19` finished
- Aseprite (this chapter documents the workflow; the code runs without it)
- `clang-format` for the format check

## What Aseprite is

Aseprite is a pixel-art editor built around a few strong ideas:

- **Pixels are the unit.** You draw on an exact grid, with no anti-aliasing unless you ask.
- **Layers** stack drawings that can be hidden, reordered and blended.
- **Frames** make it an animation tool, and **tags** name ranges of frames.
- **A palette** is a first-class object, shared across the whole sprite.
- **The source file is editable forever.** The `.aseprite` document keeps layers, frames, tags and palette - not only the final pixels.

That last point is why the project keeps sources: `assets/art/src/imp.aseprite` is editable; `assets/art/export/imp.png` is a render.

## Canvas and color mode

A new document asks for size and color mode:

- **RGBA** - every pixel stores red, green, blue and alpha. Good for effects and transparency, and what our textures use.
- **Indexed** - every pixel stores an index into the palette. Smaller files, and enforcing the shared palette is automatic.

The book's assets are drawn in RGBA and disciplined by the shared palette, with indexed mode as an option when strictness matters.

Sizes follow the plans from the spec lessons: 128x128 for standard wall textures, 256x256 for standard enemy frames, larger only for hero assets. Start with the final size - rescaling pixel art destroys it.

## Layers

```
+---------------------------+
| fx        muzzle flash    |  opacity 100, blend normal
+---------------------------+
| character imp, body      |  opacity 100
+---------------------------+
| background dark backdrop  |  opacity 100
+---------------------------+
```

Layers let you edit one thing without touching the others, animate some and hold others, and toggle visibility while testing. Keep the number small and the names clear. Export settings decide which layers end up in the PNG.

## Frames, tags and onion skin

An animation is a sequence of frames. A **tag** names a range and its playback direction:

```
frames:  0 1 2 3 4 5 6 7
tags:    [ idle  ] [ walk      ] [ attack ]
```

Tags are what the game will look up later - "play walk" - instead of hardcoding frame numbers. Give each frame a duration in milliseconds; a walk cycle at 100 ms per frame is 10 frames per second.

**Onion skin** shows the previous and next frames ghosted, which is how you keep a walk cycle consistent. It is display only; it is not exported.

## The palette

One palette is shared by all art in the project. Aseprite's palette panel holds the colors; each pixel either references them (indexed) or merely uses them (RGBA).

Export the palette as a GIMP palette, `.gpl`:

```
GIMP Palette
Name: kENGINE
Columns: 8
#
 24  24  24 near black
 56  56  56 dark gray
...
```

The format is plain text:

- the first line is the magic `GIMP Palette`
- metadata lines follow: `Name:`, `Columns:`
- `#` starts a comment
- every other line is `red green blue name`, three integers 0-255

The starter palette in `assets/palette.gpl` has 16 draft colors. The final palette is an art decision made along with the textures - but the format and the tool are ready for it.

## Drawing aids

- **Pixel-perfect mode** removes the extra pixels a freehand stroke leaves at corners.
- **Grid and symmetry** keep tiles and characters aligned.
- **Tile mode** previews seamless edges, essential for wall textures that repeat.
- **Slices** mark named rectangles inside a sprite - for a 9-slice UI panel or a named region.

## The export pipeline

Aseprite can export many things; the game needs two:

1. **The PNG** - a single image, sometimes a sprite sheet with every frame.
2. **The JSON metadata** - frame rectangles, durations, tags.

From the command line:

```sh
aseprite -b imp.aseprite --sheet imp.png --data imp.json --format json-array
```

`-b` is batch mode (no window), `--sheet` packs the frames into one texture, `--data` writes the metadata. The game loads the texture once and picks frames by rectangle, exactly as `0x08` did.

For Tiled, export the tileset PNG with a fixed grid - Tiled slices it into tiles.

Keep both: the `.aseprite` source in `art/src`, the exports in `art/export`.

## New words

| Word | Meaning |
| --- | --- |
| sprite | one small image, often animated |
| canvas | the drawing area in pixels |
| layer | a stacked drawing that can be edited alone |
| frame | one image of an animation |
| tag | a named range of frames |
| onion skin | ghosted neighboring frames |
| palette | the set of colors |
| indexed color | pixels storing palette indices |
| GPL | GIMP palette, a text color list |
| swatch | one color square in a palette |
| slice | a named rectangle inside a sprite |
| export | writing a file for another program |

## The code

```
src/
  main.c      <- entry point
  game.c      <- swatch browser
  game.h
  palette.c   <- GPL parsing and queries
  palette.h
  textfile.c  <- file and line helpers, reused from 0x12
  textfile.h
tests/
  palette_test.c <- parse, bad lines, limits, keep, query, load, wrap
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

// Maximum size of a palette text in bytes, terminator included.
#define PALETTE_TEXT 4096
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
 * @return true when the text fits in PALETTE_TEXT and has a color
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
 * @brief Wrap an index around both ends of the palette
 *
 * @param p palette
 * @param i index, may be negative or too large
 * @return index in 0..count-1, or 0 for an empty palette
 */
int palette_wrap(const palette_t *p, int i);

/**
 * @brief Index of an exact color
 *
 * @param p palette
 * @param c color
 * @return index, or -1 when missing
 */
int palette_find(const palette_t *p, Color c);

#endif // PALETTE_H
```

```c
// src/palette.c
#include "palette.h"
#include "textfile.h"
#include "raylib.h"
#include <stdio.h>
#include <string.h>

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
 * @brief Parse text into a palette, working on a copy
 *
 * @param p palette
 * @param text palette text, shorter than PALETTE_TEXT
 * @return none
 */
static void parse_text(palette_t *p, const char *text) {
  char copy[PALETTE_TEXT];
  snprintf(copy, sizeof(copy), "%s", text);
  p->count = 0;
  for (char *line = strtok(copy, "\n"); line; line = strtok(NULL, "\n"))
    palette_line(p, line);
}

bool palette_parse(palette_t *p, const char *text) {
  palette_t tmp = {0};
  if (strlen(text) < PALETTE_TEXT)
    parse_text(&tmp, text);
  if (tmp.count > 0)
    *p = tmp;
  return tmp.count > 0;
}

bool palette_load(palette_t *p, const char *path) {
  char text[PALETTE_TEXT + 1];
  if (file_read(path, text, sizeof(text)) < 0)
    return false;
  return palette_parse(p, text);
}

Color palette_at(const palette_t *p, int i) {
  if (i < 0 || i >= p->count)
    return BLANK;
  return p->colors[i];
}

int palette_wrap(const palette_t *p, int i) {
  if (p->count == 0)
    return 0;
  return (i % p->count + p->count) % p->count;
}

int palette_find(const palette_t *p, Color c) {
  for (int i = 0; i < p->count; ++i)
    if (p->colors[i].r == c.r && p->colors[i].g == c.g && p->colors[i].b == c.b)
      return i;
  return -1;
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
#define CELL 48
// Used when the palette file is missing.
#define FALLBACK "GIMP Palette\n 0 0 0 black\n255 255 255 white\n"

// Loaded palette.
static palette_t palette;
// Selected index.
static int selected;

/**
 * @brief Draw one swatch and its selection box
 *
 * @param i index
 * @return none
 */
static void draw_swatch(int i) {
  int x = 20 + (i % COLS) * CELL;
  int y = 60 + (i / COLS) * CELL;
  DrawRectangle(x, y, CELL - 8, CELL - 8, palette_at(&palette, i));
  if (i == selected)
    DrawRectangleLinesEx((Rectangle){x - 2, y - 2, CELL - 4, CELL - 4}, 2.0f,
                         MAROON);
}

/**
 * @brief Draw every swatch
 *
 * @param none
 * @return none
 */
static void draw_swatches(void) {
  for (int i = 0; i < palette.count; ++i)
    draw_swatch(i);
}

/**
 * @brief Draw the selected color large with its hex code
 *
 * @param none
 * @return none
 */
static void draw_preview(void) {
  Color c = palette_at(&palette, selected);
  DrawRectangle(500, 120, 200, 200, c);
  DrawRectangleLines(500, 120, 200, 200, DARKGRAY);
  DrawText(TextFormat("#%02X%02X%02X", c.r, c.g, c.b), 500, 330, 20, DARKGRAY);
}

/**
 * @brief Draw the index and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("index: %d / %d", selected, palette.count), 500, 60, 16,
           DARKGRAY);
  DrawText("arrows: select   R: reload   Esc: quit", 500, 370, 16, GRAY);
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
  draw_preview();
  draw_hud();
  EndDrawing();
}

/**
 * @brief Move the selection and reload the palette
 *
 * @param none
 * @return none
 */
static void update(void) {
  int dx = (int)(IsKeyPressed(KEY_RIGHT) - IsKeyPressed(KEY_LEFT));
  int dy = (int)(IsKeyPressed(KEY_DOWN) - IsKeyPressed(KEY_UP));
  if (IsKeyPressed(KEY_R))
    palette_load(&palette, PALETTE_PATH);
  selected = palette_wrap(&palette, selected + dx + dy * COLS);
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
 * @brief Load the palette and set the frame cap
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  if (!palette_load(&palette, PALETTE_PATH))
    palette_parse(&palette, FALLBACK);
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x1A: Aseprite");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
```

`textfile.h` and `textfile.c` are the same module as Lesson `0x12`: a bounded file read plus in-place line splitting and trimming. Its listing is not repeated here; see that chapter.

## Build and run

```sh
cd lessons/0x1A-aseprite-basics
make run
```

## Line by line

### `rgb_ok`

Three range checks joined by `&&`. Channels are bytes, so anything outside 0-255 would be truncated by the cast and silently produce a wrong color.

### `palette_line`

```c
if (p->count >= PALETTE_MAX || sscanf(line, "%d %d %d", &r, &g, &b) != 3 ||
    !rgb_ok(r, g, b))
  return;
p->colors[p->count++] =
    (Color){(unsigned char)r, (unsigned char)g, (unsigned char)b, 255};
```

`sscanf` returns how many conversions succeeded. Header lines (`GIMP Palette`, `Name: kENGINE`, `#`) convert zero or one, so `!= 3` rejects them. The three `&` pass addresses where the numbers are stored. Short-circuit `||` means `rgb_ok` runs only after `sscanf` filled the values. Alpha is always 255 - GPL has no transparency.

The post-increment `p->count++` uses the old value as the index and grows the count afterwards.

### `parse_text` and `palette_parse`

`strtok(copy, "\n")` returns the first line and remembers the rest internally. Each `strtok(NULL, "\n")` continues from there. It writes `'\0'` over the delimiters, which is why it needs a mutable copy - the input string is `const`.

`palette_parse` parses into a temporary `tmp` and copies it over `*p` only on success. A broken file therefore leaves the previous palette intact: parse into a temp, validate, then commit.

A text of `PALETTE_TEXT` (4096) characters or more is refused before parsing. The working copy has room for 4095 characters and the terminator. `snprintf` would cut a longer text without a word, and the last colors would vanish. A clear `false` is better than a palette that is missing something.

### `palette_load`

Reads the file with the bounded `file_read` from `0x12` and parses the text. The buffer is one byte bigger than the limit. A file of 5000 bytes fills it with 4096 characters, and `palette_parse` sees that this is too many and refuses. A missing file returns `false` and leaves the palette untouched.

### `palette_at` and `palette_find`

`palette_at` returns `BLANK` - the all-zero transparent color - for out-of-range indices, so drawing code never reads outside the array. `palette_find` compares channels exactly; a nearest-color search would need squared distance.

### The game

`palette` and `selected` are the state. `draw_swatch` places swatch `i` on a grid (`i % COLS` column, `i / COLS` row) and draws a selection box. `draw_preview` shows the selected color at 200x200 with `%02X` hex.

`update` computes a direction from the arrow keys, reloads on `R`, and passes the new index through `palette_wrap`:

```c
return (i % p->count + p->count) % p->count;
```

In C, `%` keeps the sign of the left number, so `-8 % 3` is `-2`, not `1`. Adding the count makes it positive, and the second `%` handles the case where it was positive already:

| `i` | count | `i % count` | `+ count` | `% count` |
| --- | --- | --- | --- | --- |
| 11 | 3 | 2 | 5 | 2 |
| -1 | 3 | -1 | 2 | 2 |
| -8 | 3 | -2 | 1 | 1 |

Adding the count only once, before a single `%`, is not enough: pressing `Up` moves by 8, and with 3 colors `0 - 8 + 3` is still negative. The wrap runs every frame, so the selection is also pulled back into range when a reload finds fewer colors.

`game_init` falls back to two colors if the file is missing, so the demo always has something valid to draw.

## Under the hood

- **GPL is text.** Parse it as text: lines, whitespace, integers. `sscanf` is a quick parser; a strict one would tokenize and validate the header too.
- **`strtok` is stateful.** Its hidden pointer makes it non-reentrant - calling it inside another `strtok` loop corrupts both. `strtok_r` takes the state explicitly.
- **`Color` is four bytes.** `{r, g, b, a}` as `unsigned char`. `BLANK` is all zeros; `WHITE` is `{255,255,255,255}`.
- **Indexed vs RGBA.** A GPL palette is a color list. In RGBA mode it guides the artist; in indexed mode it is the actual pixel storage. The engine's textures are RGBA, so the palette is a discipline, not a format.
- **The `.aseprite` format** is a binary document with chunks for frames, layers, palettes, tags and slices. That is why it cannot be diffed as text - and why `0x19` sends it to LFS.
- **PNG export** flattens to one RGBA image (or a sheet of frames). The JSON export describes rectangles and durations; the game reads both.
- **Batch mode** `aseprite -b` runs the export headlessly, which is how a build pipeline regenerates assets.
- **Color spaces.** Aseprite works in sRGB by default; GPL stores raw 8-bit sRGB triples. No conversion happens in our tool.

## Testing

`make test` runs `tests/palette_test.c` against the real `palette.c`:

- two colors parse from a small GPL text
- broken lines and out-of-range channels are ignored
- 100 entries stop at `PALETTE_MAX`
- a text of 4095 characters is read to its last line, and one of 4096 is refused
- any index, negative or too large, wraps into the palette
- a failed parse keeps the previous palette
- `palette_at` is bounds-checked and `palette_find` is exact
- a file loads through the text reader

The "failed parse keeps the old palette" test is the one that guards the parse-then-commit design.

## Common mistakes and Aseprite tips

- **Drawing at the wrong size.** Start at the final resolution; scaling pixel art is lossy.
- **Losing the source.** Commit `.aseprite`, not only PNG.
- **Ignoring the tile preview.** Seams appear when a wall texture repeats.
- **Too many colors.** Stay within the shared palette; random colors make the art inconsistent.
- **Exporting without metadata.** The JSON is what tells the game where each frame is.
- **Trusting a palette line blindly.** Validate channels before casting.
- **`strtok` on a `const` string.** It modifies the input; copy first.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Sixteen swatches appear, and the arrows move the selection.
- The hex code matches the selected color.
- Change a number in `assets/palette.gpl`, press `R`, and the swatch changes.
- `make test` finishes without an assertion message.

## Exercises

1. Add a nearest-color search using squared RGB distance.
2. Show the palette color's name by keeping the text after the three numbers.
3. Export the palette as `.hex` and add a parser for it.
4. Draw a checkerboard behind the swatches so transparency is visible.
5. Load a sprite sheet exported from Aseprite and draw frame 0.
6. Parse the Aseprite JSON metadata for frame rectangles with a small parser.
7. Add a key that copies the selected hex code to the log.
8. Sort the palette by hue and explain the change.

## Answers

1. Take the smallest `dr*dr + dg*dg + db*db`. No square root is needed, because it does not change which is smallest.
2. `sscanf` with `%n` tells you where the numbers end. Trim the rest and copy it into a fixed-size name field.
3. Write `TextFormat("%02x%02x%02x", r, g, b)` per line. To read it, use `strtoul` with base 16 and require exactly 6 digits.
4. Draw squares and choose the color with `(x + y) % 2`. Only a color with alpha below 255 lets them show.
5. The source rectangle of frame 0 is `(0, 0, frame_w, frame_h)`. Use point filtering to keep the pixels sharp.
6. Lesson `0x1B` builds the JSON parser for this. In the Aseprite file look for `frames`, then `frame` with `x`, `y`, `w` and `h`.
7. Use `SetClipboardText` for the clipboard and `log_add` from `0x13` for the log.
8. `ColorToHSV(c).x` is the hue. Grays have no real hue, so they gather at one end. Never sort a palette whose indices are used by pictures: every pixel would change color.

## What you learned

- Aseprite organizes art in layers, frames and tags inside an editable source file.
- The palette is a shared project artifact, exportable as text GPL.
- RGBA stores colors; indexed mode stores palette indices.
- The export pipeline produces a PNG plus JSON metadata the game consumes.
- Parsing text needs bounds (channel ranges, maximum entries) and must not destroy the old data on failure.
- `strtok` is stateful and modifies its input; `sscanf` reports how many conversions succeeded.

## Next

[Lesson 0x1B - Tiled Basics](chapter-0x1B-tiled-basics.md): building levels in
Tiled and reading its JSON export.
