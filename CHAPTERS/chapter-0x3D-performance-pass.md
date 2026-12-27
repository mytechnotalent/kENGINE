# Lesson 0x3D - Performance Pass

> **Before you start:** [Lesson 0x3C - Engine Demo](chapter-0x3C-engine-demo.md)
>
> **Goal:** measure before optimizing. Count all neighbour pairs two ways - the honest O(n²) double loop and the spatial hash from `0x33` - prove they agree with a differential test, and watch the cost diverge as the point count grows.
>
> **Files:** [`lessons/0x3D-performance-pass/`](../lessons/0x3D-performance-pass/)

Controls: `Left`/`Right` change the point count, the wheel changes the radius, `R` regenerates the points, `Esc` exits.

By the end you will be able to explain why measurement comes first, what a differential test is, the difference between complexity and constants, and why an optimization that changes results is not an optimization.

## What you need

- Lessons `0x33` (spatial hash) and `0x18` (profiling) finished
- `clang-format` for the format check

## Measure, then optimize

Intuition about performance is unreliable: the code that looks slow is often fine, and the innocent-looking loop dominates. The order is:

1. **Measure.** Find the real cost (`0x18`).
2. **Establish correctness.** Know what the fast version must produce.
3. **Change the algorithm.** O(n²) to O(n) beats any micro-tuning.
4. **Measure again.** Prove the improvement and catch regressions.

This lesson does all four for one problem: given N points and a radius, count how many ordered neighbour pairs are within the radius.

```
brute:  for each i, for each j: distance check        O(n²)
hash:   bucket the points, query near each point      O(n) expected
```

## The two implementations

Both count the same thing: for every point, the number of other points within the radius, summed. A pair is counted twice - once from each end - and the point itself is excluded.

**Brute force** is the reference:

```c
for (int i = 0; i < n; ++i)
  total += count_from(pts, n, i, r2);
```

Simple, correct by construction, and quadratic: 3,000 points is 9 million distance checks per call, every frame.

**The spatial hash** bins points into cells and queries only the cells around each point (`0x33`):

```c
fill(&grid, pts, n);
for (int i = 0; i < n; ++i)
  total += spatial_query(&grid, pts[i], radius, ids, SPATIAL_MAX) - 1;
```

Each query scans a handful of cells instead of all N points. When the world grows together with the number of points, each query has the same amount of work and the total grows in step with N. The `- 1` removes the point itself, which every query returns.

**Room for every point.** The table in `0x33` holds 1,024 items, and this demo goes up to 3,000. An insert into a full table returns `false`, and a caller who ignores that answer gets a fast version that quietly skips two thirds of the points. It would look wonderful on the timing bars and give the wrong count: 1,100 points would already lose about 700 neighbours.

So this lesson does three things. It raises `SPATIAL_MAX` to 3,000 in its copy of `spatial.h`, the only line that differs from `0x33`. It makes the compiler refuse to build if the table is ever smaller than the demo:

```c
_Static_assert(SPATIAL_MAX >= COLLIDE_MAX, "raise SPATIAL_MAX");
```

And `count_hash` returns -1 when a point does not fit. A wrong number looks like an answer; -1 does not.

## Differential testing

An optimized function must produce exactly what the reference produces. A **differential test** runs both on the same inputs and compares:

```c
fill(500, 42u);
assert(count_hash(pts, 500, r) == count_brute(pts, 500, r));
```

for several radii. This is how optimizations are made safe: the slow version is the specification, and random inputs cover cases the examples miss.

It paid off immediately - see below.

## Complexity versus constants

Big-O hides constants. The hash does more work per point (hash, cell range, bucket walk, distance checks) while brute force does one subtraction and two multiplies per pair. These are real times for one call, at radius 30, built with `-O2` on an Apple M2 Max. Yours will differ; the pattern will not.

| N | pairs checked by brute force | brute force | hash | hash is |
| --- | --- | --- | --- | --- |
| 10 | 90 | 0.00006 ms | 0.00025 ms | 4 times slower |
| 50 | 2,450 | 0.0018 ms | 0.0009 ms | 2 times faster |
| 500 | 249,500 | 0.17 ms | 0.017 ms | 10 times faster |
| 3,000 | 8,997,000 | 5.7 ms | 1.4 ms | 4 times faster |

Two surprises hide in this table.

**At 10 points the hash loses.** It has to clear 256 buckets before it can start, and brute force is done by then. An O(n) algorithm with a large constant can be slower than O(n²) for small inputs. Measure at the sizes you actually run.

**At 3,000 points the lead shrinks.** The window does not grow, so more points means more crowded cells. At 500 points a circle of radius 30 holds about 4 neighbours, at 3,000 about 22, and all of them must be counted one by one. "O(n)" is true when the density stays the same. Here it does not.

At 60 frames per second a frame has 16.7 ms. Brute force would spend a third of it on this one job.

## What the differential test found

At 500 points and radius 10 the hash counted one extra neighbour for one point. The cause was not the distance check - it was the bucket scheme: two *different* cells can hash to the same bucket, and a query that scans both cells walks that bucket twice, counting its items twice.

The fix is a per-item stamp:

```c
int stamp[SPATIAL_MAX]; // Last query that saw each item.
int query;             // Query counter.
```

Each query increments the counter, and an item is counted only if its stamp differs. The same fix was applied to `0x33`, where the bug had been latent - its tests used radii that never collided within one query. This is why differential tests matter: the optimized code can be *almost* right.

## The demo

The window draws the points and times one run of each counter per frame:

- counts from both methods (they must be equal - a mismatch is a bug)
- milliseconds for each
- red and green bars for the times

Increase the point count with `Right` and watch the red bar (brute force) run away from the green one. Shrink the radius and both get faster. Regenerate with `R` for a new cloud.

One run per frame is noisy - the times jitter with the scheduler. Smoothing over frames or repeating each measurement is an exercise.

## New words

| Word | Meaning |
| --- | --- |
| benchmark | a timed, comparable measurement |
| complexity | how cost grows with input size |
| constant factor | the fixed cost hidden by big-O |
| differential test | compare an optimized result with a reference |
| reference implementation | the slow, trusted version |
| crossover point | input size where one approach overtakes another |
| hot path | code that runs often and dominates |
| micro-optimization | small local tuning, after the algorithm is right |
| cache locality | how well memory access fits the cache |
| premature optimization | tuning before measuring |

## The code

```
src/
  main.c      <- entry point
  game.c      <- points, timing and display
  game.h
  collide.c   <- brute force and hash counters
  collide.h
  spatial.c   <- hash from 0x33, with the stamp fix
  spatial.h
tests/
  collide_test.c <- small set, tiny sets, zero radius, random agreement
```

`spatial.c` is the same file as in Lesson `0x33`, and `spatial.h` differs only in `SPATIAL_MAX`. They are not repeated here.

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
// src/collide.h
#ifndef COLLIDE_H
#define COLLIDE_H

#include "raylib.h"

// Maximum points the demo compares.
#define COLLIDE_MAX 3000

/**
 * @brief Count neighbours with all pairs
 *
 * Each point counts every other point within the radius, so a pair is
 * counted twice. The hash version counts the same way.
 *
 * @param pts points
 * @param n count
 * @param radius neighbour radius
 * @return ordered neighbour count
 */
int count_brute(const Vector2 *pts, int n, float radius);

/**
 * @brief Count neighbours with a spatial hash
 *
 * @param pts points
 * @param n count
 * @param radius neighbour radius
 * @return ordered neighbour count, equal to count_brute, or -1 when there are
 *         more than SPATIAL_MAX points
 */
int count_hash(const Vector2 *pts, int n, float radius);

#endif // COLLIDE_H
```

```c
// src/collide.c
#include "collide.h"
#include "spatial.h"

// Scratch ids for one query.
static int ids[SPATIAL_MAX];
// The hash, rebuilt by every count.
static spatial_t grid;

// The hash must have room for every point the demo can show.
_Static_assert(SPATIAL_MAX >= COLLIDE_MAX, "raise SPATIAL_MAX");

/**
 * @brief Squared distance between two points
 *
 * @param a first point
 * @param b second point
 * @return squared distance
 */
static float dist2(Vector2 a, Vector2 b) {
  float dx = a.x - b.x, dy = a.y - b.y;
  return dx * dx + dy * dy;
}

/**
 * @brief Neighbours of one point, all pairs
 *
 * @param pts points
 * @param n count
 * @param i point index
 * @param r2 squared radius
 * @return neighbours, not counting itself
 */
static int count_from(const Vector2 *pts, int n, int i, float r2) {
  int c = 0;
  for (int j = 0; j < n; ++j)
    if (j != i && dist2(pts[i], pts[j]) <= r2)
      ++c;
  return c;
}

int count_brute(const Vector2 *pts, int n, float radius) {
  float r2 = radius * radius;
  int total = 0;
  for (int i = 0; i < n; ++i)
    total += count_from(pts, n, i, r2);
  return total;
}

/**
 * @brief Insert every point into the hash
 *
 * @param g hash
 * @param pts points
 * @param n count
 * @return false when a point did not fit
 */
static bool fill(spatial_t *g, const Vector2 *pts, int n) {
  spatial_init(g);
  for (int i = 0; i < n; ++i)
    if (!spatial_insert(g, i, pts[i]))
      return false;
  return true;
}

int count_hash(const Vector2 *pts, int n, float radius) {
  if (!fill(&grid, pts, n))
    return -1;
  int total = 0;
  for (int i = 0; i < n; ++i)
    total += spatial_query(&grid, pts[i], radius, ids, SPATIAL_MAX) - 1;
  return total;
}
```

```c
// src/game.c
#include "game.h"
#include "collide.h"
#include "raylib.h"
#include "raymath.h"

// Points compared at start.
#define DEFAULT_N 800
// Smallest and largest point counts.
#define N_MIN 50
#define N_MAX COLLIDE_MAX
// Radius limits.
#define R_MIN 5.0f
#define R_MAX 100.0f

// The points.
static Vector2 pts[COLLIDE_MAX];
// Current count and radius.
static int n = DEFAULT_N;
static float radius = 30.0f;
// Counts from both methods.
static int brute_total, hash_total;
// Last measured milliseconds.
static float ms_brute, ms_hash;

/**
 * @brief Replace every point with a random one
 *
 * @param none
 * @return none
 */
static void regenerate(void) {
  for (int i = 0; i < COLLIDE_MAX; ++i)
    pts[i] = (Vector2){(float)GetRandomValue(0, SCREEN_W),
                       (float)GetRandomValue(0, SCREEN_H)};
}

/**
 * @brief Time one run of each counter
 *
 * @param none
 * @return none
 */
static void measure(void) {
  double t0 = GetTime();
  brute_total = count_brute(pts, n, radius);
  double t1 = GetTime();
  hash_total = count_hash(pts, n, radius);
  double t2 = GetTime();
  ms_brute = (float)((t1 - t0) * 1000.0), ms_hash = (float)((t2 - t1) * 1000.0);
}

/**
 * @brief Read the count, radius and regenerate keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_R))
    regenerate();
  int d = (int)(IsKeyPressed(KEY_RIGHT) - IsKeyPressed(KEY_LEFT));
  n = (int)Clamp((float)(n + d * 100), (float)N_MIN, (float)N_MAX);
  radius = Clamp(radius + GetMouseWheelMove() * 5.0f, R_MIN, R_MAX);
}

/**
 * @brief Read keys and measure again
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_keys();
  measure();
}

/**
 * @brief Draw every point
 *
 * @param none
 * @return none
 */
static void draw_points(void) {
  for (int i = 0; i < n; ++i)
    DrawCircleV(pts[i], 2.0f, Fade(MAROON, 0.5f));
}

/**
 * @brief Draw one timing bar
 *
 * @param y top
 * @param ms milliseconds
 * @param c color
 * @return none
 */
static void draw_bar(int y, float ms, Color c) {
  DrawRectangle(10, y, (int)fminf(ms * 4.0f, 400.0f), 8, c);
}

/**
 * @brief Draw the three counter lines
 *
 * @param none
 * @return none
 */
static void draw_counts(void) {
  DrawText(TextFormat("n %d   radius %.0f", n, radius), 10, 10, 16, DARKGRAY);
  DrawText(TextFormat("brute %d  %.2f ms", brute_total, ms_brute), 10, 30, 16,
           DARKGRAY);
  DrawText(TextFormat("hash  %d  %.2f ms", hash_total, ms_hash), 10, 50, 16,
           DARKGRAY);
}

/**
 * @brief Draw the counts, the times and the bars
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  draw_counts();
  draw_bar(70, ms_brute, RED);
  draw_bar(82, ms_hash, GREEN);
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
  draw_points();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x3D: Performance");
  regenerate();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x3D-performance-pass
make run
```

Press `Right` to grow the point count and watch the brute-force bar outrun the hash bar.

## Line by line

### `dist2`

Squared distance, the shared primitive. No square root, exact ordering.

### `count_from`

All points except `i`, within the squared radius. The `j != i` check is the self-exclusion the hash gets by subtracting one.

### `count_brute`

Sum over every point. O(n²) distance checks - the reference.

### `fill`

Clear the hash and insert every point with its index as id. It stops and returns `false` at the first point that does not fit. Rebuilding each call is O(n) and keeps the structure simple; incremental updates would be the next optimization.

### `count_hash`

-1 if the points do not fit. Otherwise one query per point, minus the self hit, summed. The hash is `static` because it takes 61,032 bytes, which is a lot to put on the stack for one call.

### `regenerate`

Random points across the window with raylib's generator. Same cloud for both counters - the comparison's premise.

### `measure`

`GetTime` around each call. One run per frame is noisy but honest; the bars show the trend. Averages or repeated runs would stabilize it.

### `update_keys`

Count steps of 100 clamped to `[50, 3000]`, radius by wheel clamped to `[5, 100]`, regenerate on `R`.

### `draw_hud`

Both counts (which must match), both times, and bars scaled 4 px per millisecond and clamped to the screen.

## Under the hood

- **Big-O vs constants.** The hash wins asymptotically; at tiny N its setup can lose. Choose based on measured size.
- **Cache locality.** Brute force streams two arrays sequentially - cache friendly - while the hash jumps between buckets. At moderate N the gap is smaller than the math suggests, which is why measurement matters.
- **Branch prediction.** The brute-force distance check is mostly taken or mostly not depending on density; the hash loop has more unpredictable branches.
- **Amortization.** Rebuilding the hash each frame costs O(n); a moving world would update only moved items.
- **Differential testing.** The slow implementation as an oracle is the standard way to validate a fast one - used for compilers, crypto, and this hash.
- **Microbenchmark hazards.** Optimizers remove unused work, the first run is cold, the OS scheduler interrupts, and frequency scaling changes timings. Pin the work (print the totals), warm up, repeat, and compare medians.
- **Profiling tools.** `0x18` covers section timers; Instruments samples where the CPU really spends time inside raylib and the system.
- **Algorithm choice.** Spatial hash, grid, quadtree, BVH (`0x33`) - all broad phases; the right one depends on distribution, movement and query shape.
- **Scaling further.** SoA layouts, SIMD over 4-8 points, and GPU compute for millions. Each is a constant-factor or scale change on top of the same algorithm.
- **When to stop.** Optimize until the frame budget is met with margin, then stop. Faster than needed is wasted complexity.

## Testing

`make test` runs `tests/collide_test.c`:

- a three-point set with known neighbours gives the same count from both
- empty and single-point sets agree
- radius zero agrees (only coincident points count)
- 500 random points agree at three radii
- 3,000 random points, the demo's maximum, agree too
- one point more than the table holds gives -1

The randomized agreement test is the lesson's core. Test at the sizes you will really run: a comparison that stopped at 500 points could not see a table that is full at 1,024.

## Common mistakes

- **Optimizing without measuring.** Effort in the wrong place.
- **Optimizing without a reference.** No proof the fast version is correct.
- **Comparing on different data.** Run both on the same input.
- **Trusting one timing.** Noise hides the truth; repeat.
- **Ignoring small inputs.** The constant factor can lose at low N.
- **Forgetting the self hit.** The hash total is off by N.
- **Ignoring a refused insert.** The fast version is fast because it skipped the work.
- **Letting the compiler remove the work.** Use the results.
- **Stopping too early or too late.** Measure against the budget.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The two counts on the screen are the same number at every point count and radius.
- Press `Right` until n is 3000: they still match, and the red bar is much longer than the green one.
- Set `SPATIAL_MAX` in `spatial.h` to 1024 and build: the compiler stops with "raise SPATIAL_MAX". Set it back to 3000.
- `make test` passes, including 3,000 points.

## Exercises

1. Average each measurement over 10 frames and compare stability.
2. Find the crossover N where the hash first beats brute force.
3. Add a uniform grid (array of buckets) and compare with the hash.
4. Store points in SoA arrays and measure the difference.
5. Profile inside `count_hash` (fill vs query) with section timers.
6. Add moving points and update the hash incrementally.
7. Vectorize `count_from` and check the assembly.
8. Compare `-O0` and `-O2` builds and explain the ratios.

## Answers

1. Add up 10 measurements, divide, and show the result only then. The single numbers jump when the system does something else; the average moves far less. Showing the smallest of the 10 is even steadier.
2. On an Apple M2 Max with radius 30 it is between 20 and 30 points. Loop over n, repeat each count 20,000 times so the clock can measure it, and stop at the first n where the hash is faster.
3. The window needs 25 x 15 = 375 cells. No two cells share a list, so neither hashing nor stamps are needed, and the query gets simpler. Check it against `count_brute` with the same tests.
4. Keep `float x[]` and `float y[]`. Here a `Vector2` already holds only these two numbers, so little memory is wasted, and the gain comes mostly from the compiler handling several points at once.
5. Time `fill` and the query loop separately. With many points nearly all the time goes to the queries, because each looks at many candidates, while an insert takes a few steps.
6. When a point moves, compare its old and new cell. If they are equal, update only the position. At 60 pixels per second a point changes its cell of 32 pixels about every half second, so most frames need no relinking.
7. Put the comparison into a sum without `if`: `c += dist2(...) <= r2`, and subtract the point itself at the end. Then look at `clang -O2 -S`: instructions with registers like `v0.4s` work on four numbers at once on Apple chips.
8. At `-O0` every variable goes to memory and back and small functions are really called; at `-O2` they are merged and kept in registers. Expect both counters to get several times faster, but not by the same factor. Compare only builds with the same flags.

## What you learned

- Measure first; optimize the algorithm before the constants.
- Complexity describes growth; constants decide small inputs.
- A differential test against a slow reference makes optimization safe.
- The spatial hash beats the double loop by looking only at nearby points, about 4 to 10 times faster at the sizes in this demo.
- A fixed table needs room for the largest input, and a refused insert must be reported.
- The differential test found a real double-count bug in the hash, fixed with visit stamps and propagated back to `0x33`.
- Benchmarks are noisy; one run per frame is a trend, not a verdict.

## Next

[Lesson 0x3E - Packaging](chapter-0x3E-packaging.md): turning the demo into a double-clickable `.app`.
