# Lesson 0x48 - 3D Collision

> **Before you start:** [Lesson 0x47 - Fog](chapter-0x47-fog.md)
>
> **Goal:** start block 10 with collision in three dimensions. Test box-vs-box overlap, sphere-vs-box contact (including corners), and ray-vs-box with the slab method, then drive a sphere through a field of boxes while a camera ray picks the nearest one.
>
> **Files:** [`lessons/0x48-3d-collision/`](../lessons/0x48-3d-collision/)

Controls: `WASD` move the sphere, `F` dashes it away from you, arrow keys turn the camera, `Esc` exits.

By the end you will be able to explain the box and sphere shapes, why sphere-box is a closest-point test, how the slab method intersects a ray with a box, why touching counts, and where broad phase fits.

## What you need

- Lesson `0x47` finished
- `clang-format` for the format check

## Shapes and why these two

- **AABB** (axis-aligned bounding box): cheap, no rotation, ideal for walls, crates and broad-phase bounds.
- **Sphere**: rotation-invariant, one distance test, ideal for characters, projectiles and quick bounds.
- **OBB**: a rotated box - tighter, more expensive.
- **Capsule**: a swept sphere - the standard character shape, since a cylinder with round caps fits a humanoid and slides around corners.

The pair box/sphere covers most of a first 3D game, and both tests are a handful of lines.

## Box vs box

Two AABBs overlap when their intervals overlap on **all three axes**:

```
a overlaps b  iff  a.min.x <= b.max.x and b.min.x <= a.max.x
              and  a.min.y <= b.max.y and b.min.y <= a.max.y
              and  a.min.z <= b.max.z and b.min.z <= a.max.z
```

This is the separating axis theorem for AABBs: the axes are the six face normals, and if no axis separates them, they overlap. The comparisons are `<=`, so boxes that touch exactly count as overlapping - a convention to choose and keep consistent.

## Sphere vs box

Clamp the sphere center into the box to get the closest point:

```c
Vector3 c = {Clamp(p.x, b.min.x, b.max.x), Clamp(p.y, b.min.y, b.max.y),
             Clamp(p.z, b.min.z, b.max.z)};
return Vector3DistanceSqr(c, p) <= r * r;
```

If the center is inside, the closest point is the center and the distance is 0 - always a hit. If it is outside near a face, the distance is to the face. Near a corner, the distance is to the corner, which a naive bounding-box expansion would get wrong. This is the 2D test from `0x3B` with a third clamp.

## Ray vs box: the slab method

A ray is `p(t) = origin + t * dir` for `t >= 0`. A box is the intersection of three slabs (one per axis). For each axis, the ray is inside the slab between two t values:

```
t_lo = (min - origin) / dir
t_hi = (max - origin) / dir
near = min(t_lo, t_hi), far = max(t_lo, t_hi)
```

Intersect the intervals over all axes:

```
t0 = max(near values, 0)     entry
t1 = min(far values)         exit
hit if t0 <= t1
```

The `max` with 0 handles an origin inside the box: entry is the origin itself (`t = 0`). A parallel axis (`dir = 0`) has no interval - the origin must already be within the slab on that axis or the ray misses.

`t` is measured in units of `dir`'s length: with a unit direction it is a world distance, with an unnormalized one it is a multiple of the direction. Normalize when you need meters.

In 2D the same method works with two slabs instead of three.

## Swept tests

Testing only the end position misses thin walls. A box moving 10 units in one step can start in front of a wall and end behind it without ever overlapping it. That is **tunneling**. A **swept test** checks the whole path.

The trick: shrink the moving box to a point and grow the wall by the same amount. The point then follows a ray, and `ray_box` already solves that:

```c
box_t grown = {Vector3Subtract(b.min, half), Vector3Add(b.max, half)};
return ray_box(center, move, grown, t) && *t <= 1.0f;
```

The direction is the whole move, so `t` is a fraction of it: 0 is the start, 1 the end. Example: a box with half size 0.5 at `x = -5` moves 10 units toward a wall that spans -0.1 to 0.1. The grown wall spans -0.6 to 0.6, contact is at `x = -0.6`, and `t = 4.4 / 10 = 0.44`. Moving only 44% of the way stops the box exactly at the wall.

## What collision is used for

- **Movement:** keep the player out of walls.
- **Picking:** the ray under the mouse chooses an object.
- **Shooting:** hitscan bullets are a ray test, then a sphere/box test for the target.
- **Line of sight:** AI vision is a ray against occluders.
- **Triggers:** overlap regions that fire events.
- **Broad phase:** a spatial hash (`0x33`) finds candidate boxes before exact tests.

Detection answers "do they touch"; resolution decides what to do - push out, slide, bounce, stop. The minimum translation vector (MTV) is the shortest push that separates two shapes.

## The demo

A sphere moves on the floor with `WASD`. Twelve boxes are scattered around; any box the sphere overlaps is drawn red, the rest gray. Walking does not stop at boxes, because this lesson detects contact and does not resolve it. The dash does stop: `F` sweeps the sphere's bounding box 6 units away from you and ends at the first box in the way. The camera casts a ray forward every frame with the slab test and marks the nearest box hit with a gold dot, showing both a sphere test and a ray test continuously.

## New words

| Word | Meaning |
| --- | --- |
| AABB | axis-aligned bounding box |
| sphere collider | center plus radius |
| overlap | shapes intersecting |
| touching | distance exactly equal, counts by convention |
| closest point | nearest point of a box to a point |
| slab method | ray-box intersection by per-axis intervals |
| t interval | range of ray distances inside a shape |
| entry / exit | where the ray enters and leaves |
| broad phase | cheap candidate rejection |
| narrow phase | exact shape test |
| MTV | minimum translation vector to separate |
| swept test | collision along a movement, not a position |
| tunneling | passing through a thin object between frames |

## The code

```
src/
  main.c      <- entry point
  game.c      <- sphere, boxes, camera ray
  game.h
  collide3d.c <- overlap, sphere-box, ray-box
  collide3d.h
  camera3d.c  <- yaw/pitch eye, reused from 0x1D
  camera3d.h
tests/
  collide3d_test.c <- make, overlap, sphere, ray, sweep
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
// src/collide3d.h
#ifndef COLLIDE3D_H
#define COLLIDE3D_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief An axis-aligned box
 */
typedef struct {
  Vector3 min; // Lower corner.
  Vector3 max; // Upper corner.
} box_t;

/**
 * @brief A sphere collider
 */
typedef struct {
  Vector3 center; // Center.
  float radius;   // Radius.
} sphere_t;

/**
 * @brief Box from center and half size
 *
 * @param center center
 * @param half half size per axis
 * @return box
 */
box_t box_make(Vector3 center, Vector3 half);

/**
 * @brief Whether two boxes overlap
 *
 * @param a first box
 * @param b second box
 * @return true on overlap, touching counts
 */
bool box_overlap(box_t a, box_t b);

/**
 * @brief Whether a sphere overlaps a box
 *
 * @param s sphere
 * @param b box
 * @return true on overlap, touching counts
 */
bool sphere_box(sphere_t s, box_t b);

/**
 * @brief Ray-box intersection with the slab method
 *
 * @param origin ray origin
 * @param dir ray direction, need not be normalized
 * @param b box
 * @param tmin receives the entry distance when true is returned
 * @return true when the ray hits the box
 */
bool ray_box(Vector3 origin, Vector3 dir, box_t b, float *tmin);

/**
 * @brief First contact of a moving box with a still one
 *
 * @param a moving box at its start
 * @param move movement for this step
 * @param b still box
 * @param t receives the fraction of the move at contact, 0 to 1
 * @return true when the boxes touch during the move
 */
bool box_sweep(box_t a, Vector3 move, box_t b, float *t);

#endif // COLLIDE3D_H
```

```c
// src/collide3d.c
#include "collide3d.h"
#include "raymath.h"
#include <math.h>

box_t box_make(Vector3 center, Vector3 half) {
  return (box_t){Vector3Subtract(center, half), Vector3Add(center, half)};
}

bool box_overlap(box_t a, box_t b) {
  return a.min.x <= b.max.x && b.min.x <= a.max.x && a.min.y <= b.max.y &&
         b.min.y <= a.max.y && a.min.z <= b.max.z && b.min.z <= a.max.z;
}

/**
 * @brief Closest point of a box to a point
 *
 * @param p point
 * @param b box
 * @return closest point
 */
static Vector3 closest(Vector3 p, box_t b) {
  return (Vector3){Clamp(p.x, b.min.x, b.max.x), Clamp(p.y, b.min.y, b.max.y),
                   Clamp(p.z, b.min.z, b.max.z)};
}

bool sphere_box(sphere_t s, box_t b) {
  Vector3 c = closest(s.center, b);
  return Vector3DistanceSqr(c, s.center) <= s.radius * s.radius;
}

/**
 * @brief Clip one axis range against a slab
 *
 * @param o origin on the axis
 * @param d direction on the axis
 * @param lo slab start
 * @param hi slab end
 * @param t0 entry distance, updated
 * @param t1 exit distance, updated
 * @return false when the slab is missed
 */
static bool slab(float o, float d, float lo, float hi, float *t0, float *t1) {
  if (fabsf(d) < 0.0001f)
    return o >= lo && o <= hi;
  float a = (lo - o) / d, b = (hi - o) / d;
  float near = fminf(a, b), far = fmaxf(a, b);
  *t0 = fmaxf(*t0, near), *t1 = fminf(*t1, far);
  return *t0 <= *t1;
}

bool ray_box(Vector3 origin, Vector3 dir, box_t b, float *tmin) {
  float t0 = 0.0f, t1 = 1e30f;
  if (!slab(origin.x, dir.x, b.min.x, b.max.x, &t0, &t1) ||
      !slab(origin.y, dir.y, b.min.y, b.max.y, &t0, &t1) ||
      !slab(origin.z, dir.z, b.min.z, b.max.z, &t0, &t1))
    return false;
  return *tmin = t0, true;
}

bool box_sweep(box_t a, Vector3 move, box_t b, float *t) {
  Vector3 half = Vector3Scale(Vector3Subtract(a.max, a.min), 0.5f);
  Vector3 center = Vector3Add(a.min, half);
  box_t grown = {Vector3Subtract(b.min, half), Vector3Add(b.max, half)};
  return ray_box(center, move, grown, t) && *t <= 1.0f;
}
```

```c
// src/game.c
#include "game.h"
#include "camera3d.h"
#include "collide3d.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Number of boxes.
#define COUNT 12
// Collider radius.
#define RADIUS 0.8f
// Movement speed and camera turn speed.
#define SPEED 6.0f
// Length of one dash in world units.
#define DASH 6.0f
#define TURN 1.8f
// Field of view in degrees.
#define FOVY 60.0f

// Every box.
static box_t boxes[COUNT];
// The moving sphere.
static sphere_t sphere = {{0, 1, 0}, RADIUS};
// The camera.
static cam_t cam;
// Ray hit state.
static bool ray_hit;
static Vector3 hit_point;

/**
 * @brief Scatter boxes around the origin
 *
 * @param none
 * @return none
 */
static void spawn_boxes(void) {
  for (int i = 0; i < COUNT; ++i) {
    Vector3 c = {(float)GetRandomValue(-8, 8), 1.0f,
                 (float)GetRandomValue(-10, 4)};
    boxes[i] = box_make(c, (Vector3){0.8f, 1.0f, 0.8f});
  }
}

/**
 * @brief Jump away from the camera, stopping at the first box in the way
 *
 * @param none
 * @return none
 */
static void dash(void) {
  Vector3 move = {0, 0, -DASH}, half = {RADIUS, RADIUS, RADIUS};
  box_t start = box_make(sphere.center, half);
  float best = 1.0f, t;
  for (int i = 0; i < COUNT; ++i)
    best = box_sweep(start, move, boxes[i], &t) ? fminf(best, t) : best;
  sphere.center = Vector3Add(sphere.center, Vector3Scale(move, best));
}

/**
 * @brief Move the sphere on the floor with WASD
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void move_sphere(float dt) {
  float dx = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  float dz = (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W));
  sphere.center.x = Clamp(sphere.center.x + dx * SPEED * dt, -14.0f, 14.0f);
  sphere.center.z = Clamp(sphere.center.z + dz * SPEED * dt, -14.0f, 14.0f);
}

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
 * @brief Turn the camera with the arrows
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_camera(float dt) {
  float turn = TURN * dt;
  cam_turn(&cam, axis(KEY_RIGHT, KEY_LEFT) * turn,
           axis(KEY_UP, KEY_DOWN) * turn);
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_camera(dt);
  if (IsKeyPressed(KEY_F))
    dash();
  move_sphere(dt);
}

/**
 * @brief Draw one box, red when the sphere touches it
 *
 * @param i box index
 * @return none
 */
static void draw_box(int i) {
  box_t b = boxes[i];
  Vector3 c = Vector3Scale(Vector3Add(b.min, b.max), 0.5f);
  Vector3 size = Vector3Subtract(b.max, b.min);
  DrawCubeV(c, size, sphere_box(sphere, b) ? RED : GRAY);
  DrawCubeWiresV(c, size, DARKGRAY);
}

/**
 * @brief Draw every box
 *
 * @param none
 * @return none
 */
static void draw_boxes(void) {
  for (int i = 0; i < COUNT; ++i)
    draw_box(i);
}

/**
 * @brief Nearest box hit along a ray
 *
 * @param origin ray origin
 * @param dir ray direction
 * @return distance, or a huge value on a miss
 */
static float nearest_box(Vector3 origin, Vector3 dir) {
  float best = 1e9f, t;
  for (int i = 0; i < COUNT; ++i)
    if (ray_box(origin, dir, boxes[i], &t))
      best = fminf(best, t);
  return best;
}

/**
 * @brief Cast the camera ray and remember the hit
 *
 * @param none
 * @return none
 */
static void cast_ray(void) {
  Vector3 fwd = cam_forward(&cam);
  float best = nearest_box(cam.pos, fwd);
  ray_hit = best < 1e9f;
  if (ray_hit)
    hit_point = Vector3Add(cam.pos, Vector3Scale(fwd, best));
}

/**
 * @brief Draw the ray hit marker
 *
 * @param none
 * @return none
 */
static void draw_marker(void) {
  if (ray_hit)
    DrawSphere(hit_point, 0.15f, GOLD);
}

/**
 * @brief Number of boxes overlapping the sphere
 *
 * @param none
 * @return count
 */
static int overlaps(void) {
  int n = 0;
  for (int i = 0; i < COUNT; ++i)
    n += sphere_box(sphere, boxes[i]);
  return n;
}

/**
 * @brief Draw the counts and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(
      TextFormat("overlaps %d   ray %s", overlaps(), ray_hit ? "hit" : "miss"),
      10, 10, 16, DARKGRAY);
  DrawText("WASD sphere  F: dash away  arrows look  Esc quit", 10, 30, 16,
           GRAY);
}

/**
 * @brief Draw the 3D world
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  BeginMode3D(cam_view(&cam, FOVY));
  DrawGrid(30, 1.0f);
  draw_boxes();
  DrawSphere(sphere.center, sphere.radius, MAROON);
  draw_marker();
  EndMode3D();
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
    cast_ray();
    draw();
  }
}

/**
 * @brief Open the window and spawn the boxes
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x48: 3D Collision");
  cam = (cam_t){{0, 4, 10}, 0.0f, -0.3f};
  spawn_boxes();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x48-3d-collision
make run
```

Move the sphere with `WASD` into a box: it turns red. Aim the camera at a box: the gold dot marks the nearest hit.

## Line by line

### `box_make`

Center minus half is the lower corner, plus half the upper.

### `box_overlap`

Six comparisons - three axes, both directions. All must hold. Touching passes because of `<=`.

### `closest`

Per-axis clamp - the point in the box nearest to `p`.

### `sphere_box`

Closest point, squared distance, squared radius. No square root, and the corner is handled because the clamp produces the corner itself.

### `slab`

For one axis: if the direction is near zero, the ray is parallel, so the origin must already be inside the slab. Otherwise compute the two crossing distances, order them, and shrink the running interval. Returning false as soon as the interval is empty is the early exit.

### `ray_box`

Start with the full interval `[0, infinity)` - the `0` is what makes an origin inside the box report entry 0 - clip it against three slabs, and report the entry. The comma return stores and returns in one line.

### `box_sweep`

Half the size of the moving box, its center, the grown target, then one ray test. `t <= 1` rejects walls that lie beyond the end of the move.

### `dash`

Starts with `best = 1`, the full move, and keeps the smallest contact fraction over all boxes. If the sphere already touches a box, the fraction is 0 and it stays where it is.

## Under the hood

- **SAT and OBBs.** Separating-axis tests generalize box overlap to rotated boxes: project both shapes onto candidate axes and look for a gap. GJK/EPA handle arbitrary convex shapes.
- **Swept tests and tunneling.** Testing only the final position lets a fast object pass through a thin box between frames. `box_sweep` or several small steps fix it - the same lesson as `0x1E`'s grid collision.
- **Resolution.** After detection, push out along the MTV, or slide along the contact plane, or apply an impulse in a physics engine.
- **Broad phase.** With many boxes, a spatial hash (`0x33`) or BVH (`0x46` ideas) narrows candidates before the exact tests.
- **Ray direction normalization.** `t` scales with `|dir|`; normalize for world-space distances, which matters for picking and shooting ranges.
- **Parallel slabs.** The `fabsf(d) < eps` branch is essential; dividing by a near-zero direction gives huge values that still work mathematically but overflow in extreme cases.
- **Capsules.** A capsule is a segment plus a radius - the distance from a point to the segment, compared to the radius - and is the next shape to add for a real character controller.
- **Layers and masks.** Collision filtering decides *which* pairs are tested at all, before the geometry.
- **Precision.** Box corners right at the boundary make `<=` vs `<` a real decision; tests pin it.

## Testing

`make test` runs `tests/collide3d_test.c` against the real `collide3d.c`:

- `box_make` corners
- box overlap for overlapping, disjoint and touching boxes
- sphere-box for inside, near a face (hit and miss), and near a corner (hit and miss)
- ray-box hit with the right entry distance, a miss, an origin inside (`t = 0`), and a parallel ray outside
- a swept box stops at 44% of its move at a thin wall, and a move that ends before the wall reports nothing

The corner cases are the ones that distinguish the closest-point test from a naive one, and the inside-origin case pins the `t0 = 0` clamp.

## Common mistakes

- **Using `<` where touching should count**, or the reverse, inconsistently.
- **Testing only one axis direction.** Both `a.min <= b.max` and `b.min <= a.max` are needed.
- **A bounding-box approximation for the sphere.** Corners are wrong.
- **Forgetting the parallel-axis case in the slab test.** Division by zero or false misses.
- **Not clamping the entry to 0.** A ray starting inside reports a negative entry.
- **Assuming a normalized ray.** Distances are off by `|dir|`.
- **Position-only collision at high speed.** Tunneling.
- **Not separating detection from resolution.**

## Checkpoint

Before moving on, check that you can say yes to each line:

- Touching a box with the sphere turns it red and raises the overlap count.
- `F` never carries the sphere through a box, even though it moves 6 units in one frame.
- Looking at a box puts a gold dot on its surface.
- You can compute why a sphere at `(1.2, 1.2, 1.2)` with radius 0.2 misses the unit box: the corner is `0.2 * 1.732 = 0.35` away.

## Exercises

1. Add capsule-box collision (distance to a segment).
2. Implement swept sphere-box for continuous collision.
3. Add push-out resolution and sliding movement.
4. Color boxes by penetration depth.
5. Use the ray test for shooting with `0x1F` billboards as targets.
6. Add a spatial hash broad phase for a thousand boxes.
7. Implement OBB-vs-OBB with the separating axis theorem.
8. Draw the ray and its t interval with debug lines (`0x28`).

## Answers

1. Find the point of the segment closest to the box, then use `sphere_box` with that point and the capsule radius. Checking a few points along the segment is a good first version.
2. `box_sweep` with the bounding box of the sphere is close. It reports contact slightly early at box edges, where the sphere is rounder than its box.
3. Push the sphere along `center - closest` by `radius - distance`. The part of the movement along the wall remains, which is sliding.
4. Depth is `radius - distance`. Use `ColorLerp(GRAY, RED, depth / radius)`.
5. Treat each billboard as a thin box and take the smallest `t`.
6. Insert each box into every cell it covers, then test only the boxes in the cells around the sphere: usually fewer than ten instead of a thousand.
7. Test 15 axes: 3 from each box and the 9 cross products of their edges. A gap on any axis means no overlap.
8. Draw a line from `origin + dir * t0` to `origin + dir * t1`, which needs `ray_box` to report the exit too.

## What you learned

- AABBs and spheres cover most first-game 3D collision.
- Two AABBs overlap when all three axis intervals overlap.
- Sphere-box is a closest-point distance test, correct at corners.
- The slab method intersects a ray with a box by clipping per-axis t intervals, clamping entry to zero.
- Touching behavior is a convention that must be consistent.
- Detection answers overlap; resolution decides what happens next.
- Tunneling and broad phase are the next problems beyond a single test.

## Next

[Lesson 0x49 - Raycasts and Picking](chapter-0x49-raycasts-and-picking.md): from a screen point to the object under the cursor.
