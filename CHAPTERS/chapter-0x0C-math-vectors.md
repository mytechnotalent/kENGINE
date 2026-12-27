# Lesson 0x0C - Math: Vectors

> **Before you start:** [Lesson 0x0B - Fixed Timestep](chapter-0x0B-fixed-timestep.md)
>
> **Goal:** learn the one piece of math every 2D game runs on - the vector - by moving a player, chasing it with seekers, and drawing a vision cone. Length, normalization, scaling and the dot product, all implemented in a tested module.
>
> **Files:** [`lessons/0x0C-math-vectors/`](../lessons/0x0C-math-vectors/)

Controls: `WASD` or arrows move the player, the mouse aims, `R` resets, `Esc`
exits. Seekers turn red when they enter the cone you are aiming.

By the end you will be able to explain what a vector is, what its two numbers
mean, how to add, subtract and scale them, how to compute a length and a unit
direction, what the dot product measures, and why normalizing prevents
diagonal-speed bugs.

## What you need

- Lesson `0x0B` finished
- `clang-format` for the format check

## What a vector is

A **vector** is a pair of numbers:

```c
typedef struct Vector2 {
  float x;
  float y;
} Vector2;
```

The same pair means different things depending on how you read it:

- A **position** (a point): "the player is at (400, 225)".
- A **displacement** (an arrow): "move 3 right and 4 down" - direction and
  distance together.

```
displacement (3, 4) drawn as an arrow:

  +---------+  ^
  |         |  | 4
  |         |  v
  +---------+
  <--------->
       3
```

The two numbers are called **components**: how far along `x` and how far along
`y`. On screen `x` grows right and `y` grows down, so `(0, 1)` points *down*,
not up.

The **length** (also called magnitude) is the arrow's size, computed with
Pythagoras:

```
length = sqrt(x*x + y*y)
```

For `(3, 4)`: `sqrt(9 + 16) = sqrt(25) = 5`. That is the 3-4-5 right triangle
you may have met in geometry class.

## The operations

**Add** places the tail of one arrow at the tip of the other:

```
(a + b).x = a.x + b.x
(a + b).y = a.y + b.y
```

(2, 1) + (3, 2) = (5, 3). Position plus displacement gives the new position - the
most common operation in a game.

**Subtract** gives the arrow *from* `b` *to* `a`:

```
(a - b).x = a.x - b.x
```

target - position = the displacement pointing at the target. This is how every
"move toward it" is written.

**Scale** multiplies both components by one number:

```
(v * s).x = v.x * s
```

Scaling changes length and keeps direction (unless `s` is negative, which
reverses it). Speed is a direction times a scalar.

**Normalize** divides by the length so the result has length exactly 1:

```
unit = v / length
```

`(3, 4)` becomes `(0.6, 0.8)`, and `0.6*0.6 + 0.8*0.8 = 1`. A unit vector carries
direction only; multiply it by any speed to get a velocity.

The **zero vector** (0, 0) has no direction, and dividing by its length of zero
is forbidden. Every normalize must check first.

**Dot product** combines two vectors into one number:

```
a . b = a.x * b.x + a.y * b.y
```

| a | b | a . b | meaning |
| --- | --- | --- | --- |
| (1, 0) | (1, 0) | 1 | same direction |
| (1, 0) | (0, 1) | 0 | perpendicular |
| (1, 0) | (-1, 0) | -1 | opposite |
| (2, 3) | (4, -1) | 5 | 8 - 3 |

The geometric identity is the useful part:

```
a . b = |a| * |b| * cos(angle between them)
```

When both vectors are unit length, the dot product *is* the cosine of the angle
between them. Cosine is 1 at 0 degrees, 0 at 90 and -1 at 180. That turns "is
the target in front of me, within 30 degrees?" into one multiplication and no
trigonometry at all.

**Distance** between two points is the length of their difference:

```
distance = length(a - b)
```

## New words

| Word | Meaning |
| --- | --- |
| vector | pair of numbers: position or displacement |
| component | one of the numbers, `x` or `y` |
| displacement | an arrow: direction plus length |
| length, magnitude | `sqrt(x*x + y*y)` |
| unit vector | a vector of length 1 |
| normalize | divide by length to get a unit vector |
| scalar | one plain number |
| dot product | `ax*bx + ay*by`, measures alignment |
| projection | how much of one vector lies along another |
| radians | angle unit: `2*pi` is a full circle |

## The code

```
src/
  main.c      <- entry point
  game.c      <- player, seekers, cone and drawing
  game.h
  motion2d.c  <- vector helpers
  motion2d.h
  input.c     <- movement axis and reset
  input.h
  shape.c     <- player and seeker drawing
  shape.h
tests/
  motion2d_test.c <- split, seek, dot and cone cases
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
// src/motion2d.h
#ifndef MOTION2D_H
#define MOTION2D_H

#include "raylib.h"

// Lengths below this count as zero.
#define MOTION_EPSILON 0.0001f

/**
 * @brief A displacement split into direction and length
 */
typedef struct {
  Vector2 dir;  // Unit direction, zero when the input is zero.
  float length; // Length of the original vector.
} motion_t;

/**
 * @brief Split a vector into direction and length
 *
 * @param v vector
 * @return unit direction (or zero) and the original length
 */
motion_t motion_split(Vector2 v);

/**
 * @brief Move a point toward a target by at most a distance
 *
 * @param pos start point
 * @param target target point
 * @param distance maximum step
 * @return new point, never past the target
 */
Vector2 motion_seek(Vector2 pos, Vector2 target, float distance);

/**
 * @brief Dot product of two vectors
 *
 * @param a first vector
 * @param b second vector
 * @return dot product
 */
float motion_dot(Vector2 a, Vector2 b);

/**
 * @brief Whether a target lies inside a cone in front of a direction
 *
 * @param facing direction being looked in
 * @param offset vector from the viewer to the target
 * @param cos_half_angle cosine of half the cone angle
 * @return true when the target is inside
 */
bool motion_in_cone(Vector2 facing, Vector2 offset, float cos_half_angle);

#endif // MOTION2D_H
```

```c
// src/motion2d.c
#include "motion2d.h"
#include "raylib.h"
#include "raymath.h"

motion_t motion_split(Vector2 v) {
  float len = Vector2Length(v);
  if (len < MOTION_EPSILON)
    return (motion_t){{0.0f, 0.0f}, 0.0f};
  return (motion_t){Vector2Scale(v, 1.0f / len), len};
}

Vector2 motion_seek(Vector2 pos, Vector2 target, float distance) {
  motion_t m = motion_split(Vector2Subtract(target, pos));
  float step = m.length < distance ? m.length : distance;
  return Vector2Add(pos, Vector2Scale(m.dir, step));
}

float motion_dot(Vector2 a, Vector2 b) { return a.x * b.x + a.y * b.y; }

bool motion_in_cone(Vector2 facing, Vector2 offset, float cos_half_angle) {
  motion_t f = motion_split(facing);
  motion_t o = motion_split(offset);
  if (f.length == 0.0f || o.length == 0.0f)
    return false;
  return motion_dot(f.dir, o.dir) >= cos_half_angle;
}
```

```c
// src/input.h
#ifndef INPUT_H
#define INPUT_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief Movement axis from WASD or the arrow keys
 *
 * @param none
 * @return vector with components in {-1, 0, 1}
 */
Vector2 input_axis(void);

/**
 * @brief Whether the reset key was pressed this frame
 *
 * @param none
 * @return true on R
 */
bool input_reset(void);

#endif // INPUT_H
```

```c
// src/input.c
#include "input.h"
#include "raylib.h"

Vector2 input_axis(void) {
  float x = (float)(IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT));
  x -= (float)(IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT));
  float y = (float)(IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN));
  y -= (float)(IsKeyDown(KEY_W) || IsKeyDown(KEY_UP));
  return (Vector2){x, y};
}

bool input_reset(void) { return IsKeyPressed(KEY_R); }
```

```c
// src/shape.h
#ifndef SHAPE_H
#define SHAPE_H

#include "raylib.h"

/**
 * @brief Draw the player square
 *
 * @param pos center in screen pixels
 * @param size side in pixels
 * @param color fill color
 * @return none
 */
void shape_player(Vector2 pos, float size, Color color);

/**
 * @brief Draw one seeker circle
 *
 * @param pos center in screen pixels
 * @param radius radius in pixels
 * @param color fill color
 * @return none
 */
void shape_seeker(Vector2 pos, float radius, Color color);

#endif // SHAPE_H
```

```c
// src/shape.c
#include "shape.h"
#include "raylib.h"

void shape_player(Vector2 pos, float size, Color color) {
  Rectangle r = {pos.x - size / 2.0f, pos.y - size / 2.0f, size, size};
  DrawRectangleRec(r, color);
  DrawRectangleLinesEx(r, 2.0f, DARKGRAY);
}

void shape_seeker(Vector2 pos, float radius, Color color) {
  DrawCircleV(pos, radius, color);
  DrawCircleLines((int)pos.x, (int)pos.y, radius, DARKGRAY);
}
```

```c
// src/game.c
#include "game.h"
#include "input.h"
#include "motion2d.h"
#include "shape.h"
#include "raylib.h"
#include "raymath.h"

// Number of seekers.
#define SEEKERS 3
// Player square size in pixels.
#define PLAYER_SIZE 32.0f
// Half the player size.
#define HALF (PLAYER_SIZE / 2.0f)
// Seeker radius in pixels.
#define SEEKER_R 10.0f
// Player speed in pixels per second.
#define SPEED 220.0f
// Seeker speed in pixels per second.
#define SEEK_SPEED 120.0f
// Distance a seeker stops at, in pixels.
#define STANDOFF 40.0f
// Half angle of the vision cone in radians (30 degrees).
#define HALF_ANGLE (PI / 6.0f)
// Cosine of the half angle.
#define COS_HALF 0.866f
// Length of the drawn cone edges in pixels.
#define CONE_LEN 140.0f

// Player center in screen pixels.
static Vector2 player;
// Seeker centers.
static Vector2 seekers[SEEKERS];
// Seeker start spots.
static const Vector2 starts[SEEKERS] = {{80, 80}, {720, 80}, {400, 380}};

/**
 * @brief Reset the player and the seekers
 *
 * @param none
 * @return none
 */
static void reset(void) {
  player = (Vector2){(float)SCREEN_W / 2.0f, (float)SCREEN_H / 2.0f};
  for (int i = 0; i < SEEKERS; ++i)
    seekers[i] = starts[i];
}

/**
 * @brief Move the player, normalized so diagonals are not faster
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  motion_t m = motion_split(input_axis());
  player = Vector2Add(player, Vector2Scale(m.dir, SPEED * dt));
  player.x = Clamp(player.x, HALF, SCREEN_W - HALF);
  player.y = Clamp(player.y, HALF, SCREEN_H - HALF);
}

/**
 * @brief Move every seeker toward the player
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_seekers(float dt) {
  for (int i = 0; i < SEEKERS; ++i) {
    float d = Vector2Distance(seekers[i], player);
    if (d > STANDOFF)
      seekers[i] = motion_seek(seekers[i], player, SEEK_SPEED * dt);
  }
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_player(dt);
  update_seekers(dt);
  if (input_reset())
    reset();
}

/**
 * @brief Draw one cone edge
 *
 * @param dir unit direction
 * @return none
 */
static void draw_ray(Vector2 dir) {
  Vector2 end = Vector2Add(player, Vector2Scale(dir, CONE_LEN));
  DrawLineV(player, end, LIGHTGRAY);
}

/**
 * @brief Draw the vision cone
 *
 * @param facing direction the player looks in
 * @return none
 */
static void draw_cone(Vector2 facing) {
  motion_t f = motion_split(facing);
  draw_ray(Vector2Rotate(f.dir, -HALF_ANGLE));
  draw_ray(Vector2Rotate(f.dir, HALF_ANGLE));
}

/**
 * @brief Draw every seeker, red inside the cone
 *
 * @param facing direction the player looks in
 * @return none
 */
static void draw_seekers(Vector2 facing) {
  for (int i = 0; i < SEEKERS; ++i) {
    Vector2 offset = Vector2Subtract(seekers[i], player);
    Color c = motion_in_cone(facing, offset, COS_HALF) ? RED : GRAY;
    shape_seeker(seekers[i], SEEKER_R, c);
  }
}

/**
 * @brief Draw everything in the world
 *
 * @param facing direction the player looks in
 * @return none
 */
static void draw_world(Vector2 facing) {
  draw_cone(facing);
  draw_seekers(facing);
  shape_player(player, PLAYER_SIZE, MAROON);
}

/**
 * @brief Draw the distance to the first seeker and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  float d = Vector2Distance(seekers[0], player);
  DrawText(TextFormat("distance: %.0f", d), 10, 10, 16, DARKGRAY);
  DrawText("WASD move, mouse aims, R resets", 10, 30, 16, GRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  Vector2 facing = Vector2Subtract(GetMousePosition(), player);
  BeginDrawing();
  ClearBackground(RAYWHITE);
  draw_world(facing);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x0C: Vectors");
  SetTargetFPS(60);
  reset();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x0C-math-vectors
make run
```

Move with `WASD`; the seekers chase you. Point at one with the mouse and it turns red inside the cone.

## Line by line

### `motion_t`

```c
typedef struct {
  Vector2 dir;  // Unit direction, zero when the input is zero.
  float length; // Length of the original vector.
} motion_t;
```

Two related results in one struct: the direction (unit) and the original length. Returning both saves recomputing the square root later. `dir` is guaranteed to be either unit length or exactly zero - the comment states the invariant.

### `motion_split`

```c
float len = Vector2Length(v);
if (len < MOTION_EPSILON)
  return (motion_t){{0.0f, 0.0f}, 0.0f};
return (motion_t){Vector2Scale(v, 1.0f / len), len};
```

`Vector2Length` is `sqrtf(x*x + y*y)`. The guard is the important line: for the zero vector, dividing by `len` would produce `0/0 = NaN` ("not a number"), and NaN spreads through every later calculation, silently poisoning positions and colors.

`MOTION_EPSILON` treats near-zero as zero. Floating point cannot represent most values exactly, so a vector that "should" be zero may arrive as `(1e-9, -1e-9)`. Scaling by `1/len` (one division, then two multiplications) is the usual normalization.

### `motion_seek`

```c
motion_t m = motion_split(Vector2Subtract(target, pos));
float step = m.length < distance ? m.length : distance;
return Vector2Add(pos, Vector2Scale(m.dir, step));
```

`target - pos` points from the point to the target. Its unit direction is where to go. The step is the smaller of the requested distance and the remaining distance: if the target is 2 pixels away and you ask for 5, move 2 and land exactly on it.

Without that minimum, the seeker would overshoot past the target, then next frame overshoot back - a visible oscillation around the target. This min is the same idea as clamping, applied to a step.

### `motion_dot`

```c
return a.x * b.x + a.y * b.y;
```

One expression, and the geometric meaning described above.

### `motion_in_cone`

```c
motion_t f = motion_split(facing);
motion_t o = motion_split(offset);
if (f.length == 0.0f || o.length == 0.0f)
  return false;
return motion_dot(f.dir, o.dir) >= cos_half_angle;
```

Normalize both vectors first - otherwise a distant target's dot product is large merely because its vector is long, and the cone test would be wrong. The zero guards prevent NaN and answer "no" for a target sitting exactly on the viewer.

Then compare the cosine: `>= cos(half angle)` means the angle is at most the half angle, because cosine decreases as the angle grows between 0 and 180 degrees.

### `update_player`

```c
motion_t m = motion_split(input_axis());
player = Vector2Add(player, Vector2Scale(m.dir, SPEED * dt));
player.x = Clamp(player.x, HALF, SCREEN_W - HALF);
player.y = Clamp(player.y, HALF, SCREEN_H - HALF);
```

The axis is `(1,1)` on a diagonal, whose length is `sqrt(2)`, so moving it raw would make diagonals 41% faster. Splitting gives a unit direction, then scaling by `SPEED * dt` gives the same speed in every direction. The clamps keep the square inside: `player` is its center, so it stops half a square (16 pixels) from each edge and the sides touch the window border.

### `update_seekers`

```c
for (int i = 0; i < SEEKERS; ++i) {
  float d = Vector2Distance(seekers[i], player);
  if (d > STANDOFF)
    seekers[i] = motion_seek(seekers[i], player, SEEK_SPEED * dt);
}
```

Each seeker measures its distance and moves only while it is farther than `STANDOFF`. Without that check they converge on the player's exact center, slide under the player square and appear to vanish. When they do move, `motion_seek` caps the step at the remaining distance, so they stop cleanly instead of overshooting.

### `draw_cone`

```c
motion_t f = motion_split(facing);
draw_ray(Vector2Rotate(f.dir, -HALF_ANGLE));
draw_ray(Vector2Rotate(f.dir, HALF_ANGLE));
```

`HALF_ANGLE` is `PI/6` radians, 30 degrees. `Vector2Rotate` rotates the unit facing direction by plus and minus that angle, and the two resulting directions are the cone's edges. `PI` comes from `raymath.h`.

### `draw_seekers`

```c
Vector2 offset = Vector2Subtract(seekers[i], player);
Color c = motion_in_cone(facing, offset, COS_HALF) ? RED : GRAY;
shape_seeker(seekers[i], SEEKER_R, c);
```

Offset = target - viewer, exactly what the cone test wants. `COS_HALF` is `cos(30 degrees) = 0.866`, so the cone is 60 degrees wide in total.

## Under the hood

- **`Vector2` is two floats**, 8 bytes, passed by value in registers on arm64. `Rectangle` is four floats, 16 bytes.
- **raymath implements the same math**: `Vector2Length` calls `sqrtf`, `Vector2Normalize` divides by length (and returns zero for zero input in recent versions - we guard ourselves anyway), `Vector2DotProduct` is the same two multiplies and an add.
- **The dot product is a projection.** `a . b / |b|` is how far `a` reaches along `b`. If `b` is unit, `a . b` is that reach directly. It is used for lighting (`normal . light_dir`), facing tests, and sliding along walls.
- **Why the cone test avoids trigonometry.** `acosf` is expensive and loses precision near 0 and 1. Comparing cosines is a few multiplies. The same reason makes `dot > 0` a cheap "is it in front of me".
- **Floating point is approximate.** `0.6f` is not exactly 0.6; tests compare with a tolerance (`fabsf(a - b) < EPS`), never with `==` for computed values.
- **Screen coordinates are y-down.** A positive angle from `Vector2Rotate` turns clockwise on screen, mirrored from math class. The dot product does not care: it depends on the angle, not its orientation.
- **Radians, not degrees.** All C math functions use radians; `PI/6` is 30 degrees, `PI/2` is 90.

## Testing

`make test` runs `tests/motion2d_test.c` against the real `motion2d.c`:

- `(3,4)` splits into `(0.6,0.8)` with length 5
- the zero vector splits into zero direction and zero length
- seeking moves by the step in the right direction
- seeking never passes the target
- seeking from a point to itself stays finite
- dot products match aligned, perpendicular and mixed cases
- the cone accepts a target in front, and rejects perpendicular, behind, zero facing and zero offset

The zero-vector cases are the ones that catch the division-by-zero NaN.

## Checkpoint

Before moving on, check that you can say yes to each line:

- A diagonal walk is as fast as a straight one.
- A seeker turns red when you aim at it and changes back when you aim away.
- The player can touch all four window edges.
- `make test` finishes without an assertion message.

## Exercises

1. Draw the axis vector from the player to the mouse and print its length.
2. Add a second cone with a different angle and color.
3. Make seekers flee instead of chase when inside the cone.
4. Clamp the seek step to a maximum and explain what it changes.
5. Reflect a moving dot off a wall with `r = d - 2*(d . n)*n`.
6. Compute the angle between facing and offset with `atan2f` and compare it with `acosf(dot)`.
7. Spawn seekers at random positions and steer them each frame.
8. Draw a fixed-length unit arrow from each seeker toward the player.

## Answers

1. Subtract: `mouse - player`. From (100, 100) to (400, 500) that is (300, 400), length 500.
2. Call `motion_in_cone` twice with different cosines. A *larger* cosine means a *narrower* cone: cos 15 = 0.966, cos 45 = 0.707.
3. Multiply the direction by -1 when `motion_in_cone` is true.
4. Limit the step to the remaining distance. Without that, a seeker close to its target steps past it, turns around and jitters.
5. With `d = (3, -4)` and `n = (0, 1)`: `d . n = -4`, so `r = (3, -4) + 8 * (0, 1) = (3, 4)`. Only the part along the normal flips.
6. `atan2f(cross, dot)` gives a signed angle, so you know left from right. `acosf` gives only the size, and returns NaN if rounding makes the dot slightly larger than 1.
7. Use `GetRandomValue` for `x` and `y`, and keep them a radius away from the edge.
8. Draw a line from `pos` to `pos + dir * 30`. All arrows are equally long, because `dir` has length 1.

## What you learned

- A vector is two numbers, read as a point or a displacement.
- Adding positions and displacements moves things; subtracting points gives a direction.
- Length is Pythagoras; normalizing gives direction only and must guard zero.
- Scaling changes speed without changing direction.
- The dot product measures alignment and, for unit vectors, equals the cosine of the angle.
- Normalizing before scaling keeps diagonal movement from being faster.
- Floating-point comparisons need a tolerance.

## Next

[Lesson 0x0D - Math: Matrices](chapter-0x0D-math-matrices.md): rotation,
scaling and translation as one operation, and why the GPU loves them.
