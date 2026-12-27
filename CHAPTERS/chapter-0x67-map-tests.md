# Lesson 0x67 - Map Tests

> **Before you start:** [Lesson 0x66 - Asset Packing](chapter-0x66-asset-packing.md)
>
> **Goal:** a data-driven test harness for the map pipeline. Each fixture is a map text plus the outcome it should produce; the runner loads and validates it, compares, prints a line per case, and counts pass and fail. The harness is itself tested, and the demo shows the fixture table as green and red rows.
>
> **Files:** [`lessons/0x67-map-tests/`](../lessons/0x67-map-tests/)

Controls: `R` reruns the cases, `Esc` exits.

By the end you will be able to explain fixture-based testing, how an expected outcome is classified, why content tests matter as much as code tests, and how a harness scales to a real asset pipeline.

## What you need

- Lessons `0x63` (validation) and `0x66` (packing) finished
- `clang-format` for the format check

## Why test maps

A level is data, and data breaks quietly. A loader change that stops accepting valid maps, or a validator that stops catching a bad one, produces a game that crashes on level 2 or walks through a wall - long after the change. The map pipeline (`0x1B`, `0x61`-`0x63`) deserves its own regression tests, exactly like code.

The pattern is **fixtures**: small, complete inputs with known expected results.

```
name          map text                  expected
valid         { ... }                   OK
no spawn      { ... }                   INVALID
undefined     { ... }                   INVALID
unreachable   { ... }                   INVALID
no version    { ... }                   INVALID
not json      nope                      INVALID
```

Adding a case is adding a row - no new code, which is what makes it scale with the content pipeline.

## Classifying an outcome

```c
outcome_t map_outcome(const char *json) {
  static tiled_map_t m;
  report_t r;
  if (!tiled_load(&m, json))
    return OUTCOME_INVALID;
  validate_map(&m, &r);
  return report_ok(&r) ? OUTCOME_OK : OUTCOME_INVALID;
}
```

Two outcomes: a map that loads *and* validates clean, or anything else. That is enough for an acceptance test - "should this map be accepted?" - and it deliberately merges every failure reason. A richer result would keep the reason (parse error, missing spawn, unreachable, ...) for better messages, which is an exercise.

Note the layering: structural problems fail at `tiled_load` (`0x61`), quality problems at `validate_map` (`0x63`), and the harness only cares that both must pass.

## The runner

```c
results_t run_cases(const map_case_t *cases, int n) {
  results_t r = {0, 0};
  for (int i = 0; i < n; ++i) {
    bool ok = run_one(&cases[i]);
    r.passed += ok, r.failed += !ok;
  }
  return r;
}
```

`run_one` classifies, prints, and returns whether it matched. The count uses the boolean directly (`+= ok`), the same trick as the test framework in `0x3A` - this is that framework specialized to maps.

The harness is tested like any module: fixtures with known outcomes, plus a table with one deliberately wrong expectation to prove failures are counted.

## Fixtures as text

Inline JSON strings keep each case in one place with the code. The fixtures share one macro, `MAP(cells, defs, things)`, which writes the header and the four tile layers. The compiler joins neighboring strings, so `"a" "b"` is the same as `"ab"`, and the macro is a text template with three holes. Each fixture then shows only what makes it different:

```c
static const char VALID[] = MAP("1, 1, 1, 1", DEF("1", "0", "3"), START);
static const char NO_SPAWN[] = MAP("1, 1, 1, 1", DEF("1", "0", "3"), "");
```

The trade-offs of inline text:

- **Inline:** self-contained, easy to read, no file paths.
- **Files:** match the real assets, editable in Tiled, but need a working directory and cleanup.

A real pipeline often does both: inline for parser edge cases, files for real levels. The demo's fixtures are inline.

## The demo

The same table, drawn as rows - green `ok`, red `FAIL` - with a passed/failed count. `R` re-evaluates. It is `make test` for maps, as a window.

## New words

| Word | Meaning |
| --- | --- |
| fixture | a fixed input with a known expected result |
| harness | code that runs fixtures and reports |
| outcome | the classified result of a pipeline run |
| acceptance test | does the pipeline accept or reject this |
| regression test | pins behavior that once broke |
| golden file | an expected output stored beside the input |
| snapshot test | comparing against a recorded result |
| fuzzing | random inputs looking for crashes |

## The code

```
src/
  main.c      <- entry point
  game.c      <- fixture table and display
  game.h
  harness.c   <- outcome classification and the runner
  harness.h
  tiledmap.c  <- map loading, reused from 0x61
  tiledmap.h
  validate.c  <- map rules, reused from 0x63
  validate.h
  json.c      <- JSON parser, reused from 0x1B
  json.h
  textfile.c  <- file reading, reused from 0x12 for exercise 2
  textfile.h
tests/
  harness_test.c <- outcomes and counts
```

The reused modules are identical to their lessons and are not repeated here.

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
// src/harness.h
#ifndef HARNESS_H
#define HARNESS_H

// Maximum cases in one table.
#define CASE_MAX 8

/**
 * @brief What a map is expected to do
 */
typedef enum {
  OUTCOME_OK,      // Loads and validates clean.
  OUTCOME_INVALID, // Fails to load or has issues.
  OUTCOME_COUNT,   // Number of outcomes.
} outcome_t;

/**
 * @brief One map fixture
 */
typedef struct {
  const char *name; // Display name.
  const char *json; // Map text.
  outcome_t expect; // Expected outcome.
} map_case_t;

/**
 * @brief Counts from one run
 */
typedef struct {
  int passed; // Cases matching their expectation.
  int failed; // Cases that did not.
} results_t;

/**
 * @brief Classify a map text through the loader and validator
 *
 * @param json map text
 * @return OK when it loads and validates clean, otherwise INVALID
 */
outcome_t map_outcome(const char *json);

/**
 * @brief Run a table of cases, printing one line each
 *
 * @param cases fixtures
 * @param n count
 * @return pass and fail counts
 */
results_t run_cases(const map_case_t *cases, int n);

#endif // HARNESS_H
```

```c
// src/harness.c
#include "harness.h"
#include "tiledmap.h"
#include "validate.h"
#include <stdio.h>

outcome_t map_outcome(const char *json) {
  static tiled_map_t m;
  report_t r;
  if (!tiled_load(&m, json))
    return OUTCOME_INVALID;
  validate_map(&m, &r);
  return report_ok(&r) ? OUTCOME_OK : OUTCOME_INVALID;
}

/**
 * @brief Run and report one case
 *
 * @param c case
 * @return true when it matched
 */
static bool run_one(const map_case_t *c) {
  bool ok = map_outcome(c->json) == c->expect;
  printf("%s %s\n", ok ? "ok  " : "FAIL", c->name);
  return ok;
}

results_t run_cases(const map_case_t *cases, int n) {
  results_t r = {0, 0};
  for (int i = 0; i < n; ++i) {
    bool ok = run_one(&cases[i]);
    r.passed += ok, r.failed += !ok;
  }
  return r;
}
```

```c
// src/game.c
#include "game.h"
#include "harness.h"
#include "raylib.h"

// Property list and layers of a small test map.
#define DEF(id, floor, ceil)                                                   \
  "{\"properties\": [{\"name\": \"id\", \"value\": " id "},"                   \
  "{\"name\": \"floor\", \"value\": " floor "},"                               \
  "{\"name\": \"ceil\", \"value\": " ceil "}]}"
#define START "{\"type\": \"player_start\", \"x\": 0, \"y\": 0}"
#define GRID(name, data) "{\"name\": \"" name "\", \"data\": [" data "]},"
#define OBJECTS(name, list) "{\"name\": \"" name "\", \"objects\": [" list "]}"
#define MAP(cells, defs, things)                                               \
  "{\"width\": 2, \"height\": 2, \"tilewidth\": 8,"                            \
  "\"properties\": [{\"name\": \"schema_version\", \"value\": 1}],"            \
  "\"layers\": [" GRID("sectors", cells) GRID("walls", cells)                  \
      GRID("floors", cells) GRID("ceilings", cells)                            \
          OBJECTS("sector_defs", defs) "," OBJECTS("things", things) "]}"

// A map that loads and validates.
static const char VALID[] = MAP("1, 1, 1, 1", DEF("1", "0", "3"), START);
// The same map with no things.
static const char NO_SPAWN[] = MAP("1, 1, 1, 1", DEF("1", "0", "3"), "");
// A map using sector 2 without defining it.
static const char UNDEFINED[] = MAP("2, 2, 2, 2", DEF("1", "0", "3"), START);
// A map with a walled-off open cell.
static const char UNREACHABLE[] = MAP("1, 0, 0, 1", DEF("1", "0", "3"), START);
// A map without its schema version.
static const char NO_VERSION[] =
    "{\"width\": 1, \"height\": 1, \"tilewidth\": 8, \"layers\": []}";
// The fixture table.
static const map_case_t CASES[] = {
    {"valid", VALID, OUTCOME_OK},
    {"no spawn", NO_SPAWN, OUTCOME_INVALID},
    {"undefined", UNDEFINED, OUTCOME_INVALID},
    {"unreachable", UNREACHABLE, OUTCOME_INVALID},
    {"no version", NO_VERSION, OUTCOME_INVALID},
    {"not json", "nope", OUTCOME_INVALID}};
// Number of cases.
#define CASE_COUNT (int)(sizeof(CASES) / sizeof(CASES[0]))

// Whether each case matched its expectation.
static bool OKS[CASE_MAX];

/**
 * @brief Evaluate every case once
 *
 * @param none
 * @return none
 */
static void evaluate(void) {
  for (int i = 0; i < CASE_COUNT; ++i)
    OKS[i] = map_outcome(CASES[i].json) == CASES[i].expect;
}

/**
 * @brief Draw one row per case
 *
 * @param none
 * @return none
 */
static void draw_rows(void) {
  for (int i = 0; i < CASE_COUNT; ++i)
    DrawText(TextFormat("%s  %s", OKS[i] ? "ok  " : "FAIL", CASES[i].name), 20,
             20 + i * 28, 20, OKS[i] ? DARKGREEN : MAROON);
}

/**
 * @brief Draw the counts and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  int passed = 0;
  for (int i = 0; i < CASE_COUNT; ++i)
    passed += OKS[i];
  DrawText(TextFormat("%d passed, %d failed", passed, CASE_COUNT - passed), 20,
           300, 20, DARKGRAY);
  DrawText("R: rerun  Esc quit", 20, 330, 16, GRAY);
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
  draw_rows();
  draw_hud();
  EndDrawing();
}

/**
 * @brief Rerun the cases on R
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_R))
    evaluate();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x67: Map Tests");
  evaluate();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x67-map-tests
make run
```

Six rows, six green `ok`s, and a "6 passed, 0 failed" count.

## Line by line

### `outcome_t`

Two outcomes for acceptance: OK or INVALID. The enum leaves room for richer results later.

### `map_case_t`

The fixture: a name, the map text, and the expected outcome. One row is one test.

### `results_t`

Pass and fail counts - what a CI step needs to decide.

### `map_outcome`

Load first (structural), validate second (quality), and OK only if both pass. The one place the pipeline is invoked. The map is `static` because it takes about 80 KB, a lot for a stack frame.

### `run_one`

Classify, compare, print. The line format mirrors `0x3A`'s framework.

### `run_cases`

Loop, count with the booleans, return. No allocation, no globals.

### The game fixtures

Six cases: a valid map, no spawn, an undefined sector, an unreachable cell, a map without `schema_version`, and garbage. Each targets a different layer of the pipeline - three fail in the loader, one in the validator, one in the parser, and one must pass.

`DEF`, `START`, `GRID`, `OBJECTS` and `MAP` are the pieces of the template. A macro is replaced by its text before the compiler sees the code (`0x04`).

### `evaluate`, `draw_rows`, `draw_hud`

Evaluate once into a bool array, then draw rows colored by result and the totals.

## Under the hood

- **Golden and snapshot tests.** When the expected output is large, store it in a file beside the input and diff - the same idea with bigger fixtures.
- **Richer outcomes.** Returning the specific failure (parse, spawn, unreachable) gives better messages and lets a case assert *which* error, not only that one occurred.
- **Fuzzing.** Random mutations of a valid map fed to the loader under ASan find crashes the fixtures miss (`0x22`'s exercise).
- **CI integration.** `make test` exits nonzero on a mismatch, so a map regression blocks a merge like a code regression.
- **Fixture maintenance.** Inline maps drift from the schema; keeping a few real assets as files and the edge cases inline balances realism and readability.
- **Table-driven testing** generalizes: the same runner works for texture outputs, save files (`0x17`) or packed assets (`0x66`) by changing `map_outcome`.
- **The book's own gate.** `scripts/check.py` is a harness for code style; this is a harness for map content - the same shape at different levels.

## Testing

`make test` runs `tests/harness_test.c` against the real `harness.c`:

- a valid map classifies as OK, bad JSON and a map with only a width as INVALID
- a table of three cases with one deliberately wrong expectation reports 2 passed, 1 failed

The deliberately wrong case is the important one: a runner that never fails is a runner that proves nothing (the `0x3A` principle).

## Common Mistakes

- **A runner that cannot fail.** Include a known-bad expectation.
- **Fixtures that drift from the schema.**
- **Only happy-path fixtures.** Include malformed, missing-spawn and unreachable maps.
- **Collapsing outcomes and losing the reason** when the messages matter.
- **Stack-heavy fixtures.** Large map text in a static array, not a local.
- **Not resetting state between cases.** The loader's static document is reused, which is fine because each load resets it.
- **Assuming the harness covers rendering.** It covers data acceptance only.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The window shows six green rows and `6 passed, 0 failed`.
- Change the expectation of `valid` to `OUTCOME_INVALID` and run again: that row turns red and the count says `5 passed, 1 failed`. Change it back.
- You can name the stage that refuses each of the five bad maps.
- `make test` prints three lines, one of them `FAIL wrong`, and still succeeds, because that case is wrong on purpose.

## Exercises

1. Return the specific failure reason instead of INVALID.
2. Load fixtures from files in `assets/`.
3. Add a fuzz mode that mutates a valid map.
4. Print a summary line in the window.
5. Add geometry-count assertions to the harness (`0x62`).
6. Run the same fixtures through the entity spawner (`0x64`).
7. Integrate the harness into `make test` of the whole repo.
8. Add a "fix" suggestion per failure.

## Answers

1. Return `m.error` from `map_outcome` when the load fails and the kind of the first issue otherwise. Give the fixture an expected reason, so a map that fails for the wrong reason turns red.
2. Read each file with `file_read` into a static buffer and pass the text to `map_outcome`. Put the expectation in the file name, for example `bad_no_spawn.json`.
3. Copy `VALID`, replace one byte at a random place with a random character, and call `map_outcome`. Any outcome is fine; a crash is not. Run it under `-fsanitize=address,undefined` with a printed seed.
4. `draw_hud` already counts. Add the name of the first failed case to its text.
5. Add the expected vertex count to `map_case_t`, call `build_level` after a successful load and compare `vcount`. The 2x2 valid map gives 64: 8 flats and 8 outer walls with 4 vertices each.
6. After `map_outcome` returns OK, call `spawn_things` with a fresh world and compare the count with an expected number.
7. Write a Makefile at the top of the repository that runs `$(MAKE) -C` with the target `test` in every lesson folder. It stops at the first one that fails.
8. Keep a table from reason to sentence, for example "paint the closed cells with 0 or open a door" for `unreachable`, and print it under the red row.

## What you learned

- Content pipelines need regression tests as much as code does.
- Fixtures are inputs plus expected outcomes, and a table scales without new code.
- Outcome classification composes the loader and validator into one acceptance decision.
- A runner prints per-case results and counts passes and failures.
- A harness must be tested, including its failure path.
- Richer outcomes, file fixtures and fuzzing are the next steps.

## Next

[Lesson 0x68 - Sector Floors and Ceilings](chapter-0x68-sector-floors-and-ceilings.md): variable heights in the sector renderer - the start of block 14.
