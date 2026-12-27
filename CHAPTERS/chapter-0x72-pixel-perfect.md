# Lesson 0x72 - Pixel Perfect

> **Before you start:** [Lesson 0x71 - Dither Patterns](chapter-0x71-dither-patterns.md)
>
> **Goal:** keep pixel art crisp at any window size. Render the game at its art resolution, upscale by a whole number with nearest filtering, center the result, and snap positions to the art-pixel grid. The fit math is tested; the demo toggles integer scaling against stretching.
>
> **Files:** [`lessons/0x72-pixel-perfect/`](../lessons/0x72-pixel-perfect/)

Controls: `I` toggles integer scaling, `Esc` exits.

By the end you will be able to explain integer scaling, why fractional scaling breaks pixel art, how to compute the fit rectangle, and why positions get snapped.

## What you need

- Lesson `0x71` finished
- `clang-format` for the format check

## The problem

Pixel art is authored at a fixed resolution - say 160x90 - with each pixel deliberate. The window is arbitrary - 900x500, 1440x900, 1920x1080.

Stretching 160x90 to a 1000-wide window is a scale of 6.25. Some art pixels become 6 screen pixels wide, others 7. The grid is uneven: edges wobble, and as objects move they alternate between 6 and 7 pixels - shimmer.

The fix is to scale by a **whole number** and letterbox the rest:

```
scale = min(floor(900/160), floor(500/90)) = min(5, 5) = 5
drawn = 800x450, centered at (50, 25)
```

In a 800x400 window: scale 4, drawn 640x360, centered at (80, 20) with black bars.

Every art pixel is exactly `scale` screen pixels, always. Crisp, stable, and independent of the window size.

## Nearest filtering

Even with the right rectangle, the sampler decides what a magnified texel looks like:

- **Point / nearest:** each screen pixel takes the closest texel - a clean block.
- **Bilinear:** blends neighbors - soft, blurry pixel art.

The render target's texture gets `TEXTURE_FILTER_POINT` once, and the upscale is crisp.

## Rendering at art resolution

The art is drawn into a small render target (`0x25`):

```c
BeginTextureMode(target);
ClearBackground(SKYBLUE);
DrawCircle(80, 40, 14, GOLD);
...
EndTextureMode();
```

Everything inside uses the 160x90 coordinate system - small, exact, and independent of the window. Then one `DrawTexturePro` upscales it.

## Snapping

Even at integer scale, a sprite drawn at `x = 10.3` art pixels lands partly on two art pixels, which at scale 4 straddles screen pixels unevenly. Snapping positions to the art grid:

```c
Vector2 snap_to_grid(Vector2 p, float scale) {
  float s = scale > 0.0f ? scale : 1.0f;
  return (Vector2){floorf(p.x / s + 0.5f) * s, floorf(p.y / s + 0.5f) * s};
}
```

`floor(p/s + 0.5) * s` rounds to the nearest multiple of `s`. With `s = 1` (art pixels), positions become whole art pixels. The scale argument lets you snap in screen space too.

Snap the camera and sprite positions at draw time, not the physics - sub-pixel simulation is fine as long as rendering lands on the grid.

## The fit rectangle

```c
static int min_scale(int sw, int sh, int dw, int dh) {
  int sx = dw / sw, sy = dh / sh;
  int s = sx < sy ? sx : sy;
  return s < 1 ? 1 : s;
}

fit_t fit_integer(int sw, int sh, int dw, int dh) {
  if (sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0)
    return (fit_t){1, 0, 0, 0, 0};
  int scale = min_scale(sw, sh, dw, dh);
  int w = sw * scale, h = sh * scale;
  return (fit_t){scale, w, h, (dw - w) / 2, (dh - h) / 2};
}
```

- Integer division floors the scale.
- At least 1: if the window is smaller than the art, you see part of it rather than a zero-size image (the rectangle can have a negative origin).
- Centering with integer division biases the bars by half a pixel at worst.

## The demo

A 160x90 scene - sky, sun, ground, blocks, tiny text - drawn into the target. `I` toggles:

- **integer:** the fit rectangle at scale 5 for the 900x500 window, nearest filtered, with black bars.
- **stretch:** the full window, nearest filtered. The scale is 900 / 160 = 5.625, so pixel sizes are uneven.

Look closely at the letters "PX": in stretch mode some of their dots are 5 screen pixels wide and others 6. In a window of exactly 800x450 both modes would look the same, since the scale is a whole number there.

## New words

| Word | Meaning |
| --- | --- |
| integer scaling | whole-number magnification |
| letterbox | bars to preserve aspect |
| pillarbox | side bars |
| nearest filter | sample the closest texel |
| art resolution | the game's native pixel grid |
| snap | round to the art grid |
| sub-pixel | position between art pixels |
| shimmer | moving uneven pixel sizes |
| render target | off-screen buffer at art resolution |
| aspect ratio | width over height |

## The code

```
src/
  main.c      <- entry point
  game.c      <- art scene and presentation
  game.h
  fit.c       <- integer fit and snapping
  fit.h
tests/
  fit_test.c  <- exact, pillarbox, overflow, degenerate, snap, identity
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
#define SCREEN_W 900
// Window height in pixels.
#define SCREEN_H 500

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
// src/fit.h
#ifndef FIT_H
#define FIT_H

#include "raylib.h"

/**
 * @brief Integer-scaled placement of a source in a destination
 */
typedef struct {
  int scale; // Whole-number scale.
  int w, h;  // Scaled size.
  int x, y;  // Top-left, centered.
} fit_t;

/**
 * @brief Largest integer scale that fits, centered
 *
 * At least 1 even when the source is larger than the destination, in which
 * case the rectangle overflows and is centered.
 *
 * @param src_w source width
 * @param src_h source height
 * @param dst_w destination width
 * @param dst_h destination height
 * @return placement
 */
fit_t fit_integer(int src_w, int src_h, int dst_w, int dst_h);

/**
 * @brief Snap a position to the art-pixel grid
 *
 * @param p position
 * @param scale screen pixels per art pixel
 * @return snapped position
 */
Vector2 snap_to_grid(Vector2 p, float scale);

#endif // FIT_H
```

```c
// src/fit.c
#include "fit.h"
#include <math.h>

/**
 * @brief Largest whole scale fitting both axes, at least 1
 *
 * @param sw source width
 * @param sh source height
 * @param dw destination width
 * @param dh destination height
 * @return scale
 */
static int min_scale(int sw, int sh, int dw, int dh) {
  int sx = dw / sw, sy = dh / sh;
  int s = sx < sy ? sx : sy;
  return s < 1 ? 1 : s;
}

fit_t fit_integer(int sw, int sh, int dw, int dh) {
  if (sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0)
    return (fit_t){1, 0, 0, 0, 0};
  int scale = min_scale(sw, sh, dw, dh);
  int w = sw * scale, h = sh * scale;
  return (fit_t){scale, w, h, (dw - w) / 2, (dh - h) / 2};
}

Vector2 snap_to_grid(Vector2 p, float scale) {
  float s = scale > 0.0f ? scale : 1.0f;
  return (Vector2){floorf(p.x / s + 0.5f) * s, floorf(p.y / s + 0.5f) * s};
}
```

```c
// src/game.c
#include "game.h"
#include "fit.h"
#include "raylib.h"

// Art resolution.
#define ART_W 160
#define ART_H 90

// The low-resolution target.
static RenderTexture2D target;
// Integer scaling on.
static bool integer = true;

/**
 * @brief Draw the little scene
 *
 * @param none
 * @return none
 */
static void art_shapes(void) {
  DrawCircle(80, 40, 14, GOLD);
  DrawRectangle(0, 66, ART_W, 24, DARKGREEN);
  DrawRectangle(24, 54, 14, 14, MAROON);
  DrawRectangle(110, 58, 20, 10, DARKBLUE);
  DrawText("PX", 66, 16, 10, DARKGRAY);
}

/**
 * @brief Draw the art at its native resolution
 *
 * @param none
 * @return none
 */
static void draw_art(void) {
  BeginTextureMode(target);
  ClearBackground(SKYBLUE);
  art_shapes();
  EndTextureMode();
}

/**
 * @brief Destination rectangle for the current mode
 *
 * @param none
 * @return rectangle
 */
static Rectangle dst_rect(void) {
  if (integer) {
    fit_t f = fit_integer(ART_W, ART_H, GetScreenWidth(), GetScreenHeight());
    return (Rectangle){(float)f.x, (float)f.y, (float)f.w, (float)f.h};
  }
  return (Rectangle){0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()};
}

/**
 * @brief Draw the target to the window
 *
 * @param none
 * @return none
 */
static void present(void) {
  Rectangle src = {0, 0, ART_W, -(float)ART_H};
  DrawTexturePro(target.texture, src, dst_rect(), (Vector2){0}, 0.0f, WHITE);
}

/**
 * @brief Toggle integer scaling
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_I))
    integer = !integer;
}

/**
 * @brief Draw the mode and the scale
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  fit_t f = fit_integer(ART_W, ART_H, GetScreenWidth(), GetScreenHeight());
  DrawText(TextFormat("%s  integer scale %d", integer ? "integer" : "stretch",
                      f.scale),
           10, 10, 16, RAYWHITE);
  DrawText("I: toggle scaling   Esc quit", 10, 30, 16, LIGHTGRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  draw_art();
  BeginDrawing();
  ClearBackground(BLACK);
  present();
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
    update_keys();
    draw();
  }
}

/**
 * @brief Open the window and create the native target
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x72: Pixel Perfect");
  target = LoadRenderTexture(ART_W, ART_H);
  SetTextureFilter(target.texture, TEXTURE_FILTER_POINT);
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  UnloadRenderTexture(target);
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x72-pixel-perfect
make run
```

Press `I`: in stretch mode one art pixel is sometimes five screen pixels wide and sometimes six; in integer mode every one is exactly five. The window has a fixed size. To see another scale, set `SCREEN_W` and `SCREEN_H` to 960 and 540 and build again: the HUD now shows scale 6, and the bars are gone.

## Line by line

### `fit_t`

The whole answer in one struct: the scale, the drawn size and where it starts.

### `min_scale`

Integer division per axis, the smaller, floored to at least 1.

### `fit_integer`

Degenerate sizes return an empty rectangle; otherwise the scale, the size and the centered origin. Aspect is preserved because both dimensions use one scale.

### `snap_to_grid`

Round to the nearest multiple with `floor(p/s + 0.5) * s`, guarding a zero scale. Works for negatives because floor handles them.

### `draw_art`

Everything at 160x90 - the art world, unaffected by the window.

### `dst_rect`

The fit rectangle in integer mode, the full window in stretch mode.

### `present`

The flipped source (`0x25`) into the destination, drawn with the target's point filter.

### `update_keys`, `draw_hud`

The toggle and the readout.

### `draw`

Art first into the target, then the window frame: black background (for the bars), the upscaled target, the HUD.

### `game_run`

Window, target, point filter, loop, release.

## Under the hood

- **Pixel-perfect cameras.** Game cameras often snap their final position to the art grid at draw time, so motion is smooth in simulation but pixels never land half-way.
- **Sub-pixel jitter.** Moving at a fractional art-pixel per frame without snapping makes sprites alternate size. Snap or accumulate the fraction.
- **UI at native resolution.** Crisp text can be drawn *after* the upscale at full resolution while the game stays chunky - the split from `0x52`.
- **Aspect and bars.** Integer scaling leaves bars unless the window is an exact multiple. You can also crop instead of letterbox, or pick the nearest good scale.
- **Filters.** Nearest is the pixel-art default; CRT shaders (`0x2D`) want the full image and add scanlines on top.
- **Resolution independence.** The art resolution is a design constant; the window size is not. Everything in the game should use art units.
- **Render scale interplay.** `0x52` scales the 3D render for performance; this scales the whole game for crispness. Different goals, same target machinery.

## Testing

`make test` runs `tests/fit_test.c` against the real `fit.c`:

- 160x90 into 800x450 gives scale 5 filling the window
- into 800x400 gives scale 4 at (80,20) with bars
- a source larger than the window keeps scale 1 and a negative origin
- degenerate sizes give an empty rectangle
- snapping rounds to the nearest art pixel, including negatives
- scale 1 is the identity

The pillarbox test is the one that pins the centering and the floor.

## Common mistakes

- **Fractional scaling.** Uneven pixels and shimmer.
- **Bilinear filtering on pixel art.** Blur.
- **Not rendering at art resolution first.** The art is already sized in screen pixels.
- **Snapping the physics instead of the draw.** Motion becomes chunky.
- **Forgetting the y flip on the render target.**
- **A zero or negative scale.** The guard keeps it at 1.
- **Not centering.** Bars on one side only.
- **Mixing art and screen units.**

## Checkpoint

Before moving on, check that you can say yes to each line:

- The program starts with black bars on all four sides.
- `I` makes the bars disappear and the letters uneven.
- Built with a window of 960x540, the HUD shows scale 6.
- `make test` passes.

## Exercises

1. Add a scale override key.
2. Crop instead of letterbox when the window is too wide.
3. Snap the camera to the grid and show the difference.
4. Add a CRT post effect after the upscale.
5. Draw the HUD at native resolution over the art.
6. Let the program stop with a message when the window is smaller than the art.
7. Compare point and bilinear at integer scale.
8. Snap sprites to the grid but not walls, and compare.

## Answers

1. Keep an `int override`; when it is above 0 use it instead of the computed scale and center the same way.
2. Use the larger of the two divisions, rounded up, as the scale. The rectangle becomes larger than the window and its origin negative.
3. Move a camera by 0.3 art pixels per frame and draw once with `snap_to_grid(pos, 1.0f)` and once without. Without it the blocks do not move together.
4. Wrap `present` in `BeginShaderMode` and darken every screen row at the edge of an art pixel.
5. It already works this way: `draw_hud` runs after `present`. Draw it before `EndTextureMode` to see the chunky version.
6. Before `InitWindow`, compare `SCREEN_W` with `ART_W` and `SCREEN_H` with `ART_H`. If one is smaller, print a line and return 1.
7. Set `TEXTURE_FILTER_BILINEAR`. Even at a whole-number scale every edge turns soft.
8. Sprites then move in whole steps and the walls smoothly, so a sprite standing at a wall seems to tremble against it.

## What you learned

- Pixel art is authored at a fixed resolution and must be upscaled by whole numbers.
- Fractional scaling gives uneven pixels and shimmer.
- The fit rectangle is the floored min scale, centered, with bars.
- Nearest filtering keeps the blocks crisp.
- Rendering into an art-resolution target separates the game's coordinate system from the window's.
- Snapping positions to the art grid at draw time keeps every pixel aligned.
- The art resolution is a design constant; the window is not.

## Next

[Lesson 0x73 - Sprite Sheets](chapter-0x73-sprite-sheets.md): packing many frames and managing animation metadata.
