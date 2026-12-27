# Lesson 0xE7 - Performance Review

> **Before you start:** [Lesson 0xE6 - Performance Milestone](chapter-0xE6-performance-milestone.md)
>
> **Goal:** a game rarely becomes slow in one day. It loses a little with every change, and nobody notices. We store the results of a measurement and compare the next one with them. By the end you will be able to say "this change made it slower" with numbers, and you will know what we learned from this block and what we left alone.
>
> **Files:** [`lessons/0xE7-performance-review/`](../lessons/0xE7-performance-review/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. `F3` shows and hides the measurements.

## What you need

- Lesson `0xE6` (performance milestone) finished
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| review | looking back at finished work to judge it |
| regression | something that was good and became worse |
| noise | differences that come from chance |
| tolerance | the difference we accept as noise |
| verdict | the judgment at the end: same, better or worse |

## Slower by one percent

Imagine 50 changes, and each makes the game 2% slower. Nobody sees 2%. After all of them the game needs 1.02 multiplied by itself 50 times, that is 2.7 times as long. The goals from the last lesson would warn us in the end, but they could not say which change was to blame.

So we compare before and after **every** change that could matter:

```sh
make before     # measure and keep the results
                # now change the game
make review     # measure again and compare
```

## What is a real difference?

Two measurements of the same program are never equal. Here are two of mine for The Gatehouse, without any change in between: 0.0517 and 0.0563 ms. That is 9% more, and nothing happened.

So we need a tolerance. I ran the comparison of the unchanged game twice, and 9% was the largest difference. I chose 15%, to leave a little room:

| Before | Now | Change | Verdict |
| --- | --- | --- | --- |
| 100 | 114 | 14% more | same |
| 100 | 116 | 16% more | WORSE |
| 100 | 84 | 16% less | better |

A small tolerance cries wolf, and soon nobody listens. A large one lets real losses pass. The better way out is a calmer measurement: the bot, thousands of frames, and the average of all of them.

## A real example

The old drawing from `0xE4` still lies in the folder as a reference, so we can replay history. The word `old` makes the tool use it. First keep the old results, then measure the new game. The machine is a Mac Studio with an Apple M2 Max, 12 processor cores and 32 GB of memory, macOS 27.3.1, raylib 6.2, on December 26, 2026. Times are processor time per frame in milliseconds.

```sh
./build/review save old
./build/review
```

```text
level             before       now  verdict
The Gatehouse     0.1595    0.0564  better
The Cisterns      0.1958    0.0647  better
The Foundry       0.2200    0.0738  better
The Archive       0.2917    0.0887  better
The Pit           0.2713    0.0878  better
The Warden        0.2014    0.0595  better
memory in MB     40.3281   40.7656  same
0 of 7 became worse
```

Now the other way round. We keep the new game, and pretend that somebody brought back the old drawing:

```sh
./build/review save
./build/review old
```

```text
level             before       now  verdict
The Gatehouse     0.0562    0.1648  WORSE
The Cisterns      0.0644    0.2043  WORSE
The Foundry       0.0742    0.2240  WORSE
The Archive       0.0884    0.2957  WORSE
The Pit           0.0876    0.2729  WORSE
The Warden        0.0587    0.2020  WORSE
memory in MB     40.6875   40.3906  same
6 of 7 became worse
```

The exit code is 1, so a script would stop here.

## Looking back at the block

| Question | Before | After | Lesson |
| --- | --- | --- | --- |
| Walls of The Archive, processor | 0.209 ms | 0.064 ms | `0xE5` |
| Slow frame of The Archive, with the card | 0.61 ms | 0.48 ms | `0xE0`, `0xE5` |
| Pictures in memory | 24 MB | 24 MB | `0xE1` |
| Loading the largest level | 0.28 ms | 0.28 ms | `0xE2` |
| One step of the simulation | 0.002 ms | 0.002 ms | `0xE4` |

One row changed much, and it was the one the profile had pointed to. The others we left alone, and that was a decision each time:

- **The enemies:** half a percent of the frame.
- **The map files:** reading text is wasteful, but it takes a quarter of a millisecond.
- **The pictures:** the first place to look if memory ever becomes a problem. Today it is not.
- **The shader:** faster, but not the same picture.

What we do **not** know yet: how the game runs on a slower computer, how long the real window takes to open, and how even the frames appear on a real screen. The panel and `make measure` are ready for whoever has such a machine.

## The code

```text
src/
  review.h, review.c    <- new: stores and compares results
tools/
  review.c              <- new: measures, keeps and compares
  replay.h, replay.c    <- changed: the walls can be drawn the old way
tests/
  review_test.c         <- new
Makefile                <- changed: make before and make review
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
| `goals.h`, `goals.c` | the limits the game keeps | `0xE6` |

```c
// src/review.h
#ifndef REVIEW_H
#define REVIEW_H

#include <stdbool.h>

// Most results in one file.
#define RESULT_MAX 32
// Longest name including the end.
#define RESULT_NAME 40

/**
 * @brief One measured value, smaller is better
 */
typedef struct {
  float value;            // Value.
  char name[RESULT_NAME]; // What was measured.
} result_t;

/**
 * @brief All values of one measurement
 */
typedef struct {
  result_t list[RESULT_MAX]; // Results.
  int count;                 // Results stored.
} results_t;

/**
 * @brief What a comparison says
 */
typedef enum {
  VERDICT_SAME,   // The difference may be chance.
  VERDICT_BETTER, // Clearly smaller than before.
  VERDICT_WORSE,  // Clearly larger than before.
  VERDICT_NEW,    // There is no earlier value.
} verdict_t;

/**
 * @brief Add a value
 *
 * @param r results
 * @param name name, cut when it is too long
 * @param value value
 * @return false when all places are taken
 */
bool results_add(results_t *r, const char *name, float value);

/**
 * @brief Find a value by its name
 *
 * @param r results
 * @param name name
 * @return result, NULL when unknown
 */
const result_t *results_find(const results_t *r, const char *name);

/**
 * @brief Write one line for every value
 *
 * @param r results
 * @param path file
 * @return true when everything was written
 */
bool results_save(const results_t *r, const char *path);

/**
 * @brief Read the lines of results_save
 *
 * @param r results, replaced
 * @param path file
 * @return false without the file, or when a line makes no sense
 */
bool results_load(results_t *r, const char *path);

/**
 * @brief Compare a new value with the earlier results
 *
 * @param before earlier results
 * @param now new result
 * @param noise difference that may be chance, in percent
 * @return verdict
 */
verdict_t review(const results_t *before, const result_t *now, float noise);

/**
 * @brief Word for a verdict
 *
 * @param v verdict
 * @return text
 */
const char *verdict_name(verdict_t v);

#endif // REVIEW_H
```

```c
// src/review.c
#include "review.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Room for one line of the file.
#define LINE 80

bool results_add(results_t *r, const char *name, float value) {
  if (r->count == RESULT_MAX)
    return false;
  result_t *to = &r->list[r->count++];
  to->value = value;
  return snprintf(to->name, sizeof(to->name), "%s", name) >= 0;
}

const result_t *results_find(const results_t *r, const char *name) {
  for (int i = 0; i < r->count; ++i)
    if (strcmp(r->list[i].name, name) == 0)
      return &r->list[i];
  return NULL;
}

bool results_save(const results_t *r, const char *path) {
  FILE *f = fopen(path, "w");
  bool ok = f != NULL;
  for (int i = 0; ok && i < r->count; ++i)
    ok = fprintf(f, "%.5f %s\n", r->list[i].value, r->list[i].name) > 0;
  return f != NULL && fclose(f) == 0 && ok;
}

/**
 * @brief Read one line
 *
 * @param r results
 * @param line text such as "0.21000 The Archive"
 * @return false when the number or the name is missing, or no place is left
 */
static bool read_line(results_t *r, const char *line) {
  float value;
  char name[RESULT_NAME];
  return sscanf(line, "%f %39[^\n]", &value, name) == 2 &&
         results_add(r, name, value);
}

bool results_load(results_t *r, const char *path) {
  char line[LINE];
  FILE *f = fopen(path, "r");
  bool ok = f != NULL;
  for (r->count = 0; ok && fgets(line, sizeof(line), f) != NULL;)
    ok = read_line(r, line);
  return f != NULL && fclose(f) == 0 && ok && r->count > 0;
}

/**
 * @brief Judge a difference
 *
 * @param more how much larger the value is than before
 * @param limit difference that may be chance
 * @return verdict
 */
static verdict_t judge(float more, float limit) {
  if (fabsf(more) <= limit)
    return VERDICT_SAME;
  return more > 0.0f ? VERDICT_WORSE : VERDICT_BETTER;
}

verdict_t review(const results_t *before, const result_t *now, float noise) {
  const result_t *old = results_find(before, now->name);
  if (old == NULL)
    return VERDICT_NEW;
  return judge(now->value - old->value, old->value * noise / 100.0f);
}

const char *verdict_name(verdict_t v) {
  static const char *const NAMES[] = {"same", "better", "WORSE", "new"};
  return NAMES[v];
}
```

```c
// tools/review.c
#include "review.h"
#include "campaign.h"
#include "canvas.h"
#include "frametime.h"
#include "memuse.h"
#include "oldwalls.h"
#include "replay.h"
#include "sprites.h"
#include "stopwatch.h"
#include "world.h"
#include <stdio.h>
#include <string.h>

// Results that were kept. "make clean" deletes them.
#define BEFORE "build/before.txt"
// Difference that may be chance, in percent.
#define NOISE 15.0f

// Processor time of every frame in milliseconds.
static float work[REPLAY_MAX];
// Results of today.
static results_t today;

/**
 * @brief Whether a word stands on the command line
 *
 * @param argc number of words
 * @param argv words
 * @param word word to find
 * @return true when it is there
 */
static bool asked(int argc, char **argv, const char *word) {
  for (int i = 1; i < argc; ++i)
    if (strcmp(argv[i], word) == 0)
      return true;
  return false;
}

/**
 * @brief Play one step and draw it
 *
 * @param c command of the bot
 * @return milliseconds of the processor, without waiting for the card
 */
static float frame(const cmd_t *c) {
  double begin = watch_ms();
  sim_tick(replay_sim(), c), replay_draw();
  float ms = (float)(watch_ms() - begin);
  return canvas_wait(), ms;
}

/**
 * @brief Measure one level
 *
 * @param level number in the campaign
 * @return true when the bot finished it
 */
static bool measure(int level) {
  int n = 0;
  cmd_t c;
  for (bool ok = replay_load(level); ok && replay_think(&c); ++n)
    work[n] = frame(&c);
  results_add(&today, CAMPAIGN[level].name, pace_of(work, n).average);
  return replay_sim()->status == SIM_DONE;
}

/**
 * @brief Measure every level and the memory
 *
 * @param old true draws the walls as lesson 0xE4 did
 * @return true on success
 */
static bool measure_all(bool old) {
  bool ok = canvas_open() && world_load() && sprites_load() && old_load();
  replay_walls(old ? old_draw : world_draw);
  for (int i = 0; i < CAMPAIGN_COUNT && ok; ++i)
    ok = measure(i);
  return results_add(&today, "memory in MB", memuse_mb(memuse_peak())) && ok;
}

/**
 * @brief Print one result beside the earlier one
 *
 * @param before earlier results
 * @param r result of today
 * @return verdict
 */
static verdict_t print(const results_t *before, const result_t *r) {
  const result_t *old = results_find(before, r->name);
  verdict_t v = review(before, r, NOISE);
  float was = old != NULL ? old->value : 0.0f;
  printf("%-14s %9.4f %9.4f  %s\n", r->name, was, r->value, verdict_name(v));
  return v;
}

/**
 * @brief Print the results of today beside the earlier ones
 *
 * @param before earlier results
 * @return number of results that became worse
 */
static int print_all(const results_t *before) {
  int worse = 0;
  for (int i = 0; i < today.count; ++i)
    worse += print(before, &today.list[i]) == VERDICT_WORSE;
  return worse;
}

/**
 * @brief Compare with the results that were kept
 *
 * @param none
 * @return 0 when nothing became worse
 */
static int compare(void) {
  static results_t before;
  if (!results_load(&before, BEFORE))
    return puts("nothing to compare with: run \"make before\" first"), 1;
  puts("level             before       now  verdict");
  int worse = print_all(&before);
  return printf("%d of %d became worse\n", worse, today.count), worse > 0;
}

/**
 * @brief Measure, then keep or compare the results
 *
 * @param argc number of words
 * @param argv "save" keeps the results, "old" draws the walls the old way
 * @return 0 on success and when nothing became worse
 */
int main(int argc, char **argv) {
  if (!measure_all(asked(argc, argv, "old")))
    return puts("cannot measure"), 1;
  if (!asked(argc, argv, "save"))
    return compare();
  bool ok = results_save(&today, BEFORE);
  return puts(ok ? "kept in " BEFORE : "cannot write " BEFORE), !ok;
}
```

```c
// tools/replay.h
#ifndef REPLAY_H
#define REPLAY_H

#include "sim.h"

// Most frames of one level: ten minutes.
#define REPLAY_MAX 36000

/**
 * @brief Load a level for the bot on normal difficulty
 *
 * @param level number in the campaign, from 0
 * @return true on success
 */
bool replay_load(int level);

/**
 * @brief Ask the bot what to do next
 *
 * @param c receives the command
 * @return false when the level is over
 */
bool replay_think(cmd_t *c);

/**
 * @brief The level in play
 *
 * @param none
 * @return simulation, one step further after every sim_tick
 */
sim_t *replay_sim(void);

/**
 * @brief Draw the level from the eyes of the player on the canvas
 *
 * The graphics card may still be working when this returns.
 *
 * @param none
 * @return none
 */
void replay_draw(void);

/**
 * @brief Choose who draws the walls from now on
 *
 * @param draw function with the parameters of world_draw
 * @return none
 */
void replay_walls(void (*draw)(const level_t *, Vector3));

#endif // REPLAY_H
```

```c
// tools/replay.c
#include "replay.h"
#include "bot.h"
#include "campaign.h"
#include "canvas.h"
#include "prof.h"
#include "rlgl.h"
#include "sprites.h"
#include "view.h"
#include "world.h"
#include <string.h>

// View angle of the game in degrees.
#define ANGLE 75.0f

// Level in play.
static sim_t sim;
// Player.
static bot_t bot;
// Draws the walls.
static void (*walls)(const level_t *, Vector3) = world_draw;

bool replay_load(int level) {
  memset(&bot, 0, sizeof(bot));
  return sim_load(&sim, CAMPAIGN[level].file, 1);
}

bool replay_think(cmd_t *c) {
  bool on = sim.status == SIM_PLAYING && sim.tick < REPLAY_MAX;
  *c = on ? bot_think(&bot, &sim) : (cmd_t){0};
  return on;
}

sim_t *replay_sim(void) { return &sim; }

void replay_walls(void (*draw)(const level_t *, Vector3)) { walls = draw; }

void replay_draw(void) {
  Camera3D c = view_camera(&sim, sim_eye(&sim), 1.0f, ANGLE);
  canvas_begin(c), prof_begin("walls");
  walls(&sim.level, c.position), rlDrawRenderBatchActive();
  prof_next("sprites"), sprites_draw(&sim, c.position);
  rlDrawRenderBatchActive(), prof_end();
  canvas_end();
}
```

```c
// tests/review_test.c
#include "review.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// File written by the tests.
#define FILE_NAME "build/review_test.txt"

/**
 * @brief Verdict for one value when the earlier one was 100
 *
 * @param value new value
 * @return verdict with a noise of 15 percent
 */
static verdict_t judge(float value) {
  results_t before = {0};
  assert(results_add(&before, "walls", 100.0f));
  return review(&before, &(result_t){value, "walls"}, 15.0f);
}

/**
 * @brief Only a difference larger than the noise counts
 *
 * @param none
 * @return none
 */
static void test_verdict(void) {
  assert(judge(100.0f) == VERDICT_SAME && judge(114.0f) == VERDICT_SAME);
  assert(judge(86.0f) == VERDICT_SAME && judge(84.0f) == VERDICT_BETTER);
  assert(judge(116.0f) == VERDICT_WORSE && judge(1000.0f) == VERDICT_WORSE);
  results_t none = {0};
  assert(review(&none, &(result_t){1, "new"}, 15.0f) == VERDICT_NEW);
  assert(strcmp(verdict_name(VERDICT_WORSE), "WORSE") == 0);
}

/**
 * @brief What was saved can be loaded, names with spaces too
 *
 * @param none
 * @return none
 */
static void test_file(void) {
  results_t a = {0}, b = {0};
  results_add(&a, "The Archive", 0.21f), results_add(&a, "memory in MB", 55.6f);
  assert(results_save(&a, FILE_NAME) && results_load(&b, FILE_NAME));
  assert(b.count == 2 && results_find(&b, "The Archive")->value == 0.21f);
  assert(results_find(&b, "memory in MB")->value == 55.6f);
  assert(results_find(&b, "The") == NULL && remove(FILE_NAME) == 0);
}

/**
 * @brief A missing file and a folder that does not exist are errors
 *
 * @param none
 * @return none
 */
static void test_no_file(void) {
  results_t r = {0};
  assert(!results_load(&r, "no/such/file") &&
         !results_save(&r, "no/such/file"));
}

/**
 * @brief Whether a file with this text can be loaded
 *
 * @param text text
 * @return answer of results_load
 */
static bool loads(const char *text) {
  results_t r;
  FILE *f = fopen(FILE_NAME, "w");
  assert(f != NULL);
  fputs(text, f), fclose(f);
  bool ok = results_load(&r, FILE_NAME);
  return remove(FILE_NAME), ok;
}

/**
 * @brief Damaged files are refused
 *
 * @param none
 * @return none
 */
static void test_damaged(void) {
  assert(loads("1.5 walls\n") && loads("1.5 walls"));
  assert(!loads("") && !loads("walls 1.5\n") && !loads("1.5\n"));
  assert(!loads("1.5 walls\n???\n"));
}

/**
 * @brief A full list takes nothing more, a long name is cut
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  results_t r = {0};
  for (int i = 0; i < RESULT_MAX; ++i)
    assert(results_add(&r, "a name that is much too long for the field", 1));
  assert(!results_add(&r, "one more", 1) && r.count == RESULT_MAX);
  assert(strlen(r.list[0].name) == RESULT_NAME - 1);
}

int main(void) {
  test_verdict(), test_file(), test_no_file(), test_damaged(), test_full();
  puts("review: every test passed");
  return 0;
}
```

The `Makefile` has two new targets, and `make report` leaves this tool out:

```make
# Report target: run every tool that does not measure
report: $(filter-out $(MEASURE) build/review,$(TOOLS))
	@for t in $^; do ./$$t || exit 1; done

# Before target: keep the results of today
before: build/review
	./build/review save

# Review target: compare the game with the results that were kept
review: build/review
	./build/review
```

## Build and run

```sh
make test
make before
make review
```

Without any change every verdict should be "same". If it is not, your computer was busy: try again. `make test` adds:

```text
review: every test passed
```

The results are stored in `build/before.txt`. `make clean` deletes that file. Without it the tool says:

```text
nothing to compare with: run "make before" first
```

```sh
clang-format -i src/*.c src/*.h tests/*.c tools/*.c tools/*.h
```

## Line by line

### `results_add` and `results_find`

A result is a number with a name. `results_add` puts it at the end of the list and says `false` when all 32 places are taken. A name that is too long is cut. `results_find` returns the result with a name, or `NULL`.

### `results_save`

It writes one line for each value, number first: `0.21000 The Archive`. The number comes first because names contain spaces. You can open the file with any editor.

### `read_line` and `results_load`

`sscanf` reads a number, then up to 39 characters until the end of the line. It returns how many things it found. If that is not 2, the line makes no sense and the whole file is refused. A half-read file would look like a comparison and would not be one.

### `judge` and `review`

`review` finds the old value and passes on two numbers: the difference, and how much of it may be chance. For 100 and 114 with 15% these are 14 and 15. `judge` sees that 14 is not more than 15, so the verdict is "same". A name without an old value is "new".

### `replay_walls` in `tools/replay.c`

`walls` is a pointer to the function that draws the walls. Normally it is `world_draw`. The review tool can put `old_draw` there, because both have the same parameters.

### `asked`, `frame`, `measure` and `measure_all` in `tools/review.c`

`asked` looks for a word on the command line. `frame` measures the processor and lets the graphics card finish without counting it: the card did not change, and its times are noisier. `measure` adds the average of one level to the results, `measure_all` does all levels and the memory.

### `print`, `print_all`, `compare` and `main`

`print` shows one row and `print_all` counts the bad ones. `compare` returns 1 when at least one became worse. `main` either keeps or compares.

## Under the hood

- **Why the average here, and the slow time in the goals?** For a player the slow frames count. For a comparison we want the calmest number, and an average over thousands of frames is calmer than one single value from the end of the list.
- **Results do not travel.** Your 0.09 ms and my 0.09 ms come from different machines. Never compare a file from one computer with a measurement on another.
- **Why is the file not part of the book?** For the same reason. My numbers would call your computer "WORSE".
- **Why are these times larger than "walls" in the profile?** They contain the step and the sprites too, and the frame around them.

## Testing

`tests/review_test.c` opens no window. It checks:

- 114 is the same as 100, 116 is worse, 86 is the same, 84 is better
- a value without an old one is new
- what was saved comes back equal, with names that contain spaces
- a missing, empty or damaged file is refused
- a full list takes nothing more, and a long name is cut

I broke it: with a tolerance of zero, 114 counted as worse, and the first check failed.

## Common mistakes

- **Comparing on a busy computer.** You measure the other programs.
- **Forgetting `make before`.** After the change it is too late. You can still get the old version from `git` and measure it.
- **Changing two things at once.** Then you do not know which one it was.
- **Celebrating 3%.** It is inside the noise until many runs say otherwise.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make before` and `make review` say "same" for an unchanged game.
- You can say how large the noise on your computer is.
- You can name one thing we improved and three we left alone, with reasons.
- You know which measurements are still missing.

## Exercises

1. Before 0.080 ms, now 0.094 ms, tolerance 15%. What is the verdict?
2. Every change costs 1%. How much slower is the game after 70 changes?
3. Slow down the game on purpose: call `shape_light` three times in `relight`. Does `make review` notice?
4. Let `build/review` measure three times and keep the smallest average of each level. Does the noise become smaller?

## Answers

1. 15% of 0.080 is 0.012, so 0.092 is the border. 0.094 is worse.
2. 1.01 multiplied by itself 70 times is 2.0. Twice as slow.
3. Try it. The light is the largest part of the new wall drawing, and on my machine all six levels became "WORSE", The Archive with 0.1417 instead of 0.0864 ms. Remove the change afterwards.
4. Usually yes, because a disturbance only ever makes a run longer, never shorter. The smallest value is the least disturbed one.

## What you learned

- Small losses add up, so compare before and after every change.
- Noise is real: measure it and choose a tolerance.
- Performance work is mostly deciding what to leave alone.
- Write down what you have not measured.

## Next

[Lesson 0xE8 - Package Manifest](chapter-0xE8-package-manifest.md): the game is fast enough, now we prepare it for other computers, beginning with a list of everything it needs.
