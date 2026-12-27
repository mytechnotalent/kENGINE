# Lesson 0x59 - Sprites in 3D

> **Before you start:** [Lesson 0x58 - Raycasting Renderer](chapter-0x58-raycasting-renderer.md)
>
> **Goal:** put billboard sprites into the raycaster's world. Keep a wall distance per screen column, project each sprite into the view, sort far to near, and clip each sprite column against the wall behind it. The projection, sorting and visibility are tested.
>
> **Files:** [`lessons/0x59-sprites-in-3d/`](../lessons/0x59-sprites-in-3d/)

Controls: `WASD` move, arrow keys turn, `Esc` exits.

By the end you will be able to explain the per-column depth buffer, how a billboard projects into the raycaster's view, why sprites sort far to near, and how per-column clipping makes sprites hide behind walls.

## What you need

- Lessons `0x45` (sorting) and `0x58` (raycaster) finished
- `clang-format` for the format check

## The missing piece

`0x58` rendered walls into columns but kept no memory of how far each column's wall was. Sprites need exactly that: to draw an enemy behind a wall, the renderer must know the wall in that column is nearer.

So the column loop stores its perpendicular distance:

```c
depth[x] = perp;
```

One float per screen column - a 1D depth buffer, which is all a column raycaster needs.

## Projecting a billboard

A sprite is a point in the map with a size. Relative to the eye:

```
rel     = pos - eye
depth   = dot(rel, forward)      distance along the view axis
side    = dot(rel, right)        offset across the view
```

Then, by similar triangles:

```
unit     = width / (2 * tan(fov/2)) / depth      pixels per map unit
screen_x = width/2 + side * unit
height   = size * unit
```

The center column at side 0, right of center for positive side (which, facing east in y-down coordinates, is +y), and the height shrinks with distance. `unit` is the same scale the walls use (`0x58`), so a sprite of size 1 is exactly as tall as a wall at the same distance.

Where is the floor? The eye is in the middle of the wall height, 0.5 units above the ground. So the floor at that depth is `0.5 * unit` below the horizon, and the center of a sprite that stands on it is `0.5 - size / 2` units below the horizon:

```
screen_y = screen_height/2 + (0.5 - size/2) * unit
```

Example: size 0.8 at depth 4. `unit = 693 / 4 = 173` pixels. The sprite is `0.8 * 173 = 139` pixels tall, its center is at `225 + 0.1 * 173 = 242`, and its lowest point at `242 + 69 = 311`. The wall there also ends at `225 + 87 = 312`: the difference is rounding.

Points with `depth <= 0` are behind the eye and rejected - projecting them would place a mirrored ghost on screen.

This is the same division as `0x1D`'s camera and `0x55`'s labels, specialized to the raycaster's flat view.

## Sorting

Opaque walls can draw in any order thanks to the column buffer, but alpha-blended sprites cannot - the classic problem from `0x45`. Sprites are sorted far to near so nearer ones paint over farther ones.

The sort is stable insertion by descending depth, and the depth is recomputed every frame from the camera position because the player moves.

## Per-column clipping

For each sprite column:

```c
bool column_visible(const float *depth, int column, float sprite_dist) {
  return sprite_dist < depth[column];
}
```

If the wall is nearer (`depth <= sprite_dist`), skip the column - the sprite is behind it. Strict `<` means a sprite exactly at the wall is hidden.

Combined with far-to-near sorting, this gives correct occlusion between sprites and walls, and between sprites and each other.

## Drawing a sprite

The sprite is a disc: for each column in its horizontal span, the vertical half-extent follows the circle equation:

```c
float dx = (x - center) / half;
float hh = half * sqrtf(1 - dx * dx);
DrawRectangle(x, screen_y - hh, 1, 2 * hh, color);
```

Columns near the center are tall, edges short - a round blob made of 1-pixel strips. Swap `DrawRectangle` for a textured strip and you have a textured sprite.

The whole thing is shaded by distance (mixed toward black, still opaque) so far sprites dim like far walls.

## What is missing

- **Textured sprites:** draw a texture column instead of a solid strip.
- **Rotation frames:** choose the picture by the viewing angle (`0x50`).
- **Floor and ceiling casting:** texture the ground and sky.
- **Transparency:** alpha-test texels instead of solid discs.

## New words

| Word | Meaning |
| --- | --- |
| billboard | camera-facing sprite |
| depth buffer | per-column wall distance |
| projection | world offset to screen position by division |
| perspective divide | dividing by depth |
| painter's order | far to near |
| stable sort | equal depths keep their order |
| per-column clipping | hiding sprite columns behind walls |
| horizon | the vertical center of the view |
| alpha test | discarding transparent texels |
| rotation frames | different images per viewing angle |

## The code

```
src/
  main.c      <- entry point
  game.c      <- map, walls, sprites and minimap
  game.h
  bsprites.c  <- projection, sorting and column visibility
  bsprites.h
  raycaster.c <- DDA grid cast, reused from 0x58
  raycaster.h
tests/
  bsprites_test.c <- center, sides, behind, distance, sort, column
```

`raycaster.c/.h` are identical to Lesson `0x58` and are not repeated here.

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
// src/bsprites.h
#ifndef BSPRITES_H
#define BSPRITES_H

#include "raylib.h"
#include <stdbool.h>

// Maximum billboards.
#define BILL_MAX 64

/**
 * @brief Tan of half the field of view, matching 0x58's 60 degrees.
 */
#define FOV_TAN 0.577350f

/**
 * @brief One billboard
 */
typedef struct {
  Vector2 pos; // World position.
  float size;  // World size in map units.
  float dist;  // Filled by the sorter.
  Color color; // Fill.
} billboard_t;

/**
 * @brief Where a billboard lands on screen
 */
typedef struct {
  float x;      // Center column.
  float y;      // Center row, so that the bottom rests on the floor.
  float height; // Screen height in pixels.
  float dist;   // Distance along the view axis.
  bool visible; // False when behind the eye.
} projected_t;

/**
 * @brief Project a billboard into the raycaster's screen
 *
 * @param pos world position
 * @param eye camera position
 * @param forward unit view direction
 * @param size world size in map units; walls are 1 unit tall
 * @param screen_w screen width in pixels
 * @param screen_h screen height in pixels
 * @return screen placement
 */
projected_t project_billboard(Vector2 pos, Vector2 eye, Vector2 forward,
                              float size, float screen_w, float screen_h);

/**
 * @brief Sort billboards far to near and fill their distances
 *
 * @param items billboards
 * @param n count
 * @param eye camera position
 * @param forward unit view direction
 * @return none
 */
void sort_billboards(billboard_t *items, int n, Vector2 eye, Vector2 forward);

/**
 * @brief Whether a sprite column is in front of the wall depth
 *
 * @param depth per-column wall distance
 * @param column column index
 * @param sprite_dist sprite distance along the view axis
 * @return true when the sprite is nearer than the wall
 */
bool column_visible(const float *depth, int column, float sprite_dist);

#endif // BSPRITES_H
```

```c
// src/bsprites.c
#include "bsprites.h"
#include "raycaster.h"
#include "raymath.h"

/**
 * @brief Distance of a point along the view axis
 *
 * @param pos world position
 * @param eye camera position
 * @param forward unit view direction
 * @return depth
 */
static float depth_of(Vector2 pos, Vector2 eye, Vector2 forward) {
  return Vector2DotProduct(Vector2Subtract(pos, eye), forward);
}

/**
 * @brief Screen column of a point
 *
 * @param pos world position
 * @param eye camera position
 * @param forward unit view direction
 * @param w screen width
 * @return column in pixels
 */
static float column_at(Vector2 pos, Vector2 eye, Vector2 forward, float w) {
  Vector2 right = {-forward.y, forward.x};
  float side = Vector2DotProduct(Vector2Subtract(pos, eye), right);
  return w * 0.5f + side / depth_of(pos, eye, forward) * (w * 0.5f) / FOV_TAN;
}

/**
 * @brief Turn a depth and a column into a full screen placement
 *
 * @param x center column
 * @param depth distance along the view axis
 * @param size world size
 * @param screen screen size in pixels
 * @return placement with the foot on the floor
 */
static projected_t place(float x, float depth, float size, Vector2 screen) {
  float unit = project_size(1.0f, depth, screen.x, FOV_TAN);
  float y = screen.y * 0.5f + (0.5f - size * 0.5f) * unit;
  return (projected_t){x, y, size * unit, depth, true};
}

projected_t project_billboard(Vector2 pos, Vector2 eye, Vector2 forward,
                              float size, float screen_w, float screen_h) {
  float depth = depth_of(pos, eye, forward);
  if (depth <= 0.05f)
    return (projected_t){0, 0, 0, depth, false};
  return place(column_at(pos, eye, forward, screen_w), depth, size,
               (Vector2){screen_w, screen_h});
}

/**
 * @brief Move one billboard into its sorted place, far first
 *
 * @param items billboards
 * @param i index to insert
 * @return none
 */
static void insert(billboard_t *items, int i) {
  billboard_t key = items[i];
  int j = i - 1;
  while (j >= 0 && items[j].dist < key.dist)
    items[j + 1] = items[j], --j;
  items[j + 1] = key;
}

void sort_billboards(billboard_t *items, int n, Vector2 eye, Vector2 forward) {
  for (int i = 0; i < n; ++i)
    items[i].dist = depth_of(items[i].pos, eye, forward);
  for (int i = 1; i < n; ++i)
    insert(items, i);
}

bool column_visible(const float *depth, int column, float sprite_dist) {
  return sprite_dist < depth[column];
}
```

```c
// src/game.c
#include "game.h"
#include "bsprites.h"
#include "raycaster.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Player speed and turn speed.
#define SPEED 4.0f
#define TURN 2.0f
// Maximum ray distance.
#define MAX_DIST 40.0f
// Billboards in the world.
#define BILL_COUNT 12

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
// Wall distance per column.
static float depth[SCREEN_W];
// Billboards.
static billboard_t billboards[BILL_COUNT];
// Billboard colors.
static const Color COLORS[] = {MAROON, ORANGE, DARKGREEN, DARKBLUE};

/**
 * @brief A random open cell position
 *
 * @param none
 * @return position
 */
static Vector2 free_pos(void) {
  Vector2 p;
  do
    p = (Vector2){(float)GetRandomValue(1, 18) + 0.5f,
                  (float)GetRandomValue(1, 12) + 0.5f};
  while (map_blocked(&grid, p));
  return p;
}

/**
 * @brief Place billboards in open cells
 *
 * @param none
 * @return none
 */
static void spawn(void) {
  for (int i = 0; i < BILL_COUNT; ++i)
    billboards[i] = (billboard_t){free_pos(), 0.8f, 0.0f, COLORS[i % 4]};
}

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
  Color c = h->side ? (Color){90, 65, 50, 255} : (Color){140, 105, 80, 255};
  return ColorLerp(BLACK, c, 1.0f / (1.0f + h->dist * 0.08f));
}

/**
 * @brief Draw a column and record its wall depth
 *
 * @param x column
 * @param hgt column height
 * @param perp perpendicular distance
 * @param c color
 * @return none
 */
static void blit(int x, float hgt, float perp, Color c) {
  depth[x] = perp;
  DrawRectangle(x, (int)(((float)SCREEN_H - hgt) / 2.0f), 1, (int)hgt, c);
}

/**
 * @brief Cast and draw one column
 *
 * @param x column
 * @return none
 */
static void draw_column(int x) {
  float mid = (float)x + 0.5f;
  Vector2 dir = column_ray(forward, mid, (float)SCREEN_W, FOV_TAN);
  hit_t h = cast_ray(&grid, player, dir, MAX_DIST);
  float hgt = project_size(1.0f, h.dist, (float)SCREEN_W, FOV_TAN);
  blit(x, hgt, h.dist, wall_color(&h));
}

/**
 * @brief Draw every column
 *
 * @param none
 * @return none
 */
static void draw_view(void) {
  for (int x = 0; x < SCREEN_W; ++x)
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
 * @brief Shade a sprite by distance
 *
 * @param c color
 * @param dist distance
 * @return shaded color
 */
static Color shade(Color c, float dist) {
  float k = 1.0f / (1.0f + dist * 0.1f);
  return ColorLerp(BLACK, c, k);
}

/**
 * @brief Draw one column of a sprite disc
 *
 * @param x column
 * @param p projection
 * @param c color
 * @return none
 */
static void draw_col(int x, const projected_t *p, Color c) {
  float half = p->height * 0.5f;
  float dx = ((float)x - p->x) / half;
  float hh = half * sqrtf(fmaxf(0.0f, 1.0f - dx * dx));
  DrawRectangle(x, (int)(p->y - hh), 1, (int)(2.0f * hh), c);
}

/**
 * @brief Draw the columns of a projected sprite
 *
 * @param p projection
 * @param c color
 * @return none
 */
static void draw_span(const projected_t *p, Color c) {
  for (int x = (int)(p->x - p->height / 2); x <= (int)(p->x + p->height / 2);
       ++x)
    if (x >= 0 && x < SCREEN_W && column_visible(depth, x, p->dist))
      draw_col(x, p, c);
}

/**
 * @brief Project and draw one billboard
 *
 * @param b billboard
 * @return none
 */
static void draw_sprite(const billboard_t *b) {
  projected_t p = project_billboard(b->pos, player, forward, b->size,
                                    (float)SCREEN_W, (float)SCREEN_H);
  if (p.visible)
    draw_span(&p, shade(b->color, p.dist));
}

/**
 * @brief Sort and draw every billboard
 *
 * @param none
 * @return none
 */
static void draw_sprites(void) {
  sort_billboards(billboards, BILL_COUNT, player, forward);
  for (int i = 0; i < BILL_COUNT; ++i)
    draw_sprite(&billboards[i]);
}

/**
 * @brief Draw a map position as a minimap dot
 *
 * @param p position
 * @param r radius
 * @param c color
 * @return none
 */
static void dot(Vector2 p, float r, Color c) {
  DrawCircleV((Vector2){10 + p.x * 8, 10 + p.y * 8}, r, c);
}

/**
 * @brief Draw the walls on the minimap
 *
 * @param none
 * @return none
 */
static void draw_walls(void) {
  for (int y = 0; y < grid.height; ++y)
    for (int x = 0; x < grid.width; ++x)
      if (grid.rows[y][x] == '#')
        DrawRectangle(10 + x * 8, 10 + y * 8, 8, 8, DARKGRAY);
}

/**
 * @brief Draw the map, the player and the billboards
 *
 * @param none
 * @return none
 */
static void draw_minimap(void) {
  draw_walls();
  dot(player, 3, MAROON);
  for (int i = 0; i < BILL_COUNT; ++i)
    dot(billboards[i].pos, 2, billboards[i].color);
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
 * @brief Draw the world, the sprites and the minimap
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  draw_world();
  draw_sprites();
  draw_minimap();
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
  draw_scene();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x59: Sprites in 3D");
  spawn();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x59-sprites-in-3d
make run
```

Walk around: the colored discs are hidden behind walls column by column and overlap each other correctly, far ones first. The minimap shows where they are.

## Line by line

### `billboard_t` and `projected_t`

World data (position, size, color) and the projection (center column, height, distance, visible). The `dist` field is filled by the sorter so drawing can use it for clipping and shading.

### `depth_of`

The view-axis distance - the same dot product as `0x46`'s plane distances and `0x58`'s perpendicular correction.

### `column_at`

Right vector from forward (in y-down coordinates), side offset, then `side/depth` scaled by the screen half-width over the half-extent tangent. The perspective divide in one line.

### `place` and `project_billboard`

Depth, reject behind, find the column. Then `place` asks `project_size(1, ...)` from the raycaster for the pixels per map unit and derives the center row and the height from it.

### `insert` and `sort_billboards`

Distances first, then a stable insertion sort with a strict comparison for far-first order.

### `column_visible`

One comparison against the column's wall depth - the entire occlusion test.

### `free_pos` and `spawn`

A random open cell, plus 0.5 to stand in its center. Whole numbers are cell *corners*, so without the 0.5 half of a disc could stick in a wall.

### `move_player`, `turn`, `update`

The movement from `0x58`, with `map_slide` for the collision.

### `blit` and `draw_column`

The wall column and, crucially, `depth[x] = perp`, the distance from `cast_ray` - the 1D depth buffer the sprites read.

### `shade`, `draw_col`, `draw_span`, `draw_sprite`, `draw_sprites`

The disc column from the circle equation, clipped per column, drawn from sorted list order.

### `draw_minimap` and `draw`

The map with sprite dots, and the frame: world, sprites, minimap, HUD.

## Under the hood

- **Per-column depth** is enough because a column raycaster has no variation in depth within a wall column - one wall segment per column.
- **DOOM's sprite clipping** works the same way with visplanes and a per-column clip list, plus sprite rotation frames.
- **Alpha versus depth buffer.** Opaque sprites could draw in any order with depth testing; translucent ones need the painter's order, which the sort provides. Additive blending would be order-independent.
- **Sprite anchoring.** Real sprites stand on the floor: the center row is `horizon + (0.5 - size/2) * unit`. A flying monster at height `z` above the floor is `z * unit` pixels higher.
- **Animation and rotation.** The image changes with animation time and viewing angle (`0x38`, `0x50`); the quad math stays.
- **Textured sprites** replace the solid strip with a texture column scaled to the column height.
- **Sprite-to-sprite occlusion** comes free from the sort plus the depth buffer only if nearer sprites also update `depth` - our version relies purely on draw order, which is correct for uniform painting.
- **Performance.** 12 sprites x hundreds of columns x 800 rays - still trivial; real engines draw thousands of sprites with the same loop.

## Testing

`make test` runs `tests/bsprites_test.c` against the real `bsprites.c`:

- a sprite straight ahead centers at 400 with positive height
- +y maps right and -y left when facing east (y-down convention)
- behind the eye is not visible
- a sprite of size 1 is as tall as a wall at the same distance, and a smaller one stands on the floor
- distance shrinks height and pulls the sprite toward the center (similar triangles)
- sorting is far to near
- a column hides sprites at or beyond the wall distance

The similar-triangles test is the one that pins the perspective divide, and the column test pins the occlusion comparison.

## Common mistakes

- **No depth buffer.** Sprites draw over walls.
- **Sorting near to far.** Near sprites are painted over by far ones.
- **An unstable sort.** Flicker between equal distances.
- **Using `<=` for column visibility.** A sprite exactly at the wall shows through.
- **Forgetting to reject behind-camera sprites.** Mirrored ghosts.
- **Different scales for walls and sprites.** The sprite grows or shrinks against the wall next to it as you walk.
- **Anchoring at the horizon for floor objects.** They float.
- **Stale depth between frames.** It is refilled every frame by the wall pass.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The discs stand on the floor and never hang in the air.
- Half hidden behind a corner, a disc is cut in a straight vertical line.
- Next to a wall, a disc of size 0.8 is a little shorter than the wall at every distance.
- `make test` passes.

## Exercises

1. Texture the sprites with a generated image.
2. Let the sprites float up and down above the floor.
3. Add rotation frames from `0x50`.
4. Animate the sprite with a frame timer.
5. Draw sprite shadows on the floor.
6. Test sprite-to-sprite occlusion with a moving pair.
7. Add additive blending for glowing sprites.
8. Compare sorted and unsorted sprites visually.

## Answers

1. Copy one texel column per screen column with `DrawTexturePro`. The source column is `(x - left) / height * texture_width`.
2. Subtract `(0.2 + 0.1 * sinf(time * 3)) * unit` from `p.y`, with `unit = p.height / size`.
3. Give each billboard a facing angle and call `rotation_frame` with the angle from the sprite to the player.
4. Advance a timer by `dt` and use `(int)(timer * 8) % frames` as the frame.
5. Draw a flat dark ellipse at the foot row `p.y + p.height / 2` before the sprite, with the same column test.
6. Let two billboards circle each other. The far one is always painted first, so the near one covers it.
7. Wrap the drawing in `BeginBlendMode(BLEND_ADDITIVE)`. The order of glowing sprites then makes no difference.
8. Remove the sort call. Far discs appear in front of near ones, depending on the array order.

## What you learned

- A per-column depth buffer is the raycaster's occlusion memory.
- Billboards project with a dot product for depth and a perspective divide for position and height.
- Sprites sort far to near because alpha blending is order-dependent.
- Per-column clipping against wall depth hides sprites behind walls.
- The disc column comes from the circle equation; a texture column replaces it for real sprites.
- Anchoring, animation and rotation frames are the next layers on the same math.

## Next

[Lesson 0x5A - Door and Lift Animation](chapter-0x5A-door-and-lift-animation.md): moving sectors, timed doors and the state machine behind them.
