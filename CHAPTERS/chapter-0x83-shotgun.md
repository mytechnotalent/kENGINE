# Lesson 0x83 - Shotgun

> **Before you start:** [Lesson 0x82 - Pistol](chapter-0x82-pistol.md)
>
> **Goal:** generalize the pistol into a shotgun: one press fires **eight pellets**, each with its own random deviation inside a wide cone. The same trigger-edge rule, the same weapon base, a different feel built from data. The cone is tested; the demo draws eight tracers fanning out from the muzzle on every shot.
>
> **Files:** [`lessons/0x83-shotgun/`](../lessons/0x83-shotgun/)

Controls: `Space` or left click fires, `R` reloads, `Esc` exits.

By the end you will be able to explain how one shot becomes many rays, why the pellet deviations are sampled once per shot, how a capacity-fill function returns arrays, and how weapon feel comes from constants rather than new logic.

## What you need

- Lessons `0x82` (pistol) and `0x81` (weapon base) finished
- `clang-format` for the format check

## One press, many rays

The pistol sampled one deviation per shot. The shotgun samples one **per pellet**:

```c
static void scatter(shotgun_t *s) {
  for (int i = 0; i < SHOTGUN_PELLETS; ++i)
    s->deviations[i] = (rng_float(&s->rng) * 2.0f - 1.0f) * SHOTGUN_SPREAD;
}
```

- Each pellet draws its own number, so the pellets spread across the cone instead of stacking on one line.
- `SHOTGUN_SPREAD` is 0.18 radians against the pistol's 0.05 - the cone is wide because the constant says so.
- The deviations live in the gun's state, an array sized by `SHOTGUN_PELLETS`, so the shot's pattern can be inspected, drawn or tested after the fact.

The trigger logic is unchanged from `0x82`:

```c
bool shotgun_pull(shotgun_t *s, bool trigger) {
  bool pressed = trigger && !s->held;
  s->held = trigger;
  if (!pressed || !weapon_fire(&s->gun))
    return false;
  scatter(s);
  return true;
}
```

Edge detection, immediate `held` update, delegated fire, and scatter only on success. The shotgun adds pellets; it does not add a new trigger rule.

## Turning deviations into directions

```c
int shotgun_pellet_dirs(const shotgun_t *s, Vector2 aim, Vector2 *out,
                       int max) {
  int n = SHOTGUN_PELLETS < max ? SHOTGUN_PELLETS : max;
  for (int i = 0; i < n; ++i)
    out[i] = Vector2Rotate(aim, s->deviations[i]);
  return n;
}
```

This is a **capacity-fill** function: the caller supplies the buffer and its size, the function writes at most that many items and returns how many it wrote. The same shape as `trail_segments` in `0x7E` and every serialization or audio-mixing function that must never overflow a caller's array.

`n` is the smaller of the pellet count and the capacity, so a caller with room for three gets the first three pellets and no memory bugs. The function does not allocate, does not own the array, and cannot overflow it.

## The weapon base does the rest

```c
void shotgun_init(shotgun_t *s, unsigned seed) {
  weapon_init(&s->gun, SHOTGUN_MAG, SHOTGUN_FIRE, SHOTGUN_RELOAD);
  ...
}
```

The magazine of 6, the slow 0.7 s between shots and the 1.6 s reload are `0x81`'s state machine with shotgun numbers. Nothing in `weapon.c` knows which gun it drives:

- 12 rounds, fast, accurate - the pistol constants.
- 6 rounds, slow, wide - the shotgun constants.

That is the lesson of the block: behavior from rules, feel from data.

## Why a cone at all

A shotgun trades precision for coverage. Eight pellets that each can miss means:

- up close, most pellets connect - huge total damage;
- far away, the cone is wider than the target - most pellets miss.

That falloff emerges from geometry alone, before any damage code exists. The cone is also what the player reads: the tracer fan tells them instantly what the gun does. `0x88` will give each pellet a real ray; for now the directions are the whole story.

## The demo

Eight tracer lines per shot from the muzzle, a heavy recoil kick, a pump that slides with the kick, and a HUD with ammo, state, pellet count and the reload bar. Fire a few shells: the fan is visibly wider than the pistol's single line, and the tracers land scattered around the crosshair. Hold the trigger: one blast, then silence until you release.

## New words

| Word | Meaning |
| --- | --- |
| pellet | one projectile of a multi-shot blast |
| cone | the angular region the pellets cover |
| scatter | sampling each pellet's deviation |
| fan | the drawn spread of pellet tracers |
| pump | the slide action between shells |
| slug | a single solid projectile instead of pellets |
| choke | a narrowing of the cone |
| resample | draw new random values |
| capacity-fill | write at most `max` items, return the count |

## The code

```
src/
  main.c      <- entry point
  game.c      <- gun, crosshair and pellet tracers
  game.h
  shotgun.c   <- scatter and pellet directions
  shotgun.h
  weapon.c    <- the state machine, reused from 0x81
  weapon.h
  rng.c       <- the generator, reused from 0x0E
  rng.h
  ticker.c    <- the fixed-step clock, reused from 0x0B
  ticker.h
tests/
  shotgun_test.c <- init, semi-auto, scatter, no resample, pellet dirs, empty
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
// src/shotgun.h
#ifndef SHOTGUN_H
#define SHOTGUN_H

#include "raylib.h"
#include "rng.h"
#include "weapon.h"
#include <stdbool.h>

// Pellets per shot.
#define SHOTGUN_PELLETS 8
// Maximum spread in radians, each way.
#define SHOTGUN_SPREAD 0.18f
// Magazine and timings.
#define SHOTGUN_MAG 6
#define SHOTGUN_FIRE 0.7f
#define SHOTGUN_RELOAD 1.6f

/**
 * @brief A shotgun: a weapon plus a cone of pellet deviations
 */
typedef struct {
  weapon_t gun;                      // Ammo and timers.
  rng_t rng;                         // Spread source.
  bool held;                         // Trigger state at the last call.
  float deviations[SHOTGUN_PELLETS]; // Last shot's angles in radians.
} shotgun_t;

/**
 * @brief Load a fresh shotgun
 *
 * @param s shotgun
 * @param seed spread seed
 * @return none
 */
void shotgun_init(shotgun_t *s, unsigned seed);

/**
 * @brief Pull the trigger, firing only on the press edge
 *
 * A shot scatters every pellet's deviation.
 *
 * @param s shotgun
 * @param trigger true while the button is held
 * @return true when a shot happened
 */
bool shotgun_pull(shotgun_t *s, bool trigger);

/**
 * @brief Advance the weapon timers
 *
 * @param s shotgun
 * @param dt seconds since the last frame
 * @return none
 */
void shotgun_update(shotgun_t *s, float dt);

/**
 * @brief Rotate an aim direction once per pellet
 *
 * @param s shotgun
 * @param aim aim direction
 * @param out receives the pellet directions
 * @param max capacity of out
 * @return number of directions written
 */
int shotgun_pellet_dirs(const shotgun_t *s, Vector2 aim, Vector2 *out, int max);

#endif // SHOTGUN_H
```

```c
// src/shotgun.c
#include "shotgun.h"
#include "raymath.h"

void shotgun_init(shotgun_t *s, unsigned seed) {
  weapon_init(&s->gun, SHOTGUN_MAG, SHOTGUN_FIRE, SHOTGUN_RELOAD);
  rng_seed(&s->rng, seed);
  s->held = false;
  for (int i = 0; i < SHOTGUN_PELLETS; ++i)
    s->deviations[i] = 0.0f;
}

/**
 * @brief Sample one deviation for every pellet
 *
 * @param s shotgun
 * @return none
 */
static void scatter(shotgun_t *s) {
  for (int i = 0; i < SHOTGUN_PELLETS; ++i)
    s->deviations[i] = (rng_float(&s->rng) * 2.0f - 1.0f) * SHOTGUN_SPREAD;
}

bool shotgun_pull(shotgun_t *s, bool trigger) {
  bool pressed = trigger && !s->held;
  s->held = trigger;
  if (!pressed || !weapon_fire(&s->gun))
    return false;
  scatter(s);
  return true;
}

void shotgun_update(shotgun_t *s, float dt) { weapon_update(&s->gun, dt); }

int shotgun_pellet_dirs(const shotgun_t *s, Vector2 aim, Vector2 *out,
                        int max) {
  int n = SHOTGUN_PELLETS < max ? SHOTGUN_PELLETS : max;
  for (int i = 0; i < n; ++i)
    out[i] = Vector2Rotate(aim, s->deviations[i]);
  return n;
}
```

```c
// src/game.c
#include "game.h"
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"
#include "shotgun.h"
#include <math.h>

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Gun drawing size in pixels.
#define GUN_W 140
#define GUN_H 36
// Recoil decay per second.
#define KICK_DECAY 6.0f
// Tracer fade per second.
#define TRACER_FADE 6.0f
// Tracer length in pixels.
#define TRACER_LEN 500.0f

// The shotgun.
static shotgun_t shotgun;
// Recoil amount, 1 right after a shot.
static float kick;
// Tracer endpoints and their life.
static Vector2 tracer_to[SHOTGUN_PELLETS];
static int tracer_count;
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
  return (Vector2){SCREEN_W / 2.0f, SCREEN_H - GUN_H + kick * 14.0f};
}

/**
 * @brief Where shots leave the barrel
 *
 * @param none
 * @return screen position
 */
static Vector2 muzzle(void) {
  Vector2 a = gun_anchor();
  return (Vector2){a.x, a.y - 30.0f};
}

/**
 * @brief Sample the pellet directions into the tracer endpoints
 *
 * @param none
 * @return none
 */
static void load_pellets(void) {
  Vector2 dirs[SHOTGUN_PELLETS];
  tracer_count =
      shotgun_pellet_dirs(&shotgun, (Vector2){0, -1}, dirs, SHOTGUN_PELLETS);
  for (int i = 0; i < tracer_count; ++i)
    tracer_to[i] = Vector2Add(muzzle(), Vector2Scale(dirs[i], TRACER_LEN));
}

/**
 * @brief Fire on the trigger edge and start the pellet tracers
 *
 * @param none
 * @return none
 */
static void shoot(void) {
  bool held = IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsKeyDown(KEY_SPACE);
  if (!shotgun_pull(&shotgun, held))
    return;
  kick = 1.0f;
  tracer_life = 1.0f;
  load_pellets();
}

/**
 * @brief Decay the recoil and the tracers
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
    weapon_reload(&shotgun.gun);
}

/**
 * @brief Advance the shotgun and the fading visuals one step
 *
 * @param none
 * @return none
 */
static void tick(void) {
  shotgun_update(&shotgun, TICK_DT);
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
 * @brief Draw every pellet trace while it lives
 *
 * @param none
 * @return none
 */
static void draw_tracers(void) {
  if (tracer_life <= 0.0f)
    return;
  for (int i = 0; i < tracer_count; ++i)
    DrawLineEx(muzzle(), tracer_to[i], 2.0f, Fade(YELLOW, tracer_life));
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
 * @brief Draw the body, barrel, pump and flash
 *
 * @param a anchor position
 * @return none
 */
static void draw_body(Vector2 a) {
  DrawRectangle((int)(a.x - GUN_W / 2.0f), (int)a.y, GUN_W, GUN_H, MAROON);
  DrawRectangle((int)a.x - 10, (int)a.y - 30, 20, 30, MAROON);
  DrawRectangle((int)(a.x - GUN_W / 2.0f + kick * 16.0f), (int)a.y + 4, 40, 14,
                DARKBROWN);
  if (shotgun.gun.state == WEAPON_FIRING)
    DrawCircleV(muzzle(), 6.0f + kick * 10.0f, YELLOW);
}

/**
 * @brief Draw the gun body, barrel and the sliding pump
 *
 * @param none
 * @return none
 */
static void draw_gun(void) { draw_body(gun_anchor()); }

/**
 * @brief Draw the ammo, state and pellet line
 *
 * @param none
 * @return none
 */
static void draw_ammo(void) {
  const char *names[] = {"ready", "firing", "reloading"};
  DrawText(TextFormat("ammo %d / %d  %s  pellets %d", weapon_ammo(&shotgun.gun),
                      shotgun.gun.mag, names[shotgun.gun.state],
                      SHOTGUN_PELLETS),
           10, 10, 16, DARKGRAY);
}

/**
 * @brief Draw the reload progress bar while reloading
 *
 * @param none
 * @return none
 */
static void draw_reload_bar(void) {
  if (shotgun.gun.state != WEAPON_RELOADING)
    return;
  float done = 1.0f - shotgun.gun.timer / shotgun.gun.reload_time;
  DrawRectangle(10, 52, (int)(200 * done), 6, MAROON);
}

/**
 * @brief Draw the ammo, the state and the reload bar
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
 * @brief Draw the tracers, the crosshair and the gun
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  draw_tracers();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x83: Shotgun");
  shotgun_init(&shotgun, 1);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x83-shotgun
make run
```

Fire once: eight tracers fan out from the muzzle. Compare with `0x82`'s single line - same code shape, different constants, completely different feel. The slow fire rate and six-shell magazine make each shot feel heavy.

## Line by line

### `shotgun_t`

A weapon, an rng, the trigger memory and the last shot's per-pellet deviations. The pattern is the pistol's with an array where the pistol had one float.

### `shotgun_init`

Configure the weapon with shotgun numbers, seed the spread, clear the trigger, zero the cone.

### `scatter`

One rng draw per pellet, each mapped to `[-SPREAD, +SPREAD]`. The cone exists because this loop runs eight times.

### `shotgun_pull`

The unchanged `0x82` edge rule, then scatter on success.

### `shotgun_update`

Delegate the timers to the weapon base.

### `shotgun_pellet_dirs`

The capacity-fill: clamp the count to the caller's buffer, rotate the aim once per pellet, return how many were written.

### The demo

`gun_anchor` and `muzzle` place the gun, `load_pellets` fills the tracer endpoints through the capacity-fill API, `shoot` connects the trigger to the shotgun and starts the visual, `update` advances timers and fades, and the drawing functions render the fan, the crosshair, the gun and the HUD.

### The fixed step

`ticker` is the clock from `0x0B`. Every frame hands its `GetFrameTime()` to `ticker_update`, which answers how many steps of 1/60 second are due, and `update` calls `tick` that many times. A frame of 0.034 s gives two steps (2/60 = 0.0333) and keeps the last 0.0007 s for the next frame. After a long stall `MAX_TICKS` stops at five steps and drops the rest, so nothing jumps ahead.

## Under the hood

- **Per-pellet hitscan.** In `0x88` each pellet becomes its own ray and its own hit; damage is summed over hits. The cone this lesson draws becomes the hit pattern.
- **Capacity-fill APIs.** Caller buffer plus max plus a returned count is the C idiom for "I produce an unknown number of items" - it appears again in audio mixing, serialization and batching.
- **Distribution shape.** Uniform angles make a rectangular fan; center-weighted sampling makes the edges rarer, which is how real shot patterns look. A choke is the same code with a smaller constant.
- **Damage falloff.** Distance-based damage per pellet is what turns the geometric cone into the classic shotgun curve - lethal close, harmless far.
- **Data-driven feel.** Nothing in `shotgun.c` knows it is a shotgun; the constants and the pellet count do. `0x81`'s table idea extends to a whole arsenal.
- **Performance.** Pellet count times fire rate bounds the rays per second - tiny now, meaningful with many enemies.
- **Determinism.** One seed reproduces the whole cone sequence, so a replay of a shotgun fight is exact.
- **Slug mode.** One pellet, tiny spread, different damage - the same struct with different numbers, which is the exercise that proves the point.

## Testing

`make test` runs `tests/shotgun_test.c` against the real `shotgun.c` (with `weapon.c` and `rng.c`):

- init loads the magazine and clears the trigger and cone
- semi-auto: one shot per press, none while held, none after the cooldown while still held, and a new press fires
- one shot fills all eight deviations inside the cone and they are not all equal
- holding the trigger does not resample the cone
- pellet directions are unit length, each one turned by exactly its stored deviation, all eight returned, and a capacity of three returns three
- an empty magazine refuses to fire

The pellet-direction test is the core: it checks the capacity-fill contract and the geometry in one run.

## Common mistakes

- **One deviation shared by all pellets.** Eight copies of one ray.
- **Resampling every frame.** The cone changes while the trigger is held.
- **Forgetting the `held` update before the fire check.** Lost releases and phantom shots.
- **Writing `max` items when fewer pellets exist.** Read past the deviations array.
- **Not clamping to `max`.** Buffer overflow in the caller.
- **Reusing the pistol's spread constant.** The guns stop feeling different.
- **Not advancing the weapon timers.** Cooldown and reload never finish.
- **Drawing every tracer from the crosshair.** The muzzle is where the shot starts.

## Checkpoint

Before moving on, check that you can say yes to each line:

- One press draws eight tracers, and holding the button adds no more.
- Two shots in a row draw two different fans.
- The gun refuses to fire again for 0.7 s.
- Six shots empty the magazine.

## Exercises

1. Add a choke toggle that halves the spread.
2. Weight the deviations toward the center instead of uniform.
3. Add a slug mode: one pellet, tight spread, different tracer color.
4. Draw a hit marker where each pellet would land on a target board.
5. Add a pump animation timed between shots.
6. Add recoil that shakes the crosshair by the last cone's mean.
7. Log the seed and shots and replay a fight exactly.
8. Compare 4, 8 and 16 pellets for feel and cost.

## Answers

1. Keep a `float choke` of 1.0 or 0.5 and multiply it into the angle in `scatter`.
2. Average two or three random numbers for each pellet before mapping to the cone.
3. Give the shotgun a pellet count field. A slug uses 1 pellet and a spread near 0; the loops then run to the field instead of the constant.
4. Follow each direction from the muzzle until it reaches the board's y and draw a small circle there. The factor is `(board_y - muzzle_y) / dir.y`.
5. Use the FIRING timer: the pump goes back in the first half of the cooldown and forward in the second half.
6. Add up the eight deviations, divide by 8 and shift the crosshair by the mean times a pixel factor for a few frames.
7. Save the seed and the step number of each press, as in `0x82`. One shot uses eight random numbers, so the order must stay the same.
8. The cost grows with the count: 16 pellets are 16 rays in `0x88`. Four look like single lines, eight like a cloud.

## What you learned

- A multi-shot weapon is the single-shot rule repeated per pellet.
- Sampling happens once per shot, from stored state.
- Capacity-fill functions hand arrays out safely.
- Weapon feel comes from constants and pellet counts, not new logic.
- A cone trades precision for coverage, and that geometry is the shotgun's identity.
- The same edge and timer rules scale from a pistol to a shotgun unchanged.

## Next

[Lesson 0x84 - Weapon View Bob](chapter-0x84-weapon-view-bob.md): the gun stops being a fixed picture - it sways with movement and settles when you stop, the first step toward a living first-person weapon.
