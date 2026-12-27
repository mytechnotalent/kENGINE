# Lesson 0x28 - Debug Draw

> **Before you start:** [Lesson 0x27 - UI Widgets](chapter-0x27-ui-widgets.md)
>
> **Goal:** build a debug drawing layer - a queue of wireframe lines, boxes, spheres and labels that any system can push into and that draws in two passes, so 3D primitives go through the camera while labels stay in screen space.
>
> **Files:** [`lessons/0x28-debug-draw/`](../lessons/0x28-debug-draw/)

Controls: `WASD` move, arrow keys look, `F1` toggles debug drawing, `Esc` exits.

By the end you will be able to explain what debug drawing is for, why it is a queued list and not direct calls, why labels need a separate pass, how a world position becomes a screen position, and how debug geometry is typically rendered in engines.

## What you need

- Lesson `0x27` finished
- `clang-format` for the format check

## What debug drawing is for

Games are invisible machinery: collision boxes, ray casts, camera frusta, pathfinding nodes, sector heights, physics contacts, AI vision cones. When something feels wrong, seeing the shapes is faster than any print statement.

Debug draw is a small overlay API:

```c
ddraw_box(&debug, body_pos, body_size, RED);       // collision box
ddraw_line(&debug, eye, eye + forward * 5, BLUE);  // a ray
ddraw_sphere(&debug, light_pos, range, YELLOW);    // a radius
ddraw_text(&debug, entity_pos, "imp hp 40", WHITE); // a label
```

Every frame the game queues shapes, and the debug layer draws them. Turn it off with one flag and zero visual cost.

## Why a queue

Calling `DrawLine3D` directly works, but:

- Draw code gets mixed into simulation code, which should not know about the camera or render phase.
- Primitives are drawn in whatever order the code happens to run, interleaved with the real scene.
- There is no single place to toggle, filter or clear them.
- Text needs a different pass, and that is hard to arrange from scattered call sites.

A queue separates *producing* debug info from *rendering* it:

```
systems: ddraw_line(...), ddraw_box(...)   ->  [ queue ]
                                                    |
renderer: ddraw_render3d (in 3D), ddraw_render2d (in 2D)
```

The queue is cleared each frame, so debug shapes never accumulate or leak between frames.

## Two passes

3D primitives must be drawn inside `BeginMode3D`/`EndMode3D`, where the camera transform applies. Text must not: 2D shapes drawn inside the 3D camera are transformed like world geometry, which makes text tiny, skewed or off-screen.

So the render is split:

```c
BeginMode3D(view);
  draw_scene();
  ddraw_render3d(&debug);   // lines, boxes, spheres
EndMode3D();
ddraw_render2d(&debug, view); // labels projected to the screen
draw_hud();
```

`GetWorldToScreen(position, camera)` applies the view and projection to a world point and returns screen pixels - the same transform from `0x1D`, exposed by raylib. Labels are then ordinary `DrawText` at that position.

## The command

Each queued primitive is a tagged record:

```c
typedef struct {
  debug_kind_t kind; // Kind.
  Vector3 a;         // Start, center or position.
  Vector3 b;         // End, size or radius in x.
  Color color;       // Draw color.
  const char *text;  // Label text, borrowed.
} debug_cmd_t;
```

A tagged union in spirit: `kind` decides which fields mean what. `b` carries an endpoint for a line, a size for a box, and a radius (in `x`) for a sphere. Text is borrowed, so labels must point at storage that outlives the frame - string literals or buffers that live longer.

The queue is a fixed array with a count, the same bounded list as every other in this book.

## The demo

A cube drifts on a slow Lissajous path. Around it: a wire box matching its size, a line to the world origin, a sphere floating above, and a "cube" label. `F1` toggles the whole overlay; `WASD` and arrows move the camera.

```
maroon wire box  = the cube's bounds
blue line        = direction to origin
green sphere     = a radius marker
label            = projected text
```

## New words

| Word | Meaning |
| --- | --- |
| debug draw | overlay API for internal shapes and values |
| wireframe | outlines only, no filled faces |
| primitive | one queued shape: line, box, sphere, text |
| queue | list cleared and refilled each frame |
| pass | one rendering stage, 3D or 2D |
| screen projection | world point to screen pixels |
| gizmo | interactive manipulator, an advanced debug widget |
| x-ray mode | drawing through walls by disabling depth |
| master toggle | one flag that enables the overlay |

## The code

```
src/
  main.c      <- entry point
  game.c      <- cube, debug shapes and camera
  game.h
  ddraw.c     <- queue and rendering
  ddraw.h
  camera3d.c  <- reusable yaw/pitch eye, copied from 0x1D
  camera3d.h
tests/
  ddraw_test.c <- init, line, box, sphere, text, capacity, clear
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
// src/ddraw.h
#ifndef DDRAW_H
#define DDRAW_H

#include "raylib.h"
#include <stdbool.h>

// Maximum queued commands.
#define DDRAW_MAX 512

/**
 * @brief Kinds of debug primitive
 */
typedef enum {
  DEBUG_LINE,   // Segment from a to b.
  DEBUG_BOX,    // Wire box at a with size b.
  DEBUG_SPHERE, // Wire sphere at a with radius b.x.
  DEBUG_TEXT,   // Label at a.
} debug_kind_t;

/**
 * @brief One queued primitive
 */
typedef struct {
  debug_kind_t kind; // Kind.
  Vector3 a;         // Start, center or position.
  Vector3 b;         // End, size or radius in x.
  Color color;       // Draw color.
  const char *text;  // Label text, borrowed.
} debug_cmd_t;

/**
 * @brief Queued primitives for one frame
 */
typedef struct {
  debug_cmd_t items[DDRAW_MAX]; // Commands in push order.
  int count;                    // Number queued.
  bool enabled;                 // Master switch.
} ddraw_t;

/**
 * @brief Start an enabled empty queue
 *
 * @param d queue
 * @return none
 */
void ddraw_init(ddraw_t *d);

/**
 * @brief Drop every command
 *
 * @param d queue
 * @return none
 */
void ddraw_clear(ddraw_t *d);

/**
 * @brief Queue a line
 *
 * @param d queue
 * @param a start
 * @param b end
 * @param c color
 * @return false when full
 */
bool ddraw_line(ddraw_t *d, Vector3 a, Vector3 b, Color c);

/**
 * @brief Queue a wire box
 *
 * @param d queue
 * @param center center
 * @param size full size
 * @param c color
 * @return false when full
 */
bool ddraw_box(ddraw_t *d, Vector3 center, Vector3 size, Color c);

/**
 * @brief Queue a wire sphere
 *
 * @param d queue
 * @param center center
 * @param radius radius
 * @param c color
 * @return false when full
 */
bool ddraw_sphere(ddraw_t *d, Vector3 center, float radius, Color c);

/**
 * @brief Queue a screen-space label
 *
 * @param d queue
 * @param at world position
 * @param text borrowed text
 * @param c color
 * @return false when full
 */
bool ddraw_text(ddraw_t *d, Vector3 at, const char *text, Color c);

/**
 * @brief Draw the lines, boxes and spheres
 *
 * Must be called between BeginMode3D and EndMode3D.
 *
 * @param d queue
 * @return none
 */
void ddraw_render3d(const ddraw_t *d);

/**
 * @brief Whether a point is in front of the camera
 *
 * @param at world position
 * @param cam camera
 * @return true when the camera looks toward the point's side
 */
bool ddraw_in_front(Vector3 at, Camera3D cam);

/**
 * @brief Draw the labels in screen space
 *
 * Must be called after EndMode3D.
 *
 * @param d queue
 * @param cam camera used to project the positions
 * @return none
 */
void ddraw_render2d(const ddraw_t *d, Camera3D cam);

#endif // DDRAW_H
```

```c
// src/ddraw.c
#include "ddraw.h"
#include "raylib.h"
#include <stddef.h>

void ddraw_init(ddraw_t *d) {
  d->count = 0;
  d->enabled = true;
}

void ddraw_clear(ddraw_t *d) { d->count = 0; }

/**
 * @brief Reserve one command
 *
 * @param d queue
 * @param kind command kind
 * @return command, or NULL when full
 */
static debug_cmd_t *push(ddraw_t *d, debug_kind_t kind) {
  if (d->count >= DDRAW_MAX)
    return NULL;
  debug_cmd_t *c = &d->items[d->count++];
  c->kind = kind, c->color = WHITE, c->text = NULL;
  c->a = (Vector3){0}, c->b = (Vector3){0};
  return c;
}

bool ddraw_line(ddraw_t *d, Vector3 a, Vector3 b, Color c) {
  debug_cmd_t *cmd = push(d, DEBUG_LINE);
  if (cmd == NULL)
    return false;
  cmd->a = a, cmd->b = b, cmd->color = c;
  return true;
}

bool ddraw_box(ddraw_t *d, Vector3 center, Vector3 size, Color c) {
  debug_cmd_t *cmd = push(d, DEBUG_BOX);
  if (cmd == NULL)
    return false;
  cmd->a = center, cmd->b = size, cmd->color = c;
  return true;
}

bool ddraw_sphere(ddraw_t *d, Vector3 center, float radius, Color c) {
  debug_cmd_t *cmd = push(d, DEBUG_SPHERE);
  if (cmd == NULL)
    return false;
  cmd->a = center, cmd->b.x = radius, cmd->color = c;
  return true;
}

bool ddraw_text(ddraw_t *d, Vector3 at, const char *text, Color c) {
  debug_cmd_t *cmd = push(d, DEBUG_TEXT);
  if (cmd == NULL)
    return false;
  cmd->a = at, cmd->text = text, cmd->color = c;
  return true;
}

/**
 * @brief Draw one 3D command
 *
 * @param c command
 * @return none
 */
static void draw_one(const debug_cmd_t *c) {
  if (c->kind == DEBUG_LINE)
    DrawLine3D(c->a, c->b, c->color);
  else if (c->kind == DEBUG_BOX)
    DrawCubeWiresV(c->a, c->b, c->color);
  else if (c->kind == DEBUG_SPHERE)
    DrawSphereWires(c->a, c->b.x, 8, 8, c->color);
}

void ddraw_render3d(const ddraw_t *d) {
  if (!d->enabled)
    return;
  for (int i = 0; i < d->count; ++i)
    if (d->items[i].kind != DEBUG_TEXT)
      draw_one(&d->items[i]);
}

bool ddraw_in_front(Vector3 at, Camera3D cam) {
  Vector3 look = {cam.target.x - cam.position.x, cam.target.y - cam.position.y,
                  cam.target.z - cam.position.z};
  Vector3 to = {at.x - cam.position.x, at.y - cam.position.y,
                at.z - cam.position.z};
  return look.x * to.x + look.y * to.y + look.z * to.z > 0.0f;
}

/**
 * @brief Draw one label at its projected position
 *
 * @param c text command
 * @param cam camera
 * @return none
 */
static void draw_label(const debug_cmd_t *c, Camera3D cam) {
  if (!ddraw_in_front(c->a, cam))
    return;
  Vector2 p = GetWorldToScreen(c->a, cam);
  DrawText(c->text, (int)p.x, (int)p.y, 16, c->color);
}

void ddraw_render2d(const ddraw_t *d, Camera3D cam) {
  if (!d->enabled)
    return;
  for (int i = 0; i < d->count; ++i)
    if (d->items[i].kind == DEBUG_TEXT)
      draw_label(&d->items[i], cam);
}
```

```c
// src/game.c
#include "game.h"
#include "camera3d.h"
#include "ddraw.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Cube size in world units.
#define CUBE 2.0f
// Camera movement speed.
#define SPEED 6.0f
// Camera turn speed.
#define TURN_SPEED 1.8f
// Field of view in degrees.
#define FOVY 60.0f

// The camera.
static cam_t cam;
// Current raylib camera.
static Camera3D view;
// Debug queue.
static ddraw_t debug;
// Cube center.
static Vector3 cube = {0, 1, -6};
// Animation phase.
static float phase;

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
  float turn = TURN_SPEED * dt;
  cam_turn(&cam, axis(KEY_RIGHT, KEY_LEFT) * turn,
           axis(KEY_UP, KEY_DOWN) * turn);
  cam_move(&cam, axis(KEY_W, KEY_S), axis(KEY_D, KEY_A), dt, SPEED);
}

/**
 * @brief Move the cube on a slow lissajous path
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_cube(float dt) {
  phase += dt;
  cube.x = sinf(phase * 0.8f) * 4.0f;
  cube.y = 1.0f + sinf(phase * 1.3f) * 0.5f;
}

/**
 * @brief Advance everything for one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_camera(dt);
  update_cube(dt);
  view = cam_view(&cam, FOVY);
  if (IsKeyPressed(KEY_F1))
    debug.enabled = !debug.enabled;
}

/**
 * @brief Queue the debug primitives for this frame
 *
 * @param none
 * @return none
 */
static void fill_debug(void) {
  ddraw_clear(&debug);
  ddraw_box(&debug, cube, (Vector3){CUBE, CUBE, CUBE}, MAROON);
  ddraw_line(&debug, cube, (Vector3){0, 0, 0}, BLUE);
  ddraw_sphere(&debug, Vector3Add(cube, (Vector3){0, 1.5f, 0}), 0.5f, GREEN);
  ddraw_text(&debug, Vector3Add(cube, (Vector3){0, 1.2f, 0}), "cube", DARKGRAY);
}

/**
 * @brief Draw the 3D scene and the debug wires
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  BeginMode3D(view);
  DrawGrid(40, 1.0f);
  DrawCubeV(cube, (Vector3){CUBE, CUBE, CUBE}, LIGHTGRAY);
  ddraw_render3d(&debug);
  EndMode3D();
}

/**
 * @brief Draw the toggle state and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("debug %s   commands %d", debug.enabled ? "on" : "off",
                      debug.count),
           10, 10, 16, DARKGRAY);
  DrawText("WASD move  arrows look  F1 debug  Esc quit", 10, 30, 16, GRAY);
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
  ddraw_render2d(&debug, view);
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
    fill_debug();
    draw();
  }
}

/**
 * @brief Open the window and set up the camera and debug drawing
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x28: Debug Draw");
  cam = (cam_t){{0, 2, 4}, 0.0f, 0.0f};
  ddraw_init(&debug);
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
cd lessons/0x28-debug-draw
make run
```

Move the camera: the wire box, line, sphere and label follow the cube. Press `F1` to hide them all.

## Line by line

### `debug_kind_t` and `debug_cmd_t`

A tag plus fields that mean different things per tag. One struct holds every primitive, which keeps the queue homogeneous and simple.

### `ddraw_t`

The command array, a count, and the master switch. One command is 40 bytes on a 64-bit computer: 4 for the kind, 12 + 12 for two vectors, 4 for the color and 8 for the text pointer. 512 of them make 20,480 bytes, about 20 KB - fixed and small.

### `push`

The shared reserve-and-initialize helper: capacity check, bump the count, clear the fields. Every primitive starts here, so the capacity rule lives in one place.

### `ddraw_line`, `ddraw_box`, `ddraw_sphere`, `ddraw_text`

Each reserves a command, checks for `NULL`, and stores its payload in the fields its kind uses. `b.x` for the sphere radius is the one slightly awkward packing - an alternative is a dedicated `radius` field, at the cost of a bigger struct.

### `draw_one`

Dispatches on the tag to raylib's 3D wireframe calls. Text is skipped here on purpose.

### `ddraw_render3d`

Guards the master switch, walks the queue, draws the non-text commands. Called inside the 3D camera.

### `ddraw_in_front`

`GetWorldToScreen` has a surprise: it also gives an answer for points *behind* the camera, and that answer can land in the middle of the screen. With the eye at `z = 4` looking toward `-z`, a label at `(1, 2.2, 14)` is 10 units behind us, yet it projects to pixel (361, 233) of an 800x450 window. Without a check, turning your back on the cube would leave a ghost "cube" label floating in view.

The dot product from `0x24` decides. `look` is the arrow from the eye to the camera's target, here `(0, 0, -1)`. `to` is the arrow from the eye to the label, here `(1, 0.2, 10)`. Multiply matching parts and add: `0*1 + 0*0.2 + -1*10 = -10`. A negative answer means the two arrows point to opposite sides, so the label is behind and is skipped. For the cube at `z = -6` the sum is `-1 * -10 = 10`, positive, and the label is drawn.

### `draw_label` and `ddraw_render2d`

Skip labels behind the camera, project the world position with `GetWorldToScreen`, then draw ordinary 2D text. Called after `EndMode3D`, where 2D coordinates mean screen pixels again.

### `update`

Camera keys, cube motion, rebuild the raylib camera, toggle on `F1`. `D` is already "step right", and one key with two jobs means the overlay would blink every time you moved. Function keys are the usual home for developer switches because players' hands are never on them. The camera struct is derived from our `cam_t` each frame so it is always current.

### `fill_debug`

Clear, then push the shapes for this frame. Clearing first is what keeps the queue from growing every frame.

### `draw`

3D world and wires, then 2D labels, then the HUD. Three coordinate spaces in one frame: world, projected, screen.

## Under the hood

- **Depth testing.** Debug wires are drawn with the same depth test as the scene, so a box inside a cube is hidden. X-ray mode disables depth (`rlDisableDepthTest` or drawing after `EndMode3D` in 2D with projected lines) to see through geometry.
- **Cost.** A wire box is 12 lines, a sphere is a few hundred segments at 8x8 rings. Thousands of debug shapes can cost more than the game; keep the counts visible.
- **Retained debug geometry.** Some engines let debug shapes persist for N frames (`lifetime`) so a one-frame event stays visible. A `ttl` field in the command is an easy extension.
- **Labels are 2D.** They need the projection, then plain text. Attempting text inside `BeginMode3D` transforms it as world geometry.
- **Color conventions.** A team-wide convention - red for collisions/errors, green for paths, blue for directions, yellow for ranges - makes debug views readable instantly.
- **Gizmos.** Interactive handles (drag an axis) are debug drawing plus hit testing from `0x27` plus camera math - a tool, not a toy.
- **Dev overlays.** Dear ImGui-style panels complement debug draw: shapes in the world, text and controls in a panel.
- **Shipping.** Debug code is compiled in for development and usually stripped or disabled for release; the master toggle is the minimum.

## Testing

`make test` runs `tests/ddraw_test.c` against the real `ddraw.c` (only the queue logic; drawing needs a window):

- init is empty and enabled
- a queued line keeps its endpoints and color
- box and sphere sizes land in `b`
- text keeps its borrowed pointer
- the queue stops at capacity
- clear empties it but keeps the toggle
- points ahead of the camera count as in front, points behind or exactly at the eye do not

The capacity test is the one that protects the array.

## Common mistakes

- **Never clearing the queue.** Commands accumulate and the count grows every frame.
- **Drawing text inside the 3D camera.** It is transformed with the world.
- **Forgetting the toggle check.** Debug drawing in release wastes frames.
- **Storing pointers to temporary label strings.** The queue borrows text, so it must outlive the frame.
- **Ignoring the push result.** A full queue silently drops.
- **Too many sphere segments.** Wireframe cost adds up.
- **Projecting a point behind the camera.** The math returns a pixel anyway; test the side first.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `F1` hides the box, the line, the sphere and the label together, and shows them again.
- Turn until the cube is behind you: the label is gone too, instead of floating in the sky.
- `make test` passes, including the check that a full queue refuses the 513th command.
- You can say when the queue must be cleared: once per frame, or the shapes of all frames pile up.

## Exercises

1. Add a lifetime in frames so a shape persists briefly.
2. Add an x-ray mode that disables depth testing.
3. Draw a camera frustum and a ray from the eye.
4. Visualize the collision grid from `0x1E`.
5. Add a screen-space crosshair and axis gizmo.
6. Show the queue count and time spent drawing in the HUD.
7. Draw the Tiled map's sector heights as stacked boxes.
8. Add a text panel listing the newest ten debug messages.

## Answers

1. Add `int life;` to the command. The clear step then lowers every life by one and keeps the commands that are still above 0, moving them to the front. A life of 60 shows a shape for one second at 60 FPS.
2. Call `rlDrawRenderBatchActive()`, then `rlDisableDepthTest()`, draw, flush again and enable the test. Without the flushes the setting reaches the wrong shapes, because raylib collects them first. The functions are in `rlgl.h`.
3. A frustum has 8 corners: 4 on the near plane, 4 on the far plane. Twelve `ddraw_line` calls connect them. A ray is one line from the eye to `eye + direction * length`. Fly out with a second camera, or you sit inside your own drawing.
4. Queue one `ddraw_box` for every solid cell, with the cell's center and size. Set the color to red for cells the player touches. Mind the queue: 512 commands are used up by a 23x23 grid of walls.
5. Draw two short lines at the middle of the window after `EndMode3D`. For the gizmo queue three lines from one point: x red, y green, z blue.
6. Print `count` before clearing, and measure the drawing with `GetTime()` before and after. Next to `DDRAW_MAX` the number shows how close you are to losing shapes.
7. For each cell, queue a box whose height is the ceiling minus the floor, and whose center is halfway between them. Floor 0 and ceiling 3 give height 3 and center 1.5.
8. Keep ten text buffers in a ring, as `0x2B` does for its history, and draw them after the 3D part. The debug queue only borrows its text, so messages must be copied into the ring.

## What you learned

- Debug drawing shows engine internals as wireframes and labels.
- A queue separates producing debug info from rendering it, and is cleared each frame.
- 3D primitives render inside the camera; labels project to the screen and render in 2D.
- A tagged command struct holds every primitive kind.
- Bounded queues, borrowed text and a master toggle are the practical details.
- Depth testing decides whether debug shapes are hidden or drawn through.

## Next

[Lesson 0x29 - Camera System](chapter-0x29-camera-system.md): one camera that can
follow, orbit, and switch modes.
