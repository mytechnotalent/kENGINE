# Lesson 0x88 - Hitscan

> **Before you start:** [Lesson 0x87 - Weapon Switching](chapter-0x87-weapon-switching.md)
>
> **Goal:** make shots mean something. A hitscan ray is tested against a list of axis-aligned boxes and keeps the nearest hit: distance, identity and position. The slab test handles parallel axes, origins inside a box and the distance limit, and every one of those edge cases is tested. The demo casts a ray from the eye toward the mouse across a field of boxes and highlights what it hits.
>
> **Files:** [`lessons/0x88-hitscan/`](../lessons/0x88-hitscan/)

Controls: move the mouse to aim, `Esc` exits.

By the end you will be able to explain the slab method for ray-box intersection, why parallel axes are special, why the near distance wins over the far one, and how a "best so far" scan turns many box tests into one hit.

## What you need

- Lessons `0x48` (3D collision) and `0x87` (weapon switching) finished
- `clang-format` for the format check

## A box is three slabs

An axis-aligned box is the overlap of three slabs - one interval per axis:

```
x in [min.x, max.x],  y in [min.y, max.y],  z in [min.z, max.z]
```

A ray enters each slab at some distance and leaves it at another. The ray is inside the box exactly where all three "inside" intervals **overlap**. So the test is:

1. For each axis, compute the distances where the ray crosses the slab's low and high planes.
2. Intersect the three intervals.
3. If the intersection is non-empty and reaches forward from the origin, the ray hits - and the near end of the intersection is the entry distance.

```c
static bool clamp_slab(float o, float d, float lo, float hi, float *t) {
  if (fabsf(d) < 1e-6f)
    return o >= lo && o <= hi;
  float t1 = (lo - o) / d, t2 = (hi - o) / d;
  t[0] = fmaxf(t[0], fminf(t1, t2));
  t[1] = fminf(t[1], fmaxf(t1, t2));
  return t[0] <= t[1];
}
```

- `(lo - o) / d` is the distance to the plane `x = lo`: the plane's offset from the origin divided by how fast the ray approaches it.
- `fminf(t1, t2)` and `fmaxf(t1, t2)` order the two crossings without caring which plane was hit first - a ray going the other way swaps them, and the min/max handles it.
- `t[0]` keeps the largest near crossing (the interval can only shrink), `t[1]` the smallest far one.
- An empty interval (`t[0] > t[1]`) means the slab was missed, and the whole box test can stop.

## Parallel rays are the edge case

When `d` is zero the ray never crosses the slab's planes - the division would be zero over zero or explode. The correct answer: the ray is parallel, so it is either **always** inside that slab or **never**, decided by the origin alone:

```c
if (fabsf(d) < 1e-6f)
  return o >= lo && o <= hi;
```

A tiny epsilon instead of `== 0` treats almost-parallel rays as parallel, where the division result would be enormous and dominated by rounding anyway. This one line is the difference between a robust ray test and one that hits a box it grazes or misses one it pierces - and the test suite checks it on both sides.

## Clamping all three axes

```c
static bool clamp_box(const hs_box_t *b, Vector3 o, Vector3 d, float *t) {
  bool ok = clamp_slab(o.x, d.x, b->min.x, b->max.x, t);
  ok = clamp_slab(o.y, d.y, b->min.y, b->max.y, t) && ok;
  ok = clamp_slab(o.z, d.z, b->min.z, b->max.z, t) && ok;
  return ok && t[0] <= t[1];
}
```

Each axis narrows the same interval, and the result is the AND of the three. Writing `clamp_slab(...) && ok` - call first, then the accumulated flag - keeps the later axes running even after a miss, which costs nothing and keeps every clamp applied to the interval.

## Nearest wins

```c
static hs_hit_t consider(hs_hit_t best, const hs_box_t *b, Vector3 o,
                         Vector3 d) {
  float t;
  if (!hits_box(b, o, d, best.t, &t) || (best.hit && t >= best.t))
    return best;
  return (hs_hit_t){true, t, b->id, Vector3Add(o, Vector3Scale(d, t))};
}

hs_hit_t hs_cast(const hs_box_t *boxes, int count, Vector3 o, Vector3 d,
                 float max) {
  hs_hit_t best = {false, max, -1, {0}};
  for (int i = 0; i < count; ++i)
    best = consider(best, &boxes[i], o, d);
  return best;
}
```

The "best so far" scan from the earlier raycast lessons:

- `best` starts as a miss with `t = max`, so the first real hit always beats it.
- Each box is tested only up to `best.t` - `hits_box` takes the current best as its limit - so boxes beyond a nearer hit are cut off for free. That is the distance limit and the nearest-wins rule in one parameter.
- A hit is a value, not a pointer into the array: `id` remembers what was hit and `p` where, so the result survives the array going away.
- The second half of the guard settles ties. When two boxes start at exactly the same distance, `t >= best.t` keeps the one that was found first, so the answer does not depend on rounding. The guard asks `best.hit` first, because a hit exactly at the maximum distance still counts.
- The hit position is reconstructed from origin, direction and distance - the same `o + d * t` as every parametric point in the book.

## Direction units

`t` is measured in units of `d`'s length. With a unit direction, `t` is meters; with `d = (2,0,0)`, a hit at `t = 1` is 2 world units away. Keeping directions unit-length at the call site makes distances meaningful - the test pins the non-unit case so the contract is explicit.

## The demo

Five boxes, an eye at the left, and a ray toward the mouse. The hit box is outlined in gold, the ray is drawn to the hit point or to the maximum distance, and the HUD prints the id and distance. Sweep the mouse: the highlighted box changes when a nearer one crosses the ray, and the marker slides along the box's face.

## New words

| Word | Meaning |
| --- | --- |
| hitscan | an instant ray instead of a moving projectile |
| slab | the space between two parallel planes |
| interval | the near-to-far range of a ray inside a slab |
| entry distance | where the ray first enters the box |
| parallel axis | an axis the direction never moves along |
| epsilon | a small tolerance for "almost zero" |
| nearest wins | the smallest valid `t` is the hit |
| best so far | the scan that keeps only the nearest |
| direction units | `t` measured in lengths of the direction |

## The code

```
src/
  main.c      <- entry point
  game.c      <- boxes, aim and highlight
  game.h
  hitscan.c   <- slab test and nearest scan
  hitscan.h
tests/
  hitscan_test.c <- hit, miss, nearest, inside, parallel, zero, behind,
                    max, units, empty, tie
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
// src/hitscan.h
#ifndef HITSCAN_H
#define HITSCAN_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief An axis-aligned box with an identity
 */
typedef struct {
  Vector3 min; // Low corner.
  Vector3 max; // High corner.
  int id;      // What it is.
} hs_box_t;

/**
 * @brief The nearest thing a ray hit
 */
typedef struct {
  bool hit;  // False when nothing was hit.
  float t;   // Distance along the ray in direction units.
  int id;    // Box id.
  Vector3 p; // Hit position.
} hs_hit_t;

/**
 * @brief Cast a ray against boxes and keep the nearest hit
 *
 * A ray parallel to an axis only hits a box whose slab contains it, an
 * origin inside a box hits at zero, and boxes beyond the limit are
 * ignored.
 *
 * @param boxes boxes
 * @param count number of boxes
 * @param o origin
 * @param d direction, need not be unit
 * @param max maximum distance in direction units
 * @return hit, with hit.hit false when nothing was hit
 */
hs_hit_t hs_cast(const hs_box_t *boxes, int count, Vector3 o, Vector3 d,
                 float max);

#endif // HITSCAN_H
```

```c
// src/hitscan.c
#include "hitscan.h"
#include "raymath.h"
#include <math.h>

/**
 * @brief Clamp an interval by one axis slab
 *
 * A ray parallel to the axis keeps the interval only when it lies
 * inside the slab.
 *
 * @param o origin component
 * @param d direction component
 * @param lo slab low
 * @param hi slab high
 * @param t interval, {near, far}
 * @return false when the axis misses
 */
static bool clamp_slab(float o, float d, float lo, float hi, float *t) {
  if (fabsf(d) < 1e-6f)
    return o >= lo && o <= hi;
  float t1 = (lo - o) / d, t2 = (hi - o) / d;
  t[0] = fmaxf(t[0], fminf(t1, t2));
  t[1] = fminf(t[1], fmaxf(t1, t2));
  return t[0] <= t[1];
}

/**
 * @brief Clamp the interval by all three axes of a box
 *
 * @param b box
 * @param o origin
 * @param d direction
 * @param t interval
 * @return false when any axis misses
 */
static bool clamp_box(const hs_box_t *b, Vector3 o, Vector3 d, float *t) {
  bool ok = clamp_slab(o.x, d.x, b->min.x, b->max.x, t);
  ok = clamp_slab(o.y, d.y, b->min.y, b->max.y, t) && ok;
  ok = clamp_slab(o.z, d.z, b->min.z, b->max.z, t) && ok;
  return ok && t[0] <= t[1];
}

/**
 * @brief Nearest entry distance of a ray into a box
 *
 * @param b box
 * @param o origin
 * @param d direction
 * @param max maximum distance
 * @param t receives the distance
 *
 * @return true on a hit within the limit
 */
static bool hits_box(const hs_box_t *b, Vector3 o, Vector3 d, float max,
                     float *t) {
  float range[2] = {0.0f, max};
  if (!clamp_box(b, o, d, range))
    return false;
  *t = range[0];
  return true;
}

/**
 * @brief Keep the nearer of a hit and a box
 *
 * @param best best hit so far
 * @param b box
 * @param o origin
 * @param d direction
 *
 * @return the nearer hit
 */
static hs_hit_t consider(hs_hit_t best, const hs_box_t *b, Vector3 o,
                         Vector3 d) {
  float t;
  if (!hits_box(b, o, d, best.t, &t) || (best.hit && t >= best.t))
    return best;
  return (hs_hit_t){true, t, b->id, Vector3Add(o, Vector3Scale(d, t))};
}

hs_hit_t hs_cast(const hs_box_t *boxes, int count, Vector3 o, Vector3 d,
                 float max) {
  hs_hit_t best = {false, max, -1, {0}};
  for (int i = 0; i < count; ++i)
    best = consider(best, &boxes[i], o, d);
  return best;
}
```

```c
// src/game.c
#include "game.h"
#include "hitscan.h"
#include "raylib.h"
#include "raymath.h"

// Boxes in the demo.
#define N 5
// Maximum shot distance.
#define MAX_T 900.0f

// The boxes and the eye.
static hs_box_t boxes[N];
static Vector3 eye = {100, 50, 0};

/**
 * @brief Build the demo boxes
 *
 * @param none
 * @return none
 */
static void build(void) {
  boxes[0] = (hs_box_t){{520, 60, -1}, {620, 200, 1}, 0};
  boxes[1] = (hs_box_t){{200, 260, -1}, {420, 360, 1}, 1};
  boxes[2] = (hs_box_t){{600, 280, -1}, {700, 420, 1}, 2};
  boxes[3] = (hs_box_t){{80, 120, -1}, {160, 220, 1}, 3};
  boxes[4] = (hs_box_t){{300, 80, -1}, {380, 160, 1}, 4};
}

/**
 * @brief The ray from the eye toward the mouse
 *
 * @param none
 * @return unit direction
 */
static Vector3 aim(void) {
  Vector2 m = GetMousePosition();
  Vector2 d = Vector2Subtract(m, (Vector2){eye.x, eye.y});
  Vector2 u = Vector2Normalize(d);
  return (Vector3){u.x, u.y, 0};
}

/**
 * @brief Draw the boxes, highlighting the hit one
 *
 * @param h hit
 * @return none
 */
static void draw_boxes(const hs_hit_t *h) {
  for (int i = 0; i < N; ++i)
    DrawRectangleLines((int)boxes[i].min.x, (int)boxes[i].min.y,
                       (int)(boxes[i].max.x - boxes[i].min.x),
                       (int)(boxes[i].max.y - boxes[i].min.y),
                       h->hit && h->id == i ? GOLD : LIGHTGRAY);
}

/**
 * @brief Draw the shot ray and its hit marker
 *
 * @param h hit
 * @return none
 */
static void draw_shot(const hs_hit_t *h) {
  Vector3 dir = aim();
  Vector3 end = h->hit ? h->p : Vector3Add(eye, Vector3Scale(dir, MAX_T));
  DrawLineV((Vector2){eye.x, eye.y}, (Vector2){end.x, end.y}, MAROON);
  if (h->hit)
    DrawCircleV((Vector2){h->p.x, h->p.y}, 6.0f, MAROON);
}

/**
 * @brief Draw the hit readout and the hints
 *
 * @param h hit
 * @return none
 */
static void draw_hud(const hs_hit_t *h) {
  DrawText(
      TextFormat("hit %d  t %.0f", h->hit ? h->id : -1, h->hit ? h->t : 0.0f),
      10, 10, 16, DARKGRAY);
  DrawText("move the mouse   Esc quit", 10, 30, 16, GRAY);
}

/**
 * @brief Draw the boxes, the ray and the HUD
 *
 * @param h hit
 * @return none
 */
static void draw_parts(const hs_hit_t *h) {
  draw_boxes(h);
  draw_shot(h);
  draw_hud(h);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  hs_hit_t h = hs_cast(boxes, N, eye, aim(), MAX_T);
  BeginDrawing();
  ClearBackground(RAYWHITE);
  draw_parts(&h);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x88: Hitscan");
  build();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x88-hitscan
make run
```

Sweep the mouse around the boxes: the gold outline is the nearest box on the ray, the dot is where the ray enters it, and the HUD shows its id and distance. Aim between boxes and the ray runs to its maximum length.

## Line by line

### `hs_box_t` and `hs_hit_t`

A box is two corners and an id; a hit is a flag, a distance, an id and a position. Both plain values - no pointers, no ownership.

### `clamp_slab`

The parallel guard, the two plane crossings, and the interval update. The heart of the lesson.

### `clamp_box`

Three slabs on one interval, ANDed.

### `hits_box`

Starts the interval at `[0, max]` - forward only, within the limit - and returns the near end on success.

### `consider`

Test one box against the best so far and build the hit value.

### `hs_cast`

Initialize to a miss at the limit, scan every box.

### The demo

`build` fills the boxes, `aim` turns the mouse into a unit direction, and the draw helpers highlight, trace and report - each reading the one `hs_hit_t`.

## Under the hood

- **Against real geometry.** A level's walls are boxes or cells; casting many short rays per frame (shots, line of sight, light) is the same function over a bigger array. `0x8F` shoots at enemies, which are boxes too.
- **Projectiles.** A projectile is a hitscan cast once per frame along the segment it travels - the same code with a growing `max`.
- **Broad phase.** Thousands of boxes want a spatial hash (`0x33`) or a BVH first, so only near boxes reach the slab test.
- **Sphere and capsule targets.** Enemies often use a sphere or capsule hit shape; `0x24` already has the sphere test, and a capsule is a segment-sphere test.
- **Slab robustness.** Epsilon choices trade grazing hits against misses; production code often pads boxes slightly rather than tune the epsilon.
- **Direction units.** Normalizing once at the call site makes every downstream distance comparable - a small rule that prevents big confusions.
- **Hit point uses.** The position feeds decals, blood, sparks and sound placement - everything a shot spawns.
- **Determinism.** A later box replaces the best one only when it is strictly nearer, so the first box in the array wins a tie. The tests pin that and nearest-wins.

## Testing

`make test` runs `tests/hitscan_test.c` against the real `hitscan.c`:

- a straight shot hits the near face at the right distance, id and point
- a shot beside the box misses
- the nearest of two boxes wins even when it comes later in the array
- a shot from inside hits at zero
- a parallel ray outside its slab misses
- a zero direction hits only from inside
- a box behind the origin is not hit
- the maximum distance cuts off far boxes
- distances are in direction units for a non-unit direction
- of two boxes at the same distance the first one wins
- an empty world misses with id -1

The parallel and inside cases are the ones that separate a real slab test from a naive one.

## Common mistakes

- **Dividing by a zero direction.** The parallel guard exists for that.
- **Testing `d == 0` exactly.** Almost-parallel rays overflow the division.
- **Using the far crossing as the hit.** The near end is where the ray enters.
- **Not starting the interval at zero.** Boxes behind the shooter would hit.
- **Forgetting the max limit.** Shots through the whole level.
- **Keeping the first hit instead of the nearest.** Array order becomes the outcome.
- **Returning a pointer into the boxes.** Copy the id and the point.
- **Assuming unit directions.** Distances are only meters when the direction is.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The gold outline is always on the first box the ray meets.
- The dot sits on the edge of the box, never inside.
- Aiming between the boxes draws the ray to its full length.
- `make test` ends without an assertion message.

## Exercises

1. Return the exit distance too, for drawing the ray through the box.
2. Add box padding to absorb grazing rays.
3. Cast against 1000 boxes and time it - then add a spatial hash.
4. Use the hit point to spawn a spark particle at the impact.
5. Make enemies spheres and reuse the `0x24` sphere test in the same scan.
6. Cast a segment (limited ray) for a projectile's frame movement.
7. Add a per-box material id and draw the hit with its color.
8. Write a test that fires random rays at random boxes and compares against a brute-force point-sampling oracle.

## Answers

1. `t[1]` already holds it. Return it through a second pointer and stop the drawing at `o + d * t[1]`.
2. Subtract the padding from `min` and add it to `max` before the test. Two units are enough to catch a grazing ray.
3. Put the cast into a loop and measure with `GetTime`. The time grows in step with the number of boxes; the grid from `0x33` tests only the cells the ray crosses.
4. `hit.p` is the position. Start the particles there and send them back along `-d`.
5. Keep a second array and compare its nearest `t` with `best.t`. The smaller one wins.
6. Use the movement as `d` and `max = 1`. `0x89` does exactly this.
7. Add an `int material` to `hs_box_t`, find the box by its id, and look up a color.
8. Walk along the ray in steps of 0.01 and report the first point inside a box. The two distances may differ by at most one step.

## What you learned

- The slab method turns ray-box intersection into three interval clamps.
- Parallel axes are decided by the origin, not the division.
- The near crossing is the entry; an empty interval is a miss.
- A best-so-far scan gives nearest-wins and the distance limit together.
- Hit results as plain values survive the data they came from.
- Distances are in direction units - normalize to make them meaningful.

## Next

[Lesson 0x89 - Projectiles](chapter-0x89-projectiles.md): shots that travel - speed, gravity and stepwise collision along the way.
