# Lesson 0x02 - Time and Motion

> **Before you start:** [Lesson 0x01 - Shapes and Input](chapter-0x01-shapes-and-input.md)
>
> **Goal:** understand why moving by "pixels per frame" is wrong, and fix it with `GetFrameTime()` so motion is measured in pixels per second.
>
> **Files:** [`lessons/0x02-time-and-motion/`](../lessons/0x02-time-and-motion/)

Two squares race across the window. Both are asked to travel at the same speed,
but one counts frames and the other counts seconds. Change the frame rate and
watch them disagree.

Controls: `1` caps at 60 FPS, `2` at 15 FPS, `3` uncaps, `R` resets, `Esc` exits.

By the end you will be able to explain what elapsed time is, why speed needs a
time unit, how `dt` makes motion frame-rate independent, what a pointer is, and
what `fmodf` does.

## What you need

- Lesson `0x01` finished
- `clang-format` for the format check

## Why time matters

Speed is a distance divided by a time. A car at 100 km/h covers 200 km in two
hours:

```
100 km/h * 2 h = 200 km
```

The same rule holds on screen:

```
pixels/second * seconds = pixels
```

A **frame** is one complete picture, and it lasts as long as the computer needs
to produce it. At 60 FPS one frame lasts 1/60 = 0.0167 s. At 120 FPS it lasts
0.0083 s. If the machine is busy, a frame can last a whole second.

If you move a square "6 pixels per frame", it travels:

```
60 FPS:   6 px * 60 frames = 360 px per second
120 FPS:  6 px * 120 frames = 720 px per second
15 FPS:   6 px * 15 frames = 90 px per second
```

Same code, three different speeds. The picture looks right on exactly one
machine and wrong on every other.

The fix: measure how long the frame took, and multiply by that. A square moving
`300 pixels per second` moves `300 * dt` pixels this frame, whatever `dt` is.

```
60 FPS:   300 * 0.0167 = 5 px per frame, 60 frames -> 300 px/second
15 FPS:   300 * 0.0667 = 20 px per frame, 15 frames -> 300 px/second
120 FPS:  300 * 0.0083 = 2.5 px per frame, 120 frames -> 300 px/second
```

Distance per frame changes; distance per second does not. That is the whole
lesson.

## New words

| Word | Meaning |
| --- | --- |
| frame time, `dt` | how long the previous frame took, in seconds |
| FPS | frames per second, the inverse of frame time |
| velocity | speed with a direction, here `vx` pixels per second |
| pointer | a value that holds a memory address |
| address-of `&` | the operator that produces a pointer to a variable |
| arrow `->` | reach a struct member through a pointer |
| `static const` | file-private, read-only data |
| modulo `%` | the remainder of a division |
| ternary `? :` | an expression that chooses between two values |
| sentinel | a special value such as `-1` meaning "nothing" |
| accumulator | leftover time carried into the next frame |
| vsync | the display synchronization that can cap frames |

## The code

```
src/
  main.c      <- entry point
  game.c      <- squares, update and draw
  game.h
  input.c     <- FPS cap keys and reset key
  input.h
  motion.c    <- 1D wrapping
  motion.h
  shape.c     <- square and HUD drawing
  shape.h
tests/
  motion_test.c <- wrap and dt tests, no window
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
// src/game.c
#include "game.h"
#include "input.h"
#include "motion.h"
#include "shape.h"
#include "raylib.h"

/**
 * @brief A square sliding across the screen
 */
typedef struct {
  Vector2 pos; // Center in screen pixels.
  float vx;    // Speed in pixels per second.
} bouncer_t;

// Square moved with the frame time.
static bouncer_t timed;
// Square moved once per frame, as if every frame took 1/60 s.
static bouncer_t naive;

/**
 * @brief Put both squares back at the left edge
 *
 * @param none
 * @return none
 */
static void bouncer_reset(void) {
  timed = (bouncer_t){{20.0f, 150.0f}, 300.0f};
  naive = (bouncer_t){{20.0f, 300.0f}, 300.0f};
}

/**
 * @brief Move a square and wrap it at the right edge
 *
 * @param b square
 * @param dx horizontal step in pixels
 * @return none
 */
static void bouncer_move(bouncer_t *b, float dx) {
  b->pos.x = motion_wrap(b->pos.x, dx, 20.0f, (float)SCREEN_W - 20.0f);
}

/**
 * @brief Advance both squares
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  bouncer_move(&timed, timed.vx * dt);
  bouncer_move(&naive, naive.vx / 60.0f);
  if (input_reset())
    bouncer_reset();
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
  shape_bouncer(timed.pos, GREEN, "time-based");
  shape_bouncer(naive.pos, RED, "frame-based");
  shape_hud(SCREEN_H - 24);
  EndDrawing();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x02: Time and Motion");
  SetTargetFPS(60);
  bouncer_reset();
  loop();
  CloseWindow();
  return 0;
}
```

```c
// src/motion.h
#ifndef MOTION_H
#define MOTION_H

/**
 * @brief Wrap a value into [min, max) after moving it
 *
 * @param x current value
 * @param dx step
 * @param min lower bound
 * @param max upper bound, greater than min
 * @return wrapped value
 */
float motion_wrap(float x, float dx, float min, float max);

#endif // MOTION_H
```

```c
// src/motion.c
#include "motion.h"
#include <math.h>

float motion_wrap(float x, float dx, float min, float max) {
  float span = max - min;
  float next = fmodf(x + dx - min, span);
  if (next < 0.0f)
    next += span;
  return next + min;
}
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
 * @brief Draw one labelled square
 *
 * @param pos center in screen pixels
 * @param color fill color
 * @param label text under the square
 * @return none
 */
void shape_bouncer(Vector2 pos, Color color, const char *label);

/**
 * @brief Draw the FPS counter and the key hint
 *
 * @param y top of the hint line in screen pixels
 * @return none
 */
void shape_hud(int y);

#endif // SHAPE_H
```

```c
// src/shape.c
#include "shape.h"
#include "raylib.h"

void shape_bouncer(Vector2 pos, Color color, const char *label) {
  DrawRectangle((int)pos.x - 15, (int)pos.y - 15, 30, 30, color);
  DrawText(label, (int)pos.x - 40, (int)pos.y + 20, 14, DARKGRAY);
}

void shape_hud(int y) {
  DrawText("1: 60 FPS   2: 15 FPS   3: uncapped", 10, y, 16, DARKGRAY);
  DrawFPS(10, 10);
}
```

## Build and run

```sh
cd lessons/0x02-time-and-motion
make run
```

## Line by line

### `bouncer_t`

```c
typedef struct {
  Vector2 pos; // Center in screen pixels.
  float vx;    // Speed in pixels per second.
} bouncer_t;
```

A struct with two members: where the square is and how fast it moves. The unit
of `vx` is written in the comment because a number without a unit is a guess.
`vx` is a **velocity** - speed in a direction; a negative value means left.

### The two squares

```c
static bouncer_t timed;
static bouncer_t naive;
```

`static` at file scope keeps both names private to `game.c`. `timed` will use
the measured frame time; `naive` will assume every frame lasts exactly 1/60 of a
second, the way a careless animation would.

### `bouncer_reset`

```c
timed = (bouncer_t){{20.0f, 150.0f}, 300.0f};
naive = (bouncer_t){{20.0f, 300.0f}, 300.0f};
```

The inner braces fill the struct in order: first the `Vector2` position
`{20, 150}`, then the velocity `300`. Both squares start at the left edge, one
lower than the other so they do not overlap, both at 300 pixels per second.

### `bouncer_move`

```c
static void bouncer_move(bouncer_t *b, float dx) {
  b->pos.x = motion_wrap(b->pos.x, dx, 20.0f, (float)SCREEN_W - 20.0f);
}
```

`bouncer_t *b` is a **pointer**: a value that holds a memory address. The caller
passes `&timed`, the address of `timed`, so changes made through `b` change the
original struct. Without the pointer, the function would receive a copy and the
original square would never move.

`b->pos.x` means "follow the pointer to the struct, take the `pos` member, then
its `x` field". It is shorthand for `(*b).pos.x`: `*b` is the struct at the
address, `.pos.x` reaches into it.

`dx` is how far to move this call, in pixels.

### `motion_wrap`: wrapping without losing the overshoot

```c
float span = max - min;
float next = fmodf(x + dx - min, span);
if (next < 0.0f)
  next += span;
return next + min;
```

`fmodf(a, b)` is the floating-point remainder of `a / b`, like `%` for integers.
It folds any value into `[0, span)`, no matter how many times it crosses.

With `min = 20`, `max = 780`, `span = 760`:

| `x` | `dx` | `x + dx - min` | `fmodf(...)` | result |
| --- | --- | --- | --- | --- |
| 400 | 5 | 385 | 385 | 405 |
| 790 | 20 | 790 | 30 | 50 |
| 25 | -20 | -15 | -15 -> +760 = 745 | 765 |
| 400 | 2000 | 2380 | 100 | 120 |

Look at the second row: the square at 790 moves 20 pixels to 810, crossing the
right edge 780. The overshoot is 810 - 780 = 30, so it reappears at 20 + 30 =
50.

That is the difference from the old `if (x > max) x = min;`: the old version
snapped to the edge and threw the overshoot away, making the motion stutter.
`fmodf` keeps it, so the square emerges on the left exactly as far as it should.

The negative fix-up is needed because `fmodf` keeps the sign of the input:
`fmodf(-15, 760)` is `-15`, not `745`, so we add `span` once.

Why `fmodf` and not `%`? `%` only works on integers. Positions are floats.

### `update`

```c
float dt = GetFrameTime();
bouncer_move(&timed, timed.vx * dt);
bouncer_move(&naive, naive.vx / 60.0f);
if (input_reset())
  bouncer_reset();
```

`GetFrameTime()` returns the duration of the previous frame in seconds. It is
read once and reused, so every system in this frame agrees on how much time
passed.

- `timed.vx * dt`: pixels per second times seconds = pixels. Correct at any frame rate.
- `naive.vx / 60.0f`: pixels per second divided by an assumed 60 = pixels per frame. Correct only at 60 FPS.

At 60 FPS the two are equal: `300 * (1/60) = 5` and `300 / 60 = 5`. At 15 FPS the
timed square moves `300 * (1/15) = 20` pixels per frame while the naive one
still moves 5 - four times slower. Press `2` and watch red fall behind. Press
`3` (uncapped) and red races ahead.

### `input_fps`

```c
static const int keys[] = {KEY_ONE, KEY_TWO, KEY_THREE};
static const int caps[] = {60, 15, 0};
for (int i = 0; i < 3; ++i)
  if (IsKeyPressed(keys[i]))
    return caps[i];
return -1;
```

Two parallel arrays: key `i` selects cap `i`. `static const` means they are
created once and never changed. The loop tests each key; `IsKeyPressed` is an
edge, true on the single frame the key goes down. `0` is raylib's convention for
"no cap". `-1` is a **sentinel**: a value meaning "no key was pressed", checked
by the caller.

### `cap_fps`

```c
int fps = input_fps();
if (fps >= 0)
  SetTargetFPS(fps);
```

Only a real selection (`>= 0`) changes the cap. `SetTargetFPS(n)` asks raylib to
sleep until `n` frames per second fit; `0` disables the wait. The monitor can
still limit you: a 60 Hz display with vsync shows at most 60 frames per second,
which is why "uncapped" may not look uncapped.

### `draw` and the HUD

`shape_bouncer` draws a 30-pixel square centered on `pos` (top-left is
`pos - 15`) and its label. `shape_hud` prints the key hint and `DrawFPS`, the
*measured* frame rate. The cap is a request; the measurement is reality.

### `loop` and `game_run`

The loop applies the cap, advances the squares and draws. `game_run` opens the
window, sets the initial 60 FPS cap, resets the squares, runs, and closes.

## Under the hood

- **How `dt` is measured.** raylib reads a high-resolution clock (on macOS,
  mach time through Core Foundation) before and after each frame and subtracts.
  The precision is nanoseconds, but the value is noisy: the OS scheduler,
  other processes and disk reads all add jitter.
- **Frame pacing.** `SetTargetFPS` sleeps for the leftover time. Sleeping is
  approximate - the OS may wake you late - so the measured FPS wobbles around
  the target.
- **Variable timestep.** Multiplying by `dt` is simple and works for slow,
  forgiving motion. Physics with collisions gets unstable when `dt` jumps
  around: a huge `dt` moves an object so far in one step that it can jump to
  the other side of a wall without ever touching it, called **tunneling**.
- **Fixed timestep with an accumulator** (Lesson `0x0B`) solves that: add `dt`
  to an accumulator, and while it holds at least `1/60` s, simulate exactly
  `1/60` s and subtract. The simulation always takes equal steps; rendering
  happens whenever, using the leftover fraction to interpolate between
  states.
- **The spiral of death.** If simulating one tick takes longer than one tick
  of real time, the accumulator grows, demanding more ticks, taking even
  longer. Clamp the number of catch-up ticks per frame and drop the rest.
- **Determinism.** With variable `dt`, two runs never take the same steps, so
  results differ. Fixed steps plus a seeded random generator make runs
  repeatable - which matters for replays, demos and debugging.
- **Float drift.** `pos += many tiny steps` accumulates rounding error. For a
  saved position it is negligible; for a replay over minutes it can matter.
  Storing positions as `double` or fixed-point integers is the usual cure.
- **The window-drag spike.** While you drag a window, the loop can stall. The
  next `dt` is huge and objects jump. Clamping `dt` (`fminf(dt, 0.1f)`) is the
  first defense; the accumulator is the proper one.

## Experiments and common mistakes

- **Forgetting `dt` on one axis.** The square moves diagonally at the wrong
  rate. Every velocity needs the same time factor.
- **Applying `dt` twice.** `pos += vel * dt * dt` is `pixels * seconds`, not
  pixels. At 60 FPS the square moves 300 / 60 = 5 pixels per second instead of
  300, and at 30 FPS it moves 10: slow, and tied to the frame rate again.
- **Calling `GetFrameTime` inside draw.** It is the same value all frame, but
  reading it in several places invites inconsistency. Read once.
- **Lowering the FPS cap to "fix" speed.** That makes the naive square right at
  one rate and wrong everywhere else - the opposite of a fix.
- **Assuming `dt` is positive always.** It is in a running loop, but a paused
  game may pass `0`, which is why `anim_update` in `0x08` guards against it.

## Checkpoint

Before moving on, check that you can say yes to each line:

- At 60 FPS (`1`) both squares travel at about the same speed.
- At 15 FPS (`2`) the naive square falls to about a quarter of its speed and the timed one does not.
- With no cap (`3`) the naive square races ahead.
- `make test` finishes without an assertion message.

## Exercises

1. Press `2`, then `3`, and describe which square keeps its speed and why.
2. Delete `* dt` from the timed square. What changes at 15 FPS and uncapped?
3. Clamp `dt` to at most `0.1f` (include `<math.h>`). Drag the window while a
   square moves and compare.
4. Add vertical movement with the arrow keys, also multiplied by `dt`.
5. Show `dt` on screen with `DrawText(TextFormat("dt: %.4f", dt), ...)` - you
   will need to keep it in a variable the draw function can see.
6. Change the wrap to keep the overshoot vertically too, using a second `motion_wrap` on `pos.y`.
7. Make both squares follow `WASD` using `dt`. Do they stay together?
8. Replace `/ 60.0f` with `/ (float)GetFPS()` in the naive square and explain
   why that is cheating rather than fixing.

## Answers

1. The timed square keeps its speed. Its step is `vx * dt`: four times fewer frames, each with a step four times as long.
2. It then moves its whole one-second distance in every frame. That is far too fast at any rate, and it depends on the frame rate again: uncapped is faster than 15 FPS.
3. `dt = fminf(dt, 0.1f)`. After a long pause the square continues from where it was instead of jumping. The price is that the time above 0.1 s is lost.
4. Add `input_y() * speed * dt` to `pos.y`, with an `input_y` built like the one in `0x01`.
5. Store `dt` in a `static float` in `game.c`; `update` writes it and `draw` reads it. At 60 FPS it shows about `0.0167`.
6. Call `motion_wrap` on `pos.y` with the top and bottom limits.
7. Yes, apart from tiny rounding differences: both now use the same formula with the same `dt`.
8. `1 / GetFPS()` is an averaged and rounded `dt`. It hides the problem and reacts late when the rate changes, and dividing by it fails if it is 0. `GetFrameTime()` is the measured value.

## What you learned

- Speed needs a time unit; `pixels/second * seconds = pixels`.
- A frame's duration varies, so per-frame movement varies with the machine.
- `GetFrameTime()` returns `dt`, and multiplying velocities by it makes motion frame-rate independent.
- A pointer (`bouncer_t *b`) lets a function modify the caller's struct; `&` takes an address and `->` reaches through a pointer.
- `fmodf` wraps floats into a range and preserves overshoot, for positive and negative motion.
- Variable `dt` is simple but not deterministic; a fixed timestep with an accumulator is the next step.

## Next

[Lesson 0x03 - Data](chapter-0x03-data.md): structs and arrays, and turning
one square into a small army of them.
