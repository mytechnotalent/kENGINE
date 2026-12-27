# Lesson 0x24 - Math Extensions

> **Before you start:** [Lesson 0x23 - Palette](chapter-0x23-palette.md)
>
> **Goal:** grow the math toolkit the renderer will lean on - scalar interpolation and remapping, angle wrapping, safe vector normalization, reflection, and ray intersections with a plane and a sphere - all in a tested module.
>
> **Files:** [`lessons/0x24-math-extensions/`](../lessons/0x24-math-extensions/)

Controls: move the mouse to aim; the arrow chases it and the ray tests against the sphere. `Esc` exits.

By the end you will be able to explain linear interpolation and its inverse, why angles need wrapping, why normalizing a zero vector is a trap, how reflection is derived, and how a ray-sphere hit is a quadratic equation.

## What you need

- Lesson `0x23` finished
- `clang-format` for the format check

## Why a math library

Game code is geometry: positions, directions, distances, hits. The same three-line formula gets retyped in a dozen places, and each copy can have a different sign bug. A named, tested helper is written once, fixed once.

`mathx` is a small extension layer over raylib's `Vector3` and the C math library:

- scalar helpers for animation and mapping
- angle helpers that respect the circle
- vector helpers with the degenerate cases handled
- ray tests for picking and collision

Every function is pure - no globals, no drawing - which is exactly why it can be tested without a window.

## Scalars: lerp, inverse, remap

**Linear interpolation** moves from `a` to `b` by fraction `t`:

```
lerp(a, b, t) = a + (b - a) * t

lerp(10, 20, 0.0) = 10
lerp(10, 20, 0.5) = 15
lerp(10, 20, 1.0) = 20
```

Outside `[0, 1]` it extrapolates - useful, but callers should know.

The **inverse** asks "what fraction is v between a and b?":

```
inv_lerp(v, a, b) = (v - a) / (b - a)
```

It divides by `b - a`, so equal endpoints would divide by zero. The guard returns 0.

**Remap** chains both: take a value from one range and place it in another.

```
remap(5, 0, 10, 100, 200) = 150
  t = inv_lerp(5, 0, 10) = 0.5
  result = lerp(100, 200, 0.5) = 150
```

This is the one-liner behind mapping a health value to a bar width, a distance to a volume, a stick to a speed.

**Smoothstep** eases `0..1` with flat ends:

```
smoothstep(t) = t*t*(3 - 2t)

t:      0.0   0.25   0.5   0.75   1.0
value:  0.00  0.16   0.50  0.84   1.00
```

It starts slowly, speeds up, and slows again - much nicer than linear for camera moves and fades. It clamps its input first, so out-of-range values do not explode.

## Angles are periodic

An angle of `3*pi` is the same direction as `pi`. Treating angles as ordinary numbers breaks interpolation: from `3.0` radians to `-3.0` radians, a naive lerp travels almost a full circle through zero, while the short path crosses `pi`.

Two tools fix it:

- `wrap_angle(a)`: fold into `[-pi, pi)` by dropping whole turns of `2*pi`.
- `lerp_angle(a, b, t)`: lerp by the wrapped difference: `a + wrap(b - a) * t`.

```
a = 3.0, b = -3.0
b - a = -6.0       naive: go backwards through 0
wrap(-6.0) = 0.283  correct: go forward through pi
```

`atan2f(y, x)` is how you get an angle from a direction in the first place - it knows the quadrant, unlike `atan(y/x)`.

## Vectors: normalize and reflect

The **dot product** `a·b = ax*bx + ay*by + az*bz` measures alignment: it is `|a||b|cos(angle)`. It appears in both helpers below.

**Normalize** divides by the length:

```c
float len = sqrtf(dot(v, v));
if (len < 0.0001f)
  return (Vector3){0, 0, 0};
return (Vector3){v.x / len, v.y / len, v.z / len};
```

Without the guard, the zero vector divides by zero and produces NaN, which then poisons every position it touches. Returning zero keeps the result usable.

**Reflect** bounces a direction off a surface with unit normal `n`:

```
r = d - 2(d·n)n
```

Why: the component of `d` along `n` is `(d·n)n`. Reflection keeps the tangential part and flips the normal part, which is the same as subtracting twice the normal part. Test with `d = (1,-1,0)` and `n = (0,1,0)`: `d·n = -1`, so `r = d - 2(-1)(0,1,0) = (1,1,0)`.

## Rays

A **ray** is a start point and a direction, parameterized by distance:

```
p(t) = o + t*d      t >= 0
```

If `d` is unit length, `t` is distance in world units. If not, `t` is in units of `|d|` - a detail that bites when comparing hit distances.

### Ray and plane

A plane is all points `p` with `p·n = dist` for unit normal `n`. Substitute the ray:

```
(o + t*d)·n = dist
t = (dist - o·n) / (d·n)
```

The denominator is how fast the ray moves toward the plane. If it is zero, the ray is parallel - no hit. If `t` is negative, the plane is behind the origin - also rejected.

### Ray and sphere

The sphere is `|p - c| = r`, so `|o + t*d - c|² = r²`. Let `m = o - c`:

```
(d·d)t² + 2(m·d)t + (m·m - r²) = 0
```

A quadratic `a t² + 2b t + c = 0` with `a = d·d`, `b = m·d`, `c = m·m - r²`. The discriminant is `b² - a c`; if negative, no hit. Otherwise the roots are:

```
t = (-b - sqrt(disc)) / a      the near side
t = (-b + sqrt(disc)) / a      the far side
```

Take the near root if it is non-negative, otherwise the far one - which is what happens when the origin is inside the sphere. If both are negative, the sphere is behind you.

`first_hit` packages exactly that, and `ray_sphere` builds the coefficients.

## The demo

Three visualizations:

- A square moving left to right and back with `smoothstep`, so you can see the easing.
- An arrow at a pivot that chases the mouse with `lerp_angle` - it always turns the short way.
- A ray from a fixed origin toward the mouse, tested against a circle drawn as a sphere. When it hits, the circle turns red and the hit point is marked.

## New words

| Word | Meaning |
| --- | --- |
| lerp | linear interpolation |
| inverse lerp | fraction of a value between two bounds |
| remap | move a value from one range to another |
| smoothstep | eased interpolation with flat ends |
| wrap | fold an angle into a standard range |
| shortest path | the smaller angular difference |
| dot product | alignment measure of two vectors |
| normalize | scale a vector to length 1 |
| degenerate case | input where a formula divides by zero or loses meaning |
| reflect | bounce a direction off a normal |
| ray | origin plus direction |
| parametric | described by a parameter `t` |
| discriminant | `b² - 4ac`, decides if a quadratic has roots |

## The code

```
src/
  main.c      <- entry point
  game.c      <- the three visualizations
  game.h
  mathx.c     <- the helpers
  mathx.h
tests/
  mathx_test.c <- lerp, inv, remap, smooth, wrap, angle, normalize,
                  reflect, ray-plane, ray-sphere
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
// src/mathx.h
#ifndef MATHX_H
#define MATHX_H

#include "raylib.h"

/**
 * @brief Linear interpolation, extrapolating outside 0..1
 *
 * @param a value at t = 0
 * @param b value at t = 1
 * @param t fraction
 * @return interpolated value
 */
float mathx_lerp(float a, float b, float t);

/**
 * @brief Fraction of v between a and b
 *
 * @param v value
 * @param a start
 * @param b end
 * @return fraction, 0 when a equals b
 */
float mathx_inv_lerp(float v, float a, float b);

/**
 * @brief Map a value from one range to another
 *
 * @param v value
 * @param in_lo input start
 * @param in_hi input end
 * @param out_lo output start
 * @param out_hi output end
 * @return mapped value
 */
float mathx_remap(float v, float in_lo, float in_hi, float out_lo,
                  float out_hi);

/**
 * @brief Ease 0..1 with a smooth start and end
 *
 * @param t fraction, clamped to 0..1
 * @return eased fraction
 */
float mathx_smoothstep(float t);

/**
 * @brief Wrap an angle into [-pi, pi)
 *
 * @param a angle in radians
 * @return wrapped angle
 */
float mathx_wrap_angle(float a);

/**
 * @brief Interpolate angles the short way around
 *
 * @param a start angle
 * @param b end angle
 * @param t fraction
 * @return interpolated angle
 */
float mathx_lerp_angle(float a, float b, float t);

/**
 * @brief Normalize a vector, returning zero for a zero vector
 *
 * @param v vector
 * @return unit vector, or zero
 */
Vector3 mathx_normalize(Vector3 v);

/**
 * @brief Reflect a direction off a surface
 *
 * @param d incoming direction
 * @param n unit surface normal
 * @return reflected direction
 */
Vector3 mathx_reflect(Vector3 d, Vector3 n);

/**
 * @brief Intersect a ray with a plane
 *
 * @param o ray origin
 * @param d ray direction
 * @param n plane unit normal
 * @param dist plane distance from the origin along n
 * @param t receives the hit distance when true is returned
 * @return true when the ray hits the plane in front
 */
bool mathx_ray_plane(Vector3 o, Vector3 d, Vector3 n, float dist, float *t);

/**
 * @brief Intersect a ray with a sphere
 *
 * @param o ray origin
 * @param d ray direction
 * @param c sphere center
 * @param r sphere radius
 * @param t receives the hit distance when true is returned
 * @return true when the ray hits the sphere
 */
bool mathx_ray_sphere(Vector3 o, Vector3 d, Vector3 c, float r, float *t);

#endif // MATHX_H
```

```c
// src/mathx.c
#include "mathx.h"
#include "raylib.h"
#include <math.h>

// Pi and a small length that counts as zero.
#define MATHX_PI 3.14159265f
#define MATHX_EPS 0.0001f

/**
 * @brief Dot product of two 3D vectors
 *
 * @param a first vector
 * @param b second vector
 * @return dot product
 */
static float dot(Vector3 a, Vector3 b) {
  return a.x * b.x + a.y * b.y + a.z * b.z;
}

/**
 * @brief Nearest non-negative root of a*t^2 + 2*b*t + c = 0
 *
 * @param a quadratic coefficient
 * @param b half the linear coefficient
 * @param c constant
 * @return root, or -1 when there is none in front
 */
static float first_hit(float a, float b, float c) {
  float disc = b * b - a * c;
  if (disc < 0.0f)
    return -1.0f;
  float t = (-b - sqrtf(disc)) / a;
  return t >= 0.0f ? t : (-b + sqrtf(disc)) / a;
}

float mathx_lerp(float a, float b, float t) { return a + (b - a) * t; }

float mathx_inv_lerp(float v, float a, float b) {
  if (fabsf(b - a) < MATHX_EPS)
    return 0.0f;
  return (v - a) / (b - a);
}

float mathx_remap(float v, float in_lo, float in_hi, float out_lo,
                  float out_hi) {
  float t = mathx_inv_lerp(v, in_lo, in_hi);
  return mathx_lerp(out_lo, out_hi, t);
}

float mathx_smoothstep(float t) {
  t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
  return t * t * (3.0f - 2.0f * t);
}

float mathx_wrap_angle(float a) {
  if (!isfinite(a))
    return 0.0f;
  a = fmodf(a, 2.0f * MATHX_PI);
  if (a >= MATHX_PI)
    return a - 2.0f * MATHX_PI;
  return a < -MATHX_PI ? a + 2.0f * MATHX_PI : a;
}

float mathx_lerp_angle(float a, float b, float t) {
  return a + mathx_wrap_angle(b - a) * t;
}

Vector3 mathx_normalize(Vector3 v) {
  float len = sqrtf(dot(v, v));
  if (len < MATHX_EPS)
    return (Vector3){0, 0, 0};
  return (Vector3){v.x / len, v.y / len, v.z / len};
}

Vector3 mathx_reflect(Vector3 d, Vector3 n) {
  float k = 2.0f * dot(d, n);
  return (Vector3){d.x - n.x * k, d.y - n.y * k, d.z - n.z * k};
}

bool mathx_ray_plane(Vector3 o, Vector3 d, Vector3 n, float dist, float *t) {
  float den = dot(d, n);
  if (fabsf(den) < MATHX_EPS)
    return false;
  *t = (dist - dot(o, n)) / den;
  return *t >= 0.0f;
}

bool mathx_ray_sphere(Vector3 o, Vector3 d, Vector3 c, float r, float *t) {
  Vector3 m = {o.x - c.x, o.y - c.y, o.z - c.z};
  *t = first_hit(dot(d, d), dot(m, d), dot(m, m) - r * r);
  return *t >= 0.0f;
}
```

```c
// src/game.c
#include "game.h"
#include "mathx.h"
#include "raylib.h"
#include <math.h>

// Mover travel in pixels.
#define MOVE_X0 100.0f
#define MOVE_X1 700.0f
// Arrow pivot.
#define PIVOT_X 400.0f
#define PIVOT_Y 380.0f
// Ray origin and sphere.
#define ORIGIN_X 400.0f
#define ORIGIN_Y 225.0f
#define SPHERE_X 600.0f
#define SPHERE_Y 150.0f
#define SPHERE_R 60.0f
// Crossings per second: 0.5 is one crossing every 2 seconds.
#define PHASE_SPEED 0.5f
// Arrow smoothing per frame.
#define ARROW_STEP 0.1f

// Position in the cycle: 0..1 going right, 1..2 coming back.
static float t;
// Smoothed arrow angle.
static float arrow;

/**
 * @brief Angle from the pivot to the mouse
 *
 * @param none
 * @return angle in radians
 */
static float target_angle(void) {
  Vector2 m = GetMousePosition();
  return atan2f(m.y - PIVOT_Y, m.x - PIVOT_X);
}

/**
 * @brief Advance the cycle and the arrow
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  t += dt * PHASE_SPEED;
  if (t > 2.0f)
    t -= 2.0f;
  arrow = mathx_lerp_angle(arrow, target_angle(), ARROW_STEP);
}

/**
 * @brief Unit direction from the ray origin to the mouse
 *
 * @param none
 * @return direction
 */
static Vector3 ray_dir(void) {
  Vector2 m = GetMousePosition();
  return mathx_normalize((Vector3){m.x - ORIGIN_X, m.y - ORIGIN_Y, 0.0f});
}

/**
 * @brief Draw the eased moving square
 *
 * @param none
 * @return none
 */
static void draw_mover(void) {
  float u = mathx_smoothstep(t <= 1.0f ? t : 2.0f - t);
  float x = mathx_lerp(MOVE_X0, MOVE_X1, u);
  DrawRectangle((int)x - 10, 215, 20, 20, MAROON);
}

/**
 * @brief Draw the arrow that chases the mouse
 *
 * @param none
 * @return none
 */
static void draw_arrow(void) {
  Vector2 p = {PIVOT_X + cosf(arrow) * 40.0f, PIVOT_Y + sinf(arrow) * 40.0f};
  DrawCircle((int)PIVOT_X, (int)PIVOT_Y, 4.0f, DARKGRAY);
  DrawLine((int)PIVOT_X, (int)PIVOT_Y, (int)p.x, (int)p.y, DARKGRAY);
}

/**
 * @brief Draw the ray-sphere hit point
 *
 * @param o origin
 * @param d direction
 * @param t hit distance
 * @return none
 */
static void draw_hit(Vector3 o, Vector3 d, float t) {
  DrawCircle((int)(o.x + d.x * t), (int)(o.y + d.y * t), 6.0f, RED);
}

/**
 * @brief Whether the ray from the origin hits the sphere
 *
 * @param o origin
 * @param d direction
 * @param t receives the hit distance
 * @return true on a hit
 */
static bool sphere_hit(Vector3 o, Vector3 d, float *t) {
  return mathx_ray_sphere(o, d, (Vector3){SPHERE_X, SPHERE_Y, 0}, SPHERE_R, t);
}

/**
 * @brief Draw the sphere and the hit point when there is one
 *
 * @param o ray origin
 * @param d ray direction
 * @return none
 */
static void draw_sphere(Vector3 o, Vector3 d) {
  float t_hit;
  bool hit = sphere_hit(o, d, &t_hit);
  DrawCircleLines((int)SPHERE_X, (int)SPHERE_Y, SPHERE_R,
                  hit ? RED : LIGHTGRAY);
  if (hit)
    draw_hit(o, d, t_hit);
}

/**
 * @brief Draw the ray and the sphere it is tested against
 *
 * @param none
 * @return none
 */
static void draw_ray(void) {
  Vector3 o = {ORIGIN_X, ORIGIN_Y, 0}, d = ray_dir();
  draw_sphere(o, d);
}

/**
 * @brief Draw the mover and the arrow
 *
 * @param none
 * @return none
 */
static void draw_demos(void) {
  draw_mover();
  draw_arrow();
}

/**
 * @brief Draw the live values and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("t %.2f  arrow %.2f", t, arrow), 10, 10, 16, DARKGRAY);
  DrawText("move the mouse to aim", 10, 30, 16, GRAY);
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
  draw_demos();
  draw_ray();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x24: Math");
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x24-math-extensions
make run
```

## Line by line

### `dot`

Three multiplies and two adds. Every 3D helper in this lesson is built from it: length is `sqrt(dot(v, v))`, projection is `dot(d, n)`, and the sphere coefficients are dots.

### `first_hit`

```c
float disc = b * b - a * c;
if (disc < 0.0f)
  return -1.0f;
float t = (-b - sqrtf(disc)) / a;
return t >= 0.0f ? t : (-b + sqrtf(disc)) / a;
```

The discriminant decides whether the line touches the sphere. The near root is preferred; if it is behind, the far root is returned (possibly still negative, which the caller rejects). `-1` is the sentinel for "no hit in front".

### `mathx_lerp`

The one-line interpolation used everywhere: positions, colors, camera smoothing.

### `mathx_inv_lerp`

Divides by the span - guarded against zero. Without the guard, equal endpoints produce infinity or NaN.

### `mathx_remap`

Inverse then forward: the value keeps its relative position in the new range.

### `mathx_smoothstep`

Clamps `t` to `0..1`, then applies `t*t*(3 - 2t)`, whose derivative is zero at both ends - the "smooth" in the name.

### `mathx_wrap_angle`

`fmodf(a, 2*pi)` is the remainder after dividing by one full turn, about 6.283. For `a = 20.0` that is 3 whole turns (18.850) and 1.150 left over. The remainder can still be anything between `-2*pi` and `2*pi`, so one more turn is added or subtracted when it is outside `[-pi, pi)`: a remainder of 4.712 (three quarters of a turn) becomes -1.571 (one quarter the other way). `pi` itself maps to `-pi`, because the range includes its left end and not its right end.

Why not a loop such as `while (a >= pi) a -= 2*pi;`? A `float` keeps only about 7 digits. At 300,000,000 the nearest floats are 32 apart, so subtracting 6.283 rounds straight back to the same number and the loop never ends. `fmodf` takes one step at any size. The first check catches infinity and NaN ("not a number"), which have no direction at all, and answers 0.

### `mathx_lerp_angle`

Interpolates by the wrapped difference, so the path is always the short arc.

### `mathx_normalize`

Length via dot, zero guard, divide each component. Returning zero for zero keeps callers free of NaN.

### `mathx_reflect`

`k = 2 * (d·n)`, then subtract `n * k`. For unit `n` this flips the normal component and keeps the tangent.

### `mathx_ray_plane`

Denominator `d·n` is the approach speed. Near zero means parallel. `t` is computed, then checked for being in front. On `false`, `t` may hold a negative value - callers must use it only when `true` is returned.

### `mathx_ray_sphere`

`m` is the origin relative to the center. `first_hit` receives `a = d·d`, `b = m·d`, `c = m·m - r²` - the quadratic from the derivation. No square root is taken for a miss.

### The game

`update` advances the ping-pong phase and chases the mouse angle. The phase `t` counts from 0 to 2 and then starts over. `draw_mover` folds it: from 0 to 1 it is used as it is, and from 1 to 2 it becomes `2 - t`, so 1.25 turns into 0.75 and the square travels back the way it came. Then `smoothstep` and `lerp` place the square. `ray_dir` normalizes the mouse offset - the guard prevents NaN when the mouse sits exactly on the origin. `draw_ray` tests the sphere and marks the hit.

## Under the hood

- **Float precision.** `fabsf(a - b) < eps` is the correct way to compare computed floats; `==` is for exact values such as 0 and 1 in the tests.
- **Epsilon choice.** `0.0001` is arbitrary but consistent. Too small and parallel rays slip through; too large and legitimate near-parallel hits are rejected.
- **Normalized directions.** Hit distances are only comparable in world units when `d` is unit length. `mathx_ray_sphere` handles any `d` through `a = d·d`, but `t` then scales with `|d|`.
- **Geometric vs algebraic.** The plane formula is a projection argument; the sphere is a quadratic. Both come from substituting the ray into the shape's equation - the general method for any implicit surface.
- **Alternative ray tests.** The slab method intersects axis-aligned boxes with three interval overlaps; triangles use Moller-Trumbore. Same idea, different algebra.
- **Angle wrap cost.** `fmodf` does the same small amount of work for any input. Precision still fades with size: near 300,000,000 neighboring floats are 32 radians apart, so the wrapped answer is in range but no longer means much. Wrap angles every frame and they stay small.
- **Easing families.** Smoothstep is one of many: quad, cubic, sine, elastic. All map `[0,1]` to `[0,1]` with different shapes; the interpolation helpers are the same.
- **Testability.** Pure functions with no window, no globals, no allocation - the tests call them directly and compare with a tolerance.

## Testing

`make test` runs `tests/mathx_test.c` against the real `mathx.c`:

- lerp hits both ends and the middle
- inverse lerp and its degenerate equal-endpoint case
- remap moves `5` from `[0,10]` to `[100,200]` as `150`
- smoothstep clamps and eases
- angles wrap, including `pi` and multiples of `3*pi/2`
- angles as large as 1e30, and infinity and NaN, return at once with a value in range
- angle interpolation takes the short way across the wrap
- normalize handles `(3,4,0)` and the zero vector
- reflection flips the normal component
- ray-plane hits in front and rejects parallel and backward rays
- ray-sphere hits, misses, exits from inside, and ignores a sphere behind the start

The ray tests are the ones that catch sign errors: a sphere behind the origin must not report a hit.

## Common mistakes

- **Normalizing zero.** NaN spreads through positions and makes everything vanish.
- **Lerping angles without wrapping.** The arrow spins the long way.
- **Comparing floats with `==`.** Use a tolerance except for exact constants.
- **Forgetting the `t < 0` check.** You hit things behind you.
- **Dividing by a near-zero denominator.** Parallel rays give huge or infinite `t`.
- **Mixing normalized and unnormalized directions.** Distances stop being distances.
- **Using `atan` instead of `atan2`.** Opposite quadrants collapse.
- **Squared versus unsquared distance.** Pick one convention per function.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The arrow turns towards the mouse the short way around, also when you cross the left side.
- The mover slides to one end and back again without a jump.
- `make test` finishes at once, although it asks for the angle 1e30.
- You can work out `mathx_lerp(10, 20, 0.25)` by hand: it is 12.5.

## Exercises

1. Add `mathx_clamp(float v, float lo, float hi)` and `mathx_clamp01`.
2. Implement `mathx_ray_box` with the slab method.
3. Add `mathx_ray_triangle` with the Moller-Trumbore algorithm.
4. Add easing functions: ease-in, ease-out, ease-in-out quad.
5. Add `mathx_wrap_positive`, which folds an angle into `[0, 2*pi)` instead.
6. Add `mathx_approach(float current, float target, float step)`.
7. Use the ray tests to pick a cube in `0x1E`.
8. Add a `mathx_project` that projects a vector onto another.

## Answers

1. `return v < lo ? lo : (v > hi ? hi : v);`, and `mathx_clamp01(v)` is `mathx_clamp(v, 0, 1)`. NaN fails both comparisons and comes back as NaN; decide whether you want that.
2. For each axis, find where the ray enters and leaves the two planes of the box. Keep the largest entry and the smallest exit. The ray hits when entry <= exit and exit >= 0. When a direction part is 0, check whether the start lies between the planes instead of dividing.
3. It solves for the distance and two weights u and v at once. The hit is inside when u >= 0, v >= 0 and u + v <= 1. Test it with a ray through the middle, one past each edge and one parallel to the triangle.
4. Ease-in is `t * t`, ease-out is `1 - (1 - t) * (1 - t)`. In-out uses `2 * t * t` below 0.5 and `1 - 2 * (1 - t) * (1 - t)` above. All of them must give 0 at 0 and 1 at 1; in-out gives 0.5 at 0.5.
5. Wrap with `mathx_wrap_angle` first and add `2 * PI` when the result is negative. An angle of -90 degrees becomes 270.
6. `float d = target - current; if (fabsf(d) <= step) return target; return current + (d > 0 ? step : -step);`. Unlike a lerp it arrives exactly, after a known number of steps. From 0 to 10 with step 3 it gives 3, 6, 9, 10.
7. Get the ray with `GetScreenToWorldRay`, test every cube with your `mathx_ray_box`, and keep the smallest distance. The first hit you find is not always the nearest one.
8. `k = dot(v, onto) / dot(onto, onto)`, and the result is `onto * k`. Return the zero vector when `onto` has length 0. Projecting (3, 4, 0) onto the x axis gives (3, 0, 0).

## What you learned

- Small pure math helpers with names and tests prevent duplicated sign bugs.
- `lerp`, inverse lerp and remap convert between ranges; smoothstep eases with flat ends.
- Angles are periodic and need wrapping for correct interpolation.
- Normalizing a zero vector must be guarded, or NaN spreads.
- Reflection is `d - 2(d·n)n`.
- A ray is `o + t*d`; substituting it into a shape's equation gives plane and sphere intersections, with the parallel and behind cases rejected.
- The discriminant decides whether a sphere is hit at all.

## Next

[Lesson 0x25 - Render Targets](chapter-0x25-render-targets.md): drawing into a texture
instead of the screen, the foundation for post-processing and split views.
