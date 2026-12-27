# Lesson 0xA5 - Icon

> **Before you start:** [Lesson 0xA4 - HUD](chapter-0xA4-hud.md)
>
> **Goal:** the application icon. A 64 x 64 picture from Aseprite is loaded into a small pixel grid, shown five times as large, and given to the window, with an honest answer to the question where you will see it.
>
> **Files:** [`lessons/0xA5-icon/`](../lessons/0xA5-icon/)

Controls: `Esc` quit.

By the end you will be able to explain how a picture lies in memory as one long row of pixels, why every access checks its bounds, how a module can hand its pixels to raylib without a copy, and why macOS ignores a window icon.

## What you need

- Lesson `0xA4` (HUD) finished
- `clang-format` for the format check

## A grid in one row

Memory is one long street of houses, not a grid. A picture of 64 x 64 pixels is stored row after row: first the 64 pixels of row 0, then those of row 1, and so on. The pixel at (x, y) lives at

```
index = y * width + x
```

Pixel (20, 30) is number `30 * 64 + 20 = 1940`. The last one, (63, 63), is `63 * 64 + 63 = 4095`, and with number 0 that makes `64 * 64 = 4096` pixels. Each takes 4 bytes for red, green, blue and alpha: 16 KB.

## Bounds first

What is pixel (70, 0)? The formula answers 70, and that is pixel (6, 1): a wrong place, but inside. Pixel (0, 64) would be number 4096: outside, in foreign memory. So every access asks first:

```c
void icon_set(icon_t *i, int x, int y, Color c) {
  if (!icon_in_bounds(i, x, y))
    return;
  i->pixels[y * i->w + x] = c;
}
```

Writing outside does nothing, reading outside gives `BLANK`.

## From the file into the grid

```c
bool icon_load(icon_t *i, const char *path) {
  Image img = LoadImage(path);
  bool fits = img.data && img.width <= ICON_MAX && img.height <= ICON_MAX;
  if (fits)
    copy_image(i, img);
  UnloadImage(img);
  return fits;
}
```

A file can be missing (`img.data` is empty) or too large for the array of 64 x 64. In both cases the icon stays as it was and the answer is false. `UnloadImage` runs in every case, so nothing leaks.

## To the window

`SetWindowIcon` wants an `Image`: an address, a width, a height and a pixel format. Our grid already looks like that: `Color` is 4 bytes, red, green, blue, alpha, one after the other. So `icon_image` describes the pixels without copying them. This is called a **view**: a window onto the same data.

## Where will you see it?

| System | Icon of the window | Icon of the program |
| --- | --- | --- |
| Windows | `SetWindowIcon` | a resource in the `.exe` |
| Linux | `SetWindowIcon`, if the desktop shows icons | a `.desktop` file |
| macOS | none | an `.icns` file in the `.app` |

On a Mac, windows have no icons. The program runs without an error, and raylib prints this line in the terminal:

```
WARNING: GLFW: Error: 65548 Description: Cocoa: Regular windows do not have icons on macOS
```

It is not a mistake in your code. The picture in the Dock comes from the `.app` bundle, which this book builds in its last part. The drawing you make today is used there.

## New words

| Word | Meaning |
| --- | --- |
| application icon | the picture that stands for the program |
| row by row | the order in which pixels lie in memory |
| bounds | the limits of the grid |
| view | a description of data that belongs to somebody else |
| bundle | the folder that macOS shows as one `.app` |
| resource | data built into a program file on Windows |

## The code

```
assets/
  kengine.gpl   <- the palette from 0xA0
  pix.lua       <- drawing helpers from 0xA1
  icon.lua      <- draws the K on a dark plate
  icon.aseprite <- the drawing
  icon.png      <- what the program loads
src/
  main.c        <- entry point
  game.c        <- shows the icon and gives it to the window
  game.h
  icon.c        <- pixel grid, loading, view
  icon.h
tests/
  icon_test.c   <- bounds, loading, bad files, the view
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
// src/icon.h
#ifndef ICON_H
#define ICON_H

#include "raylib.h"
#include <stdbool.h>

// Maximum icon dimension.
#define ICON_MAX 64

/**
 * @brief An icon's pixels
 */
typedef struct {
  int w;                             // Width.
  int h;                             // Height.
  Color pixels[ICON_MAX * ICON_MAX]; // Pixel data.
} icon_t;

/**
 * @brief Start an empty icon
 *
 * @param i icon
 * @param w width
 * @param h height
 * @return none
 */
void icon_init(icon_t *i, int w, int h);

/**
 * @brief Set one pixel
 *
 * @param i icon
 * @param x x
 * @param y y
 * @param c color
 * @return none
 */
void icon_set(icon_t *i, int x, int y, Color c);

/**
 * @brief Read one pixel
 *
 * @param i icon
 * @param x x
 * @param y y
 * @return color, or BLANK when out of range
 */
Color icon_get(const icon_t *i, int x, int y);

/**
 * @brief Whether a point is inside the icon
 *
 * @param i icon
 * @param x x
 * @param y y
 * @return true when inside
 */
bool icon_in_bounds(const icon_t *i, int x, int y);

/**
 * @brief Total pixel count
 *
 * @param i icon
 * @return count
 */
int icon_count(const icon_t *i);

/**
 * @brief Load an image file into an icon
 *
 * @param i icon, unchanged on failure
 * @param path image file, at most 64x64
 * @return true when loaded
 */
bool icon_load(icon_t *i, const char *path);

/**
 * @brief View an icon as a raylib image without copying it
 *
 * @param i icon, which must outlive the view
 * @return image that must not be unloaded
 */
Image icon_image(icon_t *i);

#endif // ICON_H
```

```c
// src/icon.c
#include "icon.h"

/**
 * @brief Clear all pixels
 *
 * @param i icon
 * @return none
 */
static void clear_pixels(icon_t *i) {
  for (int y = 0; y < i->h; ++y)
    for (int x = 0; x < i->w; ++x)
      i->pixels[y * i->w + x] = BLANK;
}

void icon_init(icon_t *i, int w, int h) {
  i->w = w > 0 && w <= ICON_MAX ? w : 1;
  i->h = h > 0 && h <= ICON_MAX ? h : 1;
  clear_pixels(i);
}

void icon_set(icon_t *i, int x, int y, Color c) {
  if (!icon_in_bounds(i, x, y))
    return;
  i->pixels[y * i->w + x] = c;
}

Color icon_get(const icon_t *i, int x, int y) {
  if (!icon_in_bounds(i, x, y))
    return BLANK;
  return i->pixels[y * i->w + x];
}

bool icon_in_bounds(const icon_t *i, int x, int y) {
  return x >= 0 && x < i->w && y >= 0 && y < i->h;
}

int icon_count(const icon_t *i) { return i->w * i->h; }

/**
 * @brief Copy an image into an icon
 *
 * @param i icon
 * @param img image that fits
 * @return none
 */
static void copy_image(icon_t *i, Image img) {
  icon_init(i, img.width, img.height);
  for (int y = 0; y < i->h; ++y)
    for (int x = 0; x < i->w; ++x)
      icon_set(i, x, y, GetImageColor(img, x, y));
}

bool icon_load(icon_t *i, const char *path) {
  Image img = LoadImage(path);
  bool fits = img.data && img.width <= ICON_MAX && img.height <= ICON_MAX;
  if (fits)
    copy_image(i, img);
  UnloadImage(img);
  return fits;
}

Image icon_image(icon_t *i) {
  return (Image){i->pixels, i->w, i->h, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
}
```

```c
// src/game.c
#include "game.h"
#include "icon.h"
#include "raylib.h"

// Screen size of one icon pixel.
#define ZOOM 5

// The icon.
static icon_t ic;
// Whether the file was loaded.
static bool loaded;

/**
 * @brief Draw the icon pixel by pixel, five times as large
 *
 * @param none
 * @return none
 */
static void draw_icon(void) {
  for (int y = 0; y < ic.h; ++y)
    for (int x = 0; x < ic.w; ++x)
      DrawRectangle(60 + x * ZOOM, 90 + y * ZOOM, ZOOM, ZOOM,
                    icon_get(&ic, x, y));
}

/**
 * @brief Draw the size of the icon, or what went wrong
 *
 * @param none
 * @return none
 */
static void draw_status(void) {
  const char *text =
      loaded ? TextFormat("%d x %d = %d pixels", ic.w, ic.h, icon_count(&ic))
             : "assets/icon.png is missing";
  DrawText(text, 430, 120, 20, DARKGRAY);
  DrawText("Esc quit", 430, 380, 16, GRAY);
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
  DrawText("Icon", 60, 30, 36, MAROON);
  draw_icon();
  draw_status();
  EndDrawing();
}

/**
 * @brief Run until the window closes
 *
 * @param none
 * @return none
 */
static void loop(void) {
  while (!WindowShouldClose())
    draw();
}

/**
 * @brief Load the icon and give it to the window
 *
 * @param none
 * @return none
 */
static void init_icon(void) {
  icon_init(&ic, 1, 1);
  loaded = icon_load(&ic, "assets/icon.png");
  if (loaded)
    SetWindowIcon(icon_image(&ic));
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xA5: Icon");
  init_icon();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

The art is finished and lies in `assets/`, so you do not need Aseprite to run the lesson. With Aseprite installed, `make art` draws it again:

```sh
make art
```

`-b` means batch: Aseprite works without opening a window. On another system give the path yourself: `make art ASEPRITE=aseprite`.

## Build and run

```sh
cd lessons/0xA5-icon
make run
```

A golden K on a dark red plate appears, 320 pixels wide, each pixel as a square of 5 x 5. On Windows and most Linux desktops the same picture stands in the title bar and in the task bar.

## Line by line

### `icon_init` and `clear_pixels`

A side must be from 1 to 64; anything else becomes 1. Then every pixel is set to transparent.

### `icon_set`, `icon_get`, `icon_in_bounds`, `icon_count`

Write, read, ask, and count: `w * h` pixels.

### `copy_image`

`GetImageColor` knows all pixel formats, including the palette numbers of our PNG, and returns a full color. Two loops copy all 4096 pixels.

### `icon_load` and `icon_image`

Explained above. The view must never be given to `UnloadImage`: the pixels were not allocated, they are part of `icon_t`.

### `draw_icon`

One rectangle of 5 x 5 for each pixel. 4096 rectangles per frame are no problem here; a game would draw a texture instead.

### `draw_status`

Shows `64 x 64 = 4096 pixels`, or says that the file is missing.

### `init_icon`

Starts with an empty 1 x 1 icon, loads, and calls `SetWindowIcon` only when loading worked. The window must be open already, since the icon belongs to it.

## Under the hood

- **Design for 16 pixels.** Lists and title bars show the icon very small. One letter with strong contrast survives that; a detailed scene becomes a brown spot.
- **Several sizes.** `SetWindowIcons` takes a list, for example 16, 32 and 64, and the system picks. An `.icns` file goes up to 1024.
- **Transparent corners.** The plate is rounded, and the corner pixels have alpha 0, so the icon looks right on any background.
- **Large struct.** `icon_t` is over 16 KB. As a `static` variable or on the stack of a normal program that is fine; copying it in every call would not be.
- **What the view relies on.** The pixels lie without gaps, `w` per row. That holds because the index is computed with `i->w` and not with 64.

## Testing

`make test` runs `tests/icon_test.c`:

- a new icon is transparent and has `w * h` pixels, and wrong sizes become 1
- a pixel that was written is read back, and one outside is ignored
- (3, 3) lies in a 4 x 4 icon and (4, 4) does not
- the real PNG loads with 64 x 64 pixels: a clear corner, a black edge, a golden letter
- a missing file and one of 65 x 65 are refused, and the old icon stays
- the view of a 4 x 2 icon shows the same pixels at the same places

## Common mistakes

- **`x * width + y`.** The picture lies on its side, and wide pictures write outside.
- **No check of the size of a file.** A 512 x 512 picture runs over the array.
- **`UnloadImage` on a view.** The program frees memory it never got.
- **`SetWindowIcon` before `InitWindow`.** There is no window yet.
- **Searching for the bug on a Mac.** The system does not show window icons.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The enlarged icon has round, see-through corners.
- The text says `64 x 64 = 4096 pixels`.
- Rename `assets/icon.png` for a moment: the program starts and says that the file is missing. Rename it back.
- `make test` prints no assertion message.

## Exercises

1. Compute the position of pixel 1000.
2. Look at the icon in 16 pixels.
3. Draw your own letter.
4. Mirror the icon.
5. Count the transparent pixels.
6. Paint with the mouse.
7. Save the picture.
8. Offer three sizes.

## Answers

1. `1000 / 64 = 15` is the row, `1000 % 64 = 40` is the column: (40, 15).
2. `ImageResizeNN(&img, 16, 16)` on a loaded image, and draw it as a texture. Can you still read the K?
3. Change the three shapes at the end of `icon.lua` and run `make art`.
4. For each row and x below 32, exchange (x, y) with (63 - x, y).
5. Loop over all pixels and count those with `icon_get(&ic, x, y).a == 0`.
6. While the button is down: `icon_set(&ic, (GetMouseX() - 60) / 5, (GetMouseY() - 90) / 5, RED)`. The bounds check makes a missed click harmless.
7. `ExportImage(icon_image(&ic), "my-icon.png")`. The view works for reading and for writing files.
8. Make images of 16, 32 and 64 and call `SetWindowIcons(images, 3)`.

## What you learned

- A picture is a row of pixels, and `y * width + x` finds one.
- Every access checks the bounds first.
- Loading can fail and then leaves everything as it was.
- A view shares data instead of copying it.
- Window icons depend on the system; on macOS the icon belongs to the bundle.

## Next

[Lesson 0xA6 - Cursor](chapter-0xA6-cursor.md): a picture that points at exactly one pixel.
