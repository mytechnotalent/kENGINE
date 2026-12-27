# Lesson 0x2E - Font Packing

> **Before you start:** [Lesson 0x2D - Shaders](chapter-0x2D-shaders.md)
>
> **Goal:** understand what happens between a font file and a glyph on screen, and build the two steps in the middle: a packer that fits many differently sized rectangles into one fixed atlas, and a glyph atlas that uses it to store 95 characters and draw text. The packer and the atlas are both tested without a window.
>
> **Files:** [`lessons/0x2E-font-packing/`](../lessons/0x2E-font-packing/)

Controls: `R` repacks the practice rectangles, `Esc` exits.

By the end you will be able to explain how fonts become textures, why glyphs share an atlas, what a packing heuristic does, how shelf packing works, and why padding matters for filtered sampling.

## What you need

- Lesson `0x2D` finished
- `clang-format` for the format check

## From a TTF to pixels

A TrueType or OpenType file stores glyph **outlines**: quadratic or cubic curves plus metrics. The text pipeline turns them into pixels:

```
.ttf outline -> rasterize at size N -> glyph bitmap -> pack into atlas
                                                      -> record UV rect + advance
```

- **Rasterization** fills the outline into a small grayscale or alpha bitmap. Different sizes produce different bitmaps, which is why fonts are cached per size.
- **Metrics** for each glyph: advance (how far the pen moves), bearing (offset from the pen), and ascent/descent/line gap for the whole font.
- **Packing** places every glyph bitmap into one big texture.
- **Drawing** a string means: for each character, look up its rectangle, draw that piece of the atlas at the pen, advance the pen.

raylib does all of this in `LoadFontEx("font.ttf", size, NULL, 0)` and exposes the result in `Font`:

```c
typedef struct Font {
  int baseSize;
  int glyphCount;
  int glyphPadding;
  Texture2D texture;   // the atlas
  Rectangle *recs;     // source rectangle per glyph
  GlyphInfo *glyphs;   // codepoint, advance, offset
} Font;
```

`0x06` already used that atlas to draw text; this lesson is about the step that fills it.

## Why one atlas

A texture switch costs a state change and a batch flush (`0x07`, `0x26`). One atlas means a whole paragraph draws in one batch: every glyph samples the same texture at different rectangles. Dozens of separate glyph textures would break batching into dozens of draws.

The atlas is a shared resource - which is why `0x21`'s asset manager is a natural home for it.

## The packing problem

Given N rectangles of different sizes and one atlas of W x H, place them without overlap, ideally using as little space as possible.

This is **2D bin packing**, and finding the optimal arrangement is NP-hard. Fonts have many small rectangles of similar size, so good heuristics do well:

- **Shelf:** process rectangles in order, place them left to right on a current row ("shelf"), start a new shelf when one does not fit. Simple, fast, decent.
- **Skyline:** track the upper contour of the packed area and place each rectangle at the lowest fitting position. Better fill, more bookkeeping.
- **MaxRects:** track the list of free rectangles, split them on placement, choose by a scoring rule. Best quality, most complex.

We implement shelf packing because it is ten lines and shows the whole idea.

## Shelf packing step by step

```
atlas 20 x 12, pad 2

add 8x4:  +------+                       shelf_y 0, shelf_h 6, cursor_x 10
          |      |
          +------+

add 8x4:  +------+------+                cursor_x 20
          |      |      |
          +------+------+

add 6x3:  +------+------+                cursor_x + 6 > 20 -> new shelf
          |      |      |                shelf_y = 6, shelf_h = 0, cursor_x 0
          +------+------+
          |    |
          +----+
```

State: `shelf_y` (top of the row), `shelf_h` (tallest item so far plus padding), `cursor_x` (next free x). A new rectangle either fits on the current shelf or starts the next one below it. If the next shelf would pass the bottom, the atlas is full.

```
make_room(w, h):
  wrap = cursor_x + w > width
  y    = shelf_y + shelf_h  if wrap, else shelf_y
  if y + h > height: refuse, and change nothing
  if wrap: shelf_y = y; cursor_x = 0; shelf_h = 0
```

The order of those lines matters. Take an atlas 20 wide and 10 tall holding one 10x10 rectangle. A 15x10 rectangle arrives: it does not fit beside the first, and a new shelf at y = 10 would pass the bottom, so it is refused. A 10x10 rectangle arrives next, and there is still a free 10x10 hole on the right. Because the refused one changed nothing, the hole is still usable. If we moved to the new shelf *before* checking the bottom, that hole would be lost for good.

## Padding

Glyphs are sampled with filtering (`0x07`). A texel near the edge of a glyph can blend with the neighbor's texel if the rectangles touch - visible fringes. Padding (1-2 px, often filled with the glyph's edge color, "extruded") separates them.

The packer adds the padding to the space it reserves but not to the reported rectangle, so the glyph keeps its true size.

Atlas sizes are usually powers of two - 256, 512, 1024 - for historical GPU and mipmap reasons; NPOT textures are supported today, but POT remains a safe default.

## UVs

Given a packed rectangle `(x, y, w, h)` in a 1024x1024 atlas:

```
u0 = x / 1024.0        v0 = y / 1024.0
u1 = (x + w) / 1024.0  v1 = (y + h) / 1024.0
```

Normalized coordinates in 0..1, which is what the shader's `texture()` wants. Render targets and OpenGL flip v, which is the same y-orientation issue as `0x25`.

## From packed rectangles to text

The packer only knows sizes. The **atlas** module turns its answers into letters you can draw. For each character it stores three things:

```c
typedef struct {
  Rectangle cell; // Pixels of the glyph inside the atlas.
  Vector2 offset; // From the pen to the top-left corner.
  float advance;  // Pen movement to the next character.
} glyph_t;
```

The pictures come from raylib's built-in font. `GetFontDefault().glyphs` is an array of `GlyphInfo`, and each entry holds a character number, its metrics and a small `Image` of the letter. A font loaded from a `.ttf` file with `LoadFontEx` gives the same array, so the same code would pack it.

A character is also a number (`0x05`): a space is 32, `A` is 65 and `~` is 126. Those 95 characters are the printable part of ASCII, so the glyph for `c` lives at index `c - 32`. `A` is at 65 - 32 = 33. No searching is needed.

Drawing a string is a walk with a **pen**, an x position that moves right:

```
pen = 40, scale 3
'D'  draw its cell at 40, then pen += (advance + 1 gap) * 3
'r'  draw its cell at the new pen, and so on
```

## Bitmap fonts and SDF

- **Bitmap font:** pre-rendered glyph images at one size. Aseprite can draw them; raylib loads them with `LoadFontFromImage`.
- **TTF at runtime:** rasterize at the requested size, as above.
- **Signed distance field (SDF):** store each glyph as the distance to its outline instead of a bitmap. Then one atlas scales to any size and supports outlines and glow with a shader - at the cost of a more complex generation step and less crisp pixel corners. Modern engines use SDF or MSDF for UI text.

Our shared palette and pixel-art style favor bitmap fonts at fixed sizes, which is why the Aseprite pipeline matters.

## The demo

80 random rectangles (6-24 px) are packed into a 256x256 atlas with 2 px padding, drawn as colored blocks. The HUD reports how many were placed and how much of the atlas is used. Press `R`: a new random set repacks, and the fill changes.

That box is practice with random sizes. On the right is the real thing: 95 letters, digits and signs from raylib's font, packed by the same `packer_add` into a 128x128 texture and shown at twice its size. The glyphs cover 4,410 of its 16,384 pixels, about 27%.

The red line at the bottom, "Drawn from our own atlas!", never calls `DrawText`. Every letter in it is a piece of our texture.

## New words

| Word | Meaning |
| --- | --- |
| glyph | one character's shape and metrics |
| rasterize | turn an outline into pixels |
| atlas | one texture holding many glyphs |
| packing | arranging rectangles in the atlas |
| shelf | a horizontal band of packed items |
| padding | gap around each glyph |
| bleeding | neighboring texels leaking in when sampled |
| advance | pen movement after a glyph |
| bearing | offset from the pen to the glyph |
| UV | normalized texture coordinates |
| SDF | signed distance field font representation |

## The code

```
src/
  main.c      <- entry point
  game.c      <- practice rectangles, the font atlas and the sample line
  game.h
  packer.c    <- shelf packing
  packer.h
  atlas.c     <- glyph pictures packed into one texture, measuring, drawing
  atlas.h
tests/
  packer_test.c <- first, row, wrap, oversize, height, overlap, full, refuse
  atlas_test.c  <- cells, metrics, unknown characters, width, refusal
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
// src/packer.h
#ifndef PACKER_H
#define PACKER_H

#include <stdbool.h>

// Maximum rectangles in one atlas.
#define PACK_MAX 128

/**
 * @brief One rectangle placed in the atlas
 */
typedef struct {
  int id;   // Caller's id.
  int x, y; // Top-left corner.
  int w, h; // Size in pixels.
} packed_t;

/**
 * @brief Shelf-packing state for one atlas
 */
typedef struct {
  int width, height;        // Atlas size.
  int shelf_y;              // Top of the current shelf.
  int shelf_h;              // Height of the current shelf.
  int cursor_x;             // Next free x on the shelf.
  int used;                 // Area used in pixels.
  int count;                // Rectangles placed.
  packed_t items[PACK_MAX]; // Placed rectangles.
} packer_t;

/**
 * @brief Start an empty atlas
 *
 * @param p packer
 * @param width atlas width
 * @param height atlas height
 * @return none
 */
void packer_init(packer_t *p, int width, int height);

/**
 * @brief Place one rectangle on the next fitting shelf position
 *
 * @param p packer
 * @param id caller's id
 * @param w width in pixels
 * @param h height in pixels
 * @param pad gap after the rectangle
 * @return false when it does not fit
 */
bool packer_add(packer_t *p, int id, int w, int h, int pad);

/**
 * @brief Area used by placed rectangles
 *
 * @param p packer
 * @return pixels
 */
int packer_used(const packer_t *p);

#endif // PACKER_H
```

```c
// src/packer.c
#include "packer.h"

void packer_init(packer_t *p, int width, int height) {
  p->width = width, p->height = height;
  p->shelf_y = 0, p->shelf_h = 0, p->cursor_x = 0;
  p->used = 0, p->count = 0;
}

/**
 * @brief Start a new shelf below the current one
 *
 * @param p packer
 * @return none
 */
static void next_shelf(packer_t *p) {
  p->shelf_y += p->shelf_h;
  p->cursor_x = 0;
  p->shelf_h = 0;
}

/**
 * @brief Make space for a rectangle on this or the next shelf
 *
 * @param p packer
 * @param w width
 * @param h height
 * @return true when it fits vertically
 */
static bool make_room(packer_t *p, int w, int h) {
  bool wrap = p->cursor_x + w > p->width;
  int y = wrap ? p->shelf_y + p->shelf_h : p->shelf_y;
  bool fits = y + h <= p->height;
  if (wrap && fits)
    next_shelf(p);
  return fits;
}

/**
 * @brief Store a rectangle at the cursor and advance it
 *
 * @param p packer
 * @param id caller's id
 * @param w width
 * @param h height
 * @param pad gap after it
 * @return none
 */
static void place(packer_t *p, int id, int w, int h, int pad) {
  packed_t *g = &p->items[p->count++];
  g->id = id, g->x = p->cursor_x, g->y = p->shelf_y;
  g->w = w, g->h = h;
  p->cursor_x += w + pad;
  p->shelf_h = p->shelf_h > h + pad ? p->shelf_h : h + pad;
  p->used += w * h;
}

bool packer_add(packer_t *p, int id, int w, int h, int pad) {
  if (w <= 0 || h <= 0 || w > p->width || h > p->height || p->count >= PACK_MAX)
    return false;
  if (!make_room(p, w, h))
    return false;
  place(p, id, w, h, pad);
  return true;
}

int packer_used(const packer_t *p) { return p->used; }
```

```c
// src/atlas.h
#ifndef ATLAS_H
#define ATLAS_H

#include "packer.h"
#include "raylib.h"
#include <stdbool.h>

// Atlas width and height in pixels.
#define ATLAS_SIZE 128
// First and last character stored: space to tilde.
#define ATLAS_FIRST 32
#define ATLAS_LAST 126
// Number of characters stored.
#define ATLAS_GLYPHS (ATLAS_LAST - ATLAS_FIRST + 1)
// Empty pixels between glyphs, in the atlas and on a line of text.
#define ATLAS_GAP 1

/**
 * @brief Where one character lives and how to place it
 */
typedef struct {
  Rectangle cell; // Pixels of the glyph inside the atlas.
  Vector2 offset; // From the pen to the top-left corner.
  float advance;  // Pen movement to the next character.
} glyph_t;

/**
 * @brief One font size packed into one image
 */
typedef struct {
  packer_t packer;              // Where each glyph went.
  glyph_t glyphs[ATLAS_GLYPHS]; // Indexed by character - ATLAS_FIRST.
  Image image;                  // Pixels in main memory.
  Texture2D texture;            // The same pixels on the GPU.
} atlas_t;

/**
 * @brief Pack glyph pictures into the atlas image
 *
 * Needs no window. Characters outside the stored range are skipped.
 *
 * @param a atlas to fill
 * @param src glyph pictures and metrics
 * @param count number of glyphs in src
 * @return false when the glyphs do not fit
 */
bool atlas_build(atlas_t *a, const GlyphInfo *src, int count);

/**
 * @brief Copy the atlas image to the GPU
 *
 * @param a built atlas
 * @return none
 */
void atlas_upload(atlas_t *a);

/**
 * @brief Free the image and the texture
 *
 * @param a atlas
 * @return none
 */
void atlas_free(atlas_t *a);

/**
 * @brief Glyph for a character, or for '?' when it is not stored
 *
 * @param a atlas
 * @param c character
 * @return glyph
 */
const glyph_t *atlas_glyph(const atlas_t *a, char c);

/**
 * @brief Width of a piece of text in atlas pixels
 *
 * @param a atlas
 * @param text characters
 * @param len number of characters
 * @return width at scale 1
 */
float atlas_measure(const atlas_t *a, const char *text, int len);

/**
 * @brief Draw a piece of text from the atlas
 *
 * @param a uploaded atlas
 * @param text characters
 * @param len number of characters
 * @param pen top-left corner on the screen
 * @param scale screen pixels per atlas pixel
 * @param tint text color
 * @return none
 */
void atlas_text(const atlas_t *a, const char *text, int len, Vector2 pen,
                float scale, Color tint);

#endif // ATLAS_H
```

```c
// src/atlas.c
#include "atlas.h"

/**
 * @brief Pen movement for one glyph
 *
 * @param g glyph picture and metrics
 * @return stored advance, or the picture's width when none is stored
 */
static float advance_of(const GlyphInfo *g) {
  int width = g->offsetX + g->image.width;
  return (float)(g->advanceX > 0 ? g->advanceX : width);
}

/**
 * @brief Copy a picture into the atlas, pixel by pixel
 *
 * @param dst atlas image
 * @param src glyph picture
 * @param left atlas column of the picture's left edge
 * @param top atlas row of the picture's top edge
 * @return none
 */
static void copy_pixels(Image *dst, Image src, int left, int top) {
  for (int y = 0; y < src.height; ++y)
    for (int x = 0; x < src.width; ++x)
      ImageDrawPixel(dst, left + x, top + y, GetImageColor(src, x, y));
}

/**
 * @brief Copy one glyph picture into its place and record it
 *
 * @param a atlas
 * @param at place chosen by the packer
 * @param g glyph picture and metrics
 * @return none
 */
static void store(atlas_t *a, const packed_t *at, const GlyphInfo *g) {
  Rectangle cell = {(float)at->x, (float)at->y, (float)at->w, (float)at->h};
  Vector2 offset = {(float)g->offsetX, (float)g->offsetY};
  copy_pixels(&a->image, g->image, at->x, at->y);
  a->glyphs[at->id] = (glyph_t){cell, offset, advance_of(g)};
}

/**
 * @brief Find room for one glyph and store it
 *
 * @param a atlas
 * @param g glyph picture and metrics
 * @return false when the atlas is full
 */
static bool add_glyph(atlas_t *a, const GlyphInfo *g) {
  int id = g->value - ATLAS_FIRST;
  if (id < 0 || id >= ATLAS_GLYPHS)
    return true;
  if (!packer_add(&a->packer, id, g->image.width, g->image.height, ATLAS_GAP))
    return false;
  return store(a, &a->packer.items[a->packer.count - 1], g), true;
}

bool atlas_build(atlas_t *a, const GlyphInfo *src, int count) {
  *a = (atlas_t){.image = GenImageColor(ATLAS_SIZE, ATLAS_SIZE, BLANK)};
  packer_init(&a->packer, ATLAS_SIZE, ATLAS_SIZE);
  bool ok = true;
  for (int i = 0; i < count && ok; ++i)
    ok = add_glyph(a, &src[i]);
  return ok;
}

void atlas_upload(atlas_t *a) { a->texture = LoadTextureFromImage(a->image); }

void atlas_free(atlas_t *a) {
  if (a->texture.id != 0)
    UnloadTexture(a->texture);
  UnloadImage(a->image);
  *a = (atlas_t){0};
}

const glyph_t *atlas_glyph(const atlas_t *a, char c) {
  bool known = c >= ATLAS_FIRST && c <= ATLAS_LAST;
  return &a->glyphs[(known ? c : '?') - ATLAS_FIRST];
}

float atlas_measure(const atlas_t *a, const char *text, int len) {
  float w = 0.0f;
  for (int i = 0; i < len; ++i)
    w += atlas_glyph(a, text[i])->advance + ATLAS_GAP;
  return len > 0 ? w - ATLAS_GAP : 0.0f;
}

/**
 * @brief Draw one glyph at the pen
 *
 * @param a uploaded atlas
 * @param g glyph
 * @param pen pen position on the screen
 * @param scale screen pixels per atlas pixel
 * @param tint text color
 * @return none
 */
static void draw_glyph(const atlas_t *a, const glyph_t *g, Vector2 pen,
                       float scale, Color tint) {
  Rectangle to = {pen.x + g->offset.x * scale, pen.y + g->offset.y * scale,
                  g->cell.width * scale, g->cell.height * scale};
  DrawTexturePro(a->texture, g->cell, to, (Vector2){0, 0}, 0.0f, tint);
}

void atlas_text(const atlas_t *a, const char *text, int len, Vector2 pen,
                float scale, Color tint) {
  for (int i = 0; i < len; ++i) {
    const glyph_t *g = atlas_glyph(a, text[i]);
    draw_glyph(a, g, pen, scale, tint);
    pen.x += (g->advance + ATLAS_GAP) * scale;
  }
}
```

```c
// src/game.c
#include "game.h"
#include "atlas.h"
#include "packer.h"
#include "raylib.h"

// Practice atlas size in pixels.
#define PRACTICE 256
// Rectangles to attempt.
#define GLYPHS 80
// Gap between rectangles.
#define GAP 2
// Left edge of the font panel.
#define FONT_X 440
// Text drawn from our own atlas.
#define SAMPLE "Drawn from our own atlas!"

// The practice packer.
static packer_t packer;
// The real font, packed by us.
static atlas_t font;

/**
 * @brief Color for one rectangle id
 *
 * @param id rectangle id
 * @return fill color
 */
static Color color_for(int id) {
  return (Color){(unsigned char)(id * 37), (unsigned char)(id * 17 + 80),
                 (unsigned char)(id * 53 + 120), 255};
}

/**
 * @brief Repack a fresh set of random rectangles
 *
 * @param none
 * @return none
 */
static void build(void) {
  packer_init(&packer, PRACTICE, PRACTICE);
  for (int i = 0; i < GLYPHS; ++i)
    packer_add(&packer, i, GetRandomValue(6, 24), GetRandomValue(6, 24), GAP);
}

/**
 * @brief Draw the practice atlas
 *
 * @param none
 * @return none
 */
static void draw_atlas(void) {
  DrawRectangleLines(40, 60, PRACTICE, PRACTICE, DARKGRAY);
  for (int i = 0; i < packer.count; ++i) {
    packed_t *g = &packer.items[i];
    DrawRectangle(40 + g->x, 60 + g->y, g->w, g->h, color_for(g->id));
  }
}

/**
 * @brief Draw our font atlas at twice its size
 *
 * @param none
 * @return none
 */
static void draw_font(void) {
  Rectangle box = {FONT_X, 60, ATLAS_SIZE * 2, ATLAS_SIZE * 2};
  DrawRectangleRec(box, DARKBLUE);
  DrawTextureEx(font.texture, (Vector2){box.x, box.y}, 0.0f, 2.0f, WHITE);
  DrawText(TextFormat("font atlas: %d glyphs", font.packer.count), FONT_X, 30,
           16, DARKGRAY);
}

/**
 * @brief Draw one line of text with our own atlas
 *
 * @param none
 * @return none
 */
static void draw_sample(void) {
  Vector2 pen = {40, 370};
  atlas_text(&font, SAMPLE, (int)sizeof(SAMPLE) - 1, pen, 3.0f, MAROON);
}

/**
 * @brief Draw the statistics and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(
      TextFormat("practice: %d   used %d of %d (%.0f%%)", packer.count,
                 packer_used(&packer), PRACTICE * PRACTICE,
                 100.0f * (float)packer_used(&packer) / (PRACTICE * PRACTICE)),
      40, 30, 16, DARKGRAY);
  DrawText("R: repack   Esc: quit", 40, 330, 16, GRAY);
}

/**
 * @brief Read the repack key
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_R))
    build();
}

/**
 * @brief Draw both atlases, the sample line and the text
 *
 * @param none
 * @return none
 */
static void draw_panels(void) {
  draw_atlas();
  draw_font();
  draw_sample();
  draw_hud();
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
  draw_panels();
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
 * @brief Pack raylib's built-in font into our atlas
 *
 * @param none
 * @return true when every glyph fits
 */
static bool load_font(void) {
  Font source = GetFontDefault();
  if (!atlas_build(&font, source.glyphs, source.glyphCount))
    return false;
  atlas_upload(&font);
  return true;
}

/**
 * @brief Pack both atlases and run until the window closes
 *
 * @param none
 * @return 0 on success, 1 when the font does not fit
 */
static int play(void) {
  build();
  bool ok = load_font();
  if (ok)
    loop();
  atlas_free(&font);
  return ok ? 0 : 1;
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x2E: Font Packing");
  SetTargetFPS(60);
  int code = play();
  CloseWindow();
  return code;
}
```

## Build and run

```sh
cd lessons/0x2E-font-packing
make run
```

Press `R` a few times: the atlas refills with different rectangles and the percentage changes.

## Line by line

### `packer_init`

Sets the atlas size and zeros the shelf state, cursor, used area and count.

### `next_shelf`

Drops to the next row: `shelf_y += shelf_h`, reset the cursor and the shelf height. Called only when the current shelf is full.

### `make_room`

First work out where the rectangle *would* go: on the current shelf, or on a new one below it when there is no room to the right. Then check the bottom edge. Only when it fits is the new shelf really started, so a refused rectangle leaves the packer exactly as it was.

### `place`

Writes the rectangle at the cursor, advances `cursor_x` by width plus padding, raises `shelf_h` to the tallest item plus padding, and accumulates the used area (without padding - padding is reserved space, not used area).

The shelf height uses `h + pad` so the next shelf starts below the padding of this one.

### `packer_add`

Validate the input (positive, not larger than the atlas), make room, place. Returns `false` instead of overflowing - the capacity discipline from every bounded container in this book.

### `build` and the drawing

Random sizes, packed in order. Drawing maps atlas coordinates into the 256x256 box on screen, one colored rectangle per placed glyph.

### `advance_of`

How far the pen moves after a glyph. Fonts loaded from files store it. raylib's built-in font stores 0, which means "use the width of the picture", so a letter 6 pixels wide moves the pen 6 pixels.

### `copy_pixels` and `store`

`copy_pixels` reads each pixel of the small picture and writes it into the big image, shifted to the place the packer chose. A 6x8 letter is 48 copies. `store` does that and then records the cell, the offset and the advance under the character's index.

### `add_glyph` and `atlas_build`

`add_glyph` turns the character number into an index. raylib's font also has letters such as `é` (233), which is index 201 and outside our 95, so those are skipped and count as fine. A glyph that does not fit makes `atlas_build` stop and return `false`.

`atlas_build` works only with an `Image`, which is pixels in main memory. That is why the tests can run it with no window. `atlas_upload` is the separate step that needs the GPU.

### `atlas_glyph`

The bounds check for text. Anything outside 32 to 126 - a newline, a letter from another alphabet - becomes `?` instead of a read past the end of the array.

### `atlas_measure` and `atlas_text`

Both walk the text the same way: advance plus a 1-pixel gap per character. Measuring adds the numbers and leaves out the last gap; drawing uses them to place each cell with `DrawTexturePro`. For our sample line `atlas_measure` gives 133 pixels, the same number raylib's own `MeasureTextEx` gives for that text at size 10.

## Under the hood

- **Bin packing.** Shelf packing wastes the space above shorter items on a shelf. Skyline and MaxRects reduce that waste by tracking the free contour; real font builders use them for dense atlases.
- **Bleeding.** With bilinear filtering, a texel at a glyph's edge averages with its neighbor. Padding plus extrusion (repeating the edge color into the padding) prevents dark fringes. Point filtering avoids it at the cost of blocky edges.
- **Mipmaps.** Downsampling an atlas blends neighboring glyphs; padding must scale with the mip level or glyphs bleed. Many engines disable mipmaps for font atlases.
- **Per-size caching.** Glyphs rasterized at 16 px do not scale to 48 px cleanly. Font systems cache one atlas per size, or use SDF to avoid it.
- **Dynamic atlases.** Console engines evict unused glyphs and repack when full; a fixed atlas here refuses instead.
- **Text shaping.** Real Unicode text needs shaping - combining marks, kerning, ligatures, right-to-left - usually via HarfBuzz. Packing is one small stage in a long pipeline.
- **raylib's Font.** `LoadFontEx` rasterizes and packs internally; `recs` are the packed rectangles, `glyphs` the metrics. `MeasureTextEx` walks `glyphs` for advances.
- **POT atlases.** Powers of two remain conventional for mipmaps and older APIs even though NPOT works.

## Testing

`make test` runs `tests/packer_test.c` against the real `packer.c`:

- the first rectangle starts at the origin
- the second sits after the first plus the gap
- an item that does not fit moves to a new shelf below
- oversized or empty rectangles are refused
- a shelf that would pass the bottom is refused
- 40 mixed rectangles never overlap (checked pairwise)
- a 16x16 atlas holds exactly four 8x8 rectangles, 256 pixels in all
- a refused rectangle leaves the open shelf usable

It also runs `tests/atlas_test.c` against the real `atlas.c`, using small one-color pictures as pretend letters:

- each picture lands in its own cell, with an empty column between cells
- the advance comes from the font, or from the picture's width when the font has none
- unknown characters use the `?` glyph
- the width of "AB" is 6 + 1 + 9 = 16
- a picture wider than the atlas is refused, and characters outside the range are skipped

The overlap test is the important one: a bug in shelf height or cursor advance shows up as two rectangles sharing pixels.

## Common mistakes

- **Using the glyph size as the shelf step.** Padding must be included in the reservation.
- **Not resetting the shelf height on a new shelf.**
- **Forgetting the vertical bounds check.** Rectangles spill past the bottom.
- **Accepting rectangles larger than the atlas.** They overflow the right edge.
- **No padding.** Filtered sampling bleeds.
- **Assuming packing is optimal.** It is a heuristic.
- **Keeping pointers into the atlas list while adding.** The count changes.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Press `R`: the practice rectangles change, and none of them ever overlap.
- The sample line under the font atlas is drawn letter by letter from that atlas.
- `make test` runs two programs, one for the packer and one for the atlas.
- You can work out the width of "AB" by hand from the test: 6 + 1 + 9 = 16.

## Exercises

1. Implement skyline packing and compare the fill percentage.
2. Sort rectangles by height before packing (shelf packing improves a lot).
3. Add extrusion: fill the padding with the rectangle's color.
4. Generate the UVs for each placed rectangle.
5. Load a real TTF with `LoadFontEx` and pack its glyphs with `atlas_build`.
6. Make `atlas_text` start a new line at every `\n`.
7. Compare bitmap, TTF and SDF text at several sizes.
8. Add eviction: remove the least recently used glyph and repack.

## Answers

1. Keep the height of the used area for each column. Place a rectangle where the highest column under it is lowest. It wastes less space than shelves, because a low rectangle can sit in a dip.
2. Sort from tall to short with `qsort`. Each shelf then holds rectangles of nearly equal height, so little is lost above them. Keep the `id`, or you no longer know which picture is which.
3. Draw the picture 1 pixel larger on every side by repeating its edge pixels, before drawing the picture itself. With bilinear filtering the neighbor that is mixed in then has the same color. A gap of 2 pixels is needed for it.
4. `u0 = x / 128.0`, `v0 = y / 128.0`, `u1 = (x + w) / 128.0`, `v1 = (y + h) / 128.0`. A 16x16 picture at (32, 0) gives 0.25, 0, 0.375, 0.125.
5. `LoadFontEx(path, 32, NULL, 95)` gives a font whose `glyphs` go straight into `atlas_build`. At size 32 the 95 pictures may not fit into 128x128: `atlas_build` then returns false, and `ATLAS_SIZE` has to grow to 256 or 512.
6. Remember the start x. At a `\n`, set x back to it, add the line height to y, and draw no glyph. `atlas_measure` must then return the widest line, not the sum.
7. A bitmap font is perfect at its own size and blocky at others. A TTF is sharp at the size it was loaded with. SDF text stays sharp over a wide range, needs a shader, and loses its very sharp corners.
8. Store the frame in which each glyph was last used. When the atlas is full, drop the oldest ones and pack the rest again from scratch: the shelf packer cannot free a single place. All UVs change, so rebuild them too.

## What you learned

- Fonts are outlines rasterized into glyph bitmaps with metrics.
- All glyphs share one atlas so text batches in one draw.
- Packing glyph rectangles is 2D bin packing, solved with heuristics.
- Shelf packing tracks a row, a cursor and a shelf height.
- Padding avoids filtering bleed; the atlas area counts only real glyph pixels.
- UVs are the rectangle divided by the atlas size.
- Text is drawn by looking up each character's cell and moving a pen by its advance.
- SDF fonts trade crispness for scalable atlases.

## Next

[Lesson 0x2F - Input Devices](chapter-0x2F-input-devices.md): keyboard, mouse and
gamepad behind one device layer.
