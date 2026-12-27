# Lesson 0x43 - Texture Sampling

> **Before you start:** [Lesson 0x42 - UV Mapping](chapter-0x42-uv-mapping.md)
>
> **Goal:** implement the sampler itself. Given an image and a UV, produce a color - nearest or bilinear - with repeat, clamp and mirror wrapping, and choose a mip level from the texel footprint. The demo compares filter modes across scales.
>
> **Files:** [`lessons/0x43-texture-sampling/`](../lessons/0x43-texture-sampling/)

Controls: `F` cycles point, bilinear and trilinear, `Esc` exits.

By the end you will be able to explain what the sampler does per fragment, how wrapping handles negative coordinates, why bilinear is a weighted average of four texels, why minification needs mipmaps, and what mip level means.

## What you need

- Lesson `0x42` finished
- `clang-format` for the format check

## The sampler

For every fragment the GPU runs a tiny decision:

```
input:  UV coordinate, texture, sampler state (filter, wrap)
output: a color
```

Three parts:

1. **Wrap** the coordinate into the image.
2. **Filter** - pick or blend texels.
3. **Select a mip level** when minifying.

Our CPU version does the same, one fragment at a time.

## Wrapping

UVs can be any real number (`0x41` tiled with values above 1). Wrapping maps them back into `0..n-1`:

```
repeat:  ... -2 -1  0  1  2  3  4  5 ...   ->  2 3 0 1 2 3 0 1 ...
clamp:   ... -2 -1  0  1  2  3  4  5 ...   ->  0 0 0 1 2 3 3 3 ...
mirror:  ... -2 -1  0  1  2  3  4  5 ...   ->  1 0 0 1 2 3 3 2 ...
```

The implementation:

```c
if (mode == WRAP_CLAMP)
  return i < 0 ? 0 : (i >= n ? n - 1 : i);
int k = ((i % n) + n) % n;
int copy = (int)floorf((float)i / (float)n);
return mode == WRAP_MIRROR && (copy & 1) ? n - 1 - k : k;
```

C's `%` keeps the sign of the dividend, so `-1 % 4` is `-1`; adding `n` and taking the remainder again fixes it. For mirror, the parity of the *copy number* decides whether to flip - and the copy number needs true floor division, which is why it is computed with `floorf` instead of integer division (which truncates toward zero for negatives).

## Nearest filtering

```c
int x = (int)floorf(uv.x * (float)t->w);
```

Scale by the size, floor to the containing texel, wrap, read. Crisp, exact colors, and the classic pixel-art look.

## Bilinear filtering

Texels are not points - each covers an area, and the texel *center* is at `(i + 0.5) / n`. To find the four texels around a UV:

```
fx = uv.x * w - 0.5
x0 = floor(fx), tx = fx - x0
```

Subtracting 0.5 puts the sample in texel-center space; `x0` is the left texel and `tx` the fraction between the two. Do the same for y, read the four texels, and blend:

```
top = lerp(texel(x0, y0), texel(x0+1, y0), tx)
bot = lerp(texel(x0, y0+1), texel(x0+1, y0+1), tx)
out = lerp(top, bot, ty)
```

Three lerps, four texels. At a texel center `tx = ty = 0`, so the exact color is returned; halfway between two texels it is their average. That is why bilinear looks smooth when magnified - and blurry for pixel art (`0x07`).

## Minification and mipmaps

When a texture is drawn small, one screen pixel covers *many* texels. Point sampling picks one of them essentially at random - the result shimmers and moirés as the object moves. Bilinear reads four - still a tiny sample of a large area.

**Mipmaps** are pre-shrunk copies: level 0 is the full texture, level 1 half size, level 2 quarter, and so on. The sampler picks the level where one texel is about one pixel:

```
texels per pixel = footprint in texels / footprint in pixels
mip level        = log2(texels per pixel)
```

Our `tex_mip_level` rounds `log2f` to the nearest integer and returns 0 when magnified (fewer than one texel per pixel). The GPU computes the footprint from UV derivatives per pixel - `dUV/dx` and `dUV/dy` - which is why sampling in a shader is cheap and why discontinuous UVs (atlas seams) cause visible mip bleeding: the derivative jumps.

**Trilinear** blends the two nearest mip levels to avoid a visible line where the level changes. **Anisotropic** filtering samples several times along the direction of stretching for surfaces viewed at grazing angles.

## The demo

Six panels of 100x100 pixels show a 16x16 patterned texture at six scales: 4x, 2x, 1x, 0.5x, 0.25x and 0.125x. A panel larger than the drawn texture repeats it: at 0.125x one panel covers 800 texels, which is 50 copies across. The pattern drifts slowly sideways, because shimmer only shows in motion. `F` cycles the filter:

- **point:** blocky magnified, and the small panels flicker as they drift
- **bilinear:** smooth magnified, still flickering in the small panels (no mipmaps)
- **trilinear:** smooth at every scale, no flicker

Point and bilinear use a texture *without* mipmaps, and trilinear uses a second copy *with* them. Two copies are needed because raylib picks its settings from the texture: once a texture has mipmaps, even its point and bilinear filters read the smaller levels, and the problem we want to see would be hidden.

The difference between bilinear and trilinear is clearest in the 0.25x and 0.125x panels.

## New words

| Word | Meaning |
| --- | --- |
| sampler | hardware/software unit that reads textures |
| wrap mode | how coordinates outside the image map back |
| nearest | pick the containing texel |
| bilinear | weighted average of four texels |
| texel center | `(i + 0.5) / n`, where a texel is exact |
| minification | texture smaller than its footprint on screen |
| magnification | one texel covering several pixels |
| mipmap | pre-shrunk copy of a texture |
| mip level | which copy is selected by footprint |
| trilinear | blend of two mip levels |
| anisotropic | extra samples along the stretched direction |
| footprint | texels covered by one screen pixel |
| derivative | how UV changes between adjacent pixels |

## The code

```
src/
  main.c      <- entry point
  game.c      <- the texture at several scales
  game.h
  texsample.c <- wrap, nearest, bilinear and mip level
  texsample.h
tests/
  texsample_test.c <- nearest, wrap modes, bilinear center and mix, mip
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
// src/texsample.h
#ifndef TEXSAMPLE_H
#define TEXSAMPLE_H

#include "raylib.h"

/**
 * @brief How coordinates outside the image are handled
 */
typedef enum {
  WRAP_REPEAT, // Tile.
  WRAP_CLAMP,  // Stretch the edge.
  WRAP_MIRROR, // Flip each copy.
  WRAP_MODES,  // Number of modes.
} wrap_t;

/**
 * @brief A CPU image to sample
 */
typedef struct {
  Color *px; // Pixels, row-major.
  int w;     // Width.
  int h;     // Height.
} image_t;

/**
 * @brief Wrap one coordinate into a range
 *
 * @param i coordinate
 * @param n size
 * @param mode wrap mode
 * @return index in 0..n-1
 */
int tex_wrap(int i, int n, wrap_t mode);

/**
 * @brief Nearest-neighbor sample
 *
 * @param t image
 * @param uv texture coordinate
 * @param mode wrap mode
 * @return sampled color
 */
Color tex_nearest(const image_t *t, Vector2 uv, wrap_t mode);

/**
 * @brief Bilinear sample
 *
 * @param t image
 * @param uv texture coordinate
 * @param mode wrap mode
 * @return sampled color
 */
Color tex_bilinear(const image_t *t, Vector2 uv, wrap_t mode);

/**
 * @brief Mip level for a footprint
 *
 * @param texels_per_pixel how many texels one screen pixel covers
 * @return level, rounded to the nearest power of two, 0 when magnified
 */
int tex_mip_level(float texels_per_pixel);

#endif // TEXSAMPLE_H
```

```c
// src/texsample.c
#include "texsample.h"
#include "raymath.h"
#include <math.h>

int tex_wrap(int i, int n, wrap_t mode) {
  if (mode == WRAP_CLAMP)
    return i < 0 ? 0 : (i >= n ? n - 1 : i);
  int k = ((i % n) + n) % n;
  int copy = (int)floorf((float)i / (float)n);
  return mode == WRAP_MIRROR && (copy & 1) ? n - 1 - k : k;
}

/**
 * @brief One wrapped texel
 *
 * @param t image
 * @param x column
 * @param y row
 * @param mode wrap mode
 * @return color
 */
static Color tex_pixel(const image_t *t, int x, int y, wrap_t mode) {
  return t->px[tex_wrap(y, t->h, mode) * t->w + tex_wrap(x, t->w, mode)];
}

Color tex_nearest(const image_t *t, Vector2 uv, wrap_t mode) {
  int x = (int)floorf(uv.x * (float)t->w);
  int y = (int)floorf(uv.y * (float)t->h);
  return tex_pixel(t, x, y, mode);
}

/**
 * @brief Texel indices and fractions around a UV
 *
 * @param uv texture coordinate
 * @param t image
 * @param x receives the left column
 * @param y receives the top row
 * @param tx receives the x fraction
 * @param ty receives the y fraction
 * @return none
 */
static void sample_cell(Vector2 uv, const image_t *t, int *x, int *y, float *tx,
                        float *ty) {
  float fx = uv.x * (float)t->w - 0.5f, fy = uv.y * (float)t->h - 0.5f;
  *x = (int)floorf(fx), *y = (int)floorf(fy);
  *tx = fx - (float)*x, *ty = fy - (float)*y;
}

/**
 * @brief Blend one row of texels
 *
 * @param t image
 * @param x left column
 * @param y row
 * @param mode wrap mode
 * @param tx horizontal fraction
 * @return blended color
 */
static Color row_blend(const image_t *t, int x, int y, wrap_t mode, float tx) {
  Color a = tex_pixel(t, x, y, mode), b = tex_pixel(t, x + 1, y, mode);
  return ColorLerp(a, b, tx);
}

Color tex_bilinear(const image_t *t, Vector2 uv, wrap_t mode) {
  int x, y;
  float tx, ty;
  sample_cell(uv, t, &x, &y, &tx, &ty);
  Color top = row_blend(t, x, y, mode, tx);
  Color bot = row_blend(t, x, y + 1, mode, tx);
  return ColorLerp(top, bot, ty);
}

int tex_mip_level(float texels_per_pixel) {
  if (texels_per_pixel <= 1.0f)
    return 0;
  return (int)floorf(log2f(texels_per_pixel) + 0.5f);
}
```

```c
// src/game.c
#include "game.h"
#include "texsample.h"
#include "raylib.h"
#include <math.h>

// Texture size in pixels.
#define TEX 16
// Scales shown.
static const float SCALES[] = {4.0f, 2.0f, 1.0f, 0.5f, 0.25f, 0.125f};
// Number of scales.
#define SCALE_COUNT (int)(sizeof(SCALES) / sizeof(SCALES[0]))

// Size of one panel in pixels.
#define PANEL 100.0f
// Drift of the pattern in screen pixels per second.
#define DRIFT 6.0f

// The texture without smaller copies, and the same one with a mip chain.
static Texture2D plain, mipped;
// Current filter index.
static int mode;

/**
 * @brief Paint a pattern into the image
 *
 * @param img image
 * @return none
 */
static void paint(Image *img) {
  for (int y = 0; y < TEX; ++y)
    for (int x = 0; x < TEX; ++x)
      if ((x / 4 + y / 4) % 2)
        ImageDrawPixel(img, x, y, BLUE);
}

/**
 * @brief Build the test texture
 *
 * @param none
 * @return texture
 */
static Texture2D make_texture(void) {
  Image img = GenImageChecked(TEX, TEX, 2, 2, MAROON, RAYWHITE);
  paint(&img);
  Texture2D t = LoadTextureFromImage(img);
  UnloadImage(img);
  return t;
}

/**
 * @brief Apply the current filter mode
 *
 * @param none
 * @return none
 */
static void apply_filter(void) {
  static const TextureFilter MODES[] = {
      TEXTURE_FILTER_POINT, TEXTURE_FILTER_BILINEAR, TEXTURE_FILTER_TRILINEAR};
  SetTextureFilter(mode % 3 == 2 ? mipped : plain, MODES[mode % 3]);
}

/**
 * @brief Texture area that fills one panel at a scale, drifting with time
 *
 * @param scale screen pixels per texel
 * @return source rectangle in texels, larger than the texture when it repeats
 */
static Rectangle panel_source(float scale) {
  float slide = (float)GetTime() * DRIFT / scale;
  return (Rectangle){fmodf(slide, TEX), 0, PANEL / scale, PANEL / scale};
}

/**
 * @brief Label one panel with its scale and the level the sampler would pick
 *
 * @param scale screen pixels per texel
 * @param x left edge in pixels
 * @return none
 */
static void draw_label(float scale, int x) {
  int level = mode % 3 == 2 ? tex_mip_level(1.0f / scale) : 0;
  DrawText(TextFormat("%.3fx", scale), x, 265, 16, DARKGRAY);
  DrawText(TextFormat("mip %d", level), x, 285, 16, DARKGRAY);
}

/**
 * @brief Draw one scaled copy with its mip level
 *
 * @param i scale index
 * @return none
 */
static void draw_scale(int i) {
  Rectangle src = panel_source(SCALES[i]);
  float x = 40.0f + (float)i * 120.0f;
  Texture2D t = mode % 3 == 2 ? mipped : plain;
  DrawTexturePro(t, src, (Rectangle){x, 150, PANEL, PANEL}, (Vector2){0}, 0.0f,
                 WHITE);
  draw_label(SCALES[i], (int)x);
}

/**
 * @brief Draw every scaled copy
 *
 * @param none
 * @return none
 */
static void draw_scales(void) {
  for (int i = 0; i < SCALE_COUNT; ++i)
    draw_scale(i);
}

/**
 * @brief Read the filter key
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_F)) {
    ++mode;
    apply_filter();
  }
}

/**
 * @brief Draw the modes and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  static const char *NAMES[] = {"point", "bilinear", "trilinear"};
  DrawText(TextFormat("filter: %s", NAMES[mode % 3]), 10, 10, 20, DARKGRAY);
  DrawText("F: filter   Esc: quit", 10, 40, 16, GRAY);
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
  draw_scales();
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
 * @brief Open the window and load the texture
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x43: Sampling");
  plain = make_texture(), mipped = make_texture();
  GenTextureMipmaps(&mipped);
  apply_filter();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  UnloadTexture(plain), UnloadTexture(mipped);
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x43-texture-sampling
make run
```

Press `F` a few times and watch the smallest panels: point shimmers, bilinear is smoother but still noisy, trilinear is stable.

## Line by line

### `tex_wrap`

Clamp is a direct range check. Repeat uses the positive modulo. Mirror uses the parity of the copy index, computed with `floorf` so negative coordinates land in the right copy.

### `tex_pixel`

Wrap y and x, index the row-major array - the same formula as `0x07`'s pixel offset, with wrapping.

### `tex_nearest`

Scale UV by size, floor to the texel, wrap, read. Floor, not truncation: `-0.1 * 16 = -1.6` floors to `-2`, which wraps to 14; truncation would give `-1` -> 15, one texel off.

### `sample_cell`

The half-texel shift to center space, then floor and fractions. Both axes in one place.

### `row_blend`

Two texels in a row blended horizontally. The vertical blend composes two of these.

### `tex_bilinear`

Get the cell, blend the top row, the bottom row, then blend the two vertically. Four texels, three lerps.

### `tex_mip_level`

Magnified (`<= 1`) uses level 0; otherwise `log2` rounded to the nearest integer. Rounding avoids flickering between levels at the boundary; trilinear then hides the switch.

### The game

`paint` draws a checker of 4x4 blocks over a 2x2 checker, giving both large and small features - good for spotting aliasing. `apply_filter` maps the mode index to raylib filter constants. `panel_source` computes which part of the texture fills a panel: at 0.5x a 100-pixel panel needs `100 / 0.5 = 200` texels, and the sampler repeats the 16-texel image to cover them. `fmodf` keeps the sliding start between 0 and 16, so the numbers stay small. `draw_scale` draws the panel and `draw_label` writes the scale and the mip level: 0 without mipmaps, or what `tex_mip_level` picks. `setup` calls `GenTextureMipmaps` on the second copy only.

## Under the hood

- **Texture units.** Sampling is dedicated GPU hardware: address computation, wrap, filter, mip selection, all per fragment in parallel.
- **LOD and derivatives.** The GPU computes `dUV/dx` from neighboring fragments and takes `log2` of the footprint for the level of detail. Discontinuous UVs (atlas seams, cube corners) produce huge derivatives and force the lowest mip - a visible dark seam.
- **Mipmap generation.** Each level is a filtered half-size copy. Box filtering is standard; gamma-correct filtering is better but rarer.
- **Anisotropy.** A surface seen at a grazing angle has an elongated footprint; anisotropic filtering takes multiple samples along the long axis.
- **sRGB.** Textures may be stored in sRGB and converted to linear before blending; sampling the wrong way shifts brightness.
- **Compression.** BC/DXT textures compress blocks of texels and are decompressed by the sampler; mipmaps of compressed textures are constrained in size.
- **Sampler state.** Filter and wrap are separate from the texture data in modern APIs - our `wrap_t` parameter is that state.
- **Texture binding and batching.** Switching textures flushes batches (`0x07`); atlases keep one binding.
- **NPOT and mipmaps.** Non-power-of-two textures may have limited mip support on old hardware; raylib handles the common cases.
- **Atlas padding.** Bilinear at an atlas cell edge reads the neighboring cell; padding or insets (`0x2E`) are required.

## Testing

`make test` runs `tests/texsample_test.c` against the real `texsample.c` with a 4x4 image whose red rises with x and green with y:

- nearest picks the containing texel at low and high UVs
- repeat, clamp and mirror differ outside the image, including the mirror parity at `-1` and `4`
- bilinear returns exact texels at texel centers
- bilinear blends 50/50 halfway between two texels
- mip levels round: 0.5 and 1 -> 0, 1.5 and 2 -> 1, 4 -> 2, 8 -> 3

The wrap tests are the ones that catch the negative-modulo and mirror-parity mistakes.

## Common mistakes

- **`%` with negative coordinates.** Get `-1` instead of `n-1`.
- **Truncating instead of flooring the texel.** Off by one for negative UVs.
- **Forgetting the half-texel shift.** Bilinear is offset by half a texel.
- **No mipmaps when minifying.** Shimmer and moire.
- **Mipmaps with point filtering.** You still sample one texel - the level is chosen but not blended.
- **Wrong mip level formula.** `log2` of the footprint, rounded.
- **Atlas sampling without padding.** Bleeding.
- **Assuming UVs are 0..1.** Wrapping is the point.
- **Ignoring sRGB.** Colors shift.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The 0.125x panel flickers with point and bilinear, and is calm with trilinear.
- The labels read mip 0, 0, 0, 1, 2, 3 in trilinear mode, and 0 everywhere else.
- You can compute by hand that `-1` wraps to 3 in a 4-texel image with repeat, and to 0 with mirror.
- `make test` passes.

## Exercises

1. Implement trilinear sampling on the CPU with a mip chain.
2. Add anisotropic sampling along a stretched footprint.
3. Compare box-filtered mipmaps with gamma-correct ones.
4. Add sRGB conversion before and after blending.
5. Implement mirror and clamp in the demo texture.
6. Sample a texture atlas with and without a half-texel inset.
7. Measure the shimmer of point sampling over time.
8. Generate a mip chain from the checker and display every level.

## Answers

1. Build each level by averaging 2x2 blocks. Compute the level as a float, sample the two nearest levels with `tex_bilinear`, and blend by the fraction: level 1.3 is 70% of level 1 and 30% of level 2.
2. Take several bilinear samples spaced along the long axis of the footprint and average them. The mip level then comes from the *short* axis.
3. Averaging black and white as stored gives 128. Converting to linear light first gives 188, which matches how bright the checker looks from far away. Lesson `0x4F` explains why.
4. Convert each texel with the sRGB-to-linear formula, blend, and convert back. A blend of black and white moves from 128 to 188.
5. Call `SetTextureWrap(plain, TEXTURE_WRAP_MIRROR_REPEAT)` or `TEXTURE_WRAP_CLAMP`. With clamp, the small panels show the edge color almost everywhere.
6. Without the inset, magnified cells show a thin line of the neighbor color. Half a texel, `0.5 / atlas_width`, removes it.
7. Read two frames back with `LoadImageFromScreen`, sum the absolute difference inside one panel, and compare the filters. Trilinear gives the smallest sum.
8. A 16x16 image has five levels: 16, 8, 4, 2 and 1. Halve a copy with `ImageResize` and draw each one.

## What you learned

- A sampler wraps the coordinate, filters texels, and selects a mip level.
- Wrap modes handle negative and large coordinates; mirror needs floor division for copy parity.
- Nearest picks one texel; bilinear blends four with a half-texel shift.
- Minification without mipmaps aliases; mip level comes from the footprint's `log2`.
- Trilinear blends levels, anisotropic handles stretched footprints.
- Derivatives are computed per pixel, so discontinuous UVs cause mip bleeding.

## Next

[Lesson 0x44 - Sector Lighting](chapter-0x44-sector-lighting.md): light levels per sector, distance shading and the DOOM-style colormap.
