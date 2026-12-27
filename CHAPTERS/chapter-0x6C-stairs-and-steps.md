# Lesson 0x6C - Stairs and Steps

> **Before you start:** [Lesson 0x6B - Lifts and Stairs](chapter-0x6B-lifts-and-stairs.md)
>
> **Goal:** turn height differences into a climbable sequence. Build a run of steps from a count, a first height and a rise, index a height to its step, test climbability against a maximum rise, and block unclimbable upward moves. The sequence logic is tested; the demo tunes the rise until the stairs become too steep.
>
> **Files:** [`lessons/0x6C-stairs-and-steps/`](../lessons/0x6C-stairs-and-steps/)

Controls: `A`/`D` move, `Up`/`Down` change the rise, `Esc` exits.

By the end you will be able to explain how a stair run is described, what makes it climbable, how the step limit connects movement and height, and how DOOM's stair specials relate.

## What you need

- Lessons `0x6B` (lifts) and `0x68` (heights) finished
- `clang-format` for the format check

## Stairs as a sequence

A staircase is a list of floor heights:

```c
typedef struct {
  float heights[STAIR_MAX]; // Step heights, bottom to top.
  int count;                // Steps.
} stairs_t;
```

Built from four numbers:

```c
bool stairs_build(stairs_t *s, int steps, float first, float rise) {
  if (steps <= 0)
    return false;
  s->count = steps < STAIR_MAX ? steps : STAIR_MAX;
  for (int i = 0; i < s->count; ++i)
    s->heights[i] = first + rise * (float)i;
  return true;
}
```

- `first` is the bottom step's height.
- `rise` is the height gained per step - **negative for a descending staircase**.
- `steps` is capped at the fixed array size, and a non-positive count is refused.

This is how a level editor or a DOOM "build stairs" special describes a staircase: a start sector, a direction, a step count and a height change.

## Climbability

Not every sequence is walkable. The player can step up only so far:

```c
bool stairs_climbable(const stairs_t *s, float max_rise) {
  for (int i = 1; i < s->count; ++i)
    if (!stairs_can_step(0.0f, fabsf(s->heights[i] - s->heights[i - 1]),
                         max_rise))
      return false;
  return true;
}
```

Every consecutive gap within the limit. One gap is judged by a small function that the player movement uses too:

```c
bool stairs_can_step(float from, float to, float max_rise) {
  return to - from <= max_rise + EPS;
}
```

`EPS` is 0.001. A float can not store 1.2 exactly, and 2.4 minus 1.2 and 3.6 minus 2.4 come out slightly different. Without the slack a staircase with a rise of exactly 1.2 counts as too steep at one of its steps. The absolute value handles descending runs too - a drop deeper than the limit is also not walkable (it is a fall).

`max_rise` is the same step limit used by `0x5F`'s map movement and `0x68`'s floor clamp - here it is applied to a sequence instead of a single step.

## Indexing

Feet on the floor need to know which step they are on:

```c
int stairs_index(const stairs_t *s, float height) {
  for (int i = s->count - 1; i >= 0; --i)
    if (height >= s->heights[i])
      return i;
  return s->count > 0 ? 0 : -1;
}
```

The highest step at or below the height - scanning from the top finds it first. Below the first step clamps to 0; an empty run returns -1.

## Total ascent

```c
float stairs_total(const stairs_t *s) {
  return s->count > 0 ? s->heights[s->count - 1] - s->heights[0] : 0.0f;
}
```

The last minus the first - the height a staircase spans, useful for placing it in a level or sizing the ceiling above it.

## The demo

A staircase of six steps drawn as blocks. Each press of `Up`/`Down` changes the rise by 0.1 between 0.2 and 2.0 and rebuilds it. The last step continues to the right edge of the screen as a landing. The HUD is green while the run is climbable (rise within 1.2) and red otherwise. Moving right is refused when the next step is higher than the limit, so a steep staircase blocks you at the edge of its first real rise - while moving left (down) is always allowed.

That split is the practical rule: climbing is limited, falling is not.

## New words

| Word | Meaning |
| --- | --- |
| stair run | sequence of step heights |
| rise | height gained per step |
| tread | horizontal length of a step |
| climbable | every rise within the step limit |
| step limit | maximum climbable height difference |
| index | which step contains a height |
| total ascent | last height minus first |
| descending run | negative rise |

## The code

```
src/
  main.c      <- entry point
  game.c      <- staircase, player and tuning
  game.h
  stairs.c    <- build, index, step, climbable and total
  stairs.h
tests/
  stairs_test.c <- build, descend, invalid, index, climbable, limit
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
// src/stairs.h
#ifndef STAIRS_H
#define STAIRS_H

#include <stdbool.h>

// Maximum steps.
#define STAIR_MAX 8

/**
 * @brief A run of steps
 */
typedef struct {
  float heights[STAIR_MAX]; // Step heights, bottom to top.
  int count;                // Steps.
} stairs_t;

/**
 * @brief Build a run of steps
 *
 * @param s stairs
 * @param steps number of steps, capped at STAIR_MAX
 * @param first height of the first step
 * @param rise height gained per step, negative descends
 * @return false when steps is not positive
 */
bool stairs_build(stairs_t *s, int steps, float first, float rise);

/**
 * @brief Step containing a height
 *
 * @param s stairs
 * @param height height
 * @return index of the highest step at or below it, or -1 when empty
 */
int stairs_index(const stairs_t *s, float height);

/**
 * @brief Whether the player can walk from one height to another
 *
 * @param from height of the feet
 * @param to height of the next floor
 * @param max_rise highest step up
 * @return true for any drop and for a rise within the limit
 */
bool stairs_can_step(float from, float to, float max_rise);

/**
 * @brief Whether every step is climbable
 *
 * @param s stairs
 * @param max_rise maximum rise between steps
 * @return true when all gaps are within the limit
 */
bool stairs_climbable(const stairs_t *s, float max_rise);

/**
 * @brief Total height change
 *
 * @param s stairs
 * @return last minus first, 0 when empty
 */
float stairs_total(const stairs_t *s);

#endif // STAIRS_H
```

```c
// src/stairs.c
#include "stairs.h"
#include <math.h>

// Slack for heights that are not exact in binary.
#define EPS 0.001f

bool stairs_build(stairs_t *s, int steps, float first, float rise) {
  if (steps <= 0)
    return false;
  s->count = steps < STAIR_MAX ? steps : STAIR_MAX;
  for (int i = 0; i < s->count; ++i)
    s->heights[i] = first + rise * (float)i;
  return true;
}

int stairs_index(const stairs_t *s, float height) {
  for (int i = s->count - 1; i >= 0; --i)
    if (height >= s->heights[i])
      return i;
  return s->count > 0 ? 0 : -1;
}

bool stairs_can_step(float from, float to, float max_rise) {
  return to - from <= max_rise + EPS;
}

bool stairs_climbable(const stairs_t *s, float max_rise) {
  for (int i = 1; i < s->count; ++i)
    if (!stairs_can_step(0.0f, fabsf(s->heights[i] - s->heights[i - 1]),
                         max_rise))
      return false;
  return true;
}

float stairs_total(const stairs_t *s) {
  return s->count > 0 ? s->heights[s->count - 1] - s->heights[0] : 0.0f;
}
```

```c
// src/game.c
#include "game.h"
#include "stairs.h"
#include "raylib.h"
#include "raymath.h"

// Pixels per world unit.
#define SCALE 50.0f
// Ground line.
#define GROUND 400.0f
// First step x and step width.
#define X0 200.0f
#define W 80.0f
// Player half width and speed.
#define HALF 12.0f
#define SPEED 240.0f
// Maximum climbable rise.
#define MAX_RISE 1.2f
// Number of steps.
#define STEPS 6

// The staircase.
static stairs_t stairs;
// Current rise in tenths of a unit, whole steps never pick up rounding.
static int tenths = 10;
// Player x.
static float px = 100.0f;

/**
 * @brief Screen y of a world height
 *
 * @param h height
 * @return pixel row
 */
static float screen_y(float h) { return GROUND - h * SCALE; }

/**
 * @brief Height of the floor at a position
 *
 * @param x position
 * @return height
 */
static float stair_height(float x) {
  int i = (int)((x - X0) / W);
  if (i < 0)
    return 0.0f;
  i = i >= stairs.count ? stairs.count - 1 : i;
  return stairs.heights[i];
}

/**
 * @brief Move the player, refusing unclimbable upward steps
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  float d = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  float nx = Clamp(px + d * SPEED * dt, HALF, (float)SCREEN_W - HALF);
  if (stairs_can_step(stair_height(px), stair_height(nx), MAX_RISE))
    px = nx;
}

/**
 * @brief Build the staircase with the current rise
 *
 * @param none
 * @return none
 */
static void rebuild(void) {
  stairs_build(&stairs, STEPS, 0.0f, (float)tenths * 0.1f);
}

/**
 * @brief Change the rise by one tenth per key press
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  int d = IsKeyPressed(KEY_UP) - IsKeyPressed(KEY_DOWN);
  if (d == 0)
    return;
  tenths = tenths + d < 2 ? 2 : (tenths + d > 20 ? 20 : tenths + d);
  rebuild();
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_keys();
  update_player(dt);
}

/**
 * @brief Draw the staircase blocks
 *
 * @param none
 * @return none
 */
static void draw_stairs(void) {
  for (int i = 0; i < stairs.count; ++i)
    DrawRectangle((int)(X0 + (float)i * W), (int)screen_y(stairs.heights[i]),
                  i == stairs.count - 1 ? SCREEN_W : (int)W,
                  (int)(stairs.heights[i] * SCALE), LIGHTGRAY);
}

/**
 * @brief Draw the player square
 *
 * @param none
 * @return none
 */
static void draw_player(void) {
  float h = stair_height(px);
  DrawRectangle((int)(px - HALF), (int)screen_y(h + 1.8f), (int)(2 * HALF),
                (int)(1.8f * SCALE), ORANGE);
}

/**
 * @brief Draw the rise and climbability
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("rise %.1f  %s", (float)tenths * 0.1f,
                      stairs_climbable(&stairs, MAX_RISE) ? "climbable"
                                                          : "too steep"),
           10, 10, 20,
           stairs_climbable(&stairs, MAX_RISE) ? DARKGREEN : MAROON);
  DrawText("A/D move  up/down rise  Esc quit", 10, 40, 16, GRAY);
}

/**
 * @brief Draw the ground, the stairs and the player
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  DrawLine(0, (int)GROUND, SCREEN_W, (int)GROUND, DARKGRAY);
  draw_stairs();
  draw_player();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x6C: Stairs");
  rebuild();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x6C-stairs-and-steps
make run
```

Walk right up the stairs. Press `Up` three times, from 1.0 to 1.3, and the HUD turns red - the next step is now too high and you stop at its edge. `Down` makes it climbable again.

## Line by line

### `stairs_build`

Validates, caps, and fills with `first + rise * i`. One loop is the whole staircase.

### `stairs_index`

Top-down scan for the highest step at or below the height. Below the first step clamps to 0 so the feet never index out of range; an empty run is -1.

### `stairs_climbable`

Pairwise gaps against the limit, with `fabsf` so descending runs are judged too.

### `stairs_can_step`

True for every drop, since `to - from` is negative then, and for a rise up to the limit plus the slack.

### `stairs_total`

The span, with an empty guard.

### `stair_height` in the game

Position to step index (`(x - X0) / W`), clamped into the run, and the height read out. Left of the stairs is floor 0.

### `update_player`

The climb rule: a move is refused when `stairs_can_step` says the floor there is more than `MAX_RISE` higher. Moving left goes down and is never refused.

### `update_keys`

The rise tuner. It uses `IsKeyPressed`, so one press is one step of 0.1; with `IsKeyDown` the rise would race from 0.2 to 2.0 in 18 frames, a third of a second. The rise is stored as a whole number of tenths, 2 to 20. Adding `0.1f` again and again would collect rounding errors, adding 1 does not. `rebuild` turns the tenths into a rise. This is the interactive part: you can make the stairs unwalkable while looking at them.

### `draw_stairs`, `draw_player`, `draw_hud`

Blocks from each step's height, the player square at the feet height, and the climbability readout.

## Under the hood

- **DOOM's stairs.** A linedef special raises a sequence of sectors one after another - the same list of heights with sectors attached. "Raise stairs" is a loop over tagged sectors with an increasing target.
- **Step limit tuning.** The value decides level design: a 1.2-unit limit means 1-unit steps are fine and 1.5-unit ledges are walls. It must agree between movement, validation and the map.
- **Descending.** Drops are unlimited in this demo; real games either allow any fall (with damage) or limit it.
- **Floating point.** Heights are floats, so comparing gaps needs a tolerance. `EPS` is far smaller than any step a player could notice.
- **Ordering.** The sequence assumes monotonic heights for indexing to make sense; a shuffled run would still index but the "step" semantics break.
- **Moving stairs.** Animating the heights over time is a mover per step (`0x5A`), or a single phase driving all of them.
- **Rendering.** Blocks here; in a sector engine each step is a floor flat plus the riser walls (`0x5B`).

## Testing

`make test` runs `tests/stairs_test.c` against the real `stairs.c`:

- building four steps from 0 with rise 1 gives heights 0..3 and total 3
- a huge descending build caps at `STAIR_MAX` and has a negative total
- zero steps is refused
- indexing finds the step under a height, clamps below the first, and returns -1 when empty
- climbability fails at 0.6 and passes at 1.2 for unit steps
- eight steps with a rise of exactly 1.2 are climbable at a limit of 1.2, and a rise of 1.3 is not
- a single step allows any drop and only limited rises

The climbable test is the one that pins the movement rule.

## Common mistakes

- **Comparing only the first and last height.** Every gap matters.
- **Forgetting the absolute value.** Descending runs pass wrongly.
- **Index without clamping.** Feet below the first step read out of bounds.
- **Rebuilding without clamping the rise.**
- **Letting the player climb when the limit is exceeded.**
- **Capping silently and assuming the requested count.**
- **Treating a stair run as monotonic when it is not.**

## Checkpoint

Before moving on, check that you can say yes to each line:

- One press of `Up` changes the rise by 0.1.
- At 1.2 the HUD says climbable and you reach the top; at 1.3 you stop.
- Behind the last step the player walks on a landing and not on air.
- `make test` passes.

## Exercises

1. Add tread width to the model and index by position.
2. Animate the stairs rising from `0x5A` movers.
3. Add a descending stair and check climbability.
4. Validate a map's stair sectors with `0x63`.
5. Render the stairs as sector geometry with `0x5B`.
6. Add a jump that ignores the step limit.
7. Add a fall-damage rule for large drops.
8. Draw the run as a graph of heights.

## Answers

1. Add `float x0, tread` to `stairs_t`. The index is `floorf((x - x0) / tread)`, clamped to `0..count - 1`.
2. Give each step a `mover_t` from 0 to its target height and trigger them one after another, each when the one before has opened.
3. Build with a negative rise, for example `stairs_build(&s, 6, 5.0f, -1.0f)`. `stairs_climbable` returns true for a limit of 1.2, since each gap is 1 unit.
4. Collect the floors of neighboring stair cells into `heights` and report an issue when `stairs_climbable` is false.
5. Each step needs a flat at its height and one riser from the previous height to its own.
6. While the feet are above the floor, compare the feet with the next floor instead of the current floor. A jump of 1 unit then adds 1 unit to the reachable rise.
7. Remember the height before a drop. For more than 3 units, take `(drop - 3) * 10` health.
8. Draw a line from `(i, heights[i])` to `(i + 1, heights[i + 1])` for each pair.

## What you learned

- A staircase is a capped sequence of heights from a start and a rise.
- Negative rise descends and is judged by absolute gaps.
- Climbability is every consecutive gap within the step limit.
- Indexing maps a continuous height to a step, with clamping.
- Total ascent is the span, guarded for empty runs.
- The step limit connects the stair model to movement, and climbing is limited while falling is not.

## Next

[Lesson 0x6D - Sector Triggers](chapter-0x6D-sector-triggers.md): switches, walk-over lines and tags that start sector effects.
