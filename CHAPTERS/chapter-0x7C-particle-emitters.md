# Lesson 0x7C - Particle Emitters

> **Before you start:** [Lesson 0x7B - Combo Inputs](chapter-0x7B-combo-inputs.md)
>
> **Goal:** shape how particles leave a source. An emitter picks a spawn point in a volume (point, disc or box) and an initial velocity (base direction plus spread), all from a seeded generator. The sampling is tested; the demo is a fountain you can reshape.
>
> **Files:** [`lessons/0x7C-particle-emitters/`](../lessons/0x7C-particle-emitters/)

Controls: `1` point, `2` disc, `3` box, `R` reseed, `Esc` exits.

By the end you will be able to explain the emitter/simulation split, uniform sampling in a disc (and why it needs a square root), spread in radians, and why seeded emission is deterministic.

## What you need

- Lessons `0x37` (particles) and `0x0E` (random and noise) finished
- `clang-format` for the format check

## The emitter and the simulation

A particle system has two halves:

```
emitter:     where does a particle appear, and how does it start?
simulation:  how does it move, age and die?
```

`0x37` did the simulation - a pool, gravity, drag, fading. This lesson does the emitter:

```c
typedef struct {
  Vector2 pos;   // Source position.
  shape_t shape; // Spawn volume.
  Vector2 size;  // Radius or half extents.
  float speed;   // Initial speed.
  float spread;  // Direction spread in radians.
  Vector2 dir;   // Base direction, unit length.
} emitter_t;
```

One call produces one particle's start:

```c
spawned_t emit_one(const emitter_t *e, rng_t *r);
```

The simulation then takes over. Keeping them separate means the same pool can be fed by a torch, a fountain or an explosion ring, and the emitter can be tested with no pool at all.

## Spawn volumes

- **Point:** every particle at the source - a spark, a muzzle flash.
- **Disc:** uniform over a circle - a fountain, smoke from a vent.
- **Box:** uniform over a rectangle - rain over an area, debris from a wall.

The disc sampling is the one worth remembering:

```c
float a = rng_float(r) * 2.0f * PI;
float d = sqrtf(rng_float(r)) * e->size.x;
return (Vector2){cosf(a) * d, sinf(a) * d};
```

The angle is uniform, but the **radius is the square root** of a uniform value. A disc's area grows with `r²`, so uniform `r` would place too many particles near the center (the inner rings are smaller but get the same share). `sqrt(u)` compensates: the probability of landing inside radius `R` becomes proportional to the area - visually even density.

The numbers show it. Half the radius encloses a quarter of the area, so of 10,000 particles about 2,500 should land there. The real generator gives:

```
with sqrt: 2526 of 10000 inside half the radius
without:   4935 of 10000
```

Without the square root, half of all particles crowd into a quarter of the area. The tests check both things: every spawn is within the radius, and a quarter of them is in the inner half.

Box sampling is independent uniforms per axis, mapped from `0..1` to `-1..1` and scaled by the half extents.

## Direction and spread

```c
float a = (rng_float(r) * 2.0f - 1.0f) * e->spread;
return Vector2Scale(Vector2Rotate(e->dir, a), e->speed);
```

The base direction rotated by a random angle in `-spread..spread`, then scaled to the speed. Spread is in **radians** (`0.6` is about 34 degrees each way); a spread of zero gives exactly the base direction, which the test pins. The velocity's length is always `speed` - the emitter decides direction, the simulation decides what happens next.

## Determinism

Everything comes from the `rng_t` (`0x0E`) passed in. The same seed produces the same sequence of particles, which makes the emitter testable and replays reproducible. Reseeding changes the fountain; the test asserts equal seeds match and different seeds differ.

## The demo

A fountain at `(400, 320)` pointing up, `speed 240`, spread `0.6`. Each frame it emits four particles into a fixed pool; the simulation applies gravity, moves them, ages them and culls the dead by swapping the last live particle into the hole. Keys switch the spawn shape and reseed.

The shape outline is drawn so you can see the volume: a dot, a circle or a rectangle.

## New words

| Word | Meaning |
| --- | --- |
| emitter | code that decides where and how particles start |
| spawn volume | the region particles appear in |
| uniform sampling | equal density everywhere in a shape |
| area-weighted | probability proportional to area |
| spread | angular half-width of the direction |
| base direction | the mean emission direction |
| reseed | restart the random sequence |
| burst | a fixed number emitted at once |
| rate | emissions per second |
| swap-remove | O(1) deletion by moving the last element |

## The code

```
src/
  main.c      <- entry point
  game.c      <- fountain and pool
  game.h
  emitter.c   <- spawn offset and velocity
  emitter.h
  rng.c       <- the generator, reused from 0x0E
  rng.h
tests/
  emitter_test.c <- point, disc, box, velocity, no spread, determinism
```

`rng.c/.h` are identical to Lesson `0x0E` and are not repeated here.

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
// src/emitter.h
#ifndef EMITTER_H
#define EMITTER_H

#include "raylib.h"
#include "rng.h"

/**
 * @brief Spawn volume shapes
 */
typedef enum {
  SHAPE_POINT,  // All at the source.
  SHAPE_CIRCLE, // Uniform disc.
  SHAPE_BOX,    // Uniform rectangle.
  SHAPE_KINDS,  // Number of shapes.
} shape_t;

/**
 * @brief Particle emission parameters
 */
typedef struct {
  Vector2 pos;   // Source position.
  shape_t shape; // Spawn volume.
  Vector2 size;  // Radius or half extents.
  float speed;   // Initial speed.
  float spread;  // Direction spread in radians.
  Vector2 dir;   // Base direction, unit length.
} emitter_t;

/**
 * @brief One spawned particle
 */
typedef struct {
  Vector2 pos; // Spawn position.
  Vector2 vel; // Initial velocity.
} spawned_t;

/**
 * @brief Emit one particle
 *
 * @param e emitter
 * @param r random generator
 * @return spawn position and velocity
 */
spawned_t emit_one(const emitter_t *e, rng_t *r);

#endif // EMITTER_H
```

```c
// src/emitter.c
#include "emitter.h"
#include "raymath.h"
#include <math.h>

/**
 * @brief Uniform point in a disc
 *
 * @param e emitter
 * @param r random generator
 * @return offset
 */
static Vector2 disc_offset(const emitter_t *e, rng_t *r) {
  float a = rng_float(r) * 2.0f * PI;
  float d = sqrtf(rng_float(r)) * e->size.x;
  return (Vector2){cosf(a) * d, sinf(a) * d};
}

/**
 * @brief Uniform point in a rectangle
 *
 * @param e emitter
 * @param r random generator
 * @return offset
 */
static Vector2 box_offset(const emitter_t *e, rng_t *r) {
  return (Vector2){(rng_float(r) * 2.0f - 1.0f) * e->size.x,
                   (rng_float(r) * 2.0f - 1.0f) * e->size.y};
}

/**
 * @brief Spawn offset for a shape
 *
 * @param e emitter
 * @param r random generator
 * @return offset from the source
 */
static Vector2 spawn_offset(const emitter_t *e, rng_t *r) {
  if (e->shape == SHAPE_CIRCLE)
    return disc_offset(e, r);
  if (e->shape == SHAPE_BOX)
    return box_offset(e, r);
  return (Vector2){0};
}

/**
 * @brief Initial velocity with spread around the base direction
 *
 * @param e emitter
 * @param r random generator
 * @return velocity
 */
static Vector2 spawn_velocity(const emitter_t *e, rng_t *r) {
  float a = (rng_float(r) * 2.0f - 1.0f) * e->spread;
  return Vector2Scale(Vector2Rotate(e->dir, a), e->speed);
}

spawned_t emit_one(const emitter_t *e, rng_t *r) {
  Vector2 off = spawn_offset(e, r);
  return (spawned_t){Vector2Add(e->pos, off), spawn_velocity(e, r)};
}
```

```c
// src/game.c
#include "game.h"
#include "emitter.h"
#include "raylib.h"
#include "raymath.h"

// Particles in the pool.
#define PART_MAX 512
// Particles spawned per frame.
#define SPAWN 4
// Gravity in pixels per second squared.
#define GRAVITY 220.0f
// Particle life in seconds.
#define LIFE 1.2f

/**
 * @brief One live particle
 */
typedef struct {
  Vector2 pos; // Center.
  Vector2 vel; // Velocity.
  float life;  // Seconds left.
} part_t;

// Live particles.
static part_t parts[PART_MAX];
static int count;
// Random generator.
static rng_t rng;
// Current seed.
static uint32_t seed = 1;
// The emitter.
static emitter_t em = {{400, 320}, SHAPE_POINT, {120, 80},
                       240.0f,     0.6f,        {0, -1}};

/**
 * @brief Spawn a few particles from the emitter
 *
 * @param none
 * @return none
 */
static void spawn_particles(void) {
  for (int k = 0; k < SPAWN && count < PART_MAX; ++k) {
    spawned_t s = emit_one(&em, &rng);
    parts[count++] = (part_t){s.pos, s.vel, LIFE};
  }
}

/**
 * @brief Remove dead particles by swapping the last live one in
 *
 * @param none
 * @return none
 */
static void cull_particles(void) {
  for (int i = count - 1; i >= 0; --i)
    if (parts[i].life <= 0.0f)
      parts[i] = parts[--count];
}

/**
 * @brief Move and age every particle
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_particles(float dt) {
  for (int i = 0; i < count; ++i) {
    parts[i].vel.y += GRAVITY * dt;
    parts[i].pos = Vector2Add(parts[i].pos, Vector2Scale(parts[i].vel, dt));
    parts[i].life -= dt;
  }
  cull_particles();
}

/**
 * @brief Draw the particles
 *
 * @param none
 * @return none
 */
static void draw_particles(void) {
  for (int i = 0; i < count; ++i)
    DrawCircleV(parts[i].pos, 4.0f, Fade(MAROON, parts[i].life / LIFE));
}

/**
 * @brief Draw the box outline
 *
 * @param none
 * @return none
 */
static void draw_box(void) {
  DrawRectangleLines((int)(em.pos.x - em.size.x), (int)(em.pos.y - em.size.y),
                     (int)(2 * em.size.x), (int)(2 * em.size.y), GRAY);
}

/**
 * @brief Draw the spawn volume outline
 *
 * @param none
 * @return none
 */
static void draw_shape(void) {
  if (em.shape == SHAPE_CIRCLE)
    DrawCircleLines((int)em.pos.x, (int)em.pos.y, em.size.x, GRAY);
  else if (em.shape == SHAPE_BOX)
    draw_box();
  else
    DrawCircleLines((int)em.pos.x, (int)em.pos.y, 4.0f, GRAY);
}

/**
 * @brief Draw the counters and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("particles %d   seed %u", count, seed), 10, 10, 16,
           DARKGRAY);
  DrawText("1 point  2 circle  3 box  R reseed  Esc quit", 10, 30, 16, GRAY);
}

/**
 * @brief Read the shape keys
 *
 * @param none
 * @return none
 */
static void read_shape(void) {
  if (IsKeyPressed(KEY_ONE))
    em.shape = SHAPE_POINT;
  if (IsKeyPressed(KEY_TWO))
    em.shape = SHAPE_CIRCLE;
  if (IsKeyPressed(KEY_THREE))
    em.shape = SHAPE_BOX;
}

/**
 * @brief Read the keys and advance the simulation
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  read_shape();
  if (IsKeyPressed(KEY_R))
    rng_seed(&rng, ++seed);
  spawn_particles();
  update_particles(dt);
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
  draw_shape();
  draw_particles();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x7C: Emitters");
  rng_seed(&rng, seed);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x7C-particle-emitters
make run
```

Press `1`, `2`, `3`: the fountain starts from a point, fills a disc, or fills a box - and `R` changes the pattern entirely.

## Line by line

### `shape_t`, `emitter_t`, `spawned_t`

The spawn shapes, the emitter parameters and the output (a start position and velocity).

### `disc_offset`

A uniform angle, and a radius from `sqrt(uniform)` for even area density - the detail that separates a good fountain from a clumpy one.

### `box_offset`

Two independent uniforms mapped to `-1..1` and scaled - a uniform rectangle by construction.

### `spawn_offset`

Shape dispatch; the point shape is the zero offset.

### `spawn_velocity`

Rotate the base direction by the spread-scaled angle, scale to speed. Length is always `speed`.

### `emit_one`

Offset added to the source, velocity computed - one particle's initial state.

### `part_t`, `parts`, `count`

The demo's pool: position, velocity, remaining life in a fixed array.

### `spawn_particles`

Up to `SPAWN` per frame while there is room - a per-frame rate, not per-second; a real emitter accumulates `rate * dt` (`0x0B`).

### `cull_particles`

Backward scan with swap-remove: dead slots are filled from the end, so the live range stays dense in O(1) per removal. Order changes, which is fine for particles.

### `update_particles`

Gravity, integrate, age, cull. The simulation half, independent of the emitter.

### `draw_particles`, `draw_shape`, `draw_hud`

Faded circles, the spawn volume outline, and the state.

### `update`

Keys, reseed, spawn, simulate.

## Under the hood

- **Uniform sampling.** Disc: `sqrt` for area weighting; sphere: `cbrt` for volume; triangle: barycentric. Getting the distribution right matters more than it looks.
- **Emitter shapes in engines.** Cones, spheres, meshes and edges are all the same idea: sample a point and a direction from a parameterization.
- **Rate versus burst.** Continuous emission (`rate * dt` with an accumulator) and one-shot bursts; the demo uses per-frame spawns.
- **Emission over distance.** Trails emit per pixel moved, not per second.
- **Sub-emitters.** A particle's death spawns another emitter - blood that becomes a splat.
- **GPU particles.** The emitter writes spawn parameters, the GPU simulates thousands in parallel (`0x3D`'s hardware notes).
- **Determinism.** A seeded RNG makes the emitter reproducible - vital for replays and for tests.
- **Variance and tuning.** The spread, speed and size ranges are the feel; art and code both tune them.

## Testing

`make test` runs `tests/emitter_test.c` against the real `emitter.c`:

- the point shape spawns exactly at the source
- disc spawns stay within the radius
- between 23% and 27% of the disc spawns land within half the radius
- box spawns stay within the extents
- velocity length equals the speed and its angle is within the spread
- zero spread is exactly the base direction
- equal seeds match and different seeds differ

The spread test is the one that pins the direction math, and the determinism test pins the RNG contract.

## Common mistakes

- **Uniform radius in a disc.** Particles clump at the center.
- **Spread in degrees.** The demo uses radians.
- **Normalizing the velocity after scaling.** The speed is the magnitude.
- **A zero base direction.** Rotating and scaling it gives zero velocity.
- **Not seeding the generator.**
- **Spawning per frame at a varying frame rate.** Accumulate by time.
- **Not culling dead particles.** The pool fills with invisible ones.
- **Assuming swap-remove keeps order.** It does not.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `1` gives a fountain from one spot, `2` and `3` fill the drawn outline evenly.
- The particle count settles near 290 at 60 frames per second: 4 per frame, each living 1.2 seconds.
- `make test` passes, including the density test. It fails when you remove the `sqrtf`.

## Exercises

1. Add a cone shape with an angle.
2. Spawn a burst of 50 particles on a key.
3. Accumulate spawns by `rate * dt`.
4. Add a sub-emitter on particle death.
5. Randomize speed and size per particle.
6. Draw the RNG sequence of directions as a fan.
7. Compare disc sampling with and without `sqrt`.
8. Add a sphere emitter for 3D.

## Answers

1. A cone starts at a point. Use `SHAPE_POINT` and set `spread` to half the opening angle; a separate shape only gives it a name.
2. On the key press run the spawn loop 50 times, stopping when the pool is full.
3. Add `rate * dt` to a float each frame and spawn while it is at least 1, taking away 1 each time. Lesson `0x7F` does this.
4. In `cull_particles`, before removing a particle, call `emit_one` with an emitter whose `pos` is the particle's position.
5. Multiply the velocity by `0.8f + 0.4f * rng_float(r)` and store a size chosen the same way.
6. Draw a line from the source along each of 100 velocities. The lines fill the angle from `-spread` to `spread` evenly.
7. Remove the `sqrtf`. The center gets crowded, and `test_disc_density` fails.
8. Choose z evenly from -1 to 1 and an angle; a point on the sphere is `(sqrt(1 - z * z) * cos a, sqrt(1 - z * z) * sin a, z)`. For the inside multiply by `cbrtf(u) * radius`.

## What you learned

- The emitter decides spawn position and initial velocity; the simulation moves and ages particles.
- Spawn volumes are sampled uniformly, which needs area weighting (`sqrt`) for a disc.
- Direction is a base vector rotated by a spread-scaled random angle, kept at the speed's length.
- A seeded RNG makes emission deterministic and testable.
- Swap-remove culls particles in O(1).
- Per-frame spawning is not per-second emission.

## Next

[Lesson 0x7D - Particle Shapes](chapter-0x7D-particle-shapes.md): drawing particles as points, streaks, sprites and rings.
