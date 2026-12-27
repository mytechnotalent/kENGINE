# Lesson 0x58 - Raycasting Renderer

> **Before you start:** [Lesson 0x57 - Camera Transitions](chapter-0x57-camera-transitions.md)
>
> **Goal:** render a first-person view of a 2D grid the classic way - one ray per screen column, DDA traversal to the wall, perpendicular distance to size the column, and a shaded wall strip. The grid cast is tested against a hand-built map.
>
> **Files:** [`lessons/0x58-raycasting-renderer/`](../lessons/0x58-raycasting-renderer/)

Controls: `WASD` move, arrow keys turn, `Esc` exits.

By the end you will be able to explain the raycasting trick, how DDA walks a grid exactly, why the raw ray distance needs a fisheye correction, how a wall's height comes from its distance, and what separates this from DOOM's sector renderer.

## What you need

- Lesson `0x57` finished, with `0x36` (grids) and `0x48` (rays) fresh
- `clang-format` for the format check

## The trick

The world is a 2D grid of solid and open cells. For each column of the screen, cast one ray from the player through that column's angle. The distance to the wall gives the column's height:

```
wall_height = wall_size / distance * screen_width / (2 * tan(fov / 2))
```

The last factor turns map units into pixels. With an 800-pixel window and a 60-degree view it is `800 / (2 * 0.577) = 693`. A wall that is 1 unit tall and 4 units away is `693 / 4 = 173` pixels tall. Using the same factor for width and height keeps a square wall square.

Near walls are tall, far walls short, and the result reads as 3D - the perspective is exact for vertical walls on a level floor and ceiling. Wolfenstein 3D did exactly this, and it runs in software at hundreds of columns per frame.

```
one ray per column   ->   one vertical strip per column
```

## DDA: walking the grid

Stepping the ray by a small epsilon would miss corners, double-hit cells and depend on step size. **DDA** (digital differential analyzer) instead jumps from cell boundary to cell boundary:

```
each cell: step in whichever axis boundary is nearer
  x boundary distance: sx, increases by dx per x step
  y boundary distance: sy, increases by dy per y step
  dx = |1 / dir.x|
```

At each step the ray is exactly on a cell boundary of one axis and inside the other, so no cell is skipped. The cost is one cell per iteration - at most the map's diagonal.

The direction decides the step sign, and the initial distance to the first boundary comes from the fractional start position:

```
step_x = dir.x < 0 ? -1 : 1
sx = (dir.x < 0 ? origin.x - cell.x : cell.x + 1 - origin.x) * dx
```

## Distance and texture coordinate

When the loop stops on a solid cell:

```
dist = side ? sy - dy : sx - dx
```

The boundary distance minus one step is where the ray entered the cell - the wall's face.

The texture coordinate is the position along the wall at that point:

```
wall_x = side ? origin.x + dist * dir.x : origin.y + dist * dir.y
tex    = wall_x - floor(wall_x)
```

One axis is fixed at the wall; the other varies. The fractional part is `0..1` across the wall cell, ready to index a texture column.

## The fisheye

Raw distances are radial: measured from the eye along the slanted ray. For a flat wall straight ahead, the center column is closest and the edge columns are farther. The wall would be tallest in the middle and shrink toward both sides, like a picture on a ball. That is the **fisheye** effect. The fix is the perpendicular distance, measured straight ahead:

```
perp = dist * cos(angle_offset)
```

We get it without a cosine. Picture a flat screen 1 unit in front of the eye. Each column is a point on that screen, evenly spaced from `-tan(fov / 2)` to `+tan(fov / 2)`:

```
cam = (2 * x / width - 1) * tan(fov / 2)
ray = forward + right * cam
```

Every such ray moves exactly 1 unit forward for each length of itself. The DDA counts in lengths of the ray, so its distance *is* the perpendicular distance.

Example: at column 600 of 800, `cam = (1.5 - 1) * 0.577 = 0.289`. Facing +x the ray is `(1, 0.289)`. A wall 2.5 units ahead is hit after 2.5 ray lengths, the same number as in the middle column.

Why not turn the ray by an equal *angle* per column? The screen is flat, not round. Equal angles are not equally spaced on it, so straight things would still look slightly bent and wrong in width, even with the cosine.

This is the same projection issue as `0x46`'s frustum and `0x1D`'s camera: what you want is the distance along the view direction, not the ray.

## Drawing

- Ceiling: a rectangle on the top half.
- Floor: a rectangle on the bottom half.
- For each column: height from the distance, centered vertically, drawn as a strip.
- Shade by side (y walls darker than x walls) and darken with distance.

Columns are 2 pixels wide, so 400 casts per frame at 800 wide - trivial.

## Movement and collision

WASD moves along the facing direction and its perpendicular. `map_slide` tries each axis separately against `map_blocked`, which is true for solid cells and outside the map. So you slide along walls (`0x1E`, `0x3B`).

Turning rotates the forward vector.

## What this is not

- No vertical look, no jumping - the camera is a point on the floor plane.
- Walls are full-height and one texture each - DOOM has sectors with variable floor and ceiling heights, upper/lower textures and BSP sorting.
- No floor or ceiling texturing - that is floor casting, an exercise.
- No sprites yet - they come with the depth buffer in a later lesson.

Still, it is a genuine first-person renderer in a few hundred lines, and the DDA is the same one used for grid picking and line-of-sight in 2D games.

## New words

| Word | Meaning |
| --- | --- |
| raycasting | one ray per screen column sizing a wall strip |
| DDA | jumping cell to cell along a ray |
| side distance | distance to the next cell boundary | 
| perpendicular distance | distance along the view axis, fisheye-free |
| wall height | wall size divided by distance, in pixels |
| texture coordinate | position along the wall, 0..1 |
| side | which wall face was hit, x or y |
| minimap | top-down view of the grid and player |
| sector renderer | DOOM's variable-height successor |
| floor casting | texturing floors and ceilings by ray |

## The code

```
src/
  main.c      <- entry point
  game.c      <- map, player, columns and minimap
  game.h
  raycaster.c <- DDA and hit information
  raycaster.h
tests/
  raycaster_test.c <- axes, backwards, diagonal, distance limit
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
// src/raycaster.h
#ifndef RAYCASTER_H
#define RAYCASTER_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief A grid map, '#' solid
 */
typedef struct {
  int width;               // Columns.
  int height;              // Rows.
  const char *const *rows; // Row strings.
} mapgrid_t;

/**
 * @brief One wall hit
 */
typedef struct {
  float dist; // Distance along the ray, in direction units.
  float tex;  // Texture x in 0..1.
  int x, y;   // Cell hit.
  int side;   // 0 for an x wall, 1 for a y wall.
  bool hit;   // False when the ray reached the limit.
} hit_t;

/**
 * @brief Cast one ray through the grid
 *
 * Outside the map counts as solid.
 *
 * @param g map
 * @param origin ray start, in map units
 * @param dir direction; the distance counts lengths of this vector
 * @param max maximum distance
 * @return hit information
 */
hit_t cast_ray(const mapgrid_t *g, Vector2 origin, Vector2 dir, float max);

/**
 * @brief Direction of the ray through one screen column
 *
 * @param forward unit view direction
 * @param x column, plus 0.5 for its center
 * @param width screen width in pixels
 * @param tan_half tangent of half the field of view
 * @return direction with length 1 along the view axis
 */
Vector2 column_ray(Vector2 forward, float x, float width, float tan_half);

/**
 * @brief Screen size of an object
 *
 * @param size height in map units
 * @param dist distance along the view axis
 * @param width screen width in pixels
 * @param tan_half tangent of half the field of view
 * @return size in pixels
 */
float project_size(float size, float dist, float width, float tan_half);

/**
 * @brief Whether a position is inside a wall
 *
 * @param g map
 * @param p position in map units
 * @return true in solid cells and outside the map
 */
bool map_blocked(const mapgrid_t *g, Vector2 p);

/**
 * @brief Move along both axes, one after the other, and stop at walls
 *
 * @param g map
 * @param p start position
 * @param step wanted movement
 * @return new position
 */
Vector2 map_slide(const mapgrid_t *g, Vector2 p, Vector2 step);

#endif // RAYCASTER_H
```

```c
// src/raycaster.c
#include "raycaster.h"
#include <math.h>

/**
 * @brief DDA traversal state
 */
typedef struct {
  int x, y;           // Cell.
  int step_x, step_y; // Steps per axis.
  int side;           // Side of the last step.
  float dx, dy;       // Distance per cell.
  float sx, sy;       // Distance to the next boundary.
} dda_t;

/**
 * @brief Whether a cell is solid, outside counts
 *
 * @param g map
 * @param x column
 * @param y row
 * @return true when solid
 */
static bool solid(const mapgrid_t *g, int x, int y) {
  if (x < 0 || y < 0 || x >= g->width || y >= g->height)
    return true;
  return g->rows[y][x] == '#';
}

/**
 * @brief Set up a traversal
 *
 * @param d state
 * @param o origin
 * @param dir unit direction
 * @return none
 */
static void dda_init(dda_t *d, Vector2 o, Vector2 dir) {
  d->x = (int)floorf(o.x), d->y = (int)floorf(o.y);
  d->dx = fabsf(1.0f / dir.x), d->dy = fabsf(1.0f / dir.y);
  d->step_x = dir.x < 0 ? -1 : 1, d->step_y = dir.y < 0 ? -1 : 1;
  d->sx = (dir.x < 0 ? o.x - (float)d->x : (float)(d->x + 1) - o.x) * d->dx;
  d->sy = (dir.y < 0 ? o.y - (float)d->y : (float)(d->y + 1) - o.y) * d->dy;
  d->side = 0;
}

/**
 * @brief Step to the next cell boundary
 *
 * @param d state
 * @return none
 */
static void dda_step(dda_t *d) {
  if (d->sy < d->sx)
    d->y += d->step_y, d->sy += d->dy, d->side = 1;
  else
    d->x += d->step_x, d->sx += d->dx, d->side = 0;
}

/**
 * @brief Fractional position along the hit wall
 *
 * @param o origin
 * @param dir direction
 * @param h hit with distance and side set
 * @return 0..1 texture coordinate
 */
static float wall_texture(Vector2 o, Vector2 dir, const hit_t *h) {
  float wall = h->side ? o.x + h->dist * dir.x : o.y + h->dist * dir.y;
  return wall - floorf(wall);
}

/**
 * @brief Build the hit from the final state
 *
 * @param d state
 * @param o origin
 * @param dir direction
 * @param g map
 * @return hit
 */
static hit_t finish(const dda_t *d, Vector2 o, Vector2 dir,
                    const mapgrid_t *g) {
  hit_t h = {0};
  h.x = d->x, h.y = d->y, h.side = d->side, h.hit = solid(g, d->x, d->y);
  h.dist = d->side ? d->sy - d->dy : d->sx - d->dx;
  h.tex = wall_texture(o, dir, &h);
  return h;
}

hit_t cast_ray(const mapgrid_t *g, Vector2 origin, Vector2 dir, float max) {
  dda_t d;
  dda_init(&d, origin, dir);
  while (!solid(g, d.x, d.y) && fminf(d.sx, d.sy) < max)
    dda_step(&d);
  return finish(&d, origin, dir, g);
}

Vector2 column_ray(Vector2 forward, float x, float width, float tan_half) {
  float cam = (2.0f * x / width - 1.0f) * tan_half;
  return (Vector2){forward.x - forward.y * cam, forward.y + forward.x * cam};
}

float project_size(float size, float dist, float width, float tan_half) {
  return size / fmaxf(dist, 0.01f) * width / (2.0f * tan_half);
}

bool map_blocked(const mapgrid_t *g, Vector2 p) {
  return solid(g, (int)floorf(p.x), (int)floorf(p.y));
}

Vector2 map_slide(const mapgrid_t *g, Vector2 p, Vector2 step) {
  Vector2 x = {p.x + step.x, p.y};
  p = map_blocked(g, x) ? p : x;
  Vector2 y = {p.x, p.y + step.y};
  return map_blocked(g, y) ? p : y;
}
```

```c
// src/game.c
#include "game.h"
#include "raycaster.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Tangent of half the 60 degree field of view.
#define TAN_HALF 0.577350f
// Pixel width of one column.
#define STEP 2
// Player speed in units per second and turn speed.
#define SPEED 4.0f
#define TURN 2.0f
// Maximum ray distance.
#define MAX_DIST 40.0f

// The level: '#' is solid.
static const char *const LEVEL[] = {
    "####################", "#..................#", "#..##..####..##....#",
    "#..................#", "#....#......#......#", "#....#..##..#......#",
    "#.......##.........#", "#..................#", "#..###......###....#",
    "#..................#", "#......####........#", "#..................#",
    "#..................#", "####################",
};
// Grid over the level.
static const mapgrid_t grid = {20, 14, LEVEL};
// Player position and facing.
static Vector2 player = {1.5f, 1.5f};
static Vector2 forward = {1.0f, 0.0f};

/**
 * @brief Move and strafe with WASD
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void move_player(float dt) {
  float m = (float)(IsKeyDown(KEY_W) - IsKeyDown(KEY_S)) * SPEED * dt;
  float s = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)) * SPEED * dt;
  Vector2 step = {forward.x * m - forward.y * s, forward.y * m + forward.x * s};
  player = map_slide(&grid, player, step);
}

/**
 * @brief Turn with the arrow keys
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void turn(float dt) {
  float a = (float)(IsKeyDown(KEY_RIGHT) - IsKeyDown(KEY_LEFT)) * TURN * dt;
  forward = Vector2Rotate(forward, a);
}

/**
 * @brief Read the keys and move
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  move_player(dt);
  turn(dt);
}

/**
 * @brief Shade a wall hit by side and distance
 *
 * @param h hit
 * @return fill color
 */
static Color wall_color(const hit_t *h) {
  Color c = h->side ? (Color){110, 80, 60, 255} : (Color){160, 120, 90, 255};
  float k = 1.0f / (1.0f + h->dist * 0.08f);
  return ColorLerp(BLACK, c, k);
}

/**
 * @brief Draw one screen column
 *
 * @param x column
 * @return none
 */
static void draw_column(int x) {
  float mid = (float)x + STEP / 2.0f;
  Vector2 dir = column_ray(forward, mid, (float)SCREEN_W, TAN_HALF);
  hit_t h = cast_ray(&grid, player, dir, MAX_DIST);
  float hgt = project_size(1.0f, h.dist, (float)SCREEN_W, TAN_HALF);
  DrawRectangle(x, (int)(((float)SCREEN_H - hgt) / 2.0f), STEP, (int)hgt,
                wall_color(&h));
}

/**
 * @brief Draw every column
 *
 * @param none
 * @return none
 */
static void draw_view(void) {
  for (int x = 0; x < SCREEN_W; x += STEP)
    draw_column(x);
}

/**
 * @brief Draw the ceiling, floor and walls
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  DrawRectangle(0, 0, SCREEN_W, SCREEN_H / 2, SKYBLUE);
  DrawRectangle(0, SCREEN_H / 2, SCREEN_W, SCREEN_H / 2, DARKGRAY);
  draw_view();
}

/**
 * @brief Draw the map and the player in the corner
 *
 * @param none
 * @return none
 */
static void draw_minimap(void) {
  for (int y = 0; y < grid.height; ++y)
    for (int x = 0; x < grid.width; ++x)
      if (grid.rows[y][x] == '#')
        DrawRectangle(10 + x * 8, 10 + y * 8, 8, 8, DARKGRAY);
  DrawCircleV((Vector2){10 + player.x * 8, 10 + player.y * 8}, 3, MAROON);
}

/**
 * @brief Draw the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText("WASD move   arrows turn   Esc quit", 10, SCREEN_H - 24, 16,
           RAYWHITE);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(BLACK);
  draw_world();
  draw_minimap();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x58: Raycasting");
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x58-raycasting-renderer
make run
```

Walk with `WASD`, turn with the arrows. The minimap shows where you are.

## Line by line

### `mapgrid_t` and `hit_t`

The map is rows of `#` and `.`; the hit carries everything the renderer needs: distance, texture coordinate, cell, side and whether anything was hit.

### `dda_t`

The traversal state: current cell, step signs, distances per cell, distance to the next boundary on each axis, and which side was crossed.

### `solid`

Bounds first - outside is solid, so rays cannot leave the map.

### `dda_init`

Cell from the floor of the position, per-axis cell size, step signs, and the distance to the first boundary computed from the fraction into the cell. Division by zero gives `inf`, which behaves: that axis never becomes the nearer one.

### `dda_step`

Compare the two boundary distances, advance the smaller axis, add its cell size, record the side. The comparison `sy < sx` means ties go to x - a detail the diagonal test pins.

### `finish`

Distance is the boundary distance minus one cell (where the ray entered), the texture coordinate comes from the wall position, and `hit` says whether the loop stopped at a wall or at the distance limit.

### `cast_ray`

Initialize, step while the cell is open and the nearer boundary is within range, finish. The `fminf` is essential: with one axis at `inf`, requiring both below the limit would stop immediately - the bug the first test caught.

### `column_ray` and `project_size`

`(-forward.y, forward.x)` is the direction to the right, because y grows downward on the map. `column_ray` adds `cam` times that to `forward`. `project_size` is the formula from "The trick"; `fmaxf` stops a division by zero when the eye touches a wall.

### `map_blocked` and `map_slide`

Axis-separated collision: try x alone, keep it if the destination is free, then try y from there. Sliding, as in `0x1E`. Both tries pass a whole point, x first and y second. A helper that receives "one axis and the other" is easy to call with the two swapped, and then the player is stopped by walls from the mirrored map.

### `move_player` and `turn`

Forward and strafe from WASD combined with the facing vector; turning rotates it.

### `wall_color`

Side shading (x walls lighter) times a distance factor - a cheap depth cue. `ColorLerp(BLACK, c, k)` mixes toward black and keeps the wall opaque. `Fade` would lower the alpha instead, and the sky and floor would shine through the wall.

### `draw_column`

Center of the 2-pixel strip, ray, hit, height, centered strip.

### `draw_view`, `draw_world`, `draw_minimap`, `draw_hud`

Columns, ceiling/floor, the top-down map, and the hints.

## Under the hood

- **Wolfenstein versus DOOM.** Wolfenstein's walls are one height on a square grid - exactly this renderer. DOOM added sectors with variable floor and ceiling heights, upper and lower textures, and BSP tree sorting, drawn with the same column-by-column idea.
- **Per-column perspective.** One depth per column means the texture can be sampled with a single scale - no per-pixel perspective correction is needed within a column, which is why the technique is so cheap.
- **Texture mapping.** The `tex` coordinate indexes a texture column; drawing it means a vertical texture loop per column, an exercise here.
- **Sprites.** Draw them after walls, one per column, using the wall distance buffer to clip - the classic approach.
- **Floor casting.** For each row below the horizon, cast a row ray to find the floor point and texture it - the next visual step.
- **Fish-eye math.** `perp = dist * cos(offset)` equals `dot(dist * dir, forward)` - projection onto the view axis. For our rays `dot(dir, forward)` is always 1, so nothing has to be corrected.
- **DDA robustness.** `inf` distances, ties, and rays starting exactly on a boundary are the edge cases; `floorf` for negative coordinates matters (`0x36`).
- **Performance.** One cast per 2-pixel column at 800 wide is 400 rays, each crossing a handful of cells - well under a millisecond.

## Testing

`make test` runs `tests/raycaster_test.c` against the real `raycaster.c` on a 5x5 room:

- rays along +x, +y, -x, -y hit the walls at the expected distances (2.5 and 0.5) with the expected side and texture coordinate 0.5
- a 45-degree ray hits the corner at `x = 4` on the x side, at `2.5 / sin(45)` distance, because ties step x first
- a maximum shorter than the wall reports no hit
- sliding tests x against columns and y against rows, and keeps the free axis
- column rays keep a length of 1 along the view, and a flat wall has distance 2.5 in every column
- doubling the distance halves the size on screen

The axis rays caught the `inf` bug; the diagonal pins the tie-break.

## Common mistakes

- **Stepping by an epsilon.** Skips cells and depends on the step size.
- **Requiring both boundary distances below the limit.** Breaks for axis-aligned rays.
- **No fisheye correction.** Flat walls bulge toward you in the middle.
- **Normalizing the column ray.** The distance becomes radial again, and the fisheye is back.
- **Using the entry cell's center distance.** The boundary distance is what the DDA gives.
- **Texture coordinate from the wrong axis.** Walls shimmer or flip.
- **Truncating instead of flooring negative coordinates.** Wrong cells.
- **Outside treated as open.** Rays run forever.
- **No collision on movement.** Walk through walls.
- **Assuming one depth across a column.** Correct for vertical walls, wrong for floors.

## Checkpoint

Before moving on, check that you can say yes to each line:

- A long wall seen from the front has a straight top and bottom edge.
- Walls in the distance get darker, and never show the sky through them.
- You can compute a wall height: 693 pixels divided by the distance.
- `make test` passes.

## Exercises

1. Texture the walls from the `tex` coordinate and a generated brick image.
2. Add floor and ceiling casting.
3. Add billboard sprites with the per-column depth buffer.
4. Add variable wall heights (a sector-lite map).
5. Add a head bob and vertical look offset.
6. Add mouse look.
7. Compare DDA distances with a brute-force small-step ray.
8. Measure the time of all casts with 400 and with 800 columns.

## Answers

1. Draw a 64x64 brick texture with `DrawTexturePro`, using a source 1 texel wide at `(int)(h.tex * 64)` and the wall strip as destination.
2. For a row `y` below the middle, the floor distance is `0.5 * 693 / (y - 225)`. Step along that row between the left and right column rays and read the floor texture.
3. Lesson `0x59` does this: store the distance of each column and compare it with the sprite distance.
4. Store a height per cell and let the ray continue behind low walls. Draw from far to near so near walls cover far ones.
5. Add an offset to the horizon row 225 for the ceiling, the floor and all strips. Use `sinf(time * 10) * 4` while walking.
6. Turn by `GetMouseDelta().x * 0.003` after `DisableCursor()`.
7. Walk the ray in steps of 0.001 and stop in the first solid cell. Both distances agree to about 0.001, but the loop takes thousands of steps instead of a few.
8. Take `GetTime()` before and after `draw_view`. The time doubles with the columns, because each column costs one cast.

## What you learned

- Raycasting draws a 3D-looking scene from a 2D grid, one ray per column.
- DDA steps exactly between cell boundaries using per-axis distances.
- The hit's distance, side and fractional wall coordinate come out of the traversal.
- Perpendicular distance (the cosine correction) removes the fisheye.
- Column height is screen height over distance; shading sells depth.
- Axis-separated movement gives wall sliding.
- This is Wolfenstein's renderer; DOOM's sectors extend it.

## Next

[Lesson 0x59 - Sprites in 3D](chapter-0x59-sprites-in-3d.md): billboards sorted by depth in the raycaster's world.
