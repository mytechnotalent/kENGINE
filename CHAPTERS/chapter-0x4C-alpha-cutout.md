# Lesson 0x4C - Alpha Cutout

> **Before you start:** [Lesson 0x4B - Blend Modes](chapter-0x4B-blend-modes.md)
>
> **Goal:** compare the three ways to handle transparency: blending, alpha cutout (discard) and ordered dithering. Cutout pixels are binary and can write depth; dithering approximates partial alpha with a pattern of opaque pixels.
>
> **Files:** [`lessons/0x4C-alpha-cutout/`](../lessons/0x4C-alpha-cutout/)

The window shows three rows of overlapping discs - blend, cutout, dithered - and the dither logic is tested.

By the end you will be able to explain alpha testing, why it can write depth, what a Bayer matrix is, how dithering approximates alpha, and when each of the three is the right choice.

## What you need

- Lesson `0x4B` finished
- `clang-format` for the format check

## Three ways to be transparent

**Blend** mixes the fragment with the framebuffer:

```
out = src * a + dst * (1 - a)
```

Smooth, supports partial alpha, and **cannot write depth** safely - the order matters (`0x45`), and a transparent fragment that writes depth hides everything behind it.

**Cutout** (alpha test) makes a binary decision:

```
if (a < threshold) discard;   // pixel not drawn at all
```

Kept pixels are fully opaque, so they can write depth and be drawn in any order. Hard edges, no partial transparency - perfect for foliage, fences, chains, hair cards and 3D sprites.

**Dither** approximates partial alpha with a pattern of fully opaque pixels:

```
keep if a/255 > bayer(x, y)/16
```

Half the pattern positions for half alpha. The average coverage matches the alpha, the pixels stay binary (so depth works), and the result looks like a retro screen or a halftone. PlayStation 1 games used exactly this.

## The Bayer matrix

A 4x4 ordered dither matrix:

```
 0  8  2 10
12  4 14  6
 3 11  1  9
15  7 13  5
```

Every value 0..15 appears exactly once, spread so that any threshold keeps an even fraction of the 16 positions. The pattern tiles across the screen, and larger matrices (8x8) give finer gradations.

The comparison uses the *center* of each threshold cell:

```
a / 255 > (bayer + 0.5) / 16
```

Integer form:

```c
return (int)a * 16 > bayer4(x, y) * 255 + 127;
```

Without the `+ 127` (the half-step), alpha exactly halfway keeps 9 of 16 positions instead of 8 - a small bias the tests caught.

## Coordinates wrap

`bayer4` indexes with a positive remainder:

```c
static int mod4(int v) { return ((v % 4) + 4) % 4; }
```

So negative screen coordinates and coordinates beyond the matrix still map into it - the pattern tiles infinitely.

## The demo

One soft disc texture (a radial alpha gradient) drawn three ways:

- **blend:** normal alpha blending - smooth, but the overlapping copies mix in draw order.
- **cutout:** a fragment shader that discards `a < 0.5` and draws everything else fully opaque - hard edges, depth-compatible.
- **dithered:** a binary-alpha copy of the texture made by the Bayer test - a visible stipple that averages to the original gradient.

Compare the edges: smooth, jagged, patterned.

## New words

| Word | Meaning |
| --- | --- |
| alpha test | keep or discard by alpha threshold |
| cutout | binary transparency |
| discard | the shader drops the fragment |
| depth write | fragment updates the depth buffer |
| ordered dithering | threshold by a repeating matrix |
| Bayer matrix | the standard ordered dither pattern |
| coverage | fraction of positions kept |
| alpha-to-coverage | hardware dithering with MSAA |
| stipple | the dotted look of dithering |
| hard edge | fully on or off, no gradient |

## The code

```
src/
  main.c      <- entry point
  game.c      <- textures, rows and shader
  game.h
  alpha.c     <- threshold, Bayer and dither
  alpha.h
tests/
  alpha_test.c <- threshold, Bayer values, wrap, dither ends and half,
                   names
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
// src/alpha.h
#ifndef ALPHA_H
#define ALPHA_H

#include <stdbool.h>

/**
 * @brief How a fragment with alpha is treated
 */
typedef enum {
  ALPHA_BLEND,  // Mixed with the destination.
  ALPHA_CUTOUT, // Kept or discarded whole.
  ALPHA_DITHER, // Kept or discarded by a pattern.
  ALPHA_MODES,  // Number of modes.
} alpha_mode_t;

/**
 * @brief Whether a fragment survives an alpha test
 *
 * @param a alpha 0..255
 * @param threshold minimum alpha, inclusive
 * @return true when a is at least the threshold
 */
bool alpha_pass(unsigned char a, unsigned char threshold);

/**
 * @brief One entry of the 4x4 Bayer matrix
 *
 * @param x column, any integer
 * @param y row, any integer
 * @return value 0..15
 */
int bayer4(int x, int y);

/**
 * @brief Whether a fragment survives ordered dithering
 *
 * Keeps a fragment when its alpha beats the Bayer threshold at its position,
 * so average coverage matches alpha.
 *
 * @param a alpha 0..255
 * @param x column
 * @param y row
 * @return true when kept
 */
bool dither_keep(unsigned char a, int x, int y);

/**
 * @brief Display name of a mode
 *
 * @param m mode
 * @return name, or "?" when out of range
 */
const char *alpha_name(alpha_mode_t m);

#endif // ALPHA_H
```

```c
// src/alpha.c
#include "alpha.h"
#include <stddef.h>

// Names by mode.
static const char *NAMES[] = {"blend", "cutout", "dither"};

// The 4x4 Bayer matrix.
static const int BAYER[4][4] = {
    {0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

bool alpha_pass(unsigned char a, unsigned char threshold) {
  return a >= threshold;
}

/**
 * @brief Positive remainder by four
 *
 * @param v value
 * @return 0..3
 */
static int mod4(int v) { return ((v % 4) + 4) % 4; }

int bayer4(int x, int y) { return BAYER[mod4(y)][mod4(x)]; }

bool dither_keep(unsigned char a, int x, int y) {
  return (int)a * 16 > bayer4(x, y) * 255 + 127;
}

const char *alpha_name(alpha_mode_t m) {
  if (m < 0 || m >= ALPHA_MODES)
    return "?";
  return NAMES[m];
}
```

```c
// src/game.c
#include "game.h"
#include "alpha.h"
#include "raylib.h"
#include <math.h>
#include <stddef.h>

// Sprite texture size.
#define TEX 64
// Radius of the disc.
#define DISC 30
// Sprite scale on screen.
#define SCALE 2.0f

// Fragment shader that discards translucent texels.
static const char *FRAG =
    "#version 330\n"
    "in vec2 fragTexCoord;\n"
    "in vec4 fragColor;\n"
    "out vec4 finalColor;\n"
    "uniform sampler2D texture0;\n"
    "uniform vec4 colDiffuse;\n"
    "void main() {\n"
    "  vec4 c = texture(texture0, fragTexCoord) * fragColor * colDiffuse;\n"
    "  if (c.a < 0.5) discard;\n"
    "  finalColor = vec4(c.rgb, 1.0);\n"
    "}\n";

// Smooth texture.
static Texture2D tex_blend;
// Dithered texture.
static Texture2D tex_dither;
// Cutout shader.
static Shader shader;

/**
 * @brief Paint one pixel of the soft disc
 *
 * @param img image
 * @param x column
 * @param y row
 * @return none
 */
static void disc_pixel(Image *img, int x, int y) {
  float d = hypotf((float)x - TEX / 2.0f, (float)y - TEX / 2.0f);
  int a = d < DISC ? (int)(255.0f * (1.0f - d / DISC)) : 0;
  if (a > 0)
    ImageDrawPixel(img, x, y, (Color){200, 60, 60, (unsigned char)a});
}

/**
 * @brief Build the soft disc image
 *
 * @param none
 * @return image
 */
static Image disc(void) {
  Image img = GenImageColor(TEX, TEX, BLANK);
  for (int y = 0; y < TEX; ++y)
    for (int x = 0; x < TEX; ++x)
      disc_pixel(&img, x, y);
  return img;
}

/**
 * @brief Threshold one pixel's alpha with the Bayer matrix
 *
 * @param img image
 * @param x column
 * @param y row
 * @return none
 */
static void dither_pixel(Image *img, int x, int y) {
  Color c = GetImageColor(*img, x, y);
  c.a = dither_keep(c.a, x, y) ? 255 : 0;
  ImageDrawPixel(img, x, y, c);
}

/**
 * @brief Make a binary-alpha copy of an image
 *
 * @param base image
 * @return dithered image
 */
static Image dither_image(Image base) {
  Image out = ImageCopy(base);
  for (int y = 0; y < out.height; ++y)
    for (int x = 0; x < out.width; ++x)
      dither_pixel(&out, x, y);
  return out;
}

/**
 * @brief Draw five copies of a texture in a row
 *
 * @param t texture
 * @param y row top
 * @return none
 */
static void strip(Texture2D t, int y) {
  for (int i = 0; i < 5; ++i)
    DrawTextureEx(t, (Vector2){(float)(80 + i * 60), (float)y}, 0.0f, SCALE,
                  WHITE);
}

/**
 * @brief Draw a row of overlapping discs
 *
 * @param y top of the row
 * @param t texture
 * @param cutout true to apply the discard shader
 * @return none
 */
static void row(int y, Texture2D t, bool cutout) {
  if (cutout)
    BeginShaderMode(shader);
  strip(t, y);
  if (cutout)
    EndShaderMode();
}

/**
 * @brief Draw the three rows with labels
 *
 * @param none
 * @return none
 */
static void draw_rows(void) {
  row(70, tex_blend, false);
  row(190, tex_blend, true);
  row(310, tex_dither, false);
  DrawText("blend", 10, 130, 20, DARKGRAY);
  DrawText("cutout", 10, 250, 20, DARKGRAY);
  DrawText("dithered", 10, 370, 20, DARKGRAY);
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
  draw_rows();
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
 * @brief Build the smooth and the dithered texture
 *
 * @param none
 * @return none
 */
static void load_textures(void) {
  Image base = disc();
  Image dots = dither_image(base);
  tex_blend = LoadTextureFromImage(base);
  tex_dither = LoadTextureFromImage(dots);
  UnloadImage(base), UnloadImage(dots);
}

/**
 * @brief Free the textures and the shader
 *
 * @param none
 * @return none
 */
static void unload(void) {
  UnloadShader(shader);
  UnloadTexture(tex_blend);
  UnloadTexture(tex_dither);
}

/**
 * @brief Open the window and load the textures and the shader
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x4C: Alpha Cutout");
  load_textures();
  shader = LoadShaderFromMemory(NULL, FRAG);
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  unload();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x4C-alpha-cutout
make run
```

## Line by line

### `alpha_pass`

The test is inclusive: alpha equal to the threshold survives. Threshold 0 keeps everything, 255 keeps only fully opaque.

### `mod4`

C's `%` keeps the sign, so `-3 % 4` is `-3`. Adding 4 and taking the remainder again gives `1` - needed for the negative coordinates a screen-space dither can see.

### `bayer4`

Index the matrix with wrapped coordinates - the pattern tiles forever.

### `dither_keep`

Alpha scaled to 16 steps compared with the Bayer cell center. The `+ 127` is half of 255, shifting the comparison to the cell center so coverage is unbiased.

### `alpha_name`

Table with a bounds check, as usual for enums.

### `disc_pixel` and `disc`

A radial alpha gradient: full at the center, zero at the rim. The soft edge is what makes blend, cutout and dither look different.

### `dither_pixel` and `dither_image`

`ImageCopy` makes a second image, so the smooth original stays usable. Each texel of the copy gets alpha 0 or 255 from the Bayer pattern, producing a binary-alpha texture that draws with no blending at all.

### `row`

One row of five overlapping discs; the cutout row is wrapped in `BeginShaderMode`. The shader discards translucent texels, so only binary pixels reach the framebuffer.

### `FRAG`

The fragment shader: sample, multiply by the tint, `discard` if the alpha is below 0.5, otherwise output the color with alpha 1.0. That last step matters: a texel with alpha 0.6 passes the test, and if its alpha stayed 0.6 the GPU would still mix it with the background. The default vertex shader supplies the coordinates.

### `draw_rows`, `draw`, `loop`, `game_run`

Three rows and labels; the loop draws; setup builds the images, textures and shader and releases them at the end.

## Under the hood

- **Alpha test history.** Fixed-function GPUs had an alpha test; programmable pipelines replaced it with `discard`. It remains the standard for 3D foliage.
- **Early depth and discard.** A shader that discards can disable early-z on some hardware, so cutout can be slower than expected in heavy scenes - a known performance note.
- **Alpha-to-coverage.** With MSAA, the hardware can turn alpha into a sample mask, giving smooth cutout edges without sorting.
- **Dithering and temporal AA.** Random or Bayer dither with temporal anti-aliasing converges to smooth transparency over frames - a modern use of an old trick.
- **Mipmaps and cutout.** Downsampled alpha in mip levels makes distant cutout thin out or disappear; exporters often dilate the color into transparent texels.
- **Sorting versus cutout.** Blend requires sorting (`0x45`), cutout does not. The trade is hard edges and aliasing versus smooth edges and ordering cost.
- **Texture import settings.** Engines let you mark a texture as alpha-blended or cutout, which decides the material and depth behavior.
- **Shadows.** Cutout materials can cast shaped shadows from the same discard; blended ones usually cannot.

## Testing

`make test` runs `tests/alpha_test.c` against the real `alpha.c`:

- the threshold is inclusive at both ends
- the Bayer matrix holds every value exactly once
- coordinates wrap, including negative ones
- dithering drops everything at alpha 0, keeps everything at 255, and keeps exactly 8 of 16 positions at 128
- names are bounded

The half-alpha count is the one that caught the missing half-step in the threshold.

## Common mistakes

- **Using `>` where the threshold should be inclusive.**
- **Forgetting the half-step in the Bayer comparison.** Coverage is biased.
- **Negative modulo without correction.** The pattern mirrors wrongly.
- **Discarding but still blending.** Binary pixels should be opaque.
- **Writing depth from blended sprites.**
- **Assuming cutout is free.** Discard can defeat early-z.
- **Ignoring mipmap alpha.** Distant cutouts fade away.
- **Dithering in texture space when the pattern should be screen-space.** The stipple scales with the sprite.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The top row has soft edges, the middle row hard ones, and the bottom row dots.
- In the cutout row the discs are one solid color where they overlap.
- You can compute the cutout radius: alpha falls from 1 at the center to 0 at 30 texels, so 0.5 is at 15 texels.
- `make test` passes, including 8 of 16 dots at half alpha.

## Exercises

1. Use an 8x8 Bayer matrix and compare.
2. Add a slider for the cutout threshold.
3. Dither in screen space in the shader instead of texture space.
4. Compare dithering with alpha-to-coverage under MSAA.
5. Apply cutout to a 3D billboard scene with depth testing.
6. Add a temporal dither that changes each frame.
7. Measure the frame time of blend versus cutout.
8. Import the disc as a texture with mipmaps and inspect the alpha at each level.

## Answers

1. The 8x8 matrix has 64 steps instead of 16, so the pattern is finer. Compare `a * 64 > m * 255 + 127`.
2. Replace 0.5 by a `uniform float` and set it with `SetShaderValue`. A threshold of 0.8 leaves a disc of 6 texels radius.
3. Use `ivec2(gl_FragCoord.xy) % 4` as the index. The dots then stay the same size when the sprite grows.
4. Set `FLAG_MSAA_4X_HINT` before `InitWindow` and enable `GL_SAMPLE_ALPHA_TO_COVERAGE`. Four samples give five levels of coverage.
5. Use the billboards of `0x45` with this shader and depth writes on. The picture is right even without sorting.
6. Add the frame number to the Bayer index. Each dot flickers, and the average over 16 frames is the true alpha.
7. Draw a few thousand discs with each method and compare `GetFrameTime()` with the frame cap off.
8. Call `ImageMipmaps` and count texels with alpha at or above 128 in each level. The share changes from level to level, which is why distant cutouts get thinner or fatter.

## What you learned

- Blend is smooth and order-dependent; cutout is binary and depth-compatible; dither approximates alpha with a pattern.
- A Bayer matrix is an even, tiling threshold pattern.
- Comparing against the cell center keeps average coverage equal to alpha.
- Coordinates must wrap for the pattern to tile, including negatives.
- `discard` implements cutout in a fragment shader.
- The choice depends on whether you need partial transparency or depth and ordering.

## Next

[Lesson 0x4D - Post-processing](chapter-0x4D-post-processing.md): effects applied to the whole rendered image.
