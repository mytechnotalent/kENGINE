# Lesson 0x51 - Camera Collision

> **Before you start:** [Lesson 0x50 - Rotation Frames](chapter-0x50-rotation-frames.md)
>
> **Goal:** keep a third-person camera out of walls. A boom ("spring arm") extends behind the player, a ray from the player's head finds the nearest wall, and the arm shortens to stay in front of it - at once when pulling in, slowly when extending. The arm logic is tested.
>
> **Files:** [`lessons/0x51-camera-collision/`](../lessons/0x51-camera-collision/)

Controls: `WASD` move the player, arrows look, the wheel changes the boom length, `Esc` exits.

By the end you will be able to explain why third-person cameras clip, how a spring arm solves it, why pulling in must be instant while extending is smooth, and what to do when the camera gets too close.

## What you need

- Lessons `0x29` (camera modes) and `0x48` (3D collision) finished
- `clang-format` for the format check

## The problem

A third-person camera sits some distance behind and above the player, looking at them. If the player backs up to a wall, the camera's ideal position is *inside the wall* - you see through it into the void, or the wall fills the screen.

The fix is to shorten the boom until it is in front of the wall:

```
pivot (player head)
   o----------------> ideal eye (behind)
        \
         \ hit wall here
          v
   o------+   shortened eye
```

The camera stays between the pivot and the wall.

## The spring arm

Three numbers and a rule:

```c
typedef struct {
  float desired; // Wanted length.
  float length;  // Current length.
  float min;     // Shortest length the player may ask for.
  float margin;  // Gap kept from walls.
} arm_t;
```

Each frame:

1. Ray from the pivot toward the camera direction.
2. Find the nearest wall hit `t` (or none).
3. Target length = `t - margin`, never below 0 and never above `desired`.
4. If the target is shorter, use it at once; if it is longer, ease toward it.
5. Place the eye at `pivot + dir * length`.

```c
float arm_target(const arm_t *a, float hit) {
  float want = hit < 0.0f ? a->desired : hit - a->margin;
  return Clamp(want, 0.0f, a->desired);
}
```

`hit < 0` means no wall: the arm extends fully. The wall always wins: with a margin of 0.4, a wall 1.0 behind the head gives 0.6, even when `min` is 1. Holding on to `min` there would put the eye exactly on the wall, and a closer wall would put it behind.

## Asymmetric smoothing

Snapping instantly avoids clipping but pops; smoothing both ways looks nice but the camera lags *into* the wall when you back up. The standard compromise:

```
pull in  at once: the camera is never inside a wall
extend   slowly (rate 6): the camera glides back out
```

```c
float t = 1.0f - expf(-ARM_OUT * dt);
if (target < a->length)
  a->length = target;
else
  a->length += (target - a->length) * t;
```

Exponential smoothing (`0x29`) keeps it frame-rate independent. In one frame at 60 FPS it covers `1 - e^(-6/60)`, about 10% of the remaining gap.

Why not smooth both ways, only faster on the way in? Because every smoothed frame before the end is a frame inside the wall. With a rate of 24, an arm of length 6 that meets a wall at distance 2 needs six frames to get in front of it, a tenth of a second in which you see through the wall. Snapping costs a small jump, and a jump is less ugly than a hole in the world.

## Casting the ray

The pivot is the player's head (`player + (0, 1.2, 0)`). The direction is the camera's backward vector:

```c
Vector3 dir = Vector3Negate(cam_forward(&cam));
float hit = nearest_hit(pivot, dir);
```

`nearest_hit` (from `0x48`'s ray-box, reused) tests every wall box and keeps the smallest `t`, or -1 when the ray misses. Only the first hit matters: a wall farther than another is irrelevant.

A single thin ray has a flaw: it can slip through a corner between two walls while the camera's near plane still clips one. Real engines cast a **sphere** or several offset rays ("whiskers"). The ray is the 80% solution.

## When the camera gets too close

If the player stands with their back to a wall, the arm becomes shorter than `min` and the camera moves into their head. Options:

- Hide or fade out the player model as the camera approaches.
- Offset the pivot upward and let the camera look down.
- Push the camera laterally (shoulder offset).

The first is what most games do, and the demo does it too: below `min` the player cube is not drawn, so you look out of its eyes instead of at its inside.

## The demo

A room with four walls, a pillar and a floor, a player cube you move with `WASD`, and a boom you steer with the arrows. Walk toward a wall and turn so the camera would go through it: the golden line from the pivot to the eye shortens, and the HUD reports the arm length versus the desired one. The wheel changes the desired length.

## New words

| Word | Meaning |
| --- | --- |
| spring arm | boom that shortens against obstacles |
| boom | distance from the pivot to the camera |
| pivot | the point the camera looks at and the ray starts from |
| margin | gap kept between camera and wall |
| near plane | closest visible distance of the camera |
| sphere cast | swept sphere instead of a thin ray |
| whisker | extra offset ray around the main one |
| camera lag | smoothing that trails the target |
| asymmetric smoothing | different rates in and out |
| camera fade | hiding the player when close |

## The code

```
src/
  main.c      <- entry point
  game.c      <- room, player and boom
  game.h
  arm.c       <- target, smoothing and eye position
  arm.h
  collide3d.c <- ray-box, reused from 0x48
  collide3d.h
  camera3d.c  <- yaw/pitch eye, reused from 0x1D
  camera3d.h
tests/
  arm_test.c  <- init, target, smoothing rates, eye position
```

`collide3d.c/.h` and `camera3d.c/.h` are identical to Lessons `0x48` and `0x1D` and are not repeated here.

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
// src/arm.h
#ifndef ARM_H
#define ARM_H

#include "raylib.h"

// Smoothing rate when extending, per second.
#define ARM_OUT 6.0f

/**
 * @brief A camera boom that shortens against walls
 */
typedef struct {
  float desired; // Wanted length in world units.
  float length;  // Current length.
  float min;     // Shortest length the player may ask for.
  float margin;  // Gap kept from walls.
} arm_t;

/**
 * @brief Start the arm fully extended
 *
 * @param a arm
 * @param desired wanted length
 * @param min closest allowed length
 * @param margin gap kept from walls
 * @return none
 */
void arm_init(arm_t *a, float desired, float min, float margin);

/**
 * @brief Length the arm wants this frame
 *
 * @param a arm
 * @param hit distance to the wall, negative when nothing was hit
 * @return hit minus the margin, from 0 to the desired length
 */
float arm_target(const arm_t *a, float hit);

/**
 * @brief Shorten at once or ease the length toward the target
 *
 * Pulls in at once, so the eye is never behind the wall, and extends slowly.
 *
 * @param a arm
 * @param hit distance to the wall, negative when nothing was hit
 * @param dt seconds since the last frame
 * @return none
 */
void arm_update(arm_t *a, float hit, float dt);

/**
 * @brief Camera position at the end of the arm
 *
 * @param target pivot point
 * @param dir unit direction from the pivot to the camera
 * @param a arm
 * @return eye position
 */
Vector3 arm_eye(Vector3 target, Vector3 dir, const arm_t *a);

#endif // ARM_H
```

```c
// src/arm.c
#include "arm.h"
#include "raymath.h"
#include <math.h>

void arm_init(arm_t *a, float desired, float min, float margin) {
  a->desired = fmaxf(desired, min);
  a->min = min;
  a->margin = margin;
  a->length = a->desired;
}

float arm_target(const arm_t *a, float hit) {
  float want = hit < 0.0f ? a->desired : hit - a->margin;
  return Clamp(want, 0.0f, a->desired);
}

void arm_update(arm_t *a, float hit, float dt) {
  float target = arm_target(a, hit);
  float t = 1.0f - expf(-ARM_OUT * (dt > 0.0f ? dt : 0.0f));
  if (target < a->length)
    a->length = target;
  else
    a->length += (target - a->length) * t;
}

Vector3 arm_eye(Vector3 target, Vector3 dir, const arm_t *a) {
  return Vector3Add(target, Vector3Scale(dir, a->length));
}
```

```c
// src/game.c
#include "game.h"
#include "arm.h"
#include "camera3d.h"
#include "collide3d.h"
#include "raylib.h"
#include "raymath.h"

// Player speed and camera turn speed.
#define SPEED 6.0f
#define TURN 1.8f
// Field of view in degrees.
#define FOVY 60.0f

// Walls, pillar and floor of the room.
static const box_t WALLS[] = {
    {{-10, 0, -10}, {-9.5f, 4, 10}}, {{9.5f, 0, -10}, {10, 4, 10}},
    {{-10, 0, -10}, {10, 4, -9.5f}}, {{-10, 0, 9.5f}, {10, 4, 10}},
    {{-2, 0, -2}, {2, 4, 2}},        {{-10, -1, -10}, {10, -0.02f, 10}},
};
// Number of boxes.
#define WALL_COUNT (int)(sizeof(WALLS) / sizeof(WALLS[0]))

// Player center.
static Vector3 player;
// Camera orientation.
static cam_t cam;
// Boom.
static arm_t arm;
// Current eye position.
static Vector3 eye;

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
 * @brief Move the player on the floor
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  float dx = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  float dz = (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W));
  player.x = Clamp(player.x + dx * SPEED * dt, -8.5f, 8.5f);
  player.z = Clamp(player.z + dz * SPEED * dt, -8.5f, 8.5f);
}

/**
 * @brief Turn the camera and change the boom length
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_keys(float dt) {
  float turn = TURN * dt;
  cam_turn(&cam, axis(KEY_RIGHT, KEY_LEFT) * turn,
           axis(KEY_UP, KEY_DOWN) * turn);
  arm.desired = Clamp(arm.desired + GetMouseWheelMove(), arm.min, 10.0f);
}

/**
 * @brief Nearest wall along a ray
 *
 * @param origin ray origin
 * @param dir unit direction
 * @return distance, or -1 when nothing was hit
 */
static float nearest_hit(Vector3 origin, Vector3 dir) {
  float best = -1.0f, t;
  for (int i = 0; i < WALL_COUNT; ++i)
    if (ray_box(origin, dir, WALLS[i], &t) && (best < 0.0f || t < best))
      best = t;
  return best;
}

/**
 * @brief Cast the boom and place the eye
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_camera(float dt) {
  Vector3 pivot = Vector3Add(player, (Vector3){0, 1.2f, 0});
  Vector3 dir = Vector3Negate(cam_forward(&cam));
  float hit = nearest_hit(pivot, dir);
  arm_update(&arm, hit, dt);
  eye = arm_eye(pivot, dir, &arm);
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_player(dt);
  update_keys(dt);
  update_camera(dt);
}

/**
 * @brief Draw the walls and pillars
 *
 * @param none
 * @return none
 */
static void draw_walls(void) {
  for (int i = 0; i < WALL_COUNT; ++i) {
    Vector3 c = Vector3Scale(Vector3Add(WALLS[i].min, WALLS[i].max), 0.5f);
    Vector3 s = Vector3Subtract(WALLS[i].max, WALLS[i].min);
    DrawCubeV(c, s, LIGHTGRAY);
    DrawCubeWiresV(c, s, DARKGRAY);
  }
}

/**
 * @brief Draw the world contents
 *
 * @param pivot camera target
 * @return none
 */
static void draw_contents(Vector3 pivot) {
  DrawGrid(20, 1.0f);
  draw_walls();
  if (arm.length >= arm.min)
    DrawCubeV(player, (Vector3){1, 2, 1}, MAROON);
  DrawLine3D(pivot, eye, GOLD);
}

/**
 * @brief Draw the 3D world and the boom line
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  Vector3 pivot = Vector3Add(player, (Vector3){0, 1.2f, 0});
  Camera3D view = {eye, pivot, {0, 1, 0}, FOVY, CAMERA_PERSPECTIVE};
  BeginMode3D(view);
  draw_contents(pivot);
  EndMode3D();
}

/**
 * @brief Draw the boom state and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("arm %.2f of %.2f   %s", arm.length, arm.desired,
                      arm.length < arm.desired - 0.05f ? "pulled in" : "free"),
           10, 10, 16, DARKGRAY);
  DrawText("WASD move  arrows look  wheel: boom  Esc quit", 10, 30, 16, GRAY);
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
 * @brief Set up the player, camera, boom and frame cap
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  arm_init(&arm, 6.0f, 1.0f, 0.4f);
  cam = (cam_t){{0, 2, 10}, 0.0f, 0.0f};
  player = (Vector3){0, 1, 6};
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x51: Camera Collision");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x51-camera-collision
make run
```

Walk to the back wall and turn around: the golden boom line shortens as the camera would enter the wall, then extends again as you move away.

## Line by line

### `arm_t`

The wanted length, the current one, the minimum, and the wall margin. Length is the only state that changes per frame.

### `arm_init`

Defaults and the arm starts extended - with no wall in the way that is where it belongs.

### `arm_target`

No hit means the full desired length; a hit means stop a margin short. A hit of 0.5 with a margin of 0.4 gives 0.1. A hit of 0.2 gives 0, because a negative length would put the eye in front of the face.

### `arm_update`

The target first. Shorter than now: take it. Longer: exponential smoothing. `dt > 0` guard as usual.

### `arm_eye`

Pivot plus unit direction times length - the camera position.

### `update_player`

WASD on the floor plane, clamped inside the room. The player does not collide with the pillar in this demo; the camera does.

### `update_keys`

Arrows turn the camera; the wheel changes the desired boom, clamped.

### `nearest_hit`

Every wall box with the slab ray test from `0x48`, keeping the smallest positive `t`. `-1` when none hit.

### `update_camera`

Pivot at head height, direction opposite the camera forward (behind the player), hit distance, arm update, eye. The order matters: the arm uses this frame's hit.

### `draw_walls`

Each box as a filled cube plus wireframe, computed from its corners.

### `draw_contents`

The grid, the boxes, the player cube unless the arm is shorter than `min`, and the boom line. The floor box ends 0.02 below the grid, so the two do not flicker. It is in the wall list because the camera must not sink below the floor when you look up.

### `draw_world`

Constructs the `Camera3D` from the eye and pivot, draws the grid, walls, the player cube and the boom line - the line makes the spring arm visible.

### `draw_hud`

The current versus desired length and whether the arm is pulled in.

## Under the hood

- **Near-plane clipping.** The camera can be outside a wall while its near plane still intersects it - the margin exists for exactly that. A sphere cast accounts for the near plane's extent better than a ray.
- **Whiskers.** Several rays offset around the boom catch corners and thin geometry the center ray misses.
- **Occlusion vs collision.** Camera collision keeps the camera in free space; occlusion handles the player being hidden behind a wall, usually by fading them.
- **Player fade.** When `length` approaches a small value, lower the player's alpha so the camera can get close without showing the inside of the model.
- **Camera lag.** Smoothing the *look target* as well as the boom gives a trailing feel; too much feels floaty.
- **Rail and cinematic cameras** follow splines instead of a boom, with the same collision problem solved by pre-authored paths.
- **Screen shake and FOV kick** are offsets applied after the boom is resolved.
- **Sphere casting** is a swept sphere against boxes, a natural extension of `0x48`.

## Testing

`make test` runs `tests/arm_test.c` against the real `arm.c`:

- a new arm is fully extended
- the target is the desired length with no hit, the hit minus margin otherwise, never below 0
- pulling in reaches the target in a single frame, even with `dt = 0`
- extending closes about 45% of the gap in a tenth of a second
- the eye sits at pivot plus direction times length

The pull-in test is the important one: it fails as soon as somebody smooths that direction.

## Common mistakes

- **No margin.** The camera clips into the wall by the near plane.
- **Symmetric smoothing.** The camera lags into the wall when pulling in.
- **Ray from the wrong pivot.** The boom starts at the floor and hits everything.
- **Rays that ignore the direction.** The hit behind the player is used.
- **A minimum length that beats the wall.** The camera ends up inside the wall. Hide the player instead.
- **Not clamping the desired length.**
- **Forgetting the near plane.** A thin ray is not enough in corners.

## Checkpoint

Before moving on, check that you can say yes to each line:

- With your back to a wall the HUD says `pulled in`, and you never see the outside of the room.
- Close to a wall the player cube disappears instead of filling the screen.
- Look up: the camera stops above the floor.
- You can compute the target for a wall 3 units behind you: `3 - 0.4 = 2.6`.

## Exercises

1. Replace the ray with several offset whisker rays.
2. Fade the player as the arm shortens.
3. Add a shoulder offset so the camera does not sit centered behind the head.
4. Smooth the pivot position as well.
5. Add camera shake on demand.
6. Add a sphere cast using `collide3d` plus a radius.
7. Smooth the pull-in with a rate of 24 and count the frames the eye spends behind the wall.
8. Add a first-person mode toggled at `min` length.

## Answers

1. Cast four more rays, shifted 0.3 left, right, up and down, and use the shortest hit.
2. Alpha is `Clamp((length - 0.5) / 1.5, 0, 1)`. Draw the cube last, with depth writes off, as in `0x45`.
3. Add `cam_right(&cam) * 0.6` to the pivot, and check that the shifted pivot is not inside a wall.
4. Ease the pivot toward the head with the same `1 - e^(-rate * dt)` step. Keep the ray starting at the real head.
5. Add the offset of `0x56` after `arm_eye`, and keep it smaller than the margin so it cannot cross the wall.
6. Grow every wall by the camera radius before `ray_box`, the same idea as `box_sweep` in `0x48`.
7. From length 6 toward 1.6 the gap shrinks to 67% per frame, so frames 1 to 5 are behind the wall at 2 and frame 6 is in front of it.
8. Treat `length < min` as first person: place the eye at the pivot and use the camera direction.

## What you learned

- Third-person cameras clip into walls without collision.
- A spring arm casts from the pivot and shortens to the hit minus a margin.
- Pulling in must be instant to avoid clipping; extending is smooth to look calm.
- Exponential smoothing makes the arm frame-rate independent.
- A single ray misses corners, so engines use sphere casts or whiskers.
- Player fading handles the too-close case.

## Next

[Lesson 0x52 - Render Scale](chapter-0x52-render-scale.md): dynamic resolution, from crisp pixel art to performance scaling.
