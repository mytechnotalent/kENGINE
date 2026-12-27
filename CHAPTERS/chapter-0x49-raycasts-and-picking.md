# Lesson 0x49 - Raycasts and Picking

> **Before you start:** [Lesson 0x48 - 3D Collision](chapter-0x48-3d-collision.md)
>
> **Goal:** turn a screen point into a world ray, hit-test it against spheres and the ground plane, and pick the nearest object. Click a sphere and it moves to where the ground is under the cursor.
>
> **Files:** [`lessons/0x49-raycasts-and-picking/`](../lessons/0x49-raycasts-and-picking/)

Controls: `WASD` move the camera, arrows look, click to move the picked sphere, `Esc` exits.

By the end you will be able to explain unprojecting, the ray-sphere quadratic, the ray-plane test, nearest-hit selection, and the numerical care each needs.

## What you need

- Lesson `0x48` finished
- `clang-format` for the format check

## Picking

The mouse gives a 2D point. The world is 3D. To know what is under the cursor you invert the projection:

```
screen point -> normalized device coordinates -> direction in view space
             -> world direction -> ray from the eye
             -> intersect objects -> nearest hit
```

That chain powers object selection, shooting, placing objects on the ground, and camera collision. `0x48` covered the box intersection; this lesson builds the ray and hits spheres and a plane.

## Unprojecting

Screen pixels go to normalized device coordinates, where `x` runs `-1..1` left to right and `y` runs `-1..1` **bottom to top**:

```
nx = 2 * sx / width - 1
ny = 1 - 2 * sy / height     // y is flipped: screen y grows down
```

The vertical half-extent of the view at distance 1 is `tan(fov / 2)`, and the horizontal one is that times the aspect ratio. The direction is the forward vector plus the offsets along the camera's right and up vectors:

```
dir = forward + right * nx * tan * aspect + up * ny * tan
dir = normalize(dir)
```

The ray starts at the eye. Our basis comes from the forward vector and world up, the same construction as `0x46`'s frustum.

At the screen center `nx = ny = 0`, so the ray is exactly forward - the test that pins the math.

## Ray-sphere

For a sphere at `c` with radius `r`, substitute `p(t) = o + t d` into `|p - c|² = r²`:

```
|m + t d|² = r²,  m = o - c
t² (d·d) + 2t (m·d) + (m·m - r²) = 0
```

With unit `d`, `d·d = 1`, so:

```
t = -b ± sqrt(b² - c),  b = m·d,  c = m·m - r²
```

- `b² - c < 0`: no intersection.
- Otherwise take the nearer root if it is non-negative, else the farther one - which is what you get when the origin is *inside* the sphere (the near root is behind you and the far root is where you exit).
- Both negative: the sphere is behind the ray.

The lesson's `first_root` returns `-1` when neither root is in front, and `ray_sphere` reports `t >= 0`.

## Ray-plane

The ground is the plane `y = k`. Solve `o.y + t d.y = k`:

```
t = (k - o.y) / d.y
```

- `|d.y|` near zero: the ray is parallel - no hit (and no division by zero).
- `t < 0`: the plane is behind the ray.
- Otherwise the hit is `o + t d`.

The same formula works for any horizontal plane; a general plane uses `n·p = d` as in `0x46`.

## Nearest hit

```c
for each object:
  if it hits and t < best:
    best = index, best_t = t
```

Linear over the list. With thousands of objects you would first narrow candidates with a spatial hash (`0x33`) or BVH, then test exactly - broad phase, narrow phase, as in `0x48`.

## Numerical care

- **Unit directions.** `t` is a world distance only when `|d| = 1`. Normalize once when building the ray.
- **Degenerate rays.** A zero direction normalizes to zero - guard it.
- **Parallel planes.** Never divide by a near-zero component.
- **Touching.** `<=` counts a graze as a hit; pick a convention.
- **Precision.** Objects at the ray origin (`t = 0`) and thin objects need care with `<` versus `<=`.

## The demo

Six spheres of different radii float in front of the camera. The mouse ray is rebuilt every frame; the nearest sphere turns red and the HUD names its index. A gold dot marks the ground hit. The ray itself cannot be seen from its own start: it leaves your eye and runs straight away from you, so every point of it lands on the same pixel, under the cursor. A click therefore *stores* the ray in the world as an orange line. Walk sideways after a click and you see it from the side. Clicking a sphere moves it to the ground hit - picking and placement in one interaction.

## New words

| Word | Meaning |
| --- | --- |
| raycast | intersecting a ray with the world |
| picking | choosing an object from a screen point |
| unproject | screen point to world ray |
| NDC | normalized device coordinates |
| aspect ratio | width divided by height |
| quadratic | the sphere intersection equation |
| discriminant | decides whether roots exist |
| nearest root | first intersection along the ray |
| ground plane | horizontal placement surface |
| broad phase | candidate narrowing before exact tests |
| BVH | bounding volume hierarchy for acceleration |

## The code

```
src/
  main.c      <- entry point
  game.c      <- spheres, mouse ray and placement
  game.h
  raycast.c   <- screen ray, sphere, ground and pick
  raycast.h
  camera3d.c  <- yaw/pitch eye, reused from 0x1D
  camera3d.h
tests/
  raycast_test.c <- center, edges, sphere, ground, pick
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
// src/raycast.h
#ifndef RAYCAST_H
#define RAYCAST_H

#include "raylib.h"

/**
 * @brief A ray with a unit direction
 */
typedef struct {
  Vector3 origin; // Start point.
  Vector3 dir;    // Unit direction.
} ray_t;

/**
 * @brief Build the world ray through a screen point
 *
 * @param screen point in pixels, y down
 * @param size screen size in pixels
 * @param eye camera position
 * @param forward unit view direction
 * @param fovy vertical field of view in degrees
 * @return normalized ray
 */
ray_t ray_from_screen(Vector2 screen, Vector2 size, Vector3 eye,
                      Vector3 forward, float fovy);

/**
 * @brief One point along a ray
 *
 * @param r ray
 * @param t distance
 * @return origin + dir * t
 */
Vector3 ray_at(ray_t r, float t);

/**
 * @brief Intersect a ray with a sphere
 *
 * @param r ray with unit direction
 * @param c sphere center
 * @param rad sphere radius
 * @param t receives the nearest non-negative distance on a hit
 * @return true when the ray hits the sphere
 */
bool ray_sphere(ray_t r, Vector3 c, float rad, float *t);

/**
 * @brief Intersect a ray with a horizontal plane
 *
 * @param r ray
 * @param y plane height
 * @param hit receives the intersection on a hit
 * @return true when the ray hits the plane in front
 */
bool ray_ground(ray_t r, float y, Vector3 *hit);

/**
 * @brief Index of the nearest sphere hit by a ray
 *
 * @param r ray
 * @param centers sphere centers
 * @param radii sphere radii
 * @param n count
 * @param tbest receives the hit distance, or a huge value when none
 * @return index, or -1 on a miss
 */
int pick_nearest(ray_t r, const Vector3 *centers, const float *radii, int n,
                 float *tbest);

#endif // RAYCAST_H
```

```c
// src/raycast.c
#include "raycast.h"
#include "raymath.h"
#include <math.h>

/**
 * @brief Camera right and up from a forward vector
 *
 * @param forward view direction
 * @param right receives the right vector
 * @param up receives the up vector
 * @return none
 */
static void basis(Vector3 forward, Vector3 *right, Vector3 *up) {
  *right = Vector3Normalize(Vector3CrossProduct(forward, (Vector3){0, 1, 0}));
  *up = Vector3CrossProduct(*right, Vector3Normalize(forward));
}

/**
 * @brief Direction through a screen point, before normalization
 *
 * @param screen point in pixels
 * @param size screen size
 * @param right camera right
 * @param up camera up
 * @param fwd unit forward
 * @param ty vertical half-extent at distance 1
 * @return direction
 */
static Vector3 screen_dir(Vector2 screen, Vector2 size, Vector3 right,
                          Vector3 up, Vector3 fwd, float ty) {
  float aspect = size.x / size.y;
  float nx = 2.0f * screen.x / size.x - 1.0f;
  float ny = 1.0f - 2.0f * screen.y / size.y;
  return Vector3Add(fwd, Vector3Add(Vector3Scale(right, nx * ty * aspect),
                                    Vector3Scale(up, ny * ty)));
}

ray_t ray_from_screen(Vector2 screen, Vector2 size, Vector3 eye,
                      Vector3 forward, float fovy) {
  Vector3 right, up;
  basis(forward, &right, &up);
  float ty = tanf(fovy * DEG2RAD * 0.5f);
  Vector3 dir = screen_dir(screen, size, right, up, forward, ty);
  return (ray_t){eye, Vector3Normalize(dir)};
}

Vector3 ray_at(ray_t r, float t) {
  return Vector3Add(r.origin, Vector3Scale(r.dir, t));
}

/**
 * @brief Nearest non-negative root of t^2 + 2*b*t + c = 0
 *
 * @param b half the linear coefficient
 * @param c constant
 * @return distance, or -1 when there is none in front
 */
static float first_root(float b, float c) {
  float disc = b * b - c;
  if (disc < 0.0f)
    return -1.0f;
  float t = -b - sqrtf(disc);
  return t >= 0.0f ? t : -b + sqrtf(disc);
}

bool ray_sphere(ray_t r, Vector3 c, float rad, float *t) {
  Vector3 m = Vector3Subtract(r.origin, c);
  *t = first_root(Vector3DotProduct(m, r.dir),
                  Vector3DotProduct(m, m) - rad * rad);
  return *t >= 0.0f;
}

bool ray_ground(ray_t r, float y, Vector3 *hit) {
  float t = fabsf(r.dir.y) < 0.0001f ? -1.0f : (y - r.origin.y) / r.dir.y;
  if (t < 0.0f)
    return false;
  *hit = ray_at(r, t);
  return true;
}

/**
 * @brief Consider one sphere for the pick
 *
 * @param r ray
 * @param i sphere index
 * @param c sphere center
 * @param rad sphere radius
 * @param best best index so far, updated
 * @param tbest best distance so far, updated
 * @return none
 */
static void try_pick(ray_t r, int i, Vector3 c, float rad, int *best,
                     float *tbest) {
  float t;
  if (ray_sphere(r, c, rad, &t) && t < *tbest)
    *best = i, *tbest = t;
}

int pick_nearest(ray_t r, const Vector3 *centers, const float *radii, int n,
                 float *tbest) {
  *tbest = 1e9f;
  int best = -1;
  for (int i = 0; i < n; ++i)
    try_pick(r, i, centers[i], radii[i], &best, tbest);
  return best;
}
```

```c
// src/game.c
#include "game.h"
#include "camera3d.h"
#include "raycast.h"
#include "raylib.h"
#include "raymath.h"

// Number of spheres.
#define COUNT 6
// Field of view in degrees.
#define FOVY 60.0f
// Camera speed and turn speed.
#define SPEED 8.0f
#define TURN 1.8f

// Sphere colors.
static const Color COLORS[] = {MAROON, ORANGE, DARKGREEN, DARKBLUE};

// Sphere centers and radii.
static Vector3 centers[COUNT];
static const float radii[COUNT] = {0.8f, 0.6f, 1.0f, 0.7f, 0.9f, 0.5f};
// The camera.
static cam_t cam;
// The picking ray.
static ray_t ray;
// Picked sphere, -1 for none.
static int picked = -1;
// Ground hit.
static bool ground_hit;
static Vector3 ground_point;
// Ray of the last click, kept in the world so it can be seen from the side.
static bool shot;
static Vector3 shot_from, shot_to;

/**
 * @brief Scatter the spheres
 *
 * @param none
 * @return none
 */
static void spawn(void) {
  for (int i = 0; i < COUNT; ++i)
    centers[i] = (Vector3){(float)GetRandomValue(-6, 6), radii[i],
                           (float)GetRandomValue(-10, 2)};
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
 * @brief Turn and move the camera
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_camera(float dt) {
  float turn = TURN * dt;
  cam_turn(&cam, axis(KEY_RIGHT, KEY_LEFT) * turn,
           axis(KEY_UP, KEY_DOWN) * turn);
  cam_move(&cam, axis(KEY_W, KEY_S), axis(KEY_D, KEY_A), dt, SPEED);
}

/**
 * @brief Rebuild the mouse ray and run the pick and ground tests
 *
 * @param none
 * @return none
 */
static void update_ray(void) {
  Vector2 size = {(float)SCREEN_W, (float)SCREEN_H};
  float t;
  ray = ray_from_screen(GetMousePosition(), size, cam.pos, cam_forward(&cam),
                        FOVY);
  picked = pick_nearest(ray, centers, radii, COUNT, &t);
  ground_hit = ray_ground(ray, 0.0f, &ground_point);
}

/**
 * @brief Keep the ray of a click so the camera can walk around it
 *
 * @param none
 * @return none
 */
static void record_shot(void) {
  if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    return;
  shot = true;
  shot_from = ray.origin;
  shot_to = ground_hit ? ground_point : ray_at(ray, 20.0f);
}

/**
 * @brief Move the picked sphere to the ground point on click
 *
 * @param none
 * @return none
 */
static void place(void) {
  if (picked < 0 || !IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    return;
  if (ground_hit)
    centers[picked] = Vector3Add(ground_point, (Vector3){0, radii[picked], 0});
}

/**
 * @brief Draw one sphere, highlighted when picked
 *
 * @param i index
 * @return none
 */
static void draw_sphere_one(int i) {
  Color c = i == picked ? RED : COLORS[i % 4];
  DrawSphere(centers[i], radii[i], c);
  DrawSphereWires(centers[i], radii[i], 8, 8, DARKGRAY);
}

/**
 * @brief Draw every sphere
 *
 * @param none
 * @return none
 */
static void draw_spheres(void) {
  for (int i = 0; i < COUNT; ++i)
    draw_sphere_one(i);
}

/**
 * @brief Draw the last clicked ray and the current ground hit
 *
 * @param none
 * @return none
 */
static void draw_ray(void) {
  if (shot)
    DrawLine3D(shot_from, shot_to, ORANGE);
  if (ground_hit)
    DrawSphere(ground_point, 0.12f, GOLD);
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
  draw_spheres();
  draw_ray();
  EndMode3D();
}

/**
 * @brief Draw the picked index and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(
      TextFormat("picked %d   ground %s", picked, ground_hit ? "hit" : "miss"),
      10, 10, 16, DARKGRAY);
  DrawText("WASD camera  arrows look  click: cast and move picked  Esc quit",
           10, 30, 16, GRAY);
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
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_camera(dt);
  update_ray();
  record_shot();
  place();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x49: Picking");
  cam = (cam_t){{0, 5, 12}, 0.0f, -0.35f};
  spawn();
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
cd lessons/0x49-raycasts-and-picking
make run
```

Hover a sphere: it turns red and the index appears. Click it: it drops to the floor under the cursor.

## Line by line

### `basis`

Right is perpendicular to forward and world up; up completes the frame. The same basis as the frustum lesson.

### `screen_dir`

NDC from pixels (note the y flip), aspect, and the sum of forward plus right and up offsets scaled by the half-extent tangent. The center gives exactly forward; the right edge gives a positive right component.

### `ray_from_screen`

Basis, tangent, direction, normalize, origin at the eye. Unit length is what makes later `t` values distances.

### `ray_at`

Origin plus direction scaled - the point at distance `t`.

### `first_root`

The quadratic's discriminant decides existence; the near root is preferred, the far root covers the inside case, and both negative means "behind".

### `ray_sphere`

Builds `m` and the two coefficients, delegates to the root solver, reports whether something is in front.

### `ray_ground`

A guarded division for the plane height, rejecting parallel and behind, then the point.

### `try_pick` and `pick_nearest`

The nearest-hit scan: start with a huge best distance, test each sphere, keep the smallest. `-1` when nothing hits.

### The game

`spawn` scatters spheres, `update_ray` rebuilds the ray from the mouse and runs both tests, `record_shot` stores the ray of a click, `place` moves the picked sphere, and the draw functions show spheres, the ray, the ground marker and the HUD.

## Under the hood

- **Ray-triangle.** Meshes need Moller-Trumbore or a plane test plus barycentrics - the next shape after spheres and boxes.
- **Acceleration.** A BVH (built from AABBs like `0x48`'s) reduces a mesh to O(log n) ray tests; a spatial hash works for uniform worlds.
- **GPU picking.** Render object ids into an off-screen buffer and read the pixel under the mouse - O(1) and exact for any shape, at the cost of a pass (`0x25`).
- **Physics raycasts.** Engines expose layer masks, max distance, sphere casts and capsule casts; all build on these primitives.
- **Unprojection with matrices.** The general method inverts the view-projection matrix and transforms two depth points, but the basis/trig form here is easier to reason about for a fixed FOV.
- **Coordinate conventions.** y-down pixels, y-up NDC, and right-handed world space all meet here - the y flip is the usual source of upside-down rays.
- **Precision.** `t` from a unit ray is in world units; ray origins exactly on a surface produce `t = 0` hits, which `>=` accepts.
- **Layers and filters.** Real engines check category masks before geometry - cheap rejection first.

## Testing

`make test` runs `tests/raycast_test.c` against the real `raycast.c`:

- the screen center produces the forward direction
- the right and top edges lean right and up, and directions are unit length
- sphere hits give the near distance, misses report false, and an origin inside gives the exit distance
- the ground plane is hit looking down, missed looking up or sideways
- picking returns the nearest sphere and its distance

The center-ray and inside-sphere cases are the ones that pin the sign and root-selection logic.

## Common mistakes

- **Forgetting the y flip.** The ray points up when you aim down.
- **Forgetting the aspect ratio.** Horizontal picking is off on non-square windows.
- **Not normalizing.** `t` is not a distance.
- **Ignoring the discriminant sign.** `sqrt` of a negative is NaN.
- **Taking the near root unconditionally.** It is negative when the origin is inside.
- **Dividing by a zero direction component.** The ground test must guard.
- **Accepting a hit behind the ray.** Check `t >= 0`.
- **Squared versus unsquared radius.** Mix them and everything misses or everything hits.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The sphere under the cursor turns red and the HUD shows its number.
- Click, then step sideways with `D`: an orange line runs from where you stood to the ground.
- You can solve the test case by hand: from `z = -5` toward a unit sphere at 0, the hit is at `t = 4`.
- Aim above the horizon and the HUD says ground miss.

## Exercises

1. Add ray-triangle intersection and pick a mesh.
2. Accelerate the pick with a BVH.
3. Implement GPU picking with a render target of ids.
4. Add a max pick distance and draw only hits in range.
5. Cast a sphere instead of a ray (thick ray).
6. Use the ground hit to place objects on click without requiring a pick.
7. Add layer masks so some objects cannot be picked.
8. Draw the ray as a debug line with `0x28`.

## Answers

1. Intersect the triangle's plane first, then check that the point lies on the inner side of all three edges. For a mesh, keep the smallest `t` over its triangles.
2. Group the spheres into boxes, test the box with `ray_box` from `0x48`, and look inside only when it hits.
3. Draw every sphere in a flat color that encodes its index into a render target, then read the pixel under the mouse with `LoadImageFromTexture`.
4. Start `*tbest` at the maximum distance instead of `1e9f`. Anything farther never wins.
5. Add the thickness to each radius: a ray of radius 0.2 against a sphere of radius 0.8 equals a thin ray against radius 1.0.
6. Append a sphere at `ground_point` when `picked` is -1. This needs a count instead of the fixed `COUNT`.
7. Give each sphere a bit such as `1 << 2` and skip it when `(mask & bit) == 0`, before the ray test.
8. The orange line does this. The debug list from `0x28` adds colors and a lifetime.

## What you learned

- Picking is screen point to world ray to nearest intersection.
- Unprojecting uses NDC, aspect, and the half-extent tangent along the camera basis.
- Ray-sphere is a quadratic; the discriminant decides, and the near root is preferred unless it is behind.
- Ray-plane is a guarded division, rejecting parallel and behind.
- Nearest-hit selection is a scan for the minimum `t`.
- Unit directions make `t` a distance, and each degenerate case needs a guard.

## Next

[Lesson 0x4A - Materials](chapter-0x4A-materials.md): textures, tint, blending and the material state that travels with a draw.
