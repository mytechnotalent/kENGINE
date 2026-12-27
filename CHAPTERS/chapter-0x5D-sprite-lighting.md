# Lesson 0x5D - Sprite Lighting

> **Before you start:** [Lesson 0x5C - Portal Rendering](chapter-0x5C-portal-rendering.md)
>
> **Goal:** shade a billboard by the light where it stands. Store light levels on a grid, sample them bilinearly at a continuous position, and tint the sprite color by the result. The sampling is tested; the demo moves sprites through a radial light field.
>
> **Files:** [`lessons/0x5D-sprite-lighting/`](../lessons/0x5D-sprite-lighting/)

Controls: `L` toggles bilinear/nearest lighting, `Esc` exits.

By the end you will be able to explain why sprites need lighting, how bilinear sampling of a light grid works, what nearest sampling looks like instead, and how a sprite's tint relates to the sector light from `0x44`.

## What you need

- Lessons `0x59` (sprites) and `0x44` (sector lighting) finished
- `clang-format` for the format check

## Why light sprites

A sprite drawn at full brightness in a dark corridor looks pasted on. In DOOM, monsters and items are shaded by the sector's light level exactly like walls - the same colormap - so they read as part of the room.

Our sprite pipeline (`0x59`) has a per-sprite color. Lighting it means multiplying that color by the local light:

```
sprite_color = base_color * light(position)
```

The question is how to get `light(position)` cheaply and smoothly.

## The light grid

A grid of levels, one per cell:

```c
typedef struct {
  int width, height;
  const unsigned char *levels; // Row-major 0..255.
} lightgrid_t;
```

This is the sector light of `0x44` generalized to a grid - or a baked lightmap at one value per cell. It could be filled from sectors, from point lights, or (as in the demo) from a radial falloff.

Reading a cell clamps coordinates, so positions outside the grid take the edge value instead of reading out of bounds.

## Bilinear sampling

Cell values are discrete; a sprite sits anywhere. Interpolate between the four surrounding cells:

```
p  = position - 0.5        cell centers are at integer + 0.5
x  = floor(p.x), fx = frac(p.x)
y  = floor(p.y), fy = frac(p.y)

a  = lerp(cell(x, y),   cell(x+1, y),   fx)
b  = lerp(cell(x, y+1), cell(x+1, y+1), fx)
L  = lerp(a, b, fy)
```

The `- 0.5` puts the sample in "between centers" space so a sprite exactly at a cell's center gets exactly that cell's level - the test that pins the offset.

Example: position `(2, 1.5)` lies between the centers of cells 1 and 2 in row 1. `p = (1.5, 1)`, so `x = 1`, `fx = 0.5` and `fy = 0`. With levels 100 and 200 the result is `100 + (200 - 100) * 0.5 = 150`.

Clamping `p` to `[0, size-1]` keeps the fractions valid outside the grid.

This is the same bilinear as texture sampling (`0x43`), applied to light instead of color.

## Nearest versus bilinear

- **Nearest** (`light_cell` with the cell the sprite stands in, position `(6.8, 4.2)` is cell `(6, 4)`) makes the sprite's brightness jump as it crosses a cell boundary - visible banding on a smooth light field.
- **Bilinear** changes smoothly, matching the gradient.

Press `L` and watch a sprite cross a cell edge: a pop versus a glide.

## Tinting

```c
float k = Clamp(level, 0.0f, 255.0f) / 255.0f;
return (Color){c.r * k, c.g * k, c.b * k, c.a};
```

A multiply with a clamp, alpha preserved - the same operation as `0x44`'s `light_apply` and `0x4A`'s `material_shade`. Level 0 is black, 255 is untouched, 128 halves.

Going fully to black loses detail in shadows; real engines blend toward an ambient color instead:

```
tinted = base * k + ambient * (1 - k)
```

which is a lerp rather than a multiply. The demo uses the plain multiply for clarity; the ambient version is an exercise.

## The demo

A radial light field over a 12x8 grid, drawn as colored cells. Six sprites orbit on sine paths; each samples the light at its own position and tints its color. Toggle bilinear/nearest to compare. Sprites crossing from a bright cell to a dark one fade smoothly - or snap.

## New words

| Word | Meaning |
| --- | --- |
| light grid | light level per cell |
| bilinear | interpolation between four neighbors |
| cell center | at integer + 0.5 |
| nearest sampling | take the containing cell |
| tint | multiply a color by light |
| ambient | minimum light in shadow |
| lightmap | light baked per texel |
| light probe | sampled light at a point |
| per-column lighting | lighting each sprite column separately |

## The code

```
src/
  main.c      <- entry point
  game.c      <- light field and moving sprites
  game.h
  lightgrid.c <- cell, bilinear and tint
  lightgrid.h
tests/
  lightgrid_test.c <- cell, centers, between, blend, clamp, tint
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
// src/lightgrid.h
#ifndef LIGHTGRID_H
#define LIGHTGRID_H

#include "raylib.h"

/**
 * @brief Light level per grid cell
 */
typedef struct {
  int width, height;           // Grid size.
  const unsigned char *levels; // Row-major 0..255.
} lightgrid_t;

/**
 * @brief Level of one cell, clamping the coordinates
 *
 * @param g grid
 * @param x column
 * @param y row
 * @return level
 */
unsigned char light_cell(const lightgrid_t *g, int x, int y);

/**
 * @brief Interpolated level at a continuous position
 *
 * Cell centers sit at integer + 0.5.
 *
 * @param g grid
 * @param p position in cell units
 * @return level 0..255
 */
float light_bilinear(const lightgrid_t *g, Vector2 p);

/**
 * @brief Tint a sprite color by a light level
 *
 * @param base sprite color
 * @param level light 0..255
 * @return scaled color, alpha unchanged
 */
Color light_tint(Color base, float level);

#endif // LIGHTGRID_H
```

```c
// src/lightgrid.c
#include "lightgrid.h"
#include "raymath.h"
#include <math.h>

/**
 * @brief Interpolate two values
 *
 * @param a start
 * @param b end
 * @param t amount
 * @return interpolated value
 */
static float lerp(float a, float b, float t) { return a + (b - a) * t; }

unsigned char light_cell(const lightgrid_t *g, int x, int y) {
  x = Clamp(x, 0, g->width - 1), y = Clamp(y, 0, g->height - 1);
  return g->levels[y * g->width + x];
}

/**
 * @brief Bilinear mix of the four cells around a corner
 *
 * @param g grid
 * @param x left column
 * @param y top row
 * @param fx fraction across
 * @param fy fraction down
 * @return level
 */
static float corner_mix(const lightgrid_t *g, int x, int y, float fx,
                        float fy) {
  float a =
      lerp((float)light_cell(g, x, y), (float)light_cell(g, x + 1, y), fx);
  float b = lerp((float)light_cell(g, x, y + 1),
                 (float)light_cell(g, x + 1, y + 1), fx);
  return lerp(a, b, fy);
}

float light_bilinear(const lightgrid_t *g, Vector2 p) {
  float px = Clamp(p.x - 0.5f, 0.0f, (float)(g->width - 1));
  float py = Clamp(p.y - 0.5f, 0.0f, (float)(g->height - 1));
  int x = (int)floorf(px), y = (int)floorf(py);
  return corner_mix(g, x, y, px - (float)x, py - (float)y);
}

/**
 * @brief Scale one channel
 *
 * @param v channel
 * @param k multiplier
 * @return clamped channel
 */
static unsigned char channel(unsigned char v, float k) {
  float f = (float)v * k;
  return (unsigned char)(f < 0.0f ? 0.0f : (f > 255.0f ? 255.0f : f));
}

Color light_tint(Color base, float level) {
  float k = Clamp(level, 0.0f, 255.0f) / 255.0f;
  return (Color){channel(base.r, k), channel(base.g, k), channel(base.b, k),
                 base.a};
}
```

```c
// src/game.c
#include "game.h"
#include "lightgrid.h"
#include "raylib.h"
#include <math.h>

// Grid size in cells and cell size in pixels.
#define W 12
#define H 8
#define CELL 40
// Number of sprites.
#define COUNT 6

// Light levels, filled at startup.
static unsigned char LEVELS[W * H];
// The grid.
static lightgrid_t grid = {W, H, LEVELS};
// Interpolate between cells.
static bool smooth = true;
// Animation time.
static float t;

/**
 * @brief Fill the levels with a radial falloff
 *
 * @param none
 * @return none
 */
static void fill_levels(void) {
  for (int y = 0; y < H; ++y)
    for (int x = 0; x < W; ++x) {
      float d = hypotf((float)x - 6.0f, (float)y - 4.0f);
      float v = 255.0f * (1.0f - d / 8.0f);
      LEVELS[y * W + x] = (unsigned char)(v < 0.0f ? 0.0f : v);
    }
}

/**
 * @brief Draw the light grid as colored cells
 *
 * @param none
 * @return none
 */
static void draw_grid(void) {
  for (int y = 0; y < H; ++y)
    for (int x = 0; x < W; ++x)
      DrawRectangle(x * CELL, y * CELL, CELL, CELL,
                    light_tint(SKYBLUE, (float)LEVELS[y * W + x]));
}

/**
 * @brief Draw one moving sprite at its lit color
 *
 * @param i sprite index
 * @param time animation time in seconds
 * @return none
 */
static void draw_sprite(int i, float time) {
  Vector2 p = {6.0f + cosf(time + (float)i) * 4.0f,
               4.0f + sinf(time * 0.7f + (float)i) * 3.0f};
  float level = smooth ? light_bilinear(&grid, p)
                       : (float)light_cell(&grid, (int)p.x, (int)p.y);
  DrawCircleV((Vector2){p.x * CELL, p.y * CELL}, 12.0f,
              light_tint(MAROON, level));
}

/**
 * @brief Draw every sprite
 *
 * @param none
 * @return none
 */
static void draw_sprites(void) {
  for (int i = 0; i < COUNT; ++i)
    draw_sprite(i, t);
}

/**
 * @brief Draw the mode and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("lighting: %s", smooth ? "bilinear" : "nearest"), 10, 330,
           16, DARKGRAY);
  DrawText("L: toggle lighting   Esc quit", 10, 350, 16, GRAY);
}

/**
 * @brief Read the lighting key
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_L))
    smooth = !smooth;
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
  draw_grid();
  draw_sprites();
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
    t += GetFrameTime();
    update_keys();
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x5D: Sprite Lighting");
  fill_levels();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x5D-sprite-lighting
make run
```

Press `L`: sprites crossing cell borders snap between brightness levels instead of gliding.

## Line by line

### `lerp`

The one-dimensional interpolation used twice per axis.

### `light_cell`

Clamp the coordinates, index the row-major array. Clamping means outside positions read the border - continuous, not garbage.

### `corner_mix`

The four-cell bilinear: two horizontal lerps, then one vertical.

### `light_bilinear`

Shift by half a cell (centers at `+0.5`), clamp into the grid, floor to the corner, and interpolate with the fractional parts.

### `channel`

Scale and clamp before the cast - the rule from every color operation.

### `light_tint`

Level to `0..1`, multiply each channel, keep alpha.

### `fill_levels`

A radial falloff: bright center, dark edges. Stands in for baked sector light.

### `draw_grid`

Each cell drawn as a square tinted by its level - the light field made visible.

### `draw_sprite`

A sine-path position, sampled light (bilinear or nearest), tinted circle. The comparison is one line in the sampling call.

### `draw_sprites`, `draw_hud`, `update_keys`, `draw`, `loop`, `game_run`

All sprites, UI text, the toggle, the frame, the loop.

## Under the hood

- **Lightmaps versus light grids.** A lightmap stores light per texel (fine, `0x42`'s UV2); a grid stores it per cell (coarse, cheap). Sprites sample whichever exists - often a probe.
- **Interpolation space.** Bilinear mixing of sRGB-encoded levels is not physically linear (`0x4F`); for light the difference is small but real.
- **Per-sprite versus per-column.** A billboard lit per column (as DOOM's sprites were, column by column) matches the walls behind it better than one level for the whole sprite. Per-sprite is cheaper.
- **Colored light.** Multiply by a light color as well as a level: `base * level/255 * lightColor`. Sector colors, torches and magic lights all come from this.
- **Multiple lights.** Sum or max the contributions of the sector base and dynamic point lights (`0x44`'s attenuation), then tint.
- **Ambient blend.** Multiplying to black loses shadow detail; lerping toward an ambient color keeps silhouettes readable.
- **Light probes.** In 3D, sample light at the sprite's position from a probe grid or the sector - `0x5B`'s sector height and `0x44`'s level.
- **Gamma.** Tinting in sRGB versus linear changes how dark the "dark" looks.

## Testing

`make test` runs `tests/lightgrid_test.c` against the real `lightgrid.c`:

- cell reads clamp at all edges
- at every cell center the bilinear result equals that cell
- halfway between two cells is their average
- the center of four cells is their bilinear average (75 for the test grid)
- positions outside clamp to the edges
- tint scales channels at 0, 128 and 255 and preserves alpha

The center test pinned the half-cell offset: without the `- 0.5` shift every sample would be half a cell off.

## Common mistakes

- **No half-cell offset.** Samples land on corners instead of centers.
- **Not clamping the sample position.** Fractions go negative or past one.
- **Integer division.** All levels collapse.
- **Multiplying without clamp.** Channels overflow.
- **Losing alpha.** Tint only RGB.
- **Nearest lighting on a smooth field.** Visible banding.
- **Lighting in the wrong space.** Colors shift.
- **Using the light at the sprite's origin for a tall sprite.** The feet and head differ - per-column fixes it.

## Checkpoint

Before moving on, check that you can say yes to each line:

- With bilinear lighting a circle changes its color without a visible step.
- After pressing `L`, the color jumps at the borders of the squares.
- Near the middle the circles are bright red, at the edge of the grid nearly black.
- `make test` passes.

## Exercises

1. Blend toward an ambient color instead of multiplying to black.
2. Add colored light from a second source.
3. Interpolate in linear space with `0x4F`'s conversion.
4. Sample the light per sprite column.
5. Add dynamic point lights that move with the mouse.
6. Build the grid from the sector map in `0x5B`.
7. Compare nearest, bilinear and bicubic sampling.
8. Fade sprites by distance as well as light.

## Answers

1. Return `base * k + ambient * (1 - k)` per channel, with a dark blue such as `(20, 25, 50)` as ambient.
2. Keep a second grid for the other lamp and multiply its level by the lamp color. Add both results and clamp to 255.
3. Convert the base color to linear, multiply by the level, and convert back. Middle levels look brighter than before.
4. Call `light_bilinear` for every column of the disc, at the map position under that column.
5. Rebuild a copy of the grid each frame: `max(level, 255 - distance * 60)` around `mouse / CELL`.
6. Store one level per sector and write it into every cell of that sector. Bilinear sampling then softens the sector borders.
7. Bicubic uses 16 cells instead of 4. It is smoother at the cell centers, where bilinear changes its slope.
8. Multiply the level by `1 / (1 + distance * 0.1)`, the factor `0x59` uses for its walls.

## What you learned

- Sprites must be lit by the local light to fit their surroundings.
- A light grid stores levels per cell; bilinear sampling gives continuous light.
- Cell centers are at `integer + 0.5`, and the sample needs the half-cell offset.
- Clamping makes out-of-range samples continuous with the border.
- Tinting is a per-channel multiply with a clamp and alpha preserved.
- Nearest sampling bands, bilinear glides, and ambient blending preserves shadow detail.
- Per-column lighting and colored light are the next refinements.

## Next

[Lesson 0x5E - Sky and Clouds](chapter-0x5E-sky-and-clouds.md): a parallax sky layer and drifting cloud plane.
