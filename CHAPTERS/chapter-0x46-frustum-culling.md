# Lesson 0x46 - Frustum Culling

> **Before you start:** [Lesson 0x45 - Billboards and Sorting](chapter-0x45-billboards-and-sorting.md)
>
> **Goal:** the visible region of a camera is a pyramid - the frustum - bounded by six planes. Build it from the camera parameters and reject any object fully outside it, testing spheres and boxes. Draw 120 spheres with culling toggled.
>
> **Files:** [`lessons/0x46-frustum-culling/`](../lessons/0x46-frustum-culling/)

Controls: `WASD` move, arrows look, `C` toggles culling, `Esc` exits.

By the end you will be able to explain what the frustum is, how its planes are built, how a sphere or box is tested against them, why the test is conservative, and why culling pays.

## What you need

- Lesson `0x45` finished
- `clang-format` for the format check

## The view frustum

A perspective camera sees a truncated pyramid:

```
            far
        +---------+
       /         /|
      /         / |
     +---------+  |
     |         |  |
     |   eye   |  +
     |         | /
     |         |/
     +---------+
        near
```

Six planes bound it: near, far, left, right, top, bottom. Anything entirely outside one plane cannot be visible and need not be drawn.

Each plane is a half-space. With a unit normal `n` pointing *inward*:

```
n . p + d >= 0   inside
n . p + d < 0    outside
```

The signed value is the distance from the point to the plane when `n` is unit length - which is why `plane_make` normalizes.

## Building the planes from a camera

Given the eye, forward, vertical field of view, aspect ratio, and near/far:

```
basis:  fwd, right = normalize(cross(fwd, world_up)), up = cross(right, fwd)
ty = tan(fovy / 2)        vertical half-extent at distance 1
tx = ty * aspect         horizontal
```

- **Near:** normal `fwd`, through `eye + fwd * near`.
- **Far:** normal `-fwd`, through `eye + fwd * far`.
- **Right:** through the eye, normal `(-right + fwd * tx)`.
- **Left:** `(right + fwd * tx)`.
- **Top:** `(-up + fwd * ty)`.
- **Bottom:** `(up + fwd * ty)`.

Each side normal is built so that a point straight ahead (`fwd`) has a positive dot product (inside) while a point beyond the edge has a negative one. The plane passes through the eye, so `d = 0`.

At 90 degrees field of view and aspect 1, `tx = ty = 1`, and at distance 5 the frustum reaches 5 units to each side, so it is 10 units wide - the numbers the tests use. The sphere at `x = 4.8` is inside; the one at `x = 6` with radius 0.5 is outside.

## Sphere test

```c
for each plane:
  if (distance(plane, center) < -radius)
    return false;
return true;
```

The signed distance from the center to a plane, compared with the negative radius: if the sphere's farthest point toward the plane is still outside, the whole sphere is outside. One plane proving it is enough.

Anything not rejected is *possibly* visible - it may still be outside the pyramid's corners, where two planes both cut it. The test is **conservative**: no false negatives (never culls something visible), some false positives (keeps something invisible). That is the correct trade: a wrong cull is a missing object, a wrong keep is a wasted draw.

## AABB test

For an axis-aligned box, the corner farthest along a plane's normal is the "positive vertex":

```c
Vector3 far_corner(const plane_t *pl, Vector3 min, Vector3 max) {
  return (Vector3){pl->n.x >= 0 ? max.x : min.x, ...};
}
```

If even that corner is outside the plane, every corner is. Test each plane with its own far corner. Six plane tests, each O(1).

## Why cull

Every object drawn costs a transform, a draw call and GPU work. Culling rejects them on the CPU for a few multiplies each. In a scene with thousands of objects, most are off-screen most of the time - culling routinely removes the majority.

The usual pipeline:

```
broad phase (spatial hash, scene graph) -> frustum test -> draw
```

`0x33`'s hash or `0x32`'s hierarchy narrows candidates by region; the frustum test is the exact (conservative) final check.

## The demo

120 spheres scattered through a box in front of the camera. Each frame the frustum is built from the camera, and every sphere is tested:

- visible: colored
- culled: light gray

The camera draws with a 60 degree field of view, but the test uses a narrower one of 40 degrees (`CULL_FOVY`) on purpose. Spheres outside the narrow cone are still on screen and show as gray, so the frustum's shape is visible. A real game uses the same angle for both, draws nothing for a culled object, and you would see no difference at all. The HUD counts how many spheres passed. Turn the camera and watch spheres flip color as they enter and leave the cone. `C` disables the test, coloring everything.

## New words

| Word | Meaning |
| --- | --- |
| frustum | the truncated pyramid of the visible region |
| plane | half-space defined by a normal and offset |
| half-space | all points on one side of a plane |
| inward normal | pointing into the visible region |
| signed distance | positive inside, negative outside |
| conservative test | never rejects something visible |
| false positive | kept but not visible |
| false negative | rejected but visible - a bug |
| bounding sphere | enclosing sphere of an object |
| AABB | axis-aligned bounding box |
| positive vertex | the corner farthest along a normal |
| occlusion culling | rejecting hidden objects, a separate problem |

## The code

```
src/
  main.c      <- entry point
  game.c      <- spheres, camera and toggles
  game.h
  frustum.c   <- planes, camera frustum, sphere and box tests
  frustum.h
  camera3d.c  <- yaw/pitch eye, reused from 0x1D
  camera3d.h
tests/
  frustum_test.c <- plane, sphere, turned camera, box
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
// src/frustum.h
#ifndef FRUSTUM_H
#define FRUSTUM_H

#include "raylib.h"
#include <stdbool.h>

// Planes in a frustum.
#define FRUSTUM_PLANES 6

/**
 * @brief A half-space: inside where n . p + d >= 0
 */
typedef struct {
  Vector3 n; // Unit normal pointing inward.
  float d;   // Offset.
} plane_t;

/**
 * @brief Six inward planes
 */
typedef struct {
  plane_t planes[FRUSTUM_PLANES]; // Near, far, left, right, bottom, top.
} frustum_t;

/**
 * @brief Build a plane through a point with an inward normal
 *
 * @param normal inward direction, any length
 * @param point point on the plane
 * @return normalized plane
 */
plane_t plane_make(Vector3 normal, Vector3 point);

/**
 * @brief Signed distance from a point to a plane
 *
 * @param pl plane
 * @param p point
 * @return positive inside
 */
float plane_distance(const plane_t *pl, Vector3 p);

/**
 * @brief Build the frustum of a perspective camera
 *
 * @param fr frustum
 * @param eye camera position
 * @param forward view direction
 * @param fovy vertical field of view in degrees
 * @param aspect width divided by height
 * @param near near distance
 * @param far far distance
 * @return none
 */
void frustum_from_camera(frustum_t *fr, Vector3 eye, Vector3 forward,
                         float fovy, float aspect, float near, float far);

/**
 * @brief Whether a sphere may be visible
 *
 * Conservative: true when it intersects or is inside, false only when
 * fully outside one plane.
 *
 * @param fr frustum
 * @param c center
 * @param r radius
 * @return true when not fully outside
 */
bool frustum_sphere(const frustum_t *fr, Vector3 c, float r);

/**
 * @brief Whether an axis-aligned box may be visible
 *
 * @param fr frustum
 * @param min lower corner
 * @param max upper corner
 * @return true when not fully outside
 */
bool frustum_box(const frustum_t *fr, Vector3 min, Vector3 max);

#endif // FRUSTUM_H
```

```c
// src/frustum.c
#include "frustum.h"
#include "raymath.h"
#include <math.h>

/**
 * @brief Orthonormal camera basis
 */
typedef struct {
  Vector3 fwd;   // View direction.
  Vector3 right; // Right direction.
  Vector3 up;    // Up direction.
} basis_t;

/**
 * @brief Build a basis from a forward vector
 *
 * @param forward view direction
 * @return basis
 */
static basis_t basis_make(Vector3 forward) {
  basis_t b;
  b.fwd = Vector3Normalize(forward);
  b.right = Vector3Normalize(Vector3CrossProduct(b.fwd, (Vector3){0, 1, 0}));
  b.up = Vector3CrossProduct(b.right, b.fwd);
  return b;
}

plane_t plane_make(Vector3 normal, Vector3 point) {
  plane_t p;
  p.n = Vector3Normalize(normal);
  p.d = -Vector3DotProduct(p.n, point);
  return p;
}

float plane_distance(const plane_t *pl, Vector3 p) {
  return Vector3DotProduct(pl->n, p) + pl->d;
}

/**
 * @brief Near and far planes
 *
 * @param fr frustum
 * @param eye camera position
 * @param b basis
 * @param near near distance
 * @param far far distance
 * @return none
 */
static void depth_planes(frustum_t *fr, Vector3 eye, const basis_t *b,
                         float near, float far) {
  Vector3 front = Vector3Add(eye, Vector3Scale(b->fwd, near));
  Vector3 back = Vector3Add(eye, Vector3Scale(b->fwd, far));
  fr->planes[0] = plane_make(b->fwd, front);
  fr->planes[1] = plane_make(Vector3Negate(b->fwd), back);
}

/**
 * @brief Store a pair of opposite side planes
 *
 * @param fr frustum
 * @param eye camera position
 * @param axis right or up
 * @param fwd forward
 * @param t tangent
 * @param slot first plane index
 * @return none
 */
static void pair_planes(frustum_t *fr, Vector3 eye, Vector3 axis, Vector3 fwd,
                        float t, int slot) {
  Vector3 a = Vector3Add(axis, Vector3Scale(fwd, t));
  Vector3 b = Vector3Subtract(Vector3Scale(fwd, t), axis);
  fr->planes[slot] = plane_make(a, eye);
  fr->planes[slot + 1] = plane_make(b, eye);
}

/**
 * @brief Four side planes through the eye
 *
 * @param fr frustum
 * @param eye camera position
 * @param b basis
 * @param tx horizontal tangent
 * @param ty vertical tangent
 * @return none
 */
static void side_planes(frustum_t *fr, Vector3 eye, const basis_t *b, float tx,
                        float ty) {
  pair_planes(fr, eye, b->right, b->fwd, tx, 2);
  pair_planes(fr, eye, b->up, b->fwd, ty, 4);
}

void frustum_from_camera(frustum_t *fr, Vector3 eye, Vector3 forward,
                         float fovy, float aspect, float near, float far) {
  basis_t b = basis_make(forward);
  float ty = tanf(fovy * 0.5f * DEG2RAD), tx = ty * aspect;
  depth_planes(fr, eye, &b, near, far);
  side_planes(fr, eye, &b, tx, ty);
}

bool frustum_sphere(const frustum_t *fr, Vector3 c, float r) {
  for (int i = 0; i < FRUSTUM_PLANES; ++i)
    if (plane_distance(&fr->planes[i], c) < -r)
      return false;
  return true;
}

/**
 * @brief Box corner farthest along a plane normal
 *
 * @param pl plane
 * @param min lower corner
 * @param max upper corner
 * @return corner
 */
static Vector3 far_corner(const plane_t *pl, Vector3 min, Vector3 max) {
  return (Vector3){pl->n.x >= 0 ? max.x : min.x, pl->n.y >= 0 ? max.y : min.y,
                   pl->n.z >= 0 ? max.z : min.z};
}

bool frustum_box(const frustum_t *fr, Vector3 min, Vector3 max) {
  for (int i = 0; i < FRUSTUM_PLANES; ++i)
    if (plane_distance(&fr->planes[i], far_corner(&fr->planes[i], min, max)) <
        0.0f)
      return false;
  return true;
}
```

```c
// src/game.c
#include "game.h"
#include "camera3d.h"
#include "frustum.h"
#include "raylib.h"
#include "raymath.h"

// Number of objects.
#define COUNT 120
// Field of view in degrees.
#define FOVY 60.0f
// Narrower field of view used by the test, so culled spheres stay on screen.
#define CULL_FOVY 40.0f
// Camera speed and turn speed.
#define SPEED 8.0f
#define TURN 1.8f

/**
 * @brief One cullable sphere
 */
typedef struct {
  Vector3 pos; // Center.
  float r;     // Radius.
} object_t;

// Colors by object.
static const Color COLORS[] = {MAROON, ORANGE, DARKGREEN, DARKBLUE};

// Every object.
static object_t objs[COUNT];
// The camera.
static cam_t cam;
// Culling on.
static bool cull = true;
// Spheres that passed the test this frame.
static int kept;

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
 * @brief Turn and move the camera
 *
 * @param none
 * @return none
 */
static void update_camera(void) {
  float dt = GetFrameTime();
  float turn = TURN * dt;
  cam_turn(&cam, axis(KEY_RIGHT, KEY_LEFT) * turn,
           axis(KEY_UP, KEY_DOWN) * turn);
  cam_move(&cam, axis(KEY_W, KEY_S), axis(KEY_D, KEY_A), dt, SPEED);
}

/**
 * @brief Scatter objects through a box in front of the start
 *
 * @param none
 * @return none
 */
static void spawn_objects(void) {
  for (int i = 0; i < COUNT; ++i)
    objs[i] =
        (object_t){{(float)GetRandomValue(-12, 12), (float)GetRandomValue(0, 6),
                    (float)GetRandomValue(-30, 4)},
                   0.6f};
}

/**
 * @brief Build the frustum of the current camera
 *
 * @param fr frustum
 * @return none
 */
static void make_frustum(frustum_t *fr) {
  frustum_from_camera(fr, cam.pos, cam_forward(&cam), CULL_FOVY,
                      (float)SCREEN_W / (float)SCREEN_H, 0.1f, 40.0f);
}

/**
 * @brief Draw one sphere, gray when the test rejected it
 *
 * @param i object index
 * @param seen test result
 * @return none
 */
static void draw_object(int i, bool seen) {
  kept += seen;
  DrawSphere(objs[i].pos, objs[i].r, seen ? COLORS[i % 4] : LIGHTGRAY);
}

/**
 * @brief Draw every object, testing when culling is on
 *
 * @param none
 * @return none
 */
static void draw_objects(void) {
  frustum_t fr;
  make_frustum(&fr);
  kept = 0;
  for (int i = 0; i < COUNT; ++i)
    draw_object(i, !cull || frustum_sphere(&fr, objs[i].pos, objs[i].r));
}

/**
 * @brief Draw the grid and the objects
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  BeginMode3D(cam_view(&cam, FOVY));
  DrawGrid(20, 1.0f);
  draw_objects();
  EndMode3D();
}

/**
 * @brief Draw the culling state and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("culling %s   kept %d of %d", cull ? "on" : "off", kept,
                      COUNT),
           10, 10, 16, DARKGRAY);
  DrawText("WASD move  arrows look  C: culling  Esc quit", 10, 30, 16, GRAY);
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
 * @brief Update the camera and read the culling key
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_camera();
  if (IsKeyPressed(KEY_C))
    cull = !cull;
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

/**
 * @brief Open the window and spawn the objects
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x46: Frustum Culling");
  cam = (cam_t){{0, 2, 8}, 0.0f, 0.0f};
  spawn_objects();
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
cd lessons/0x46-frustum-culling
make run
```

Turn the camera: spheres flip between colored (inside the narrow cone) and gray (outside it but still on screen).

## Line by line

### `basis_t` and `basis_make`

An orthonormal frame from a forward vector and world up. `right` is perpendicular to both; `up` completes it.

### `plane_make`

Normalize the normal so distances are real distances, then `d = -dot(n, point)` so the plane passes through the point: `n·point + d = 0`.

### `plane_distance`

`dot(n, p) + d` - positive inside, negative outside, magnitude the distance.

### `depth_planes`

Near: inward normal is forward, through a point near ahead. Far: inward normal is backward, through a point far ahead. Inside lies between them.

### `side_planes`

Each normal is a combination of a side direction and forward: tilted by the half-angle tangent. Through the eye, so `d = 0`. The sign choices make forward positive and the outside direction negative.

### `frustum_from_camera`

Basis, tangents from the field of view and aspect, then the six planes.

### `frustum_sphere`

Reject when the center is farther outside a plane than the radius. Early exit on the first rejecting plane. Conservative by construction.

### `pair_planes`

Builds two opposite sides at once. For the `right` axis the first plane is the *left* side: its normal `right + fwd * tx` points inward, to the right. The second is the right side. The `up` axis gives bottom, then top.

### `far_corner` and `frustum_box`

For each plane, choose the corner farthest along its normal. If that corner is outside, all eight are. One dot product per plane.

## Under the hood

- **Extracting planes from a matrix.** The standard alternative is the Gribb-Hartmann method: given the view-projection matrix, the left plane is row 3 plus row 0, and so on for all six. It handles arbitrary projections, but row/column conventions are a classic source of sign bugs.
- **World-space vs clip-space tests.** Testing in world space (this lesson) gives real distances and spheres; clip-space tests use homogeneous coordinates for boxes.
- **Bounding volume choice.** Spheres are rotation-invariant but loose for long objects; AABBs are tighter but need re-fitting when rotated; OBBs are tightest and most expensive.
- **Hierarchical culling.** Test group bounds first (scene-graph nodes, quadtree cells); a rejected group skips all children. `0x32` and `0x33` supply the hierarchy.
- **Occlusion culling.** The frustum handles "outside the view"; occlusion handles "inside the view but hidden behind a wall". Software occlusion buffers, portals in sector engines, and GPU occlusion queries are the tools - a different, harder problem.
- **False positive rate.** Culling efficiency depends on how many objects survive the test; tight bounds and hierarchies reduce it.
- **Near-plane clipping.** Objects crossing the near plane can have their bounding sphere behind it - the radius comparison handles that (a big sphere straddles the plane and is kept).
- **GPU culling.** Modern engines do frustum and occlusion tests in compute shaders over instance data, with indirect draw calls - the same planes, different processor.
- **Portal culling.** In a sector engine, only the sectors visible through portals are rendered - a graph traversal plus the frustum.

## Testing

`make test` runs `tests/frustum_test.c` against the real `frustum.c`:

- plane normalization and signed distances
- spheres inside, behind, before the near plane, beyond the far plane, straddling a side plane, and fully outside it
- turning the camera 180 degrees swaps which side is visible
- a sphere 8.5 units to the side at distance 10 is inside a 60 degree view and outside a 40 degree one
- boxes fully inside, fully outside, and straddling

The straddling cases are the important ones: they pin the conservative behavior (kept), which prevents a visible object from disappearing.

## Common mistakes

- **Using `>` instead of `>=` at the boundary.** A sphere exactly on a plane is kept; that is fine either way, but be consistent.
- **Testing the center without the radius.** Large objects near the edge vanish.
- **Rejecting when *any* plane has distance < 0.** That rejects straddling objects; compare against `-r`.
- **Unnormalized plane normals.** Distances are wrong by the length factor.
- **Wrong plane signs.** The frustum is inside-out and culls everything.
- **Forgetting the aspect ratio.** The horizontal planes are too narrow or wide.
- **Using the wrong up hint when looking straight up.** The basis degenerates - clamp the pitch as `0x1D` does.
- **Confusing culling with occlusion.** Frustum culling does not remove hidden-but-in-view objects.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Colored spheres fill the middle of the screen and gray ones sit near the left and right edges.
- The HUD count changes as you turn, and becomes 120 of 120 after pressing `C`.
- You can compute the half-width at distance 10 for 60 degrees and a 16:9 screen: `10 * tan(30°) * 1.778 = 10.3`.
- `make test` passes, including the narrow-view check.

## Exercises

1. Extract the planes from the view-projection matrix and compare.
2. Add OBB tests.
3. Cull a scene graph hierarchically with group bounds.
4. Draw the frustum edges as debug lines (`0x28`).
5. Count how many objects pass and display the ratio.
6. Add distance-based LOD with the same bounds.
7. Implement portal culling over the room in `0x1E`.
8. Measure the frame time with culling off and on using `0x18`.

## Answers

1. With clip-space rows `r0..r3`, the left plane is `r3 + r0`, the right is `r3 - r0`, and so on. Normalize each one by the length of its normal. They should match `planes[2]` and `planes[3]` to about 0.001.
2. Project the three half-axes of the box onto the plane normal and add their absolute values. That sum plays the role of the sphere radius.
3. Give each group one sphere around all its children. If the group is rejected, skip the children; otherwise test them one by one.
4. Compute the eight corners from the eye, the forward, right and up directions and the two tangents, and connect them with 12 lines.
5. The HUD already shows the count. The ratio is `100.0f * kept / COUNT`.
6. Measure the distance to the camera for each kept sphere, and pass fewer rings and slices to `DrawSphereEx` past 15 units.
7. Start with the camera room. For each doorway inside the frustum, build a narrower frustum through the doorway edges and repeat in the next room. Lesson `0x5C` starts on this.
8. Skip the draw call for rejected spheres first; this demo still draws them in gray, so without that change both times are the same.

## What you learned

- The view frustum is six planes forming the visible pyramid.
- Planes are half-spaces with inward unit normals; signed distance is the test.
- Near/far planes come from the camera depth, side planes from the field of view and aspect ratio.
- Sphere tests compare center distance to the negative radius; box tests use the farthest corner along each normal.
- The test is conservative: it never rejects a visible object, only potentially-hidden ones.
- Culling removes work cheaply and is usually paired with a spatial structure.
- Occlusion culling is a separate, harder problem.

## Next

[Lesson 0x47 - Fog](chapter-0x47-fog.md): distance haze, color blending and why it makes a level feel deep.
