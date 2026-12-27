# Lesson 0xE6 - Performance Milestone

> **Before you start:** [Lesson 0xE5 - Optimization](chapter-0xE5-optimization.md)
>
> **Goal:** we have measured time, memory and loading. Now we decide what is good enough. We write down five limits, let the bot play the whole campaign, and let the program say "met" or "missed". By the end you will be able to set a goal with a reason and check it with one command.
>
> **Files:** [`lessons/0xE6-performance-milestone/`](../lessons/0xE6-performance-milestone/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. `F3` shows and hides the measurements.

## What you need

- Lesson `0xE5` (optimization) finished
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| goal | a limit together with a promise to keep it |
| limit | the largest value that is still good |
| milestone | a point where all parts so far work together |
| reserve | room between the measured value and the limit |
| exit code | the number a program returns; 0 means success |

## A number is not a judgment

"The slow frame takes 0.48 ms." Is that good? Without a limit nobody can say. And without a limit, somebody will find next week that 0.45 would be nicer, and will work for days on something no player can feel.

A goal ends that. It has three parts: what we measure, the largest value we accept, and the reason. Here are ours:

| Goal | Limit | Reason |
| --- | --- | --- |
| slow frame | 4 ms | a quarter of 16.7 ms, so a computer four times slower still keeps up |
| worst frame | 16.7 ms | not even the worst frame should cost a beat |
| load a level | 100 ms | "Try again" should feel instant |
| pictures and sounds | 1000 ms | one second of patience at the start |
| most memory | 128 MB | small beside the 8 GB of a common laptop |

Limits belong to a kind of computer. If I meet them on a fast machine with little reserve, they are worthless for everybody else. That is why the percentage matters as much as the word "met".

## What I measured

`./build/goals` loads everything, lets the bot play all six levels, and keeps the largest value it saw for each goal. The machine is a Mac Studio with an Apple M2 Max, 12 processor cores and 32 GB of memory, macOS 27.3.1, raylib 6.2, on December 26, 2026.

```text
slow frame               0.48 of    4.0 ms,  12.1%  met
worst frame              5.11 of   16.7 ms,  30.6%  met
load a level             0.37 of  100.0 ms,   0.4%  met
pictures and sounds    131.42 of 1000.0 ms,  13.1%  met
most memory             55.33 of  128.0 MB,  43.2%  met
every goal is met
```

Every goal is met, and the largest share is 43%, for the memory. The most interesting line is the second one. The worst of 23,014 frames took 5.11 ms, ten times more than a slow one. In `0xE5` the worst frame of the first level was 6.19 ms, and of all other levels about 1 ms. I looked for it: it is always the very first frame of the first level, and nearly all of it is waiting for the graphics card, which probably prepares something once. A player sees nothing of it, because it still fits into one beat.

**Not in these numbers:** the status bar, the menus and the opening of the window. The display of my machine was off, and then macOS opens no window. The panel in the running game checks the first two goals for you, with everything included.

## A goal in the running game

The panel uses the same table. When the slow frames of the last four seconds pass their limit, the line ends with "TOO SLOW". So a level you build yourself tells you at once if it is too much for your computer.

## All parts together

This is a milestone, so we look at the whole block once. Each lesson added one tool, and they build on each other:

```text
stopwatch (0xE0)
  +-- frame times (0xE0) ---- slow, worst ----+
  +-- laps (0xE2) ----------- loading --------+--> goals (0xE6)
  +-- budget (0xE3) --------- update, draw ---+
  +-- profiler (0xE4) ------- where?          |
memory (0xE1) --------------- peak -----------+
```

The profiler is not connected to a goal on purpose. It does not answer "good enough?" but "where?". We ask it only when a goal is missed.

## The code

```text
src/
  goals.h, goals.c   <- new: the table of limits
  meter.c            <- changed: warns when the game is too slow
tools/
  goals.c            <- new: plays the campaign and judges
tests/
  goals_test.c       <- new
Makefile             <- changed: one more tool for make measure
```

These files did not change. Each one was explained in the lesson on the right:

| Files in `src/` | What they do | Lesson |
| --- | --- | --- |
| `json.h`, `json.c` | turns JSON text into values | `0x62` |
| `textfile.h`, `textfile.c` | reads a whole text file | `0x62` |
| `tiledmap.h`, `tiledmap.c` | reads a Tiled map | `0x62` |
| `sectors.h`, `sectors.c` | floor and ceiling heights per cell | `0x62` |
| `path.h`, `path.c` | shortest ways on a grid | `0x36` |
| `rng.h`, `rng.c` | random numbers from a seed | `0x0E` |
| `health.h`, `health.c` | health, armor and damage | `0x8A` |
| `ticker.h`, `ticker.c` | fixed steps from frame times | `0x0B` |
| `defs.h`, `defs.c` | tables of weapons, enemies and items | `0xC0` |
| `level.h`, `level.c` | a map in play: heights, collisions, sight | `0xC0` |
| `campaign.h`, `campaign.c` | the list of the six levels | `0xC0` |
| `sim.h`, `sim.c` | the whole state of a level and its step | `0xC1`, complete in `0xC6` |
| `player.h`, `player.c` | walking, looking, falling | `0xC1` |
| `mover.h`, `mover.c` | doors and lifts | `0xC1` |
| `lines.h`, `lines.c` | what happens when a line is used or crossed | `0xC1` |
| `world.h`, `world.c` | draws walls, floors and ceilings | `0xC1` |
| `item.h`, `item.c` | picking things up | `0xC2` |
| `sprites.h`, `sprites.c` | draws enemies and items | `0xC2` |
| `arms.h`, `arms.c` | weapons and ammunition | `0xC3` |
| `shot.h`, `shot.c` | bullets, rockets, fireballs | `0xC3` |
| `hud.h`, `hud.c` | status bar and weapon picture | `0xC3` |
| `view.h`, `view.c` | camera and the order of drawing | `0xC3` |
| `enemy.h`, `enemy.c` | what enemies do | `0xC4` |
| `audio.h`, `audio.c` | plays the sounds | `0xC5` |
| `bot.h`, `bot.c` | a program that plays | `0xC5` |
| `flow.h`, `flow.c` | the run through the levels | `0xC7` |
| `intro.h`, `intro.c` | the typed story | `0xC8` |
| `menu.h`, `menu.c` | moving through and drawing menus | `0xC8`, `0xC9` |
| `settings.h`, `settings.c` | the options and their file | `0xCA` |
| `binds.h`, `binds.c` | the keys and their file | `0xCB` |
| `codec.h`, `codec.c` | numbers to bytes and back, checksum | `0xCC` |
| `savegame.h`, `savegame.c` | the whole game as a file | `0xCC`, version in `0xDE` |
| `ending.h`, `ending.c` | results of a level and of the run | `0xCD` |
| `main.c` | calls `game_run` | `0xC0` |
| `game.h` | names `game_run` | `0xC0` |
| `polish.h`, `polish.c` | shaking, flashes, sparks and footsteps | `0xDA` |
| `polish_draw.h`, `polish_draw.c` | draws and plays them | `0xDA` |
| `notes.h`, `notes.c` | turns the changes into release notes | `0xDD` |
| `version.h` | the one version number | `0xDE` |
| `credits.h`, `credits.c` | names after the ending | `0xDF` |
| `shell.h`, `shell.c` | the screens and menus as one list | `0xCE`, credits in `0xDF` |
| `game.c` | the game loop | `0xCE`, this block |
| `stopwatch.h`, `stopwatch.c` | milliseconds on a steady clock | `0xE0` |
| `frametime.h`, `frametime.c` | average, slow and worst time | `0xE0` |
| `panel.h`, `panel.c` | lines of text over the picture | `0xE0` |
| `meter.h`, `meter.c` | measures the running game, `F3` | `0xE0`, grows until `0xE6` |
| `memuse.h`, `memuse.c` | most memory in use | `0xE1` |
| `laps.h`, `laps.c` | times of one job after the other | `0xE2` |
| `budget.h`, `budget.c` | the parts of a frame | `0xE3` |
| `prof.h`, `prof.c` | named zones that measure | `0xE4` |
| `shape.h`, `shape.c` | the level as triangles | `0xE5` |

```c
// src/goals.h
#ifndef GOALS_H
#define GOALS_H

#include <stdbool.h>

/**
 * @brief What is measured
 */
typedef enum {
  GOAL_WORK,   // Work of a slow frame.
  GOAL_JERK,   // Work of the worst frame.
  GOAL_LEVEL,  // Loading one level.
  GOAL_START,  // Loading pictures and sounds at the start.
  GOAL_MEMORY, // Most memory in use.
  GOAL_COUNT,  // Number of goals.
} goal_id_t;

/**
 * @brief One limit
 */
typedef struct {
  const char *name; // What is measured.
  float limit;      // Largest value that is still good.
  const char *unit; // Unit of the limit.
} goal_t;

/**
 * @brief Table of limits, indexed by goal_id_t
 */
extern const goal_t GOALS[GOAL_COUNT];

/**
 * @brief Whether a value keeps its limit
 *
 * @param id goal
 * @param value measured value
 * @return true up to the limit, false above it and for a value that is no
 * number
 */
bool goal_met(goal_id_t id, float value);

/**
 * @brief How much of the limit is used
 *
 * @param id goal
 * @param value measured value
 * @return percent, 100 at the limit
 */
float goal_used(goal_id_t id, float value);

#endif // GOALS_H
```

```c
// src/goals.c
#include "goals.h"

const goal_t GOALS[GOAL_COUNT] = {
    [GOAL_WORK] = {"slow frame", 4.0f, "ms"},
    [GOAL_JERK] = {"worst frame", 16.7f, "ms"},
    [GOAL_LEVEL] = {"load a level", 100.0f, "ms"},
    [GOAL_START] = {"pictures and sounds", 1000.0f, "ms"},
    [GOAL_MEMORY] = {"most memory", 128.0f, "MB"},
};

bool goal_met(goal_id_t id, float value) { return value <= GOALS[id].limit; }

float goal_used(goal_id_t id, float value) {
  return 100.0f * value / GOALS[id].limit;
}
```

```c
// src/meter.c
#include "meter.h"
#include "frametime.h"
#include "goals.h"
#include "laps.h"
#include "memuse.h"
#include "panel.h"
#include "prof.h"
#include "raylib.h"
#include "stopwatch.h"

// Rate the budget is made for, in frames per second.
#define RATE 60

// Frame times of the last seconds.
static frametime_t frames;
// Parts of the current frame.
static budget_t budget;
// Work of the last frames.
static frametime_t work;
// Parts of the last loading.
static laps_t loading;
// True while the panel is shown.
static bool shown;

void meter_frame(float ms) {
  frametime_add(&frames, ms), frametime_add(&work, budget_work(&budget));
  budget_start(&budget, watch_ms());
}

void meter_part(part_t p) { budget_end(&budget, p, watch_ms()); }

void meter_load(void) { laps_start(&loading, watch_ms()); }

void meter_loaded(const char *name) {
  float ms = laps_mark(&loading, name, watch_ms());
  TraceLog(LOG_INFO, "LOAD: %s %.1f ms", name, ms);
}

void meter_toggle(void) { shown = !shown, prof_enable(shown); }

/**
 * @brief Write the frame times
 *
 * @param none
 * @return none
 */
static void draw_pace(void) {
  pace_t p = frametime_pace(&frames);
  panel_line(TextFormat("frame %.1f ms, %.0f per second", p.average,
                        pace_rate(p.average)));
  panel_line(TextFormat("slow %.1f ms, worst %.1f ms", p.slow, p.worst));
}

/**
 * @brief Write how much of the budget the work needs
 *
 * @param none
 * @return none
 */
static void draw_budget(void) {
  pace_t p = frametime_pace(&work);
  panel_line(TextFormat("work %.2f ms, %.0f%% of %.1f ms", p.average,
                        budget_share(p.average, RATE), budget_limit(RATE)));
  bool ok = goal_met(GOAL_WORK, p.slow) && goal_met(GOAL_JERK, p.worst);
  panel_line(TextFormat("slow work %.2f ms, worst %.2f ms%s", p.slow, p.worst,
                        ok ? "" : ", TOO SLOW"));
}

/**
 * @brief Write the memory
 *
 * @param none
 * @return none
 */
static void draw_memory(void) {
  panel_line(TextFormat("memory %.1f MB at most", memuse_mb(memuse_peak())));
}

/**
 * @brief Write the parts of the last loading
 *
 * @param none
 * @return none
 */
static void draw_loading(void) {
  for (int i = 0; i < loading.count; ++i)
    panel_line(TextFormat("load %s %.1f ms", loading.name[i], loading.ms[i]));
}

/**
 * @brief Write the zones of the profiler
 *
 * @param none
 * @return none
 */
static void draw_zones(void) {
  for (int i = 0; i < prof_count(); ++i) {
    zone_t z = prof_zone(i);
    float ms = z.calls > 0 ? (float)(prof_own(&z) / z.calls) : 0.0f;
    panel_line(TextFormat("%s %.4f ms", z.name, ms));
  }
}

void meter_draw(void) {
  if (!shown)
    return;
  panel_begin(), draw_pace(), draw_budget();
  draw_memory(), draw_loading(), draw_zones();
}
```

```c
// tools/goals.c
#include "goals.h"
#include "audio.h"
#include "campaign.h"
#include "canvas.h"
#include "frametime.h"
#include "hud.h"
#include "memuse.h"
#include "polish_draw.h"
#include "replay.h"
#include "sprites.h"
#include "stopwatch.h"
#include "world.h"
#include <math.h>
#include <stdio.h>

// Work of every frame of a level in milliseconds.
static float work[REPLAY_MAX];
// Largest value of every goal so far.
static float worst[GOAL_COUNT];

/**
 * @brief Remember a value when it is the largest one
 *
 * @param id goal
 * @param value measured value
 * @return none
 */
static void note(goal_id_t id, float value) {
  worst[id] = fmaxf(worst[id], value);
}

/**
 * @brief Load pictures and sounds as the game does
 *
 * @param none
 * @return true on success
 */
static bool start(void) {
  double begin = watch_ms();
  bool ok = audio_load() && polish_load();
  ok = world_load() && sprites_load() && hud_load() && ok;
  note(GOAL_START, (float)(watch_ms() - begin));
  return ok && replay_load(0) && (replay_draw(), canvas_wait(), true);
}

/**
 * @brief Play one step and draw it
 *
 * @param c command of the bot
 * @return milliseconds of work
 */
static float frame(const cmd_t *c) {
  double begin = watch_ms();
  sim_tick(replay_sim(), c), replay_draw(), canvas_wait();
  return (float)(watch_ms() - begin);
}

/**
 * @brief Load a level and note how long it took
 *
 * @param level number in the campaign
 * @return true on success
 */
static bool load(int level) {
  double begin = watch_ms();
  bool ok = replay_load(level);
  return note(GOAL_LEVEL, (float)(watch_ms() - begin)), ok;
}

/**
 * @brief Note the frames of one level
 *
 * @param p what the frame times say
 * @return none
 */
static void judge(pace_t p) {
  note(GOAL_WORK, p.slow), note(GOAL_JERK, p.worst);
}

/**
 * @brief Load a level and let the bot play it
 *
 * @param level number in the campaign
 * @return true when the bot finished it
 */
static bool play(int level) {
  int n = 0;
  cmd_t c;
  for (bool ok = load(level); ok && replay_think(&c); ++n)
    work[n] = frame(&c);
  return judge(pace_of(work, n)), replay_sim()->status == SIM_DONE;
}

/**
 * @brief Print one goal
 *
 * @param id goal
 * @param value largest measured value
 * @return true when it is met
 */
static bool print(goal_id_t id, float value) {
  const goal_t *g = &GOALS[id];
  printf("%-20s %8.2f of %6.1f %s, %5.1f%%", g->name, value, g->limit, g->unit,
         goal_used(id, value));
  return puts(goal_met(id, value) ? "  met" : "  MISSED"), goal_met(id, value);
}

/**
 * @brief Print all goals
 *
 * @param none
 * @return true when all are met
 */
static bool report(void) {
  bool ok = true;
  for (int i = 0; i < GOAL_COUNT; ++i)
    ok = print((goal_id_t)i, worst[i]) && ok;
  return ok;
}

/**
 * @brief Play the campaign and judge it
 *
 * @param none
 * @return 0 when every goal is met
 */
int main(void) {
  bool ok = canvas_open() && start();
  for (int i = 0; i < CAMPAIGN_COUNT && ok; ++i)
    ok = play(i);
  note(GOAL_MEMORY, memuse_mb(memuse_peak()));
  ok = report() && ok, audio_unload();
  return puts(ok ? "every goal is met" : "not good enough"), !ok;
}
```

```c
// tests/goals_test.c
#include "budget.h"
#include "campaign.h"
#include "frametime.h"
#include "goals.h"
#include "laps.h"
#include "prof.h"
#include "sim.h"
#include "stopwatch.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// Frames of the made-up second.
#define FRAMES 60

// Time on the clock of the tests.
static double now;
// Level in play.
static sim_t sim;

/**
 * @brief Clock that only moves when the test moves it
 *
 * @param none
 * @return milliseconds
 */
static double clock_now(void) { return now; }

/**
 * @brief Every goal has a name, a unit and a limit
 *
 * @param none
 * @return none
 */
static void test_table(void) {
  for (int i = 0; i < GOAL_COUNT; ++i) {
    assert(strlen(GOALS[i].name) > 0 && GOALS[i].limit > 0.0f);
    assert(strcmp(GOALS[i].unit, "ms") == 0 || i == GOAL_MEMORY);
  }
  assert(GOALS[GOAL_JERK].limit <= budget_limit(60) + 0.1f);
  assert(GOALS[GOAL_WORK].limit < GOALS[GOAL_JERK].limit);
}

/**
 * @brief The limit itself is still good, a value that is no number is not
 *
 * @param none
 * @return none
 */
static void test_limit(void) {
  assert(goal_met(GOAL_WORK, 0.5f) && goal_met(GOAL_WORK, 4.0f));
  assert(!goal_met(GOAL_WORK, 4.01f) && !goal_met(GOAL_WORK, NAN));
  assert(fabsf(goal_used(GOAL_WORK, 1.0f) - 25.0f) < 0.001f);
}

/**
 * @brief One made-up frame: 1 ms of steps, 2 ms of drawing, then waiting
 *
 * @param f receives the work of the frame
 * @return none
 */
static void frame(frametime_t *f) {
  budget_t b;
  budget_start(&b, now), prof_begin("step"), now += 1.0, prof_end();
  budget_end(&b, PART_UPDATE, now), prof_begin("walls"), now += 2.0, prof_end();
  budget_end(&b, PART_DRAW, now), now += 13.0;
  budget_end(&b, PART_WAIT, now), frametime_add(f, budget_work(&b));
}

/**
 * @brief Work and zones of the made-up frames
 *
 * @param f work of all frames
 * @return none
 */
static void check_frames(const frametime_t *f) {
  pace_t p = frametime_pace(f);
  assert(p.average == 3.0f && goal_met(GOAL_WORK, p.slow));
  assert(prof_zone(0).total == FRAMES && prof_zone(1).total == FRAMES * 2.0);
}

/**
 * @brief Stopwatch, budget, frame times, profiler and laps agree
 *
 * @param none
 * @return none
 */
static void test_together(void) {
  frametime_t f = {0};
  laps_t l;
  prof_clock(clock_now), prof_enable(true), laps_start(&l, now);
  for (int i = 0; i < FRAMES; ++i)
    frame(&f);
  assert(laps_mark(&l, "second", now) == FRAMES * 16.0f), check_frames(&f);
}

/**
 * @brief The real levels load within their limit
 *
 * @param none
 * @return none
 */
static void test_levels(void) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i) {
    double begin = watch_ms();
    assert(sim_load(&sim, CAMPAIGN[i].file, 1));
    assert(goal_met(GOAL_LEVEL, (float)(watch_ms() - begin)));
  }
}

int main(void) {
  test_table(), test_limit(), test_together(), test_levels();
  puts("performance goals: every test passed");
  return 0;
}
```

In the `Makefile`:

```make
MEASURE := build/frames build/memory build/loadtime \
  build/shares build/profile build/compare build/goals
```

## Build and run

```sh
make run
make test
make measure
```

`make test` adds one line:

```text
performance goals: every test passed
```

`build/goals` returns 0 when every goal is met and 1 otherwise. A script can use that:

```sh
./build/goals && echo "fast enough"
clang-format -i src/*.c src/*.h tests/*.c tools/*.c tools/*.h
```

## Line by line

### The table `GOALS`

One row per goal: name, limit, unit. The rows are written with `[GOAL_WORK] = ...`, so each one stands at the right place even if somebody changes the order. The limits are in one file. Changing a promise should be a visible decision.

### `goal_met`

`value <= limit`. Exactly 4.0 ms are still good, 4.01 are not. There is a trap here: a calculation that went wrong can produce "not a number", for example 0 divided by 0. Every comparison with it is false. Because we ask "is it small enough?", the answer is no. If we asked "is it too large?", the answer would be no as well, and the error would count as a success.

### `goal_used`

100 * 0.48 / 4.0 = 12.0 percent.

### `draw_budget` in `meter.c`

It adds ", TOO SLOW" to the line when the slow or the worst work misses its goal.

### `note` in `tools/goals.c`

It keeps the largest value for each goal. All values start at 0. For six levels loaded in 0.13 to 0.37 ms it keeps 0.37.

### `start`, `load` and `frame`

`start` measures sounds and pictures. It also draws one picture before the game begins. `load` measures one level. `frame` is known from `0xE0`: one step, one picture, and waiting for the graphics card.

### `judge` and `play`

`play` collects the frames of a level. `judge` notes the slow one and the worst one.

### `print`, `report` and `main`

`print` writes a row and says whether the goal is met. In `report` the call stands before `&& ok`. In the other order C would skip the call after the first missed goal, and the rest of the table would be missing. `main` returns 1 when a goal was missed or the bot did not finish.

## Under the hood

- **Why not a goal for the average?** Nobody feels an average.
- **Why do the unit tests not check the frame time?** They run on any computer, also while it is busy, and with checking tools that make everything several times slower. Measuring speed is the job of `make measure`, on a machine you know.
- **Can a goal be too strict?** Yes. If the memory limit were 60 MB, we would spend a weekend on 5 MB that no player needs. A limit should hurt only when the game would hurt.
- **What about slower computers?** I have only this one. A quarter of the budget is my reserve for all others, and not a proof. If you run `./build/goals` on an old laptop, you know more than I do.

## Testing

`tests/goals_test.c` opens no window. It checks:

- every goal has a name, a unit and a limit, and "slow" is stricter than "worst"
- 4.0 ms is met, 4.01 ms is missed, and "not a number" is missed
- one made-up second in which stopwatch, budget, frame times, laps and profiler must agree: 60 frames of 16 ms, each with 1 ms of steps and 2 ms of drawing
- every real level loads within its goal

I broke it: with `<` instead of `<=` the limit itself counted as missed, and the second check failed.

## Common mistakes

- **Goals without a reason.** If you cannot say why it is 4 ms, nobody will respect it.
- **Moving the limit to the measured value.** Then a goal describes instead of deciding.
- **Forgetting the reserve.** Your computer is not the computer of your player.
- **Working on after "met".** Use the time for something a player can feel.

## Checkpoint

Before moving on, check that you can say yes to each line:

- You can give the reason for each of the five limits.
- `./build/goals` says "every goal is met" on your computer, or you know which one is not.
- You can explain why the profiler has no goal.
- You can explain what "not a number" does to a comparison.

## Exercises

1. The slow frame takes 3 ms. How much of the limit is used, and is the goal met?
2. Your friend's screen shows 120 pictures per second. Which limits would you change?
3. Set the limit for the memory to 40 MB and run `./build/goals`. What does the exit code say? (`echo $?` shows it.)
4. Add a goal for the size of the largest map file.

## Answers

1. 75 percent, and it is met.
2. The worst frame to 8.3 ms, and the slow one to a quarter of that, about 2 ms. Loading and memory stay the same.
3. The row says "MISSED", the last line "not good enough", and the exit code is 1. Set it back afterwards.
4. Add `GOAL_FILE` to the enum and a row with the unit KB. In `load` note `GetFileLength` divided by 1024. The table test expects "ms" for everything except the memory, so extend it as well.

## What you learned

- A goal is a measurement, a limit and a reason.
- "Met" ends the work, "missed" starts the profiler.
- Ask "is it good?" and not "is it bad?", so that broken numbers fail.
- All tools of this block work together in one command.

## Next

[Lesson 0xE7 - Performance Review](chapter-0xE7-performance-review.md): the game is fast today, and we make sure we notice if it gets slower.
