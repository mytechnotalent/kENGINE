# Lesson 0x0D - Math: Matrices

> **Before you start:** [Lesson 0x0C - Math: Vectors](chapter-0x0C-math-vectors.md)
>
> **Goal:** learn how a grid of numbers transforms points. Build translation, scaling and rotation as 3x3 matrices, multiply them to compose transforms, and see with your own eyes why the order matters.
>
> **Files:** [`lessons/0x0D-math-matrices/`](../lessons/0x0D-math-matrices/)

Controls: the mouse places the square. Both composition orders are drawn at
once, `Esc` exits.

By the end you will be able to explain what a matrix does to a vector, why the
columns are the new axes, why translating needs a third row and column, what
matrix multiplication means, and why GPUs are built around it.

## What you need

- Lesson `0x0C` finished
- `clang-format` for the format check

## What a matrix is

A **matrix** is a rectangular grid of numbers. In 2D games the one we need is
3x3:

```
| m00 m01 m02 |
| m10 m11 m12 |
| m20 m21 m22 |
```

Nine numbers, addressed by row and column. On its own it is only data. Its
meaning comes from what it does to a point: it transforms it.

A matrix is a compact recipe for a whole geometric operation - move, turn,
stretch - and multiplying matrices combines recipes.

## Multiplying a matrix by a point

A point `(x, y)` is lifted to three numbers by adding a `1`:

```
| m00 m01 m02 |   | x |   | m00*x + m01*y + m02 |
| m10 m11 m12 | * | y | = | m10*x + m11*y + m12 |
| m20 m21 m22 |   | 1 |   | m20*x + m21*y + m22 |
```

Each output row is "the row of the matrix dotted with the point": multiply matching entries and add. The third output is always `1` for the matrices in this lesson, which is why `mat3_apply` computes only the first two rows.

Worked example with the translation matrix for `(10, 20)`:

```
| 1 0 10 |   | 1 |   | 1*1 + 0*2 + 10 |   | 11 |
| 0 1 20 | * | 2 | = | 0*1 + 1*2 + 20 | = | 22 |
| 0 0 1  |   | 1 |   | 0 + 0 + 1       |   | 1  |
```

The point moved by `(10, 20)`.

## Columns are the new axes

There is a beautiful way to read a matrix: **its columns are where the unit axes
end up**.

The x-axis vector `(1, 0)` multiplied by any matrix gives the first column.
The y-axis `(0, 1)` gives the second column.

```
M * (1,0) = first column
M * (0,1) = second column
```

For a rotation by angle `a`, the x axis rotates to `(cos a, sin a)` - that is
the first column. The y axis, perpendicular to it, lands at `(-sin a, cos a)` -
the second column:

```
R(a) = | cos a  -sin a  0 |
       | sin a   cos a  0 |
       |   0       0     1 |
```

You can watch this in the demo: the gray reference square at the screen
center shows the original axes, and the maroon square's edges are the transformed ones.

## The three transforms

**Identity** changes nothing:

```
| 1 0 0 |
| 0 1 0 |
| 0 0 1 |
```

Multiplying by it is like multiplying a number by 1.

**Scaling** multiplies each axis:

```
S(sx, sy) = | sx  0  0 |
            |  0 sy  0 |
            |  0  0  1 |
```

`S(2, 3)` turns `(4, 5)` into `(8, 15)`.

**Translation** moves everything:

```
T(tx, ty) = | 1 0 tx |
            | 0 1 ty |
            | 0 0 1  |
```

Why three numbers for a two-dimensional point? Because a 2x2 matrix *cannot*
translate. Every 2x2 matrix maps `(0, 0)` to `(0, 0)` - the origin stays put -
while translation must move the origin. Adding a third coordinate with a fixed
`1` allows a third column to hold the offset. This trick is called
**homogeneous coordinates**, and 3D uses 4x4 for the same reason.

## Composing transforms

Multiplying two matrices produces a matrix that does both:

```
(M1 * M2) * v = M1 * (M2 * v)
```

Read the right side: `M2` acts first, then `M1`. The rightmost matrix is applied
first, exactly like nested function calls `f(g(x))`.

Order matters because rotation and translation do not commute:

- `T(10,0) * R(90)` on `(1,0)`: rotate first -> `(0,1)`, translate -> `(10,1)`.
- `R(90) * T(10,0)` on `(1,0)`: translate first -> `(11,0)`, rotate -> `(0,11)`.

Same two matrices, different result. In the demo, the first places the square at
the mouse and spins it in place; the second spins the square around the world
origin. In the demo both are drawn at once: the maroon square spins in place at
the mouse, and the blue square orbits the screen center.

A useful memory rule: transformations compose like functions, from right to
left, and the matrix's columns tell you where the axes went.

## Why the GPU loves matrices

Every vertex of every object must be transformed. A model with 100,000 vertices
needs 100,000 point transforms per frame, and the GPU does them in parallel.

A full 3D pipeline is a chain of matrices:

```
vertex -> model matrix -> world -> view matrix -> camera -> projection -> screen
```

Each stage is one matrix, multiplied together once per object, then applied to
every vertex. A camera is the *inverse* of a transform: moving the camera right is
the same as moving the world left. Projection squeezes 3D into the 2D rectangle
of the screen. One 4x4 matrix can hold all of it, which is why graphics APIs pass
a single `mat4` to a shader and let the hardware do the rest.

## New words

| Word | Meaning |
| --- | --- |
| matrix | a grid of numbers that transforms vectors |
| row / column | the two directions of the grid |
| identity | the matrix that changes nothing |
| basis vector | one of the unit axes, `(1,0)` or `(0,1)` |
| affine transform | linear transform plus translation |
| homogeneous coordinates | the extra `1` that enables translation |
| composition | multiplying matrices to combine transforms |
| commutative | order does not matter; matrices are *not* |
| inverse | the matrix that undoes another |
| radians | angle unit where `2*pi` is a full circle |

## The code

```
src/
  main.c      <- entry point
  game.c      <- the transformed square and the matrix display
  game.h
  mat3.c      <- matrix constructors and operations
  mat3.h
tests/
  mat3_test.c <- identity, transforms, rotation and order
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
// src/mat3.h
#ifndef MAT3_H
#define MAT3_H

#include "raylib.h"

/**
 * @brief A 3x3 matrix for 2D affine transforms
 */
typedef struct {
  float m[3][3]; // Rows, then columns.
} mat3_t;

/**
 * @brief The identity matrix, which changes nothing
 *
 * @param none
 * @return identity
 */
mat3_t mat3_identity(void);

/**
 * @brief A translation matrix
 *
 * @param x horizontal offset
 * @param y vertical offset
 * @return translation
 */
mat3_t mat3_translate(float x, float y);

/**
 * @brief A scaling matrix
 *
 * @param x horizontal factor
 * @param y vertical factor
 * @return scaling
 */
mat3_t mat3_scale(float x, float y);

/**
 * @brief A rotation matrix
 *
 * @param radians angle, positive turns clockwise on a y-down screen
 * @return rotation
 */
mat3_t mat3_rotate(float radians);

/**
 * @brief Multiply two matrices, applying b first and then a
 *
 * @param a left matrix
 * @param b right matrix
 * @return product a * b
 */
mat3_t mat3_mul(mat3_t a, mat3_t b);

/**
 * @brief Transform a point
 *
 * @param m matrix
 * @param v point
 * @return transformed point
 */
Vector2 mat3_apply(mat3_t m, Vector2 v);

#endif // MAT3_H
```

```c
// src/mat3.c
#include "mat3.h"
#include "raylib.h"
#include <math.h>

mat3_t mat3_identity(void) {
  return (mat3_t){{{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}}};
}

mat3_t mat3_translate(float x, float y) {
  return (mat3_t){{{1.0f, 0.0f, x}, {0.0f, 1.0f, y}, {0.0f, 0.0f, 1.0f}}};
}

mat3_t mat3_scale(float x, float y) {
  return (mat3_t){{{x, 0.0f, 0.0f}, {0.0f, y, 0.0f}, {0.0f, 0.0f, 1.0f}}};
}

mat3_t mat3_rotate(float radians) {
  float c = cosf(radians), s = sinf(radians);
  return (mat3_t){{{c, -s, 0.0f}, {s, c, 0.0f}, {0.0f, 0.0f, 1.0f}}};
}

mat3_t mat3_mul(mat3_t a, mat3_t b) {
  mat3_t out = {{{0.0f}}};
  for (int r = 0; r < 3; ++r)
    for (int c = 0; c < 3; ++c)
      for (int k = 0; k < 3; ++k)
        out.m[r][c] += a.m[r][k] * b.m[k][c];
  return out;
}

Vector2 mat3_apply(mat3_t m, Vector2 v) {
  return (Vector2){m.m[0][0] * v.x + m.m[0][1] * v.y + m.m[0][2],
                   m.m[1][0] * v.x + m.m[1][1] * v.y + m.m[1][2]};
}
```

```c
// src/game.c
#include "game.h"
#include "mat3.h"
#include "raylib.h"

// Half the square side in pixels.
#define CORNER 24.0f
// Rotation speed in radians per second.
#define ROT_SPEED 1.2f
// Number of corners.
#define CORNERS 4

// Unit square corners, scaled by CORNER.
static const Vector2 corners[CORNERS] = {
    {-CORNER, -CORNER}, {CORNER, -CORNER}, {CORNER, CORNER}, {-CORNER, CORNER}};
// Current rotation in radians.
static float angle;

/**
 * @brief Advance the rotation
 *
 * @param none
 * @return none
 */
static void update(void) { angle += ROT_SPEED * GetFrameTime(); }

/**
 * @brief Compose translation and rotation around the screen center
 *
 * @param m mouse position
 * @param orbit true for R*T, false for T*R
 * @return world matrix
 */
static mat3_t world_matrix(Vector2 m, bool orbit) {
  mat3_t c = mat3_translate(SCREEN_W / 2.0f, SCREEN_H / 2.0f);
  mat3_t t = mat3_translate(m.x - SCREEN_W / 2.0f, m.y - SCREEN_H / 2.0f);
  mat3_t r = mat3_rotate(angle);
  if (orbit)
    return mat3_mul(c, mat3_mul(r, t));
  return mat3_mul(c, mat3_mul(t, r));
}

/**
 * @brief Draw a square transformed by a matrix
 *
 * @param m matrix
 * @param color line color
 * @return none
 */
static void draw_shape(mat3_t m, Color color) {
  Vector2 p[CORNERS];
  for (int i = 0; i < CORNERS; ++i)
    p[i] = mat3_apply(m, corners[i]);
  for (int i = 0; i < CORNERS; ++i)
    DrawLineV(p[i], p[(i + 1) % CORNERS], color);
}

/**
 * @brief Print the matrix rows
 *
 * @param m matrix
 * @return none
 */
static void draw_matrix(mat3_t m) {
  for (int r = 0; r < 3; ++r)
    DrawText(TextFormat("%6.2f %6.2f %6.2f", m.m[r][0], m.m[r][1], m.m[r][2]),
             10, 40 + r * 18, 16, DARKGRAY);
}

/**
 * @brief Explain which square is which
 *
 * @param none
 * @return none
 */
static void draw_labels(void) {
  DrawText("maroon: T*R  spins in place", 10, 100, 16, MAROON);
  DrawText("blue:   R*T  orbits the center", 10, 120, 16, BLUE);
  DrawText("Esc: quit", 10, 140, 16, GRAY);
}

/**
 * @brief Draw the reference square and both compositions
 *
 * @param m mouse position
 * @return none
 */
static void draw_shapes(Vector2 m) {
  draw_shape(mat3_translate(SCREEN_W / 2.0f, SCREEN_H / 2.0f), LIGHTGRAY);
  draw_shape(world_matrix(m, false), MAROON);
  draw_shape(world_matrix(m, true), BLUE);
}

/**
 * @brief Draw the shapes, the matrix and the labels
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  Vector2 m = GetMousePosition();
  mat3_t in_place = world_matrix(m, false);
  draw_shapes(m);
  draw_matrix(in_place);
  draw_labels();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x0D: Matrices");
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x0D-math-matrices
make run
```

Move the mouse: the maroon square follows it and spins in place, while the blue
square orbits the screen center. The numbers in the corner are the maroon matrix
being applied.

## Line by line

### `mat3_t`

```c
typedef struct {
  float m[3][3]; // Rows, then columns.
} mat3_t;
```

A struct holding a 3x3 array of floats. In memory it is 9 floats in a row, 36 bytes: `m[0][0]`, `m[0][1]`, `m[0][2]`, `m[1][0]`... The comment states the indexing convention.

### `mat3_identity`

```c
return (mat3_t){{{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}}};
```

The compound literal builds the whole matrix at once: outer braces for the struct, three inner braces for the rows, and one more level for the array. Ones on the diagonal, zeros elsewhere.

### `mat3_translate` and `mat3_scale`

```c
return (mat3_t){{{1.0f, 0.0f, x}, {0.0f, 1.0f, y}, {0.0f, 0.0f, 1.0f}}};
```

Translation keeps the identity's diagonal and puts `x`, `y` in the third column - the column that multiplies the point's `1`. Scaling replaces the diagonal entries `1` with the factors.

### `mat3_rotate`

```c
float c = cosf(radians), s = sinf(radians);
return (mat3_t){{{c, -s, 0.0f}, {s, c, 0.0f}, {0.0f, 0.0f, 1.0f}}};
```

`cosf` and `sinf` take radians. The first column `(c, s)` is where the x axis goes; the second `(-s, c)` is where the y axis goes. On a y-down screen a positive angle appears clockwise, but the math is the standard counterclockwise rotation in a y-up world - the display flips it.

### `mat3_mul`

```c
for (int r = 0; r < 3; ++r)
  for (int c = 0; c < 3; ++c)
    for (int k = 0; k < 3; ++k)
      out.m[r][c] += a.m[r][k] * b.m[k][c];
```

Entry `(r, c)` of the product is row `r` of `a` dotted with column `c` of `b`. The innermost loop accumulates that dot product. Three nested loops over 3 values: 27 multiply-adds. The zeros in `out` come from `{{{0.0f}}}` - C zero-fills the rest.

### `mat3_apply`

```c
return (Vector2){m.m[0][0] * v.x + m.m[0][1] * v.y + m.m[0][2],
                 m.m[1][0] * v.x + m.m[1][1] * v.y + m.m[1][2]};
```

Row 0 dotted with `(x, y, 1)` for the new x, row 1 for the new y. The third row is `(0, 0, 1)` for every matrix here, so it always produces `1` and is skipped. `v` is passed by value - two floats - and the result is a fresh `Vector2`.

### `game.c`

`corners` defines a square around the origin. Each frame `world_matrix` builds
`C * (T(mouse) * R(angle))` for the maroon square or
`C * (R(angle) * T(mouse))` for the blue one, where `C` recenters everything on
the screen center so the orbit stays visible. The gray square uses `C` alone, so
it never turns. `draw_shape` applies the matrix to
each corner and connects consecutive ones. `(i + 1) % CORNERS` closes the
square: corner 3 connects back to corner 0.

`draw_matrix` prints the nine numbers with `TextFormat`, so you can watch them change as the square moves and spins.

## Under the hood

- **Row-major storage.** `m[r][c]` is at byte offset `(r * 3 + c) * 4`. Reaching `m[1][0]` skips three floats, not one.
- **Passed by value.** `mat3_t` is 36 bytes; on arm64 it travels in registers or on the stack, copied per call. At this size that is fine; larger matrices are passed by pointer.
- **The 3D version is 4x4.** Translation needs one extra dimension, and perspective projection needs a fourth row that modifies `w`, the hidden fourth coordinate. raylib's `Matrix` is exactly that.
- **The camera is an inverse.** Looking from a moving camera is the same as transforming the world by the opposite motion. Finding that inverse is a matrix operation of its own.
- **Cost.** Applying a matrix is 4 multiplies and 4 adds (in 2D, with the `1` built in); multiplying two is 27 multiply-adds. Doing the product once per object and applying it per vertex is far cheaper than chaining transforms per vertex.
- **Floating point.** Repeated multiplication accumulates rounding error; rotations composed thousands of times can drift from a perfect rotation. Rebuilding from an angle avoids it.
- **Why order is not commutative.** Rotating then translating differs from translating then rotating because translation is not a linear map of the plane's origin. The demo makes that visible rather than asserted.

## Testing

`make test` runs `tests/mat3_test.c` against the real `mat3.c`:

- identity leaves a point unchanged
- translation adds its offsets
- scaling multiplies each component
- a quarter turn sends `(1,0)` to `(0,1)`
- `T*S` and `S*T` give different results (order matters)
- the origin maps to the translation column

The order test is the heart of the lesson: it fails if multiplication ever loses its ordering.

## Common mistakes

- **Reversing the order.** `T * R` applies `R` first. Say the transform you want out loud, then write the matrices right to left.
- **Degrees instead of radians.** `cosf(90)` is not zero; `cosf(PI/2)` is.
- **Confusing rows and columns.** With column vectors, the translation is the third column, not the third row.
- **Translating a direction.** A direction has no position; adding the translation column to it shifts it incorrectly. Points get `w = 1`, directions `w = 0`.
- **Expecting rotation to look counterclockwise on screen.** `y` points down, so the same matrix appears clockwise.
- **Comparing matrices with `==`.** Floating point entries rarely match exactly; compare with a tolerance.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The maroon square spins in place at the mouse; the blue one circles the center.
- The numbers on screen change while you move the mouse.
- The gray reference square is fully visible and does not move.
- `make test` finishes without an assertion message.

## Exercises

1. Add `mat3_shear(float kx, float ky)` and draw its effect.
2. Add a scale that pulses with `sinf(angle)` and insert it into the composition.
3. Implement `mat3_inverse` for affine transforms and use it to make the square follow the mouse in the square's own coordinates.
4. Build a camera: keep a `camera` position and apply the inverse translation to the world before drawing.
5. Show the basis vectors as arrows from the mouse: first column, second column.
6. Rotate around a pivot point `p`: `T(p) * R(a) * T(-p)`. Prove it keeps `p` fixed.
7. Convert a rotation matrix back to an angle with `atan2f(m10, m00)`.
8. Chain three transforms and predict the result on paper before running it.

## Answers

1. Start with the identity and set `m[0][1] = kx` and `m[1][0] = ky`. With `kx = 1` the point (0, 1) moves to (1, 1).
2. Use `s = 1 + 0.3f * sinf(angle)` and multiply `T * R * S`. Then the scale happens first, around the square's own center.
3. Invert the upper 2x2 part: swap `a` and `d`, negate `b` and `c`, divide by `ad - bc`. The new translation is minus that inverse times the old one. Refuse a determinant of 0.
4. Multiply every world matrix from the left by `mat3_translate(-camera.x, -camera.y)`. Moving the camera right moves the world left.
5. The columns `(m00, m10)` and `(m01, m11)` are the arrows. For a pure rotation they stay at a right angle.
6. `T(-p)` moves `p` to the origin, `R` leaves the origin alone, and `T(p)` moves it back: the result is `p` for every angle.
7. It works for rotation, and for rotation with a positive uniform scale. The result lies between -pi and pi.
8. Example: scale by 2, rotate 90 degrees, translate by (10, 0). The point (1, 0) becomes (2, 0), then (0, 2), then (10, 2). As a product it is `T * R * S`.

## What you learned

- A matrix is a grid of numbers whose product with a point transforms it.
- The columns of a matrix are the transformed axes.
- Identity, scale, rotation and translation are the basic 2D transforms; translation needs homogeneous coordinates.
- Multiplying matrices composes transforms, and the rightmost applies first.
- Order matters because transforms do not commute.
- GPU pipelines are chains of matrices, and a camera is an inverse transform.
- Matrices are stored row-major and passed by value when small.

## Next

[Lesson 0x0E - Random and Noise](chapter-0x0E-random-and-noise.md): random
numbers, seeds, ranges, and smooth noise for natural variation.
