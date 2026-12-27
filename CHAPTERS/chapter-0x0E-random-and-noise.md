# Lesson 0x0E - Random and Noise

> **Before you start:** [Lesson 0x0D - Math: Matrices](chapter-0x0D-math-matrices.md)
>
> **Goal:** learn how computers produce random-looking numbers, why the same seed reproduces the same world, and how smooth noise turns those numbers into natural-looking terrain. Two tested modules: a random generator and 1D value noise.
>
> **Files:** [`lessons/0x0E-random-and-noise/`](../lessons/0x0E-random-and-noise/)

Controls: `R` reseeds, `Esc` exits.

By the end you will be able to explain what a pseudo-random generator is, why
`uint32_t` overflow is legal, how a seed makes runs reproducible, why `%` is
a poor way to pick from a range, and how interpolating random lattice values
produces smooth noise.

## What you need

- Lesson `0x0D` finished
- `clang-format` for the format check

## What "random" means to a computer

A computer is a machine that follows instructions exactly. Asked twice, it does
the same thing. So it cannot produce randomness by itself - it produces a
**pseudo-random sequence**: numbers that look unpredictable but come from a
deterministic formula.

The formula has a hidden state. Give it a starting state, the **seed**, and it
produces a long sequence:

```
seed 1  -> 1015568748, 1586005467, 2165703038, ...
seed 2  -> 1017233273, 1975575172, 811535379, ...
```

Same seed, same sequence. Different seed, different sequence.

That is a feature, not a limitation:

- Replaying a demo needs the same sequence as the original run.
- A save file stores the seed, not a million generated values.
- A bug that depends on random numbers can be reproduced exactly.
- A test can pin expected values.

For anything cryptographic you need a different kind of generator, fed by
hardware entropy - not this one.

## The linear congruential generator

The simplest useful generator is the **LCG**:

```
state = (state * A + C) mod 2^32
```

`A` is the multiplier, `C` the increment, and the modulo keeps the state inside
32 bits. In C, `uint32_t` arithmetic wraps at 2^32 automatically, so the modulo
costs nothing:

```c
r->state = r->state * RNG_MUL + RNG_INC;
```

Unsigned overflow is *defined* in C - it wraps - unlike signed overflow, which
is undefined behavior. That is why the state is `uint32_t`.

The constants matter. `1664525` and `1013904223` are the Numerical Recipes
values, chosen so the sequence has a long period and passes basic statistical
tests. Bad constants give short cycles or visible patterns.

An LCG has weaknesses: consecutive values lie on a lattice in 3D, and the
lowest bits alternate in short cycles. Games use better generators
(xoshiro, PCG, Mersenne Twister) for serious work, but the *interface* -
seed, next, range, float - is the same, which is what this lesson builds.

### Ranges

```c
uint64_t span = (uint64_t)((uint32_t)max - (uint32_t)min) + 1u;
uint32_t pick = (uint32_t)((rng_next(r) * span) >> 32);
return (int)((uint32_t)min + pick);
```

`span` is how many different answers there are. The `+ 1` makes the range
**inclusive**: `rng_range(&r, 1, 6)` has a span of 6, a die.

Now shrink a 32-bit number to `0..span-1`. Think of the generator's value as a
position along a road `2^32` long, cut into `span` equal pieces; `pick` is the
number of the piece you stand on. Multiplying by `span` and dividing by `2^32`
(`>> 32`) computes it. With seed 1 the first value is 1015568748, so a die gives:

```
1015568748 * 6 = 6093412488
6093412488 / 4294967296 = 1.4  -> piece 1  -> 1 + 1 = 2
```

The obvious shortcut is `rng_next(r) % 6`. For this generator it is a trap: `%`
looks at the low bits, and an LCG's lowest bit flips between 0 and 1 forever.
A coin toss made that way comes out like this:

```
rng_next(r) % 2      0 1 0 1 0 1 0 1 0 1 0 1 0 1 0 1
```

The multiplication uses the high bits, which are the well-mixed ones.

One subtle flaw remains: `2^32` is not a multiple of most spans, so some pieces
of the road are one step longer and those answers appear a tiny bit more often.
For a die the difference is about one part in a billion - invisible. It grows
with the span: for a range of three billion values some come up twice as often as
others. The proper fix is rejection sampling, which throws away the uneven part:

```c
do value = rng_next(r);
while (value >= biggest_multiple);
return value % n;
```

We keep the simple version and document the bias.

### Floats

```c
return (float)(rng_next(r) >> 8) * (1.0f / 16777216.0f);
```

Shifting right by 8 keeps the top 24 bits - the best ones - and dividing by
`2^24` maps them to `[0, 1)`. A `float` holds 24 bits of precision, so nothing
is lost.

## Noise

Independent random values are **white noise**: every sample unrelated to the
last. Plot them and you get a jagged hairbrush, not a landscape.

**Value noise** fixes that by putting a random value on every integer point (the
**lattice**) and smoothly interpolating between neighbours:

```
lattice:  0.3      0.8      0.1      0.6
          *--------*--------*--------*
x =       0        1        2        3

between 0 and 1, the value glides from 0.3 to 0.8.
```

Linear interpolation would make the curve change direction sharply at each
lattice point. **Smoothstep** fixes that:

```
smooth(t) = t*t*(3 - 2t)
```

At `t = 0` and `t = 1` it is flat - slope zero - so the curve joins smoothly at
every lattice point. That is the difference between a polyline and a natural
shape.

The lattice values come from a **hash**: the integer index and seed are scrambled into a number in `[0, 1)`. Same index and seed give the same value, forever - which makes the noise deterministic and memory-free: no table of lattice values is stored.

Scrolling `x` with time makes the terrain flow.

## New words

| Word | Meaning |
| --- | --- |
| random | unpredictable; a computer fakes it deterministically |
| pseudo-random | generated by a formula from a seed |
| seed | the starting state |
| sequence | the stream of values the generator produces |
| period | how many values before the sequence repeats |
| LCG | linear congruential generator |
| bias | some answers coming up more often than others |
| white noise | independent random samples |
| value noise | interpolated random lattice values |
| lattice | the integer points where noise values are fixed |
| smoothstep | an ease curve with zero slope at both ends |
| octave | one layer of noise at a frequency |
| fBm | fractal noise made of several octaves |

## The code

```
src/
  main.c      <- entry point
  game.c      <- stars, terrain and drawing
  game.h
  rng.c       <- the pseudo-random generator
  rng.h
  noise.c     <- 1D value noise
  noise.h
tests/
  rng_test.c   <- reproducibility, golden values, ranges
  noise_test.c <- range, continuity, seeds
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
// src/rng.h
#ifndef RNG_H
#define RNG_H

#include <stdint.h>

/**
 * @brief A linear congruential generator
 */
typedef struct {
  uint32_t state; // Current value in the sequence.
} rng_t;

/**
 * @brief Set the starting state
 *
 * @param r random generator
 * @param seed starting value
 * @return none
 */
void rng_seed(rng_t *r, uint32_t seed);

/**
 * @brief Next 32-bit value
 *
 * @param r random generator
 * @return next value
 */
uint32_t rng_next(rng_t *r);

/**
 * @brief Next value in an inclusive integer range
 *
 * @param r random generator
 * @param min lowest value
 * @param max highest value
 * @return value in [min, max], min when the range is empty
 */
int rng_range(rng_t *r, int min, int max);

/**
 * @brief Next value in [0, 1)
 *
 * @param r random generator
 * @return float below 1
 */
float rng_float(rng_t *r);

#endif // RNG_H
```

```c
// src/rng.c
#include "rng.h"

// Multiplier and increment of the generator.
#define RNG_MUL 1664525u
#define RNG_INC 1013904223u

void rng_seed(rng_t *r, uint32_t seed) { r->state = seed; }

uint32_t rng_next(rng_t *r) {
  r->state = r->state * RNG_MUL + RNG_INC;
  return r->state;
}

int rng_range(rng_t *r, int min, int max) {
  if (max <= min)
    return min;
  uint64_t span = (uint64_t)((uint32_t)max - (uint32_t)min) + 1u;
  uint32_t pick = (uint32_t)((rng_next(r) * span) >> 32);
  return (int)((uint32_t)min + pick);
}

float rng_float(rng_t *r) {
  return (float)(rng_next(r) >> 8) * (1.0f / 16777216.0f);
}
```

```c
// src/noise.h
#ifndef NOISE_H
#define NOISE_H

#include <stdint.h>

/**
 * @brief Smooth 1D value noise in [0, 1]
 *
 * @param x position along the line
 * @param seed lattice seed
 * @return noise value
 */
float noise_value(float x, uint32_t seed);

#endif // NOISE_H
```

```c
// src/noise.c
#include "noise.h"
#include <math.h>
#include <stdint.h>

/**
 * @brief Hash one lattice point into [0, 1)
 *
 * @param i lattice index
 * @param seed lattice seed
 * @return value in [0, 1)
 */
static float hash1(int i, uint32_t seed) {
  uint32_t h = (uint32_t)i * 374761393u + seed * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return (float)((h ^ (h >> 16)) >> 8) / 16777216.0f;
}

/**
 * @brief Smoothstep, easing 0 to 1 with zero slope at both ends
 *
 * @param t fraction in [0, 1]
 * @return eased fraction
 */
static float smooth(float t) { return t * t * (3.0f - 2.0f * t); }

float noise_value(float x, uint32_t seed) {
  int i = (int)floorf(x);
  float t = smooth(x - (float)i);
  float a = hash1(i, seed), b = hash1(i + 1, seed);
  return a + (b - a) * t;
}
```

```c
// src/game.c
#include "game.h"
#include "noise.h"
#include "rng.h"
#include "raylib.h"

// Number of stars.
#define STARS 120
// Horizontal step of the terrain line in pixels.
#define STEP 4
// Terrain base height and amplitude in pixels.
#define BASE 300.0f
#define AMP 80.0f
// Terrain frequency per pixel.
#define FREQ 0.01f
// Scroll speed in pixels per second.
#define SCROLL 90.0f

// Random generator for the stars.
static rng_t rng;
// Star positions.
static Vector2 stars[STARS];
// Current noise seed.
static uint32_t seed = 1;
// Horizontal terrain scroll.
static float scroll;

/**
 * @brief Reseed the generator and place the stars
 *
 * @param none
 * @return none
 */
static void reset(void) {
  rng_seed(&rng, seed);
  for (int i = 0; i < STARS; ++i)
    stars[i] = (Vector2){(float)rng_range(&rng, 0, SCREEN_W),
                         (float)rng_range(&rng, 0, SCREEN_H)};
  scroll = 0.0f;
}

/**
 * @brief Scroll the terrain and reseed on R
 *
 * @param none
 * @return none
 */
static void update(void) {
  scroll += SCROLL * GetFrameTime();
  if (IsKeyPressed(KEY_R))
    ++seed, reset();
}

/**
 * @brief Terrain height at a screen column
 *
 * @param x screen column
 * @return y in pixels
 */
static float terrain_y(float x) {
  return BASE + AMP * noise_value((x + scroll) * FREQ, seed);
}

/**
 * @brief Draw the star field
 *
 * @param none
 * @return none
 */
static void draw_stars(void) {
  for (int i = 0; i < STARS; ++i)
    DrawCircleV(stars[i], 1.5f, LIGHTGRAY);
}

/**
 * @brief Draw the terrain line
 *
 * @param none
 * @return none
 */
static void draw_terrain(void) {
  for (int x = 0; x < SCREEN_W; x += STEP) {
    float y0 = terrain_y((float)x);
    float y1 = terrain_y((float)(x + STEP));
    DrawLine(x, (int)y0, x + STEP, (int)y1, MAROON);
  }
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
  draw_stars();
  draw_terrain();
  DrawText(TextFormat("seed: %u   R: reseed", seed), 10, 10, 16, DARKGRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x0E: Random");
  SetTargetFPS(60);
  reset();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x0E-random-and-noise
make run
```

Press `R`. Every star moves, and the terrain changes shape - yet the same seed always gives the same picture.

## Line by line

### `rng_seed`

```c
void rng_seed(rng_t *r, uint32_t seed) { r->state = seed; }
```

One assignment. The whole "randomness" of the generator is the future of this number.

### `rng_next`

```c
r->state = r->state * RNG_MUL + RNG_INC;
return r->state;
```

The recurrence. `uint32_t` multiplication overflows and wraps modulo 2^32, which is exactly the `mod 2^32` in the formula. The new state is both stored and returned.

### `rng_range`

```c
if (max <= min)
  return min;
uint64_t span = (uint64_t)((uint32_t)max - (uint32_t)min) + 1u;
uint32_t pick = (uint32_t)((rng_next(r) * span) >> 32);
return (int)((uint32_t)min + pick);
```

The guard answers `min` for an empty or inverted range. The subtraction is done in `uint32_t` because `max - min` can be too big for an `int`: from -2147483648 to 2147483647 there are 4294967296 answers. That count does not fit in 32 bits either, so `span` is a 64-bit `uint64_t`, and so is the product. `>> 32` keeps its top half, a number in `[0, span-1]`, and adding `min` shifts it to `[min, max]`.

### `rng_float`

`rng_next(r) >> 8` keeps the high 24 bits - the good ones - and `1/16777216` is `1/2^24`, so the result is `[0, 1)` with full float precision.

### `hash1`: a lattice value from an index

```c
uint32_t h = (uint32_t)i * 374761393u + seed * 668265263u;
h = (h ^ (h >> 13)) * 1274126177u;
return (float)((h ^ (h >> 16)) >> 8) / 16777216.0f;
```

A hash, not the LCG, because noise needs a value for *any* index, in any order, without advancing a shared state. Large odd multipliers spread the bits, shifts and xors mix them, and the last line keeps the top 24 bits and divides by `2^24`, as `rng_float` does, for a value in `[0, 1)`. (Dividing all 32 bits by `2^32` would sometimes round up to exactly 1.) Hash functions are their own deep topic; this one is the classic integer avalanche.

### `smooth`

`t*t*(3 - 2t)` at `t=0` gives 0 with slope 0, at `t=1` gives 1 with slope 0, and in between it eases. That is what makes the noise curve smooth at every lattice point.

### `noise_value`

```c
int i = (int)floorf(x);
float t = smooth(x - (float)i);
float a = hash1(i, seed), b = hash1(i + 1, seed);
return a + (b - a) * t;
```

`floorf` gives the lattice point to the left, even for negative `x` - a cast to `int` would truncate toward zero and break the symmetry around 0. `t` is the fraction between the two points, eased. `a` and `b` are the lattice values, and `a + (b-a)*t` is the standard linear interpolation (Lerp) between them. The result is smooth, continuous and confined to `[min(a,b), max(a,b)]`, which is inside `[0, 1)`.

### `game.c`

`reset` seeds the generator from the global `seed` and places each star at a random position, then resets the scroll. Because the seed is fixed until `R`, the same stars appear every run.

`update` scrolls the noise by time and, on `R`, increments the seed and regenerates.

`terrain_y(x)` samples noise at `(x + scroll) * FREQ` - the frequency controls how quickly the curve wiggles, and the scroll makes it move.

`draw_terrain` walks the screen in steps of 4 pixels, computing two neighbouring heights and drawing one line between them. Consecutive segments share endpoints, so the line is continuous.

## Under the hood

- **Unsigned overflow is defined.** `uint32_t` arithmetic wraps modulo 2^32; signed overflow is undefined behavior and compilers may exploit it. Random generators use unsigned types for this reason.
- **PRNG quality.** An LCG has a full period only with the right constants, but its low bits cycle quickly and its values fall on lattices in higher dimensions. Serious engines use xoshiro, PCG or Mersenne Twister. The *interface* stays the same: seed, next, range, float.
- **Range bias.** With a span that does not divide 2^32, a few answers own one more generator value than the rest. Rejection sampling removes it at the cost of a loop.
- **Floats from integers.** Using the top 24 bits matches the 24-bit significand of an IEEE-754 float; using the low bits would expose the LCG's weak bits.
- **Noise families.** Value noise interpolates lattice values. Perlin noise interpolates gradients (smoother, no blocky extrema). Simplex noise is a faster 2D/3D variant. Games usually stack several **octaves** of noise at increasing frequency and decreasing amplitude - fractal Brownian motion (`fBm`) - for mountains, clouds and textures.
- **Determinism.** Same seed, same code, same platform -> same sequence. Cross-platform determinism needs care with floating point and is why replays often store inputs instead of resulting states.
- **Seeding in real games.** Use the current time or a UUID for a new run, and store the seed with the save so the world can be regenerated.

## Testing

`make test` runs two suites against the real modules:

`rng_test`:
- same seed gives the same 100 values
- different seeds diverge
- the first three values for seed 1 are pinned (`0x3c88596c`, `0x5e8885db`, `0x8116017e`)
- 1000 integer draws stay inside `[-5, 5]`
- an empty range returns `min`
- 1000 float draws stay in `[0, 1)`
- coin tosses do not alternate
- the widest `int` range works

`noise_test`:
- values stay in `[0, 1)`, also for a hash that would round up to 1
- the same input gives the same output
- different seeds differ
- tiny steps change the value little (continuity)
- between two lattice points the value stays between their values

The golden values catch any accidental change to the constants; the continuity test catches a broken interpolation.

## Common mistakes

- **Seeding with the same constant every run.** Every playthrough is identical - useful for tests, boring for players.
- **Using the low bits for ranges.** `rng_next(r) % 2` alternates 0, 1, 0, 1 forever; use the high bits.
- **Computing `max - min` in `int`.** It overflows for wide ranges; use unsigned arithmetic.
- **Signed state.** Signed overflow is undefined; use `uint32_t`.
- **Reseeding every frame.** The sequence restarts constantly; seed once.
- **Noise without smoothstep.** The curve has sharp corners at every integer.
- **Using `(int)` instead of `floorf` for negative coordinates.** The lattice shifts at zero and the noise is discontinuous there.
- **Comparing noise floats with `==`.** Use a tolerance.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `R` changes both the stars and the terrain.
- The terrain is a smooth line without jumps.
- `make test` finishes without an assertion message, so the same seed gave the same numbers.

## Exercises

1. Replace the LCG with xoshiro128** and keep the same interface.
2. Implement rejection sampling in `rng_range` and measure how often it retries.
3. Add `rng_bool(r, chance)` and use it to color stars.
4. Make the terrain three octaves: low frequency plus half-amplitude middle plus quarter high.
5. Add a second terrain line with a different seed and color.
6. Generate a starfield that scrolls and wraps using `motion_wrap` from `0x02`.
7. Store the seed in the window title so you can reproduce a screenshot.
8. Add 2D value noise and render it as a grayscale texture with `0x07`'s pixel code.

## Answers

1. Its state is four 32-bit words that must not all be zero, so fill them by calling another small generator four times with the seed. Callers of `rng_next` do not change.
2. Reject values at or above the largest multiple of `n` that fits in 2^32, and draw again. For `n = 6` only 4 of 4,294,967,296 values are rejected, so you will probably never see a retry.
3. `return rng_float(r) < chance;`. `rng_float` never returns 1, so a chance of 1 is always true and a chance of 0 never is.
4. Sum `noise(x)`, `0.5 * noise(2x)` and `0.25 * noise(4x)`, then divide by 1.75 to stay between 0 and 1.
5. Use a seed derived from the first, such as `seed + 1`, and draw the farther line first.
6. Add `speed * dt` to every x and wrap it. Give small stars a lower speed and you get depth.
7. `SetWindowTitle(TextFormat("seed %u", seed))`, called when the seed changes.
8. Hash the four corners of a cell, blend twice in x, then once in y with the smoothed fractions. The gray value is `255 * n`.

## What you learned

- Computers fake randomness with deterministic generators driven by a seed.
- An LCG is `state = state * A + C` modulo 2^32, and unsigned overflow implements the modulo.
- Same seed gives the same sequence, which is what replays, saves and tests need.
- Ranges and floats both come from the high bits, because the low bits of an LCG repeat quickly.
- Noise interpolates random lattice values; smoothstep removes the corners.
- Hashing by index gives deterministic noise without storing a table.

## Next

[Lesson 0x0F - Memory Arenas](chapter-0x0F-memory-arenas.md): allocating in big
chunks, resetting in one step, and why games avoid malloc in the loop.
