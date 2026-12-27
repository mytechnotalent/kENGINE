# Lesson 0x55 - Debug 3D

> **Before you start:** [Lesson 0x54 - Vignette and Grain](chapter-0x54-vignette-and-grain.md)
>
> **Goal:** see what the engine sees. Project 3D points into screen space with our own math, label objects with their names and distances, draw world axes, and add an x-ray wireframe mode that ignores depth. The projection is tested.
>
> **Files:** [`lessons/0x55-debug-3d/`](../lessons/0x55-debug-3d/)

Controls: `WASD` move, arrows look, `X` toggles x-ray wireframes, `Esc` exits.

By the end you will be able to explain world-to-screen projection, why it is the inverse of `0x49`'s picking ray, how depth decides whether a point is in front, and how debug overlays are layered on a real scene.

## What you need

- Lesson `0x54` finished
- `clang-format` for the format check

## Debug visualization

A debug view shows the invisible: object positions and names, world axes, bounding volumes, rays, and state that only exists in code. It is a core tool - the difference between "something is off" and "the object is at z = -8 instead of -14".

The pattern is always:

1. Draw the real scene.
2. Draw overlays, often with depth testing off so they show through geometry.
3. Draw text in screen space, projected from the 3D points.

## Projecting a point

`0x49` went from a screen point to a world ray. This is the inverse: a world point to a pixel.

```
d      = world - eye
depth  = dot(d, forward)          distance along the view axis
right  = normalize(cross(forward, up))
up     = cross(right, forward)
ty     = tan(fovy / 2)

nx = dot(d, right) / (depth * ty * aspect)
ny = dot(d, up)    / (depth * ty)
screen = ((nx + 1) / 2 * width, (1 - ny) / 2 * height)
```

Three steps:

- **Depth:** the component along the view direction. If it is zero or negative the point is at or behind the eye - no valid pixel, and we mark it.
- **Normalized device coordinates:** the offset along right and up, divided by depth and the half-extent tangent. Similar triangles: twice the offset at twice the depth is the same pixel.
- **Screen:** map `-1..1` to `0..width`, and flip y because screen y grows down while NDC y grows up.

The `aspect` corrects the horizontal field of view on non-square windows.

This is exactly what the GPU does per vertex - the matrix version of the same division. raylib exposes it as `GetWorldToScreen`; writing it makes it concrete.

## Labels

For each object:

```c
Vector2 p;
if (!screen_of(i, &p))
  return;
float d = Vector3Distance(objs[i].pos, cam.pos);
const char *t = TextFormat("%s %.1f", objs[i].name, d);
DrawText(t, (int)p.x, (int)p.y, 16, DARKGRAY);
```

The label follows the object as the camera moves because it is recomputed every frame. Points behind the camera are skipped - their projection would be mirrored garbage.

The label is plain 2D text drawn after `EndMode3D`, so it is crisp and unaffected by the 3D camera.

## X-ray wireframes

Debug shapes often need to show through walls:

```c
rlDrawRenderBatchActive();
rlDisableDepthTest();
for each object:
  DrawCubeWiresV(pos, size, RED);
rlDrawRenderBatchActive();
rlEnableDepthTest();
```

The two `rlDrawRenderBatchActive` calls send the collected lines to the GPU at the right moments (`0x4E`). The first one draws the solid cubes with the test on, the second one draws the red lines with it off.

With the depth test off every wireframe fragment draws, even behind geometry. Restore the state afterward - leaving depth disabled breaks the next frame's scene (`0x4E`).

The x-ray pass is drawn after the solid objects, inside the same `BeginMode3D`.

## World axes

```
X: red     Y: green     Z: blue
```

The convention is universal in 3D tools and worth following - a colored origin makes orientation bugs obvious at a glance.

## The demo

Four labeled cubes plus a grid and axes. Fly around: labels stick to the cubes, distances update, and `X` reveals wireframes through everything. The projection's `front` flag keeps labels from appearing when you turn away.

## New words

| Word | Meaning |
| --- | --- |
| world-to-screen | projecting 3D points to pixels |
| NDC | normalized device coordinates, -1..1 |
| perspective divide | dividing offsets by depth |
| view depth | distance along the forward axis |
| similar triangles | equal ratios of offset to depth |
| x-ray | drawing through geometry with depth off |
| gizmo | a 3D widget for axes or manipulation |
| overlay | debug drawing layered on the scene |
| label | screen-space text attached to a world point |

## The code

```
src/
  main.c      <- entry point
  game.c      <- cubes, axes, x-ray and labels
  game.h
  project.c   <- world-to-screen
  project.h
  camera3d.c  <- yaw/pitch eye, reused from 0x1D
  camera3d.h
tests/
  project_test.c <- center, axes, behind, perspective, similar triangles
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
// src/project.h
#ifndef PROJECT_H
#define PROJECT_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief A projected world point
 */
typedef struct {
  Vector2 screen; // Pixel position, valid when front.
  bool front;     // False when behind the eye.
} projected_t;

/**
 * @brief Project a world point into screen pixels
 *
 * The inverse of the ray built in 0x49: perspective divide by depth,
 * then y flipped for screen coordinates.
 *
 * @param world world point
 * @param eye camera position
 * @param forward unit view direction
 * @param fovy vertical field of view in degrees
 * @param size screen size in pixels
 * @return screen point and whether it is in front
 */
projected_t project_point(Vector3 world, Vector3 eye, Vector3 forward,
                          float fovy, Vector2 size);

#endif // PROJECT_H
```

```c
// src/project.c
#include "project.h"
#include "raymath.h"
#include <math.h>

/**
 * @brief Camera axes and vertical tangent
 */
typedef struct {
  Vector3 right; // Right axis.
  Vector3 up;    // Up axis.
  float ty;      // tan(fovy / 2).
} view_t;

/**
 * @brief Build the view axes
 *
 * @param forward unit view direction
 * @param fovy vertical field of view in degrees
 * @return axes
 */
static view_t view_make(Vector3 forward, float fovy) {
  view_t v;
  v.right = Vector3Normalize(Vector3CrossProduct(forward, (Vector3){0, 1, 0}));
  v.up = Vector3CrossProduct(v.right, forward);
  v.ty = tanf(fovy * DEG2RAD * 0.5f);
  return v;
}

/**
 * @brief Normalized device coordinates of an offset
 *
 * @param d offset from the eye
 * @param depth distance along forward
 * @param v axes
 * @param aspect width divided by height
 * @return ndc, -1..1
 */
static Vector2 ndc(Vector3 d, float depth, const view_t *v, float aspect) {
  float nx = Vector3DotProduct(d, v->right) / (depth * v->ty * aspect);
  float ny = Vector3DotProduct(d, v->up) / (depth * v->ty);
  return (Vector2){nx, ny};
}

/**
 * @brief NDC to pixels, y flipped
 *
 * @param p ndc
 * @param size screen size
 * @return pixels
 */
static Vector2 to_screen(Vector2 p, Vector2 size) {
  return (Vector2){(p.x + 1.0f) * 0.5f * size.x, (1.0f - p.y) * 0.5f * size.y};
}

/**
 * @brief World point to screen pixels
 *
 * @param rel world point relative to the eye
 * @param forward view direction
 * @param fovy vertical field of view in degrees
 * @param depth distance along forward
 * @param size screen size
 *
 * @return screen point
 */
static Vector2 screen_point(Vector3 rel, Vector3 forward, float fovy,
                            float depth, Vector2 size) {
  view_t v = view_make(forward, fovy);
  Vector2 p = ndc(rel, depth, &v, size.x / size.y);
  return to_screen(p, size);
}

projected_t project_point(Vector3 world, Vector3 eye, Vector3 forward,
                          float fovy, Vector2 size) {
  Vector3 rel = Vector3Subtract(world, eye);
  float depth = Vector3DotProduct(rel, forward);
  if (depth <= 0.0001f)
    return (projected_t){{0, 0}, false};
  return (projected_t){screen_point(rel, forward, fovy, depth, size), true};
}
```

```c
// src/game.c
#include "game.h"
#include "camera3d.h"
#include "project.h"
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"

// Field of view in degrees.
#define FOVY 60.0f
// Camera speeds.
#define SPEED 8.0f
#define TURN 1.8f

/**
 * @brief One labeled cube
 */
typedef struct {
  Vector3 pos;      // Center.
  const char *name; // Label.
  Color color;      // Fill.
} object_t;

// Objects in the scene.
static object_t objs[] = {
    {{-4, 1, -6}, "left", MAROON},
    {{0, 1, -8}, "center", ORANGE},
    {{5, 1, -10}, "right", DARKGREEN},
    {{2, 3, -14}, "high", DARKBLUE},
};
// Number of objects.
#define COUNT (int)(sizeof(objs) / sizeof(objs[0]))

// The camera.
static cam_t cam;
// Draw wireframes through walls.
static bool xray;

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
 * @brief Read the x-ray key
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_X))
    xray = !xray;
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
  update_keys();
}

/**
 * @brief Draw the world axes
 *
 * @param none
 * @return none
 */
static void draw_axes(void) {
  DrawLine3D((Vector3){0}, (Vector3){5, 0, 0}, RED);
  DrawLine3D((Vector3){0}, (Vector3){0, 5, 0}, GREEN);
  DrawLine3D((Vector3){0}, (Vector3){0, 0, 5}, BLUE);
}

/**
 * @brief Draw the cubes
 *
 * @param none
 * @return none
 */
static void draw_objects(void) {
  for (int i = 0; i < COUNT; ++i) {
    DrawCubeV(objs[i].pos, (Vector3){1, 1, 1}, objs[i].color);
    DrawCubeWiresV(objs[i].pos, (Vector3){1, 1, 1}, DARKGRAY);
  }
}

/**
 * @brief Draw every bounding box as red lines
 *
 * @param none
 * @return none
 */
static void draw_wires(void) {
  for (int i = 0; i < COUNT; ++i)
    DrawCubeWiresV(objs[i].pos, (Vector3){1, 1, 1}, RED);
}

/**
 * @brief Draw wireframes with depth disabled
 *
 * @param none
 * @return none
 */
static void draw_xray(void) {
  if (!xray)
    return;
  rlDrawRenderBatchActive(), rlDisableDepthTest();
  draw_wires();
  rlDrawRenderBatchActive();
  rlEnableDepthTest();
}

/**
 * @brief Draw the grid, axes and objects
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  BeginMode3D(cam_view(&cam, FOVY));
  DrawGrid(30, 1.0f);
  draw_axes();
  draw_objects();
  draw_xray();
  EndMode3D();
}

/**
 * @brief Project one object and report its screen point
 *
 * @param i object index
 * @param out receives the pixel position
 * @return true when the object is in front
 */
static bool screen_of(int i, Vector2 *out) {
  projected_t p = project_point(objs[i].pos, cam.pos, cam_forward(&cam), FOVY,
                                (Vector2){SCREEN_W, SCREEN_H});
  *out = p.screen;
  return p.front;
}

/**
 * @brief Draw one object's label
 *
 * @param i object index
 * @return none
 */
static void draw_label(int i) {
  Vector2 p;
  if (!screen_of(i, &p))
    return;
  float d = Vector3Distance(objs[i].pos, cam.pos);
  const char *t = TextFormat("%s %.1f", objs[i].name, d);
  DrawText(t, (int)p.x, (int)p.y, 16, DARKGRAY);
}

/**
 * @brief Draw every label
 *
 * @param none
 * @return none
 */
static void draw_labels(void) {
  for (int i = 0; i < COUNT; ++i)
    draw_label(i);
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
  draw_labels();
  DrawText("X: x-ray wires  Esc quit", 10, 10, 16, GRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x55: Debug 3D");
  cam = (cam_t){{0, 3, 8}, 0.0f, -0.15f};
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x55-debug-3d
make run
```

Fly around the cubes: the labels track them and show distances. Press `X` to see the wireframes through everything.

## Line by line

### `view_t` and `view_make`

The camera's right and up axes plus `tan(fov/2)`. Right is perpendicular to forward and world up; up completes the frame.

### `ndc`

The perspective divide in two lines: offset along an axis divided by depth and the half-extent. Aspect scales the horizontal one.

### `to_screen`

NDC to pixels with the y flip - NDC y up, screen y down.

### `project_point`

Depth by dot product. Non-positive means behind (or exactly at the eye) - return a marked result instead of a bogus pixel. Otherwise build the axes, project, map. Eight lines, and it mirrors exactly what the GPU does per vertex.

### `object_t` and `objs`

The scene as data: position, name, color. Debug views are driven by data.

### `draw_axes`

Red X, green Y, blue Z - the universal convention.

### `draw_objects`

Filled cubes with wireframe outlines, so both the surface and the bounds are visible.

### `draw_wires` and `draw_xray`

Send the batch, depth off, draw, send the batch, depth on. The guard means the cost is zero when disabled, and the restore is unconditional after drawing.

### `draw_world`

The 3D block: grid, axes, objects, x-ray - then `EndMode3D` so labels can be 2D.

### `screen_of`

Projects one object and reports both the pixel and whether it is in front. Keeping the two together is what lets callers skip behind-camera labels.

### `draw_label`

Front check, distance, formatted text at the pixel. Labels recompute every frame and therefore stick.

### `draw_labels`, `draw`, `loop`, `game_run`

The label pass, the frame, the loop.

## Under the hood

- **raylib's own projection.** `GetWorldToScreen` does the same job with the camera matrix; ours shows the arithmetic and is testable without a window.
- **Clip space.** The GPU works in homogeneous coordinates: `w` carries depth and the divide happens after the vertex shader. Our depth division is that step in the simple case.
- **Behind-camera points.** The projection of a point behind the eye is mathematically defined but visually mirrored and wrong, so discard it - the `front` flag.
- **Label overlap.** Many objects produce cluttered text; engines offset, prioritize by distance, or draw to a debug panel instead.
- **Depth-aware labels.** A label can be hidden when its object is occluded by testing the object's depth against the depth buffer - an advanced touch.
- **Gizmos.** Interactive axis arrows are debug lines plus picking (`0x49`) plus dragging - a tool.
- **ImGui-style panels.** Debug UIs with sliders (`0x27`) complement in-world overlays.
- **Shipping.** Debug draw is compiled in during development and stripped or gated for release; the toggle is the minimum.

## Testing

`make test` runs `tests/project_test.c` against the real `project.c`:

- a point straight ahead projects to the screen center
- a point to the right maps right, a point above maps up (smaller y)
- a point behind the eye is marked
- a nearer point at the same offset is farther from the center than a distant one
- twice the offset at twice the distance lands on the same pixel (similar triangles)

The last test is the one that pins the perspective divide: forgetting the division makes it fail.

## Common mistakes

- **Forgetting the perspective divide.** Objects do not shrink with distance.
- **Not flipping y.** Labels are mirrored vertically.
- **Ignoring the aspect ratio.** Horizontal positions drift on non-square windows.
- **Projecting points behind the camera.** Garbage labels.
- **Dividing by zero depth.** Mark and skip.
- **Drawing text inside `BeginMode3D`.** It is transformed by the camera.
- **Leaving depth disabled.** The next frame is wrong.
- **Switching depth without sending the batch.** The lines are drawn later, with the test back on, and stay hidden.
- **Recomputing the projection in the wrong space.** Eye-relative offsets, not absolute positions.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Labels stick to their cubes while you fly, and vanish when you turn away.
- Stand so that one cube hides another and press `X`: the red outline of the hidden cube shows through.
- The red axis points along +x, the blue one along +z.
- `make test` passes.

## Exercises

1. Draw a label at the projected top of each cube instead of its center.
2. Hide labels whose objects are occluded using the depth buffer.
3. Draw a bounding box around each object and project its corners.
4. Add a crosshair and a ray from the mouse with `0x49`.
5. Add a debug panel listing object positions and distances.
6. Draw the camera's frustum as wireframe lines (`0x46`).
7. Scale label size with distance.
8. Add a toggle that draws only the labels, no scene.

## Answers

1. Project `pos + (0, 0.5, 0)`, since the cubes are 1 unit tall, and move the text up by its height of 16 pixels.
2. Read the depth at the label pixel, turn it into a distance with `depth_linearize` (`0x4E`), and hide the label when that distance is smaller than the object depth.
3. Project all 8 corners and take the smallest and largest x and y. That gives a 2D rectangle around the object. Skip it when a corner is behind the eye.
4. Use `ray_from_screen` and `ray_sphere`, and draw the crosshair at `(400, 225)`.
5. Draw one `DrawText` line per object, 18 pixels apart, with the numbers from `objs`.
6. Compute the corners at the near and far distance from the tangents and connect them with 12 `DrawLine3D` calls. View it from a second camera; from its own eye the edges fall on the screen border.
7. Font size `Clamp(200 / depth, 10, 40)` gives 40 pixels at 5 units and 20 at 10.
8. Put `draw_world` behind a flag and keep `draw_labels`. Useful for finding objects behind walls.

## What you learned

- Debug 3D overlays show the engine's internal state on top of the scene.
- World-to-screen projection is the inverse of picking: offset, depth, perspective divide, NDC, screen with a y flip.
- Depth decides whether a point is in front; behind-camera points must be discarded.
- Similar triangles explain why offset and depth divide.
- X-ray drawing disables depth and must restore it.
- Labels are 2D text at projected positions, recomputed per frame.
- Axis colors are a convention worth keeping.

## Next

[Lesson 0x56 - Screen Shake](chapter-0x56-screen-shake.md): trauma, decay and noise-driven camera offsets.
