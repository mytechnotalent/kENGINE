# Lesson 0x1D - The 3D Camera

> **Before you start:** [Lesson 0x1C - LMMS Basics](chapter-0x1C-lmms-basics.md)
>
> **Goal:** leave flatland. Represent an eye in 3D with a position, a yaw and a pitch, derive its forward and right directions, move it with `dt`, and hand it to raylib as a `Camera3D` to draw a real 3D scene.
>
> **Files:** [`lessons/0x1D-3d-camera/`](../lessons/0x1D-3d-camera/)

Controls: `WASD` move, `Q`/`E` down/up, arrow keys look, `Esc` exits.

By the end you will be able to explain world space, view space and screen space, what the `Camera3D` fields mean, how perspective makes distant things smaller, why pitch is clamped, and how a right vector is derived from yaw alone.

## What you need

- Lesson `0x1C` finished
- `clang-format` for the format check

## From two dimensions to three

Every lesson until now used `(x, y)`: a point on a flat plane, with y growing down the screen.

A 3D world uses three coordinates:

```
x -> right
y -> up
z -> toward the viewer (out of the screen)
```

That is raylib's convention: a right-handed system with y up. A point `(0, 0, -5)` is five units *in front* of the origin if you are looking down -z.

Positions are `Vector3 {x, y, z}` - three floats, 12 bytes. All the vector math from `0x0C` carries over: add, subtract, scale, length, normalize, dot, and the new cross product, which builds a vector perpendicular to two others.

## Spaces

A vertex travels through several coordinate systems before it is a pixel:

```
world space      absolute positions in the level
   | view matrix (the camera)
   v
view space       relative to the eye: camera at origin, looking down -z
   | projection matrix
   v
clip space       the frustum becomes a cube; w holds depth
   | perspective divide (divide by w)
   v
NDC              normalized device coordinates, -1..1
   | viewport
   v
screen space     pixels
```

The **view matrix** is the inverse of the camera's own transform: moving the camera right is the same as moving the world left. The **projection matrix** encodes the field of view and aspect ratio, and the **perspective divide** is what makes far things small: after projection, x and y are divided by depth.

```
projected x = x / (z * tan(fov/2) * aspect)
projected y = y / (z * tan(fov/2))
```

A point twice as far away has half the projected size. That single division is the difference between an orthographic drawing and a view that feels like eyes.

## Camera3D

raylib packs the whole setup into one struct:

```c
typedef struct Camera3D {
  Vector3 position;   // Eye
  Vector3 target;     // Where it looks
  Vector3 up;         // Which way is up (usually {0,1,0})
  float fovy;         // Vertical field of view, degrees
  int projection;     // CAMERA_PERSPECTIVE or CAMERA_ORTHOGRAPHIC
} Camera3D;
```

`BeginMode3D(camera)` builds the view and projection matrices and sets the depth test. Every 3D draw call until `EndMode3D` is transformed by them.

```c
Camera3D view = cam_view(&cam, 60.0f);
BeginMode3D(view);
DrawGrid(40, 1.0f);
DrawCube((Vector3){0, 1, -5}, 2, 2, 2, MAROON);
EndMode3D();
```

**Field of view** is the vertical angle of the visible cone, in degrees. Wider sees more with more distortion at the edges; narrower zooms.

The **depth buffer** stores the nearest depth per pixel. Opaque objects can be drawn in any order because a farther fragment fails the depth test. Transparent objects cannot, which is a later problem.

`DrawGrid(slices, spacing)` draws a ground grid: two lines per slice, one unit apart here. `DrawCube(center, width, height, depth, color)` draws a box centered at a point.

## Yaw and pitch

Instead of storing a target point, store two angles:

- **yaw:** rotation around the y axis. 0 looks toward -z.
- **pitch:** tilting up or down.

The forward direction follows from the angles:

```
forward.x =  sin(yaw) * cos(pitch)
forward.y =  sin(pitch)
forward.z = -cos(yaw) * cos(pitch)
```

Check: `yaw = 0, pitch = 0` gives `(0, 0, -1)` - straight ahead. `yaw = 90` gives `(1, 0, 0)` - turned right. Pitch lifts the y component and shortens the horizontal part, keeping the length at 1.

The right direction is the horizontal perpendicular:

```
right.x = cos(yaw)
right.y = 0
right.z = sin(yaw)
```

At `yaw = 0`, right is `(1, 0, 0)` - +x when facing -z. The cross product `forward x up` gives the same thing, but the yaw formula is cheaper and always flat.

**Pitch is clamped to 89 degrees.** At exactly 90 the forward vector is straight up, the view direction and the up vector are parallel, and the look-at matrix collapses - the classic gimbal problem. Clamping avoids it.

Movement combines the two directions:

```
pos += forward * forward_input * speed * dt
pos += right   * strafe_input  * speed * dt
```

Forward includes pitch, so this is a fly camera: looking up and pressing W ascends. For a walking camera you would flatten forward first - an exercise.

## New words

| Word | Meaning |
| --- | --- |
| world space | absolute coordinates in the level |
| view space | coordinates relative to the eye |
| clip space | after projection, before the perspective divide |
| NDC | normalized device coordinates, -1 to 1 |
| projection | the matrix that applies perspective |
| frustum | the visible pyramid between near and far planes |
| field of view | the angle of the visible cone |
| aspect ratio | width divided by height |
| yaw | rotation around the vertical axis |
| pitch | up/down tilt |
| gimbal lock | losing a degree of freedom when axes align |
| right vector | the direction to the camera's right |
| depth buffer | per-pixel nearest-depth storage |

## The code

```
src/
  main.c      <- entry point
  game.c      <- fly camera over a grid
  game.h
  camera3d.c  <- yaw/pitch eye
  camera3d.h
tests/
  camera3d_test.c <- forward, unit/perp, pitch clamp, move, view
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
// src/camera3d.h
#ifndef CAMERA3D_H
#define CAMERA3D_H

#include "raylib.h"

/**
 * @brief An eye with yaw and pitch
 */
typedef struct {
  Vector3 pos; // Eye position in world units.
  float yaw;   // Radians around y, 0 looks toward -z.
  float pitch; // Radians up or down.
} cam_t;

/**
 * @brief Unit forward direction
 *
 * @param c camera
 * @return direction
 */
Vector3 cam_forward(const cam_t *c);

/**
 * @brief Unit right direction, flat on the xz plane
 *
 * @param c camera
 * @return direction
 */
Vector3 cam_right(const cam_t *c);

/**
 * @brief Turn the camera, clamping pitch to 89 degrees
 *
 * @param c camera
 * @param dyaw radians to turn
 * @param dpitch radians to tilt
 * @return none
 */
void cam_turn(cam_t *c, float dyaw, float dpitch);

/**
 * @brief Move along forward and right
 *
 * @param c camera
 * @param forward amount along the view direction
 * @param strafe amount along the right direction
 * @param dt seconds since the last frame
 * @param speed units per second
 * @return none
 */
void cam_move(cam_t *c, float forward, float strafe, float dt, float speed);

/**
 * @brief Build a raylib camera looking forward
 *
 * @param c camera
 * @param fovy vertical field of view in degrees
 * @return Camera3D for BeginMode3D
 */
Camera3D cam_view(const cam_t *c, float fovy);

#endif // CAMERA3D_H
```

```c
// src/camera3d.c
#include "camera3d.h"
#include "raymath.h"
#include <math.h>

// Largest pitch in radians (89 degrees).
#define PITCH_MAX (89.0f * DEG2RAD)

Vector3 cam_forward(const cam_t *c) {
  float cp = cosf(c->pitch);
  return (Vector3){sinf(c->yaw) * cp, sinf(c->pitch), -cosf(c->yaw) * cp};
}

Vector3 cam_right(const cam_t *c) {
  return (Vector3){cosf(c->yaw), 0.0f, sinf(c->yaw)};
}

void cam_turn(cam_t *c, float dyaw, float dpitch) {
  c->yaw += dyaw;
  c->pitch = Clamp(c->pitch + dpitch, -PITCH_MAX, PITCH_MAX);
}

void cam_move(cam_t *c, float forward, float strafe, float dt, float speed) {
  Vector3 f = cam_forward(c);
  Vector3 r = cam_right(c);
  float step = speed * dt;
  c->pos = Vector3Add(c->pos, Vector3Scale(f, forward * step));
  c->pos = Vector3Add(c->pos, Vector3Scale(r, strafe * step));
}

Camera3D cam_view(const cam_t *c, float fovy) {
  Vector3 target = Vector3Add(c->pos, cam_forward(c));
  return (Camera3D){c->pos, target, (Vector3){0, 1, 0}, fovy,
                    CAMERA_PERSPECTIVE};
}
```

```c
// src/game.c
#include "game.h"
#include "camera3d.h"
#include "raylib.h"
#include "raymath.h"

// Movement speed in units per second.
#define SPEED 8.0f
// Turn speed in radians per second.
#define TURN_SPEED 1.8f
// Vertical field of view in degrees.
#define FOVY 60.0f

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
 * @brief Read the keys and move the camera
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  float turn = TURN_SPEED * dt;
  cam_turn(&cam, axis(KEY_RIGHT, KEY_LEFT) * turn,
           axis(KEY_UP, KEY_DOWN) * turn);
  cam_move(&cam, axis(KEY_W, KEY_S), axis(KEY_D, KEY_A), dt, SPEED);
  cam.pos.y += axis(KEY_E, KEY_Q) * SPEED * dt;
}

/**
 * @brief Draw the grid and the test objects
 *
 * @param none
 * @return none
 */
static void draw_objects(void) {
  DrawGrid(40, 1.0f);
  DrawCube((Vector3){0, 1, -5}, 2, 2, 2, MAROON);
  DrawCubeWires((Vector3){0, 1, -5}, 2, 2, 2, DARKGRAY);
  DrawCube((Vector3){4, 0.5f, -8}, 1, 1, 1, BLUE);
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
  draw_objects();
  EndMode3D();
}

/**
 * @brief Draw the camera state and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("pos %.1f %.1f %.1f  yaw %.0f  pitch %.0f", cam.pos.x,
                      cam.pos.y, cam.pos.z, cam.yaw * RAD2DEG,
                      cam.pitch * RAD2DEG),
           10, 10, 16, DARKGRAY);
  DrawText("WASD move  Q/E down/up  arrows look  Esc quit", 10, 30, 16, GRAY);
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
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x1D: 3D Camera");
  cam = (cam_t){{0, 2, 5}, 0.0f, 0.0f};
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x1D-3d-camera
make run
```

Walk forward with `W`: the cube grows as you approach. Turn with the arrows and watch the grid slide.

## Line by line

### `cam_t`

Three things: where the eye is, which way it is turned (yaw), and how much it is tilted (pitch). Two floats encode a whole orientation.

### `cam_forward`

```c
float cp = cosf(c->pitch);
return (Vector3){sinf(c->yaw) * cp, sinf(c->pitch), -cosf(c->yaw) * cp};
```

The horizontal part uses `sin/cos` of yaw, scaled by `cos(pitch)` so the vector stays unit length as the pitch grows. The y component is `sin(pitch)`. The minus on z is what makes yaw 0 point toward -z.

### `cam_right`

```c
return (Vector3){cosf(c->yaw), 0.0f, sinf(c->yaw)};
```

Perpendicular to the horizontal forward direction, length 1, always flat. Pitch does not affect which way is right.

### `cam_turn`

```c
c->yaw += dyaw;
c->pitch = Clamp(c->pitch + dpitch, -PITCH_MAX, PITCH_MAX);
```

Yaw is free to accumulate (it wraps naturally through trigonometry). Pitch is clamped to avoid the parallel-axes singularity. `Clamp` comes from raymath.

### `cam_move`

Forward and right are unit vectors, so multiplying by `speed * dt` gives exactly that many units per second in each direction. Adding scaled vectors is the same `pos + dir * speed * dt` pattern from `0x02`, now in 3D.

### `cam_view`

The target is the eye plus forward. The up vector is world up `(0,1,0)`, the FOV is passed in, and the projection is perspective. raylib computes the view matrix from position, target and up, and the projection from the field of view and aspect ratio.

### `update` in the game

Arrow keys turn and tilt, `WASD` move along forward and right, `Q`/`E` change height. The `axis` helper turns two key states into `-1`, `0` or `1` - the same trick as previous lessons. All amounts are multiplied by `dt`.

### `draw_world`

`BeginMode3D` switches to 3D: matrices set, depth test enabled. Everything drawn until `EndMode3D` is transformed by the camera and projected to the screen.

## Under the hood

- **The view matrix is a look-at.** It builds a basis: `f = normalize(target - eye)`, `r = normalize(cross(f, up))`, `u = cross(r, f)`, then a rotation and translation putting the eye at the origin looking down -z.
- **The projection matrix.** With `f = 1/tan(fovy/2)`, it scales x by `f/aspect` and y by `f`, and sets up the near/far mapping and the `w = -z` row that makes the perspective divide happen.
- **Perspective divide.** Clip coordinates are divided by `w` after the vertex shader; that is where "divided by distance" is implemented in hardware.
- **Aspect ratio.** A 800x450 window is 16:9; the projection uses it so circles stay circular instead of ellipses.
- **Near and far planes.** Geometry closer than near or farther than far is clipped. raylib picks defaults; too small a near plane wastes depth precision.
- **Depth buffer.** One depth value per pixel, nearest wins. It is why opaque draw order does not matter - and why transparency needs sorting.
- **Y up, screen y down.** The 3D world is y-up; raylib flips at the viewport so 2D text drawn afterwards still has y down.
- **Units.** Nothing enforces meters, but 1 unit = 1 meter keeps speed, gravity and near/far sensible.
- **Floating point precision.** At very large world coordinates, float resolution degrades. Large worlds shift the origin near the camera.
- **Gimbal lock.** With only yaw and pitch you cannot roll, and pitch at 90 degrees aligns forward with up. Clamping is the cheap fix; quaternions are the general one.

## Testing

`make test` runs `tests/camera3d_test.c` against the real `camera3d.c`:

- yaw 0 looks down -z, a quarter turn looks down +x
- forward and right are unit length and perpendicular
- pitch clamps at plus and minus 89 degrees
- moving forward changes z, strafing changes x
- the raylib camera starts at the eye, targets forward, and keeps the FOV and perspective

The perpendicularity test is the one that catches a sign error in `cam_right`.

## Common mistakes

- **Reversing a sign in forward.** The camera looks backward or left; the unit test catches it.
- **Forgetting to normalize.** Speed becomes direction-dependent.
- **Not clamping pitch.** At 90 degrees the view flips or goes blank.
- **Using `target` and `position` inconsistently.** `Camera3D` wants both; our `cam_t` stores an eye and derives the target.
- **Applying `dt` to turning but not moving.** Different feel at different frame rates.
- **Drawing 2D text inside `BeginMode3D`.** It inherits the 3D transform; draw the HUD after `EndMode3D`.
- **Confusing the field of view axis.** raylib's `fovy` is vertical.
- **Expecting transparency to sort itself.** The depth buffer does not handle it.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `W` moves you toward the cube and it gets larger.
- The right arrow turns the view to the right, the up arrow turns it up.
- Looking up stops before you tip over backwards.
- `make test` finishes without an assertion message.

## Exercises

1. Make a walking camera: flatten forward before moving.
2. Add mouse look while the left button is held.
3. Draw the forward and right vectors as lines from the eye.
4. Add a second camera (orbit around a point) toggled with a key.
5. Draw a textured plane using the texture from `0x07`.
6. Place hundreds of cubes in an array and fly through them.
7. Print the view matrix's translation by comparing with the camera position.
8. Clamp the camera to a world box and explain why the view still works.

## Answers

1. Use `(sin yaw, 0, -cos yaw)` as forward. It already has length 1, so the speed does not drop when you look up or down.
2. Multiply `GetMouseDelta()` by a small factor such as 0.003 and pass it to `cam_turn`. Do not multiply by `dt`: the mouse already reports a distance, not a speed.
3. Lines that start in the eye are seen end-on, so start them a little in front and below.
4. The eye is `target + r * (sin a, h, cos a)`. The camera looks at the target instead of along yaw.
5. Make a model from `GenMeshPlane` and set the texture of its material.
6. A cube costs the same when it is behind you. Culling comes in Part II.
7. They differ: the view matrix holds `-(R * pos)`. With the eye at (0, 2, 5) looking along -z it is (0, -2, -5). With another yaw the numbers mix.
8. Clamp `pos` after the movement. The view is built from `pos` every frame, so it always fits the clamped value.

## What you learned

- 3D uses `(x, y, z)` with y up and z toward the viewer in raylib.
- Vertices flow from world to view to clip to NDC to screen.
- The perspective divide by depth is what makes distant things smaller.
- `Camera3D` holds an eye, a target, an up vector, a field of view and a projection.
- Yaw and pitch define an orientation; forward and right derive from them.
- Pitch must be clamped to avoid the parallel-axes singularity.
- The depth buffer makes opaque draw order irrelevant.

## Next

[Lesson 0x1E - First 3D Scene](chapter-0x1E-first-3d-scene.md): a room built
from a text map, with walls you cannot walk through.
