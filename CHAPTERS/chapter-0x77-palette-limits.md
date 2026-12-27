# Lesson 0x77 - Palette Limits

> **Before you start:** [Lesson 0x76 - Palette Cycling](chapter-0x76-palette-cycling.md)
>
> **Goal:** live with a small palette and know what it costs. Match an image to a palette, measure the error (mean, worst, off-palette pixels, entries used), and snap every pixel to its nearest entry. The metrics and reduction are tested; the demo shows an image and its reduced twin side by side. This closes block 15.
>
> **Files:** [`lessons/0x77-palette-limits/`](../lessons/0x77-palette-limits/)

Controls: `R` toggles the reduction, `Esc` exits.

By the end you will be able to explain why limited palettes are a design tool, how to measure an image against one, what the metrics mean, and what to do when the error is too high.

## What you need

- Lesson `0x76` finished
- `clang-format` for the format check

## The constraint as a tool

A palette of 16 colors is not only a limit - it is a style. Forced to choose, an artist reaches for strong value contrast, clear silhouettes and a coherent mood. DOOM's 256 colors, the Game Boy's four, the C64's sixteen: each produced a look as much as a restriction.

Three questions:

- **How far is this art from the palette?** (measurement)
- **Which colors is it wasting?** (usage)
- **What do I do about it?** (add entries, dither, adjust the ramp, or accept it)

This lesson answers the first two with code.

## Matching

For each pixel, the nearest palette entry by squared RGB distance - the same nearest-color search as `0x23` and `0x70`:

```c
int limit_nearest(const Color *pal, int pn, Color c) {
  int best = 0;
  float bd = 1e30f;
  for (int i = 0; i < pn; ++i)
    consider(i, dist2(&pal[i], &c), &best, &bd);
  return best;
}
```

Alpha is ignored: the palette describes color, and transparency is a separate blend question (`0x4B`).

## Measuring

```c
limit_stats_t limit_analyze(const Color *img, int n, const Color *pal, int pn);
```

Returns:

| Field | Meaning |
| --- | --- |
| `off` | pixels not exactly in the palette |
| `used` | palette entries actually hit |
| `mean_err` | mean distance to the nearest entry |
| `max_err` | worst distance |

- `max_err` is what you see first: one pixel far off is a visible speck.
- `mean_err` is the overall drift - how much the image shifts on average.
- `used` tells you if the palette is well spent: 6 of 16 entries used means 10 are wasted.
- `off` is a binary "is this exact" count for pixel art that should already be in the palette.

The accumulation keeps a small struct of totals and a hit array, folded per pixel.

## Reducing

```c
void limit_reduce(Color *img, int n, const Color *pal, int pn) {
  for (int i = 0; i < n; ++i)
    img[i] = pal[limit_nearest(pal, pn, img[i])];
}
```

Snap in place. It is idempotent - reducing a reduced image changes nothing, because each pixel is already an exact palette entry and its nearest entry is itself. The test pins that.

## What to do with the numbers

- High `max_err`: add entries where the image clusters, or the outlier will glare.
- High `mean_err`: the palette is wrong for the image's overall hue - rebuild the ramps.
- Low `used`: too many colors - tighten the palette.
- Visible banding on gradients: dither (`0x71`) trades texture for smoothness.

Choosing a palette from an image (median cut, k-means, octree) is a different job - clustering instead of measuring - and an exercise.

## The demo

A 64x64 gradient with a bright disc, matched against the book's 16 draft colors. The left view is the original, the right the reduced copy; the metrics print above and the palette is shown as swatches. Press `R`: the right view snaps to the palette and the error numbers are the cost. For this image the program shows:

```
off 4096  used 14  mean 60.3  max 105.4
```

Every one of the 64 x 64 = 4,096 pixels is off the palette, two of the 16 colors are never chosen, and a mean error of 60 is large: the distance from black to white is 441.

## New words

| Word | Meaning |
| --- | --- |
| palette limit | maximum colors allowed |
| quantization | mapping colors to palette entries |
| nearest match | minimum distance entry |
| mean error | average distance |
| max error | worst distance |
| palette coverage | entries used |
| off-palette | pixel not exactly in the palette |
| color reduction | converting to a palette |
| median cut | a palette-generation algorithm |
| k-means | clustering for palette choice |

## The code

```
src/
  main.c      <- entry point
  game.c      <- image, palette and views
  game.h
  limit.c     <- nearest, analyze, reduce
  limit.h
tests/
  limit_test.c <- nearest, exact, off, reduce, empty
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
// src/limit.h
#ifndef LIMIT_H
#define LIMIT_H

#include "raylib.h"

// Maximum palette entries handled.
#define LIMIT_PAL 64

/**
 * @brief Metrics from matching an image to a palette
 */
typedef struct {
  int off;        // Pixels not exactly in the palette.
  int used;       // Palette entries used after reduction.
  float mean_err; // Mean nearest distance.
  float max_err;  // Worst nearest distance.
} limit_stats_t;

/**
 * @brief Nearest palette index by squared RGB distance
 *
 * @param pal palette
 * @param pn count
 * @param c color
 * @return index
 */
int limit_nearest(const Color *pal, int pn, Color c);

/**
 * @brief Measure how far an image is from a palette
 *
 * @param img pixels
 * @param n count
 * @param pal palette
 * @param pn count, at most LIMIT_PAL
 * @return metrics
 */
limit_stats_t limit_analyze(const Color *img, int n, const Color *pal, int pn);

/**
 * @brief Snap every pixel to its nearest palette entry, in place
 *
 * @param img pixels
 * @param n count
 * @param pal palette
 * @param pn count
 * @return none
 */
void limit_reduce(Color *img, int n, const Color *pal, int pn);

#endif // LIMIT_H
```

```c
// src/limit.c
#include "limit.h"
#include <math.h>

/**
 * @brief Squared RGB distance
 *
 * @param a first color
 * @param b second color
 * @return squared distance
 */
static float dist2(const Color *a, const Color *b) {
  float dr = (float)a->r - (float)b->r, dg = (float)a->g - (float)b->g;
  float db = (float)a->b - (float)b->b;
  return dr * dr + dg * dg + db * db;
}

/**
 * @brief Keep the best candidate
 *
 * @param i candidate index
 * @param d its distance
 * @param best best index, updated
 * @param bd best distance, updated
 * @return none
 */
static void consider(int i, float d, int *best, float *bd) {
  if (d < *bd)
    *best = i, *bd = d;
}

int limit_nearest(const Color *pal, int pn, Color c) {
  int best = 0;
  float bd = 1e30f;
  for (int i = 0; i < pn; ++i)
    consider(i, dist2(&pal[i], &c), &best, &bd);
  return best;
}

/**
 * @brief Running totals while scanning pixels
 */
typedef struct {
  bool hit[LIMIT_PAL]; // Entries used.
  float sum;           // Distance sum.
  float max;           // Worst distance.
  int off;             // Off-palette pixels.
} acc_t;

/**
 * @brief Fold one pixel into the totals
 *
 * @param a totals
 * @param pal palette
 * @param pn count
 * @param c pixel
 * @return none
 */
static void add_pixel(acc_t *a, const Color *pal, int pn, Color c) {
  int k = limit_nearest(pal, pn, c);
  float d = sqrtf(dist2(&pal[k], &c));
  a->hit[k] = true, a->sum += d, a->off += d > 0.0f;
  if (d > a->max)
    a->max = d;
}

/**
 * @brief Number of palette entries used
 *
 * @param a totals
 * @param pn count
 * @return used entries
 */
static int count_hits(const acc_t *a, int pn) {
  int n = 0;
  for (int i = 0; i < pn; ++i)
    n += a->hit[i];
  return n;
}

/**
 * @brief Fill the metrics from the totals
 *
 * @param a totals
 * @param n pixels
 * @param pn palette entries
 * @param s metrics, written
 * @return none
 */
static void summarize(const acc_t *a, int n, int pn, limit_stats_t *s) {
  s->off = a->off, s->max_err = a->max;
  s->mean_err = n > 0 ? a->sum / (float)n : 0.0f;
  s->used = count_hits(a, pn);
}

limit_stats_t limit_analyze(const Color *img, int n, const Color *pal, int pn) {
  acc_t a = {0};
  limit_stats_t s;
  for (int i = 0; i < n; ++i)
    add_pixel(&a, pal, pn, img[i]);
  summarize(&a, n, pn, &s);
  return s;
}

void limit_reduce(Color *img, int n, const Color *pal, int pn) {
  for (int i = 0; i < n; ++i)
    img[i] = pal[limit_nearest(pal, pn, img[i])];
}
```

```c
// src/game.c
#include "game.h"
#include "limit.h"
#include "raylib.h"
#include <math.h>

// Image size in pixels.
#define IMG 64
// Number of palette entries.
#define PAL_N 16

// The palette.
static const Color PAL[PAL_N] = {
    {36, 40, 54, 255},    {200, 60, 60, 255},   {240, 140, 40, 255},
    {240, 220, 70, 255},  {80, 200, 80, 255},   {60, 180, 200, 255},
    {70, 100, 230, 255},  {160, 80, 220, 255},  {220, 80, 180, 255},
    {200, 200, 200, 255}, {140, 140, 140, 255}, {90, 90, 90, 255},
    {180, 100, 60, 255},  {40, 90, 60, 255},    {200, 170, 120, 255},
    {245, 240, 220, 255}};

// Source and working images.
static Color src[IMG * IMG];
static Color work[IMG * IMG];
// Textures for both views.
static Texture2D t0, t1;
// Metrics from the palette match.
static limit_stats_t stats;
// Whether the reduced view is shown.
static bool reduced;

/**
 * @brief Fill the source with a gradient and a disc
 *
 * @param none
 * @return none
 */
static void make_src(void) {
  for (int y = 0; y < IMG; ++y)
    for (int x = 0; x < IMG; ++x) {
      float d = hypotf((float)x - 20.0f, (float)y - 32.0f);
      src[y * IMG + x] = (Color){(unsigned char)(x * 4), (unsigned char)(y * 4),
                                 (unsigned char)(d < 20.0f ? 255 : 120), 255};
    }
}

/**
 * @brief Copy pixels into an image
 *
 * @param img image
 * @param px pixels
 * @return none
 */
static void fill_image(Image *img, const Color *px) {
  for (int y = 0; y < IMG; ++y)
    for (int x = 0; x < IMG; ++x)
      ImageDrawPixel(img, x, y, px[y * IMG + x]);
}

/**
 * @brief Upload a pixel array as a texture
 *
 * @param px pixels
 * @return texture
 */
static Texture2D to_texture(const Color *px) {
  Image img = GenImageColor(IMG, IMG, BLACK);
  fill_image(&img, px);
  Texture2D t = LoadTextureFromImage(img);
  UnloadImage(img);
  return t;
}

/**
 * @brief Rebuild the second view from the toggle
 *
 * @param none
 * @return none
 */
static void rebuild(void) {
  for (int i = 0; i < IMG * IMG; ++i)
    work[i] = reduced ? PAL[limit_nearest(PAL, PAL_N, src[i])] : src[i];
  UnloadTexture(t1);
  t1 = to_texture(work);
}

/**
 * @brief Toggle the reduction
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (!IsKeyPressed(KEY_R))
    return;
  reduced = !reduced;
  rebuild();
}

/**
 * @brief Draw both views, the palette and the metrics
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  for (int i = 0; i < PAL_N; ++i)
    DrawRectangle(20 + i * 40, 380, 36, 36, PAL[i]);
  DrawText(TextFormat("off %d  used %d  mean %.1f  max %.1f", stats.off,
                      stats.used, stats.mean_err, stats.max_err),
           20, 50, 16, DARKGRAY);
  DrawText("R: reduce to palette   Esc quit", 20, 70, 16, GRAY);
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
  DrawTextureEx(t0, (Vector2){20, 100}, 0.0f, 4.0f, WHITE);
  DrawTextureEx(t1, (Vector2){300, 100}, 0.0f, 4.0f, WHITE);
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
 * @brief Open the window and build the images
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x77: Palette Limits");
  make_src();
  stats = limit_analyze(src, IMG * IMG, PAL, PAL_N);
  t0 = to_texture(src), t1 = to_texture(src);
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  UnloadTexture(t0), UnloadTexture(t1);
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x77-palette-limits
make run
```

Press `R`: the right view snaps to the 16 colors and the metrics above show the mean and worst distance, the off-palette count and how many entries the palette actually used.

## Line by line

### `dist2`

Squared RGB distance - the shared primitive.

### `consider` and `limit_nearest`

The best-so-far scan over the palette. O(pn) per pixel; a lookup table or k-d tree would matter at millions of pixels.

### `acc_t`

The running totals plus a boolean per entry: sum of distances, worst, off-palette count, and which entries were hit.

### `add_pixel`

Nearest entry, its distance, fold into the totals. `off` increments on any nonzero distance - exactness is distance zero.

### `count_hits` and `summarize`

Derived metrics: used entries and the mean.

### `limit_analyze`

Loop, summarize, return by value. An empty image is all zeros.

### `limit_reduce`

In-place nearest snap. Idempotent because a palette color's nearest color is itself.

### The demo

A gradient image, the palette, two textures, and the toggle. `rebuild` recomputes the reduced view and re-uploads it.

## Under the hood

- **Palette generation.** Median cut, k-means and octree choose a palette from an image; this lesson measures against one you already have.
- **Perceptual distance.** RGB distance is not how the eye works (see the note in `0x23`); weighted or LAB distance changes which entries win.
- **Dithering.** After reduction, gradients band; ordered or error-diffused dithering (`0x71`) chooses among near entries to smooth them.
- **Alpha.** Ignored here; a real asset pipeline tracks alpha separately from the color palette.
- **Indexed conversion.** Once reduced, pixels can be stored as indices (`0x70`) - one byte each - with the palette beside them.
- **Metrics in tools.** Aseprite and palette tools show exactly these numbers when converting color mode.
- **The choice of palette.** The 16 draft colors here are a style; a good palette has ramps, hue variation and value spread.

## Testing

`make test` runs `tests/limit_test.c` against the real `limit.c`:

- nearest returns exact and closest entries
- an exact image has zero error and uses its entries
- one off-palette pixel reports its distance in the mean and the max
- reduction snaps and is idempotent
- an empty image is all zeros

The idempotence test is the important one: it proves reduction really lands on the palette.

## Common mistakes

- **Comparing without squaring the radius.**
- **Including alpha in the distance.**
- **Reducing before measuring.** The metrics describe the original.
- **Assuming one pass is enough for a good-looking result.** Dithering or a better palette may be needed.
- **Recomputing textures every frame.** Rebuild on change only.
- **Truncating the mean to an int.**

## Checkpoint

Before moving on, check that you can say yes to each line:

- The line above the pictures reads `off 4096  used 14  mean 60.3  max 105.4`.
- `R` makes the right picture blocky, and the numbers stay the same because they describe the original.
- `make test` passes.

## Exercises

1. Generate a palette with median cut from the image.
2. Use perceptual distance and compare the chosen colors.
3. Reduce with dithering (`0x71`) and compare.
4. Show a histogram of palette usage.
5. Add alpha-aware distance.
6. Export the reduced image as an indexed PNG.
7. Compare palettes for the same image.
8. Show the worst-matching pixel location.

## Answers

1. Put all pixels in one box. Split the box with the longest side at its median until there are 16 boxes, then take the average color of each.
2. Weight the squared differences, for example with 2, 4 and 3 for red, green and blue. Greens then win more often.
3. Call `diffuse` or `quantize_dither` with the same palette. The error per pixel grows, and the picture looks closer to the original.
4. Count hits instead of storing true or false, and draw a bar per swatch.
5. Treat pixels with alpha below 128 as transparent and skip them, or add the squared alpha difference.
6. `ExportImage` writes RGBA. Save one gray PNG with the indices and one 16x1 PNG with the palette, as in `0x70`.
7. Keep two palettes, call `limit_analyze` for both and print both lines.
8. Store the index of the pixel whenever the maximum grows. Its position is `index % 64` and `index / 64`.

## What you learned

- Limited palettes are a style as much as a constraint.
- Nearest-color matching measures an image against a palette.
- Mean and max error, off-palette count and entries used describe the fit.
- Reduction snaps pixels in place and is idempotent.
- The metrics tell you whether to add colors, dither, adjust the palette or accept the style.
- Choosing a palette is clustering, a different problem from measuring one.

## Next

[Lesson 0x78 - Camera Follow](chapter-0x78-camera-follow.md): a camera that tracks a target with look-ahead and dead zones - the start of block 16.
