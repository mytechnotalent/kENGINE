# Lesson 0x1E - First 3D Scene

> **Before you start:** [Lesson 0x1D - The 3D Camera](chapter-0x1D-3d-camera.md)
>
> **Goal:** build a real 3D room from a text map, walk through it with a first-person camera, and collide with the walls using axis-separated movement that slides along them.
>
> **Files:** [`lessons/0x1E-first-3d-scene/`](../lessons/0x1E-first-3d-scene/)

Controls: `WASD` move, arrow keys look, `Esc` exits.

By the end you will be able to explain how a grid map becomes 3D geometry, how a square collides with solid cells, why collision is resolved one axis at a time, why sliding matters, and why a fast object can tunnel through a wall.

## What you need

- Lesson `0x1D` finished
- `clang-format` for the format check

## From a camera to a world

`0x1D` gave us an eye and an empty grid. Now there is a world: walls, a floor, a goal, and a player who cannot walk through walls.

The world comes from data - a text map:

```
############
#..........#
#..##......#
#..##..###.#
#......#...#
#..#...#...#
#..#.......#
#..........#
############
```

`#` is a wall, `.` is floor. One character per cell, one line per row. Text maps are easy to edit, diff in git, and parse in a dozen lines - a real technique used by prototypes and roguelikes. The Tiled loader from `0x1B` does the same job for bigger levels; exercise 8 puts it in.

The grid is 12 columns by 9 rows, and each cell is one world unit.

## Cells and world coordinates

A cell `(x, y)` covers the square from `(x, y)` to `(x+1, y+1)` in the map plane. Its center is `(x + 0.5, y + 0.5)`.

In 3D the map plane becomes the xz floor: map `x` is world `x`, map `y` is world `z`, and height is world `y`.

```
map (column, row)          world (x, y-height, z)
+---+---+---+             y
|0,0|1,0|2,0|             ^
+---+---+---+             |
|0,1|1,1|2,1|             +----> x
+---+---+---+            /
                          z
```

A wall cell becomes a cube: center `(x + 0.5, height/2, y + 0.5)`, size `1 x height x 1`. The floor is one big plane under everything.

```
static const grid_t grid = {12, 9, LEVEL};
```

`grid_t` holds the size and a pointer to the row strings. It does not own them - they are string literals in the binary.

## Collision: a square against cells

The player is a square of radius `r` around its center `(x, y)`. It overlaps a cell when any part of the square intersects that cell:

```
columns from floor(x - r) to floor(x + r)
rows    from floor(y - r) to floor(y + r)
blocked = any of those cells is solid
```

`floorf` turns the corner coordinate into a cell index. For `x = 1.7`, `r = 0.3`: `floorf(1.4) = 1` and `floorf(2.0) = 2` - the square spans columns 1 and 2.

A popular shortcut looks only at the cells under the four corners. That works while the square is no wider than a cell (`r` up to 0.5). Take `r = 1.2` around `(2.5, 2.5)`: the corners are at 1.3 and 3.7, in columns 1 and 3, and a pillar in column 2 sits unnoticed in the middle. Checking every cell under the square is right for any size, and for our player it is the same four cells.

**Outside the map counts as solid.** That single rule keeps the player inside the level without a separate check.

One consequence of using exact boundaries: a square that exactly touches a wall on its right or bottom side counts as blocked, because `floorf(2.0) = 2`. That is conservative - the square only touches the wall and does not overlap it - and the difference is far too small to see. Games often accept it; others shrink the radius slightly.

## Move and slide

The naive move applies the whole delta and then checks:

```c
pos += delta;
if (blocked(pos))
  pos -= delta;   // undo everything
```

If the delta was diagonal and only one axis is blocked, this cancels the free axis too - you stop dead against a wall instead of sliding along it.

The fix: resolve each axis separately.

```c
Vector2 p = pos;
if (!blocked(p.x + delta.x, p.y))
  p.x += delta.x;
if (!blocked(p.x, p.y + delta.y))
  p.y += delta.y;
```

Move x if the new x is free, then move y from the updated position. Walking into a wall diagonally now slides: the blocked axis stops, the other continues.

```
wall on the right, moving up-right:
  x blocked  -> x stays
  y free     -> y moves     (you slide upward along the wall)
```

The order (x then y) can matter at corners: resolving y first may let you through a corner that x-first would block. Consistent order avoids inconsistent feel.

## The walking camera

`0x1D`'s camera could fly: forward included pitch. For walking, flatten forward onto the floor and normalize:

```c
Vector3 f = cam_forward(&cam);
f.y = 0.0f;
f = Vector3Normalize(f);
```

Right is already flat. The camera stays at eye height `1.6`, and only its x and z are moved by collision. Looking up and down still changes what you see, but not where you walk.

Without normalizing, looking up shortens the horizontal vector and you walk slower while looking at the sky - a subtle bug.

The last step normalizes the *sum*. Pressing `W` and `D` together adds two directions of length 1 at a right angle, which gives an arrow of length `sqrt(2)`, about 1.41. Without a second normalize, walking diagonally would be 41% faster, the bug from `0x0C`. With `W` and `D` held at yaw 0, the sum is `(1, -1)`, the unit direction is `(0.707, -0.707)`, and a step of 0.067 units moves the player 0.047 along each axis.

## The code

```
src/
  main.c      <- entry point
  game.c      <- level, camera, movement and drawing
  game.h
  grid.c      <- solid lookup, block test and move-and-slide
  grid.h
  walk.c      <- the step to take on the floor
  walk.h
  camera3d.c  <- the yaw/pitch eye, reused from 0x1D
  camera3d.h
tests/
  grid_test.c <- solid, blocked, wide square, free move, slide, outside
  walk_test.c <- axes, diagonal speed, pitch, no keys
```

`camera3d.c/.h` are identical to Lesson `0x1D` and are not repeated here.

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
// src/grid.h
#ifndef GRID_H
#define GRID_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief A rectangular map of solid cells
 */
typedef struct {
  int width;               // Columns.
  int height;              // Rows.
  const char *const *rows; // Row strings, '#' is solid.
} grid_t;

/**
 * @brief Whether a cell is solid
 *
 * Outside the grid counts as solid, so nothing can leave the map.
 *
 * @param g grid
 * @param x column
 * @param y row
 * @return true when solid or outside
 */
bool grid_solid(const grid_t *g, int x, int y);

/**
 * @brief Whether a square overlaps a solid cell
 *
 * @param g grid
 * @param x center x in map units
 * @param y center y in map units
 * @param radius half the square side
 * @return true when any cell under the square is solid
 */
bool grid_blocked(const grid_t *g, float x, float y, float radius);

/**
 * @brief Move with axis-separated collision, sliding along walls
 *
 * @param g grid
 * @param pos start position
 * @param delta wanted movement
 * @param radius half the square side
 * @return position after the move
 */
Vector2 grid_move(const grid_t *g, Vector2 pos, Vector2 delta, float radius);

#endif // GRID_H
```

```c
// src/grid.c
#include "grid.h"
#include <math.h>

bool grid_solid(const grid_t *g, int x, int y) {
  if (x < 0 || y < 0 || x >= g->width || y >= g->height)
    return true;
  return g->rows[y][x] == '#';
}

bool grid_blocked(const grid_t *g, float x, float y, float radius) {
  int x1 = (int)floorf(x + radius), y1 = (int)floorf(y + radius);
  for (int cy = (int)floorf(y - radius); cy <= y1; ++cy)
    for (int cx = (int)floorf(x - radius); cx <= x1; ++cx)
      if (grid_solid(g, cx, cy))
        return true;
  return false;
}

Vector2 grid_move(const grid_t *g, Vector2 pos, Vector2 delta, float radius) {
  Vector2 p = pos;
  if (!grid_blocked(g, p.x + delta.x, p.y, radius))
    p.x += delta.x;
  if (!grid_blocked(g, p.x, p.y + delta.y, radius))
    p.y += delta.y;
  return p;
}
```

```c
// src/walk.h

#ifndef WALK_H
#define WALK_H

#include "camera3d.h"
#include "raylib.h"

/**
 * @brief Movement on the floor from two key axes
 *
 * @param c camera, its pitch is ignored
 * @param forward -1, 0 or 1 along the view
 * @param strafe -1, 0 or 1 to the right
 * @param distance length of the step in map units
 * @return step on the map plane, zero when both axes are 0
 */
Vector2 walk_delta(const cam_t *c, float forward, float strafe, float distance);

#endif // WALK_H
```

```c
// src/walk.c

#include "walk.h"
#include "raymath.h"

/**
 * @brief Forward direction flattened onto the floor
 *
 * @param c camera
 * @return unit direction
 */
static Vector3 flat_forward(const cam_t *c) {
  Vector3 f = cam_forward(c);
  f.y = 0.0f;
  return Vector3Normalize(f);
}

Vector2 walk_delta(const cam_t *c, float forward, float strafe,
                   float distance) {
  Vector3 f = flat_forward(c), r = cam_right(c);
  Vector2 d = {f.x * forward + r.x * strafe, f.z * forward + r.z * strafe};
  return Vector2Scale(Vector2Normalize(d), distance);
}
```

```c
// src/game.c
#include "game.h"
#include "camera3d.h"
#include "grid.h"
#include "walk.h"
#include "raylib.h"
#include "raymath.h"

// Movement speed in units per second.
#define SPEED 4.0f
// Turn speed in radians per second.
#define TURN_SPEED 1.8f
// Vertical field of view in degrees.
#define FOVY 60.0f
// Collision radius in map units.
#define RADIUS 0.3f
// Wall height in units.
#define WALL_H 2.0f
// Eye height in units.
#define EYE 1.6f
// Goal position on the floor.
#define GOAL_X 9.5f
#define GOAL_Y 6.5f

// The level: '#' is solid, '.' is floor.
static const char *const LEVEL[] = {
    "############", "#..........#", "#..##......#",
    "#..##..###.#", "#......#...#", "#..#...#...#",
    "#..#.......#", "#..........#", "############",
};
// Grid over the level.
static const grid_t grid = {12, 9, LEVEL};
// The camera.
static cam_t cam;

/**
 * @brief One key pair as -1, 0 or 1
 *
 * @param pos key for the positive direction
 * @param neg key for the negative direction
 * @return axis value
 */
static float axis(int pos, int neg) {
  return (float)IsKeyDown(pos) - (float)IsKeyDown(neg);
}

/**
 * @brief Turn and tilt with the arrow keys
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_look(float dt) {
  float turn = TURN_SPEED * dt;
  cam_turn(&cam, axis(KEY_RIGHT, KEY_LEFT) * turn,
           axis(KEY_UP, KEY_DOWN) * turn);
}

/**
 * @brief Move the camera with collision
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_move(float dt) {
  Vector2 p = {cam.pos.x, cam.pos.z};
  Vector2 step =
      walk_delta(&cam, axis(KEY_W, KEY_S), axis(KEY_D, KEY_A), SPEED * dt);
  p = grid_move(&grid, p, step, RADIUS);
  cam.pos.x = p.x, cam.pos.z = p.y;
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_look(dt);
  update_move(dt);
}

/**
 * @brief Draw one wall cube with visible edges
 *
 * @param x column
 * @param y row
 * @return none
 */
static void draw_wall(int x, int y) {
  Vector3 p = {(float)x + 0.5f, WALL_H / 2, (float)y + 0.5f};
  DrawCube(p, 1.0f, WALL_H, 1.0f, LIGHTGRAY);
  DrawCubeWires(p, 1.0f, WALL_H, 1.0f, GRAY);
}

/**
 * @brief Draw one cube per solid cell
 *
 * @param none
 * @return none
 */
static void draw_walls(void) {
  for (int y = 0; y < grid.height; ++y)
    for (int x = 0; x < grid.width; ++x)
      if (grid_solid(&grid, x, y))
        draw_wall(x, y);
}

/**
 * @brief Draw the goal cube
 *
 * @param none
 * @return none
 */
static void draw_goal(void) {
  Vector3 p = {GOAL_X, 0.5f, GOAL_Y};
  DrawCube(p, 1.0f, 1.0f, 1.0f, MAROON);
  DrawCubeWires(p, 1.0f, 1.0f, 1.0f, DARKGRAY);
}

/**
 * @brief Draw the floor, walls and goal
 *
 * @param none
 * @return none
 */
static void draw_level(void) {
  DrawPlane((Vector3){(float)grid.width / 2, 0, (float)grid.height / 2},
            (Vector2){(float)grid.width, (float)grid.height}, RAYWHITE);
  draw_walls();
  draw_goal();
}

/**
 * @brief Draw the 3D world through the camera
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  Camera3D view = cam_view(&cam, FOVY);
  BeginMode3D(view);
  draw_level();
  EndMode3D();
}

/**
 * @brief Draw the camera state and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("pos %.1f %.1f  yaw %.0f", cam.pos.x, cam.pos.z,
                      cam.yaw * RAD2DEG),
           10, 10, 16, DARKGRAY);
  DrawText("WASD move  arrows look  Esc quit", 10, 30, 16, GRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(SKYBLUE);
  draw_world();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x1E: First 3D Scene");
  cam = (cam_t){{1.5f, EYE, 1.5f}, PI / 2, 0.0f};
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x1E-first-3d-scene
make run
```

Walk into a wall at an angle: you slide along it instead of stopping.

## Line by line

### `grid_solid`

Bounds first, and outside returns `true`. Inside, the character is checked against `'#'`. This one function defines both "wall" and "cannot leave".

### `grid_blocked`

```c
int x1 = (int)floorf(x + radius), y1 = (int)floorf(y + radius);
for (int cy = (int)floorf(y - radius); cy <= y1; ++cy)
  for (int cx = (int)floorf(x - radius); cx <= x1; ++cx)
    if (grid_solid(g, cx, cy))
      return true;
```

`floorf` turns the edges of the square into the first and last column and row. The loops visit every cell in between and stop at the first solid one. At `(1.7, 1.5)` with radius 0.3 that is columns 1 to 2 and row 1: two cells to check.

### `grid_move`

```c
Vector2 p = pos;
if (!grid_blocked(g, p.x + delta.x, p.y, radius))
  p.x += delta.x;
if (!grid_blocked(g, p.x, p.y + delta.y, radius))
  p.y += delta.y;
return p;
```

Try x, keep it if free, then try y from the result. The delta of each axis is independent, which is what produces sliding. Returning a new position instead of mutating keeps the function pure and testable.

### The level and the grid

The row strings are literals; `grid` stores their address, size and a pointer. `const char *const *` means "pointer to constant pointers to constant characters" - neither the array nor the strings can be modified through it.

### `update_look`

Arrow keys feed `cam_turn`, scaled by `dt`. Pitch is clamped inside `cam_turn` from `0x1D`.

### `flat_forward` in `walk.c`

Forward from yaw and pitch, y zeroed, normalized. The normalize is essential: without it, looking down shrinks the horizontal vector and movement slows.

### `walk_delta`

```c
Vector2 d = {f.x * forward + r.x * strafe, f.z * forward + r.z * strafe};
return Vector2Scale(Vector2Normalize(d), distance);
```

Combines forward and right by their key axes into one direction on the map plane, makes its length 1, and scales it to the wanted distance. The map's `y` is the world's `z`. With no key pressed `d` is `(0, 0)`, and `Vector2Normalize` returns zero for it, so the player stands still. The function has its own file because it needs no keyboard and no window, which makes it testable.

### `update_move`

Takes the camera's x and z as the map position, asks `walk_delta` for a step of `SPEED * dt`, moves through `grid_move`, and writes the result back. The camera's y (eye height) never changes.

### `draw_wall` and `draw_walls`

One cube per solid cell, centered in the cell. The scene has no lighting, so all faces of a cube have exactly the same gray, and the corners of the room would be invisible. `DrawCubeWires` draws the edges on top; the next lesson uses textures instead. Drawing the border cells as cubes also builds the outer wall. 12x9 cells is tiny; a real level would use a mesh, which is a later lesson.

### `draw_level`

One plane for the floor, then the walls and the goal. `DrawPlane(center, size, color)` draws an xz rectangle.

### `draw_world`

Builds the `Camera3D`, begins 3D mode, draws, ends. Everything inside is transformed by the view and projection matrices; the HUD is drawn after, in screen space.

## Under the hood

- **A cube is 12 triangles.** `DrawCube` emits 36 vertices (6 faces x 2 triangles). A grid of 108 cells is ~1,300 triangles - trivial. A real level of 100,000 cells would need merging into one mesh.
- **The plane** is two triangles covering the whole map.
- **Discrete collision.** We test the destination, not the path. A fast enough delta can jump over a one-unit wall entirely - **tunneling**. At speed 4 and dt 1/60 the step is 0.067 units, safe. Increase speed 20x and it becomes possible. Fixes: substep the movement, or use a swept test.
- **Axis order.** Resolving x then y can differ from y then x at exact corners. Fixed order gives consistent behavior.
- **Square vs circle.** The player is a square of radius r; a circle would use distance to the cell instead. Squares are simpler and match the grid.
- **The camera is not the collision shape.** The camera is a point at eye height; the collision square is imaginary. Keeping them separate means the view can be at any height while the body occupies the floor.
- **Flattening forward** decouples look from walk. A fly camera would skip it.
- **Text maps vs Tiled.** The same grid concept scales to Tiled JSON (`0x1B`): cells become sectors with heights and textures instead of `#` and `.`.
- **Draw order.** Opaque 3D objects can be drawn in any order thanks to the depth buffer. The HUD must come after `EndMode3D`.

## Testing

`make test` runs two suites against the real `grid.c` and `walk.c`:

`grid_test`:

- walls are solid, open cells are not, and outside the map is solid
- a square is blocked only when it overlaps a wall
- a square wider than a cell notices a pillar between its corners
- a free move changes both coordinates
- a blocked axis stays while the other slides
- moving out of the map is blocked

`walk_test`:

- yaw 0 walks toward -z and strafes toward +x
- a diagonal step is as long as a straight one
- looking up does not shorten the step
- no keys give no movement

The slide test is the heart of the lesson: it fails if collision ever cancels both axes together. The diagonal test does the same for speed.

## Common mistakes

- **Outside the map considered free.** The player escapes into the void; returning `true` outside fixes it.
- **Checking only the center.** The square sinks into walls; check every cell it covers.
- **Undoing the whole move on collision.** No sliding.
- **Forgetting to flatten forward.** Walking speed changes with pitch.
- **Not normalizing the flattened forward.** Same bug, different cause.
- **Tunneling at high speed.** Substep or sweep.
- **Drawing the HUD inside `BeginMode3D`.** Text gets transformed into the world.
- **Using cell centers as cell bounds.** A cell spans `[x, x+1)`, center `x + 0.5`.
- **Comparing the player's center with walls only.** Use the radius.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Walking into a wall at an angle slides you along it.
- You cannot leave the room or see through a wall.
- A diagonal walk is as fast as a straight one.
- `make test` runs the grid and the walking tests without an assertion message.

## Exercises

1. Split the movement into substeps so a very high speed cannot tunnel.
2. Use a circle collision shape with distance to the cell.
3. Add mouse look while the left button is held.
4. Smooth the movement with acceleration and friction.
5. Add a minimap drawn from the same grid.
6. Raycast from the camera against the grid (DDA) and draw a crosshair hit.
7. Detect arrival at the goal cube and show a message.
8. Replace the text map with the Tiled JSON loader from `0x1B`.

## Answers

1. Divide the step into `n = ceil(length / radius)` parts and move part by part. No part can jump over a wall that is 1 unit thick.
2. Find the point of the cell nearest to the center with `Clamp` and compare the squared distance with the squared radius. Corners then feel round.
3. Use `GetMouseDelta()` while `IsMouseButtonDown(MOUSE_BUTTON_LEFT)`, times a small factor and without `dt`.
4. Keep a velocity. Add `accel * dt` while a key is held and shrink it otherwise. Set the blocked axis to 0 when you hit a wall.
5. Draw one small square per cell after `EndMode3D`, and the player at `pos * cell_size`.
6. Always step to the nearer of the next x border and the next y border until the cell is solid. Lesson `0x58` explains it.
7. Compare the distance on the floor, from x and z only, with about 0.7. The eye height does not matter.
8. Fill the row strings from the map: a wall id becomes `#`, everything else a space. The collision code stays the same.

## What you learned

- A text grid is a complete level description: cells become cubes, floor and collision.
- Cell `(x, y)` spans `[x, x+1) x [y, y+1)` on the floor plane; the map's y is the world's z.
- A square collides when any cell it covers is solid; outside the map is solid.
- Axis-separated resolution produces wall sliding, which a single undo cannot.
- Flattening and normalizing forward separates looking from walking.
- Discrete collision can tunnel at high speed; substeps or swept tests fix it.
- `floorf` is the bridge from continuous position to discrete cell.

## Next

[Lesson 0x1F - First Billboard](chapter-0x1F-first-billboard.md): drawing 2D
sprites in a 3D world, always facing the camera.
