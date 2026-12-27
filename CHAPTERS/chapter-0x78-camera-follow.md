# Lesson 0x78 - Camera Follow

> **Before you start:** [Lesson 0x77 - Palette Limits](chapter-0x77-palette-limits.md)
>
> **Goal:** a camera that tracks a target without nailing itself to it. A dead zone lets the target move before the camera does, look-ahead biases the view toward motion, smoothing eases the motion and clamping keeps the view inside the world. The follow logic is tested; the demo walks a player around a world larger than the window.
>
> **Files:** [`lessons/0x78-camera-follow/`](../lessons/0x78-camera-follow/)

Controls: `WASD` move, `Esc` exits.

By the end you will be able to explain dead zones, look-ahead, exponential smoothing and world clamping, and how they compose into a comfortable camera.

## What you need

- Lesson `0x77` finished
- `clang-format` for the format check

## Why not center on the player

The simplest camera is `camera = player`. It is also unpleasant:

- Every tiny movement scrolls the whole world - nauseating and jittery.
- The player is always exactly centered, so you see as much behind as ahead, even when running forward.
- At map edges you see outside the world.

A follow camera fixes all three: a dead zone for tolerance, look-ahead for intent, clamping for bounds, smoothing for feel.

```
+--------------------------+
|        screen            |
|      +-----------+       |
|      | dead zone |       |
|      |    *      | <- target can wander here
|      +-----------+
+--------------------------+
```

## The dead zone

The camera has a box around its center. The target can move freely inside the box without moving the camera. Only when it leaves does the camera react.

```c
Rectangle box = {c->pos.x - c->dead.x / 2, c->pos.y - c->dead.y / 2,
                 c->dead.x, c->dead.y};
return Vector2Subtract(target, clamp_point(target, box));
```

This is the **excess**. `clamp_point` gives the nearest point inside the box. If the target is inside, the difference is zero. If it is 30 units past the right edge, the excess is 30 to the right.

For a target that stands still, the goal is `pos + excess`: the smallest move that puts the target back on the edge of the box.

## Look-ahead

```c
static Vector2 look_ahead(Vector2 velocity, float ahead) {
  float len = Vector2Length(velocity);
  if (len < 0.0001f)
    return (Vector2){0};
  return Vector2Scale(velocity, ahead / len);
}
```

Normalizing the velocity makes the offset depend on direction, not speed - a slow walk and a sprint look the same distance ahead. Zero velocity has no direction, so the guard returns zero (otherwise the division would be by zero).

The two ideas seem to fight. A dead zone wants the camera to hang back, look-ahead wants it in front. The solution is to give each its own time:

1. Inside the box nothing scrolls, moving or not.
2. A moving target that leaves the box switches **leading** on. The goal is now a point `ahead` units in front of the target.
3. When the target stops, leading switches off. The camera rests, or moves back until the target is inside the box again.

```c
if (leads(c, target, velocity))
  return Vector2Add(target, look_ahead(velocity, c->ahead));
return Vector2Add(c->pos, excess(c, target));
```

The state is one `bool` in `follow_t`.

## Smoothing

```c
float t = 1.0f - expf(-c->smooth * (dt > 0.0f ? dt : 0.0f));
c->pos = Vector2Add(c->pos, Vector2Scale(Vector2Subtract(goal, c->pos), t));
```

The exponential approach from `0x29`: frame-rate independent, never overshoots, and `dt = 0` changes nothing. The camera glides to the goal instead of snapping.

Gliding has a price: the camera is always a little late. Behind a goal that moves at speed v it stays about `v / smooth` units back. The player runs 400 units per second and `smooth` is 4, so the lag is about 100. With `ahead` at 180, the camera ends up about 80 units in front of the player. An `ahead` below 100 would leave it behind, however good the idea sounds. This is a run of the real code, with the player running right from the middle of the box:

```
frame  15: player  100.0  camera    0.0  camera ahead by -100.0
frame  17: player  113.3  camera   18.9  camera ahead by  -94.4
frame  30: player  200.0  camera  208.6  camera ahead by    8.6
frame  60: player  400.0  camera  473.2  camera ahead by   73.2
frame 180: player 1200.0  camera 1283.3  camera ahead by   83.3
```

## Clamping

```c
Vector2 follow_clamp(Vector2 pos, Vector2 half, Rectangle world);
```

Keeps the view rectangle `[pos - half, pos + half]` inside the world: `pos` between `half` and `world - half`. When the world is smaller than the view on an axis, there is no valid range - the function centers instead of producing an inverted clamp (`min > max`), the degenerate case handled explicitly.

## The demo

A 1600x1200 world drawn as a scrolling grid with four landmarks, a player moved by WASD, and the camera following with a 220x140 dead zone and 180 units of look-ahead. The dark rectangle on screen is the dead zone. Start in the middle and the player can move without the world scrolling. Past the edge the camera overtakes, and the player runs in the rear part of the screen with a free view ahead.

## New words

| Word | Meaning |
| --- | --- |
| follow camera | tracks a target |
| dead zone | box the target may move within freely |
| look-ahead | offset toward the direction of motion |
| smoothing | exponential easing toward the goal |
| clamping | keeping the view inside the world |
| half size | half the viewport, for bounds |
| excess | how far the target is outside the dead zone |
| jitter | the visible shaking of a rigid camera |

## The code

```
src/
  main.c      <- entry point
  game.c      <- world, player and camera
  game.h
  follow.c    <- goal, update and clamp
  follow.h
tests/
  follow_test.c <- init, inside, outside, ahead, update, clamp, run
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
// src/follow.h
#ifndef FOLLOW_H
#define FOLLOW_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief A camera that follows a target with a dead zone and look-ahead
 */
typedef struct {
  Vector2 pos;  // Camera center in world units.
  Vector2 dead; // Dead zone size in world units.
  float ahead;  // Look-ahead distance.
  float smooth; // Follow rate per second.
  bool leading; // Running ahead of a moving target.
} follow_t;

/**
 * @brief Start the camera
 *
 * @param c camera
 * @param start initial center
 * @param dead dead zone size
 * @param ahead look-ahead distance
 * @param smooth follow rate per second
 * @return none
 */
void follow_init(follow_t *c, Vector2 start, Vector2 dead, float ahead,
                 float smooth);

/**
 * @brief Where the camera should move this frame
 *
 * A target resting or moving inside the dead zone leaves the camera alone.
 * Once a moving target leaves the zone the goal is ahead of it, until it stops.
 *
 * @param c camera
 * @param target point to follow
 * @param velocity target velocity, for look-ahead
 * @return new camera center
 */
Vector2 follow_goal(const follow_t *c, Vector2 target, Vector2 velocity);

/**
 * @brief Smooth the camera toward the goal
 *
 * @param c camera
 * @param target point to follow
 * @param velocity target velocity
 * @param dt seconds since the last frame
 * @return none
 */
void follow_update(follow_t *c, Vector2 target, Vector2 velocity, float dt);

/**
 * @brief Keep a camera of a given half size inside a world
 *
 * @param pos camera center
 * @param half half the view size
 * @param world world rectangle
 * @return clamped center, centered when the world is smaller than the view
 */
Vector2 follow_clamp(Vector2 pos, Vector2 half, Rectangle world);

#endif // FOLLOW_H
```

```c
// src/follow.c
#include "follow.h"
#include "raymath.h"
#include <math.h>

void follow_init(follow_t *c, Vector2 start, Vector2 dead, float ahead,
                 float smooth) {
  c->pos = start;
  c->dead = dead;
  c->ahead = ahead;
  c->smooth = smooth;
  c->leading = false;
}

/**
 * @brief Look-ahead offset from a velocity
 *
 * @param velocity target velocity
 * @param ahead distance
 * @return offset, zero when velocity is zero
 */
static Vector2 look_ahead(Vector2 velocity, float ahead) {
  float len = Vector2Length(velocity);
  if (len < 0.0001f)
    return (Vector2){0};
  return Vector2Scale(velocity, ahead / len);
}

/**
 * @brief Clamp a point into a rectangle
 *
 * @param p point
 * @param box rectangle
 * @return closest point inside
 */
static Vector2 clamp_point(Vector2 p, Rectangle box) {
  return (Vector2){Clamp(p.x, box.x, box.x + box.width),
                   Clamp(p.y, box.y, box.y + box.height)};
}

/**
 * @brief How far a target is outside the dead zone
 *
 * @param c camera
 * @param target target position
 * @return offset, zero inside the box
 */
static Vector2 excess(const follow_t *c, Vector2 target) {
  Rectangle box = {c->pos.x - c->dead.x / 2, c->pos.y - c->dead.y / 2,
                   c->dead.x, c->dead.y};
  return Vector2Subtract(target, clamp_point(target, box));
}

/**
 * @brief Whether the camera runs ahead: from leaving the box until the target
 * stops
 *
 * @param c camera
 * @param target target position
 * @param velocity target velocity
 * @return true while leading
 */
static bool leads(const follow_t *c, Vector2 target, Vector2 velocity) {
  bool moving = Vector2Length(velocity) > 0.0001f;
  return moving && (c->leading || Vector2Length(excess(c, target)) > 0.0f);
}

Vector2 follow_goal(const follow_t *c, Vector2 target, Vector2 velocity) {
  if (leads(c, target, velocity))
    return Vector2Add(target, look_ahead(velocity, c->ahead));
  return Vector2Add(c->pos, excess(c, target));
}

void follow_update(follow_t *c, Vector2 target, Vector2 velocity, float dt) {
  Vector2 goal = follow_goal(c, target, velocity);
  c->leading = leads(c, target, velocity);
  float t = 1.0f - expf(-c->smooth * (dt > 0.0f ? dt : 0.0f));
  c->pos = Vector2Add(c->pos, Vector2Scale(Vector2Subtract(goal, c->pos), t));
}

Vector2 follow_clamp(Vector2 pos, Vector2 half, Rectangle world) {
  float minx = world.x + half.x, maxx = world.x + world.width - half.x;
  float miny = world.y + half.y, maxy = world.y + world.height - half.y;
  return (Vector2){
      minx > maxx ? world.x + world.width / 2 : Clamp(pos.x, minx, maxx),
      miny > maxy ? world.y + world.height / 2 : Clamp(pos.y, miny, maxy)};
}
```

```c
// src/game.c
#include "game.h"
#include "follow.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// The world is larger than the window.
static const Rectangle WORLD = {0, 0, 1600, 1200};
// Player speed in world units per second.
#define SPEED 400.0f
// Dead zone, look-ahead and smoothing.
static const Vector2 DEAD = {220, 140};
#define AHEAD 180.0f
#define SMOOTH 4.0f

// Player position and velocity.
static Vector2 player = {800, 600};
static Vector2 vel;
// Camera.
static follow_t cam;
// Landmarks in the world.
static const Vector2 MARKS[] = {
    {200, 200}, {1200, 300}, {700, 900}, {1400, 1000}};

/**
 * @brief World point to screen pixels
 *
 * @param p world point
 * @return screen point
 */
static Vector2 world_to_screen(Vector2 p) {
  return (Vector2){p.x - cam.pos.x + SCREEN_W / 2.0f,
                   p.y - cam.pos.y + SCREEN_H / 2.0f};
}

/**
 * @brief Move the player with WASD and clamp it to the world
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  float dx = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  float dy = (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W));
  vel = Vector2Scale(Vector2Normalize((Vector2){dx, dy}), SPEED);
  player = Vector2Add(player, Vector2Scale(vel, dt));
  player.x = Clamp(player.x, 0, WORLD.width);
  player.y = Clamp(player.y, 0, WORLD.height);
}

/**
 * @brief Advance the player and the camera
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_player(dt);
  follow_update(&cam, player, vel, dt);
  cam.pos =
      follow_clamp(cam.pos, (Vector2){SCREEN_W / 2.0f, SCREEN_H / 2.0f}, WORLD);
}

/**
 * @brief Draw a scrolling grid
 *
 * @param none
 * @return none
 */
static void draw_grid(void) {
  float x0 = fmodf(SCREEN_W / 2.0f - cam.pos.x, 100.0f);
  float y0 = fmodf(SCREEN_H / 2.0f - cam.pos.y, 100.0f);
  for (float x = x0; x < SCREEN_W; x += 100.0f)
    DrawLine((int)x, 0, (int)x, SCREEN_H, LIGHTGRAY);
  for (float y = y0; y < SCREEN_H; y += 100.0f)
    DrawLine(0, (int)y, SCREEN_W, (int)y, LIGHTGRAY);
}

/**
 * @brief Draw the world landmarks
 *
 * @param none
 * @return none
 */
static void draw_marks(void) {
  for (int i = 0; i < 4; ++i)
    DrawCircleV(world_to_screen(MARKS[i]), 10.0f, ORANGE);
}

/**
 * @brief Draw the dead zone
 *
 * @param none
 * @return none
 */
static void draw_dead(void) {
  DrawRectangleLines((int)(SCREEN_W / 2.0f - DEAD.x / 2),
                     (int)(SCREEN_H / 2.0f - DEAD.y / 2), (int)DEAD.x,
                     (int)DEAD.y, DARKGRAY);
}

/**
 * @brief Draw the world
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  draw_grid();
  draw_marks();
  draw_dead();
}

/**
 * @brief Draw the player
 *
 * @param none
 * @return none
 */
static void draw_player(void) {
  Vector2 p = world_to_screen(player);
  DrawRectangle((int)p.x - 8, (int)p.y - 8, 16, 16, MAROON);
}

/**
 * @brief Draw the positions
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("camera %.0f,%.0f  player %.0f,%.0f", cam.pos.x,
                      cam.pos.y, player.x, player.y),
           10, 10, 16, DARKGRAY);
  DrawText("WASD move  Esc quit", 10, 30, 16, GRAY);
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
  draw_player();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x78: Camera Follow");
  follow_init(&cam, player, DEAD, AHEAD, SMOOTH);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x78-camera-follow
make run
```

Move with short taps of WASD: inside the gray box nothing scrolls. Keep running past an edge and the world follows, leading in your direction and stopping at the map borders.

## Line by line

### `follow_t`

Camera center, dead zone size, look-ahead distance and smoothing rate describe the feel. `leading` remembers whether the camera is running ahead.

### `follow_init`

All parameters plus a start position.

### `look_ahead`

Normalized velocity times the distance, zero for near-zero speed (which also guards the division).

### `clamp_point`

The nearest point inside a rectangle.

### `excess` and `leads`

`excess` is how far the target is outside the box. `leads` is true for a moving target that is outside, and stays true while it keeps moving.

### `follow_goal`

A point in front of the target while leading, otherwise `pos` plus the excess.

### `follow_update`

The goal, then an exponential step toward it. `dt = 0` gives `t = 0` and no change; a large `dt` approaches the goal without overshoot.

### `follow_clamp`

The view half size inside the world; if the world is smaller than the view, center. The inverted-range guard is the same idea as `0x5D`'s clamp.

### `update_player`

WASD to a direction, `Vector2Normalize`, times the speed, integrate, clamp to the world rectangle. Without normalizing, two keys at once give the direction (1, 1), which is 1.41 long, and the diagonal run would be 41% faster.

### `update`

Player, camera follow, then clamp - the camera's order matters: smooth first, then keep it in bounds.

### `world_to_screen`

`world - camera + screen center`, the transform the whole demo draws through.

### `draw_grid`

The grid starting at the fractional offset `fmod(center - cam.pos, spacing)`, so lines scroll smoothly.

### `draw_marks`, `draw_dead`, `draw_player`, `draw_hud`

Landmarks, the dead zone box, the player, and the coordinates.

## Under the hood

- **Dead zone size** is a feel knob: bigger means lazier, smaller means tighter. Platformers use a bias (more room below), or velocity-dependent zones.
- **Look-ahead** can be smoothed itself, or scaled by speed, to avoid snapping when direction changes.
- **Camera lag** trades responsiveness for smoothness - the exponential rate is the dial.
- **Multiple targets** average positions (weighted) before the follow step.
- **Clamping order** matters: clamp after smoothing, or the camera can drift outside at edges.
- **Pixel snapping** (`0x72`) applies after all camera math for crisp pixel art.
- **Screen shake** (`0x56`) and camera transitions (`0x57`) layer on top as offsets and blends.
- **Spring cameras** model the camera as a damped spring instead of an exponential; they can overshoot, which some genres like.

## Testing

`make test` runs `tests/follow_test.c` against the real `follow.c`:

- init stores its fields
- a target inside the dead zone does not move the camera
- a resting target outside moves it by the excess only
- look-ahead offsets toward the velocity, and zero velocity offsets nothing
- an update approaches without jumping, and `dt = 0` does nothing
- clamping keeps the view inside and centers a world smaller than the view
- a running target scrolls nothing inside the box, and after two seconds the camera is more than 50 units ahead of it
- after a stop the camera rests with the target inside the box

The excess test is the one that distinguishes a dead zone from centering.

## Common mistakes

- **Centering on the target** instead of dragging by the excess.
- **A look-ahead smaller than the lag.** The camera never gets in front.
- **Forgetting to normalize** the velocity for look-ahead.
- **Dividing by zero** at rest.
- **Clamping before smoothing.** The camera can still leave the world.
- **An inverted clamp** when the world is smaller than the view - center instead.
- **A dead zone bigger than the screen.** The camera never moves.
- **Smoothing with a per-frame lerp.** Frame-rate dependent (`0x29`).
- **Not drawing through the camera transform** in the demo.

## Checkpoint

Before moving on, check that you can say yes to each line:

- A short tap of `D` moves the player and not the grid.
- During a long run to the right the player is left of the middle of the screen.
- Running diagonally is not faster than running straight.
- At the border of the world the camera stops and the player walks on to the edge.
- `make test` passes.

## Exercises

1. Add a vertical dead-zone bias so the player sits lower on screen.
2. Smooth the look-ahead separately.
3. Follow the midpoint of two players.
4. Add a zoom that changes with speed.
5. Snap the camera to whole pixels and compare.
6. Add screen shake on a key.
7. Add camera bounds per level from a map (`0x61`).
8. Blend between two camera modes (`0x57`).

## Answers

1. Move the box down: subtract a bias from `target.y` before both steps.
2. Keep an `offset` in `follow_t` that approaches `look_ahead(...)` with its own rate, and add this offset to the target.
3. Use `Vector2Lerp(a, b, 0.5f)` as the target and the average of both velocities.
4. Let the zoom approach `1.0f - 0.2f * speed / SPEED` with the same exponential step, and divide the half view size by it in `follow_clamp`.
5. Round `cam.pos` with `floorf(x + 0.5f)` when drawing only. Rounding the stored position would swallow small steps.
6. Add the offset of `0x56` when drawing, after `follow_clamp`.
7. Use the map's width and height times the tile size as the world rectangle.
8. Keep both positions and draw `Vector2Lerp(a, b, k)` while `k` runs from 0 to 1.

## What you learned

- A follow camera tracks a target with tolerance instead of nailing it to the center.
- The dead zone is a box; a resting target outside it pulls the camera by the excess, a running one switches look-ahead on.
- Look-ahead biases the view toward motion using the normalized velocity.
- Exponential smoothing gives frame-rate-independent easing.
- Clamping keeps the view in the world, with a degenerate case for small worlds.
- Order matters: move the player, follow, then clamp.

## Next

[Lesson 0x79 - Input Buffer](chapter-0x79-input-buffer.md): storing recent inputs so a press during an animation is not lost.
