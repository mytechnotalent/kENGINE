# Lesson 0x6B - Lifts and Stairs

> **Before you start:** [Lesson 0x6A - Doors as Sectors](chapter-0x6A-doors-as-sectors.md)
>
> **Goal:** move floors. A lift is a moving floor that **carries** whatever stands on it by reporting its height delta each frame; stairs are a sequence of floor heights. The lift's delta is tested, and the demo rides a lift and climbs a staircase.
>
> **Files:** [`lessons/0x6B-lifts-and-stairs/`](../lessons/0x6B-lifts-and-stairs/)

Controls: `A`/`D` move, `Space` calls the lift, `Esc` exits.

By the end you will be able to explain why platforms carry riders by delta, how a lift wraps a mover, how stairs are a height function, and what the standing test has to get right.

## What you need

- Lessons `0x68` (heights) and `0x6A` (door sectors) finished
- `clang-format` for the format check

## Moving floors

`0x6A` moved ceilings; this lesson moves floors:

- a **lift** raises a floor and the player rides up,
- **stairs** are a floor height that changes with position.

The lift is the interesting part because of **carrying**: if the floor under you rises by 2 units, you rise by 2 units too. The platform does not teleport you to its height - it *moves you with it*.

```c
typedef struct {
  mover_t mover; // The floor height.
} lift_t;
```

The mover from `0x5A` handles the open-wait-close cycle; the lift adds the delta report:

```c
bool lift_update(lift_t *l, float dt, float *delta) {
  float before = l->mover.height;
  mover_update(&l->mover, dt);
  *delta = l->mover.height - before;
  return *delta != 0.0f;
}
```

The caller adds `delta` to anything standing on the platform:

```c
if (riding)
  feet += delta;
```

A worked example: the lift moves at 2 units per second and a frame lasts 0.05 seconds. The platform goes from 1.0 to 1.1, so `delta` is 0.1. A rider with feet at 1.0 ends at 1.1, still touching.

Two properties matter:

- **Delta, not height.** Adding the delta preserves the rider's relative position - you could stand on a crate on the lift. Snapping to the platform height would teleport you onto it.
- **Per frame.** The delta comes from `mover_update(dt)`, so the carry is frame-rate independent: the rider moves by however much the lift moved that frame.

Summed over the ride, the deltas equal the total height change - the test asserts exactly that.

## Standing test

Whether you ride is a gameplay question, decided each frame:

```c
bool riding = over_lift(px) && lift_supports(&lift, feet);
```

Two things must be true: the player is above the platform, and the feet touch it. `lift_supports` allows a difference of 0.05 units. Ask **before** the lift moves, because afterwards the platform has already left the feet. A real game would also check that the ceiling has room (`0x68`). Walking off mid-ride stops the carry immediately, which is correct: the platform is no longer under you.

## Stairs

Stairs are only a height that grows with position:

```c
static float stair_height(float x) {
  if (x < 300.0f)
    return 0.0f;
  float s = (x - 300.0f) / 60.0f;
  return s >= 3.0f ? 3.0f : floorf(s) + 1.0f;
}
```

Each 60 pixels is one unit higher, capped at 3. The first step begins at x = 300 and is 1 unit high, so 1 is added: at x = 370, `70 / 60` is 1.17, `floorf` makes it 1, and the floor is 2. The player's feet snap to it as they walk - the floor clamp from `0x68` doing the step. A real level uses the sector grid instead of a function, but the idea is identical.

A step limit (`0x5F`) decides which rises are climbable; this demo's steps are all one unit and its limit is 1.1.

## The demo

A side view: a staircase rising from x = 300 to 480, a landing 3 units high, a lift platform at x = 600..700 and a ledge 4 units high behind it. `A`/`D` walk; `Space` calls the lift. The ledge is too high to step onto from the resting platform, so you ride up to it. The HUD shows your feet and the platform height.

## New words

| Word | Meaning |
| --- | --- |
| lift | a moving floor |
| platform | the floor that moves |
| carry | moving a rider by the platform's delta |
| delta | height change this frame |
| standing test | whether the rider is on the platform |
| stairs | a sequence of increasing floor heights |
| height function | floor height as f(position) |
| step limit | maximum climbable rise |

## The code

```
src/
  main.c      <- entry point
  game.c      <- stairs, lift and player
  game.h
  lift.c      <- the moving floor and its delta
  lift.h
  mover.c     <- the moving height, reused from 0x5A
  mover.h
tests/
  lift_test.c <- init, rise and carry, settle, rider, standing
```

`mover.c/.h` are identical to Lesson `0x5A` and are not repeated here.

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
// src/lift.h
#ifndef LIFT_H
#define LIFT_H

#include "mover.h"
#include <stdbool.h>

/**
 * @brief A moving floor
 */
typedef struct {
  mover_t mover; // The floor height.
} lift_t;

/**
 * @brief Start at the low stop
 *
 * @param l lift
 * @param low bottom height
 * @param high top height
 * @return none
 */
void lift_init(lift_t *l, float low, float high);

/**
 * @brief Ask the lift to move
 *
 * @param l lift
 * @return none
 */
void lift_trigger(lift_t *l);

/**
 * @brief Advance the lift and report how far it moved
 *
 * @param l lift
 * @param dt seconds since the last frame
 * @param delta receives the height change this frame
 * @return true when the height changed
 */
bool lift_update(lift_t *l, float dt, float *delta);

/**
 * @brief Current floor height
 *
 * @param l lift
 * @return height
 */
float lift_height(const lift_t *l);

/**
 * @brief Whether feet at a height are standing on the platform
 *
 * @param l lift
 * @param feet height of the feet
 * @return true when they touch
 */
bool lift_supports(const lift_t *l, float feet);

#endif // LIFT_H
```

```c
// src/lift.c
#include "lift.h"
#include <math.h>

// How far feet may be from the platform and still stand on it.
#define TOUCH 0.05f

void lift_init(lift_t *l, float low, float high) {
  mover_init(&l->mover, low, high, 2.0f, 1.0f);
}

void lift_trigger(lift_t *l) { mover_trigger(&l->mover); }

bool lift_update(lift_t *l, float dt, float *delta) {
  float before = l->mover.height;
  mover_update(&l->mover, dt);
  *delta = l->mover.height - before;
  return *delta != 0.0f;
}

float lift_height(const lift_t *l) { return l->mover.height; }

bool lift_supports(const lift_t *l, float feet) {
  return fabsf(feet - l->mover.height) < TOUCH;
}
```

```c
// src/game.c
#include "game.h"
#include "lift.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Pixels per world unit.
#define SCALE 60.0f
// Ground line.
#define GROUND 400.0f
// Player half width and speed.
#define HALF 10.0f
#define SPEED 220.0f
// Lift area on screen.
#define LIFT_X0 600.0f
#define LIFT_X1 700.0f
// Highest rise the player can step up.
#define STEP 1.1f
// Height of the ledge the lift leads to.
#define LEDGE 4.0f
// Player height.
#define PLAYER_H 1.8f

// The lift.
static lift_t lift;
// Player x and feet height.
static float px = 100.0f;
static float feet;

/**
 * @brief Screen y of a world height
 *
 * @param h height
 * @return pixel row
 */
static float screen_y(float h) { return GROUND - h * SCALE; }

/**
 * @brief Floor height of the ground, the stairs and the landing
 *
 * @param x position, left of the lift
 * @return height
 */
static float stair_height(float x) {
  if (x < 300.0f)
    return 0.0f;
  float s = (x - 300.0f) / 60.0f;
  return s >= 3.0f ? 3.0f : floorf(s) + 1.0f;
}

/**
 * @brief Whether a position is over the platform
 *
 * @param x position
 * @return true inside the lift area
 */
static bool over_lift(float x) { return x > LIFT_X0 && x < LIFT_X1; }

/**
 * @brief Floor height at any position
 *
 * @param x position
 * @return height
 */
static float floor_at(float x) {
  if (over_lift(x))
    return lift_height(&lift);
  return x >= LIFT_X1 ? LEDGE : stair_height(x);
}

/**
 * @brief Go to a position when its floor is not too high to step on
 *
 * @param x new position
 * @param riding true when the platform already moved the feet
 * @return none
 */
static void step_to(float x, bool riding) {
  if (floor_at(x) - feet > STEP)
    return;
  px = x;
  if (!riding || !over_lift(x))
    feet = floor_at(x);
}

/**
 * @brief Move the player horizontally
 *
 * @param dt seconds since the last frame
 * @param riding true when standing on the platform
 * @return none
 */
static void update_player(float dt, bool riding) {
  float d = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  step_to(Clamp(px + d * SPEED * dt, HALF, (float)SCREEN_W - HALF), riding);
}

/**
 * @brief Trigger and advance the lift
 *
 * @param dt seconds since the last frame
 * @return height change of the platform
 */
static float update_lift(float dt) {
  float delta;
  if (IsKeyPressed(KEY_SPACE))
    lift_trigger(&lift);
  lift_update(&lift, dt, &delta);
  return delta;
}

/**
 * @brief Advance one frame: the lift carries the rider, then the player walks
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  bool riding = over_lift(px) && lift_supports(&lift, feet);
  float delta = update_lift(dt);
  if (riding)
    feet += delta;
  update_player(dt, riding);
}

/**
 * @brief Draw the staircase
 *
 * @param none
 * @return none
 */
static void draw_stairs(void) {
  for (int i = 0; i < 3; ++i)
    DrawRectangle(300 + i * 60, (int)screen_y((float)(i + 1)), 60,
                  (int)((float)(i + 1) * SCALE), LIGHTGRAY);
  DrawRectangle(480, (int)screen_y(3.0f), 120, (int)(3.0f * SCALE), LIGHTGRAY);
  DrawRectangle((int)LIFT_X1, (int)screen_y(LEDGE), 100, (int)(LEDGE * SCALE),
                LIGHTGRAY);
}

/**
 * @brief Draw the lift and the player
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  draw_stairs();
  DrawRectangle((int)LIFT_X0, (int)screen_y(lift_height(&lift)), 100, 8,
                DARKBLUE);
  DrawRectangle((int)(px - HALF), (int)screen_y(feet + PLAYER_H),
                (int)(2 * HALF), (int)(PLAYER_H * SCALE), ORANGE);
}

/**
 * @brief Draw the heights and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("feet %.2f  lift %.2f", feet, lift_height(&lift)), 10, 10,
           16, DARKGRAY);
  DrawText("A/D move  Space lift  Esc quit", 10, 30, 16, GRAY);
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
  draw_scene();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x6B: Lifts");
  lift_init(&lift, 0.0f, 4.0f);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x6B-lifts-and-stairs
make run
```

Walk right up the stairs, then drop onto the lift at x = 600 and press `Space`: the platform rises and carries you. Walk right at the top, before it sinks again, to step onto the ledge.

## Line by line

### `lift_t`

One mover - a floor that knows how to open, wait and close.

### `lift_init`

Configures the mover with the stops, speed and wait.

### `lift_trigger`

Delegates to the mover's trigger, keeping its reversal and wait-restart rules.

### `lift_update`

The key function: measure before, update, report the difference. `*delta` is 0 when nothing moved, and the return value says whether it did.

### `lift_height`

The current floor for drawing and standing tests.

### `lift_supports`

True when the feet are within `TOUCH` (0.05) of the platform, above or below. Rounding makes an exact comparison useless here.

### `stair_height`, `over_lift` and `floor_at`

`stair_height` is a floor as a function of x: steps every 60 pixels, capped at the landing. `floor_at` covers the whole screen: the platform between 600 and 700, the ledge behind it, the stairs before it.

### `step_to`

Refuses a move onto a floor more than `STEP` higher than the feet. Otherwise it moves the player and puts the feet on the new floor, except for a rider still on the platform, whose feet the delta has already moved.

### `update_player`

Horizontal movement with clamping, handed to `step_to`.

### `update_lift`

Space triggers, then the lift advances and its delta is returned.

### `update`

The order matters: ask whether the player is riding, move the lift, add the delta to a rider, then walk.

### `draw_stairs`, `draw_scene`, `draw_hud`

The blocks, the landing, the ledge, the platform, the player, and the numbers.

## Under the hood

- **Delta versus absolute.** Carrying by delta preserves the rider's offset (standing on a moving crate), survives jumping, and is what a physics engine does by transferring the platform's velocity. Snapping is simpler but teleports.
- **Standing detection.** Real games test the feet against the platform top within a tolerance and a downward velocity - and re-check every frame so walking off ends the ride.
- **Velocity transfer.** On leaving a moving platform the rider can inherit its velocity (`rider.vz += platform.vz`), which is how jumps off lifts feel right.
- **DOOM's lifts** are sector floors with a special triggered by a switch or walk-over line, moving to a target height - the `0x5A` mover plus the sector.
- **Stairs in DOOM** are sectors with rising floors; a "raise stairs" special raises a sequence one after another. The height function here is the simplified version.
- **Frame-rate independence.** The delta comes from `dt`, so riding works at any FPS; a fixed timestep (`0x0B`) would make it deterministic too.
- **Ceiling clearance.** A lift rising into a low ceiling must stop or crush - `0x68`'s ceiling clamp.

## Testing

`make test` runs `tests/lift_test.c` against the real `lift.c` and `mover.c`:

- a new lift rests at the bottom
- summing the deltas while it rises equals its height change, and it reaches the top
- a settled lift reports zero delta
- a rider who is carried moves by the reported delta
- feet stand on the platform only within the tolerance
- a rider moved only by deltas touches the platform on all 200 frames of a trip up and down

The summed-delta test is the important one: it proves the carry is exact, not approximate.

## Common mistakes

- **Snapping the rider to the platform instead of adding the delta.**
- **Ignoring `dt`.** The lift moves at a frame-dependent speed.
- **A standing test that never turns off.** The rider floats after walking away.
- **Forgetting the ceiling.**
- **Updating the lift in draw.**
- **Using the platform height where the delta is needed** (or the reverse).
- **No step limit on the stairs.**

## Checkpoint

Before moving on, check that you can say yes to each line:

- Your feet read 1.00, 2.00 and 3.00 on the three steps, and the player stands on top of each block.
- `feet` and `lift` in the HUD show the same number during a ride.
- From the resting platform you can walk neither back onto the landing nor onto the ledge.
- `make test` passes.

## Exercises

1. Add jumping on and off the platform.
2. Add velocity inheritance when leaving the lift.
3. Add a ceiling and stop the lift under it.
4. Make a two-stage lift with a wait.
5. Build stairs from sectors with a height function.
6. Draw the lift's texture aligned with `0x69`.
7. Add a lift call button that summons it from the other floor.
8. Record a ride and replay the deltas.

## Answers

1. Give the player a vertical speed. While it is not zero the player is not riding: apply gravity, and land when the feet fall to `floor_at(px)`.
2. Keep `delta / dt` from the last riding frame and add it to the vertical speed at the moment of the jump.
3. Pass the ceiling height to the update. When `feet + PLAYER_H + delta` would exceed it, trigger the mover to go the other way or skip the update.
4. Keep a list of stops. When the mover reaches one, wait, then set `low` and `high` to the next pair.
5. Return the floor of the sector under `x` instead of computing it: `floor_at(x)` becomes a lookup in the map of `0x62`.
6. Use `wall_uvs` for the side of the platform and measure V from the platform's height, so the picture rides along.
7. Put a second trigger on the ledge. It calls `lift_trigger` when the player stands there and the platform is down.
8. Write every `delta` into an array. Starting from the same height, adding them in order gives the same ride; the last test does this without the array.

## What you learned

- A lift is a moving floor; carrying is adding its per-frame height delta.
- Delta preserves the rider's relative position; absolute snapping does not.
- A lift wraps a mover and reports its change, which also drives "did it move".
- Stairs are a floor height function of position, stepped by the floor clamp.
- Standing detection is a per-frame gameplay test.
- Ceiling clearance and velocity transfer are the next layers.

## Next

[Lesson 0x6C - Stairs and Steps](chapter-0x6C-stairs-and-steps.md): turning height differences into a climbable sequence.
