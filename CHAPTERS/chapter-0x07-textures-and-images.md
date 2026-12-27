# Lesson 0x07 - Textures and Images

> **Before you start:** [Lesson 0x06 - Text and Fonts](chapter-0x06-text-and-fonts.md)
>
> **Goal:** understand the two kinds of picture in a game - an `Image` in CPU memory and a `Texture2D` on the GPU - by painting pixels by hand, uploading them, cropping them and sampling them.
>
> **Files:** [`lessons/0x07-textures-and-images/`](../lessons/0x07-textures-and-images/)

Controls: hold left mouse to paint, right mouse to erase, `F` toggles texture
filtering, `R` resets the canvas, `Esc` exits.

By the end you will be able to explain what a pixel is in memory, what a texture
is, why there are two copies of the same picture, what filtering does, and how a
source rectangle turns one texture into a sprite sheet.

## What you need

- Lesson `0x06` finished
- `clang-format` for the format check

## Images and textures

An **Image** is pixels in ordinary memory that your CPU can read and write:

```c
typedef struct Image {
  void *data;      // RGBA bytes, row by row.
  int width;
  int height;
  int mipmaps;
  int format;
} Image;
```

A **Texture2D** is a picture copied into the graphics card's memory, addressed
by an opaque handle:

```c
typedef struct Texture2D {
  unsigned int id; // GPU handle.
  int width;
  int height;
  int mipmaps;
  int format;
} Texture2D;
```

The split exists because they are good at different things. The CPU is good at
"change this one pixel" - it can walk the array, run algorithms, load files. The
GPU is good at "draw these millions of pixels in parallel" - it samples the
texture for every fragment of every triangle. You edit on the CPU, then make a
copy for the GPU:

```
Image (RAM)  --LoadTextureFromImage-->  Texture2D (GPU)
     ^                                      |
     |                                      |
  paint/edit                          DrawTexture...
     |                                      |
     +------UpdateTexture-------------------+
```

Every `Image` and every `Texture2D` must eventually be destroyed. They are two
separate allocations, so this lesson releases both.

## Pixels in memory

An RGBA8 image stores four bytes per pixel: red, green, blue, alpha. Rows follow
each other, so the byte offset of pixel `(x, y)` is:

```
offset = (y * width + x) * 4
```

```
width 4, row 0: | R G B A | R G B A | R G B A | R G B A |
                pixel (0,0)  (1,0)     (2,0)     (3,0)
row 1:          | R G B A | R G B A | R G B A | R G B A |
                pixel (0,1) ...
```

This layout is called **row-major**. The number `width * 4` is the row
**stride** - how far you jump to move one row down.

A `Color` is a struct of four `unsigned char` members `r`, `g`, `b`, `a`. Alpha
0 is fully transparent; 255 is fully opaque.

## What the GPU does with a texture

A **texture** is a 2D grid of values (here RGBA colors) that the GPU can read
while it draws. When a triangle covers a screen pixel, the GPU computes which part of the texture that pixel corresponds to - the **texel** - and reads it.

**Filtering** decides what happens when the mapping is not exact, which is almost always:

- **Point (nearest):** take the closest texel. Blocky, exact colors, ideal for
  pixel art.
- **Bilinear:** blend the four closest texels by distance. Smooth, slightly
  blurry.

**Magnification** is when one texel covers several screen pixels (the picture is
stretched). **Minification** is the reverse (the picture shrinks). Mipmaps - smaller pre-shrunk copies - help minification, but blur pixel art.

## The DrawTexture family

| Call | Source | Destination |
| --- | --- | --- |
| `DrawTexture(tex, x, y, tint)` | whole texture | 1:1 at x, y |
| `DrawTextureV(tex, pos, tint)` | whole texture | 1:1 at pos |
| `DrawTextureEx(tex, pos, rot, scale, tint)` | whole texture | scaled and rotated |
| `DrawTextureRec(tex, src, pos, tint)` | a sub-rectangle | 1:1 at pos |
| `DrawTexturePro(tex, src, dst, origin, rot, tint)` | a sub-rectangle | stretched into dst |

`tint` multiplies the texture color. `WHITE` leaves it unchanged; `MAROON`
darkens and reddens it. `DrawTexturePro` is the general case: the source
rectangle selects part of the texture, the destination rectangle places it, the
origin is the pivot inside the destination, and rotation is in degrees around
that pivot.

This is how sprite sheets work: keep every frame in one texture, choose the
source rectangle per frame. The font atlas from `0x06` is the same idea.

## New words

| Word | Meaning |
| --- | --- |
| image | pixel data in CPU memory |
| texture | pixel data on the GPU |
| texel | one element of a texture |
| stride | bytes from one row to the next |
| RGBA8 | four 8-bit channels per pixel |
| upload | copying an image to the GPU |
| filtering | how a texel is chosen when sampling |
| point / bilinear | nearest texel / blended four |
| magnification | texture stretched larger |
| minification | texture shrunk smaller |
| mipmap | pre-shrunk copy of a texture |
| tint | color multiplied into the texture |
| source rectangle | the part of the texture to use |
| destination rectangle | where on screen to put it |
| alpha blending | mixing by opacity |

## The code

```
src/
  main.c      <- entry point
  game.c      <- canvas, painting, drawing
  game.h
  pixel.c     <- offset arithmetic
  pixel.h
tests/
  pixel_test.c <- origin, stride, last pixel, outside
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
// src/pixel.h
#ifndef PIXEL_H
#define PIXEL_H

// Bytes per pixel in an RGBA image.
#define PIXEL_BYTES 4

/**
 * @brief Byte offset of a pixel in an RGBA image
 *
 * @param x column
 * @param y row
 * @param w image width
 * @param h image height
 * @return offset in bytes, or -1 when outside the image
 */
int pixel_offset(int x, int y, int w, int h);

#endif // PIXEL_H
```

```c
// src/pixel.c
#include "pixel.h"

int pixel_offset(int x, int y, int w, int h) {
  if (x < 0 || y < 0 || x >= w || y >= h)
    return -1;
  return (y * w + x) * PIXEL_BYTES;
}
```

```c
// src/game.c
#include "game.h"
#include "pixel.h"
#include "raylib.h"
#include <math.h>

// Canvas size in pixels.
#define IMG_SIZE 64
// On-screen magnification.
#define IMG_SCALE 5
// Canvas top-left corner on screen.
#define ORIGIN_X 40.0f
#define ORIGIN_Y 80.0f

// The editable image and its GPU copy.
static Image canvas;
static Texture2D tex;
// Bilinear filtering on.
static bool filter;

/**
 * @brief Write one RGBA pixel through the offset helper
 *
 * @param x column
 * @param y row
 * @param c color
 * @return none
 */
static void put_pixel(int x, int y, Color c) {
  int off = pixel_offset(x, y, IMG_SIZE, IMG_SIZE);
  if (off < 0)
    return;
  unsigned char *px = canvas.data;
  px[off] = c.r, px[off + 1] = c.g, px[off + 2] = c.b, px[off + 3] = c.a;
}

/**
 * @brief Paint the canvas with a color gradient
 *
 * @param none
 * @return none
 */
static void canvas_reset(void) {
  for (int y = 0; y < IMG_SIZE; ++y)
    for (int x = 0; x < IMG_SIZE; ++x)
      put_pixel(
          x, y,
          (Color){(unsigned char)(x * 4), (unsigned char)(y * 4), 128, 255});
}

/**
 * @brief Apply the current filter to the texture
 *
 * @param none
 * @return none
 */
static void apply_filter(void) {
  TextureFilter mode = filter ? TEXTURE_FILTER_BILINEAR : TEXTURE_FILTER_POINT;
  SetTextureFilter(tex, mode);
}

/**
 * @brief Whether a mouse button is held
 *
 * @param none
 * @return true for left or right
 */
static bool painting(void) {
  return IsMouseButtonDown(MOUSE_BUTTON_LEFT) ||
         IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
}

/**
 * @brief Color for the held button
 *
 * @param none
 * @return erase color on right, paint color on left
 */
static Color paint_color(void) {
  if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT))
    return RAYWHITE;
  return MAROON;
}

/**
 * @brief Paint the pixel under the mouse
 *
 * @param none
 * @return none
 */
static void paint(void) {
  if (!painting())
    return;
  Vector2 m = GetMousePosition();
  int x = (int)floorf((m.x - ORIGIN_X) / IMG_SCALE);
  int y = (int)floorf((m.y - ORIGIN_Y) / IMG_SCALE);
  put_pixel(x, y, paint_color());
}

/**
 * @brief Create the canvas image and upload it
 *
 * @param none
 * @return none
 */
static void canvas_init(void) {
  canvas = GenImageColor(IMG_SIZE, IMG_SIZE, RAYWHITE);
  canvas_reset();
  tex = LoadTextureFromImage(canvas);
  apply_filter();
}

/**
 * @brief Paint, upload and handle the keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  paint();
  UpdateTexture(tex, canvas.data);
  if (IsKeyPressed(KEY_F))
    filter = !filter, apply_filter();
  if (IsKeyPressed(KEY_R))
    canvas_reset();
}

/**
 * @brief Draw the canvas and its outline
 *
 * @param none
 * @return none
 */
static void draw_canvas(void) {
  DrawTextureEx(tex, (Vector2){ORIGIN_X, ORIGIN_Y}, 0.0f, IMG_SCALE, WHITE);
  DrawRectangleLinesEx((Rectangle){ORIGIN_X, ORIGIN_Y,
                                   (float)IMG_SIZE * IMG_SCALE,
                                   (float)IMG_SIZE * IMG_SCALE},
                       1.0f, DARKGRAY);
}

/**
 * @brief Draw a cropped, rotated piece of the same texture
 *
 * @param none
 * @return none
 */
static void draw_sheet(void) {
  Rectangle src = {16.0f, 16.0f, 32.0f, 32.0f};
  Rectangle dst = {420.0f, 80.0f, 160.0f, 160.0f};
  DrawTexturePro(tex, src, dst, (Vector2){0, 0}, 30.0f, MAROON);
}

/**
 * @brief Draw the controls and the filter name
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText("draw: paint   right: erase   F: filter   R: reset", 10, 10, 16,
           GRAY);
  DrawText(TextFormat("filter: %s", filter ? "bilinear" : "point"), 10, 30, 16,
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
  draw_canvas();
  draw_sheet();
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

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x07: Textures");
  SetTargetFPS(60);
  canvas_init();
  loop();
  UnloadTexture(tex), UnloadImage(canvas), CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x07-textures-and-images
make run
```

## Line by line

### `pixel_offset`: the whole memory layout in five lines

```c
if (x < 0 || y < 0 || x >= w || y >= h)
  return -1;
return (y * w + x) * PIXEL_BYTES;
```

The check comes **before** any arithmetic, for the same reason as `0x03`'s
capacity check: negative coordinates would compute a negative offset, and
`data[-4]` is memory before the image, not a pixel. Returning `-1` is a sentinel
meaning "no such pixel"; the caller must check it.

Then `y * w` skips whole rows, `+ x` moves along the current row, and `* 4`
converts from pixels to bytes.

### `put_pixel`

```c
int off = pixel_offset(x, y, IMG_SIZE, IMG_SIZE);
if (off < 0)
  return;
unsigned char *px = canvas.data;
px[off] = c.r, px[off + 1] = c.g, px[off + 2] = c.b, px[off + 3] = c.a;
```

`canvas.data` is `void *` - a raw address with no type - so it is cast to
`unsigned char *`, a pointer to one byte, which is what we need to address the
four channels. The comma operator writes all four in one statement. `Color`'s
members are `unsigned char`, so each fits exactly one byte.

### `canvas_reset`: a gradient

```c
for (int y = 0; y < IMG_SIZE; ++y)
  for (int x = 0; x < IMG_SIZE; ++x)
    put_pixel(x, y, (Color){...});
```

Two nested loops visit every pixel: the outer walks rows, the inner walks columns. `x * 4` goes 0..252 across the width for red, `y * 4` the same for green, blue is fixed at 128, alpha at 255 (opaque). The cast to `unsigned char` makes the intended truncation explicit.

### `apply_filter`

```c
TextureFilter mode = filter ? TEXTURE_FILTER_BILINEAR : TEXTURE_FILTER_POINT;
SetTextureFilter(tex, mode);
```

`SetTextureFilter` changes how the GPU samples this texture. Point gives sharp pixel edges; bilinear smooths them. Press `F` and compare, especially the stretched 64-pixel canvas at 5x and the rotated crop.

### `paint`: screen to image

```c
int x = (int)floorf((m.x - ORIGIN_X) / IMG_SCALE);
```

The canvas is drawn magnified 5x, so one image pixel is 5 screen pixels. To go
back, subtract the canvas origin and divide by the scale. `floorf` rounds
toward negative infinity; a plain `(int)` cast rounds toward zero, so the mouse
4 pixels left of the canvas would give `-0.8 -> 0` and paint column 0 by
mistake. Rounding down gives `-1`, which `pixel_offset` rejects. Small detail,
real bug.

### `canvas_init`

`GenImageColor` allocates the CPU pixels, `canvas_reset` writes them, and
`LoadTextureFromImage` copies them to the GPU and returns the handle. From this
moment there are two copies of the picture.

### `update`

```c
paint();
UpdateTexture(tex, canvas.data);
```

`UpdateTexture` re-uploads the whole image after any edit. That is simple and
fine at 64x64, but it copies every byte every frame. A *dirty flag* that only
uploads after a change is an exercise.

### `draw_canvas`

`DrawTextureEx(tex, pos, rotation, scale, tint)` draws the whole texture scaled.
The outline is drawn around the magnified rectangle with a float rectangle.

### `draw_sheet`: one texture, many pictures

```c
Rectangle src = {16.0f, 16.0f, 32.0f, 32.0f};
Rectangle dst = {420.0f, 80.0f, 160.0f, 160.0f};
DrawTexturePro(tex, src, dst, (Vector2){0, 0}, 30.0f, MAROON);
```

`DrawTexturePro` takes a **source** rectangle in texture pixels and a
**destination** rectangle on screen, then rotates around an origin inside the
destination. Source 32x32 stretched to 160x160 shows the crop magnified. This
one call is the basis of sprite sheets: keep every animation frame in one
texture and choose the source rectangle per frame.

The tint multiplies the texture color. `MAROON` darkens and reddens it; `WHITE`
leaves it unchanged.

### `game_run`

`UnloadTexture` frees the GPU copy, `UnloadImage` the CPU copy, and
`CloseWindow` the window. The comma operator chains them, matching the house
style.

## Under the hood

- `Image.data` comes from `malloc`, and `format` is
  `PIXELFORMAT_UNCOMPRESSED_R8G8B8A8` for our canvas. Rows have no padding, so
  the stride is exactly `width * 4`.
- `Texture2D.id` is an OpenGL texture name in raylib's backend.
  `LoadTextureFromImage` calls `glGenTextures`, `glTexImage2D` and
  `glTexParameteri` (filter, wrap). `UpdateTexture` calls `glTexSubImage2D`.
- Sampling: `TEXTURE_FILTER_POINT` picks the nearest texel - blocky, exact
  pixel art. `TEXTURE_FILTER_BILINEAR` blends the four nearest texels - smooth,
  blurry for pixel art. Magnification is when one texel covers many screen
  pixels; minification is the reverse, where mipmaps matter.
- Each `DrawTexture*` call adds a textured quad to raylib's batch. Changing
  texture flushes the batch, which is why sprite sheets (one texture, many
  rectangles) are faster than many small textures.
- On Apple Silicon, CPU and GPU share physical memory, but the `Image` and the
  `Texture2D` are still different resources with different formats and
  lifetimes. The upload is still a real copy through the driver.
- Alpha: the four channels are blended by the default blend mode,
  `src_alpha, one_minus_src_alpha`. A pixel with alpha 0 leaves what was
  underneath.

## Testing

`make test` runs `tests/pixel_test.c` against the real `pixel.c`: the origin is
offset 0, one step right is 4 bytes, one row is `width * 4`, the last legal pixel
is `(w * h - 1) * 4`, and negative or too-large coordinates return `-1`. That
last test is the one that protects the paint code from writing outside the
canvas.

## Experiments and common mistakes

- **Writing before bounds checking.** `pixel_offset`'s check is the only guard between the mouse and memory.
- **Confusing pixels and bytes.** The offset is in bytes; `+ 1` is one channel, not one pixel.
- **Forgetting to upload.** Changing the `Image` does nothing on screen until `UpdateTexture`.
- **Unloading only one of the two.** The image and the texture are separate allocations.
- **Truncating instead of flooring.** Negative screen coordinates map to 0 with a cast; `floorf` maps them to -1, which the bounds check rejects.
- **Stretching pixel art with bilinear filtering.** The blur is visible; point filtering keeps it crisp.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Painting with the left button changes the canvas and the rotated piece, since both use one texture.
- `F` switches between hard pixel edges and blurred ones.
- Painting outside the canvas does nothing and does not crash.
- `R` restores the gradient.

## Exercises

1. Add a dirty flag so `UpdateTexture` runs only after a paint or a reset.
2. Implement flood fill: pick a seed pixel, compare its color, and fill
   neighbors using `pixel_offset`.
3. Call `ExportImage(canvas, "canvas.png")` and open the result in Aseprite.
4. Load an Aseprite export with `LoadImage` and replace the procedural canvas.
5. Animate the source rectangle in `draw_sheet` to play a 4-frame sprite sheet.
6. Compare point and bilinear filtering at scale 1 and scale 10.
7. Draw a 4x4 grid of cells from the canvas with `DrawTextureRec`.
8. Add an alpha slider to the brush and explain what blending does at alpha 128.

## Answers

1. Set `dirty = true` in `put_pixel`, and call `UpdateTexture` only if it is set, then clear it. An idle frame then uploads nothing instead of 64 * 64 * 4 = 16,384 bytes.
2. Keep a list of pixels to visit instead of calling the function from itself, which can overflow the stack. Stop at once if the new color equals the old one, or it never ends.
3. The file appears in the current folder. `ExportImage` writes the CPU image, so what you painted is in it.
4. Call `ImageFormat(&canvas, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8)` after loading, because `put_pixel` assumes 4 bytes per pixel, and check that the size is 64x64.
5. Set `src.x = frame * frame_width`. Lesson `0x08` does this with a timer.
6. At scale 1 each texel covers one pixel and the two look the same. At scale 10 point shows squares and bilinear mixes neighbors into a blur.
7. A 64-pixel canvas cut in 4 gives cells of 16. Cell `(cx, cy)` starts at `(cx * 16, cy * 16)`.
8. The brush stores the alpha; blending happens when the texture is drawn. At 128 the result is about half the paint color and half what is behind the canvas.

## What you learned

- An `Image` is CPU pixel data; a `Texture2D` is the GPU copy; both need freeing.
- RGBA8 pixels are row-major: `offset = (y * width + x) * 4`.
- Bounds-check before pointer arithmetic.
- Drawing textures ranges from 1:1 to source/destination rectangles with rotation and tint.
- Filtering chooses between crisp point sampling and smooth bilinear blending.
- A sprite sheet is one texture plus a source rectangle per frame.

## Next

[Lesson 0x08 - Sprite Animation](chapter-0x08-sprite-animation.md): frames,
timing, sprite sheets and animation state.
