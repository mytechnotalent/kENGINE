# Lesson 0x4F - Color Space

> **Before you start:** [Lesson 0x4E - Depth Buffer](chapter-0x4E-depth-buffer.md)
>
> **Goal:** stop treating 8-bit color values as light. Convert between sRGB and linear light, interpolate in both, and see why mixing the raw bytes gives less light than it should. This closes block 10.
>
> **Files:** [`lessons/0x4F-color-space/`](../lessons/0x4F-color-space/)

The window draws a black-to-white gradient interpolated in sRGB and one interpolated in linear light, plus the 50% swatches of each and a black-and-white checker that shows what half the light really looks like.

By the end you will be able to explain the sRGB transfer function, why blending encoded values is wrong, what "linear workflow" means, and why a gradient can be even to the eye or even in light, but not both.

## What you need

- Lesson `0x4E` finished
- `clang-format` for the format check

## Values are encoded, not light

A pixel value of 128 is not half the light intensity of 255. Monitors expect an sRGB-encoded signal, and the encoding is roughly a power curve:

```
encoded = linear^(1/2.2)     roughly
linear  = encoded^2.2
```

So:

| sRGB | linear |
| --- | --- |
| 0 | 0.000 |
| 64 | 0.051 |
| 128 | 0.216 |
| 192 | 0.527 |
| 255 | 1.000 |

Half the *encoded* value is about a fifth of the *light*. The curve exists because human vision is more sensitive to dark differences, and because CRTs responded nonlinearly - the encoding matched the display and packed the available bits where the eye needs them.

## Why it matters

Physics and perception operate on light, not on encoded bytes:

- **Lighting:** `light * albedo` must multiply linear intensities. In sRGB space, dark surfaces get too dark and highlights shift.
- **Blending:** alpha mixing two encoded values does not produce the color of mixing the light - transparent overlaps look wrong.
- **Gradients:** equal encoded steps are unequal light steps. A fade between two *lights* computed on bytes is too dark in the middle.
- **Filtering and mipmaps:** averaging texels is blending; in sRGB the average is wrong.
- **Fades, fog, particles:** any cross-fade between colors.

The demo's two gradients make it visible. The top row (sRGB) seems to go from black to white in even steps. The bottom row (linear) becomes bright early and spends most of its length in light grays. The 50% swatches tell the numbers: 128 versus 188.

Which one is right? It depends on the question:

- **Even to the eye:** the sRGB row. Vision scientists measure perceived lightness from 0 to 100. Byte 128 has lightness 54, close to the middle; byte 188 has 76. The sRGB curve was shaped to follow the eye, so byte steps look about equal.
- **Even in light:** the linear row. Half of the light is byte 188.

The third swatch proves it. It is a checker of single black and white pixels, so exactly half of its light is there. Step back or squint until the dots melt together: the checker matches the 188 swatch, not the 128 one.

For lighting, blending, blur and fog we imitate light, so linear is right. For a gray ramp in a menu, the bytes are fine.

## The transfer function

The accurate sRGB curve has a linear segment near black:

```c
float srgb_to_linear(float c) {
  return c <= 0.04045f ? c / 12.92f : powf((c + 0.055f) / 1.055f, 2.4f);
}

float linear_to_srgb(float c) {
  return c <= 0.0031308f ? c * 12.92f : 1.055f * powf(c, 1.0f / 2.4f) - 0.055f;
}
```

The linear segment avoids infinite slope at zero (the power function's derivative blows up there). The `2.2` approximation `powf(c, 2.2f)` is close and often used in shaders; the exact curve matches the standard.

Both clamp their input, because bytes can be out of range after arithmetic.

## Interpolation

```c
Color color_lerp_srgb(Color a, Color b, float t);   // naive: mix the bytes
Color color_lerp_linear(Color a, Color b, float t); // convert, mix, convert
```

The linear version converts each channel to linear, lerps, and converts back to a rounded byte. The naive one lerps the encoded bytes directly.

For black to white at `t = 0.5`:

```
sRGB:   128
linear: 0.5 -> sRGB -> 0.735 -> 188
```

188 is much brighter, and it is the correct "half the light".

The `+ 0.5f` before the cast rounds to nearest instead of truncating - a half-level error otherwise.

## The pipeline

A modern renderer works in linear light:

```
texture (sRGB) -> convert to linear -> lighting, blending -> convert to sRGB -> display
```

Either the hardware does it (sRGB texture formats and an sRGB framebuffer) or the shader does. raylib's colors are plain bytes without color management, so this lesson converts by hand - which is also the clearest way to see what the automatic path does.

## New words

| Word | Meaning |
| --- | --- |
| color space | a mapping between numbers and light |
| sRGB | the standard display encoding |
| linear light | intensity proportional to physical light |
| transfer function | the encoding curve |
| gamma | the exponent of the approximate curve |
| linear workflow | doing math in linear, converting at the edges |
| tone mapping | mapping HDR light into a display range |
| HDR | values beyond 1.0 |
| banding | visible steps in a gradient |
| midpoint | the color at t = 0.5 |

## The code

```
src/
  main.c      <- entry point
  game.c      <- two gradients and two swatches
  game.h
  color.c     <- transfer functions and both lerps
  color.h
tests/
  color_test.c <- roundtrip, nonlinearity, endpoints, midpoints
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
// src/color.h
#ifndef COLOR_H
#define COLOR_H

#include "raylib.h"

/**
 * @brief Convert one sRGB-encoded channel to linear light
 *
 * @param c channel, 0..1, clamped
 * @return linear value 0..1
 */
float srgb_to_linear(float c);

/**
 * @brief Convert one linear channel to sRGB
 *
 * @param c channel, 0..1, clamped
 * @return encoded value 0..1
 */
float linear_to_srgb(float c);

/**
 * @brief Interpolate a color directly in sRGB space
 *
 * Fast, and its steps look fairly even to the eye, but it is not how light
 * mixes.
 *
 * @param a start color
 * @param b end color
 * @param t fraction, 0..1
 * @return mixed color
 */
Color color_lerp_srgb(Color a, Color b, float t);

/**
 * @brief Interpolate a color in linear light
 *
 * Converts both ends, mixes, and converts back.
 *
 * @param a start color
 * @param b end color
 * @param t fraction, 0..1
 * @return mixed color
 */
Color color_lerp_linear(Color a, Color b, float t);

#endif // COLOR_H
```

```c
// src/color.c
#include "color.h"
#include "raymath.h"
#include <math.h>

float srgb_to_linear(float c) {
  c = c < 0.0f ? 0.0f : (c > 1.0f ? 1.0f : c);
  return c <= 0.04045f ? c / 12.92f : powf((c + 0.055f) / 1.055f, 2.4f);
}

float linear_to_srgb(float c) {
  c = c < 0.0f ? 0.0f : (c > 1.0f ? 1.0f : c);
  return c <= 0.0031308f ? c * 12.92f : 1.055f * powf(c, 1.0f / 2.4f) - 0.055f;
}

/**
 * @brief One encoded byte as linear light
 *
 * @param v byte
 * @return linear value
 */
static float to_linear(unsigned char v) {
  return srgb_to_linear((float)v / 255.0f);
}

/**
 * @brief Linear light as a rounded encoded byte
 *
 * @param v linear value
 * @return byte
 */
static unsigned char to_byte(float v) {
  return (unsigned char)(linear_to_srgb(v) * 255.0f + 0.5f);
}

/**
 * @brief Mix two bytes with rounding
 *
 * @param a start
 * @param b end
 * @param t fraction
 * @return mixed byte
 */
static unsigned char mixb(unsigned char a, unsigned char b, float t) {
  return (unsigned char)((float)a + ((float)b - (float)a) * t + 0.5f);
}

Color color_lerp_srgb(Color a, Color b, float t) {
  return (Color){mixb(a.r, b.r, t), mixb(a.g, b.g, t), mixb(a.b, b.b, t), 255};
}

/**
 * @brief Mix two bytes in linear light
 *
 * @param a start
 * @param b end
 * @param t fraction
 * @return mixed byte
 */
static unsigned char lin_mix(unsigned char a, unsigned char b, float t) {
  return to_byte(Lerp(to_linear(a), to_linear(b), t));
}

Color color_lerp_linear(Color a, Color b, float t) {
  return (Color){lin_mix(a.r, b.r, t), lin_mix(a.g, b.g, t),
                 lin_mix(a.b, b.b, t), 255};
}
```

```c
// src/game.c
#include "game.h"
#include "color.h"
#include "raylib.h"

// Gradient width and height in pixels.
#define GRAD_W 640
#define GRAD_H 60
// Column width in pixels.
#define STEP 4

/**
 * @brief Draw one black-to-white gradient
 *
 * @param y top in pixels
 * @param linear true for linear-light interpolation
 * @return none
 */
static void draw_gradient(int y, bool linear) {
  for (int x = 0; x < GRAD_W; x += STEP) {
    float t = (float)x / (float)GRAD_W;
    Color c = linear ? color_lerp_linear(BLACK, WHITE, t)
                     : color_lerp_srgb(BLACK, WHITE, t);
    DrawRectangle(80 + x, y, STEP, GRAD_H, c);
  }
}

/**
 * @brief Draw a 50 percent swatch and its value
 *
 * @param x left in pixels
 * @param y top in pixels
 * @param linear true for linear-light interpolation
 * @return none
 */
static void draw_swatch(int x, int y, bool linear) {
  Color c = linear ? color_lerp_linear(BLACK, WHITE, 0.5f)
                   : color_lerp_srgb(BLACK, WHITE, 0.5f);
  DrawRectangle(x, y, 60, 60, c);
  DrawText(TextFormat("%d", c.r), x, y + 70, 16, DARKGRAY);
}

/**
 * @brief Draw a one-pixel checker: half black, half white, half the light
 *
 * @param x left edge
 * @param y top edge
 * @return none
 */
static void draw_checker(int x, int y) {
  DrawRectangle(x, y, 60, 60, BLACK);
  for (int i = 0; i < 60 * 60; ++i)
    if ((i % 60 + i / 60) % 2)
      DrawPixel(x + i % 60, y + i / 60, WHITE);
  DrawText("checker", x, y + 70, 16, DARKGRAY);
}

/**
 * @brief Draw both gradients and both swatches
 *
 * @param none
 * @return none
 */
static void draw_rows(void) {
  draw_gradient(80, false);
  draw_gradient(180, true);
  draw_swatch(80, 280, false);
  draw_swatch(160, 280, true);
  draw_checker(240, 280);
}

/**
 * @brief Label the rows
 *
 * @param none
 * @return none
 */
static void draw_labels(void) {
  DrawText("sRGB lerp", 80, 50, 20, DARKGRAY);
  DrawText("linear lerp", 80, 150, 20, DARKGRAY);
  DrawText("midpoints at 50%, and real half light", 80, 250, 20, DARKGRAY);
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

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x4F: Color Space");
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x4F-color-space
make run
```

Compare the two gradients: the top row looks evenly spaced, the bottom row turns bright early. Then squint at the three swatches: the checker blends into the second one.

## Line by line

### `srgb_to_linear`

Clamp, then the piecewise curve: a linear segment near zero, the power 2.4 elsewhere. The offset `0.055` and scale `1.055` are part of the sRGB standard.

### `linear_to_srgb`

The exact inverse: linear segment, then `1.055 * c^(1/2.4) - 0.055`. Round-tripping is the test.

### `to_linear` and `to_byte`

The byte boundaries: divide by 255 on the way in, multiply and round on the way out. The `+ 0.5f` is rounding.

### `mixb`

Byte lerp with rounding, clamped by the cast's range (inputs are 0..255 and t is 0..1, so the result is in range).

### `color_lerp_srgb`

Mix the encoded bytes - the naive blend. It is what `DrawRectangle` with two colors and a `t` would do without thinking.

### `lin_mix` and `color_lerp_linear`

Convert both ends to linear, lerp the light, convert back to a byte. Three channels, each independent.

### The game

`draw_gradient` draws 160 columns from black to white with the chosen lerp; `draw_swatch` shows the 50% result and prints its byte; `draw_checker` paints every second pixel white, by testing whether column plus row is odd; `draw_labels` annotates. Two rows, one comparison.

## Under the hood

- **CRT history.** Cathode ray tubes had a roughly 2.2 power response to voltage, so images were pre-corrected with the inverse. The convention outlived the hardware.
- **The sRGB standard.** The piecewise curve (linear below 0.0031) standardized what was approximate. Displays, textures and APIs assume it.
- **Linear workflow.** Convert textures on load (or via an sRGB texture format), do all math in linear, convert at presentation (or via an sRGB framebuffer). Engines that skip it produce subtly wrong lighting everywhere.
- **HDR and tone mapping.** With float targets, light can exceed 1.0; a tone mapper compresses it into the display range before encoding. That is `0x2D`'s post-process territory.
- **Blending space.** Physically, alpha blending should happen in linear. Many older pipelines blended in sRGB and looked "fine" because artists tuned to it; modern engines blend linearly.
- **Texture filtering.** Bilinear and mipmaps average texels - in sRGB that averages encoded values, which is wrong unless the hardware converts first.
- **Premultiplied alpha and color space** interact: premultiplying in the wrong space double-corrects.
- **Banding.** Converting linear to 8-bit sRGB can create visible bands in dark gradients; dithering (`0x4C`) helps.
- **Wide gamuts.** sRGB is one color space; Display P3 is a larger one with different primaries - the same encoding question with more colors.
- **The eye is not a meter.** Linear light is far from even to the eye, and sRGB is only roughly even; LAB and Oklab are for perceptual interpolation, a step beyond this lesson.

## Testing

`make test` runs `tests/color_test.c` against the real `color.c`:

- the two transfer functions round-trip and clamp
- half the encoded value is about 0.214 in linear, not 0.5, and the curve is monotonic
- both lerps hit their endpoints
- the 50% midpoint is 128 in sRGB but about 188 in linear light

The nonlinearity test documents the whole lesson in one assertion.

## Common mistakes

- **Blending or lighting encoded values.** Wrong brightness everywhere.
- **Converting a texture twice** (sRGB format plus a manual conversion).
- **Forgetting the round-trip conversion when displaying.**
- **Truncating instead of rounding** when converting back to bytes.
- **Assuming 128 is mid-gray in light.** It is 0.216.
- **Applying gamma to alpha.** Alpha is coverage, not light.
- **Using the 2.2 approximation where the exact curve matters.**
- **Comparing colors across spaces.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The second swatch reads 188 and the first 128.
- From a distance the checker looks as bright as the 188 swatch.
- You can use the table: 192 is 75% of the byte range but only 53% of the light.
- `make test` passes.

## Exercises

1. Add a checkerboard of two colors averaged in each space and compare.
2. Draw a red-to-blue gradient in both spaces.
3. Convert the whole framebuffer through a post-process shader (`0x4D`).
4. Use an sRGB texture format in raylib and see whether it changes the output.
5. Implement a simple tone mapper and compare.
6. Add clamping tests for out-of-range channels.
7. Interpolate in Oklab and compare with linear.
8. Measure banding by counting unique values in each gradient.

## Answers

1. With black and white the averages are 128 and 188, as in the demo. With red and green, sRGB gives a dark olive (128, 128, 0) and linear a brighter yellow (188, 188, 0).
2. The byte version passes through a dark purple (128, 0, 128), the linear one through a brighter (188, 0, 188).
3. Render the scene with linear values into a target and apply `linear_to_srgb` in the last pass. Colors that were already encoded become washed out if you skip the first conversion.
4. raylib has no sRGB texture format of its own, so you need OpenGL calls with `GL_SRGB8_ALPHA8`. The sampler then converts to linear, and you must encode again at the end.
5. Reinhard is `c / (1 + c)`: light 1 becomes 0.5 and light 9 becomes 0.9. Apply it to linear values, before encoding.
6. Call `srgb_to_linear(-0.5f)` and `srgb_to_linear(2.0f)` and expect 0 and 1.
7. Oklab gives the most even steps of the three for colors such as blue to yellow, where linear light turns bright too early.
8. Count changes between neighboring columns. The 160 columns of the byte gradient give 160 different grays; the linear one gives fewer in the bright half and big jumps in the dark end.

## What you learned

- 8-bit color values are sRGB-encoded, not proportional to light.
- The transfer function is a power curve with a linear segment near zero.
- Blending, lighting and blur imitate light, so they belong in linear light. Byte steps look more even to the eye.
- The byte midpoint of black-to-white is 128; half of the light is 188.
- The pipeline converts textures to linear, computes, then encodes for display.
- Rounding, clamping and texture-format flags are the practical details.

## Next

[Lesson 0x50 - Rotation Frames](chapter-0x50-rotation-frames.md): 8-direction sprites for enemies, the billboard technique from 0x1F taken further - the start of block 11.
