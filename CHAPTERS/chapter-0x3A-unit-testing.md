# Lesson 0x3A - Unit Testing

> **Before you start:** [Lesson 0x39 - Hot Reload](chapter-0x39-hot-reload.md)
>
> **Goal:** build a tiny test framework - suites, named cases, counted checks - and use it to test a small module. The lesson's program *is* a test run, and its exit code is the failure count.
>
> **Files:** [`lessons/0x3A-unit-testing/`](../lessons/0x3A-unit-testing/)

Run the demo suite with `make run`; run the framework's own tests with `make test`.

By the end you will be able to explain what a unit test is, the difference between a case and a check, why `tk_check` records instead of aborting, how exit codes connect tests to builds, and where fakes, coverage and mutation testing fit.

## What you need

- Lesson `0x39` finished
- `clang-format` for the format check

## What a unit test is

A **unit test** checks one small piece of behavior in isolation: fast, deterministic, no window, no network, no user. It has four properties people remember by the acronym FIRST - fast, isolated, repeatable, self-validating - plus timely.

Why the whole book ships them:

- **Regressions:** a fixed bug that comes back is caught (the corner-jitter test in `0x03`).
- **Documentation:** a test shows how the code is meant to be used.
- **Refactoring:** change the inside freely while the outside stays pinned.
- **Design pressure:** code that is hard to test is usually tangled - extracting pure modules (the pattern in every lesson) falls out of it.

## The anatomy

```
suite  = a group of cases        (tk_t)
case   = one named function      ("average")
check  = one boolean assertion  (tk_check(cond, "average of 1..4"))
```

A case sets up, acts, and asserts:

```c
static void test_avg(void) {
  float v[] = {1, 2, 3, 4};               // arrange
  tk_check(stats_avg(v, 4) == 2.5f, ...); // act + assert
}
```

Many checks may run in one case. The suite counts them.

## The framework

```c
typedef void (*tk_fn)(void);

typedef struct {
  const char *name;
  tk_fn fn;
} tk_case_t;

typedef struct {
  tk_case_t cases[TK_TESTS];
  int count, checks, failures;
} tk_t;
```

Registration is a name plus a function pointer - the same table trick as every system in this book. Running walks the table:

```c
running = t;
for each case:
  before = t->failures;
  case.fn();
  print(ok or FAIL, case.name);
running = NULL;
return t->failures;
```

A single global `running` pointer lets `tk_check` reach the active suite without passing it through every test function. Test code is single-threaded and short-lived, so the global is a deliberate, contained compromise.

## Records, not aborts

`assert` aborts the process on failure. That is right for invariants in production code (`0x13`, `0x31`) but wrong for tests: one failing check should not hide the other nine in the same case.

`tk_check` records instead:

```c
void tk_check(bool cond, const char *what) {
  if (running == NULL)
    return;
  ++running->checks;
  running->failures += !cond;
  if (!cond)
    printf("  check failed: %s\n", what);
}
```

Every check runs, every failure is printed with its description, and the case is marked `FAIL` if the count changed. At the end the suite returns the total, and `main` returns it as the exit code:

```c
int main(void) { return game_run(); }   // game_run returns tk_run
```

Exit code 0 means every check passed; nonzero fails the shell, `make`, and any CI. That is how a test becomes a gate.

## The demo suite

`stats` is the module under test - `avg`, `min`, `max`, `clamp` - with the usual edge cases:

- average of `1..4` is `2.5`, and an empty array averages to `0` (no division by zero)
- min and max of `{3, -1, 7}` are `-1` and `7`
- clamp of `5` into `[0, 3]` is `3`, and `-5` is `0`

Running `make run` prints:

```
ok   average
ok   min max
ok   clamp
```

## Testing the framework

`make test` runs the framework against itself. One case deliberately fails, to prove failures are counted:

```
ok   pass
  check failed: deliberate failure
FAIL fail
```

The enclosing test asserts that `tk_run` returned 1, so the process still exits 0. That single red line is expected: it is the only way to test the failure path without trusting it blindly. Naming the case "fail" and the check "deliberate failure" keeps the output honest.

## New words

| Word | Meaning |
| --- | --- |
| unit test | a small, isolated, fast check of one behavior |
| suite | a group of cases |
| case | one named test function |
| check | one boolean assertion |
| fixture | setup and teardown around cases |
| assertion | a condition that must hold |
| fake | a simplified stand-in implementation |
| mock | a fake recording expectations |
| golden value | expected output compared exactly |
| coverage | which code paths tests execute |
| mutation testing | breaking code on purpose to see if tests notice |
| flaky test | one that passes and fails nondeterministically |
| TDD | writing the test before the code |

## The code

```
src/
  main.c      <- entry point, returns the failure count
  game.c      <- the demo suite for stats
  game.h
  stats.c     <- the module under test
  stats.h
  testkit.c   <- suites, cases and checks
  testkit.h
tests/
  testkit_test.c <- init, pass, fail, outside, full, null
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

/**
 * @brief Run the demo suite
 *
 * @param none
 * @return number of failed checks, 0 when all pass
 */
int game_run(void);

#endif // GAME_H
```

```c
// src/testkit.h
#ifndef TESTKIT_H
#define TESTKIT_H

#include <stdbool.h>

// Maximum cases per suite.
#define TK_TESTS 32

/**
 * @brief One test case body
 */
typedef void (*tk_fn)(void);

/**
 * @brief One named case
 */
typedef struct {
  const char *name; // Case name.
  tk_fn fn;         // Case body.
} tk_case_t;

/**
 * @brief A suite of cases and its counters
 */
typedef struct {
  tk_case_t cases[TK_TESTS]; // Registered cases.
  int count;                 // Cases registered.
  int checks;                // Checks made.
  int failures;              // Failed checks.
} tk_t;

/**
 * @brief Reset a suite
 *
 * @param t suite
 * @return none
 */
void tk_init(tk_t *t);

/**
 * @brief Register a case
 *
 * @param t suite
 * @param name case name
 * @param fn case body
 * @return false when full or an argument is NULL
 */
bool tk_add(tk_t *t, const char *name, tk_fn fn);

/**
 * @brief Record one check inside a running case
 *
 * Outside tk_run it does nothing.
 *
 * @param cond condition that must hold
 * @param what description printed on failure
 * @return none
 */
void tk_check(bool cond, const char *what);

/**
 * @brief Run every case, printing one line each
 *
 * @param t suite
 * @return number of failed checks
 */
int tk_run(tk_t *t);

#endif // TESTKIT_H
```

```c
// src/testkit.c
#include "testkit.h"
#include <stdio.h>

// Suite currently running, NULL outside tk_run.
static tk_t *running;

void tk_init(tk_t *t) {
  t->count = 0;
  t->checks = 0;
  t->failures = 0;
}

bool tk_add(tk_t *t, const char *name, tk_fn fn) {
  if (t->count >= TK_TESTS || name == NULL || fn == NULL)
    return false;
  t->cases[t->count++] = (tk_case_t){name, fn};
  return true;
}

void tk_check(bool cond, const char *what) {
  if (running == NULL)
    return;
  ++running->checks;
  running->failures += !cond;
  if (!cond)
    printf("  check failed: %s\n", what);
}

/**
 * @brief Run and report one case
 *
 * @param t suite
 * @param c case
 * @return none
 */
static void run_case(tk_t *t, const tk_case_t *c) {
  int before = t->failures;
  c->fn();
  printf("%s %s\n", t->failures == before ? "ok  " : "FAIL", c->name);
}

int tk_run(tk_t *t) {
  running = t;
  for (int i = 0; i < t->count; ++i)
    run_case(t, &t->cases[i]);
  running = NULL;
  return t->failures;
}
```

```c
// src/stats.h
#ifndef STATS_H
#define STATS_H

/**
 * @brief Mean of an array
 *
 * @param v values
 * @param n count
 * @return mean, 0 when empty
 */
float stats_avg(const float *v, int n);

/**
 * @brief Smallest value
 *
 * @param v values
 * @param n count
 * @return minimum, 0 when empty
 */
float stats_min(const float *v, int n);

/**
 * @brief Largest value
 *
 * @param v values
 * @param n count
 * @return maximum, 0 when empty
 */
float stats_max(const float *v, int n);

/**
 * @brief Clamp a value to a range
 *
 * @param v value
 * @param lo lowest
 * @param hi highest
 * @return clamped value
 */
float stats_clamp(float v, float lo, float hi);

#endif // STATS_H
```

```c
// src/stats.c
#include "stats.h"

float stats_avg(const float *v, int n) {
  float sum = 0.0f;
  for (int i = 0; i < n; ++i)
    sum += v[i];
  return n > 0 ? sum / (float)n : 0.0f;
}

float stats_min(const float *v, int n) {
  float m = n > 0 ? v[0] : 0.0f;
  for (int i = 1; i < n; ++i)
    if (v[i] < m)
      m = v[i];
  return m;
}

float stats_max(const float *v, int n) {
  float m = n > 0 ? v[0] : 0.0f;
  for (int i = 1; i < n; ++i)
    if (v[i] > m)
      m = v[i];
  return m;
}

float stats_clamp(float v, float lo, float hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}
```

```c
// src/game.c
#include "game.h"
#include "stats.h"
#include "testkit.h"

/**
 * @brief Check the average
 *
 * @param none
 * @return none
 */
static void test_avg(void) {
  float v[] = {1, 2, 3, 4};
  tk_check(stats_avg(v, 4) == 2.5f, "average of 1..4");
  tk_check(stats_avg(v, 0) == 0.0f, "empty average is zero");
}

/**
 * @brief Check the minimum and maximum
 *
 * @param none
 * @return none
 */
static void test_minmax(void) {
  float v[] = {3, -1, 7};
  tk_check(stats_min(v, 3) == -1.0f, "min");
  tk_check(stats_max(v, 3) == 7.0f, "max");
}

/**
 * @brief Check the clamp
 *
 * @param none
 * @return none
 */
static void test_clamp(void) {
  tk_check(stats_clamp(5, 0, 3) == 3.0f, "clamp high");
  tk_check(stats_clamp(-5, 0, 3) == 0.0f, "clamp low");
}

int game_run(void) {
  tk_t suite;
  tk_init(&suite);
  tk_add(&suite, "average", test_avg);
  tk_add(&suite, "min max", test_minmax);
  tk_add(&suite, "clamp", test_clamp);
  return tk_run(&suite);
}
```

## Build and run

```sh
cd lessons/0x3A-unit-testing
make run    # the demo suite
make test   # the framework's own tests
```

This lesson has no window: it is a console program whose output is the test report and whose exit code is the failure count.

## Line by line

### `tk_fn` and `tk_case_t`

A function pointer and a name. Any function matching `void (void)` can be a case, so cases are ordinary static functions.

### `tk_t`

The registered cases and three counters: registered, checks made, checks failed. The counters are what make the run self-validating.

### `tk_init`

Zero everything. A suite is a value; nothing is allocated.

### `tk_add`

Capacity and null checks, then append the case. Returning `bool` reports the failure instead of silently dropping a test.

### `tk_check`

The heart: reach the running suite through the global, count the check, count the failure, print the description on failure. Outside a run there is no suite, so it does nothing - which is what makes it safe to call from any test helper.

### `run_case`

Snapshot the failure count, run the body, compare - the case is `ok` only if it added no failures. One line of report per case.

### `tk_run`

Set the global, walk the cases, clear the global, return the total. Clearing matters: a check after the run must not touch a stale suite.

### `stats` and the demo suite

The four functions with their edge cases, checked by three cases. The empty-average check is the one that would catch a division by zero.

### The framework's tests

`test_pass` asserts a clean suite returns 0 with two checks. `test_fail` asserts a deliberately failing case returns 1 - printing the expected `FAIL`. `test_outside` proves a check outside a run is ignored. `test_full` and `test_null` cover the registration bounds.

## Under the hood

- **The xUnit shape.** Most frameworks (JUnit, pytest, Unity, GoogleTest) have the same pieces: suite, case, assertion, runner, report. `testkit` is that shape in 150 lines.
- **Fixtures.** Setup and teardown before and after each case keep tests isolated - resetting globals is the manual version.
- **Fakes and mocks.** The book has used fakes repeatedly: fake raylib functions in `0x00`, a one-unit-per-byte measurer in `0x30`, scripted behavior-tree leaves in `0x35`, a fake asset loader in `0x21`. A fake implements the interface with minimal behavior; a mock also records expectations.
- **Golden tests.** Compare exact output - a rendered frame, a save file (`0x17`), a parsed map. They catch changes broadly and fail loudly on harmless ones.
- **Property tests and fuzzing.** Instead of examples, assert invariants over random inputs: "the text buffer is always terminated", "the JSON parser never crashes" (the fuzz exercise in `0x22`).
- **Coverage.** Tools report which lines tests executed. High coverage is not correctness - the corner-jitter bug was in covered code - but low coverage shows untested paths.
- **Mutation testing.** Change `>` to `>=` and see if a test fails. The `0x03` clamp test was checked this way by hand: removing the clamp broke it.
- **Flaky tests.** Nondeterminism from time, randomness, order or threads. The float-boundary failures in `0x38` were a mild version; seeds and tolerances are the fixes.
- **Sanitizers.** Tests run under ASan/UBSan multiply their value: memory errors and undefined behavior surface on the paths the tests execute.
- **Testing GPU code.** Shader output is hard to assert; the CPU mirror in `0x2D` and headless logic modules are how this book handles it.
- **CI.** `make test` returning nonzero is all a CI system needs. The repo's `scripts/check.py` is the same idea for style.

## Testing

The framework tests are themselves the lesson's `make test`:

- a fresh suite has zero counters
- a passing suite returns 0 with the right check count
- a failing suite returns 1 (the printed `FAIL` is expected)
- checks outside a run are ignored
- registration stops at capacity
- NULL names and bodies are refused

## Common mistakes

- **A test that cannot fail.** Assert something a bug would break.
- **Testing several behaviors in one case.** The report stops being useful.
- **Depending on order or time.** Flaky tests erode trust.
- **`assert` in tests with several checks.** The first failure hides the rest.
- **No edge cases.** Empty, zero, negative, full, and boundary values are where bugs live.
- **Ignoring the exit code.** A red test that does not fail the build is decoration.
- **No expected failure path.** A framework that has never failed is untested.
- **Over-mocking.** Tests of the mocks, not the code.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make run` prints `ok` for three cases, and `echo $?` right after it prints 0.
- `make test` prints one line with `FAIL` and still succeeds: the test expects that failure.
- Break `stats_max` on purpose, run `make run` again, and see which case names the problem. `make` then reports an error.
- You can say the difference between a case and a check.

## Exercises

1. Add setup/teardown function pointers to a case.
2. Add a `tk_expect_fail` marker so expected failures are counted separately.
3. Add timing per case with `clock()` and report the slowest.
4. Write a property test for `stats_avg` over random arrays.
5. Run the suites under ASan/UBSan and add a failing case to see them report.
6. Add a `--verbose` flag that prints each check.
7. Create a fuzz target for the JSON parser from `0x1B`.
8. Wire `make test` into a CI script that runs every lesson.

## Answers

1. Add two function pointers to `tk_case_t`, and let `run_case` call the first before the body and the second after it, when they are not NULL. The second must run even when a check failed; it does, because checks do not abort.
2. Store a `bool` in the case. After running it, compare: a marked case that failed is fine, and one that passed is an error, since the bug it describes is gone. Count both kinds in fields of their own.
3. Take `clock()` before and after the body and divide the difference by `CLOCKS_PER_SEC`. Keep the largest and print its name at the end. `clock` counts processor time, so waiting does not show up in it.
4. For each of 1,000 random arrays check that the average is not below the minimum and not above the maximum, with a small tolerance. You need no expected value: the property holds for every input.
5. `make clean`, then `make test CFLAGS="-std=c11 -g -fsanitize=address,undefined"`. A case that reads one element past an array stops the program with the file and line of the mistake.
6. Look for `--verbose` in `argv` and keep a flag in the suite. `tk_check` prints `ok` lines when it is set. Without the flag the output should stay short, or nobody reads it.
7. Write `LLVMFuzzerTestOneInput`, copy the bytes into a buffer with a `\0` at the end, and call the parser. Build with `-fsanitize=fuzzer,address`. Apple's own compiler does not ship the fuzzer; use the one from Homebrew's `llvm`.
8. Loop over the folders and run `make test` in each: `for d in lessons/0x*/; do make -C "$d" test || exit 1; done`. The first failure ends the script with a nonzero code, and the CI marks the change as broken.

## What you learned

- A unit test is small, fast, isolated and self-validating.
- A suite holds cases; a case holds checks.
- Checks record rather than abort, so one failure does not hide the rest.
- A global current suite keeps the check API short; the exit code carries the result to the build.
- A framework should be tested, including its failure path.
- Fakes, golden values, coverage, mutation testing and sanitizers extend the idea.

## Next

[Lesson 0x3B - Small 2D Game](chapter-0x3B-small-2d-game.md): the part's milestone, a playable game assembled from the engine pieces.
