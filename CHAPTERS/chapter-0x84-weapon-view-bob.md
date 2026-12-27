# Lesson 0x84 - Weapon View Bob

> **Before you start:** [Lesson 0x83 - Shotgun](chapter-0x83-shotgun.md)
>
> **Goal:** make the gun feel carried. A walk cycle driven by **distance**, not time, sways the weapon in a figure-eight: side to side once per stride, up and down twice (once per footstep). The sway strength eases in when you move and settles back to zero when you stop. The bob is a small tested module; the demo walks a gun over scrolling ground.
>
> **Files:** [`lessons/0x84-weapon-view-bob/`](../lessons/0x84-weapon-view-bob/)

Controls: `WASD` or arrows to walk, `Esc` exits.

By the end you will be able to explain why the phase comes from distance, how one phase produces two frequencies, why the strength is eased separately from the cycle, and why the easing step must be clamped.

## What you need

- Lesson `0x80` (player controller) finished
- `clang-format` for the format check

## A walk cycle is a phase

The gun sways while you walk because your body rises and falls with each step. The pattern repeats, so it is a cycle - and a cycle is an angle that keeps growing:

```c
b->phase += speed * dt * BOB_PHASE;
```

`speed * dt` is the distance walked this frame. Scaling it gives the phase in radians. The unit matters: the speed is in **pixels** per second, so `BOB_PHASE` is radians per pixel, 0.05. At the demo's 140 pixels per second the phase grows 140 * 0.05 = 7 radians per second, a little more than one full swing (6.28) each second. One step of 1/60 second adds 0.12 radians, a small part of the swing, so the eye sees a smooth curve. Two consequences follow from using distance instead of time:

- Walking faster makes the sway faster - the gun is tied to your stride, not the clock.
- Standing still freezes the cycle - no distance, no phase.

That is the same "advance by amount times rate" as every timer in the book, with distance as the amount.

## One phase, two frequencies

```c
Vector2 bob_offset(const bob_t *b) {
  float x = sinf(b->phase) * BOB_X * b->amount;
  float y = (cosf(2.0f * b->phase) - 1.0f) * 0.5f * BOB_Y * b->amount;
  return (Vector2){x, y};
}
```

- **Horizontal** uses `sin(phase)`: one full left-right swing per cycle.
- **Vertical** uses `(cos(2 * phase) - 1) / 2`: the doubled angle completes two bounces per cycle, one per footstep, and the form stays in `[-1, 0]`. On the screen y grows downward, so a negative offset moves the gun up. It rises and comes back but never sinks below its anchor. At phase pi/2 the cosine is -1, the form is -1, and the gun is `BOB_Y` = 4 pixels up.

Plotting x against y over one cycle traces a figure-eight, which is exactly the shape a carried gun makes: it swings right while rising and falling once, then left while rising and falling again.

Both components are scaled by `amount` and by their amplitude, so `|x| <= BOB_X` and `-BOB_Y <= y <= 0` always.

## Strength is eased, not switched

If the sway turned on and off with the movement key, the gun would snap between two positions. Instead the strength chases its target:

```c
static float sway_target(float speed) {
  float t = speed / BOB_FULL_SPEED;
  return t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
}

void bob_update(bob_t *b, float speed, float dt) {
  b->phase += speed * dt * BOB_PHASE;
  float step = BOB_EASE * dt;
  b->amount += (sway_target(speed) - b->amount) * (step > 1.0f ? 1.0f : step);
}
```

- The target is speed over full speed, clamped to `[0, 1]` - walking faster sways more, up to a cap.
- `amount` moves a fraction of the remaining gap each frame: exponential smoothing. It approaches the target without overshooting.
- The fraction `step` is clamped to 1. A long frame (a stall, a breakpoint) would otherwise make `step` larger than one and the amount could jump past the target and oscillate.

When you stop, the target is zero and `amount` decays toward it - the gun settles over a fraction of a second while the phase stands still.

## The demo

Any walk key held means full speed. The ground dots scroll by the same accumulated distance that drives the phase, so the sway and the scenery agree about how fast you are going. The HUD prints `amount` and the current offset so you can watch the easing: start walking and the numbers grow, stop and they fall to zero.

```c
static void draw_ground(void) {
  int start = (int)dist % DOT;
  for (int x = -start; x < SCREEN_W; x += DOT)
    DrawRectangle(x, SCREEN_H - 16, 8, 16, LIGHTGRAY);
}
```

`dist % DOT` wraps the scroll so the dot pattern is endless - the same modulo ring trick from `0x7E`, used for texture scrolling instead of storage.

## New words

| Word | Meaning |
| --- | --- |
| view bob | the weapon's sway while walking |
| walk cycle | one full stride of the sway |
| phase | angle that grows with distance |
| frequency | how many oscillations per cycle |
| amplitude | maximum sway in pixels |
| easing | approaching a target by a fraction each frame |
| settle | easing back to rest |
| saturation | strength reaching its maximum |
| figure-eight | the path of one phase on two frequencies |
| anchor | the gun's resting position |

## The code

```
src/
  main.c      <- entry point
  game.c      <- walking input, ground and gun
  game.h
  bob.c       <- phase, easing and offset
  bob.h
  ticker.c    <- the fixed-step clock, reused from 0x0B
  ticker.h
tests/
  bob_test.c <- init, phase by distance, zero speed, bounds, settle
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
// src/bob.h
#ifndef BOB_H
#define BOB_H

#include "raylib.h"

// Sway amplitudes in pixels.
#define BOB_X 6.0f
#define BOB_Y 4.0f
// Phase in radians per pixel walked.
#define BOB_PHASE 0.05f
// Easing rate per second.
#define BOB_EASE 8.0f
// Speed that reaches full sway, in pixels per second.
#define BOB_FULL_SPEED 110.0f

/**
 * @brief The walk cycle and its strength
 */
typedef struct {
  float phase;  // Walk cycle in radians.
  float amount; // Sway strength 0..1.
} bob_t;

/**
 * @brief Start at rest, mid stride at zero
 *
 * @param b bob
 * @return none
 */
void bob_init(bob_t *b);

/**
 * @brief Advance the cycle by distance and ease the strength
 *
 * @param b bob
 * @param speed movement speed in pixels per second, 0 when idle
 * @param dt seconds since the last frame
 * @return none
 */
void bob_update(bob_t *b, float speed, float dt);

/**
 * @brief Current sway in pixels
 *
 * @param b bob
 * @return offset, zero at rest
 */
Vector2 bob_offset(const bob_t *b);

#endif // BOB_H
```

```c
// src/bob.c
#include "bob.h"
#include <math.h>

void bob_init(bob_t *b) {
  b->phase = 0.0f;
  b->amount = 0.0f;
}

/**
 * @brief Strength the speed asks for
 *
 * @param speed movement speed
 * @return 0..1
 */
static float sway_target(float speed) {
  float t = speed / BOB_FULL_SPEED;
  return t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
}

void bob_update(bob_t *b, float speed, float dt) {
  b->phase += speed * dt * BOB_PHASE;
  float step = BOB_EASE * dt;
  b->amount += (sway_target(speed) - b->amount) * (step > 1.0f ? 1.0f : step);
}

Vector2 bob_offset(const bob_t *b) {
  float x = sinf(b->phase) * BOB_X * b->amount;
  float y = (cosf(2.0f * b->phase) - 1.0f) * 0.5f * BOB_Y * b->amount;
  return (Vector2){x, y};
}
```

```c
// src/game.c
#include "game.h"
#include "bob.h"
#include "ticker.h"
#include "raylib.h"

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Walk speed in pixels per second.
#define WALK 140.0f
// Ground dot spacing.
#define DOT 40
// Height of the gun's anchor above the bottom.
#define GUN_Y (SCREEN_H - 40)

// The bob and the distance walked.
static bob_t bob;
static float dist;

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Whether a walk key is held
 *
 * @param none
 * @return true when moving
 */
static bool moving(void) {
  return IsKeyDown(KEY_A) || IsKeyDown(KEY_D) || IsKeyDown(KEY_W) ||
         IsKeyDown(KEY_S) || IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_RIGHT) ||
         IsKeyDown(KEY_UP) || IsKeyDown(KEY_DOWN);
}

/**
 * @brief Walk one step at full speed if any key is held
 *
 * @param none
 * @return none
 */
static void tick(void) {
  float speed = moving() ? WALK : 0.0f;
  bob_update(&bob, speed, TICK_DT);
  dist += speed * TICK_DT;
}

/**
 * @brief Run the fixed steps this frame owes
 *
 * @param none
 * @return none
 */
static void update(void) {
  int steps = ticker_update(&ticker, GetFrameTime(), MAX_TICKS);
  for (int i = 0; i < steps; ++i)
    tick();
}

/**
 * @brief Draw scrolling ground dots to sell the walk
 *
 * @param none
 * @return none
 */
static void draw_ground(void) {
  int start = (int)dist % DOT;
  for (int x = -start; x < SCREEN_W; x += DOT)
    DrawRectangle(x, SCREEN_H - 16, 8, 16, LIGHTGRAY);
}

/**
 * @brief Draw the gun at its anchor plus the sway
 *
 * @param none
 * @return none
 */
static void draw_gun(void) {
  Vector2 o = bob_offset(&bob);
  float x = SCREEN_W / 2.0f + o.x;
  float y = GUN_Y + o.y;
  DrawRectangle((int)x - 40, (int)y, 80, 30, MAROON);
  DrawRectangle((int)x - 6, (int)y - 26, 12, 26, MAROON);
}

/**
 * @brief Draw the sway readings and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  Vector2 o = bob_offset(&bob);
  DrawText(TextFormat("amount %.2f  offset %.1f, %.1f", bob.amount, o.x, o.y),
           10, 10, 16, DARKGRAY);
  DrawText("WASD / arrows walk  Esc quit", 10, 30, 16, GRAY);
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
  draw_ground();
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

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x84: View Bob");
  bob_init(&bob);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x84-weapon-view-bob
make run
```

Hold a direction: the gun traces its figure-eight while the ground scrolls. Release: the cycle freezes and the sway fades out. Tap the key rhythmically and the amount rises and falls with your tapping.

## Line by line

### `bob_t`

Two floats: where in the stride you are (`phase`) and how strongly it applies (`amount`). The offset is computed, not stored - one source of truth.

### `bob_init`

At rest, at the start of the cycle.

### `sway_target`

Speed mapped to `0..1` with both ends clamped - the same clamp shape as a dozen functions before it.

### `bob_update`

Distance into phase, target into eased amount, clamped step. Two lines that are the whole model.

### `bob_offset`

The figure-eight: single-frequency horizontal, double-frequency vertical, both scaled by strength and amplitude.

### The demo

`moving` collapses eight keys into one bool, `tick` feeds the bob and accumulates the scroll distance, `draw_ground` wraps the dots by modulo, `draw_gun` applies the offset to the anchor, and the HUD exposes the internals.

### The fixed step

`ticker` is the clock from `0x0B`. Every frame hands its `GetFrameTime()` to `ticker_update`, which answers how many steps of 1/60 second are due, and `update` calls `tick` that many times. A frame of 0.034 s gives two steps (2/60 = 0.0333) and keeps the last 0.0007 s for the next frame. After a long stall `MAX_TICKS` stops at five steps and drops the rest, so nothing jumps ahead.

## Under the hood

- **Distance versus time.** Phase from distance keeps the sway married to the stride; phase from time keeps it married to the clock. Most games use distance for walking and time for idle breathing.
- **Camera bob.** The same offset applied to the camera instead of the gun - and the same module can drive both, which is why it is a module.
- **Accessibility.** View bob makes some players sick; a "reduce motion" option scales `amount` down or to zero. The clamped amplitude is the place to do it.
- **Springs versus easing.** Exponential smoothing is cheap and stable; a damped spring gives overshoot and a more organic settle. Both are "move toward a target", with different feels.
- **Diagonal speed.** Pressing two keys in a real controller moves you faster on the diagonal unless the input is normalized - the bob would sway faster too, which is a hint that normalization belongs upstream.
- **Fixed timestep.** The phase only needs the distance, but the easing gives slightly different curves for different frame times. `0x0B`'s fixed step makes it the same on every machine.
- **Footstep sync.** The vertical peaks are the footfalls - hooking sound there is a matter of checking when the doubled phase crosses a multiple of pi.
- **Layered feel.** Bob, recoil (`0x82`) and sway are all offsets added to the same anchor; keeping each as its own module lets them combine without interfering.

## Testing

`make test` runs `tests/bob_test.c` against the real `bob.c`:

- a new bob is at rest with a zero offset
- two half-distance updates give the same phase as one full one - the cycle depends on distance, not frame size
- zero speed leaves phase and amount untouched
- 300 frames at full speed keep the offset inside `[-BOB_X, BOB_X]` and `[-BOB_Y, 0]`, the strength saturates, and the horizontal sway actually reaches more than a pixel
- after walking, 240 idle frames ease the strength below one percent and the offset back to zero

- 50 pixels per second for 0.2 s and 100 pixels per second for 0.1 s, the same 10 pixels, end at the same phase
- one frame at the demo speed moves the phase by less than 0.4 radians

The two-speeds test is the lesson's core: it fails if the phase is advanced by `dt` alone, because the times differ while the distances are the same.

## Common mistakes

- **Advancing phase by time.** The sway ignores your speed.
- **Not scaling the offset by `amount`.** The gun snaps when you stop.
- **Unclamped easing step.** Overshoot and jitter on long frames.
- **Using sine for both axes.** A circle, not a figure-eight.
- **Getting the vertical sign wrong.** Screen y grows downward, so a positive offset sinks the gun below its anchor.
- **Mixing units.** A phase rate meant for one world unit, fed with pixels, turns 7 radians per second into hundreds. The gun then jumps to a new random-looking place every frame.
- **Resetting the phase on every key press.** The stride restarts mid-step.
- **Bobbing the crosshair with the gun.** Aim and presentation drift apart.
- **Two sources of truth for the offset.** Store the phase, compute the position.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Holding a direction makes the gun swing smoothly, about once per second.
- The second offset number in the HUD is never above 0 and never below -4.
- Releasing the key lets the swing fade in a fraction of a second.
- The ground stops at the same moment the cycle stops.

## Exercises

1. Add a small idle breathing sway when speed is zero.
2. Apply the bob to the camera and add an accessibility toggle.
3. Replace the exponential easing with a damped spring.
4. Normalize diagonal input before feeding the bob.
5. Add a sideways lean when only A or D is held.
6. Play a click at each vertical peak - the footsteps.
7. Compare distance-driven and time-driven phase side by side.
8. Scale the amplitude with the actual speed instead of saturating.

## Answers

1. Add a second phase that grows with time, `t * 1.5`, and add `sinf(t * 1.5) * 1.0f * (1 - amount)` to y. It is strongest at rest.
2. Add the same offset to the camera target, multiplied by a setting between 0 and 1. At 0 the bob is off.
3. Keep a velocity: `v += (target - amount) * k * dt - v * d * dt; amount += v * dt`. A small `d` overshoots, a large `d` does not.
4. Normalize the direction before multiplying by the speed. Without it the diagonal is 1.41 times faster.
5. Use `(right - left) * 3` pixels as a target and ease toward it with the same rule as `amount`.
6. The gun is back at its anchor when the doubled phase passes a multiple of 2 * pi. Compare `(int)(phase / PI)` before and after the update; a change is a footstep.
7. Drive one gun with `phase += speed * dt * k` and one with `phase += dt * k`. Slow down: only the first one slows its swing.
8. `sway_target` divides by `BOB_FULL_SPEED` and stops at 1. Raise that constant above your top speed and the swing keeps growing with speed.

## What you learned

- A walk cycle is a phase advanced by distance.
- One phase and two frequencies make the figure-eight of a carried gun.
- Strength is eased separately from the cycle so motion starts and stops smoothly.
- Clamping the easing step keeps the model stable at any frame rate.
- The sway is presentation - gameplay state is untouched - and a good module can drive any anchor.
- Modulo wrapping makes an endless scroll from a finite pattern.

## Next

[Lesson 0x85 - Weapon Sway](chapter-0x85-weapon-sway.md): the other half of weapon feel - the gun lagging behind when you look, then catching up.
