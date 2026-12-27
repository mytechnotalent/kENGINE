# Lesson 0x6E - Trigger Chaining

> **Before you start:** [Lesson 0x6D - Sector Triggers](chapter-0x6D-sector-triggers.md)
>
> **Goal:** one event starting a sequence of effects. A chain is a list of steps - an action and a delay - advanced by elapsed time: each due step emits its action, the cursor moves on, and the chain stops at the end. The stepper is tested; the demo runs a six-lamp chase from a single key press.
>
> **Files:** [`lessons/0x6E-trigger-chaining/`](../lessons/0x6E-trigger-chaining/)

Controls: `Space` runs the sequence, `R` clears the lamps, `Esc` exits.

By the end you will be able to explain why sequences exist beyond single triggers, how a step list with a cursor and a timer advances, how a large frame catches up, and how this generalizes to scripts and timelines.

## What you need

- Lessons `0x6D` (triggers) and `0x0B` (fixed timestep) finished
- `clang-format` for the format check

## Beyond one action

A trigger row (`0x6D`) runs one action. Real effects are sequences:

```
open door -> wait 2s -> light room -> wait 0.5s -> spawn boss
```

Ordering and timing matter, and many steps share one start. That is a **sequence**: an ordered list where each step runs after the previous one plus a delay.

```c
typedef struct {
  int action;  // Action id.
  float delay; // Seconds before it runs.
} seq_step_t;

typedef struct {
  seq_step_t steps[SEQ_MAX];
  int count;     // Steps added.
  int current;   // Next step.
  float timer;   // Time in the current wait.
  bool running;  // Active.
} sequence_t;
```

The delays are *relative*: step `i` runs `delay[i]` seconds after step `i-1`. Absolute times would need editing every later step whenever one changed.

## Advancing

```c
int seq_update(sequence_t *s, float dt, int *out, int max) {
  if (!s->running)
    return 0;
  s->timer += dt;
  return emit_all(s, out, max);
}

static int emit_all(sequence_t *s, int *out, int max) {
  int n = 0;
  while (s->running && n < max && due(s))
    run_step(s, out, n), ++n;
  return n;
}
```

- Accumulate `dt` into the timer.
- While the next step is due and output space remains: subtract its delay, emit its action, advance the cursor, and stop running at the end.
- `due` is `timer >= steps[current].delay`.

Two details matter:

- **Catch-up:** a frame longer than several delays runs several steps in one call - a `while`, not an `if`. Without it, slow frames would stretch the sequence.
- **Capacity:** if the output array is smaller than the steps due, the loop stops; the remaining time stays in the timer, so the next call continues exactly where it left off. The test pins that.

Restarting (`seq_start`) resets the cursor and timer, refusing an empty sequence.

## The demo

Six lamps, each a step of the sequence with a 0.2-second delay:

```
step 0: lamp 0 at 0.2s
step 1: lamp 1 at 0.4s
...
step 5: lamp 5 at 1.2s
```

Press `Space`: the lamps light left to right over 1.2 seconds. The HUD shows `current / count` and whether it is running. `R` clears them. Because the sequence emits into a buffer the game reads, the sequence module knows nothing about lamps - action ids are interpreted by the game.

## New words

| Word | Meaning |
| --- | --- |
| chain | sequence of effects started by one event |
| sequence | ordered steps with delays |
| step | one action and its delay |
| cursor | index of the next step |
| catch-up | running several steps after a long frame |
| capacity | how many actions fit in one call |
| timeline | a sequence presented to an author |
| tween | interpolated transition between values |
| coroutine | code that suspends and resumes |
| script | general program run by triggers |

## The code

```
src/
  main.c      <- entry point
  game.c      <- lamps and the sequence
  game.h
  sequence.c  <- steps, cursor and timing
  sequence.h
tests/
  sequence_test.c <- delays, catch-up, cap, restart, guards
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
// src/sequence.h
#ifndef SEQUENCE_H
#define SEQUENCE_H

#include <stdbool.h>

// Maximum steps in one sequence.
#define SEQ_MAX 8

/**
 * @brief One action and the wait before it
 */
typedef struct {
  int action;  // Action id.
  float delay; // Seconds to wait before running it.
} seq_step_t;

/**
 * @brief A running sequence of actions
 */
typedef struct {
  seq_step_t steps[SEQ_MAX]; // Steps in order.
  int count;                 // Steps added.
  int current;               // Next step.
  float timer;               // Time in the current wait.
  bool running;              // Sequence active.
} sequence_t;

/**
 * @brief Empty the sequence
 *
 * @param s sequence
 * @return none
 */
void seq_init(sequence_t *s);

/**
 * @brief Append a step
 *
 * @param s sequence
 * @param action action id
 * @param delay seconds before it runs, negative becomes zero
 * @return false when full or the action is negative
 */
bool seq_add(sequence_t *s, int action, float delay);

/**
 * @brief Restart the sequence from the first step
 *
 * @param s sequence
 * @return false when it has no steps
 */
bool seq_start(sequence_t *s);

/**
 * @brief Advance the sequence and emit due actions
 *
 * @param s sequence
 * @param dt seconds since the last call
 * @param out receives the action ids
 * @param max capacity of out
 * @return number of actions written
 */
int seq_update(sequence_t *s, float dt, int *out, int max);

/**
 * @brief Whether the sequence is still running
 *
 * @param s sequence
 * @return true while active
 */
bool seq_running(const sequence_t *s);

#endif // SEQUENCE_H
```

```c
// src/sequence.c
#include "sequence.h"

void seq_init(sequence_t *s) {
  s->count = 0;
  s->running = false;
}

bool seq_add(sequence_t *s, int action, float delay) {
  if (s->count >= SEQ_MAX || action < 0)
    return false;
  s->steps[s->count++] = (seq_step_t){action, delay < 0.0f ? 0.0f : delay};
  return true;
}

bool seq_start(sequence_t *s) {
  if (s->count == 0)
    return false;
  s->current = 0, s->timer = 0.0f, s->running = true;
  return true;
}

/**
 * @brief Whether the current step's wait has elapsed
 *
 * @param s sequence
 * @return true when due
 */
static bool due(const sequence_t *s) {
  return s->timer >= s->steps[s->current].delay;
}

/**
 * @brief Emit the current step and advance
 *
 * @param s sequence
 * @param out action output
 * @param n current output count
 * @return none
 */
static void run_step(sequence_t *s, int *out, int n) {
  s->timer -= s->steps[s->current].delay;
  out[n] = s->steps[s->current].action;
  ++s->current;
  s->running = s->current < s->count;
}

/**
 * @brief Emit every due step up to a limit
 *
 * @param s sequence
 * @param out action output
 * @param max capacity
 * @return number emitted
 */
static int emit_all(sequence_t *s, int *out, int max) {
  int n = 0;
  while (s->running && n < max && due(s))
    run_step(s, out, n), ++n;
  return n;
}

int seq_update(sequence_t *s, float dt, int *out, int max) {
  if (!s->running)
    return 0;
  s->timer += dt;
  return emit_all(s, out, max);
}

bool seq_running(const sequence_t *s) { return s->running; }
```

```c
// src/game.c
#include "game.h"
#include "sequence.h"
#include "raylib.h"

// Lamps lit by the sequence.
#define LAMPS 6
// Delay between steps.
#define DELAY 0.2f

// The sequence.
static sequence_t seq;
// Lamp states.
static bool lit[LAMPS];
// Output buffer.
static int out[SEQ_MAX];
// Actions emitted this frame.
static int fired;

/**
 * @brief Light the lamps named by the emitted actions
 *
 * @param none
 * @return none
 */
static void apply(void) {
  for (int i = 0; i < fired; ++i)
    if (out[i] >= 0 && out[i] < LAMPS)
      lit[out[i]] = true;
}

/**
 * @brief Turn every lamp off
 *
 * @param none
 * @return none
 */
static void clear_lamps(void) {
  for (int i = 0; i < LAMPS; ++i)
    lit[i] = false;
}

/**
 * @brief Read the start and clear keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_SPACE)) {
    clear_lamps();
    seq_start(&seq);
  }
  if (IsKeyPressed(KEY_R))
    clear_lamps();
}

/**
 * @brief Advance the sequence and apply its actions
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_keys();
  fired = seq_update(&seq, GetFrameTime(), out, SEQ_MAX);
  apply();
}

/**
 * @brief Draw the lamp row
 *
 * @param none
 * @return none
 */
static void draw_lamps(void) {
  for (int i = 0; i < LAMPS; ++i)
    DrawRectangle(80 + i * 100, 180, 80, 80, lit[i] ? GOLD : LIGHTGRAY);
}

/**
 * @brief Draw the sequence state and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("step %d / %d  %s", seq.current, seq.count,
                      seq_running(&seq) ? "running" : "idle"),
           10, 10, 20, DARKGRAY);
  DrawText("Space: run sequence  R: clear  Esc quit", 10, 40, 16, GRAY);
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
  draw_lamps();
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
 * @brief Set up the six-step sequence
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  seq_init(&seq);
  for (int i = 0; i < LAMPS; ++i)
    seq_add(&seq, i, DELAY);
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x6E: Chaining");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x6E-trigger-chaining
make run
```

Press `Space` and watch the lamps light in order, one every fifth of a second.

## Line by line

### `seq_step_t` and `sequence_t`

An action and a relative delay per step, plus the cursor, the timer and the running flag. Eight steps fit.

### `seq_init`

Empty and idle. The steps are not cleared but the count is zero.

### `seq_add`

Capacity and action checks, then append with a clamped non-negative delay. Returns whether it fit.

### `seq_start`

Refuses an empty sequence; otherwise resets cursor and timer and marks running. Restarting mid-run is allowed and restarts.

### `due`

The current step's delay compared to the accumulated timer.

### `run_step`

Consume the delay from the timer, emit, advance, and stop at the end. The timer keeps any excess, so a long frame's leftover time carries to the next step.

### `emit_all`

Drain due steps up to the output cap. The cap stops early without losing time, so the next call resumes.

### `seq_update`

Guard, accumulate, drain. Six lines.

### `seq_running`

The flag for UIs and chaining decisions.

### The game

`apply` maps emitted action ids to lamps, `update_keys` starts and clears, `update` advances and applies each frame. The sequence knows nothing about lamps - the ids are the interface.

## Under the hood

- **Coroutines and scripts.** A sequence is a tiny script: a list of steps with suspension. General scripting (`Hexen` ACS, Lua) lets steps have conditions, loops and calls - the `0x6D` trigger system's natural extension.
- **Timelines and editors.** Cutscene systems present these lists to designers with absolute or relative times (`0x57` shots are a sequence too).
- **Tweening.** Some steps interpolate a value over their delay rather than firing an action (`0x29`, `0x57`).
- **Fixed timestep.** Updating sequences on fixed ticks (`0x0B`) makes them deterministic for replays.
- **Cancellation and looping.** A `stop` flag or a loop at the end are one-line extensions; the demo runs once.
- **Chaining sequences.** One sequence's action can start another - a door that opens a second door - the "chain" beyond one list.
- **Interpolation between steps.** Actions are discrete; smooth motion is a mover (`0x5A`) started by a step.
- **Frame-rate independence.** Delays in seconds with dt accumulation behave at any FPS, including catch-up.

## Testing

`make test` runs `tests/sequence_test.c` against the real `sequence.c`:

- steps wait out their delays before their actions appear
- a long frame runs several steps in order and finishes the sequence
- a one-slot output pauses the rest until the next call
- starting again replays from the first step
- empty sequences cannot start, and negative actions or overflow are refused

The catch-up test is the important one: an `if` instead of a `while` would pass the first case and fail it.

## Common mistakes

- **Using `if` instead of `while`.** Long frames stretch the sequence.
- **Not subtracting the delay.** The timer grows and steps fire early.
- **Losing the leftover time on the cap.** Steps fire late next frame.
- **Not advancing the cursor.** The same step repeats forever.
- **Not clearing running at the end.**
- **Resetting the timer on every call.**
- **Applying actions to the wrong target.** Emit ids, interpret once.
- **Mutating the step list while running.**

## Checkpoint

Before moving on, check that you can say yes to each line:

- `Space` lights the six lamps from left to right in a little over a second.
- `Space` in the middle of a run starts the timing again from the first step.
- The HUD ends at `6 / 6`.
- `make test` passes.

## Exercises

1. Add a loop flag so the sequence repeats.
2. Add a cancel function.
3. Let a step start a mover (`0x5A`).
4. Make delays absolute instead of relative.
5. Interpolate a value during a step (a tween).
6. Load sequences from map properties (`0x65`).
7. Chain two sequences via an action id.
8. Run the sequence on a fixed timestep and record a replay.

## Answers

1. At the end of `run_step`, set `current` back to 0 instead of clearing `running`. Refuse to loop when all delays are 0, or the `while` in `emit_all` runs until the output is full on every call.
2. Set `running` to false. Keep `current`, so the HUD still shows where it stopped.
3. Give the action an id such as 10 and let `apply` call `mover_trigger` for it.
4. Do not subtract the delay in `run_step`; compare the timer with the absolute time. Every later time must then change when you insert a step.
5. The progress of the current step is `timer / delay`. Mix the start and end value with it.
6. Read `action0`, `delay0`, `action1` and so on from the properties and pass each pair to `seq_add`.
7. Keep two sequences and let one action id call `seq_start` on the other.
8. Call `seq_update` with a constant step from the accumulator of `0x0B`. Store the tick number of every start; starting at the same ticks gives the same actions.

## What you learned

- A sequence is an ordered list of actions with relative delays.
- A cursor, timer and running flag advance it: due steps emit, the cursor moves, the end clears running.
- A while-loop gives catch-up on long frames, and an output cap pauses without losing time.
- Restarting resets cursor and timer; empty sequences cannot start.
- The module emits action ids and the game interprets them.
- Sequences generalize to scripts, timelines and chained triggers.

## Next

[Lesson 0x6F - Secret Areas](chapter-0x6F-secret-areas.md): finding hidden sectors and counting them, the last lesson of block 14.
