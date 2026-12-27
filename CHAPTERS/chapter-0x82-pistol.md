# Lesson 0x82 - Pistol

> **Before you start:** [Lesson 0x81 - Weapon Base](chapter-0x81-weapon-base.md)
>
> **Goal:** turn the weapon base into a pistol you can feel. Two new rules on top of `0x81`: **semi-automatic** fire (one shot per press, no matter how long the trigger is held) and **spread** (each shot deviates from the aim by a small random angle). Both are tested; the demo draws the gun, a crosshair and a fading tracer that shows where the shot went.
>
> **Files:** [`lessons/0x82-pistol/`](../lessons/0x82-pistol/)

Controls: `Space` or left click fires, `R` reloads, `Esc` exits.

By the end you will be able to explain trigger edges versus held buttons, why the pistol remembers the last trigger value, how a random rotation gives a weapon spread, and how a tracer ties a state change to a short-lived visual.

## What you need

- Lessons `0x79` (input buffer) and `0x81` (weapon base) finished
- `clang-format` for the format check

## Semi-automatic is an edge

A held button is a level: true every frame it is down. A press is an **edge**: true only on the frame the level changes from false to true. `0x79` drew the distinction; the pistol needs it to stay semi-automatic:

```c
bool pistol_pull(pistol_t *p, bool trigger) {
  bool pressed = trigger && !p->held;
  p->held = trigger;
  if (!pressed || !weapon_fire(&p->gun))
    return false;
  p->deviation = (rng_float(&p->rng) * 2.0f - 1.0f) * PISTOL_SPREAD;
  return true;
}
```

Line by line:

- `pressed` is the edge: the trigger is down **now** and was up last time.
- `held` is updated immediately, before any firing decision. That matters: a press during the cooldown is remembered as held, so the trigger must be released and pressed again - holding through the cooldown does not fire the shot when it ends.
- The shot happens only if it was an edge **and** the weapon base agrees (`weapon_fire` checks the state machine and ammo from `0x81`).
- Only a real shot samples the random generator. Asking for a spread on a refused shot would advance the sequence for nothing and make the rng's state depend on how many times you clicked too fast.

One bool of state (`held`) turns a level into an edge - the same pattern as a jump press, a menu confirm or a toggle key.

## Spread is a rotated aim

Aim is a unit vector. Spread rotates it by a small random angle:

```c
Vector2 pistol_shot_dir(const pistol_t *p, Vector2 aim) {
  return Vector2Rotate(aim, p->deviation);
}
```

`Vector2Rotate` keeps the length and turns the direction - exactly what a bullet leaving a barrel with a slightly off axis does. The deviation is sampled uniformly in `[-PISTOL_SPREAD, +PISTOL_SPREAD]`:

```c
(rng_float(&p->rng) * 2.0f - 1.0f) * PISTOL_SPREAD
```

`rng_float` gives `[0, 1)`, doubling and subtracting one gives `[-1, 1)`, and scaling by the spread gives the angle in radians. The same range-mapping trick as `0x0E`'s integer ranges, in floating point.

Uniform is the simplest distribution: every angle equally likely. Real games often use a bell shape (most shots near the center, few at the edge) - an exercise.

## The pistol's state

```c
typedef struct {
  weapon_t gun;    // Ammo and timers.
  rng_t rng;       // Spread source.
  bool held;       // Trigger state at the last call.
  float deviation; // Last shot's angle offset in radians.
} pistol_t;
```

The pistol **contains** a weapon rather than replacing it. `0x81`'s state machine still owns ammo, cooldown and reload; the pistol adds the trigger memory and the spread source. Composition again: each layer has one job.

`pistol_update` is a thin pass-through to the weapon's timer:

```c
void pistol_update(pistol_t *p, float dt) { weapon_update(&p->gun, dt); }
```

Thin wrappers like this keep the demo from reaching into the pistol's guts, and give the pistol a place to grow its own timers later (recoil recovery, for instance).

## The tracer

The demo turns each shot into a line from the muzzle toward the shot direction, fading for a fraction of a second:

```c
tracer_to = Vector2Add(muzzle(), Vector2Scale(
                                    pistol_shot_dir(&pistol, (Vector2){0, -1}),
                                    TRACER_LEN));
```

`(0, -1)` is "up the screen" - the crosshair direction in this top-down-ish view. The tracer is display state: two values (`tracer_to`, `tracer_life`) that only the drawing reads, restarted on a shot and decayed every frame. It shows the spread you would otherwise only read in the HUD's degrees.

The muzzle is derived, not stored:

```c
static Vector2 muzzle(void) {
  Vector2 a = gun_anchor();
  return (Vector2){a.x, a.y - 28.0f};
}
```

The gun anchor includes the recoil offset, so the muzzle moves with the kick - the tracer starts where the barrel visually is.

## The demo

A crosshair at the center, a pistol at the bottom that kicks back on each shot and flashes at the muzzle, a tracer per shot, and a HUD with ammo, state, the last spread in degrees and a reload bar. Click rapidly and the deviations scatter the tracers around the crosshair; hold the button and only one shot comes out.

## New words

| Word | Meaning |
| --- | --- |
| semi-automatic | one shot per trigger press |
| edge | a change from false to true |
| level | a value that stays true while held |
| spread | the random deviation of a shot |
| deviation | this shot's angle offset |
| aim vector | unit direction the player points |
| rotate | turn a vector by an angle |
| muzzle | where the barrel ends |
| tracer | the short-lived line showing a shot |
| deterministic | same seed, same sequence |

## The code

```
src/
  main.c      <- entry point
  game.c      <- gun, crosshair and tracer
  game.h
  pistol.c    <- edge detection and spread
  pistol.h
  weapon.c    <- the state machine, reused from 0x81
  weapon.h
  rng.c       <- the generator, reused from 0x0E
  rng.h
  ticker.c    <- the fixed-step clock, reused from 0x0B
  ticker.h
tests/
  pistol_test.c <- init, semi-auto, cooldown, spread, shot direction, empty
```

`weapon` and `rng` are the modules from their lessons and are not repeated here.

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
// src/pistol.h
#ifndef PISTOL_H
#define PISTOL_H

#include "raylib.h"
#include "rng.h"
#include "weapon.h"
#include <stdbool.h>

// Maximum spread in radians, each way.
#define PISTOL_SPREAD 0.05f
// Magazine and timings.
#define PISTOL_MAG 12
#define PISTOL_FIRE 0.15f
#define PISTOL_RELOAD 1.0f

/**
 * @brief A pistol: a weapon plus trigger edge and spread
 */
typedef struct {
  weapon_t gun;    // Ammo and timers.
  rng_t rng;       // Spread source.
  bool held;       // Trigger state at the last call.
  float deviation; // Last shot's angle offset in radians.
} pistol_t;

/**
 * @brief Load a fresh pistol
 *
 * @param p pistol
 * @param seed spread seed
 * @return none
 */
void pistol_init(pistol_t *p, unsigned seed);

/**
 * @brief Pull the trigger, firing only on the press edge
 *
 * A held trigger fires once; it must be released and pressed again.
 *
 * @param p pistol
 * @param trigger true while the button is held
 * @return true when a shot happened
 */
bool pistol_pull(pistol_t *p, bool trigger);

/**
 * @brief Advance the weapon timers
 *
 * @param p pistol
 * @param dt seconds since the last frame
 * @return none
 */
void pistol_update(pistol_t *p, float dt);

/**
 * @brief Rotate an aim direction by the last shot's deviation
 *
 * @param p pistol
 * @param aim aim direction
 * @return shot direction
 */
Vector2 pistol_shot_dir(const pistol_t *p, Vector2 aim);

#endif // PISTOL_H
```

```c
// src/pistol.c
#include "pistol.h"
#include "raymath.h"

void pistol_init(pistol_t *p, unsigned seed) {
  weapon_init(&p->gun, PISTOL_MAG, PISTOL_FIRE, PISTOL_RELOAD);
  rng_seed(&p->rng, seed);
  p->held = false;
  p->deviation = 0.0f;
}

bool pistol_pull(pistol_t *p, bool trigger) {
  bool pressed = trigger && !p->held;
  p->held = trigger;
  if (!pressed || !weapon_fire(&p->gun))
    return false;
  p->deviation = (rng_float(&p->rng) * 2.0f - 1.0f) * PISTOL_SPREAD;
  return true;
}

void pistol_update(pistol_t *p, float dt) { weapon_update(&p->gun, dt); }

Vector2 pistol_shot_dir(const pistol_t *p, Vector2 aim) {
  return Vector2Rotate(aim, p->deviation);
}
```

```c
// src/game.c
#include "game.h"
#include "pistol.h"
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Gun drawing size in pixels.
#define GUN_W 90
#define GUN_H 34
// Recoil decay per second.
#define KICK_DECAY 10.0f
// Tracer fade per second.
#define TRACER_FADE 8.0f
// Tracer length in pixels.
#define TRACER_LEN 500.0f

// The pistol.
static pistol_t pistol;
// Recoil amount, 1 right after a shot.
static float kick;
// Tracer endpoint and its life.
static Vector2 tracer_to;
static float tracer_life;

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Where the gun body sits, recoil included
 *
 * @param none
 * @return screen position
 */
static Vector2 gun_anchor(void) {
  return (Vector2){SCREEN_W / 2.0f, SCREEN_H - GUN_H + kick * 10.0f};
}

/**
 * @brief Where shots leave the barrel
 *
 * @param none
 * @return screen position
 */
static Vector2 muzzle(void) {
  Vector2 a = gun_anchor();
  return (Vector2){a.x, a.y - 28.0f};
}

/**
 * @brief Restart the tracer along the last shot
 *
 * @param none
 * @return none
 */
static void start_tracer(void) {
  kick = 1.0f;
  tracer_life = 1.0f;
  tracer_to = Vector2Add(
      muzzle(),
      Vector2Scale(pistol_shot_dir(&pistol, (Vector2){0, -1}), TRACER_LEN));
}

/**
 * @brief Fire on the trigger edge and start the tracer
 *
 * @param none
 * @return none
 */
static void shoot(void) {
  bool held = IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsKeyDown(KEY_SPACE);
  if (pistol_pull(&pistol, held))
    start_tracer();
}

/**
 * @brief Decay the recoil and the tracer
 *
 * @param dt seconds
 * @return none
 */
static void decay(float dt) {
  kick = fmaxf(0.0f, kick - dt * KICK_DECAY);
  tracer_life = fmaxf(0.0f, tracer_life - dt * TRACER_FADE);
}

/**
 * @brief Read the trigger and the reload key
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  shoot();
  if (IsKeyPressed(KEY_R))
    weapon_reload(&pistol.gun);
}

/**
 * @brief Advance the pistol and the fading visuals one step
 *
 * @param none
 * @return none
 */
static void tick(void) {
  pistol_update(&pistol, TICK_DT);
  decay(TICK_DT);
}

/**
 * @brief Run the fixed steps this frame owes
 *
 * @param none
 * @return none
 */
static void update(void) {
  read_keys();
  int steps = ticker_update(&ticker, GetFrameTime(), MAX_TICKS);
  for (int i = 0; i < steps; ++i)
    tick();
}

/**
 * @brief Draw the shot's trace while it lives
 *
 * @param none
 * @return none
 */
static void draw_tracer(void) {
  if (tracer_life <= 0.0f)
    return;
  DrawLineEx(muzzle(), tracer_to, 2.0f, Fade(YELLOW, tracer_life));
}

/**
 * @brief Draw the crosshair at the center
 *
 * @param none
 * @return none
 */
static void draw_crosshair(void) {
  int cx = SCREEN_W / 2, cy = SCREEN_H / 2;
  DrawCircleLines(cx, cy, 6.0f, DARKGRAY);
  DrawLine(cx - 12, cy, cx - 7, cy, DARKGRAY);
  DrawLine(cx + 7, cy, cx + 12, cy, DARKGRAY);
  DrawLine(cx, cy - 12, cx, cy - 7, DARKGRAY);
  DrawLine(cx, cy + 7, cx, cy + 12, DARKGRAY);
}

/**
 * @brief Draw the gun body, slide and grip
 *
 * @param none
 * @return none
 */
static void draw_gun(void) {
  Vector2 a = gun_anchor();
  DrawRectangle((int)(a.x - GUN_W / 2.0f), (int)a.y, GUN_W, GUN_H, MAROON);
  DrawRectangle((int)a.x - 8, (int)a.y - 28, 16, 28, MAROON);
  DrawRectangle((int)a.x - 6, (int)a.y + GUN_H - 6, 24, 22, DARKBROWN);
  if (pistol.gun.state == WEAPON_FIRING)
    DrawCircleV(muzzle(), 5.0f + kick * 8.0f, YELLOW);
}

/**
 * @brief Draw the ammo, state and spread line
 *
 * @param none
 * @return none
 */
static void draw_ammo(void) {
  const char *names[] = {"ready", "firing", "reloading"};
  DrawText(TextFormat("ammo %d / %d  %s  spread %.1f deg",
                      weapon_ammo(&pistol.gun), pistol.gun.mag,
                      names[pistol.gun.state], pistol.deviation * RAD2DEG),
           10, 10, 16, DARKGRAY);
}

/**
 * @brief Draw the reload progress bar while reloading
 *
 * @param none
 * @return none
 */
static void draw_reload_bar(void) {
  if (pistol.gun.state != WEAPON_RELOADING)
    return;
  float done = 1.0f - pistol.gun.timer / pistol.gun.reload_time;
  DrawRectangle(10, 52, (int)(200 * done), 6, MAROON);
}

/**
 * @brief Draw the ammo, the state, the spread and the reload bar
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  draw_ammo();
  DrawText("Click / Space fire  R reload  Esc quit", 10, 30, 16, GRAY);
  draw_reload_bar();
}

/**
 * @brief Draw the tracer, the crosshair and the gun
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  draw_tracer();
  draw_crosshair();
  draw_gun();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x82: Pistol");
  pistol_init(&pistol, 1);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x82-pistol
make run
```

Click once and hold: one shot leaves the barrel, then nothing until you release and click again. Rapid clicks fire at most as fast as the cooldown allows, and each tracer lands at a slightly different angle. Empty the magazine, then press `R` to reload.

## Line by line

### `pistol_t`

A weapon, a random generator, the last trigger value and the last deviation. State only - the rules live in the functions.

### `pistol_init`

Configure the weapon, seed the spread, clear the trigger and deviation. The seed makes the spread sequence deterministic - the test depends on it, and a replay system could too.

### `pistol_pull`

The edge test, the immediate `held` update, the delegated fire, and the spread sample on success only. The heart of the lesson.

### `pistol_update`

Delegate the timer to the weapon base. One line now, a home for pistol-specific timers later.

### `pistol_shot_dir`

Rotate the aim by the deviation. The math is one call; the meaning (spread is a rotation) is the lesson.

### The demo

`gun_anchor` and `muzzle` are the presentation geometry, `shoot` connects input to the pistol and starts the tracer, `update` advances everything, `draw_tracer`/`draw_crosshair`/`draw_gun`/`draw_hud` render, and the muzzle flash is gated on the weapon's own state.

### The fixed step

`ticker` is the clock from `0x0B`. Every frame hands its `GetFrameTime()` to `ticker_update`, which answers how many steps of 1/60 second are due, and `update` calls `tick` that many times. A frame of 0.034 s gives two steps (2/60 = 0.0333) and keeps the last 0.0007 s for the next frame. After a long stall `MAX_TICKS` stops at five steps and drops the rest, so nothing jumps ahead.

## Under the hood

- **Edge detection generalizes.** Jump presses, menu confirms, pause toggles and weapon switches all need "one action per press" - the `pressed = now && !before` pattern is the whole idea.
- **Spread distributions.** Uniform angles are simple but feel flat. Games often weight toward zero deviation, or add "first shot accuracy" where the spread shrinks after a pause.
- **Recoil as accumulating spread.** A real pistol's deviation grows shot over shot and recovers over time - the deviation field could be a running value fed by the same rng.
- **Hitscan versus projectile.** This tracer is decorative. `0x88` casts the shot into the world and finds what it hits; `0x89` spawns a moving projectile instead.
- **Pellets.** A shotgun is this same code asking for N deviations per press - the next lesson.
- **Determinism.** Seeding the rng from one number makes the whole spread sequence reproducible - essential for tests now and replays or networked lockstep later.
- **Presentation is derived.** The tracer restarts from a shot event and fades; nothing else owns it. Weapon animation, muzzle flash and sound all hang off the same event.

## Testing

`make test` runs `tests/pistol_test.c` against the real `pistol.c` (with `weapon.c` and `rng.c`):

- init loads the magazine, clears the trigger and the deviation
- semi-auto: a press fires, a held trigger does not, a release is not a shot, the next press fires - even after the cooldown ends while held
- cooldown: a press right after a shot is refused, and one after the cooldown is accepted
- 200 shots: every deviation is inside the spread, values occur on both sides of zero, and the sequence varies
- the shot direction keeps the aim's length, and the signed angle between the two is exactly the stored deviation
- an empty magazine refuses to fire

The semi-auto test is the core: it pins the edge rule in both directions - no repeat while held, no lost shot after release.

## Common mistakes

- **Using the held button directly.** Automatic fire from a semi-auto weapon.
- **Updating `held` only on successful shots.** A press during cooldown would not count as held, and the shot would fire when the cooldown ends.
- **Sampling spread before the fire check.** Wasted randomness and a deviation for a shot that did not happen.
- **Rotating the position instead of the direction.** The aim vector changes, the shooter does not move.
- **Applying spread to the drawing but not the shot.** The tracer lies about where the bullet went.
- **Restarting the tracer every frame.** It never fades - restart it on shots only.
- **Forgetting `pistol_update`.** The cooldown never ends and the weapon never reloads.
- **Sharing one rng across systems.** Order of calls changes the outcomes; give each system its own, seeded independently.

## Checkpoint

Before moving on, check that you can say yes to each line:

- One press gives one shot, however long you hold it.
- The HUD shows a new spread angle for every shot, never more than about 2.9 degrees (0.05 radians).
- The tracer starts at the muzzle and fades.
- `make test` ends without an assertion message.

## Exercises

1. Add recoil that grows the spread per shot and recovers over time.
2. Use a bell-shaped spread instead of uniform.
3. Shrink the spread after a pause (first-shot accuracy).
4. Fire two pellets per press and draw two tracers.
5. Animate the muzzle flash with frames driven by the FIRING timer.
6. Bloom the crosshair to show the current spread.
7. Record the seed and shots in a log and replay them exactly.
8. Alternate the tracer's origin between the left and right of the barrel.

## Answers

1. Keep a `bloom` value: add a little on every shot, subtract some every step, and stop at 0 and at a maximum. Use `PISTOL_SPREAD + bloom` as the range.
2. Average three calls of `rng_float`. The average is most often near 0.5, so after the mapping most shots land near the center.
3. Count the seconds since the last shot and use a smaller spread when the count is above, for example, 0.5.
4. Store two deviations and draw two lines. `0x83` does this with eight.
5. Frame = `(int)((1 - timer / fire_time) * frames)`, stopped at the last frame. Draw it only while the state is FIRING.
6. Draw the crosshair lines at a distance of `length * tan(spread)` from the center, where `length` is the tracer length.
7. Save the seed once and the step number of every press. Feeding the same presses into the same seed gives the same shots, because only real shots use a random number.
8. Keep a bool that flips on every shot and add or subtract a few pixels from the muzzle's x.

## What you learned

- Semi-automatic fire is edge detection on a held button, with the trigger memory updated every call.
- Spread is a bounded random rotation of the aim direction.
- Only successful shots should consume randomness.
- Composition keeps layers clean: the weapon owns timing, the pistol owns feel.
- A tracer is short-lived presentation state fed by a gameplay event.
- A seeded generator makes randomness testable and replayable.

## Next

[Lesson 0x83 - Shotgun](chapter-0x83-shotgun.md): the second gun - one press, many pellets, a wide cone of deviations.
