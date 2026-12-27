# Lesson 0x71 - Dither Patterns

> **Before you start:** [Lesson 0x70 - Palette Shader](chapter-0x70-palette-shader.md)
>
> **Goal:** approximate colors a palette lacks by mixing the ones it has. Implement nearest-color quantization, ordered (Bayer) dithering and Floyd-Steinberg error diffusion, and show the same gradient three ways. The quantizers are tested.
>
> **Files:** [`lessons/0x71-dither-patterns/`](../lessons/0x71-dither-patterns/)

By the end you will be able to explain why dithering trades resolution for color depth, how ordered patterns differ from error diffusion, why the diffusion average is preserved, and where each is used.

## What you need

- Lessons `0x70` (palette shader) and `0x4C` (alpha dithering) finished
- `clang-format` for the format check

## The idea

A palette has few colors. A gradient has many. Dithering fills the gap by **choosing different palette colors for neighboring pixels**, so that from a distance the average is the missing color.

```
want 50% gray, have black and white:

ordered:   .#.#.#.#    diffusion:  #.#.#.#.
           #.#.#.#.                .#.#.#.#
           .#.#.#.#                #.#.#.#.
           #.#.#.#.                .#.#.#.#

want gray 90 (about 35% of 255):

ordered:   ...#...#    diffusion:  .#..#..#
           #.#.#.#.                ..#..#..
           .#...#..                #..#..#.
           #.#.#.#.                .#..#..#
```

This is real output of the lesson's code, with `#` for white. At 50% both make a checkerboard. At gray 90 they differ. Over an 8x8 area the ordered pattern has 24 white pixels and the diffused one 22, and 35% of 64 is 22.6. The error of each is small enough for the eye to see gray. That is the whole trade: spatial detail for apparent color depth.

## Quantizing

Every dithering method ends with a nearest-color lookup:

```c
static Color nearest_f(const Color *pal, int n, float r, float g, float b) {
  int best = 0;
  float bd = 1e30f;
  for (int i = 0; i < n; ++i)
    consider(i, dist2(&pal[i], r, g, b), &best, &bd);
  return pal[best];
}
```

Squared RGB distance, the same measure as `0x23`'s nearest palette entry. `consider` keeps the best index and distance.

## Ordered dithering

A 4x4 Bayer matrix holds thresholds 0..15, well spread. Before quantizing, bias the color by the threshold at the pixel:

```c
Color quantize_dither(const Color *pal, int n, Color c, int x, int y) {
  float t = ((float)bayer(x, y) + 0.5f) / 16.0f - 0.5f;
  float k = t * dither_spread(pal, n);
  return nearest_f(pal, n, (float)c.r + k, (float)c.g + k, (float)c.b + k);
}
```

- The offset is `-spread/2 .. +spread/2`, so half the pixels are pushed up and half down.
- A mid-level color between two palette entries lands on one or the other depending on the pixel's threshold - a regular crosshatch.
- It is stateless per pixel (parallel-friendly), stable (no temporal noise) and tiles - which is why it is the standard for real-time rendering and retro shaders.

The spread must fit the palette. Take gray 90 with black and white. The decision flips at 127.5, so some pixels need a push of at least 37.5. A spread of 64 pushes by at most 30 and every pixel turns black: the gray is gone. A spread of 255, the distance from black to white, pushes by up to 119.5, and 6 of 16 pixels turn white. Their average is 95, close to 90.

`dither_spread` computes the number from the palette: for each entry the distance to its nearest neighbor, then the average, then divided by the square root of 3 because the push goes to all three channels at once. Black and white give 255. The demo's four colors give 88.5.

## Error diffusion

Floyd-Steinberg processes pixels in order and pushes each one's quantization **error** into its neighbors:

```c
for (int k = 0; k < 4; ++k)
  spread(x + OFFS[k][0], y + OFFS[k][1], e, WEIGHTS[k]);
```

With weights `7/16` right, `3/16` down-left, `5/16` down, `1/16` down-right. The error is the difference between the wanted color and the chosen palette color:

```c
Vector3 e = {p[0] - (float)c.r, p[1] - (float)c.g, p[2] - (float)c.b};
```

If a pixel was forced darker, its neighbors are made brighter, so the local average is preserved. That is why error-diffused gradients look smoother than ordered ones - the pattern adapts to the image instead of being a fixed grid.

Costs:

- **Sequential:** each pixel depends on the previous ones, so it does not parallelize.
- **Bounds:** the error spreads to the right and the next row - the last column and last row must not write outside.
- **Clamping:** the working buffer is clamped to `0..255` as errors accumulate.

The implementation keeps a float working copy (`work`) of the source, so accumulated error does not lose precision to byte rounding. It is bounded to `DITHER_MAX` per side.

## The demo

One 64x64 source image - an RGB gradient with a bright disc - shown three times:

- **original**
- **ordered dither** to a four-color palette
- **error diffusion** to the same palette

The ordered version shows the regular Bayer weave; the diffused version looks grainy and smoother. Change the palette mentally to two colors and the difference becomes even starker.

## New words

| Word | Meaning |
| --- | --- |
| dithering | mixing available colors to fake missing ones |
| quantization | snapping a color to the palette |
| ordered dither | threshold from a fixed matrix |
| Bayer matrix | the standard recursive threshold matrix |
| error diffusion | pushing quantization error to neighbors |
| Floyd-Steinberg | the 7/3/5/1 kernel |
| serpentine | alternating row direction in diffusion |
| blue noise | high-frequency random threshold set |
| banding | visible steps without dithering |
| spread | strength of the ordered offset |

## The code

```
src/
  main.c      <- entry point
  game.c      <- source image and three views
  game.h
  dither.c    <- quantize, ordered and diffusion
  dither.h
tests/
  dither_test.c <- quantize, ordered, diffuse, uniform, single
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
// src/dither.h
#ifndef DITHER_H
#define DITHER_H

#include "raylib.h"

// Maximum image side for error diffusion.
#define DITHER_MAX 64

/**
 * @brief Nearest palette color
 *
 * @param pal palette
 * @param n count
 * @param c color
 * @return closest entry
 */
Color quantize(const Color *pal, int n, Color c);

/**
 * @brief Strength of the ordered pattern that suits a palette
 *
 * The average distance from an entry to its nearest neighbor, measured in
 * levels per channel. Black and white give 255.
 *
 * @param pal palette
 * @param n entries
 * @return spread in color levels, 0 for fewer than two entries
 */
float dither_spread(const Color *pal, int n);

/**
 * @brief Nearest palette color biased by a Bayer offset
 *
 * @param pal palette
 * @param n count
 * @param c color
 * @param x column, selects the pattern cell
 * @param y row
 * @return chosen entry
 */
Color quantize_dither(const Color *pal, int n, Color c, int x, int y);

/**
 * @brief Quantize a whole image with Floyd-Steinberg error diffusion
 *
 * @param pal palette
 * @param n count
 * @param src source pixels, row-major
 * @param dst destination pixels, row-major
 * @param w width
 * @param h height, at most DITHER_MAX and w at most DITHER_MAX
 * @return none
 */
void diffuse(const Color *pal, int n, const Color *src, Color *dst, int w,
             int h);

#endif // DITHER_H
```

```c
// src/dither.c
#include "dither.h"
#include <math.h>

// Neighbor offsets and weights for error diffusion.
static const int OFFS[4][2] = {{1, 0}, {-1, 1}, {0, 1}, {1, 1}};
static const float WEIGHTS[4] = {7.0f / 16.0f, 3.0f / 16.0f, 5.0f / 16.0f,
                                 1.0f / 16.0f};
// Working image in floats.
static float work[DITHER_MAX * DITHER_MAX * 3];
// Its size.
static int work_w, work_h;

/**
 * @brief Clamp a float channel to a byte range
 *
 * @param v value
 * @return 0..255
 */
static float clampf(float v) {
  return v < 0.0f ? 0.0f : (v > 255.0f ? 255.0f : v);
}

/**
 * @brief Squared distance from a color to float channels
 *
 * @param p palette entry
 * @param r red
 * @param g green
 * @param b blue
 * @return squared distance
 */
static float dist2(const Color *p, float r, float g, float b) {
  float dr = r - (float)p->r, dg = g - (float)p->g, db = b - (float)p->b;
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

/**
 * @brief Nearest palette color to float channels
 *
 * @param pal palette
 * @param n count
 * @param r red
 * @param g green
 * @param b blue
 * @return closest entry
 */
static Color nearest_f(const Color *pal, int n, float r, float g, float b) {
  int best = 0;
  float bd = 1e30f;
  for (int i = 0; i < n; ++i)
    consider(i, dist2(&pal[i], r, g, b), &best, &bd);
  return pal[best];
}

/**
 * @brief 4x4 Bayer threshold
 *
 * @param x column
 * @param y row
 * @return 0..15
 */
static int bayer(int x, int y) {
  static const int M[4][4] = {
      {0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  return M[((y % 4) + 4) % 4][((x % 4) + 4) % 4];
}

Color quantize(const Color *pal, int n, Color c) {
  return nearest_f(pal, n, (float)c.r, (float)c.g, (float)c.b);
}

/**
 * @brief Squared distance from one palette entry to its nearest neighbor
 *
 * @param pal palette
 * @param n entries
 * @param i entry index
 * @return squared distance
 */
static float gap2(const Color *pal, int n, int i) {
  float best = 1e30f;
  for (int j = 0; j < n; ++j)
    if (j != i)
      best = fminf(best, dist2(&pal[j], (float)pal[i].r, (float)pal[i].g,
                               (float)pal[i].b));
  return best;
}

float dither_spread(const Color *pal, int n) {
  float sum = 0.0f;
  if (n < 2)
    return 0.0f;
  for (int i = 0; i < n; ++i)
    sum += sqrtf(gap2(pal, n, i));
  return sum / (float)n / sqrtf(3.0f);
}

Color quantize_dither(const Color *pal, int n, Color c, int x, int y) {
  float t = ((float)bayer(x, y) + 0.5f) / 16.0f - 0.5f;
  float k = t * dither_spread(pal, n);
  return nearest_f(pal, n, (float)c.r + k, (float)c.g + k, (float)c.b + k);
}

/**
 * @brief Copy the source into the float working buffer
 *
 * @param src pixels
 * @param w width
 * @param h height
 * @return none
 */
static void load_work(const Color *src, int w, int h) {
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) {
      Color c = src[y * w + x];
      float *p = &work[(y * w + x) * 3];
      p[0] = (float)c.r, p[1] = (float)c.g, p[2] = (float)c.b;
    }
}

/**
 * @brief Push error into one neighbor
 *
 * @param x column
 * @param y row
 * @param e error vector
 * @param k weight
 * @return none
 */
static void spread(int x, int y, Vector3 e, float k) {
  if (x < 0 || y < 0 || x >= work_w || y >= work_h)
    return;
  float *p = &work[(y * work_w + x) * 3];
  p[0] = clampf(p[0] + e.x * k), p[1] = clampf(p[1] + e.y * k);
  p[2] = clampf(p[2] + e.z * k);
}

/**
 * @brief Quantize one pixel and diffuse its error
 *
 * @param pal palette
 * @param n count
 * @param x column
 * @param y row
 * @return chosen color
 */
static Color diffuse_pixel(const Color *pal, int n, int x, int y) {
  float *p = &work[(y * work_w + x) * 3];
  Color c = nearest_f(pal, n, p[0], p[1], p[2]);
  Vector3 e = {p[0] - (float)c.r, p[1] - (float)c.g, p[2] - (float)c.b};
  for (int k = 0; k < 4; ++k)
    spread(x + OFFS[k][0], y + OFFS[k][1], e, WEIGHTS[k]);
  return c;
}

/**
 * @brief Diffuse every pixel of the loaded work image
 *
 * @param pal palette
 * @param n palette size
 * @param dst destination
 * @param w width
 * @return none
 */
static void diffuse_all(const Color *pal, int n, Color *dst, int w) {
  for (int y = 0; y < work_h; ++y)
    for (int x = 0; x < w; ++x)
      dst[y * w + x] = diffuse_pixel(pal, n, x, y);
}

void diffuse(const Color *pal, int n, const Color *src, Color *dst, int w,
             int h) {
  if (w <= 0 || h <= 0 || w > DITHER_MAX || h > DITHER_MAX)
    return;
  work_w = w, work_h = h;
  load_work(src, w, h);
  diffuse_all(pal, n, dst, w);
}
```

```c
// src/game.c
#include "game.h"
#include "dither.h"
#include "raylib.h"
#include <math.h>

// Image size in pixels.
#define IMG 64
// Four-color palette.
static const Color PAL[] = {{20, 20, 30, 255},
                            {150, 30, 40, 255},
                            {240, 150, 40, 255},
                            {245, 240, 220, 255}};
// Palette size.
#define PAL_N (int)(sizeof(PAL) / sizeof(PAL[0]))

// Source, ordered and diffused images.
static Color src[IMG * IMG];
static Color ordered[IMG * IMG];
static Color fs[IMG * IMG];
// Textures for the three views.
static Texture2D t0, t1, t2;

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
 * @brief Ordered-dither the source
 *
 * @param none
 * @return none
 */
static void make_ordered(void) {
  for (int y = 0; y < IMG; ++y)
    for (int x = 0; x < IMG; ++x)
      ordered[y * IMG + x] =
          quantize_dither(PAL, PAL_N, src[y * IMG + x], x, y);
}

/**
 * @brief Error-diffuse the source
 *
 * @param none
 * @return none
 */
static void make_fs(void) { diffuse(PAL, PAL_N, src, fs, IMG, IMG); }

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
 * @brief Draw the three textures side by side
 *
 * @param none
 * @return none
 */
static void draw_row(void) {
  DrawTextureEx(t0, (Vector2){8, 60}, 0.0f, 4.0f, WHITE);
  DrawTextureEx(t1, (Vector2){272, 60}, 0.0f, 4.0f, WHITE);
  DrawTextureEx(t2, (Vector2){536, 60}, 0.0f, 4.0f, WHITE);
}

/**
 * @brief Label the three images
 *
 * @param none
 * @return none
 */
static void draw_labels(void) {
  DrawText("original", 8, 32, 16, GRAY);
  DrawText("ordered dither", 272, 32, 16, GRAY);
  DrawText("error diffusion", 536, 32, 16, GRAY);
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
  draw_row();
  draw_labels();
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

/**
 * @brief Build the three images and textures
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  make_src();
  make_ordered();
  make_fs();
  t0 = to_texture(src), t1 = to_texture(ordered), t2 = to_texture(fs);
}

/**
 * @brief Open the window and build the textures
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x71: Dithering");
  game_init();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  UnloadTexture(t0), UnloadTexture(t1), UnloadTexture(t2);
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x71-dither-patterns
make run
```

Left is the original, middle the ordered dither, right the error-diffused version - same four colors, different patterns.

## Line by line

### `OFFS` and `WEIGHTS`

The Floyd-Steinberg kernel as data: four neighbors, four weights that sum to 16/16.

### `work`, `work_w`, `work_h`

The float image and its size. Floats because errors accumulate fractionally; bytes would round every step and drift. File scope because the spreading helpers need it, with the size set once per call - single-threaded, documented.

### `clampf` and `dist2`

Channel clamping and squared RGB distance.

### `consider`

The best-so-far update.

### `nearest_f`

Loop the palette, keep the closest. O(n) with n small.

### `bayer`

The 4x4 threshold matrix with positive modulo.

### `gap2` and `dither_spread`

`gap2` finds the nearest other entry. `dither_spread` averages those distances. It runs again for every pixel, which is fine for 4 colors and 4,096 pixels; for a large palette compute it once and pass it in.

### `quantize` and `quantize_dither`

Plain nearest, and nearest after a Bayer-scaled offset. The offset is what turns a hard decision into a pattern.

### `load_work`

Source bytes into the float buffer.

### `spread`

Bounds check, add weighted error, clamp. The bounds are the whole reason the last row and column do not corrupt memory.

### `diffuse_pixel`

Quantize, compute the error vector, spread it to the four neighbors via the table loop.

### `diffuse`

Guard the size, record it, load, and process every pixel in order. The image cap is the fixed buffer's bound.

### The demo

`make_src` builds the gradient and disc, `make_ordered` runs the Bayer quantizer per pixel, `make_fs` runs the diffusion, and `to_texture` uploads each. The draw shows them side by side at 4x.

## Under the hood

- **Blue-noise dithering.** A random threshold set with a high-frequency spectrum looks less structured than Bayer and is preferred for modern rendering; generating it is its own topic.
- **Error diffusion kernels.** Floyd-Steinberg is the classic; Jarvis, Stucki and Sierra spread error further for smoother results and more blur.
- **Serpentine scanning.** Alternating row direction removes the directional artifacts of one-way diffusion.
- **Parallelism.** Ordered dithering is per-pixel independent (GPU-friendly); diffusion is sequential (CPU or wavefront on the GPU).
- **Where each is used.** Ordered dither for real-time shaders and retro looks (`0x4C`'s alpha dither), diffusion for image conversion and offline art.
- **Palette choice.** Dithering cannot fix a bad palette: with two colors you get texture, with a well-chosen sixteen you get near-photographic results.
- **Color space.** Distances and errors in sRGB are approximate (`0x4F`); working in linear light gives better averages.
- **Banding.** Dithering is the classic cure for gradient banding in 8-bit output.

## Testing

`make test` runs `tests/dither_test.c` against the real `dither.c`:

- quantizing returns exact and nearest palette entries
- the ordered pattern produces both colors for a mid gray over a 4x4 cell
- the ordered pattern keeps the average within 9 levels for each of the 256 grays
- error diffusion outputs only palette colors and preserves the average within 8 levels
- a white image stays white
- a one-color palette accepts everything

The average-preservation test is the one that proves the error is being spread rather than dropped, and the palette-only check proves the quantizer runs.

## Common mistakes

- **Not clamping the error buffer.** Overflows wrap dark.
- **Spreading outside the image.** The last row and column corrupt memory.
- **Weights not summing to 1.** The average drifts.
- **Quantizing without a palette.** Dithering to arbitrary colors is only blur.
- **Integer error.** Rounding per step loses the average.
- **A Bayer offset that does not fit the palette.** Too small, and grays collapse to one color. Too large, and far colors mix into flat areas.
- **Forgetting the size guard.** Buffer overflow.
- **Diffusing in the wrong row order.** Error flows to already-processed pixels.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Each of the three pictures has its own label above it.
- The middle picture shows a regular grid pattern, the right one does not.
- You can explain why gray 90 needs a spread larger than 64 with a black and white palette.
- `make test` passes.

## Exercises

1. Try an 8x8 Bayer matrix and compare.
2. Implement Jarvis or Sierra diffusion.
3. Add serpentine scanning.
4. Work in linear light with `0x4F`.
5. Generate blue noise and use it for the ordered threshold.
6. Compare 2-color and 4-color palettes visually.
7. Implement a temporal dither that changes each frame.
8. Move the ordered dither into a fragment shader.

## Answers

1. Build it from the 4x4 matrix: each value `v` becomes the four values `4v`, `4v + 2`, `4v + 3` and `4v + 1` in the four quadrants. Divide by 64 instead of 16.
2. Only the tables change. Jarvis has 12 neighbors with weights 7, 5, 3, 5, 7, 5, 3, 1, 3, 5, 3 and 1, each over 48, and reaches two rows down.
3. On odd rows go from right to left and negate the x part of every offset.
4. Convert the source and the palette to linear first, search and spread there, and write the original palette color.
5. Start from random thresholds and swap pairs whenever that makes similar values lie farther apart. A finished 64x64 table replaces `bayer`.
6. Change `PAL` to two entries. The spread grows by itself, and the patterns get coarser.
7. Add a different offset to x and y each frame. At 60 frames per second the eye averages the frames.
8. Pass the palette as a uniform array and take the threshold from `ivec2(gl_FragCoord.xy) % 4`.

## What you learned

- Dithering trades spatial resolution for apparent color depth.
- Quantization is a nearest-color search in RGB.
- Ordered dithering biases by a Bayer threshold: cheap, stable, parallel.
- Error diffusion pushes each pixel's error to its neighbors: smoother, sequential, needs bounds and clamping.
- Preserving the local average is what makes diffusion look right.
- Palette quality limits both methods, and color space affects the result.

## Next

[Lesson 0x72 - Pixel Perfect](chapter-0x72-pixel-perfect.md): crisp pixel art at any window size with integer scaling and nearest filtering.
