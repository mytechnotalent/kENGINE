# Lesson 0x7F - Particle Pool Revisit

> **Before you start:** [Lesson 0x7E - Particle Trails](chapter-0x7E-particle-trails.md)
>
> **Goal:** put the block together. A pool of particles, an emitter feeding it at a **rate** with a fractional accumulator, a shape switch for drawing and a ribbon behind the moving source - the ideas of `0x37`, `0x7C`, `0x7D` and `0x7E` in one system. Emission by elapsed time rather than per frame is tested; the demo runs the full fountain.
>
> **Files:** [`lessons/0x7F-particle-pool-revisit/`](../lessons/0x7F-particle-pool-revisit/)

Controls: `1` point, `2` streak, `3` ring, `M` lets the source follow the mouse, `Esc` exits.

By the end you will be able to explain rate-based emission and its accumulator, why it is frame-rate independent, how a pool stores and culls particles, and how the four particle lessons compose. This closes block 16 - and crosses the halfway point of the book.

## What you need

- Lessons `0x37` (particles), `0x7C` (emitters), `0x7D` (shapes) and `0x7E` (trails) finished
- `clang-format` for the format check

## The pool, revisited

`0x37` built a pool with a per-frame spawn. That is a bug in disguise: at 120 FPS you spawn twice as many particles per second as at 60. This lesson fixes it with the accumulator from `0x0B`:

```c
int psys_emit(psys_t *p, float rate, float dt, const emitter_t *e, rng_t *r) {
  p->pending += rate * dt;
  int n = 0;
  for (; p->pending >= 1.0f && spawn(p, e, r); ++n)
    p->pending -= 1.0f;
  return n;
}
```

- `pending` holds fractional particles owed: at 120 per second and a 16 ms frame, `pending` grows by ~1.9 and two spawn.
- Whole particles are removed as they spawn; the remainder **carries** to the next frame. Over a second, the total is `rate` regardless of frame rate.
- The loop stops when the pool is full, and the debt stays - when slots free, it catches up. That can produce a burst after a long stall; clamping `pending` is the usual guard (an exercise).

This is exactly the fixed-timestep accumulator applied to spawning, and the test checks both the steady rate and the frame-rate independence (two half-second calls equal one one-second call).

## The pool

```c
typedef struct {
  psys_particle_t parts[PSYS_MAX]; // Slots.
  int live;                      // Alive.
  float pending;                 // Fractional emission debt.
} psys_t;
```

- **Spawn** takes the next slot at `live` and increments - no search, because slots are kept dense.
- **Cull** scans backward and fills a dead slot with the last live particle (`swap-remove`), decrementing `live`. O(1) per removal, order lost, which particles do not mind.
- **Step** applies gravity and drag, integrates, ages.

```c
static void step(psys_particle_t *q, float dt, Vector2 g, float drag) {
  q->vel = Vector2Add(Vector2Scale(q->vel, 1.0f - drag * dt), Vector2Scale(g, dt));
  q->pos = Vector2Add(q->pos, Vector2Scale(q->vel, dt));
  q->life -= dt;
}
```

The drag line is the frame-rate-dependent approximation; the exponential form from `0x37` is more correct.

## Spawning from the emitter

```c
spawned_t s = emit_one(e, r);
psys_particle_t *q = &p->parts[p->live++];
*q = (psys_particle_t){s.pos, s.vel, PART_LIFE, PART_LIFE};
```

The emitter (`0x7C`) decides position and initial velocity; the pool stores life. The two are independent: swap the emitter for a torch or an explosion and the pool does not know.

## Drawing

```c
pdraw_t d = shape_of(shape, q->pos, q->vel, 8.0f, q->life / q->max);
Color c = Fade(MAROON, d.alpha);
```

`life / max` normalizes remaining life to `0..1` for the shape function (`0x7D`), which then chooses dot, streak or ring geometry, and the primitive switch draws it. The pool holds state; drawing interprets it.

## The frame

```
emit(rate * dt) -> update(gravity, drag) -> draw(every live particle)
```

Order matters: emit before update so new particles get one step of motion, and draw last. All three run every frame; the pool is the only state.

## The demo

A fountain at `(400, 320)` aiming up, 120 particles per second, gravity and drag, with `1`/`2`/`3` switching the drawing shape and the live count in the HUD. Press `M` and the source follows the mouse, with a blue ribbon behind it. Particles already in the air are not dragged along: each one got its position when it was born. It is the block's features in one window: emission, simulation, appearance and trails.

## New words

| Word | Meaning |
| --- | --- |
| emission rate | particles per second |
| accumulator | leftover fraction carried between frames |
| pool | fixed array of reusable slots |
| dense range | live particles packed at the front |
| swap-remove | O(1) deletion by moving the last element |
| spawn debt | fractional particles owed |
| burst | several particles in one frame |
| drag | velocity decay |
| normalized life | remaining over total |

## The code

```
src/
  main.c      <- entry point
  game.c      <- fountain and shape switch
  game.h
  psys.c      <- pool, emission and update
  psys.h
  emitter.c   <- spawn shaping, reused from 0x7C
  emitter.h
  pshape.c    <- draw geometry, reused from 0x7D
  pshape.h
  trail.c     <- path of the source, reused from 0x7E
  trail.h
  rng.c       <- the generator, reused from 0x0E
  rng.h
tests/
  psys_test.c <- init, rate, fps independence, capacity, spawn data, update
```

`emitter`, `pshape`, `trail` and `rng` are identical to their lessons and are not repeated here.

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
// src/psys.h
#ifndef PSYS_H
#define PSYS_H

#include "emitter.h"
#include "raylib.h"
#include "rng.h"

// Maximum particles.
#define PSYS_MAX 256

/**
 * @brief One simulated particle
 */
typedef struct {
  Vector2 pos; // Center.
  Vector2 vel; // Velocity.
  float life;  // Seconds left.
  float max;   // Starting life.
} psys_particle_t;

/**
 * @brief A pool plus an emission debt
 */
typedef struct {
  psys_particle_t parts[PSYS_MAX]; // Slots.
  int live;                        // Alive.
  float pending;                   // Fractional emission debt.
} psys_t;

/**
 * @brief Empty the pool
 *
 * @param p system
 * @return none
 */
void psys_init(psys_t *p);

/**
 * @brief Emit particles at a rate
 *
 * The fractional remainder carries to the next call, so the count depends on
 * elapsed time, not frame rate.
 *
 * @param p system
 * @param rate particles per second
 * @param dt seconds since the last call
 * @param e emitter
 * @param r random generator
 * @return number spawned
 */
int psys_emit(psys_t *p, float rate, float dt, const emitter_t *e, rng_t *r);

/**
 * @brief Move, age and cull the particles
 *
 * @param p system
 * @param dt seconds since the last frame
 * @param gravity acceleration
 * @param drag fraction of velocity lost per second
 * @return none
 */
void psys_update(psys_t *p, float dt, Vector2 gravity, float drag);

#endif // PSYS_H
```

```c
// src/psys.c
#include "psys.h"
#include "raymath.h"

// Life given to each emitted particle in seconds.
#define PART_LIFE 1.5f

void psys_init(psys_t *p) {
  p->live = 0;
  p->pending = 0.0f;
}

/**
 * @brief Spawn one particle from the emitter
 *
 * @param p system
 * @param e emitter
 * @param r random generator
 * @return true when spawned
 */
static bool spawn(psys_t *p, const emitter_t *e, rng_t *r) {
  if (p->live >= PSYS_MAX)
    return false;
  spawned_t s = emit_one(e, r);
  psys_particle_t *q = &p->parts[p->live++];
  *q = (psys_particle_t){s.pos, s.vel, PART_LIFE, PART_LIFE};
  return true;
}

int psys_emit(psys_t *p, float rate, float dt, const emitter_t *e, rng_t *r) {
  p->pending += rate * dt;
  int n = 0;
  for (; p->pending >= 1.0f && spawn(p, e, r); ++n)
    p->pending -= 1.0f;
  return n;
}

/**
 * @brief One integration step of a particle
 *
 * @param q particle
 * @param dt seconds
 * @param g gravity
 * @param drag fraction lost per second
 * @return none
 */
static void step(psys_particle_t *q, float dt, Vector2 g, float drag) {
  q->vel =
      Vector2Add(Vector2Scale(q->vel, 1.0f - drag * dt), Vector2Scale(g, dt));
  q->pos = Vector2Add(q->pos, Vector2Scale(q->vel, dt));
  q->life -= dt;
}

/**
 * @brief Remove dead particles by swapping the last live one in
 *
 * @param p system
 * @return none
 */
static void cull(psys_t *p) {
  for (int i = p->live - 1; i >= 0; --i)
    if (p->parts[i].life <= 0.0f)
      p->parts[i] = p->parts[--p->live];
}

void psys_update(psys_t *p, float dt, Vector2 gravity, float drag) {
  for (int i = 0; i < p->live; ++i)
    step(&p->parts[i], dt, gravity, drag);
  cull(p);
}
```

```c
// src/game.c
#include "game.h"
#include "pshape.h"
#include "psys.h"
#include "trail.h"
#include "raylib.h"

// Emission rate per second.
#define RATE 120.0f
// Gravity and drag.
#define GRAVITY 220.0f
#define DRAG 0.6f
// Least distance between trail points, and the ribbon width.
#define TRAIL_STEP 8.0f
#define TRAIL_W 10.0f

// The particle system.
static psys_t pool;
// Random generator.
static rng_t rng;
// The emitter.
static emitter_t em = {{400, 320}, SHAPE_POINT, {80, 40},
                       220.0f,     0.7f,        {0, -1}};
// Path of the source while it follows the mouse.
static trail_t trail;
static bool follow;
// Drawing kind.
static pshape_t shape = PS_POINT;

/**
 * @brief Emit and simulate one frame
 *
 * @param dt seconds
 * @return none
 */
static void simulate(float dt) {
  psys_emit(&pool, RATE, dt, &em, &rng);
  psys_update(&pool, dt, (Vector2){0, GRAVITY}, DRAG);
}

/**
 * @brief Read the shape keys
 *
 * @param none
 * @return none
 */
static void read_shape(void) {
  if (IsKeyPressed(KEY_ONE))
    shape = PS_POINT;
  if (IsKeyPressed(KEY_TWO))
    shape = PS_STREAK;
  if (IsKeyPressed(KEY_THREE))
    shape = PS_RING;
}

/**
 * @brief Let the source follow the mouse and remember its path
 *
 * @param none
 * @return none
 */
static void move_source(void) {
  if (IsKeyPressed(KEY_M)) {
    follow = !follow;
    trail_init(&trail);
  }
  if (follow)
    em.pos = GetMousePosition(), trail_push_if(&trail, em.pos, TRAIL_STEP);
}

/**
 * @brief Advance one frame: source, simulation and keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  move_source();
  simulate(dt);
  read_shape();
}

/**
 * @brief Draw a pose with the primitive its shape needs
 *
 * @param shape drawing kind
 * @param d pose
 * @param c color
 * @return none
 */
static void draw_pose(pshape_t shape, pdraw_t d, Color c) {
  if (shape == PS_STREAK)
    DrawLineEx(d.a, d.b, d.radius, c);
  else if (shape == PS_RING)
    DrawCircleLines((int)d.a.x, (int)d.a.y, d.radius, c);
  else
    DrawCircleV(d.a, d.radius, c);
}

/**
 * @brief Draw one particle with the current shape
 *
 * @param q particle
 * @return none
 */
static void draw_one(const psys_particle_t *q) {
  pdraw_t d = shape_of(shape, q->pos, q->vel, 8.0f, q->life / q->max);
  draw_pose(shape, d, Fade(MAROON, d.alpha));
}

/**
 * @brief Draw every live particle
 *
 * @param none
 * @return none
 */
static void draw_all(void) {
  for (int i = 0; i < pool.live; ++i)
    draw_one(&pool.parts[i]);
}

/**
 * @brief Draw the ribbon behind the source
 *
 * @param none
 * @return none
 */
static void draw_trail(void) {
  seg_t segs[TRAIL_MAX];
  int n = trail_segments(&trail, segs, TRAIL_MAX);
  for (int i = 0; i < n; ++i)
    DrawLineEx(segs[i].p0, segs[i].p1, TRAIL_W * segs[i].alpha,
               Fade(DARKBLUE, segs[i].alpha));
}

/**
 * @brief Draw the counters and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("live %d / %d", pool.live, PSYS_MAX), 10, 10, 16,
           DARKGRAY);
  DrawText("1 point  2 streak  3 ring  M follow mouse  Esc quit", 10, 30, 16,
           GRAY);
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
  draw_trail();
  draw_all();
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
 * @brief Open the window and start the pool
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x7F: Pool Revisit");
  psys_init(&pool), trail_init(&trail);
  rng_seed(&rng, 1);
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
cd lessons/0x7F-particle-pool-revisit
make run
```

A steady fountain at 120 particles per second, with shape switching and the live count.

## Line by line

### `psys_particle_t` and `psys_t`

Position, velocity and life per particle; the pool array, the live count and the emission debt.

### `psys_init`

Empty, no debt.

### `spawn`

Capacity check, emitter sample, store at `live`, increment. The dense range is the invariant.

### `psys_emit`

Add `rate * dt`, spawn whole particles, subtract each, carry the rest. The `for` with an empty init reads as "while due and room, counting".

### `step`

Gravity and drag on velocity, velocity on position, age. The inner loop of every particle system.

### `cull`

Backward swap-remove - filling holes with the last live element.

### `psys_update`

Step every live particle, then cull once. Culling after the loop is cheaper than checking each.

### `emitter_t em` in the game

The source, shape, size, speed, spread and direction - all from `0x7C`.

### `move_source`

`M` switches between a fixed source and the mouse and starts a fresh trail. While following, the emitter's `pos` is the mouse position, and `trail_push_if` stores it when it is at least 8 pixels from the last point.

### `draw_trail`

The ribbon of `0x7E`: one line per segment, thin and pale at the old end.

### `update`

Move the source, emit by rate, simulate, then shape keys.

### `draw_one`

Normalized life into `shape_of` (`0x7D`), color faded by alpha, primitive by shape.

### `draw_all`, `draw_hud`, `draw`, `loop`, `game_run`

The rest of the frame.

## Under the hood

- **The accumulator generalizes.** The same `pending += rate * dt; while (pending >= 1) ...` pattern drives fixed-timestep simulation (`0x0B`), audio buffering and animation timing - anywhere a continuous quantity produces discrete events.
- **Frame-rate independence.** The test proves two half-second calls equal one one-second call. A per-frame spawn would fail it at different frame rates.
- **Bursts after stalls.** Debt accumulates while the pool is full or the frame is long, then spawns a burst. Clamping the debt trades exactness for smoothness.
- **Bounce and drag order.** Velocity before position is semi-implicit Euler - stable for gravity at these steps.
- **Swap-remove.** Dense storage with O(1) deletes; the cost is unordered particles, irrelevant unless you index by identity.
- **Pool sizing.** `PSYS_MAX` bounds memory and work; victims or quality settings change it.
- **GPU particles.** The same emit/update becomes buffers and a compute or vertex shader; drawing becomes instanced quads.
- **Lifetime curves.** Size, color and velocity over life are functions of `life / max` - the normalized value this lesson passes to `shape_of`.
- **The block in one window.** Emitter + pool + shapes + trail = `0x7C` + `0x37` + `0x7D` + `0x7E`. None of the four modules had to change to work together.

## Testing

`make test` runs `tests/psys_test.c` against the real `psys.c` (with `emitter.c` and `rng.c`):

- a new pool is empty
- ten calls of 10 per second at 0.1 s give exactly ten particles
- two 0.5 s calls and one 1.0 s call at 5 per second both give five
- emission stops at `PSYS_MAX`, then reports zero
- spawned particles take the emitter's position and speed
- updating moves particles and eventually frees them all

The frame-rate test is the lesson's core, and the capacity test pins the dense range.

## Common Mistakes

- **Spawning per frame.** Rate must be time-based.
- **Dropping the fraction.** Short frames would never spawn.
- **Not stopping at capacity.** Overflow.
- **Culling with a forward loop and shift.** Use swap-remove.
- **Integrating position before velocity.** Different (less stable) scheme.
- **Forgetting to age particles.** They never die.
- **Resetting `pending` each frame.**
- **Drawing dead slots.** Only `0..live-1`.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The live count rises and then stays nearly the same.
- The frame rate does not matter: with `SetTargetFPS(30)` the live count settles at the same number.
- `M` makes the source follow the mouse and draws a blue ribbon behind it.
- `make test` passes.

## Exercises

1. Clamp the spawn debt to avoid post-stall bursts.
2. Use the exponential drag instead of `1 - drag*dt`.
3. Add per-particle color from a ramp.
4. Vary lifetime per particle.
5. Move the update to a fixed timestep and compare.
6. Add a second emitter into the same pool.
7. Draw with instances instead of per-particle calls.
8. Profile with 1000 particles.

## Answers

1. After adding `rate * dt`, limit it: `p->pending = fminf(p->pending, rate * 0.1f)`. A stall then causes at most a tenth of a second of particles at once.
2. Use `expf(-drag * dt)` as the factor. It never becomes negative, whatever `dt` is.
3. Mix with `ColorLerp(end, start, q->life / q->max)` in `draw_one`.
4. In `spawn` multiply the lifetime by `0.7f + 0.6f * rng_float(r)` and store it in both `life` and `max`.
5. Call `psys_emit` and `psys_update` with 1/60 from an accumulator. Two runs with the same seed then match exactly, whatever the display does.
6. `pending` belongs to an emitter and not to the pool. Move it into its own struct, or the two rates get mixed.
7. Draw one mesh with `DrawMeshInstanced` and an array of matrices, one per live particle.
8. Set `PSYS_MAX` to 1000 and the rate high enough to fill it, then compare `GetFrameTime()` with and without `draw_all`.

## What you learned

- Emission should be rate-based with a carried fraction, not per frame.
- The accumulator makes particle counts frame-rate independent.
- A dense pool with swap-remove is the simple, fast storage.
- The emitter, pool, shape and trail functions are independent and compose.
- Integration order matters for stability.
- Capacity bounds the system, and leftover debt has consequences.

## Next

[Lesson 0x80 - Player Controller](chapter-0x80-player-controller.md): walking, stepping up and jumping against a map of heights, the start of block 17.
