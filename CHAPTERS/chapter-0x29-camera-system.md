# Lesson 0x29 - Camera System

> **Before you start:** [Lesson 0x28 - Debug Draw](chapter-0x28-debug-draw.md)
>
> **Goal:** give the engine one camera abstraction with several behaviors - orbit around a target, follow behind it - plus smooth motion that looks the same at any frame rate. The position math is pure and tested.
>
> **Files:** [`lessons/0x29-camera-system/`](../lessons/0x29-camera-system/)

Controls: arrow keys change yaw and pitch, the wheel or `-`/`=` changes distance, `C` cycles modes, `Esc` exits.

By the end you will be able to explain spherical coordinates, how an orbit camera is built from yaw/pitch/distance, how a follow camera differs, why naive `lerp` is frame-rate dependent, and how exponential smoothing fixes it.

## What you need

- Lesson `0x28` finished
- `clang-format` for the format check

## Why a camera system

`0x1D` built one free-fly eye. Games need several behaviors over the same target:

- **Orbit:** circle a character while always looking at it - model viewers, strategy cameras, character screens.
- **Follow:** sit behind and above the player - third-person action.
- **First person:** at the player's eye - shooters.
- **Free:** fly anywhere - editors and debug views.

Writing each as separate code duplicates the look-at, the smoothing and the target. A **camera system** stores the shared state (target, angles, distance, mode) and derives an eye position per mode.

```
camctrl_t { target, yaw, pitch, dist, mode }
              |
              v  camctrl_position()
   orbit: spherical around target
   follow: behind the target on the floor plane
              |
              v  smoothing
        Camera3D { eye, target, up, fovy, projection }
```

## Spherical coordinates

An orbit camera is a point on a sphere around the target:

```
x = target.x + sin(yaw) * cos(pitch) * dist
y = target.y + sin(pitch) * dist
z = target.z + cos(yaw) * cos(pitch) * dist
```

- `dist` is the radius - the distance never changes as the angles turn.
- `pitch` lifts you above or below the target.
- `cos(pitch)` shrinks the horizontal part as you look from above.

At `yaw = 0, pitch = 0` the eye is at `target + (0, 0, dist)` - directly in front on the z axis. Increasing yaw circles around.

Pitch is clamped near +-75 degrees so the camera never looks exactly along its own up vector.

## Follow

A follow camera ignores pitch for its position:

```
x = target.x + sin(yaw) * dist
z = target.z + cos(yaw) * dist
y = target.y + HEIGHT
```

It stays a fixed height above the target and `dist` behind it, and the look-at target keeps the character centered. This is the simplest third-person camera; a real one adds collision (pull in when a wall is behind) and a spring arm.

## Smoothing that respects time

Naive smoothing:

```c
p = lerp(p, goal, 0.1f);   // every frame
```

At 120 FPS this runs twice as often as at 60, so the camera catches up twice as fast. The feel depends on the frame rate - the same bug `0x02` fixed for motion, now in a subtler place.

The fix is exponential smoothing:

```
t = 1 - exp(-rate * dt)
p = p + (goal - p) * t
```

`rate` is a speed in "e-folds per second". For any `dt`, `t` lies in `[0, 1)`: `dt = 0` gives no movement, a long `dt` gives almost all of it, and the result never overshoots. Two different frame rates produce the same position at the same wall-clock time, up to rounding.

```
rate 5, dt 1/60: t = 1 - e^(-0.0833) = 0.08
rate 5, dt 1/30: t = 1 - e^(-0.1667) = 0.15   (two 60fps frames give 1-(1-0.08)^2 = 0.15)
```

The half-life - the time to cover half the remaining distance - is `ln(2)/rate`, a stable way to tune the feel.

Negative rates and zero dt are guarded: the clamp makes a bad rate do nothing instead of pushing the camera away.

## Modes

```c
typedef enum {
  CAM_ORBIT,
  CAM_FOLLOW,
  CAM_MODES,
} cam_mode_t;
```

`CAM_MODES` is the count sentinel, and cycling is `(mode + 1) % CAM_MODES`. `camctrl_position` dispatches on the mode - a two-way version of `0x15`'s state tables.

## New words

| Word | Meaning |
| --- | --- |
| orbit camera | circles a target, always looking at it |
| follow camera | sits behind and above a target |
| spherical coordinates | distance, yaw and pitch instead of x, y, z |
| yaw | horizontal angle |
| pitch | vertical angle |
| exponential smoothing | time-corrected approach using `1 - e^(-rate*dt)` |
| rate | speed of the smoothing in e-folds per second |
| half-life | time to close half the distance, `ln(2)/rate` |
| spring arm | follow offset that shortens when blocked |
| target | the point the camera looks at |

## The code

```
src/
  main.c      <- entry point
  game.c      <- target path, controls and drawing
  game.h
  camctrl.c   <- modes, position and smoothing
  camctrl.h
tests/
  camctrl_test.c <- orbit, pitch, follow, cycling, zoom, smoothing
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
// src/camctrl.h
#ifndef CAMCTRL_H
#define CAMCTRL_H

#include "raylib.h"

// Distance limits.
#define CAMCTRL_MIN 2.0f
#define CAMCTRL_MAX 20.0f
// Height of the follow camera above the target.
#define CAMCTRL_HEIGHT 3.0f

/**
 * @brief Camera behaviors
 */
typedef enum {
  CAM_ORBIT,  // Circle the target.
  CAM_FOLLOW, // Sit behind and above the target.
  CAM_MODES,  // Number of modes.
} cam_mode_t;

/**
 * @brief Camera state around one target
 */
typedef struct {
  Vector3 target;  // Point being looked at.
  float yaw;       // Horizontal angle in radians.
  float pitch;     // Elevation, used by orbit.
  float dist;      // Distance from the target.
  cam_mode_t mode; // Active mode.
} camctrl_t;

/**
 * @brief Start in orbit mode with sane defaults
 *
 * @param c camera
 * @return none
 */
void camctrl_init(camctrl_t *c);

/**
 * @brief Switch to the next mode
 *
 * @param c camera
 * @return none
 */
void camctrl_next(camctrl_t *c);

/**
 * @brief Change the distance, clamped to the limits
 *
 * @param c camera
 * @param delta amount in world units
 * @return none
 */
void camctrl_zoom(camctrl_t *c, float delta);

/**
 * @brief Eye position for the current mode
 *
 * @param c camera
 * @return position in world units
 */
Vector3 camctrl_position(const camctrl_t *c);

/**
 * @brief Move a point toward a goal with exponential smoothing
 *
 * @param current current point
 * @param goal wanted point
 * @param rate higher is faster, 0 never moves
 * @param dt seconds since the last frame
 * @return smoothed point
 */
Vector3 camctrl_smooth(Vector3 current, Vector3 goal, float rate, float dt);

#endif // CAMCTRL_H
```

```c
// src/camctrl.c
#include "camctrl.h"
#include "raymath.h"
#include <math.h>

/**
 * @brief Orbiting eye position
 *
 * @param c camera
 * @return position
 */
static Vector3 orbit_pos(const camctrl_t *c) {
  float cp = cosf(c->pitch);
  return (Vector3){c->target.x + sinf(c->yaw) * cp * c->dist,
                   c->target.y + sinf(c->pitch) * c->dist,
                   c->target.z + cosf(c->yaw) * cp * c->dist};
}

/**
 * @brief Following eye position
 *
 * @param c camera
 * @return position
 */
static Vector3 follow_pos(const camctrl_t *c) {
  float x = sinf(c->yaw) * c->dist;
  float z = cosf(c->yaw) * c->dist;
  return (Vector3){c->target.x + x, c->target.y + CAMCTRL_HEIGHT,
                   c->target.z + z};
}

void camctrl_init(camctrl_t *c) {
  c->target = (Vector3){0, 0, 0};
  c->yaw = 0.0f;
  c->pitch = 0.4f;
  c->dist = 8.0f;
  c->mode = CAM_ORBIT;
}

void camctrl_next(camctrl_t *c) {
  c->mode = (cam_mode_t)((c->mode + 1) % CAM_MODES);
}

void camctrl_zoom(camctrl_t *c, float delta) {
  c->dist = Clamp(c->dist + delta, CAMCTRL_MIN, CAMCTRL_MAX);
}

Vector3 camctrl_position(const camctrl_t *c) {
  if (c->mode == CAM_FOLLOW)
    return follow_pos(c);
  return orbit_pos(c);
}

Vector3 camctrl_smooth(Vector3 current, Vector3 goal, float rate, float dt) {
  float k = rate > 0.0f ? rate : 0.0f;
  float t = 1.0f - expf(-k * (dt > 0.0f ? dt : 0.0f));
  Vector3 d = Vector3Subtract(goal, current);
  return (Vector3){current.x + d.x * t, current.y + d.y * t,
                   current.z + d.z * t};
}
```

```c
// src/game.c
#include "game.h"
#include "camctrl.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Target radius of the circular path.
#define PATH_RADIUS 5.0f
// Target height in world units.
#define TARGET_Y 1.0f
// Orbit speed of the target.
#define PATH_SPEED 0.6f
// Camera turn speed in radians per second.
#define TURN_SPEED 1.5f
// Zoom step per key press.
#define ZOOM_STEP 1.0f
// Smoothing rate.
#define SMOOTH 6.0f
// Field of view in degrees.
#define FOVY 60.0f

// Mode names for the HUD.
static const char *MODE_NAMES[] = {"orbit", "follow"};
// Camera state.
static camctrl_t ctrl;
// Smoothed eye position.
static Vector3 eye;
// Target animation phase.
static float phase;

/**
 * @brief Move the target around a circle
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_target(float dt) {
  phase += dt * PATH_SPEED;
  ctrl.target =
      (Vector3){cosf(phase) * PATH_RADIUS, TARGET_Y, sinf(phase) * PATH_RADIUS};
}

/**
 * @brief Read the yaw and pitch keys
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_look(float dt) {
  float turn = TURN_SPEED * dt;
  ctrl.yaw -= (float)(IsKeyDown(KEY_RIGHT) - IsKeyDown(KEY_LEFT)) * turn;
  ctrl.pitch += (float)(IsKeyDown(KEY_UP) - IsKeyDown(KEY_DOWN)) * turn;
  ctrl.pitch = Clamp(ctrl.pitch, -1.3f, 1.3f);
}

/**
 * @brief Read the zoom wheel and keys
 *
 * @param none
 * @return none
 */
static void update_zoom(void) {
  float wheel = GetMouseWheelMove();
  float keys = (float)(IsKeyPressed(KEY_EQUAL) - IsKeyPressed(KEY_MINUS));
  ctrl.dist += (wheel + keys) * ZOOM_STEP;
  ctrl.dist = Clamp(ctrl.dist, CAMCTRL_MIN, CAMCTRL_MAX);
}

/**
 * @brief Read the camera keys
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_controls(float dt) {
  update_look(dt);
  update_zoom();
  if (IsKeyPressed(KEY_C))
    camctrl_next(&ctrl);
}

/**
 * @brief Advance the target, the controls and the smoothing
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_target(dt);
  update_controls(dt);
  eye = camctrl_smooth(eye, camctrl_position(&ctrl), SMOOTH, dt);
}

/**
 * @brief Draw the world through the camera
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  Camera3D view = {eye, ctrl.target, {0, 1, 0}, FOVY, CAMERA_PERSPECTIVE};
  BeginMode3D(view);
  DrawGrid(40, 1.0f);
  DrawCubeV(ctrl.target, (Vector3){1, 1, 1}, MAROON);
  DrawLine3D(eye, ctrl.target, LIGHTGRAY);
  EndMode3D();
}

/**
 * @brief Draw the mode and key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(
      TextFormat("mode: %s   dist: %.1f", MODE_NAMES[ctrl.mode], ctrl.dist), 10,
      10, 16, DARKGRAY);
  DrawText("arrows: angle  wheel: zoom  C: mode  Esc: quit", 10, 30, 16, GRAY);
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

/**
 * @brief Open the window and start the camera
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x29: Camera");
  camctrl_init(&ctrl);
  eye = camctrl_position(&ctrl);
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
cd lessons/0x29-camera-system
make run
```

Orbit the moving cube with the arrows, zoom with the wheel, press `C` to switch to follow mode and see the difference.

## Line by line

### `orbit_pos`

Spherical to Cartesian. `cos(pitch)` factors x and z so the total length stays `dist`: `x² + y² + z² = dist²(cos²p(sin²y + cos²y) + sin²p) = dist²`.

### `follow_pos`

No pitch: the eye is on a horizontal circle of radius `dist` around the target, lifted by `CAMCTRL_HEIGHT`. The look-at target keeps the cube centered.

### `camctrl_init`

Zero target, a slight downward tilt (`pitch 0.4`), distance 8, orbit mode. Defaults make the first frame sensible.

### `camctrl_next`

`(mode + 1) % CAM_MODES` - the sentinel makes the wrap automatic when a mode is added.

### `camctrl_zoom`

`Clamp` keeps the distance in `[2, 20]`: too close clips into the target, too far is a speck.

### `camctrl_position`

Dispatch on mode. Adding a mode means one enum entry, one name, and one branch.

### `camctrl_smooth`

```c
float k = rate > 0.0f ? rate : 0.0f;
float t = 1.0f - expf(-k * (dt > 0.0f ? dt : 0.0f));
```

Guard the rate and the time, compute the frame-rate-independent fraction, then move each component by `difference * t`. `t` is always in `[0, 1)` for positive inputs, so the point approaches the goal without overshooting.

### The game

`update_target` moves the cube; `update_controls` reads angles, zoom and mode; `update` smooths the eye toward the mode's position. `draw_world` builds the `Camera3D` from eye and target, and draws a line between them so the geometry is visible.

## Under the hood

- **Exponential smoothing is a first-order filter.** Each frame removes a fixed fraction of the remaining distance; over time `remaining = initial * e^(-rate * time)`. That is why it is frame-rate independent while `lerp(0.1)` is not.
- **Half-life tuning.** `ln(2)/rate` seconds to halve the distance is easier to reason about than a rate.
- **Snapping.** A tiny remaining distance can be snapped to zero to avoid endless micro-moves.
- **Camera modes in engines.** Third-person cameras add a spring arm with collision, a look-ahead, and separate yaw/pitch for the camera and the character. Orbit cameras add panning and target dragging.
- **Look-at construction.** raylib builds the view matrix from position, target and up; the up vector must not be parallel to the view direction, which the pitch clamp guarantees.
- **Camera shake** is a temporary offset added to the eye - another use for the smoothing state.
- **Fixed timestep vs camera.** With `0x0B`'s fixed simulation, smooth the camera with the render `dt`, not the tick, or it stutters at low frame rates.
- **FOV as feedback.** Sprint or damage can change `fovy` briefly - a cheap effect that the `Camera3D` struct makes easy.

## Testing

`make test` runs `tests/camctrl_test.c` against the real `camctrl.c`:

- orbit keeps a constant distance from the target
- increasing pitch raises the eye
- follow sits at the configured height and horizontal distance
- mode cycling wraps back to orbit
- zoom clamps at both limits
- a zero time step changes nothing
- repeated smoothing converges without overshooting

The radius test is the one that catches a missing `cos(pitch)` factor.

## Common mistakes

- **Using naive `lerp` per frame.** The camera speed depends on FPS.
- **Forgetting the pitch factor.** The orbit radius changes with elevation.
- **Not clamping pitch.** The camera flips at the poles.
- **Zooming past the target.** Clamp the distance.
- **Smoothing the target instead of the eye.** The look-at point should stay exact.
- **Ignoring `dt = 0`.** Exponential smoothing must handle it.
- **Using the render camera in a fixed-step simulation.** Tie camera smoothing to render time.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The camera glides after the moving cube instead of jumping with it.
- `C` changes the mode name in the HUD and the camera moves smoothly to its new place.
- The wheel stops at distance 2 and at distance 20.
- `make test` passes, including the check that a time step of 0 changes nothing.

## Exercises

1. Add a first-person mode positioned at the target plus an eye height.
2. Add spring-arm collision: shorten `dist` when a wall is behind the target.
3. Add camera shake with a decaying offset.
4. Tune the half-life instead of the rate and print it in the HUD.
5. Add panning that moves the target with the middle mouse button.
6. Interpolate yaw through the shortest path with `mathx_lerp_angle`.
7. Add a cinematic mode that lerps between named shots.
8. Profile camera update time with `0x18`.

## Answers

1. Add `CAM_FIRST` to the enum before `CAM_MODES`. Its position is the target plus an eye height of 1.6, and it must look along yaw and pitch instead of at the target. Do not draw the target in this mode; you are inside it.
2. Cast a ray from the target to the wanted camera position. If it hits a wall at distance d, use `d - 0.2` in place of `dist` for this frame only. When the wall is gone, the camera goes back to the distance the player chose.
3. Keep an amount that shrinks: `amount *= expf(-6.0f * dt)`. Add a random offset times that amount to the final position, never to the stored one, or the camera drifts away.
4. The half-life is `log(2) / rate`. A rate of 6 gives `0.693 / 6 = 0.116` seconds: after that time half of the distance is left. Most people find "half the way in 0.1 seconds" easier to picture than "rate 7".
5. While the middle button is down, move the target along the camera's right and up directions by the mouse delta times a small factor. Multiply by `dist` as well, so panning feels the same near and far.
6. Use `yaw = mathx_lerp_angle(yaw, goal, t)`. From 350 to 10 degrees it turns 20 degrees forward; an ordinary lerp would turn 340 degrees back.
7. A shot is a position, a target and a duration. Take `t = elapsed / duration`, ease it with `mathx_smoothstep`, and lerp position and target between two shots. When t reaches 1, go to the next pair.
8. It is a handful of sine, cosine and `expf` calls, so expect well under a microsecond. Time a loop of 100,000 calls and divide; a single call is shorter than the clock can measure well.

## What you learned

- A camera system shares target, angles and distance across modes.
- Orbit positions are spherical coordinates; the radius stays constant.
- Follow cameras use a flat offset plus height.
- Exponential smoothing `1 - e^(-rate*dt)` is frame-rate independent and never overshoots.
- Mode enums with a count sentinel make cycling and extension trivial.
- Pure position math can be tested without a window.

## Next

[Lesson 0x2A - Text Input](chapter-0x2A-text-input.md): typing into the game,
with a cursor, editing and a bounded buffer.
