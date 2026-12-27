# Lesson 0x13 - Logging and Asserts

> **Before you start:** [Lesson 0x12 - Files and Strings](chapter-0x12-files-and-strings.md)
>
> **Goal:** build a small logging system with severities, filtering and a fixed-size ring buffer, and learn when to use `assert`, when it disappears, and when it is the wrong tool entirely.
>
> **Files:** [`lessons/0x13-logging-and-asserts/`](../lessons/0x13-logging-and-asserts/)

Controls: `1`/`2`/`3` add info/warn/error messages, `F` cycles the minimum level, `R` clears, `Esc` exits.

By the end you will be able to explain what a log level is, how a ring buffer reuses memory, why `assert` vanishes in release builds, and why enum names can collide with a library's.

## What you need

- Lesson `0x12` finished
- `clang-format` for the format check

## What a log is

A **log** is an append-only record of things that happened:

```
INFO  window 800x450
WARN  texture cache is 80% full
ERROR cannot open assets/missing.png
```

Each line has a **severity**, a message, and often a timestamp or location. Logs are how you find out what a program did after it did it - during development, from a player's bug report, or from a server crash.

### Levels and filtering

A level says how serious a message is. Ordered from mild to severe:

| Level | Meaning | Example |
| --- | --- | --- |
| info | normal events | map loaded |
| warn | suspicious but handled | ammo low |
| error | something failed | missing file |

Because the levels are ordered numbers, "show me only warnings and worse" is one comparison: `level >= minimum`. The minimum is a filter, and changing it changes what gets stored without changing a single call site.

An enum with a `SEV_COUNT` sentinel gives both the level type and the number of levels for loops and modulo cycling.

### A name collision worth remembering

Our first version named the levels `LOG_INFO`, `LOG_WARN`, `LOG_ERROR` - and the build failed:

```
raylib.h:580:5: error: redefinition of enumerator 'LOG_INFO'
```

raylib has its own `TraceLogLevel` with `LOG_INFO` and `LOG_ERROR`. In C, enum constants are ordinary identifiers in one global namespace: there is no `log.LOG_INFO` versus `raylib.LOG_INFO`. Two headers cannot both define the same enumerator name. Prefixing ours (`SEV_*`) fixed it - a lesson in why library code prefixes its public names.

## The ring buffer

A log that grows forever leaks. A game can run for hours, and you almost never need the first million messages - you need the last hundred.

A **ring buffer** keeps a fixed array and overwrites the oldest entry when full:

```
LOG_LINES = 4 for this picture

after a, b, c:        after d (full):       after e:
+---+---+---+---+     +---+---+---+---+     +---+---+---+---+
| a | b | c |   |     | a | b | c | d |     | e | b | c | d |
+---+---+---+---+     +---+---+---+---+     +---+---+---+---+
  ^ start=0             ^ start=0             ^ start=1
  count=3               count=4               count=4
```

Physical slots never move. Two numbers describe the logical order:

- `start`: where the oldest message lives
- `count`: how many are stored

Logical message `i` (0 = oldest) lives at physical slot `(start + i) % LOG_LINES`. Adding when full writes into `start` and moves `start` forward, so the oldest becomes the newest slot.

Cost: O(1) add, O(1) access, fixed memory - 64 lines of 100 bytes is 6.4 KB, forever.

## Assertions

`assert(expression)` from `<assert.h>` says "this must be true; if not, the program is broken and should stop now":

```c
assert(min >= 0 && min < SEV_COUNT);
```

If the expression is false, it prints the file, line and expression and calls `abort()`, which raises `SIGABRT`. A debugger catches it, and the crash is loud instead of silent corruption.

Three rules:

1. **Assert invariants, not user input.** A missing file or bad command-line argument is recoverable - return an error. A null pointer where the design guarantees non-null is a programmer bug - assert.
2. **Never put side effects inside.** With `-DNDEBUG` the whole expression disappears:
   ```c
   assert(pop(&queue) == 3);   // pop() is not called in release!
   ```
3. **They are for development.** Release builds define `NDEBUG` and remove them. If a check must stay in release, write an explicit `if` and handle it.

There is also a compile-time form:

```c
_Static_assert(sizeof(int) == 4, "expected 32-bit int");
```

It fails the build, not the program - for facts true at compile time.

## The demo

The console starts empty. `1`, `2` and `3` add messages at each level; `F` cycles the minimum level (info -> warn -> error -> info) and `R` clears. Messages are colored by severity, newest last.

Raising the minimum does not delete old messages - it only refuses new ones. That is a useful distinction: a filter is a gate at the entrance, not a broom.

## New words

| Word | Meaning |
| --- | --- |
| log | append-only record of events |
| severity level | how serious a message is |
| filter | minimum level that is stored |
| ring buffer | fixed array that overwrites its oldest entry |
| logical index | position as the user sees it, oldest first |
| physical index | actual array slot |
| assert | stop the program when an invariant is false |
| invariant | a condition the code guarantees |
| `NDEBUG` | the macro that removes asserts in release |
| `SIGABRT` | the signal raised by `abort` |
| static assert | compile-time check |

## The code

```
src/
  main.c      <- entry point
  game.c      <- log console
  game.h
  log.c       <- ring buffer, filtering and levels
  log.h
tests/
  log_test.c  <- init, add, filter, ring, bounds, truncate, clear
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
// src/log.h
#ifndef LOG_H
#define LOG_H

#include <stdbool.h>

// Maximum message length including the terminator.
#define LOG_MAX 96
// Number of messages kept.
#define LOG_LINES 64

/**
 * @brief Severity of a message
 */
typedef enum {
  SEV_INFO,  // Normal information.
  SEV_WARN,  // Something suspicious.
  SEV_ERROR, // Something failed.
  SEV_COUNT, // Number of levels, not a level.
} log_severity_t;

/**
 * @brief One stored message
 */
typedef struct {
  log_severity_t level; // Severity.
  char text[LOG_MAX];   // Message.
} log_line_t;

/**
 * @brief Start the logger with the info level
 *
 * @param none
 * @return none
 */
void log_init(void);

/**
 * @brief Set the lowest stored level
 *
 * @param min level, asserted to be valid
 * @return none
 */
void log_set_min(log_severity_t min);

/**
 * @brief Lowest stored level
 *
 * @param none
 * @return level
 */
log_severity_t log_min(void);

/**
 * @brief Store one message when it passes the filter
 *
 * @param level severity
 * @param text message, truncated to LOG_MAX - 1 characters
 * @return true when it was stored
 */
bool log_add(log_severity_t level, const char *text);

/**
 * @brief Drop every message
 *
 * @param none
 * @return none
 */
void log_clear(void);

/**
 * @brief Number of stored messages
 *
 * @param none
 * @return count
 */
int log_count(void);

/**
 * @brief One stored message, oldest first
 *
 * @param i index, 0 is the oldest kept
 * @return message, or NULL when out of range
 */
const log_line_t *log_at(int i);

#endif // LOG_H
```

```c
// src/log.c
#include "log.h"
#include <assert.h>
#include <stdio.h>

// Stored messages, used as a ring.
static log_line_t lines[LOG_LINES];
// Index of the oldest message.
static int start;
// Number of stored messages.
static int count;
// Lowest level that is stored.
static log_severity_t minimum;

void log_init(void) {
  log_clear();
  minimum = SEV_INFO;
}

void log_set_min(log_severity_t min) {
  assert(min >= 0 && min < SEV_COUNT);
  minimum = min;
}

log_severity_t log_min(void) { return minimum; }

void log_clear(void) { start = 0, count = 0; }

int log_count(void) { return count; }

/**
 * @brief Slot for the next message, dropping the oldest when full
 *
 * @param none
 * @return slot index
 */
static int next_slot(void) {
  if (count < LOG_LINES)
    return (start + count++) % LOG_LINES;
  int slot = start;
  start = (start + 1) % LOG_LINES;
  return slot;
}

bool log_add(log_severity_t level, const char *text) {
  if (level < minimum)
    return false;
  log_line_t *l = &lines[next_slot()];
  l->level = level;
  snprintf(l->text, LOG_MAX, "%s", text);
  return true;
}

const log_line_t *log_at(int i) {
  if (i < 0 || i >= count)
    return NULL;
  return &lines[(start + i) % LOG_LINES];
}
```

```c
// src/game.c
#include "game.h"
#include "log.h"
#include "raylib.h"

// Lines shown on screen.
#define VISIBLE 17

// Counter for generated messages.
static int message_no;

/**
 * @brief Color for a log level
 *
 * @param level severity
 * @return display color
 */
static Color level_color(log_severity_t level) {
  if (level == SEV_ERROR)
    return RED;
  if (level == SEV_WARN)
    return ORANGE;
  return DARKGRAY;
}

/**
 * @brief Store one generated message
 *
 * @param level severity
 * @param name short name
 * @return none
 */
static void add(log_severity_t level, const char *name) {
  log_add(level, TextFormat("%s message %d", name, ++message_no));
}

/**
 * @brief Read the three message keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  static const int keys[] = {KEY_ONE, KEY_TWO, KEY_THREE};
  static const log_severity_t levels[] = {SEV_INFO, SEV_WARN, SEV_ERROR};
  for (int i = 0; i < 3; ++i)
    if (IsKeyPressed(keys[i]))
      add(levels[i], TextFormat("level %d", i));
}

/**
 * @brief Handle message, filter and clear keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_keys();
  if (IsKeyPressed(KEY_F))
    log_set_min((log_severity_t)((log_min() + 1) % SEV_COUNT));
  if (IsKeyPressed(KEY_R))
    log_clear();
}

/**
 * @brief Draw the newest messages that fit, newest last
 *
 * @param none
 * @return none
 */
static void draw_lines(void) {
  int first = log_count() > VISIBLE ? log_count() - VISIBLE : 0;
  for (int i = first; i < log_count(); ++i) {
    const log_line_t *l = log_at(i);
    DrawText(l->text, 10, 60 + (i - first) * 20, 16, level_color(l->level));
  }
}

/**
 * @brief Draw the statistics and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("stored: %d / %d   min level: %d", log_count(), LOG_LINES,
                      (int)log_min()),
           10, 10, 16, DARKGRAY);
  DrawText("1/2/3: info/warn/error   F: filter   R: clear", 10, 30, 16, GRAY);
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
  draw_lines();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x13: Logging");
  SetTargetFPS(60);
  log_init();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x13-logging-and-asserts
make run
```

## Line by line

### The severity enum

```c
typedef enum {
  SEV_INFO,
  SEV_WARN,
  SEV_ERROR,
  SEV_COUNT,
} log_severity_t;
```

`SEV_INFO` is 0, `SEV_WARN` 1, `SEV_ERROR` 2, `SEV_COUNT` 3. The order is the meaning: comparing `level < minimum` works because more serious means larger. `SEV_COUNT` is the sentinel used for `% SEV_COUNT` and for the assert's upper bound.

The `SEV_` prefix is a namespace in a language that has no namespaces.

### `log_line_t`

```c
typedef struct {
  log_severity_t level;
  char text[LOG_MAX];
} log_line_t;
```

A fixed 100-byte record: 4 bytes of enum (on this platform), 96 bytes of text. Fixed-size records are what make a ring buffer easy - every slot is identical.

### The ring state

```c
static log_line_t lines[LOG_LINES];
static int start;
static int count;
static log_severity_t minimum;
```

Static arrays are zero-initialized. `log_init` clears the ring and sets the filter; `minimum` is also 0 (info) before that, which is harmless but not something to rely on.

### `log_set_min` and `assert`

```c
assert(min >= 0 && min < SEV_COUNT);
```

An enum can hold any integer after a cast, so the assert checks the invariant at the boundary. In a debug build a bad value aborts with a message; in a release build (`-DNDEBUG`) the check disappears and the bad value is stored: with a minimum of 7, `level < minimum` is true for every message, and the log silently records nothing. That is acceptable because the *caller* is code, and code passing an invalid enum is a bug, not user input.

### `next_slot`: the ring

```c
if (count < LOG_LINES)
  return (start + count++) % LOG_LINES;
int slot = start;
start = (start + 1) % LOG_LINES;
return slot;
```

Two cases:

- Not full: the next free slot is `start + count`, and `count` grows after the value is used (`count++` is post-increment).
- Full: the oldest slot at `start` is reused, and `start` advances so the *next* oldest becomes index 0.

`% LOG_LINES` wraps both formulas. This function is five ideas in seven lines, and it is the heart of the lesson.

### `log_add`

```c
if (level < minimum)
  return false;
log_line_t *l = &lines[next_slot()];
l->level = level;
snprintf(l->text, LOG_MAX, "%s", text);
return true;
```

Filter first, so rejected messages do not consume a slot. `snprintf` copies at most `LOG_MAX - 1` characters and always terminates - the bounded-copy discipline from `0x12`. Returning `bool` lets the caller know whether it was stored.

### `log_at`: logical to physical

```c
if (i < 0 || i >= count)
  return NULL;
return &lines[(start + i) % LOG_LINES];
```

Callers think in logical order (0 = oldest). The ring maps that to a physical slot. The bounds check protects the formula.

### The game

`message_no` counts generated messages across frames. `add` formats with `TextFormat` and stores it - the copy happens immediately, so the shared format buffer is safe.

`update_keys` uses two parallel arrays: key `i` produces level `i`. `update` cycles the minimum with `(log_min() + 1) % SEV_COUNT`, and `R` clears.

`draw_lines` shows the newest `VISIBLE` lines, colored by `level_color`. With 40 messages stored, `first` is 40 - 17 = 23, so messages 23 to 39 are drawn, and `i - first` puts them on screen rows 0 to 16. With 5 messages, `first` is 0 and all are shown.

## Under the hood

- **Enumerators are ordinary identifiers.** All enum constants share the global namespace with functions, variables and macros, which is why `LOG_INFO` collided with raylib. Prefix public names.
- **Ring buffer vs dynamic array.** A ring has fixed memory and O(1) add, and it forgets old data. A `darray` keeps everything and grows. Logs want the ring; replay buffers sometimes want both.
- **Assert mechanics.** `assert` expands to a conditional that calls a function like `__assert_rtn` with the expression, file and line, then aborts. `abort` raises `SIGABRT`; the shell reports it, and lldb stops at it.
- **`NDEBUG`.** Defined by the build system for release. Every `assert` becomes `((void)0)`, including any side effects inside - the classic trap.
- **Logging to disk.** Real loggers add timestamps, file and line, write to stderr or a file, flush, and often buffer messages on a background thread. Ours lives in memory and is drawn on screen.
- **Thread safety.** `log_add` from two threads races on `count` and `start`. A mutex or per-thread logs are the fix.
- **Memory.** 64 records x 100 bytes = 6.4 KB, constant forever.
- **What to log.** State transitions, resource loads and failures, unusual values. Logging every frame floods the buffer; logging nothing leaves you blind.

## Testing

`make test` runs `tests/log_test.c` against the real `log.c`:

- a new logger is empty at the info level
- stored text and level read back
- messages below the minimum are refused
- after `LOG_LINES + 36` messages the ring keeps 64, starting at `m36` and ending at `m99`
- out-of-range indices return `NULL`
- long messages are truncated to `LOG_MAX - 1` and terminated
- clear empties the ring

The ring test is the important one: it proves the oldest entries were dropped and the logical order is intact after the wrap.

## Common mistakes

- **Growing a log forever.** Memory climbs until the process dies.
- **Forgetting the filter check.** Rejected messages still consume ring slots.
- **Mixing up logical and physical indices.** `log_at(i)` is not `lines[i]` after the first wrap.
- **Assuming a filter deletes old messages.** It gates new ones only.
- **Side effects inside `assert`.** They vanish in release.
- **Asserting on user input.** A bad config file should produce an error message, not an abort.
- **Enum name collisions.** Prefix enumerators that leave your module.
- **Not terminating copied text.** `snprintf` does it; `strncpy` does not.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `1`, `2` and `3` add messages with different severity.
- `F` changes which new messages are kept.
- After more than 17 messages you still see the newest one.
- `make test` finishes without an assertion message.

## Exercises

1. Add a timestamp (seconds since start) to each log line.
2. Add a `SEV_DEBUG` level below info and a color for it.
3. Write each stored message to a file with `file_write` from `0x12`.
4. Let `Up` and `Down` scroll back to older lines, and return to the newest when a message arrives.
5. Record `__FILE__` and `__LINE__` in each message.
6. Implement a variadic macro `LOG(level, fmt, ...)` with `vsnprintf`.
7. Replace `log_at`'s `NULL` return with an assert and discuss which design is right for an internal vs public API.
8. Run the game under lldb, force an invalid level, and inspect the abort.

## Answers

1. Add a `double time` field and store `GetTime()`. To keep the log testable, pass the time in as an argument.
2. Put it first in the enum so it is the smallest. The comparison with the minimum then works unchanged; the name and color tables need one more entry.
3. `file_write` replaces the whole file, so join all lines first, or open the file with `"ab"` to append.
4. Keep an offset from the newest line, clamp it to the number of hidden lines, and set it to 0 when a message is added.
5. The function would only see its own line. A macro is needed, because `__LINE__` is replaced where the macro is used.
6. `#define LOG(level, ...) log_fmt(level, __VA_ARGS__)`. `vsnprintf` cuts long messages at `LOG_MAX` and always writes the final zero.
7. Inside one program a bad index is a bug, so an assert finds it early. In a public library you do not control the caller, so a documented `NULL` is friendlier.
8. lldb stops with `SIGABRT`. `bt` shows the system's abort functions first; the first frame from your own file is the cause.

## What you learned

- A log records events with a severity, and the minimum level filters what is stored.
- A ring buffer keeps the newest N entries in fixed memory with O(1) operations, using `start` and `count` to map logical to physical indices.
- Enum constants share one global namespace, so public names need prefixes.
- `assert` stops the program on a violated invariant, is removed by `NDEBUG`, and must never contain side effects.
- `_Static_assert` checks facts at compile time.
- Bounded copies (`snprintf`) and bounds checks are the same discipline as every other buffer in this book.

## Next

[Lesson 0x14 - Config and Command Line](chapter-0x14-config-and-command-line.md):
reading settings from arguments and files, with defaults and validation.
