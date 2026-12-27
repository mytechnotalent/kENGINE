# Lesson 0x86 - Reload Animation

> **Before you start:** [Lesson 0x85 - Weapon Sway](chapter-0x85-weapon-sway.md)
>
> **Goal:** make the reload visible, driven by the weapon's own timer. The done fraction of the reload maps to a pose: the gun lowers, swaps its magazine, and rises back - and the ammo counter refills at the exact moment the animation ends, because both read the same clock. The mapping is a pure function with a full test sweep; the demo fires and reloads a gun whose magazine visibly leaves and returns.
>
> **Files:** [`lessons/0x86-reload-animation/`](../lessons/0x86-reload-animation/)

Controls: `Space` fires, `R` reloads, `Esc` exits.

By the end you will be able to explain normalized progress from a countdown timer, stage boundaries on a timeline, a sine dip curve, frame indexing with its end clamp, and why a stateless mapping is the easiest kind of code to test exhaustively.

## What you need

- Lessons `0x81` (weapon base) and `0x84` (view bob) finished
- `clang-format` for the format check

## One clock, two outputs

The weapon from `0x81` already owns the reload: `weapon_reload` arms `timer` and `weapon_update` counts it down, refilling the magazine when it reaches zero. The animation must not invent a second clock - if it did, the picture and the ammo could drift apart. Instead it **derives** progress from the weapon:

```c
static float reload_progress(void) {
  if (gun.state != WEAPON_RELOADING)
    return 0.0f;
  return 1.0f - gun.timer / gun.reload_time;
}
```

`timer / reload_time` is the fraction left, so one minus that is the fraction done: 0 at the start, 1 at the end. This is the normalized-life idea from the particle lessons, applied to a countdown. The magazine refills when the countdown hits zero - which is progress 1 - so the counter and the animation agree by construction, not by tuning.

## A pure pose function

The whole animation is one function from progress to a small struct:

```c
typedef struct {
  reload_stage_t stage; // Which part.
  int frame;            // Sprite frame.
  float dip;            // Pixels lowered.
} reload_pose_t;

void reload_pose(float progress, reload_pose_t *out) {
  float p = clamp01(progress);
  out->stage = stage_of(p);
  out->frame = (int)(p * (float)RELOAD_FRAMES);
  if (out->frame >= RELOAD_FRAMES)
    out->frame = RELOAD_FRAMES - 1;
  out->dip = sinf(p * PI) * RELOAD_DIP;
}
```

No state, no globals, no window - it takes a number and fills a struct. That is why its test can sweep hundreds of progress values and check invariants at every one: there is nothing to set up.

- **`clamp01`** keeps callers honest: progress `-3` or `4` behaves like `0` or `1`.
- **`stage_of`** cuts the timeline into the three phases.
- **`frame`** is the progress scaled to the frame count, with one clamp: at `p = 1` the product is exactly `RELOAD_FRAMES`, one past the last index, so it is pulled back to the final frame. Off-by-one at the end is the classic animation bug.
- **`dip`** is a half sine: zero at both ends, maximum at the middle, smooth everywhere. One `sinf` replaces a pile of piecewise `if`s, and its shape - down, deepest in the middle, up - is exactly the motion wanted.

## Stages as a timeline

```c
static reload_stage_t stage_of(float p) {
  if (p < RELOAD_INSERT)
    return RELOAD_DOWN;
  return p < RELOAD_UP ? RELOAD_SWAP : RELOAD_RISE;
}
```

The first third lowers the gun, the middle window swaps the magazine, the last third raises it. The boundaries are constants, not magic numbers buried in the drawing code: the demo asks the pose which stage it is in to decide whether the magazine is attached or out.

Because progress only grows during a reload, the stages can only move forward - a property the test checks by asserting the stage never decreases across a sweep. When an invariant holds across an interval, test every sample of it, not two endpoints.

## Frames versus sprites

This lesson draws the "frames" as simple shapes - the body color changes during the swap, the magazine disappears while it is out. A real game would have an Aseprite sheet with one sprite per frame and play frame `f` for its share of the reload time. The mapping is the same; only the drawing changes:

```
progress --> frame index --> sprite sheet cell --> drawn gun
```

The later Aseprite lessons (`0xA0-0xA7`) replace the shapes with real art, and `0x86` is the code they plug into.

## The demo

`Space` fires (the weapon refuses when the cooldown or the empty magazine says no), `R` starts a reload, and firing to empty auto-reloads. While reloading, the gun sinks by the pose's dip, turns dark during the swap with its magazine gone, and rises back - and the HUD's ammo count jumps to full at the exact frame the gun is up again.

## New words

| Word | Meaning |
| --- | --- |
| pose | the presentation values for one instant |
| timeline | progress 0 to 1 with marked boundaries |
| stage | one named part of the timeline |
| keyframe | a hand-placed pose at a time |
| normalized progress | done fraction, 0 to 1 |
| monotonic | never decreasing |
| dip | the gun's downward offset |
| end clamp | pulling the last frame index back into range |
| source of truth | the one place a value lives |

## The code

```
src/
  main.c      <- entry point
  game.c      <- gun, magazine and HUD
  game.h
  reload.c    <- progress to pose
  reload.h
  weapon.c    <- the state machine, reused from 0x81
  weapon.h
  ticker.c    <- the fixed-step clock, reused from 0x0B
  ticker.h
tests/
  reload_test.c <- ends, middle, stage order, dip shape, clamp, frames
```

`weapon` is the module from `0x81` and is not repeated here.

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
// src/reload.h
#ifndef RELOAD_H
#define RELOAD_H

// Frames in the reload animation.
#define RELOAD_FRAMES 12
// Highest the gun dips, in pixels.
#define RELOAD_DIP 60.0f
// Progress where the magazine is swapped.
#define RELOAD_INSERT 0.35f
#define RELOAD_UP 0.65f

/**
 * @brief Stages of a reload
 */
typedef enum {
  RELOAD_DOWN, // Gun lowers.
  RELOAD_SWAP, // Magazine out and in.
  RELOAD_RISE, // Gun returns.
} reload_stage_t;

/**
 * @brief One frame of the reload's presentation
 */
typedef struct {
  reload_stage_t stage; // Which part.
  int frame;            // Sprite frame.
  float dip;            // Pixels lowered.
} reload_pose_t;

/**
 * @brief Map reload progress to a pose
 *
 * The progress comes from the weapon's own timer, so the picture and the
 * ammo refill cannot disagree. Values outside 0..1 are clamped.
 *
 * @param progress done fraction of the reload, 0 at the start
 * @param out receives the pose
 * @return none
 */
void reload_pose(float progress, reload_pose_t *out);

#endif // RELOAD_H
```

```c
// src/reload.c
#include "reload.h"
#include <math.h>

// Pi for the dip curve.
#define PI 3.14159265358979323846f

/**
 * @brief Clamp a value to 0..1
 *
 * @param v value
 * @return clamped value
 */
static float clamp01(float v) {
  return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

/**
 * @brief Stage for a progress
 *
 * @param p progress 0..1
 * @return stage
 */
static reload_stage_t stage_of(float p) {
  if (p < RELOAD_INSERT)
    return RELOAD_DOWN;
  return p < RELOAD_UP ? RELOAD_SWAP : RELOAD_RISE;
}

void reload_pose(float progress, reload_pose_t *out) {
  float p = clamp01(progress);
  out->stage = stage_of(p);
  out->frame = (int)(p * (float)RELOAD_FRAMES);
  if (out->frame >= RELOAD_FRAMES)
    out->frame = RELOAD_FRAMES - 1;
  out->dip = sinf(p * PI) * RELOAD_DIP;
}
```

```c
// src/game.c
#include "game.h"
#include "ticker.h"
#include "raylib.h"
#include "reload.h"
#include "weapon.h"

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Anchor height of the gun above the bottom.
#define GUN_Y (SCREEN_H - 60)

// The weapon and the current pose.
static weapon_t gun;
static reload_pose_t pose;

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Progress through the reload, 0 when not reloading
 *
 * @param none
 * @return 0..1
 */
static float reload_progress(void) {
  if (gun.state != WEAPON_RELOADING)
    return 0.0f;
  return 1.0f - gun.timer / gun.reload_time;
}

/**
 * @brief Read the fire and reload keys
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_R))
    weapon_reload(&gun);
  if (IsKeyPressed(KEY_SPACE))
    weapon_fire(&gun);
}

/**
 * @brief Advance the weapon one step, reloading when empty
 *
 * @param none
 * @return none
 */
static void tick(void) {
  weapon_update(&gun, TICK_DT);
  if (gun.ammo == 0)
    weapon_reload(&gun);
}

/**
 * @brief Read keys, run the fixed steps and sample the pose
 *
 * @param none
 * @return none
 */
static void update(void) {
  read_keys();
  int steps = ticker_update(&ticker, GetFrameTime(), MAX_TICKS);
  for (int i = 0; i < steps; ++i)
    tick();
  reload_pose(reload_progress(), &pose);
}

/**
 * @brief Draw the body, barrel and magazine
 *
 * @param x center x
 * @param y top y
 * @param body body color
 * @return none
 */
static void draw_body(float x, float y, Color body) {
  DrawRectangle((int)x - 40, (int)y, 80, 30, body);
  DrawRectangle((int)x - 6, (int)y - 26, 12, 26, body);
  if (pose.stage != RELOAD_SWAP)
    DrawRectangle((int)x - 10, (int)y + 30, 20, 14, DARKBROWN);
}

/**
 * @brief Draw the gun lowered by the pose's dip
 *
 * @param none
 * @return none
 */
static void draw_gun(void) {
  float x = SCREEN_W / 2.0f;
  float y = GUN_Y + pose.dip;
  Color body = pose.stage == RELOAD_SWAP ? DARKBROWN : MAROON;
  draw_body(x, y, body);
}

/**
 * @brief Draw the ammo, the pose readings and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  const char *names[] = {"down", "swap", "rise"};
  DrawText(TextFormat("ammo %d / %d  %s  frame %d  dip %.0f", gun.ammo, gun.mag,
                      names[pose.stage], pose.frame, pose.dip),
           10, 10, 16, DARKGRAY);
  DrawText("Space fire  R reload  Esc quit", 10, 30, 16, GRAY);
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
  draw_gun();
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
 * @brief Open the window and load the weapon
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x86: Reload");
  weapon_init(&gun, 8, 0.2f, 1.5f);
  reload_pose(0.0f, &pose);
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
cd lessons/0x86-reload-animation
make run
```

Fire a few rounds, then press `R`: the gun dips out, its magazine vanishes and the body darkens during the swap, then it rises back and the counter is full. Fire until empty and the reload starts on its own.

## Line by line

### `reload_stage_t` and `reload_pose_t`

Three named stages and the three presentation values - stage for logic, frame for sprites, dip for position.

### `reload_pose`

Clamp, stage, frame with its end clamp, sine dip. Four lines that answer everything the drawing needs about "where is the reload now".

### `reload_progress` in the demo

The weapon's countdown turned into a done fraction, guarded for the non-reloading case.

### `read_keys` and `tick`

`read_keys` runs once per frame and turns presses into fire and reload attempts. `tick` advances the weapon by one step, starts the reload when the magazine is empty, and samples the pose, so the pose is always current.

### `draw_gun`

Anchor plus dip; body color and the magazine's presence keyed on the stage. The drawing reads the pose, it does not decide anything.

### The fixed step

`ticker` is the clock from `0x0B`. Every frame hands its `GetFrameTime()` to `ticker_update`, which answers how many steps of 1/60 second are due, and `update` calls `tick` that many times. A frame of 0.034 s gives two steps (2/60 = 0.0333) and keeps the last 0.0007 s for the next frame. After a long stall `MAX_TICKS` stops at five steps and drops the rest, so nothing jumps ahead.

## Under the hood

- **Sprite sheets.** With real art, `frame` indexes a sheet and the stage boundaries become frame tags in Aseprite - the mapping stays, the shapes become images.
- **Events on stages.** Sounds (magazine out, magazine in, slide rack) belong to stage *transitions*: compare the stage with last frame's and act on the change. The edge rule from `0x82`, applied to an enum.
- **Moving the refill moment.** If the magazine should fill at the insert instead of the end, the weapon would refill when progress crosses `RELOAD_UP` - and since both the picture and the ammo read the same progress, they would still agree.
- **Canceling.** Switching weapons mid-reload cancels: reset the weapon state and the progress returns to zero. The pose function handles it because 0 is a valid input.
- **Additive layering.** The dip adds to the bob (`0x84`) and the sway (`0x85`) offsets - three independent modules summing into one anchor.
- **Data-driven animations.** Frames, durations and stage boundaries per weapon become a table; the code becomes a player of tables. That is what the content pipeline lessons build toward.
- **Exhaustive testing of pure functions.** With no state, the test can afford every interesting value - the sweep is only slow if the function is.
- **Why not animate from elapsed time?** A separate clock needs pausing, canceling and matching against the weapon - the derived progress gets all of that free.

## Testing

`make test` runs `tests/reload_test.c` against the real `reload.c`:

- progress 0 gives the first stage, frame 0, no dip; progress 1 gives the last stage, the final frame, no dip
- the middle is the swap at the deepest dip
- across 101 samples the stage never decreases and all three stages appear
- the dip rises to the middle and falls after, never outside `[0, RELOAD_DIP]`
- out-of-range progress matches the ends
- 201 samples keep the frame inside `[0, RELOAD_FRAMES)`

The stage-order sweep is the core: it pins the timeline's shape, not one snapshot of it.

## Common mistakes

- **A second animation clock.** It drifts from the weapon timer.
- **Refilling the magazine on a different schedule than the visual.** The counter jumps while the gun is still down.
- **No end clamp.** Frame `RELOAD_FRAMES` is one past the array.
- **Progress from `timer` instead of `1 - timer/total`.** The animation plays backwards.
- **Not clamping progress.** Interrupted reloads feed negative values.
- **Restarting the pose when `R` is pressed during a reload.** The weapon's guard already refuses; the progress never restarts.
- **Drawing the magazine during the swap.** The one frame it should be gone.
- **Stage thresholds duplicated in the drawing code.** Ask the pose.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `R` makes the gun sink, lose its magazine, and come back.
- The ammo count jumps to full when the gun is up again, not before.
- Firing the last round starts the reload without a key.
- `R` during a reload does not start it over.

## Exercises

1. Drive frames from a table of durations instead of the progress scale.
2. Play a sound on each stage change.
3. Move the ammo refill to the insert moment and prove the HUD still agrees.
4. Blend the dip with the bob and sway offsets.
5. Give each weapon its own animation constants.
6. Cancel the reload when switching weapons.
7. Draw the magazine as an object that separates, falls and returns.
8. Add a shell-by-shell reload for the shotgun - one round per cycle.

## Answers

1. Give each frame its share of the time, for example `{0.1, 0.3, 0.2, 0.4}`. Subtract the shares from the progress until it fits into one; its index is the frame.
2. Keep the stage of the last step. When the new one differs, play the sound of the new stage.
3. Let the weapon refill when `1 - timer / reload_time` passes `RELOAD_UP`. Picture and count still agree, because both read the same timer.
4. Add the three offsets: `anchor + bob + sway + (0, dip)`.
5. Put `RELOAD_DIP`, the stage limits and the frame count into a struct and pass a pointer to `reload_pose`.
6. Set the state to READY and the timer to 0 without refilling. The progress is then 0 and the gun is back up.
7. During the swap, draw the old magazine at `y + 200 * s * s`, where `s` goes from 0 to 1 within the stage. In the second half draw the new one rising.
8. When the timer ends, add 1 to the ammo instead of filling up, and start the timer again while there is room. A shot between two shells may stop it.

## What you learned

- A countdown timer becomes animation progress with one division and a subtraction.
- Deriving from the one source of truth keeps the picture and the game state in agreement.
- A stage timeline is an enum cut by constants, and it only moves forward.
- A half sine is a smooth down-and-up curve with no branches.
- Frame indexing needs an end clamp.
- A stateless mapping can be tested exhaustively, which is the best kind of test.

## Next

[Lesson 0x87 - Weapon Switching](chapter-0x87-weapon-switching.md): an arsenal in an array - instant switches, per-weapon state kept intact, and the last lesson of block 17.
