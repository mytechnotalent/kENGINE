# Lesson 0x4B - Blend Modes

> **Before you start:** [Lesson 0x4A - Materials](chapter-0x4A-materials.md)
>
> **Goal:** the equation behind transparency. Implement alpha, additive and multiply blending on the CPU, then compare them on the GPU with overlapping circles and matching swatches.
>
> **Files:** [`lessons/0x4B-blend-modes/`](../lessons/0x4B-blend-modes/)

Controls: `B` cycles the blend mode, `Esc` exits.

By the end you will be able to explain the source/destination equation, the factors for each classic mode, which modes are order-dependent, what premultiplied alpha is, and why names from different libraries collide.

## What you need

- Lesson `0x4A` finished
- `clang-format` for the format check

## The blend equation

Every blend is the same formula, with different factors:

```
out = src * srcFactor  +  dst * dstFactor
```

- `src`: the color being drawn (the fragment).
- `dst`: what is already in the framebuffer.
- factors: multipliers chosen by the blend mode.

| Mode | srcFactor | dstFactor | Result |
| --- | --- | --- | --- |
| none | 0 | 1 | `dst` |
| alpha | src alpha | 1 - src alpha | source over destination |
| additive | src alpha | 1 | `src * a + dst` |
| multiply | dst color | 1 - src alpha | `src * dst + dst * (1 - a)` |
| premultiplied | 1 | 1 - src alpha | same as alpha, data pre-scaled |

That single formula, programmed into the GPU, covers all the classic effects. The factors in the table are the ones raylib uses for `BLEND_ALPHA`, `BLEND_ADDITIVE` and `BLEND_MULTIPLIED`. Other libraries may pick others: a textbook additive mode is often `1, 1` and a textbook multiply is `dst color, 0`. Check the factors before you compare two programs.

## Alpha blending

```
out = src.rgb * a + dst.rgb * (1 - a)
```

With `a = 1` the source replaces the destination; with `a = 0` nothing changes; with `a = 0.5` it is the average. This is "source over destination", the default for sprites, text and UI.

It is **order-dependent**: drawing A then B differs from B then A, because B blends over the result of A. That is why transparent objects need back-to-front sorting (`0x45`).

```
draw far first:   far under near  (correct)
draw near first:  far blends over near (wrong)
```

## Additive blending

```
out = src.rgb * a + dst.rgb   (clamped)
```

Colors add, and the alpha sets how strongly. Red 200 with alpha 160 adds `200 * 160 / 255 = 125`, so over a red of 60 the result is 185. This is how glows, sparks, lasers and light shafts are drawn: overlapping light gets brighter. It is **order-independent** because addition is commutative - no sorting needed. The saturation at 255 is part of the look.

## Multiply blending

```
out = src.rgb * dst.rgb / 255 + dst.rgb * (1 - a)
```

With an opaque source (`a = 1`) the second part is 0 and this is a plain product.

White is the identity, black is zero. It is used for shadows, colored glass, and darkening overlays. A see-through source needs care. Red 200 with alpha 160 over a red of 60 gives `47 + 22 = 69`: *brighter* than before, which no glass can do. This mode expects a **premultiplied** source, whose color was already scaled by its alpha: `200 * 160 / 255 = 125`. Then the result is `29 + 22 = 51`, a darker red. The demo calls `blend_premultiply` before it multiplies.

The order of several multiplies does not matter, because each one scales what is there by its own factor. It is commutative with itself, but mixing modes is not: multiply-then-add differs from add-then-multiply.

## Normalized byte math

All channels are `0..255`, so the product is divided by 255 to stay in range, and sums are saturated:

```c
static unsigned char mul(unsigned char a, unsigned char b) {
  return (unsigned char)(((int)a * (int)b + 127) / 255);
}

static unsigned char sat(unsigned char a, unsigned char b) {
  int v = (int)a + (int)b;
  return (unsigned char)(v > 255 ? 255 : v);
}
```

Integer math is fast, and the `/ 255` is the only rounding. Adding 127, half of 255, first makes the division round to the nearest number instead of down, as the GPU does.

## The demo

Three overlapping translucent circles are drawn with the GPU's blend mode (`BeginBlendMode`/`EndBlendMode`), and beside them are two columns of swatches. The left one is computed on the CPU by `blend_apply`, the right one is blended by the GPU from the same source and destination. Each pair should look identical: alpha mixes, additive brightens, multiply darkens.

`B` cycles the GPU mode.

## A name collision worth knowing

The first version named the modes `BLEND_ALPHA`, `BLEND_ADD`... and the build failed: raylib already has a `BlendMode` enum with `BLEND_ALPHA`, `BLEND_ADDITIVE` and friends. C enums share one namespace (`0x13` learned this with `LOG_INFO`). The fix is a library prefix - ours are `MIX_*`.

The lesson is general: any public name from your module should be prefixed, because you do not control the other headers.

## New words

| Word | Meaning |
| --- | --- |
| source | the color being drawn |
| destination | what is already on screen |
| blend factor | multiplier for source or destination |
| blend equation | add, subtract, min or max |
| alpha blending | source-over using alpha |
| additive | colors summed |
| multiply | colors multiplied |
| premultiplied alpha | RGB already scaled by alpha |
| order-dependent | result depends on draw order |
| saturation | clamping at the maximum |

## The code

```
src/
  main.c      <- entry point
  game.c      <- overlapping circles and CPU swatches
  game.h
  blend.c     <- alpha, add, multiply on the CPU
  blend.h
tests/
  blend_test.c <- alpha, add, multiply, none and names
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
// src/blend.h
#ifndef BLEND_H
#define BLEND_H

#include "raylib.h"

/**
 * @brief How a source color combines with what is behind it
 */
typedef enum {
  MIX_NONE,     // Destination unchanged.
  MIX_ALPHA,    // Source over destination.
  MIX_ADD,      // Source plus destination.
  MIX_MULTIPLY, // Source times destination.
  MIX_MODES,    // Number of modes.
} blend_mode_t;

/**
 * @brief Blend one color over another
 *
 * @param mode blend mode
 * @param src source color, drawn on top
 * @param dst destination color, already on screen
 * @return blended color with opaque alpha
 */
Color blend_apply(blend_mode_t mode, Color src, Color dst);

/**
 * @brief Display name of a mode
 *
 * @param mode blend mode
 * @return name, or "?" when out of range
 */
const char *blend_name(blend_mode_t mode);

/**
 * @brief Scale the color channels by the alpha channel
 *
 * @param c color
 * @return premultiplied color, same alpha
 */
Color blend_premultiply(Color c);

#endif // BLEND_H
```

```c
// src/blend.c
#include "blend.h"

// Names by mode.
static const char *NAMES[] = {"none", "alpha", "add", "multiply"};

/**
 * @brief Linear mix of two channels
 *
 * @param a start
 * @param b end
 * @param t amount
 * @return mixed channel
 */
static unsigned char mix(unsigned char a, unsigned char b, float t) {
  float v = (float)a + ((float)b - (float)a) * t;
  return (unsigned char)(v < 0.0f ? 0.0f : (v > 255.0f ? 255.0f : v));
}

/**
 * @brief Saturating sum of two channels
 *
 * @param a first
 * @param b second
 * @return clamped sum
 */
static unsigned char sat(unsigned char a, unsigned char b) {
  int v = (int)a + (int)b;
  return (unsigned char)(v > 255 ? 255 : v);
}

/**
 * @brief Product of two channels scaled back to 0..255
 *
 * @param a first
 * @param b second
 * @return product
 */
static unsigned char mul(unsigned char a, unsigned char b) {
  return (unsigned char)(((int)a * (int)b + 127) / 255);
}

/**
 * @brief Source-over blend using the source alpha
 *
 * @param src source
 * @param dst destination
 * @return blended color
 */
static Color alpha(Color src, Color dst) {
  float a = (float)src.a / 255.0f;
  return (Color){mix(dst.r, src.r, a), mix(dst.g, src.g, a),
                 mix(dst.b, src.b, a), 255};
}

/**
 * @brief Additive blend, source scaled by its alpha
 *
 * @param src source
 * @param dst destination
 * @return color
 */
static Color add(Color src, Color dst) {
  return (Color){sat(mul(src.r, src.a), dst.r), sat(mul(src.g, src.a), dst.g),
                 sat(mul(src.b, src.a), dst.b), 255};
}

/**
 * @brief Multiplicative blend, for a premultiplied source
 *
 * @param src source
 * @param dst destination
 * @return color
 */
static Color multiply(Color src, Color dst) {
  unsigned char rest = (unsigned char)(255 - src.a);
  return (Color){sat(mul(src.r, dst.r), mul(dst.r, rest)),
                 sat(mul(src.g, dst.g), mul(dst.g, rest)),
                 sat(mul(src.b, dst.b), mul(dst.b, rest)), 255};
}

Color blend_premultiply(Color c) {
  return (Color){mul(c.r, c.a), mul(c.g, c.a), mul(c.b, c.a), c.a};
}

Color blend_apply(blend_mode_t mode, Color src, Color dst) {
  if (mode == MIX_ADD)
    return add(src, dst);
  if (mode == MIX_MULTIPLY)
    return multiply(src, dst);
  return mode == MIX_ALPHA ? alpha(src, dst) : dst;
}

const char *blend_name(blend_mode_t mode) {
  if (mode < 0 || mode >= MIX_MODES)
    return "?";
  return NAMES[mode];
}
```

```c
// src/game.c
#include "game.h"
#include "blend.h"
#include "raylib.h"

// Modes cycled by the demo.
static const blend_mode_t MODES[] = {MIX_ALPHA, MIX_ADD, MIX_MULTIPLY};
// Source and destination colors for the swatches.
static const Color SRC = {200, 60, 60, 160};
static const Color DST = {60, 120, 200, 255};
// Current mode index.
static int mi;

/**
 * @brief The mode shown now
 *
 * @param none
 * @return mode
 */
static blend_mode_t mode(void) { return MODES[mi]; }

/**
 * @brief raylib blend mode for ours
 *
 * @param m blend mode
 * @return raylib mode
 */
static BlendMode rmode(blend_mode_t m) {
  if (m == MIX_ADD)
    return BLEND_ADDITIVE;
  if (m == MIX_MULTIPLY)
    return BLEND_MULTIPLIED;
  return BLEND_ALPHA;
}

/**
 * @brief Draw the background and a destination rectangle
 *
 * @param none
 * @return none
 */
static void draw_backdrop(void) {
  DrawRectangle(0, 0, SCREEN_W, SCREEN_H, RAYWHITE);
  DrawRectangle(40, 80, 240, 160, DST);
}

/**
 * @brief Color to hand to a blend mode; multiply wants it premultiplied
 *
 * @param m blend mode
 * @param c straight color
 * @return source color for the mode
 */
static Color source(blend_mode_t m, Color c) {
  if (m == MIX_NONE)
    return BLANK;
  return m == MIX_MULTIPLY ? blend_premultiply(c) : c;
}

/**
 * @brief Draw three overlapping circles with the GPU blend mode
 *
 * @param none
 * @return none
 */
static void draw_layers(void) {
  blend_mode_t m = mode();
  BeginBlendMode(rmode(m));
  DrawCircle(140, 150, 70, source(m, (Color){200, 60, 60, 160}));
  DrawCircle(220, 150, 70, source(m, (Color){60, 200, 90, 160}));
  DrawCircle(180, 210, 70, source(m, (Color){60, 90, 220, 160}));
  EndBlendMode();
}

/**
 * @brief Draw one swatch blended by the GPU
 *
 * @param m blend mode
 * @param y top edge
 * @return none
 */
static void draw_gpu(blend_mode_t m, int y) {
  DrawRectangle(390, y, 48, 40, DST);
  BeginBlendMode(rmode(m));
  DrawRectangle(390, y, 48, 40, source(m, SRC));
  EndBlendMode();
}

/**
 * @brief Draw one CPU swatch beside its GPU twin
 *
 * @param i mode index
 * @return none
 */
static void draw_swatch(int i) {
  blend_mode_t m = (blend_mode_t)i;
  int y = 80 + i * 50;
  DrawRectangle(340, y, 48, 40, blend_apply(m, source(m, SRC), DST));
  draw_gpu(m, y);
  DrawText(blend_name(m), 450, y + 10, 16, DARKGRAY);
}

/**
 * @brief Draw every swatch
 *
 * @param none
 * @return none
 */
static void draw_swatches(void) {
  DrawText("cpu   gpu", 345, 60, 16, DARKGRAY);
  for (int i = 0; i < (int)MIX_MODES; ++i)
    draw_swatch(i);
}

/**
 * @brief Read the blend key
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_B))
    mi = (mi + 1) % 3;
}

/**
 * @brief Draw the mode and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("gpu blend: %s", blend_name(mode())), 10, 10, 20,
           DARKGRAY);
  DrawText("B: next blend   Esc quit", 10, 40, 16, GRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  draw_backdrop();
  draw_layers();
  draw_swatches();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x4B: Blend Modes");
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x4B-blend-modes
make run
```

Press `B`: the circles switch from mixing to glowing to darkening.

## Line by line

### `mix`

One channel lerp with clamp - the shared blend primitive.

### `sat`

Integer sum clamped at 255. The `int` avoids byte overflow before the clamp.

### `mul`

Product divided by 255, rounded to the nearest value.

### `alpha`

The source alpha as the blend amount, per channel, with opaque output. This is the GPU's default blend in one function.

### `blend_apply`

Dispatch on the mode; unknown modes return the destination unchanged. Each branch is the equation from the table.

### `blend_premultiply`

Scales red, green and blue by the alpha and keeps the alpha. `(200, 60, 60, 160)` becomes `(125, 38, 38, 160)`.

### `blend_name`

Table lookup with a bounds check - enum values can be cast arbitrarily.

### `rmode` in the game

Maps our modes to raylib's (`BLEND_ADDITIVE`, `BLEND_MULTIPLIED`, `BLEND_ALPHA`) - the collision-free names after the rename.

### `draw_layers`

`BeginBlendMode`/`EndBlendMode` around three translucent circles. The GPU applies the same equation per pixel.

### `draw_swatch` and `draw_swatches`

For each mode, the CPU result on the left. `draw_gpu` paints the destination on the right and blends the source over it with the GPU. If the module were wrong, the two halves would differ.

### `source`

Prepares the color for a mode: transparent for none, premultiplied for multiply, unchanged for the others.

## Under the hood

- **Fixed-function blending.** The GPU blend unit computes `src * sf + dst * df` with factors selected per draw - exactly our table - and an equation that can be add, subtract, min or max.
- **Separate alpha blending.** RGB and alpha can use different factors; our functions force opaque output, while a real pipeline may keep the destination alpha.
- **Premultiplied alpha.** Storing `rgb * a` and blending with `(ONE, ONE_MINUS_SRC_ALPHA)` avoids a multiply per pixel and makes filtering correct - the standard for text and sprites.
- **sRGB blending.** Blending encoded values is not physically linear; the error is visible in gradients.
- **Blending and depth.** Transparent draws test depth but should not write it, and must be sorted (`0x45`).
- **Order independence.** Additive and multiply need no sort as long as every layer uses the same mode; alpha does.
- **Beyond the fixed modes.** Screen, overlay, soft light and other Photoshop modes need a shader that reads the destination - possible with framebuffer fetch or a render target (`0x25`).
- **Use cases.** Alpha for sprites and UI, additive for glow and particles, multiply for shadows and tinted glass.

## Testing

`make test` runs `tests/blend_test.c` against the real `blend.c`:

- alpha: fully transparent leaves the destination, fully opaque replaces, half is between
- additive scales by alpha, saturates and is order-independent
- multiply: white is identity, black is zero, and a premultiplied source darkens (51) where a straight one brightens (69)
- none leaves the destination, and names are bounded

The alpha endpoint tests pin the factor math, and the commutativity test pins what additive means.

## Common mistakes

- **Skipping the clamp.** Byte sums wrap around to dark values.
- **Forgetting `/ 255` on multiply.** Channels overflow instead of blending.
- **Assuming all blends commute.** Only additive (and multiply with itself) do.
- **Drawing transparent things unsorted.** Alpha blending is order-dependent.
- **Writing depth for transparent draws.** Later sprites are hidden.
- **Name collisions with the library.** Prefix your enums.
- **Ignoring alpha in the output.** Downstream blends lose information.
- **Blending in sRGB and expecting linear results.**

## Checkpoint

Before moving on, check that you can say yes to each line:

- The CPU and GPU swatches of each row look the same.
- `B` makes the circles mix, glow, then darken.
- You can compute additive red by hand: `125 + 60 = 185`.
- `make test` passes with that exact number.

## Exercises

1. Add subtractive and screen modes.
2. Implement premultiplied alpha and compare.
3. Add separate alpha channel blending.
4. Draw the same circles with each mode into a render target and diff them.
5. Add a shader-based overlay mode.
6. Blend text over a colorful background.
7. Measure the GPU vs CPU blend results pixel by pixel.
8. Add a slider for the source alpha.

## Answers

1. Subtract is `max(dst - src * a, 0)`, which raylib offers as `BLEND_SUBTRACT_COLORS` in a slightly different form. Screen is `255 - (255 - src) * (255 - dst) / 255`: 200 over 60 gives 213.
2. Call `blend_premultiply`, then compute `src + dst * (1 - a)`. The result equals alpha blending to within one level of rounding.
3. Compute the alpha channel as `src.a + dst.a * (1 - a)`. An alpha of 160 over an empty target gives 160.
4. Use `LoadImageFromTexture` on each target and subtract channel by channel.
5. Overlay needs the destination color, so copy the screen into a target and sample it: `d < 0.5 ? 2sd : 1 - 2(1 - s)(1 - d)`.
6. Text is drawn with alpha blending. With additive mode, dark text disappears, because adding black changes nothing.
7. Read the swatch pixel with `LoadImageFromScreen` and `GetImageColor`. Expect a difference of at most 1.
8. Change the alpha of `SRC` with two keys. At 0 all four results equal the destination.

## What you learned

- Blending is `src * srcFactor + dst * dstFactor`, with factors defining the mode.
- Alpha uses the source alpha; additive sums; multiply products.
- Alpha is order-dependent; additive and multiply are not, unless you mix modes.
- Byte math needs saturation and a `/ 255` rescale.
- The GPU implements the same equation in hardware, and raylib exposes modes.
- Public enum names collide with library names, so prefix them.

## Next

[Lesson 0x4C - Alpha Cutout](chapter-0x4C-alpha-cutout.md): discarding transparent texels so sprites and foliage can write depth.
