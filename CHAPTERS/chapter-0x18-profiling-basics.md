# Lesson 0x18 - Profiling Basics

> **Before you start:** [Lesson 0x17 - Save and Load](chapter-0x17-save-and-load.md)
>
> **Goal:** measure where the frame time goes instead of guessing. Time sections of the loop, keep a rolling window of samples, and read the average, the maximum and how often the frame budget was exceeded.
>
> **Files:** [`lessons/0x18-profiling-basics/`](../lessons/0x18-profiling-basics/)

Controls: `H` toggles expensive work, `R` clears the samples, `Esc` exits.

By the end you will be able to explain what a frame budget is, why milliseconds beat FPS, why averages hide stutter, what a sampling profiler does differently from manual timing, and what measurement overhead is.

## What you need

- Lesson `0x17` finished
- `clang-format` for the format check

## Why profile

Humans are bad at guessing what is slow. The code that looks expensive is often fast (a few math operations), and the code that looks innocent is often slow (a hidden allocation, a texture switch, a string format). Profiling replaces guesses with numbers.

The question is never "how fast is the game?" but "which part of the frame costs how much, and how often?"

## FPS versus milliseconds

Frames per second is what players quote, but it is a reciprocal, and reciprocals mislead:

| FPS | Frame time |
| --- | --- |
| 144 | 6.94 ms |
| 60 | 16.67 ms |
| 30 | 33.33 ms |
| 15 | 66.67 ms |

Going from 30 to 60 FPS saves 16.7 ms per frame. Going from 144 to 240 saves only 2.8 ms. The same "60 FPS improvement" is a different amount of work depending on where you start. Milliseconds add up linearly; FPS does not.

The **frame budget** is the time one frame may take: 16.67 ms at 60 FPS. Everything - update, draw, audio, input - must fit inside it.

## Averages hide the worst frames

Suppose 99 frames take 10 ms and one takes 110 ms. The average is 11 ms - "well within budget" - yet the player saw a 110 ms freeze, which is a visible hitch.

Three numbers tell the real story:

- **average**: the typical cost
- **maximum**: the worst case in the window
- **over budget**: how many frames were late

Players feel the spikes, so maximum and over-budget counts matter more than the average. Commercial tools also report percentiles ("1% low FPS"), which are the same idea.

## Rolling samples

Keeping every frame forever is unbounded. A **ring buffer** of the last N samples gives a moving window in fixed memory:

```
index:              0    1    2    3
after 4 samples:  [ a ][ b ][ c ][ d ]   next = 0, count = 4
after 5 samples:  [ e ][ b ][ c ][ d ]   next = 1, count = 4
                         ^
                         a is gone, b is now the oldest
```

`prof_add` writes at `next`, advances `next` with `% N`, and grows `count` until full. The aggregate functions walk `count` entries - order does not matter for sum, min or max.

## Manual timing

`GetTime()` returns seconds as a `double` from a monotonic clock - it only moves forward and is unaffected by wall-clock adjustments. Time a section by reading it before and after:

```c
double t0 = GetTime();
update();
double ms = (GetTime() - t0) * 1000.0;
```

This is **instrumentation profiling**: you insert the timers. It is simple, portable and precise enough for sections of a frame. Its costs:

- The clock read itself takes time (tens of nanoseconds), which matters if you time something tiny.
- It measures CPU wall time, not GPU time. `draw()` returning does not mean the GPU finished.
- You choose what to measure; something you did not instrument stays invisible.

A **sampling profiler** takes a different approach: it periodically interrupts the program and records the call stack, building a statistical picture of where time is spent without changing the code. Instruments on macOS, or the `sample` command, do this. Manual timers are for known sections; sampling profilers are for discovering unknown hot spots.

## The demo

Three timers - `update`, `draw`, and the whole `frame` - each keeping 120 samples. Each row shows average, maximum, and how many samples were late, with a bar for the average. Late means more than 17.67 ms, the budget plus 1 ms. The slack is needed because a capped frame never takes exactly 16.67 ms: it lands a little under or over, and without slack about half of all perfectly good frames would be counted.

Press `H`: the update does 30 million square roots per frame. Measured on an Apple silicon Mac, 20 million take 18.5 ms, so 30 million take about 28 ms, more than the whole budget. Watch the update bar grow, the frame bar grow, and the late counts climb. If your computer is faster and nothing is late, raise `HEAVY_LOOPS`. Press `H` again and it recovers.

The heavy loop writes to a `volatile` sink so the compiler cannot delete it - an unused result is otherwise free to optimize away.

## New words

| Word | Meaning |
| --- | --- |
| profiling | measuring where time is spent |
| frame budget | milliseconds allowed per frame |
| sample | one timing measurement |
| rolling window | the most recent N samples |
| average / max / min | aggregate statistics of the window |
| over budget | samples slower than the budget |
| instrumentation | timers inserted into the code |
| sampling profiler | periodically captures the call stack instead |
| hot path | code that runs frequently and costs the most |
| overhead | the cost of measuring itself |
| monotonic clock | a clock that only moves forward |
| percentile | the value below which a fraction of samples fall |

## The code

```
src/
  main.c      <- entry point
  game.c      <- the timed loop and display
  game.h
  prof.c      <- rolling samples and statistics
  prof.h
tests/
  prof_test.c <- empty, one, stats, ring, over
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
// src/prof.h
#ifndef PROF_H
#define PROF_H

// Number of samples kept per timer.
#define PROF_SAMPLES 120

/**
 * @brief Rolling samples of one timing section, in milliseconds
 */
typedef struct {
  float samples[PROF_SAMPLES]; // Newest overwrites oldest.
  int count;                   // Valid samples.
  int next;                    // Next slot to write.
} prof_t;

/**
 * @brief Forget every sample
 *
 * @param p timer
 * @return none
 */
void prof_init(prof_t *p);

/**
 * @brief Record one measurement
 *
 * @param p timer
 * @param ms duration in milliseconds
 * @return none
 */
void prof_add(prof_t *p, float ms);

/**
 * @brief Mean of the kept samples
 *
 * @param p timer
 * @return average in milliseconds, 0 when empty
 */
float prof_avg(const prof_t *p);

/**
 * @brief Largest kept sample
 *
 * @param p timer
 * @return maximum in milliseconds
 */
float prof_max(const prof_t *p);

/**
 * @brief Smallest kept sample
 *
 * @param p timer
 * @return minimum in milliseconds
 */
float prof_min(const prof_t *p);

/**
 * @brief How many samples exceeded a budget
 *
 * @param p timer
 * @param ms budget in milliseconds
 * @return number of samples above it
 */
int prof_over(const prof_t *p, float ms);

#endif // PROF_H
```

```c
// src/prof.c
#include "prof.h"

void prof_init(prof_t *p) {
  p->count = 0;
  p->next = 0;
}

void prof_add(prof_t *p, float ms) {
  p->samples[p->next] = ms;
  p->next = (p->next + 1) % PROF_SAMPLES;
  if (p->count < PROF_SAMPLES)
    ++p->count;
}

float prof_avg(const prof_t *p) {
  float sum = 0.0f;
  for (int i = 0; i < p->count; ++i)
    sum += p->samples[i];
  return p->count ? sum / (float)p->count : 0.0f;
}

float prof_max(const prof_t *p) {
  float v = 0.0f;
  for (int i = 0; i < p->count; ++i)
    if (p->samples[i] > v)
      v = p->samples[i];
  return v;
}

float prof_min(const prof_t *p) {
  float v = p->count ? p->samples[0] : 0.0f;
  for (int i = 1; i < p->count; ++i)
    if (p->samples[i] < v)
      v = p->samples[i];
  return v;
}

int prof_over(const prof_t *p, float ms) {
  int n = 0;
  for (int i = 0; i < p->count; ++i)
    if (p->samples[i] > ms)
      ++n;
  return n;
}
```

```c
// src/game.c
#include "game.h"
#include "prof.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Frame budget in milliseconds (60 FPS).
#define BUDGET (1000.0f / 60.0f)
// A frame counts as late above this many milliseconds.
#define LATE_MS (BUDGET + 1.0f)
// Iterations of the heavy loop.
#define HEAVY_LOOPS 30000000
// Bar length in pixels per millisecond.
#define BAR_SCALE 10.0f

// Update time.
static prof_t update_prof;
// Draw time.
static prof_t draw_prof;
// Whole frame time.
static prof_t frame_prof;
// Whether the heavy work runs.
static bool heavy;
// Keeps the heavy loop from being optimized away.
static volatile float sink;

/**
 * @brief Simulate expensive work when heavy mode is on
 *
 * @param none
 * @return none
 */
static void burn(void) {
  if (!heavy)
    return;
  float x = 0.0f;
  for (int i = 0; i < HEAVY_LOOPS; ++i)
    x += sqrtf((float)i);
  sink = x;
}

/**
 * @brief Forget every sample
 *
 * @param none
 * @return none
 */
static void reset_profiles(void) {
  prof_init(&update_prof);
  prof_init(&draw_prof);
  prof_init(&frame_prof);
}

/**
 * @brief Handle keys and run optional heavy work
 *
 * @param none
 * @return none
 */
static void update(void) {
  burn();
  if (IsKeyPressed(KEY_H))
    heavy = !heavy;
  if (IsKeyPressed(KEY_R))
    reset_profiles();
}

/**
 * @brief Draw one timed section
 *
 * @param name label
 * @param p timer
 * @param y top of the row in pixels
 * @return none
 */
static void draw_stat(const char *name, const prof_t *p, int y) {
  float avg = prof_avg(p);
  DrawText(TextFormat("%-6s avg %5.2f ms  max %5.2f ms  over %d", name, avg,
                      prof_max(p), prof_over(p, LATE_MS)),
           10, y, 16, DARKGRAY);
  DrawRectangle(10, y + 18, (int)(avg * BAR_SCALE), 8, MAROON);
}

/**
 * @brief Draw all three timers and the key hints
 *
 * @param none
 * @return none
 */
static void draw_stats(void) {
  draw_stat("update", &update_prof, 40);
  draw_stat("draw", &draw_prof, 100);
  draw_stat("frame", &frame_prof, 160);
  DrawText("H: heavy work   R: reset   Esc: quit", 10, 220, 16, GRAY);
}

/**
 * @brief Time the update
 *
 * @param none
 * @return none
 */
static void sample_update(void) {
  double t0 = GetTime();
  update();
  prof_add(&update_prof, (float)((GetTime() - t0) * 1000.0));
}

/**
 * @brief Draw one frame, timing it up to EndDrawing, which waits
 *
 * @param none
 * @return none
 */
static void sample_draw(void) {
  double t0 = GetTime();
  BeginDrawing();
  ClearBackground(RAYWHITE);
  draw_stats();
  prof_add(&draw_prof, (float)((GetTime() - t0) * 1000.0));
  EndDrawing();
}

/**
 * @brief Record the whole frame
 *
 * @param t0 frame start in seconds
 * @return none
 */
static void sample_frame(double t0) {
  prof_add(&frame_prof, (float)((GetTime() - t0) * 1000.0));
}

/**
 * @brief Run the game loop until the window closes
 *
 * @param none
 * @return none
 */
static void loop(void) {
  while (!WindowShouldClose()) {
    double t0 = GetTime();
    sample_update();
    sample_draw();
    sample_frame(t0);
  }
}

/**
 * @brief Set up the window cap and the timers
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  SetTargetFPS(60);
  reset_profiles();
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x18: Profiling");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x18-profiling-basics
make run
```

## Line by line

### `prof_t`

```c
typedef struct {
  float samples[PROF_SAMPLES];
  int count;
  int next;
} prof_t;
```

A fixed array plus two indices: how many samples are valid, and where the next one goes. The samples are milliseconds as floats - enough precision for microsecond-scale differences in a 16 ms budget.

### `prof_init`

```c
p->count = 0;
p->next = 0;
```

Old samples stay in the array but are ignored while `count` is 0. There is no need to zero them.

### `prof_add`

```c
p->samples[p->next] = ms;
p->next = (p->next + 1) % PROF_SAMPLES;
if (p->count < PROF_SAMPLES)
  ++p->count;
```

Write, advance with wrap, and grow the valid count until the window is full. After that, each add overwrites the oldest - the rolling window from `0x13`'s log ring, reused.

### `prof_avg`, `prof_max`, `prof_min`

Each walks the valid samples. `prof_avg` divides by `count` (guarding zero), `prof_max` starts at 0 and `prof_min` starts at the first sample. Order in the ring does not matter for any of them.

### `prof_over`

Counts samples above the budget. This is the "how many frames were late?" number that the average cannot show.

### `burn`

```c
if (!heavy)
  return;
float x = 0.0f;
for (int i = 0; i < HEAVY_LOOPS; ++i)
  x += sqrtf((float)i);
sink = x;
```

Thirty million square roots. `sink` is `volatile`, so the compiler must actually store the result - without it, the loop has no visible effect and the optimizer may remove it.

### `sample_update`, `sample_draw`, `sample_frame`

Read the clock, run the section, read it again, convert seconds to milliseconds. `sample_frame` takes the frame start so it covers both sections plus the wait at the end.

`sample_draw` stops its clock *before* `EndDrawing`. That function shows the picture and then sleeps until the next frame is due. In a test with the 60 FPS cap, the drawing up to that point took 0.013 ms, and with `EndDrawing` included 17.685 ms. A draw timer around both would blame drawing for time spent asleep.

### `loop`

The timed loop. Each iteration brackets update and draw, then records the whole frame. The measurements feed the same ring buffers the HUD reads.

### `draw_stat`

```c
DrawText(TextFormat("%-6s avg %5.2f ms  max %5.2f ms  over %d", name, avg,
                    prof_max(p), prof_over(p, LATE_MS)),
         10, y, 16, DARKGRAY);
DrawRectangle(10, y + 18, (int)(avg * BAR_SCALE), 8, MAROON);
```

`%-6s` left-justifies the name in six characters so the columns line up; `%5.2f` pads numbers to a fixed width. The bar length is the average scaled by 10 pixels per millisecond, so 16.67 ms fills 166 pixels - a visual budget.

## Under the hood

- **`GetTime` is monotonic.** It comes from a high-resolution system clock and never jumps backward, unlike wall-clock time that can be adjusted. Converting to `double` seconds keeps precision in the microsecond range.
- **Measurement overhead.** Each `GetTime` call is nanoseconds, but timing a 10-microsecond section adds a measurable percentage. Time sections that are large enough to matter.
- **CPU time, not GPU time.** `draw()` queues commands; the GPU may finish later. Real GPU profiling needs Metal/OpenGL timer queries or Instruments' GPU track.
- **Optimization and dead code.** Removing the observer changes the observed. `volatile` is a blunt tool that forces the access; benchmarks that forget it measure nothing.
- **Frame pacing.** With `SetTargetFPS(60)` the loop sleeps, so the frame timer includes sleep. The update and draw timers exclude it, because the draw timer stops before `EndDrawing`. That is why the frame average sits near 16.7 ms while the sum of the sections is smaller.
- **Percentiles.** Sorting the window and taking the 95th value gives a "worst 5%" number, more stable than the single maximum. It needs a sorted copy - an exercise.
- **Sampling profilers.** Instruments' Time Profiler or `sample <pid>` interrupt the process and aggregate stacks, showing which functions dominate without any code changes. Use them first to find the area, then manual timers to track it precisely.
- **Ring vs unbounded.** A rolling window reacts to changes within seconds and uses constant memory; the full history would need aggregation or storage.
- **Determinism.** Profiling changes timing and can hide or expose race conditions. It measures the system, not a frozen ideal.

## Testing

`make test` runs `tests/prof_test.c` against the real `prof.c`:

- a new timer is empty and reports zeros
- one sample is its own average, minimum and maximum
- samples 1, 2, 3 aggregate to average 2, min 1, max 3
- after `PROF_SAMPLES + 10` samples the window keeps 120, with max 130 and min 11
- the over-budget count respects the threshold

The ring test is the important one: it proves the oldest samples are dropped and the aggregates use only the window.

## Common mistakes

- **Trusting the average.** It hides spikes; read max and over-budget too.
- **Measuring an optimized-away loop.** Use the result or mark it `volatile`.
- **Timing too small a section.** Clock overhead dominates.
- **Comparing FPS linearly.** Convert to milliseconds.
- **Assuming `draw` finished on the GPU.** It queued the work.
- **Forgetting to reset between experiments.** Old samples pollute the window.
- **Profiling one machine only.** Different hardware has different hot spots.

## Checkpoint

Before moving on, check that you can say yes to each line:

- With `H` on, the update time rises clearly.
- With `H` off, the average falls back once 120 new samples have replaced the old ones.
- `R` clears the statistics.
- `make test` finishes without an assertion message.

## Exercises

1. Add a sorted percentile (`p95`) by copying the window and sorting it.
2. Color the bar red when the maximum exceeds the budget.
3. Add a fourth timer for `EndDrawing`, turn on heavy work, and watch the sleep shrink as the update grows.
4. Show a histogram of the frame samples in five buckets.
5. Run under `sample <pid>` while the heavy mode is on and compare with the manual timers.
6. Log the worst frame's timestamp to the log from `0x13`.
7. Add a moving-average line over the samples.
8. Measure with `-O0` and `-O2` and explain the difference.

## Answers

1. Copy the samples, `qsort` them, and take index `0.95 * (count - 1)`. Sorting the ring itself would destroy the order of the samples.
2. Compare `prof_max` with the budget of 16.67 ms and choose `RED` or `GREEN`.
3. `EndDrawing` contains the waiting for the frame cap. As the update grows the wait shrinks, and the total stays near 16.7 ms until the budget is used up.
4. Divide the range into five equal parts and count the samples in each. Two separated peaks mean stutter, which an average hides.
5. Most samples should be in the heavy loop, which agrees with the timer. `sample` also shows functions you did not think of timing.
6. Remember the largest sample and `GetTime()` at that moment. Log it only when the record is beaten, or the log itself costs time.
7. Average the last 10 samples for each point. The line is smoother but reacts later.
8. At `-O2` the compiler keeps values in registers and removes repeated work, so the same loop is faster. Always measure the build you ship.

## What you learned

- Profiling replaces guesses with measurements.
- Milliseconds are the honest unit; the frame budget is 16.67 ms at 60 FPS.
- Averages hide stutter - keep max and over-budget counts.
- A ring buffer gives a rolling window in fixed memory.
- `GetTime` is monotonic; instrumented timers measure CPU wall time of the sections you choose.
- Sampling profilers find unknown hot spots; manual timers track known ones.
- Measurement has overhead, and optimizers can delete unobserved work.

## Next

[Lesson 0x19 - Git and Asset Layout](chapter-0x19-git-and-asset-layout.md): versioning
the project and organizing source and binary assets.
