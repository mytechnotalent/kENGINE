# Lesson 0x0B - Fixed Timestep

> **Before you start:** [Lesson 0x0A - Input Mapping](chapter-0x0A-input-mapping.md)
>
> **Goal:** separate simulation from rendering. Simulate in equal slices with an accumulator, render smoothly in between, and keep a slow frame from spiraling out of control.
>
> **Files:** [`lessons/0x0B-fixed-timestep/`](../lessons/0x0B-fixed-timestep/)

Controls: `1` caps at 60 FPS, `2` at 15 FPS, `3` uncaps, `R` resets, `Esc` exits.

By the end you will be able to explain why variable `dt` breaks physics, what an
accumulator is, how a fixed step makes a simulation deterministic, what render
interpolation does, and what the "spiral of death" is.

## What you need

- Lesson `0x0A` finished
- `clang-format` for the format check

## The problem with variable `dt`

In `0x02` we fixed motion by multiplying by the frame time:

```c
pos += velocity * dt;
```

For a square sliding in a straight line that is exact. For a game it is not
enough, because `dt` is different every frame and sometimes huge:

- A bullet moving 600 px/s crosses 10 px in a 60 FPS frame, but 40 px in a
  15 FPS frame. A wall 16 px wide always stops the first bullet, but
  the second can land on the far side of it - the bullet tunnels through.
- A jump that starts on a frame with `dt = 0.05` rises differently than one
  that starts with `dt = 0.016`.
- Dragging the window or hitting a breakpoint stalls the loop. The next `dt`
  can be a second, and everything teleports.
- Two runs of the same game never take the same steps, so they never produce
  exactly the same result. That kills replays, demos and reproducible tests.

Variable `dt` is fine for presentation and simple motion. It is poor for rules.

## The idea: simulate in fixed slices

Decide on a fixed step, say `1/60` second. Keep a bucket of unsimulated time -
the **accumulator**. Every frame:

1. Add the frame's real time to the bucket.
2. While the bucket holds at least one step, run one step and remove it.
3. Draw, using the leftover fraction to smooth between the last two states.

```
real time:        0.0167   0.0167   0.0167   0.0667 (slow frame)
accumulator:      0.0167   0.0167   0.0167   0.0667
steps run:            1        1        1        4
leftover:          0.000    0.000    0.000    ~0.000 (rounding may defer one step)
```

The simulation always advances by exactly `1/60` second per step, no matter how
fast or slow the frames arrive. That is what makes it **deterministic**: the
same inputs in the same order produce the same steps and the same result.

```
   real frame time
        |
        v
  +-----------+     while accumulator >= dt
  |accumulator| ----------------------------> simulate(dt)
  +-----------+     accumulator -= dt         ^
        ^                                    |
        |                                    |
        +------------------------------------+
                 leftover -> alpha for drawing
```

## Render interpolation

The simulation runs in whole steps, but the display runs at its own rate. If
you draw the latest simulated position, motion looks steppy at high refresh
rates. Instead keep the previous and current positions and blend:

```
alpha = accumulator / dt           // 0 .. 1
x_drawn = prev_x + (cur_x - prev_x) * alpha
```

At `alpha = 0` you draw the previous state; at `alpha = 0.5` you draw halfway
from the previous state to the current one. Say the last two positions are 100
and 104: alpha 0 draws 100, alpha 0.5 draws 102, and alpha 0.75 draws 103. The
picture is always up to one step (16.7 ms) in the past, which nobody can see, and
in exchange it moves smoothly - the standard trick in every engine.

## The spiral of death

If simulating one step takes longer than one step of real time, the bucket
grows, demanding more steps next frame, which take even longer, which grows the
bucket... the game freezes while trying to catch up. The defense is a
**maximum number of steps per frame**; any remaining time is dropped.

```
while (accumulator >= dt && steps < max_ticks)
  simulate();
if (accumulator >= dt)
  accumulator = 0;   // still behind: give up on the rest
```

Dropping time makes the game run slightly slow instead of freezing.

## New words

| Word | Meaning |
| --- | --- |
| fixed timestep | simulation always advancing by the same step |
| accumulator | a bucket of time not yet simulated |
| tick | one fixed simulation step |
| catch-up | running several ticks after a slow frame |
| determinism | same inputs, same steps, same result |
| interpolation | drawing between two simulated states |
| alpha | fraction between the previous and current state |
| spiral of death | the runaway catch-up loop |
| max ticks | the per-frame safety limit |

## The code

```
src/
  main.c      <- entry point
  game.c      <- simulation, interpolation and loop
  game.h
  ticker.c    <- the fixed-step accumulator
  ticker.h
  input.c     <- FPS cap keys and reset key
  input.h
  shape.c     <- square and HUD drawing
  shape.h
tests/
  ticker_test.c <- steps, accumulation, clamp, determinism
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
// src/ticker.h
#ifndef TICKER_H
#define TICKER_H

/**
 * @brief Fixed-step accumulator
 */
typedef struct {
  float dt;          // Fixed step in seconds.
  float accumulator; // Time not yet simulated.
  int ticks;         // Steps run since init.
} ticker_t;

/**
 * @brief Set the fixed step and clear the state
 *
 * @param t ticker
 * @param dt step in seconds, clamped above zero
 * @return none
 */
void ticker_init(ticker_t *t, float dt);

/**
 * @brief Add a frame's time and take as many fixed steps as fit
 *
 * @param t ticker
 * @param frame_dt seconds since the last frame
 * @param max_ticks safety limit per frame
 * @return steps to simulate now
 */
int ticker_update(ticker_t *t, float frame_dt, int max_ticks);

/**
 * @brief Fraction of a step left over, for render interpolation
 *
 * @param t ticker
 * @return value in [0, 1)
 */
float ticker_alpha(const ticker_t *t);

#endif // TICKER_H
```

```c
// src/ticker.c
#include "ticker.h"

void ticker_init(ticker_t *t, float dt) {
  t->dt = dt > 0.0f ? dt : 1.0f / 60.0f;
  t->accumulator = 0.0f;
  t->ticks = 0;
}

/**
 * @brief Take up to max_ticks steps out of the accumulator
 *
 * @param t ticker
 * @param max_ticks safety limit
 * @return steps taken
 */
static int run_steps(ticker_t *t, int max_ticks) {
  int steps = 0;
  while (steps < max_ticks && t->accumulator >= t->dt) {
    t->accumulator -= t->dt;
    ++steps;
  }
  return steps;
}

int ticker_update(ticker_t *t, float frame_dt, int max_ticks) {
  t->accumulator += frame_dt;
  int steps = run_steps(t, max_ticks);
  if (max_ticks > 0 && t->accumulator >= t->dt)
    t->accumulator = 0.0f;
  t->ticks += steps;
  return steps;
}

float ticker_alpha(const ticker_t *t) { return t->accumulator / t->dt; }
```

```c
// src/input.h
#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>

/**
 * @brief FPS cap selected this frame
 *
 * @param none
 * @return 60, 15 or 0 (uncapped), or -1 when no key was pressed
 */
int input_fps(void);

/**
 * @brief Whether the reset key was pressed this frame
 *
 * @param none
 * @return true on R
 */
bool input_reset(void);

#endif // INPUT_H
```

```c
// src/input.c
#include "input.h"
#include "raylib.h"

int input_fps(void) {
  static const int keys[] = {KEY_ONE, KEY_TWO, KEY_THREE};
  static const int caps[] = {60, 15, 0};
  for (int i = 0; i < 3; ++i)
    if (IsKeyPressed(keys[i]))
      return caps[i];
  return -1;
}

bool input_reset(void) { return IsKeyPressed(KEY_R); }
```

```c
// src/shape.h
#ifndef SHAPE_H
#define SHAPE_H

#include "raylib.h"

/**
 * @brief Draw the moving square
 *
 * @param x center in screen pixels
 * @param y center in screen pixels
 * @param size side in pixels
 * @param color fill color
 * @return none
 */
void shape_square(float x, float y, float size, Color color);

/**
 * @brief Draw the tick counter, the interpolation alpha and the key hints
 *
 * @param ticks simulation steps run
 * @param alpha interpolation fraction
 * @param y top of the HUD lines in screen pixels
 * @return none
 */
void shape_hud(int ticks, float alpha, int y);

#endif // SHAPE_H
```

```c
// src/shape.c
#include "shape.h"
#include "raylib.h"

void shape_square(float x, float y, float size, Color color) {
  Rectangle r = {x - size / 2.0f, y - size / 2.0f, size, size};
  DrawRectangleRec(r, color);
  DrawRectangleLinesEx(r, 2.0f, DARKGRAY);
}

void shape_hud(int ticks, float alpha, int y) {
  DrawText(TextFormat("ticks: %d   alpha: %.2f", ticks, alpha), 10, y, 16,
           DARKGRAY);
  DrawText("1: 60 FPS   2: 15 FPS   3: uncapped   R: reset", 10, y + 20, 16,
           GRAY);
  DrawFPS(10, 10);
}
```

```c
// src/game.c
#include "game.h"
#include "input.h"
#include "shape.h"
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Longest frame the simulation believes, in seconds.
#define MAX_FRAME 0.25f
// Maximum catch-up ticks per frame.
#define MAX_TICKS 5
// Square size in pixels.
#define SQUARE 32.0f
// Half the square.
#define HALF (SQUARE / 2.0f)
// Speed in pixels per tick.
#define SPEED 4.0f

// Fixed-step clock.
static ticker_t ticker;
// Position before and after the latest tick, for interpolation.
static float prev_x, cur_x;
// Horizontal direction.
static float dir = 1.0f;

/**
 * @brief Put the square back at the left edge
 *
 * @param none
 * @return none
 */
static void sim_reset(void) {
  ticker_init(&ticker, TICK_DT);
  prev_x = HALF;
  cur_x = HALF;
  dir = 1.0f;
}

/**
 * @brief Advance the simulation by exactly one fixed step
 *
 * @param none
 * @return none
 */
static void sim_tick(void) {
  prev_x = cur_x;
  cur_x += dir * SPEED;
  if (cur_x > SCREEN_W - HALF || cur_x < HALF) {
    dir = -dir;
    cur_x = Clamp(cur_x, HALF, SCREEN_W - HALF);
  }
}

/**
 * @brief Run this frame's ticks and handle the keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = fminf(GetFrameTime(), MAX_FRAME);
  int steps = ticker_update(&ticker, dt, MAX_TICKS);
  for (int i = 0; i < steps; ++i)
    sim_tick();
  if (input_reset())
    sim_reset();
}

/**
 * @brief Apply the selected FPS cap
 *
 * @param none
 * @return none
 */
static void cap_fps(void) {
  int fps = input_fps();
  if (fps >= 0)
    SetTargetFPS(fps);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  float a = ticker_alpha(&ticker);
  BeginDrawing();
  ClearBackground(RAYWHITE);
  shape_square(Lerp(prev_x, cur_x, a), SCREEN_H / 2.0f, SQUARE, MAROON);
  shape_hud(ticker.ticks, a, SCREEN_H - 60);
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
    cap_fps();
    update();
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x0B: Fixed Timestep");
  SetTargetFPS(60);
  sim_reset();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x0B-fixed-timestep
make run
```

Press `2` (15 FPS): rendering becomes jerky, but the square keeps the same average speed and the tick counter keeps pace. The interpolation is doing the smoothing between simulation steps.

## Line by line

### `ticker_t`

```c
typedef struct {
  float dt;          // Fixed step in seconds.
  float accumulator; // Time not yet simulated.
  int ticks;         // Steps run since init.
} ticker_t;
```

Three values with three jobs: the step size, the bucket of unspent time, and a total for display. Units are in the comments, as always.

### `ticker_init`

```c
t->dt = dt > 0.0f ? dt : 1.0f / 60.0f;
```

Clamps the step above zero. A zero step would make the `while` loop below run forever (`accumulator >= 0` is always true), so the boundary check is the difference between a game and a hang. Same pattern as the animation clamp in `0x08`.

### `run_steps`

```c
while (steps < max_ticks && t->accumulator >= t->dt) {
  t->accumulator -= t->dt;
  ++steps;
}
```

Two conditions joined by `&&`: keep going while there is work *and* while the safety limit allows it. Each iteration removes exactly one step's worth of time and counts it. When it returns, the bucket holds less than one step - the leftover.

### `ticker_update`

```c
t->accumulator += frame_dt;
int steps = run_steps(t, max_ticks);
if (max_ticks > 0 && t->accumulator >= t->dt)
  t->accumulator = 0.0f;
t->ticks += steps;
return steps;
```

Add the frame's time, take as many steps as fit, and if a whole step is still waiting after the limit, discard the backlog to break the spiral. With a step of 0.25 and a limit of 5, a frame of 1.375 s runs 5 steps (1.25 s) and keeps the 0.125 s left over, because that is less than one step. A frame of 10 s also runs 5 steps, but 8.75 s would remain, so it is dropped. Returning `steps` lets the caller run exactly that many simulation steps. `max_ticks > 0` prevents the zero-limit case from clearing the bucket.

### `ticker_alpha`

```c
return t->accumulator / t->dt;
```

The leftover as a fraction of a step, in `[0, 1)`. That is the blend factor for rendering.

### `sim_tick`: one fixed step

```c
prev_x = cur_x;
cur_x += dir * SPEED;
if (cur_x > SCREEN_W - HALF || cur_x < HALF) {
  dir = -dir;
  cur_x = Clamp(cur_x, HALF, SCREEN_W - HALF);
}
```

Remember where we were, move by exactly `SPEED` pixels, and bounce at the edges. Fixed step means `SPEED` is per tick, not per second - `4 px/tick * 60 ticks/s = 240 px/s`. Saving `prev_x` before moving is what makes interpolation possible; without it there is nothing to blend from.

### `update`

```c
float dt = fminf(GetFrameTime(), MAX_FRAME);
int steps = ticker_update(&ticker, dt, MAX_TICKS);
for (int i = 0; i < steps; ++i)
  sim_tick();
```

`fminf` returns the smaller of two floats, so a frame that claims to last 3 seconds (you dragged the window, or stopped in a debugger) counts as 0.25 s. The game pauses instead of leaping ahead.

The heart of the lesson: the ticker decides *how many* steps, and the loop runs exactly that many. Simulation runs a whole number of times, always with the same step.

### `draw`

```c
float a = ticker_alpha(&ticker);
...
shape_square(Lerp(prev_x, cur_x, a), SCREEN_H / 2.0f, SQUARE, MAROON);
```

`Lerp(a, b, t)` is `a + (b - a) * t`. With `t = 0` you get the previous position, with `t = 1` the current one, and in between a smooth blend. Rendering never changes the simulation; it only reads it.

### `cap_fps`, `loop`, `game_run`

The same frame cap as `0x02`, the same loop shape, and the same startup and shutdown. The difference is inside `update` and `draw`.

## Under the hood

- **Why fixed steps stabilize physics.** Collision resolution assumes the object moves a small amount per step. If a step is 10 ms, a 600 px/s bullet moves 6 px and cannot jump a 16-px wall. If a step is 100 ms, it moves 60 px and tunnels. The step size bounds the error.
- **Determinism.** Same starting state, same inputs, same number of equal steps -> same result. Floating point is still deterministic on one machine for one build; across compilers or platforms the last bits may differ. Fixed steps remove the *variable* part, not every source of variation.
- **Accumulator arithmetic.** At 15 FPS, `frame_dt = 0.0667`, `dt = 0.0167`: four steps in exact math, with float rounding possibly deferring one step to the next frame. At 144 FPS, `frame_dt = 0.00694`: some frames run zero steps, others one, averaging 60 steps per second.
- **Interpolation is display-only.** It never feeds back into the simulation. This is why you can turn it off without changing the game.
- **Networking and replays** build on this: a deterministic step is what makes lockstep and rollback possible.
- **raylib's timer** supplies `GetFrameTime`; the ticker is ours, independent of the renderer.

## Testing

`make test` runs `tests/ticker_test.c` against the real `ticker.c`:

- one exact step consumes the bucket
- two half steps produce one tick, with alpha 0.5 in between
- a long frame runs several steps
- the safety limit caps the steps and clears the bucket
- hitting the limit exactly keeps the leftover fraction
- the same total time fed as 4x0.25, 2x0.5 or 1x1.0 yields exactly the same tick count (64 with the test step)

The determinism test is the reason the module exists: it proves the number of ticks depends on total time, not on how it was chopped into frames.

## Experiments and common mistakes

- **Running the simulation in draw.** Two responsibilities in one place; the step count gets lost.
- **Forgetting the `max_ticks` clamp.** One long stall freezes the game while it catches up.
- **Forgetting to save `prev_x`.** Interpolation blends from a stale or identical value and the smoothing disappears.
- **Interpolating across a wrap.** A teleport from right to left blends backwards across the screen; bounce or reset instead.
- **Using the simulated position directly while interpolating.** Pick one: either draw the latest state or interpolate, never both.
- **Assuming `alpha` can be 1.** It is always less than 1; the step runs when it would reach 1.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The tick counter rises by about 60 per second with every FPS cap.
- At 15 FPS (`2`) the square covers the same distance per second as at 60.
- `R` starts again from zero.
- `make test` finishes without an assertion message.

## Exercises

1. Print how many steps each frame ran and watch the number change with the FPS cap.
2. Change `TICK_DT` to `1/30` and describe the motion and the tick counter.
3. Add a `busy` key that burns 20 ms per tick, then compare with and without the `max_ticks` clamp.
4. Move the simulation into a separate module with its own state, leaving `game.c` to orchestrate.
5. Interpolate the direction too, or rotate the square toward its motion.
6. Add a second object with its own previous and current positions.
7. Store and replay the inputs of the last 10 seconds of ticks.
8. Compare the tick count after 10 seconds at 60 FPS, 15 FPS and uncapped.

## Answers

1. At 60 FPS it is mostly 1, sometimes 0 or 2. At 15 FPS it is about 4. Uncapped it is mostly 0.
2. The counter rises by 30 per second. The square moves 4 pixels per *tick*, so it is half as fast: 120 pixels per second instead of 240.
3. One tick then costs 20 ms but simulates only 16.7 ms. With the clamp of 5 a frame costs about 100 ms: slow motion, but it still answers. Without it, each frame owes more ticks than the last until the 0.25 s frame limit stops the growth.
4. Give the module a struct with the previous and current position and a `sim_tick` function. It needs no raylib, so it can be tested.
5. Interpolating an angle needs care at the wrap: from 350 to 10 degrees the short way is +20, not -340.
6. Put `prev` and `cur` in a struct and make an array of it. At the start of every tick copy `cur` to `prev` for all.
7. At 60 ticks per second 10 seconds are 600 entries. Store the input of each *tick*, not of each frame, and restore the start position before replaying.
8. All three are close to 600. That is the point of a fixed timestep.

## What you learned

- Variable `dt` makes rules unstable and runs non-repeatable.
- An accumulator converts real time into a whole number of fixed steps.
- Leftover time becomes `alpha`, used to interpolate between two simulated states.
- A per-frame tick limit prevents the spiral of death.
- Determinism comes from equal steps, and it is tested, not assumed.

## Next

[Lesson 0x0C - Math: Vectors](chapter-0x0C-math-vectors.md): points, directions,
length, normalization and the dot product.
