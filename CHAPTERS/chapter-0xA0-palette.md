# Lesson 0xA0 - Palette

> **Before you start:** [Lesson 0x9F - Gameplay Milestone](chapter-0x9F-gameplay-milestone.md)
>
> **Goal:** one box of paints for the whole game. 64 colors, built by a simple rule, with "transparent" in slot 0; a search for the nearest color; and a palette file that Aseprite opens, so drawing program and game agree.
>
> **Files:** [`lessons/0xA0-palette/`](../lessons/0xA0-palette/)

Controls: move the mouse over a color to read its number, `E` writes `assets/kengine.gpl`, `Esc` quit.

By the end you will be able to explain why a game limits its colors, how two bits per channel give 64 combinations, how the distance between two colors is measured, and why slot 0 must never be a real color.

## What you need

- Lessons `0x1A` (Aseprite basics) and `0x23` (palette) finished
- `clang-format` for the format check

## Why only 64 colors?

A painter with a small box of paints makes pictures that fit together. Twelve people drawing with 16 million colors make twelve different worlds. A shared list of colors, a **palette**, holds the art of a game together: the red of the lava is the same red as the heart in the HUD.

## A cube of colors

Every color on the screen is a mix of red, green and blue, each from 0 to 255. We allow four steps for each: 0, 85, 170 and 255. Three channels with four steps give `4 * 4 * 4 = 64` colors. Picture a cube of 4 x 4 x 4 small boxes, with red, green and blue as its three edges.

The number of a color says where it is in the cube:

```
number = red step * 16 + green step * 4 + blue step
```

Step 1, 2, 3 for red, green, blue is `1 * 16 + 2 * 4 + 3 = 27`, and its color is (85, 170, 255), a light blue. The way back uses division:

```c
int r = (i / 16) * 85;
int g = ((i / 4) % 4) * 85;
int b = (i % 4) * 85;
```

For 27: `27 / 16 = 1`, `(27 / 4) % 4 = 6 % 4 = 2`, `27 % 4 = 3`.

## Slot 0 is glass

A sprite is a rectangle, but an imp is not. The pixels around it must be see-through. Aseprite reserves one palette entry for that, and it is number 0. So slot 0 is **transparent**: alpha 0, nothing is drawn.

In the cube, number 0 would be black, and we need black. It moves to slot 1. The color that lived there, the very dark blue (0, 0, 85), is given up; it is hard to tell from black.

| Slot | Color | Use |
| --- | --- | --- |
| 0 | transparent | nothing |
| 1 | (0, 0, 0) | black |
| 2 to 63 | the cube | everything else |

What happens without this rule? The outline of a sprite is drawn in color 0, Aseprite exports it as see-through, and the imp has holes.

## The nearest color

You have a photo of a brick with the color (100, 100, 100). Which of the 64 is closest? Treat red, green and blue like coordinates and measure the distance, as with points in a room:

| candidate | differences | squared and added |
| --- | --- | --- |
| 21: (85, 85, 85) | 15, 15, 15 | 225 + 225 + 225 = 675 |
| 42: (170, 170, 170) | 70, 70, 70 | 14700 |
| 1: (0, 0, 0) | 100, 100, 100 | 30000 |

21 wins. The square root is left out: it would change the numbers, but not the order.

A color with alpha 0 gets slot 0. All others search from slot 1 on, so a visible pixel can never turn into glass.

## New words

| Word | Meaning |
| --- | --- |
| palette | the list of allowed colors |
| channel | one of red, green, blue or alpha |
| alpha | how solid a color is: 0 is invisible, 255 is solid |
| index | the number of a palette entry |
| color cube | all combinations of a few steps of red, green and blue |
| distance | how different two colors are |
| GPL file | a text file with one color per line, from the program GIMP |

## The code

```
assets/
  kengine.gpl    <- the palette for Aseprite, written by this program
src/
  main.c         <- entry point
  game.c         <- swatches and export
  game.h
  palette.c      <- the 64 colors, search, export
  palette.h
tests/
  palette_test.c <- every entry, nearest colors, the file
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
// Entry that means "draw nothing here".
#define PALETTE_CLEAR 0
// Entry that holds black.
#define PALETTE_BLACK 1

/**
 * @brief A list of colors
 */
typedef struct {
  Color colors[PALETTE_MAX]; // Entries in order.
  int count;                 // Number used.
} palette_t;

/**
 * @brief Fill in the kENGINE palette: transparent, black and a 4x4x4 color cube
 *
 * @param p palette
 * @return none
 */
void palette_init(palette_t *p);

/**
 * @brief Number of entries
 *
 * @param p palette
 * @return entry count
 */
int palette_count(const palette_t *p);

/**
 * @brief One entry
 *
 * @param p palette
 * @param i entry number
 * @return color, BLANK when out of range
 */
Color palette_color(const palette_t *p, int i);

/**
 * @brief Find an exact color
 *
 * @param p palette
 * @param c color
 * @return entry number, or -1
 */
int palette_find(const palette_t *p, Color c);

/**
 * @brief Find the closest color
 *
 * @param p palette
 * @param c color
 * @return entry number, 0 for a transparent color, -1 when the palette is empty
 */
int palette_nearest(const palette_t *p, Color c);

/**
 * @brief Write the palette as a GIMP palette file, which Aseprite opens
 *
 * @param p palette
 * @param path file path
 * @return true when the whole file was written
 */
bool palette_save_gpl(const palette_t *p, const char *path);

#endif // PALETTE_H
```

```c
// src/palette.c
#include "palette.h"
#include <stdio.h>

/**
 * @brief Fill one entry of the color cube
 *
 * @param p palette
 * @param i entry number, 0 to 63
 * @return none
 */
static void fill_color(palette_t *p, int i) {
  int r = (i / 16) * 85;
  int g = ((i / 4) % 4) * 85;
  int b = (i % 4) * 85;
  p->colors[i] =
      (Color){(unsigned char)r, (unsigned char)g, (unsigned char)b, 255};
}

void palette_init(palette_t *p) {
  p->count = PALETTE_MAX;
  for (int i = 0; i < PALETTE_MAX; ++i)
    fill_color(p, i);
  p->colors[PALETTE_CLEAR] = BLANK;
  p->colors[PALETTE_BLACK] = BLACK;
}

int palette_count(const palette_t *p) { return p->count; }

Color palette_color(const palette_t *p, int i) {
  if (i < 0 || i >= p->count)
    return BLANK;
  return p->colors[i];
}

/**
 * @brief Squared distance between an entry and a color
 *
 * @param p palette
 * @param i entry number
 * @param c color
 * @return red, green and blue differences squared and added
 */
static int color_dist(const palette_t *p, int i, Color c) {
  int dr = p->colors[i].r - c.r;
  int dg = p->colors[i].g - c.g;
  int db = p->colors[i].b - c.b;
  return dr * dr + dg * dg + db * db;
}

int palette_find(const palette_t *p, Color c) {
  for (int i = 0; i < p->count; ++i)
    if (p->colors[i].a == c.a && color_dist(p, i, c) == 0)
      return i;
  return -1;
}

/**
 * @brief Find the closest entry, leaving out the transparent one
 *
 * @param p palette
 * @param c color
 * @return entry number
 */
static int nearest_solid(const palette_t *p, Color c) {
  int best = PALETTE_BLACK;
  for (int i = best; i < p->count; ++i)
    if (color_dist(p, i, c) < color_dist(p, best, c))
      best = i;
  return best;
}

int palette_nearest(const palette_t *p, Color c) {
  if (p->count == 0)
    return -1;
  return c.a == 0 ? PALETTE_CLEAR : nearest_solid(p, c);
}

/**
 * @brief Write the header and every entry
 *
 * @param p palette
 * @param f open file
 * @return none
 */
static void write_gpl(const palette_t *p, FILE *f) {
  fprintf(f, "GIMP Palette\nName: kENGINE\nColumns: 16\n#\n");
  for (int i = 0; i < p->count; ++i)
    fprintf(f, "%3d %3d %3d %d\n", p->colors[i].r, p->colors[i].g,
            p->colors[i].b, i);
}

bool palette_save_gpl(const palette_t *p, const char *path) {
  FILE *f = fopen(path, "w");
  if (!f)
    return false;
  write_gpl(p, f);
  bool ok = !ferror(f);
  return fclose(f) == 0 && ok;
}
```

```c
// src/game.c
#include "game.h"
#include "palette.h"
#include "raylib.h"

// Swatches per row, swatch step and the corner of the grid.
#define COLUMNS 16
#define STEP 44
#define LEFT 48
#define TOP 100
// Where E writes the palette.
#define GPL_PATH "assets/kengine.gpl"

// The palette.
static palette_t p;
// Result of the last export.
static const char *msg = "E writes " GPL_PATH;

/**
 * @brief Export the palette when E goes down
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_E))
    msg = palette_save_gpl(&p, GPL_PATH) ? "written" : "could not write";
}

/**
 * @brief Rectangle of a swatch
 *
 * @param i entry number
 * @return screen rectangle
 */
static Rectangle swatch(int i) {
  return (Rectangle){(float)(LEFT + (i % COLUMNS) * STEP),
                     (float)(TOP + (i / COLUMNS) * STEP), STEP - 4, STEP - 4};
}

/**
 * @brief Draw every swatch with a thin border
 *
 * @param none
 * @return none
 */
static void draw_swatches(void) {
  for (int i = 0; i < palette_count(&p); ++i) {
    DrawRectangleRec(swatch(i), palette_color(&p, i));
    DrawRectangleLinesEx(swatch(i), 1.0f, LIGHTGRAY);
  }
}

/**
 * @brief Swatch under the mouse
 *
 * @param none
 * @return entry number, or -1
 */
static int hovered(void) {
  for (int i = 0; i < palette_count(&p); ++i)
    if (CheckCollisionPointRec(GetMousePosition(), swatch(i)))
      return i;
  return -1;
}

/**
 * @brief Draw the number and value of the swatch under the mouse
 *
 * @param none
 * @return none
 */
static void draw_hovered(void) {
  int i = hovered();
  Color c = palette_color(&p, i);
  if (i >= 0)
    DrawText(TextFormat("%d: %d %d %d, alpha %d", i, c.r, c.g, c.b, c.a), LEFT,
             300, 20, DARKGRAY);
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
  DrawText("Shared Palette", 250, 40, 36, MAROON);
  draw_swatches(), draw_hovered();
  DrawText(msg, LEFT, 360, 20, DARKGRAY);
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

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xA0: Palette");
  palette_init(&p);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xA0-palette
make run
```

Four rows of sixteen colors appear. The first field is empty: that is slot 0. Move the mouse over a field and read, for example, `27: 85 170 255, alpha 255`.

In Aseprite, open the palette menu above the colors, choose "Load Palette" and pick `assets/kengine.gpl`. From now on you draw with the colors of the game.

## Line by line

### `fill_color`

Splits the number into three steps and multiplies each by 85. The largest step, 3, gives `3 * 85 = 255`, exactly the maximum. That is why the step is 85.

### `palette_init`

Fills all 64 entries by the rule, then changes the first two: `BLANK` in slot 0 and `BLACK` in slot 1.

### `palette_color`

A number outside the palette gives `BLANK`. A wrong index draws nothing instead of reading foreign memory.

### `color_dist`

Three differences, squared and added. Squaring makes negative differences positive and counts one big difference more than several small ones.

### `palette_find`

Looks for exactly this color, alpha included, and answers -1 if it is not there. `0xA7` uses it to find pixels that do not belong.

### `nearest_solid` and `palette_nearest`

`nearest_solid` starts with black as the best and replaces it whenever another entry is closer. `palette_nearest` handles the two special cases first: an empty palette and a transparent color.

### `write_gpl` and `palette_save_gpl`

The file is plain text. The first lines are:

```
GIMP Palette
Name: kENGINE
Columns: 16
#
  0   0   0 0
  0   0   0 1
  0   0 170 2
```

`%3d` pads each number to three places, so the columns line up. The format has no place for alpha, so slots 0 and 1 look the same in the file; Aseprite treats entry 0 as transparent because the sprite says so. `ferror` and `fclose` report whether everything was written.

### The demo

`swatch` computes the rectangle of a field from its number: the rest of `i / 16` is the column, the quotient is the row. `hovered` asks each rectangle whether the mouse is inside.

## Under the hood

- **One byte per pixel.** A picture that stores palette numbers needs one byte per pixel instead of four. A 256 x 256 image takes 64 KB instead of 256 KB. The PNG files of the next lessons are stored that way.
- **What the graphics card gets.** raylib turns the numbers into full colors when it loads the PNG. The palette is a rule for the art, not a limit of the engine.
- **Palette swaps.** With indexed art a red imp becomes a blue one by exchanging a few entries. Old games made many enemies out of one drawing.
- **Eyes are not rulers.** People see differences in green better than in blue. Better formulas weigh the channels, for example `2 * dr * dr + 4 * dg * dg + 3 * db * db`.
- **Why a rule and not 64 favorites?** A rule can be computed, tested and explained. Many games choose by hand; then the list itself is the art.

## Testing

`make test` runs `tests/palette_test.c`:

- there are 64 entries, slot 0 is transparent, slot 1 is black, 27 is (85, 170, 255) and 63 is white
- numbers outside give `BLANK`
- every entry finds itself, so no color is in the list twice
- (10, 10, 10) becomes 1, (250, 5, 5) becomes 48, (100, 100, 100) becomes 21
- a transparent red becomes slot 0, whatever its red says
- `assets/kengine.gpl` is exactly what the code writes

## Common mistakes

- **Black in slot 0.** Outlines turn into holes.
- **Searching from 0.** A dark pixel is closest to "transparent" and vanishes.
- **Changing the palette in the drawing program only.** Export it from the code and load it there, never the other way around by hand.
- **Comparing colors without alpha.** Transparent black and solid black look equal.
- **Taking the square root.** It costs time and changes nothing.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The first field shows the background, the second is black, the last one white.
- Field 48 is pure red: 255 0 0.
- `make test` prints no assertion message.
- Change one number in `assets/kengine.gpl`: `make test` fails. Press `E` in the demo, and it passes again.

## Exercises

1. Compute the number of pure yellow.
2. Compute the color of number 38.
3. Show the nearest color to the pixel under the mouse.
4. Convert a photo.
5. Make the photo smoother.
6. Weigh the channels.
7. Load a palette from a file.
8. Swap colors.

## Answers

1. Red step 3, green step 3, blue step 0: `3 * 16 + 3 * 4 + 0 = 60`.
2. `38 / 16 = 2`, `(38 / 4) % 4 = 1`, `38 % 4 = 2`, so (170, 85, 170), a purple.
3. `GetImageColor` on an image loaded from disk, `palette_nearest`, and two rectangles side by side.
4. Load an image, replace each pixel by `palette_color(&p, palette_nearest(&p, c))` with `ImageDrawPixel`, and export it.
5. Give the difference between the old and the new color to the neighbors: 7/16 to the right, 3/16, 5/16 and 1/16 to the row below. This is Floyd-Steinberg dithering.
6. Use the formula from "Under the hood" in `color_dist` and compare a photo before and after.
7. Skip the lines up to `#`, then read three numbers per line with `fscanf`. `0xA7` contains such a reader.
8. Exchange the entries 32 and 2 and draw an indexed picture by looking up each pixel: red parts turn blue.

## What you learned

- A small shared palette holds the art together.
- Three channels with four steps give 64 colors, and the number is computed from the steps.
- Slot 0 is transparent, and black has its own slot.
- The nearest color has the smallest sum of squared differences.
- The palette file is written by the code and checked by a test.

## Next

[Lesson 0xA1 - Tiles](chapter-0xA1-tiles.md): walls and floors, eight to a picture.
