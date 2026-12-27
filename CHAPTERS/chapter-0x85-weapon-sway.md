# Lesson 0x85 - Weapon Sway

> **Before you start:** [Lesson 0x84 - Weapon View Bob](chapter-0x84-weapon-view-bob.md)
>
> **Goal:** the second half of weapon feel. Where `0x84` bobs the gun with your steps, sway makes it **lag behind your look**: turn right and the gun trails left, then eases back to center when you stop. The lag depends on look *speed*, not on frame size, and its length is capped. The module is tested; the demo turns a panorama with the mouse and shows the gun trailing behind.
>
> **Files:** [`lessons/0x85-weapon-sway/`](../lessons/0x85-weapon-sway/)

Controls: mouse or arrow keys look, `Esc` exits.

By the end you will be able to explain why a per-frame delta must be divided by `dt` to become a speed, how a target plus easing produces a lag and a settle, and how clamping a vector's length keeps the effect bounded.

## What you need

- Lessons `0x84` (view bob) and `0x80` (player controller) finished
- `clang-format` for the format check

## From a look delta to a look speed

Mouse and stick input arrive as a change since the last frame - a delta in radians. A delta alone cannot drive the sway, because the same delta over a slower frame means a slower turn. Divide by the frame time and you have radians per second:

```c
Vector2 target = clamp_len(Vector2Scale(look, -SWAY_GAIN / dt), SWAY_MAX);
```

- `look / dt` is the angular velocity.
- Times `-SWAY_GAIN` flips it (the gun lags *opposite* the turn) and scales radians per second into pixels.
- `clamp_len` cuts the result to `SWAY_MAX` pixels.

The sign is the whole trick: turning right moves the world left under your aim, and the gun's weight makes it trail the other way. Holding a heavy weapon, it trails more - a bigger gain.

With `SWAY_GAIN` 4, a calm turn of 1 radian per second (57 degrees) trails by 4 pixels. A turn of 5 radians per second asks for 20 pixels and is cut to `SWAY_MAX`, 10. The gain has to leave room below the cap: with a gain of 30 nearly every turn would hit it, and slow and fast turns would look the same.

## Clamping a vector by length

A per-axis clamp would turn the diagonal into a square cap. Clamping the **length** keeps the direction and trims the magnitude:

```c
static Vector2 clamp_len(Vector2 v, float max) {
  float len = Vector2Length(v);
  if (len <= max)
    return v;
  return Vector2Scale(v, max / len);
}
```

Short vectors pass through untouched; long ones are scaled by `max / len`, which is exactly the factor that brings the length to `max`. The same function caps recoil, knockback and camera shake.

## Lag and settle from one easing

```c
void sway_update(sway_t *s, Vector2 look, float dt) {
  if (dt <= 0.0f)
    return;
  Vector2 target = clamp_len(Vector2Scale(look, -SWAY_GAIN / dt), SWAY_MAX);
  Vector2 delta = Vector2Subtract(target, s->offset);
  s->offset = Vector2Add(s->offset, Vector2Scale(delta, ease_step(dt)));
}
```

The offset moves a fraction of the way toward the target every frame:

- While you turn, the target is far from zero, so the offset grows toward it - the gun trails.
- When you stop, the target is zero (zero look speed), so the offset shrinks toward zero - the gun catches up.

Turning back the other way flips the target's sign and the offset crosses through center - the gun swings past and settles. One rule produces trailing, settling and reversal.

`ease_step` is the clamped fraction from `0x84`:

```c
static float ease_step(float dt) {
  float step = SWAY_EASE * dt;
  return step > 1.0f ? 1.0f : step;
}
```

Without the cap, a long frame would overshoot the target and the gun would oscillate instead of settling.

## Two vectors are not numbers

`Vector2` is a struct of two floats, and C has no operator overloading - `s->offset += something` does not compile for structs. Every vector operation is an explicit call:

```c
s->offset = Vector2Add(s->offset, Vector2Scale(delta, ease_step(dt)));
```

That verbosity is a feature once you read it fluently: `Vector2Add(a, Vector2Scale(b, k))` says exactly *a plus k times b*, with no hidden behavior.

## The demo

The mouse delta (and the arrow keys) turn a heading. A panorama of posts slides by the heading, so turning is visible in the world. All posts look alike, so only the slide within one gap of 90 pixels matters: `pano_x` wraps it into `[0, 90)` and adds 90 for each further post. At a heading of 0.05 the slide is -0.05 * 120 = -6, which wraps to 84, and the posts stand at 84, 174, 264 and so on. The screen is covered at every heading.

`DisableCursor` hides the mouse pointer and keeps it in the window. Otherwise the look would stop when the pointer reaches the edge of the screen. The gun at the bottom is drawn at its anchor plus the sway offset, and the HUD prints the heading and the live offset. Flick the mouse: the gun swings and settles. Turn slowly: it barely moves.

## New words

| Word | Meaning |
| --- | --- |
| sway | weapon lag behind rotation |
| angular velocity | look change per second |
| delta | change since the last frame |
| gain | pixels per unit of velocity |
| clamp by length | cap a vector's magnitude, keep its direction |
| trail | staying behind the turn |
| settle | easing back to center |
| overshoot | passing the target |
| operator overloading | redefining `+` for a type - C++ only |
| anchor | the gun's resting position |

## The code

```
src/
  main.c      <- entry point
  game.c      <- panorama, gun and HUD
  game.h
  sway.c      <- velocity target, clamp and easing
  sway.h
  panorama.c  <- where the horizon posts stand
  panorama.h
  ticker.c    <- the fixed-step clock, reused from 0x0B
  ticker.h
tests/
  sway_test.c <- init, opposite, bounds, steady state, settle, zero dt, cap, panorama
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
// src/sway.h
#ifndef SWAY_H
#define SWAY_H

#include "raylib.h"

// Pixels of lag per radian per second of look speed.
#define SWAY_GAIN 4.0f
// Maximum lag length in pixels.
#define SWAY_MAX 10.0f
// Easing rate per second.
#define SWAY_EASE 12.0f

/**
 * @brief The gun's lag behind the look
 */
typedef struct {
  Vector2 offset; // Current lag in pixels.
} sway_t;

/**
 * @brief Start centered
 *
 * @param s sway
 * @return none
 */
void sway_init(sway_t *s);

/**
 * @brief Lag toward the opposite of the look speed
 *
 * The lag target depends on the look velocity, so a frame-rate change
 * does not change how far the gun trails at a given turn speed.
 *
 * @param s sway
 * @param look look change this frame in radians
 * @param dt seconds since the last frame
 * @return none
 */
void sway_update(sway_t *s, Vector2 look, float dt);

/**
 * @brief Current lag in pixels
 *
 * @param s sway
 * @return offset, zero when centered
 */
Vector2 sway_offset(const sway_t *s);

#endif // SWAY_H
```

```c
// src/sway.c
#include "sway.h"
#include "raymath.h"

void sway_init(sway_t *s) { s->offset = (Vector2){0}; }

/**
 * @brief Shorten a vector to a maximum length
 *
 * @param v vector
 * @param max maximum length
 * @return shortened vector
 */
static Vector2 clamp_len(Vector2 v, float max) {
  float len = Vector2Length(v);
  if (len <= max)
    return v;
  return Vector2Scale(v, max / len);
}

/**
 * @brief Easing fraction for this frame, capped at one
 *
 * @param dt seconds
 * @return 0..1
 */
static float ease_step(float dt) {
  float step = SWAY_EASE * dt;
  return step > 1.0f ? 1.0f : step;
}

void sway_update(sway_t *s, Vector2 look, float dt) {
  if (dt <= 0.0f)
    return;
  Vector2 target = clamp_len(Vector2Scale(look, -SWAY_GAIN / dt), SWAY_MAX);
  Vector2 delta = Vector2Subtract(target, s->offset);
  s->offset = Vector2Add(s->offset, Vector2Scale(delta, ease_step(dt)));
}

Vector2 sway_offset(const sway_t *s) { return s->offset; }
```

```c
// src/panorama.h
#ifndef PANORAMA_H
#define PANORAMA_H

// Spacing of the posts in pixels.
#define PANO_POST 90
// Pixels the horizon slides per radian of turn.
#define PANO_SCALE 120.0f

/**
 * @brief Screen x of a post for a heading
 *
 * @param i post number, 0 is the first one on screen
 * @param yaw heading in radians
 * @return x in pixels, post 0 always lands in [0, PANO_POST)
 */
float pano_x(int i, float yaw);

#endif // PANORAMA_H
```

```c
// src/panorama.c
#include "panorama.h"
#include <math.h>

/**
 * @brief Wrap a value into [0, span)
 *
 * @param v value
 * @param span length of the range
 * @return wrapped value
 */
static float wrap(float v, float span) {
  float r = fmodf(v, span);
  return r < 0.0f ? r + span : r;
}

float pano_x(int i, float yaw) {
  float span = (float)PANO_POST;
  return (float)i * span + wrap(-yaw * PANO_SCALE, span);
}
```

```c
// src/game.c
#include "game.h"
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"
#include "panorama.h"
#include "sway.h"
#include <math.h>

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Look speed in radians per second for the arrow keys.
#define TURN 2.5f
// Mouse sensitivity in radians per pixel.
#define SENS 0.004f
// Height of the gun's anchor above the bottom.
#define GUN_Y (SCREEN_H - 40)

// The sway and the heading.
static sway_t sway;
static float yaw;
// Mouse look waiting for the next step.
static Vector2 pending;

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief One step's look from the arrow keys
 *
 * @param none
 * @return look delta in radians
 */
static Vector2 key_look(void) {
  float k = TURN * TICK_DT;
  return (Vector2){(float)(IsKeyDown(KEY_RIGHT) - IsKeyDown(KEY_LEFT)) * k,
                   (float)(IsKeyDown(KEY_DOWN) - IsKeyDown(KEY_UP)) * k};
}

/**
 * @brief Turn by a look delta and advance the sway one step
 *
 * @param mouse mouse share of the look, in radians
 * @return none
 */
static void tick(Vector2 mouse) {
  Vector2 look = Vector2Add(mouse, key_look());
  yaw += look.x;
  sway_update(&sway, look, TICK_DT);
}

/**
 * @brief Share the waiting mouse look between steps
 *
 * @param steps steps to run, may be zero
 * @return none
 */
static void run(int steps) {
  if (steps <= 0)
    return;
  Vector2 share = Vector2Scale(pending, 1.0f / (float)steps);
  for (int i = 0; i < steps; ++i)
    tick(share);
  pending = (Vector2){0};
}

/**
 * @brief Collect the mouse and run the fixed steps
 *
 * @param none
 * @return none
 */
static void update(void) {
  pending = Vector2Add(pending, Vector2Scale(GetMouseDelta(), SENS));
  run(ticker_update(&ticker, GetFrameTime(), MAX_TICKS));
}

/**
 * @brief Draw a horizon of posts that slides with the heading
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  DrawLine(0, SCREEN_H / 2, SCREEN_W, SCREEN_H / 2, LIGHTGRAY);
  for (int i = 0; i <= SCREEN_W / PANO_POST; ++i)
    DrawRectangle((int)pano_x(i, yaw), SCREEN_H / 2 - 60, 6, 60, GRAY);
}

/**
 * @brief Draw the gun at its anchor plus the sway
 *
 * @param none
 * @return none
 */
static void draw_gun(void) {
  Vector2 o = sway_offset(&sway);
  float x = SCREEN_W / 2.0f + o.x;
  float y = GUN_Y + o.y;
  DrawRectangle((int)x - 40, (int)y, 80, 30, MAROON);
  DrawRectangle((int)x - 6, (int)y - 26, 12, 26, MAROON);
}

/**
 * @brief Draw the heading, the sway readings and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  Vector2 o = sway_offset(&sway);
  DrawText(TextFormat("yaw %.0f  sway %.1f, %.1f", yaw * RAD2DEG, o.x, o.y), 10,
           10, 16, DARKGRAY);
  DrawText("Mouse / arrows look  Esc quit", 10, 30, 16, GRAY);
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
 * @brief Open the window, hide the pointer and center the sway
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x85: Sway");
  sway_init(&sway);
  DisableCursor();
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
cd lessons/0x85-weapon-sway
make run
```

Flick the mouse left and right: the gun swings opposite and settles. Turn slowly: it barely moves. The HUD's offset is the lag in pixels, and the panorama is the world sliding under your heading.

## Line by line

### `sway_t`

One vector: the current lag. The target is computed from the look each frame, so there is nothing else to store.

### `sway_init`

Centered.

### `clamp_len`

Direction kept, length capped - a general vector utility.

### `ease_step`

The clamped easing fraction, shared by both feel modules.

### `sway_update`

Zero-frame guard, velocity target, clamped, delta, eased add. Five lines that are the model.

### `sway_offset`

The accessor the drawing uses.

### `pano_x`

The slide of the horizon, wrapped into one gap, plus the gap times the post number. `wrap` repairs the negative result `fmodf` gives for negative numbers.

### The demo

`update` collects the mouse movement in `pending`, and `run` shares it equally between the steps of this frame. When a frame runs no step, the movement waits for the next one. `key_look` adds the arrow keys, `tick` turns the heading and advances the sway, `draw_world` slides the posts, `draw_gun` applies the offset, and the HUD exposes the numbers.

### The fixed step

`ticker` is the clock from `0x0B`. Every frame hands its `GetFrameTime()` to `ticker_update`, which answers how many steps of 1/60 second are due, and `update` calls `tick` that many times. A frame of 0.034 s gives two steps (2/60 = 0.0333) and keeps the last 0.0007 s for the next frame. After a long stall `MAX_TICKS` stops at five steps and drops the rest, so nothing jumps ahead.

## Under the hood

- **Velocity versus delta.** Driving effects by `look / dt` makes them frame-rate independent; driving them by `look` makes a slow frame look like a fast turn. The same trap as `0x84`'s phase from time instead of distance.
- **Springs.** Exponential easing never overshoots; a damped spring adds a bounce that feels heavier. Games often use springs for sway and exponential for smoothing.
- **Lean and roll.** Sway is one offset; a full weapon tilt also rolls the gun by the turn speed - the same velocity feeding a rotation.
- **Look inversion.** The sign of `SWAY_GAIN` is the feel: trailing versus leading. The test pins the trailing sign so it cannot flip by accident.
- **Clamping the input.** `GetMouseDelta` can spike on focus changes or driver quirks; clamping both the look and the target keeps one bad frame from throwing the gun across the screen.
- **Accessibility.** Like bob, sway can be reduced or disabled - scale the output, keep the model.
- **Composition.** Anchor + bob (`0x84`) + sway (this lesson) + recoil (`0x82`) is a complete weapon feel layer, each piece in its own module.
- **The same code in 3D.** The offset is applied in screen space, so it works over any renderer - the 3D view applies it to the weapon overlay exactly as this 2D demo does.

## Testing

`make test` runs `tests/sway_test.c` against the real `sway.c` and `panorama.c`:

- a new sway is centered
- looking right lags the gun left, looking down lags it up
- 500 frames of varying turns never exceed `SWAY_MAX` in length
- a turn of 1 radian per second converges to -4 pixels at 60 and 120 FPS, and a turn of 5 to the cap of -10
- the posts cover all 800 pixels at every heading from -10 to 10 radians
- a big turn followed by 240 still frames returns the gun to center
- a zero-length frame changes nothing

The steady-state test is the core: it pins the velocity-based target - a per-frame delta would converge to different lags at different frame rates.

## Common mistakes

- **Using the raw look delta.** The sway depends on frame rate.
- **Forgetting the minus sign.** The gun leads the turn instead of trailing.
- **Clamping per axis.** The diagonal lag becomes square.
- **No cap at all.** A fast flick throws the gun off screen.
- **Unclamped easing.** Overshoot and jitter on long frames.
- **`offset += ...` on a Vector2.** C structs have no operators; use `Vector2Add`.
- **Dividing by a zero `dt`.** The guard exists for a reason.
- **Keeping a second copy of the offset in the demo.** One source of truth.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Turning right moves the posts left and the gun left of its place.
- A slow turn trails by a few pixels; a flick reaches 10 and no more.
- The horizon always shows posts, however far you turn.
- When you stop, the offset in the HUD returns to 0.0.

## Exercises

1. Add roll: rotate the gun by the turn speed as well as shifting it.
2. Use a damped spring instead of exponential easing and compare the feel.
3. Invert the sign and describe how it reads.
4. Add an accessibility scale that reduces the sway.
5. Clamp the incoming look to survive focus-change spikes.
6. Combine bob and sway on one gun and tune them against each other.
7. Add a slight delay to the panorama so the world lags too.
8. Drive the sway from the gamepad's right stick and compare with the mouse.

## Answers

1. Draw the gun with `DrawRectanglePro` and an angle such as `offset.x * 0.5f` degrees around its base.
2. Use the spring from `0x84`, exercise 3, once for x and once for y. The gun swings past the center before it rests.
3. The gun then leads the turn. It reads as a light tool that points where you look, not as something heavy.
4. Multiply the result of `sway_offset` by a setting between 0 and 1 where it is drawn. The model and its tests stay as they are.
5. Pass `look` through `clamp_len` with a limit such as 0.5 radians before it is used.
6. Add both offsets to the anchor. If the sum looks restless, lower `BOB_X` first, because it moves all the time.
7. Keep a second heading that eases toward the real one and use it for `pano_x`.
8. `GetGamepadAxisMovement` already gives a speed from -1 to 1, so multiply it by `TURN * TICK_DT`. The stick feels smoother because its value changes slowly.

## What you learned

- Per-frame deltas must be divided by `dt` to become speeds.
- A velocity-based target with easing produces trailing, settling and reversal from one rule.
- Clamping by length keeps a vector effect bounded without distorting its direction.
- C structs have no operators - vector math is explicit function calls.
- Easing steps must be capped for stability at any frame rate.
- Sway is presentation, composable with bob and recoil around the same anchor.

## Next

[Lesson 0x86 - Reload Animation](chapter-0x86-reload-animation.md): frames driven by the reload timer - the gun dips out of view, comes back, and the magazine counter refills exactly when the animation says it does.
