# Lesson 0x37 - Particles

> **Before you start:** [Lesson 0x36 - Pathfinding](chapter-0x36-pathfinding.md)
>
> **Goal:** manage hundreds of short-lived effects in a fixed pool: spawn, age, apply gravity and drag, recycle dead slots, fade by remaining life. The pool logic is pure and tested; the demo emits a fountain under the mouse.
>
> **Files:** [`lessons/0x37-particles/`](../lessons/0x37-particles/)

Controls: move the mouse to move the fountain, `R` clears, `Esc` exits.

By the end you will be able to explain why particles use pools, how a round-robin free-slot search works, why fading needs the starting life, why drag must be exponential to be frame-rate independent, and how emission rate is accumulated.

## What you need

- Lesson `0x36` finished
- `clang-format` for the format check

## What a particle system is

Particles are many small, similar, short-lived things: sparks, smoke, blood, dust, muzzle flashes, magic. Each one is simple; there are hundreds; they die quickly and new ones replace them.

The requirements:

- **Spawn fast**, in bursts of dozens per frame.
- **Update cheap**, every frame, for every one.
- **Recycle**, because memory must not grow as effects come and go.
- **Cap**, because a runaway emitter must not eat the machine.
- **Fade**, so death is not a pop.

That is a pool with a fixed capacity, not a growable container.

## The pool

```c
typedef struct {
  particle_t items[PART_MAX]; // Slots.
  int live;                  // Alive particles.
  int cursor;                // Round-robin search start.
} pool_t;
```

Each slot has an `alive` flag. Spawning searches for a free slot starting at `cursor`, wraps around, and advances `cursor` past the one it used. This spreads allocation across the array instead of always hammering slot 0, and when many particles die together the recent slots are reused.

```
slots: [ A ][ A ][ _ ][ A ][ _ ][ _ ]
                    ^ cursor
next spawn takes 2, cursor becomes 3
```

When the pool is full, `pool_spawn` returns `false`. The alternative is to steal the oldest particle, which looks better for continuous effects but requires knowing which is oldest. Refusing is the honest default; the demo stops emitting.

## One particle

```c
typedef struct {
  Vector2 pos;    // Center in screen pixels.
  Vector2 vel;    // Velocity in pixels per second.
  float life;     // Seconds left.
  float max_life; // Starting life.
  float size;     // Radius in pixels.
  Color color;    // Fill color.
  bool alive;     // Slot in use.
} particle_t;
```

`max_life` exists only so drawing can fade: `alpha = life / max_life` goes 1 to 0. Without the initial value you would not know how faded a particle is.

## The update

```c
q->life -= dt;
p->live -= !(q->alive = q->life > 0.0f);
q->vel = Vector2Scale(Vector2Add(q->vel, Vector2Scale(gravity, dt)),
                      expf(-drag * dt));
q->pos = Vector2Add(q->pos, Vector2Scale(q->vel, dt));
```

Four steps per particle:

1. Age it.
2. Mark dead when the life runs out, decrementing the live count exactly once.
3. Accelerate by gravity and decay by drag.
4. Integrate position.

The one dense line is step 2: the assignment sets `alive`, and `!(...)` is 1 when it has died, subtracted from the count. Splitting it costs lines, and the pool has a strict line budget.

## Why drag is exponential

```c
vel *= 1.0f - drag * dt;   // frame-rate dependent
vel *= expf(-drag * dt);   // frame-rate independent
```

The first version depends on how many times it runs: at 120 FPS it multiplies twice as often as at 60, so particles slow down twice as fast. `expf(-drag*dt)` composes correctly: two half-second steps give `exp(-drag*1)` exactly like one one-second step. It is the same argument as `0x29`'s smoothing, applied to velocity.

Read the number as a *rate*, not as a percentage. The demo's drag of 0.4 does not remove 40% per second. After one second `exp(-0.4) = 0.67` of the speed is left, so 33% is gone; after two seconds `exp(-0.8) = 0.45` is left.

Gravity `vel += g*dt` is already correct because acceleration is linear in time.

## Emission rate

```c
emit_timer += dt;
while (emit_timer >= 1.0f / RATE) {
  emit_timer -= 1.0f / RATE;
  spawn_one(GetMousePosition());
}
```

Accumulate time and spend it one particle at a time. At 120 particles per second and 60 FPS, two per frame. The leftover carries, so the rate does not depend on the frame rate - the accumulator from `0x0B` and `0x2B` again.

## Randomness

Velocity is a random upward spread and the size varies, while color and lifetime are the same for every particle here. Randomness comes from raylib's `GetRandomValue`; `0x0E` builds a seedable generator when determinism matters (replays, tests).

## The demo

A fountain at the mouse: 120 particles per second, launched up and sideways, pulled down by 300 px/s² gravity, slowed by drag, fading over 1.2 seconds, recycled through a 512-slot pool. `R` empties the pool; watch the live count in the HUD.

## New words

| Word | Meaning |
| --- | --- |
| particle | one short-lived effect element |
| pool | fixed set of reusable slots |
| spawn | take a free slot and initialize it |
| recycle | reuse a dead slot |
| round-robin | search starting where the last one ended |
| lifetime | seconds a particle lives |
| fade | alpha proportional to remaining life |
| emitter | code that creates particles |
| emission rate | particles per second |
| drag | how quickly velocity fades, as a rate per second |
| additive blending | colors add, for sparks and glows |

## The code

```
src/
  main.c      <- entry point
  game.c      <- fountain, emission and drawing
  game.h
  particles.c <- pool, spawn, update and draw
  particles.h
tests/
  particles_test.c <- init, spawn, full, update, drag, expire, reuse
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
// src/particles.h
#ifndef PARTICLES_H
#define PARTICLES_H

#include "raylib.h"
#include <stdbool.h>

// Maximum particles in one pool.
#define PART_MAX 512

/**
 * @brief One particle
 */
typedef struct {
  Vector2 pos;    // Center in screen pixels.
  Vector2 vel;    // Velocity in pixels per second.
  float life;     // Seconds left.
  float max_life; // Starting life.
  float size;     // Radius in pixels.
  Color color;    // Fill color.
  bool alive;     // Slot in use.
} particle_t;

/**
 * @brief A fixed pool of particles
 */
typedef struct {
  particle_t items[PART_MAX]; // Slots.
  int live;                   // Alive particles.
  int cursor;                 // Round-robin search start.
} pool_t;

/**
 * @brief Empty the pool
 *
 * @param p pool
 * @return none
 */
void pool_init(pool_t *p);

/**
 * @brief Put one particle in a free slot
 *
 * @param p pool
 * @param proto particle to copy, its alive flag is overwritten
 * @return false when the pool is full
 */
bool pool_spawn(pool_t *p, particle_t proto);

/**
 * @brief Age and move every live particle
 *
 * @param p pool
 * @param dt seconds since the last frame
 * @param gravity acceleration in pixels per second squared
 * @param drag slowing rate per second, 0 for none
 * @return none
 */
void pool_update(pool_t *p, float dt, Vector2 gravity, float drag);

/**
 * @brief Draw every live particle, faded by its remaining life
 *
 * @param p pool
 * @return none
 */
void pool_draw(const pool_t *p);

/**
 * @brief Number of live particles
 *
 * @param p pool
 * @return count
 */
int pool_live(const pool_t *p);

#endif // PARTICLES_H
```

```c
// src/particles.c
#include "particles.h"
#include "raymath.h"
#include <math.h>
#include <string.h>

void pool_init(pool_t *p) { memset(p, 0, sizeof(*p)); }

/**
 * @brief Next free slot, searching round-robin
 *
 * @param p pool
 * @return slot index, or -1 when full
 */
static int find_slot(pool_t *p) {
  int i = p->cursor;
  for (int k = 0; k < PART_MAX; ++k)
    if (!p->items[(i + k) % PART_MAX].alive)
      return p->cursor = (i + k + 1) % PART_MAX, (i + k) % PART_MAX;
  return -1;
}

bool pool_spawn(pool_t *p, particle_t proto) {
  int i = find_slot(p);
  if (i < 0)
    return false;
  p->items[i] = proto, p->items[i].alive = true;
  ++p->live;
  return true;
}

/**
 * @brief Age and move one particle
 *
 * @param q particle
 * @param p pool it belongs to
 * @param dt seconds since the last frame
 * @param gravity acceleration
 * @param drag slowing rate per second, 0 for none
 * @return none
 */
static void step(particle_t *q, pool_t *p, float dt, Vector2 gravity,
                 float drag) {
  q->life -= dt;
  p->live -= !(q->alive = q->life > 0.0f);
  q->vel = Vector2Scale(Vector2Add(q->vel, Vector2Scale(gravity, dt)),
                        expf(-drag * dt));
  q->pos = Vector2Add(q->pos, Vector2Scale(q->vel, dt));
}

void pool_update(pool_t *p, float dt, Vector2 gravity, float drag) {
  for (int i = 0; i < PART_MAX; ++i)
    if (p->items[i].alive)
      step(&p->items[i], p, dt, gravity, drag);
}

void pool_draw(const pool_t *p) {
  for (int i = 0; i < PART_MAX; ++i)
    if (p->items[i].alive) {
      float a = p->items[i].life / p->items[i].max_life;
      DrawCircleV(p->items[i].pos, p->items[i].size,
                  Fade(p->items[i].color, a));
    }
}

int pool_live(const pool_t *p) { return p->live; }
```

```c
// src/game.c
#include "game.h"
#include "particles.h"
#include "raylib.h"

// Lifetime in seconds.
#define LIFE 1.2f
// Particles emitted per second.
#define RATE 120.0f
// Downward acceleration.
#define GRAVITY 300.0f
// Fraction of velocity lost per second.
#define DRAG 0.4f

// The pool.
static pool_t pool;
// Seconds since the last emission.
static float emit_timer;

/**
 * @brief Build one particle
 *
 * @param at position
 * @param vel velocity
 * @param size radius
 * @return particle
 */
static particle_t make_particle(Vector2 at, Vector2 vel, float size) {
  return (particle_t){at, vel, LIFE, LIFE, size, MAROON, false};
}

/**
 * @brief Build one random particle at a position
 *
 * @param at center in screen pixels
 * @return particle
 */
static particle_t random_particle(Vector2 at) {
  Vector2 vel = {(float)GetRandomValue(-80, 80),
                 (float)GetRandomValue(-220, -60)};
  return make_particle(at, vel, (float)GetRandomValue(2, 6));
}

/**
 * @brief Spawn one particle
 *
 * @param at center in screen pixels
 * @return none
 */
static void spawn_one(Vector2 at) { pool_spawn(&pool, random_particle(at)); }

/**
 * @brief Emit particles at a steady rate
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_emit(float dt) {
  emit_timer += dt;
  while (emit_timer >= 1.0f / RATE) {
    emit_timer -= 1.0f / RATE;
    spawn_one(GetMousePosition());
  }
}

/**
 * @brief Emit, age and clear
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_emit(dt);
  pool_update(&pool, dt, (Vector2){0, GRAVITY}, DRAG);
  if (IsKeyPressed(KEY_R))
    pool_init(&pool);
}

/**
 * @brief Draw the particle count and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("particles %d / %d", pool_live(&pool), PART_MAX), 10, 10,
           16, DARKGRAY);
  DrawText("move the mouse   R clear   Esc quit", 10, 30, 16, GRAY);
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
  pool_draw(&pool);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x37: Particles");
  pool_init(&pool);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x37-particles
make run
```

## Line by line

### `pool_init`

`memset` zeroes every slot: alive flags false, live and cursor zero. An earlier version reset only the counters and the full-pool test failed because the alive flags were garbage - the same initialization bug as `0x31`'s world.

### `find_slot`

```c
int i = p->cursor;
for (int k = 0; k < PART_MAX; ++k)
  if (!p->items[(i + k) % PART_MAX].alive)
    return p->cursor = (i + k + 1) % PART_MAX, (i + k) % PART_MAX;
return -1;
```

Searches at most one full lap starting at the cursor. On a hit it advances the cursor past the found slot and returns it. The comma return is dense: assign the new cursor, then yield the slot index. `-1` means full.

### `pool_spawn`

Find a slot, refuse if none, copy the prototype, set alive, count it. The prototype's own `alive` value is ignored - the pool decides.

### `step`

Age, mark dead, apply gravity and drag, integrate. The `p->live -= !(...)` line marks and counts in one expression; the alternative is a multi-line `if` that breaks the line budget. `expf(-drag*dt)` is the frame-rate-independent decay.

### `pool_update`

Walk every slot, skip the dead, step the live. O(capacity) - fine at 512.

### `pool_draw`

Alpha from `life / max_life`, `Fade` multiplies it into the color. Dead particles are skipped.

### `random_particle`

One compound literal fills every field: position, random upward velocity, equal life and max life, random size, color, not alive. The pool sets alive.

### `update_emit`

The accumulator: add time, emit while a full interval fits, subtract each time. The leftover carries to the next frame.

### `update`

Emit, update the pool, clear on `R`.

## Under the hood

- **Data-oriented layout.** A real system stores positions, velocities and lives in separate arrays so the update streams contiguous data; here one array of structs is simpler and fast enough.
- **Batching.** Hundreds of particles should be one draw call with one texture. raylib's shape batch already merges our circles; instanced quads with a texture atlas are the high-performance version.
- **GPU particles.** Thousands to millions are simulated on the GPU with compute shaders or transform feedback - a whole different scale.
- **Blending.** Additive for sparks and fire, alpha for smoke and blood. Order matters for alpha, which is why particle sorting exists.
- **Pool policy.** Refusing when full is simple. Stealing the oldest keeps continuous effects alive at the cost of tracking order.
- **Determinism.** Random particles make runs irreproducible; a seeded RNG (`0x0E`) fixes that for replays and tests.
- **Frame-rate independence.** Gravity is linear in time, drag is exponential, and emission uses an accumulator - three different reasons the update respects `dt`.
- **Collisions, trails, sub-emitters.** Particles can bounce, leave ribbons, or spawn children on death - each a feature layered on the same pool.
- **Performance.** Updating 512 particles is a few thousand float operations - negligible. Drawing hundreds of circles is the larger cost, and batching addresses it.
- **Memory.** One particle is 36 bytes: 8 + 8 for two vectors, 4 each for life, starting life, size and color, and 1 for `alive`, rounded up to 36. 512 of them take 18,432 bytes, about 18 KB, fixed forever.

## Testing

`make test` runs `tests/particles_test.c` against the real `particles.c`:

- a new pool is empty
- spawning stores and counts
- the pool stops at `PART_MAX`
- updating moves, accelerates and ages
- drag multiplies velocity by `exp(-drag*dt)`
- an expired particle frees its slot
- a freed slot is reused

The capacity and reuse tests are the important ones: they prove the pool never overruns and never leaks slots.

## Common mistakes

- **Allocating per particle.** Churn destroys the heap; use a pool.
- **Not clearing alive flags on init.** Garbage slots.
- **Forgetting `max_life`.** Fading is impossible.
- **Frame-dependent drag.** Particles slow differently at different FPS.
- **Not capping the pool.** Runaway emitters eat memory.
- **Emitting without an accumulator.** Rate depends on frame rate.
- **Unsorted alpha blending.** Overlaps look wrong.
- **Dead particles still drawn or updated.**
- **Using a darray and removing from the middle.** O(n) churn.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Move the mouse: the fountain follows, and particles already in the air stay where they are.
- The live count settles near 144: 120 particles per second that live 1.2 seconds each.
- `R` sets the count to 0, and it climbs back within about a second.
- `make test` passes, including a full pool that refuses the next particle.

## Exercises

1. Add color-over-life gradients.
2. Add additive blending for spark particles.
3. Steal the oldest particle when the pool is full.
4. Add particle collision with the window edges.
5. Add a muzzle-flash burst on click.
6. Store particles in separate arrays (SoA) and compare.
7. Draw all particles as one batched textured quad.
8. Add a trail that connects consecutive positions.

## Answers

1. Use `t = life / max_life`, which runs from 1 to 0, and mix two colors with it: yellow at the start, red at the end. Mix each channel on its own and keep the fade in the alpha.
2. Wrap `pool_draw` in `BeginBlendMode(BLEND_ADDITIVE)` and `EndBlendMode()`. Overlapping sparks get brighter. On this nearly white background you will not see much; use a dark one.
3. When no slot is free, search for the particle with the least life left and overwrite it. The count stays the same, since one ends and one begins. New effects then always appear, which matters more than old smoke.
4. When `pos.x` is below 0 or above the width, clamp it and flip `vel.x`, times 0.6 to lose some speed. Clamp as well as flip, or a particle outside flips every frame and gets stuck.
5. On a click spawn 20 particles with random directions, a life of 0.1 seconds and high speed. `IsMouseButtonPressed` gives one burst per click; `IsMouseButtonDown` would give one every frame.
6. Make one array per field. The update reads only position, velocity and life, so more of each cache line is useful. With 512 particles the difference is tiny; try 100,000.
7. Draw a small round picture with `DrawTexturePro` for each particle. raylib collects quads with the same texture and sends them together, so hundreds of circles made of triangles become one draw call.
8. Store the last 8 positions in a small ring and draw lines between them, each one paler than the one before. The struct grows from 36 to 100 bytes for the positions alone, so use it for a few particles only.

## What you learned

- Particles are many short-lived effects that need a fixed, recycled pool.
- A round-robin free-slot search spreads reuse across the array.
- Each particle stores its starting life so the fade can use the ratio.
- Gravity is linear in `dt`; drag must be exponential to be frame-rate independent.
- Emission rate is an accumulator, independent of FPS.
- Blending, batching and sorting are the rendering-side concerns.
- The pool's init must clear every slot, and its capacity must be respected.

## Next

[Lesson 0x38 - Animation System](chapter-0x38-animation-system.md): named clips,
blending and an animation state machine for sprites and models.
