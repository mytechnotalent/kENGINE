# Lesson 0x69 - Sector UVs

> **Before you start:** [Lesson 0x68 - Sector Floors and Ceilings](chapter-0x68-sector-floors-and-ceilings.md)
>
> **Goal:** texture sector surfaces without visible breaks. Compute wall UVs with U along the wall edge and V from the **absolute world height**, so a texture continues across floor and ceiling steps, and project flats from world xz. The UV math is tested; the demo draws a stepped wall with bands to show aligned versus per-wall V.
>
> **Files:** [`lessons/0x69-sector-uvs/`](../lessons/0x69-sector-uvs/)

By the end you will be able to explain why V must be world-aligned, why U is per-wall with an offset, how texture scale relates to density, and how DOOM's pegging flags fit in.

## What you need

- Lessons `0x68` (floors and ceilings) and `0x42` (UV mapping) finished
- `clang-format` for the format check

## Why alignment matters

A wall texture has rows and columns. If each wall span textures itself from bottom to top with V running `0..height`, then a wall from floor 1 to ceiling 3 shows a different part of the texture than a neighboring wall from floor 0 to 3 at the same physical heights. At the step between them, the pattern jumps - a brick course that should continue bends or breaks.

The fix is to make V a function of the **world height**:

```
v = world_height / scale + offset
```

Then every wall, step, upper or lower span shows the same texture row at the same height, and the level's textures line up everywhere - the classic DOOM approach with its "unpegged" flags controlling exactly this.

U is different: along a wall, `u = distance_along_edge / scale + offset`. Two walls meeting at a corner generally have different directions, so there is no single continuous U - the offset is the artist's alignment control instead.

## The parameters

```c
typedef struct {
  Vector2 a, b;   // Edge on the floor, from a to b.
  float bottom;   // Lower world height.
  float top;      // Upper world height.
  float scale;    // World units per texture repeat.
  Vector2 offset; // Texture offset in repeats.
} wuv_t;
```

The edge gives the length, the heights give V's range, the scale gives texel density, the offset shifts the pattern.

## The four corners

```c
void wall_uvs(Vector2 *uv, const wuv_t *w) {
  float len = Vector2Distance(w->a, w->b) / w->scale;
  float vb = wall_v(w, w->bottom), vt = wall_v(w, w->top);
  uv[0] = (Vector2){w->offset.x, vb}, uv[1] = (Vector2){w->offset.x + len, vb};
  uv[2] = (Vector2){w->offset.x + len, vt}, uv[3] = (Vector2){w->offset.x, vt};
}
```

Order: bottom-a, bottom-b, top-b, top-a. That must match the corner order of the wall quad (`quad_wall` uses exactly this order) or the texture is flipped or twisted. UV arrays and geometry arrays are two parallel descriptions of the same quad - their order is a contract.

`wall_v` is the alignment idea in one line, `height / scale + offset.y`. A worked example with scale 1 and no offset: a wall from 0.4 to 4 gets V 0.4 at its bottom and 4 at its top. Its neighbor from 0 to 4 gets V 0 at the bottom, and at height 0.4 it also has V 0.4. Equal heights, equal texture rows.

One trap waits when you use a real picture. Here V grows upward, but the first row of a raylib image (V = 0) is its **top** row. A brick texture will not show it, a texture with writing on it will: it appears upside down. Flip the image once with `ImageFlipVertical` before `LoadTextureFromImage`, or use `-height / scale`.

## Flats

```c
Vector2 flat_uv(Vector2 p, float scale, Vector2 offset) {
  return (Vector2){p.x / scale + offset.x, p.y / scale + offset.y};
}
```

World xz projected, scaled, offset - floors and ceilings tile seamlessly across cells because adjacent cells share world coordinates at their borders (`0x42`'s world projection).

## Scale and density

`scale` is world units per texture repeat. A 64-pixel texture at scale 2 is 32 pixels per unit; at scale 4 it is 16. Consistent scale across walls and flats keeps texel density uniform, which is what makes a level look coherent rather than patched together (`0x42`).

## The demo

A stepped wall of three segments at bottoms 0, 0.4 and 0.8, all reaching height 4, drawn twice:

- **aligned:** V from world height (the module),
- **per wall:** V restarting at 0 for each segment.

Each segment is drawn row by row, colored by alternating bands of the V coordinate. On the left the bands continue across every step; on the right each segment starts its pattern over, so the bands jump at each boundary. That jump is the artifact the alignment prevents.

The rise of 0.4 is chosen on purpose. The bands repeat every half unit, so a rise of 1 would shift the per-wall pattern by exactly two repeats and both sides would look the same. A small test program compared the two sides row by row and printed:

```
segment 0: bottom 0.0, 240 rows, 0 differ
segment 1: bottom 0.4, 216 rows, 82 differ
segment 2: bottom 0.8, 192 rows, 156 differ
```

The first segment starts at 0, so both rules agree there.

## New words

| Word | Meaning |
| --- | --- |
| world-aligned UV | texture coordinate from world position |
| V coordinate | vertical texture axis |
| U coordinate | horizontal texture axis |
| texture offset | shift of the pattern in repeats |
| pegging | DOOM's control of whether a texture sticks to floor or ceiling |
| texture scale | world units per repeat |
| texel density | texture pixels per world unit |
| flat | horizontal surface texture in DOOM |
| step | a wall between two floors |
| lintel | a wall between two ceilings |

## The code

```
src/
  main.c      <- entry point
  game.c      <- the stepped wall comparison
  game.h
  uvs.c       <- wall corners and flat projection
  uvs.h
tests/
  uvs_test.c  <- span, scale, offset, degenerate, flat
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
// src/uvs.h
#ifndef UVS_H
#define UVS_H

#include "raylib.h"

/**
 * @brief Wall edge and texture parameters
 */
typedef struct {
  Vector2 a, b;   // Edge on the floor, from a to b.
  float bottom;   // Lower world height.
  float top;      // Upper world height.
  float scale;    // World units per texture repeat.
  Vector2 offset; // Texture offset in repeats.
} wuv_t;

/**
 * @brief World-aligned V at one height of a wall
 *
 * The bottom of the wall plays no part, so walls with different bottoms agree
 * at every height they share.
 *
 * @param w wall parameters
 * @param height world height
 * @return texture coordinate
 */
float wall_v(const wuv_t *w, float height);

/**
 * @brief Fill the four corner UVs of a wall span
 *
 * Corner order: bottom-a, bottom-b, top-b, top-a. V comes from the world
 * height, so textures line up across steps.
 *
 * @param uv receives four coordinates
 * @param w wall parameters
 * @return none
 */
void wall_uvs(Vector2 *uv, const wuv_t *w);

/**
 * @brief UV of a point on a horizontal surface
 *
 * @param p world xz
 * @param scale world units per repeat
 * @param offset texture offset
 * @return texture coordinate
 */
Vector2 flat_uv(Vector2 p, float scale, Vector2 offset);

#endif // UVS_H
```

```c
// src/uvs.c
#include "uvs.h"
#include "raymath.h"

float wall_v(const wuv_t *w, float height) {
  return height / w->scale + w->offset.y;
}

void wall_uvs(Vector2 *uv, const wuv_t *w) {
  float len = Vector2Distance(w->a, w->b) / w->scale;
  float vb = wall_v(w, w->bottom), vt = wall_v(w, w->top);
  uv[0] = (Vector2){w->offset.x, vb}, uv[1] = (Vector2){w->offset.x + len, vb};
  uv[2] = (Vector2){w->offset.x + len, vt}, uv[3] = (Vector2){w->offset.x, vt};
}

Vector2 flat_uv(Vector2 p, float scale, Vector2 offset) {
  return (Vector2){p.x / scale + offset.x, p.y / scale + offset.y};
}
```

```c
// src/game.c
#include "game.h"
#include "uvs.h"
#include "raylib.h"
#include <math.h>

// Pixels per world unit.
#define SCALE 60.0f
// Ground line in pixels.
#define GROUND ((float)SCREEN_H - 60.0f)
// Wall block width in pixels.
#define WALL_W 100
// Number of stepped wall segments.
#define SEGS 3
// Floor rise from one segment to the next, not a whole texture repeat.
#define STEP 0.4f
// Ceiling height of every segment.
#define TOP 4.0f

/**
 * @brief Screen y of a world height
 *
 * @param h height
 * @return pixel row
 */
static float screen_y(float h) { return GROUND - h * SCALE; }

/**
 * @brief Alternating band color for a V coordinate
 *
 * @param v texture coordinate
 * @return fill color
 */
static Color band_color(float v) {
  int k = (int)floorf(v * 4.0f) & 1;
  return k ? LIGHTGRAY : GRAY;
}

/**
 * @brief Draw one pixel row of a wall
 *
 * @param x left in pixels
 * @param y row
 * @param v texture coordinate
 * @return none
 */
static void draw_row(int x, int y, float v) {
  DrawRectangle(x, y, WALL_W, 1, band_color(v));
}

/**
 * @brief Fill the rows of a wall between two V values
 *
 * @param x left in pixels
 * @param y0 top row
 * @param rows count
 * @param v0 V at the top row
 * @param v1 V below the last row
 * @return none
 */
static void fill_rows(int x, int y0, int rows, float v0, float v1) {
  for (int r = 0; r < rows; ++r)
    draw_row(x, y0 + r, v0 + (v1 - v0) * (float)r / (float)rows);
}

/**
 * @brief Draw one stepped wall segment
 *
 * @param x left in pixels
 * @param bottom world bottom
 * @param top world top
 * @param aligned true to use world-aligned V
 * @return none
 */
static void draw_seg(int x, float bottom, float top, bool aligned) {
  wuv_t w = {{0, 0}, {1, 0}, bottom, top, 1.0f, {0, 0}};
  Vector2 uv[4];
  wall_uvs(uv, &w);
  float vb = aligned ? uv[0].y : 0.0f, vt = aligned ? uv[2].y : top - bottom;
  fill_rows(x, (int)screen_y(top), (int)((top - bottom) * SCALE), vt, vb);
}

/**
 * @brief Draw both walls
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  DrawText("aligned", 40, 40, 20, DARKGRAY);
  DrawText("per wall", 420, 40, 20, DARKGRAY);
  for (int i = 0; i < SEGS; ++i) {
    draw_seg(40 + i * WALL_W, (float)i * STEP, TOP, true);
    draw_seg(420 + i * WALL_W, (float)i * STEP, TOP, false);
  }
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
  draw_scene();
  DrawText("World-aligned V lines up across steps; per-wall V restarts.", 10,
           SCREEN_H - 24, 16, GRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x69: Sector UVs");
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x69-sector-uvs
make run
```

The left wall's gray bands continue across its three steps; the right wall restarts the pattern at each one.

## Line by line

### `wuv_t`

Everything a wall's UVs need: the edge (for U's length), the heights (for V), the scale and the offset.

### `wall_uvs`

Length in repeats, V at bottom and top from **absolute heights** through `wall_v`, then the four corners in the quad's order.

### `wall_v`

`height / scale + offset.y`. The wall's own bottom does not appear in it, and that is why neighbors agree.

### `flat_uv`

Project xz, scale, offset - the flat version of the same idea.

### `screen_y` and `band_color`

World height to pixel row, and a color that alternates every quarter repeat so V's continuity is visible.

### `draw_row` and `fill_rows`

One-pixel rows, V interpolated between `v0` at the top row and `v1` below the last row. Screen rows count downward while heights count upward, so `draw_seg` passes `vt` first and `vb` second.

### `draw_seg`

Build the parameters, ask the module for the UVs, then choose aligned (`uv[0].y`) or per-wall (`0.0f`) V and fill. The comparison is one ternary.

### `draw_scene`

Three segments per side, with bottoms `i * STEP`: 0, 0.4 and 0.8.

### `draw`, `loop`, `game_run`

The frame, the loop, setup.

## Under the hood

- **Pegging.** DOOM's sidedef flags decide whether a texture is pegged to the ceiling or the floor, and whether upper/lower textures are unpegged - the same V-alignment question, exposed as map options.
- **U alignment.** Adjacent walls rarely share U; offsets and manual alignment are the tools. Some engines align by world axis for axis-aligned walls.
- **Flats.** Floor and ceiling textures use world xz, so they tile across cells with no seams - the flat analogue of world V.
- **Density.** Keep `scale` consistent across all surfaces or the level looks patched (`0x42`).
- **Atlas interaction.** If the texture is a cell in an atlas, add the cell offset after the tiling coordinate (`0x60`).
- **Negative coordinates.** World heights and positions can be negative; the repeat wrap handles it, but the offset should be chosen to keep textures canonical.
- **Texture size.** UV repeats assume the texture wraps; the sampler's wrap mode must be repeat.

## Testing

`make test` runs `tests/uvs_test.c` against the real `uvs.c`:

- U spans the edge length and V spans the world heights (V starts at `bottom`, not 0)
- scale divides both axes
- offset shifts both axes
- a zero-length edge gives equal U values
- flat UVs project xz with scale and offset
- walls with bottoms 0 and 0.4 have the same V at heights 2 and 4

The nonzero-bottom test is the one that pins world-aligned V.

## Common Mistakes

- **V from 0 per wall.** Textures jump at every step.
- **Corner order differing from the geometry.** Twisted or flipped textures.
- **Offset applied to U only.** V drifts.
- **Scale applied to one axis.** Stretched textures.
- **Ignoring the atlas cell.**
- **Non-repeat wrap modes** with UVs beyond 1.

## Checkpoint

Before moving on, check that you can say yes to each line:

- On the left the bands run straight across all three segments.
- On the right the bands jump at both steps.
- With `STEP` set to `0.5f` the two sides look the same, and you can say why.
- `make test` passes.

## Exercises

1. Add separate U and V scale.
2. Draw a ceiling step with the upper span and compare alignment.
3. Texture the stepped wall with a real image instead of bands.
4. Apply an atlas cell on top of the tiling UVs.
5. Align two perpendicular walls at their shared corner with an offset.
6. Add DOOM-style pegging flags to the parameters.
7. Show the texel density for each scale.
8. Use the module in the sector mesh of `0x62`.

## Answers

1. Replace `scale` with a `Vector2`; divide the length by `scale.x` and the height by `scale.y`.
2. Call `draw_seg` with bottom 3 and top 4 above an opening. With aligned V its bands continue those of the wall next to it.
3. Use `DrawTexturePro` with a source rectangle from the UVs times the texture size, wrap mode `TEXTURE_WRAP_REPEAT`, and an image flipped with `ImageFlipVertical`.
4. Take the fraction of each coordinate first, then `cell_x + fract(u) * cell_w`. This must happen per pixel in a shader; at the corners it is too late.
5. The second wall starts where the first ends, so its `offset.x` is the first wall's offset plus its length divided by `scale`.
6. Pegged to the top means V is measured from the top height: `v = (height - top) / scale + offset`. Pegged to the bottom subtracts `bottom` instead. Store a reference height in `wuv_t`.
7. Texture pixels divided by `scale`: a 64-pixel texture at scale 2 is 32 pixels per unit.
8. Where the sector mesh writes the four corners of a wall, fill the texture coordinates with `wall_uvs` using the same edge and heights.

## What you learned

- Wall V must come from world height so textures continue across steps.
- U comes from the edge length with an offset for alignment.
- Corner order is a contract between UVs and geometry.
- Flats project world xz, tiling seamlessly across cells.
- Scale is texel density and should be consistent.
- DOOM's pegging flags are this alignment made configurable.

## Next

[Lesson 0x6A - Doors as Sectors](chapter-0x6A-doors-as-sectors.md): real doors that change sector heights and open the geometry.
