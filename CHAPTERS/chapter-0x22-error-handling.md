# Lesson 0x22 - Error Handling

> **Before you start:** [Lesson 0x21 - Asset Manager](chapter-0x21-asset-manager.md)
>
> **Goal:** make failure explicit. Return an error code from every fallible function, give each code a name and a human message, propagate the first failure, and never leave a caller guessing whether a result is valid.
>
> **Files:** [`lessons/0x22-error-handling/`](../lessons/0x22-error-handling/)

Controls: `L` reloads the settings file, `Esc` exits. Edit `assets/settings.cfg` and reload to see success and failure reported.

By the end you will be able to explain the error-handling options in C, why an enum return plus an out-parameter is the common pattern, how to validate syntax before range, why trailing whitespace matters, and how `goto` cleanup keeps multi-resource functions honest.

## What you need

- Lesson `0x21` finished
- `clang-format` for the format check

## Ways to handle failure

A function can fail in several ways, and C offers no exceptions. The options:

| Strategy | When | Cost |
| --- | --- | --- |
| Ignore | almost never | bugs hide |
| `assert` and crash | programmer errors, broken invariants | gone in release (`0x13`) |
| Return a sentinel (`-1`, `NULL`) | simple APIs | one value can mean several things |
| Return an error enum | most fallible APIs | caller must check |
| `errno` plus return | OS wrappers | global-ish, easy to forget |
| Out-param plus status | return a value *and* a status | more verbose |
| `goto` cleanup | many acquired resources | one exit path |

This lesson uses the enum: every fallible function returns `err_t`, and results come back through pointers.

```c
err_t settings_load(settings_t *out, const char *path);
```

The return says *whether*, the out-parameter says *what*. The contract is in the header: `out` is unchanged unless `ERR_NONE` is returned.

## The error enum

```c
typedef enum {
  ERR_NONE,   // Success.
  ERR_IO,     // File could not be read.
  ERR_PARSE,  // Text was not a number or a key was missing.
  ERR_RANGE,  // Number outside 1..9999.
  ERR_MEMORY, // Allocation failed.
  ERR_COUNT,  // Number of codes.
} err_t;
```

`ERR_NONE` is zero, so `if (e)` is a quick failure test and success is the default zero value. `ERR_COUNT` is the sentinel for array sizes (`0x0A`, `0x13`).

Two strings per code:

- `err_name`: machine-friendly, for logs: `io`, `parse`, `range`.
- `err_text`: human-friendly, for the screen: "cannot read the file".

Keeping them separate matters: logs get grepped, players read sentences. The name is stable; the text can change or be localized.

Bounds-check the lookup - an enum can hold any integer after a cast.

## Syntax before range

Parsing a number has two failure modes:

```c
err_t parse_dim(const char *text, int *out) {
  char *end;
  long v = strtol(text, &end, 10);
  if (!whole_number(text, end))
    return ERR_PARSE;
  return checked(v, out);
}
```

- `ERR_PARSE`: the text was not a number at all (`"abc"`, `"12x"`).
- `ERR_RANGE`: it was a number but not a legal dimension (`0`, `10000`).

They are different mistakes with different fixes: a parse error is a broken file, a range error is a wrong value. Collapsing them into `-1` loses that.

`strtol` sets `end` to the first unconverted character. `whole_number` checks that nothing but whitespace follows - and that at least something was converted (`end != start`, because `"abc"` leaves `end == start`).

**The trailing whitespace is the subtle part.** `"640"` parses cleanly, but a value cut out of a file is often `" 640 "` with a space someone typed, or `" 640\r"` from an editor that ends lines the Windows way. Those extra characters belong to the line, not the number. A strict `*end == '\0'` check would reject a perfectly good value, so `whole_number` steps over whitespace before it looks for the end. The test `test_parse_space` pins this with `"640\n"` and `" 480 \r\n"`.

## Finding a field

```c
const char *at = find_value(text, key);
if (at == NULL || strcspn(at, "\n") >= VALUE_MAX)
  return ERR_PARSE;
memcpy(value, at, strcspn(at, "\n"));
return parse_dim(value, out);
```

A settings file is a list of lines, so we search it one line at a time. `find_value` asks the same question of every line: does this line *start* with the whole key, followed by `=`? If so, it returns the text after the `=`.

It is tempting to write `strstr(text, "width")` and then look for the next `=`. That shorter version accepts broken files, because `strstr` does not know what a line is:

| File | What the shortcut does | What we do |
| --- | --- | --- |
| `width` then `height = 480` | finds the `=` on the *next* line, so width becomes 480 | `ERR_PARSE` |
| `max_width = 5` then `width = 640` | finds "width" inside "max_width", so width becomes 5 | 640 |
| `width = 640 junk` | reads 640 and hides the junk | `ERR_PARSE` |

`strcspn(at, "\n")` counts the characters before the newline: for `" 640\nheight..."` it is 4. We copy those 4 characters into `value` and nothing else, so `parse_dim` never sees the next line. A value of 32 characters or more is refused before the copy, so the buffer cannot overflow - the `0x12` discipline again.

## Propagating the first error

```c
settings_t loaded = {0};
err_t e = read_text(path);
e = e == ERR_NONE ? read_both(&loaded) : e;
if (e == ERR_NONE)
  *out = loaded;
return e;
```

Each step runs only if the previous one succeeded, and the first failure is the one returned. It has the same shape as `a && b && c`, with an error value instead of a boolean.

Notice where the numbers go: into `loaded`, a local copy. Only when *everything* worked does `*out = loaded` hand them over. Suppose the game is running at 800x450 and you save a file with `width = 1000` and `height = x`. Width parses, height fails, and the function returns `ERR_PARSE` - with the caller still holding 800x450, not a mixture of 1000 and 450. "On failure, nothing changed" is called the **strong guarantee**.

The caller decides what to do: show it, log it, retry, or abort. The function reports; it does not decide policy.

## `goto` cleanup

Not needed here (the file handle is closed inside `file_read`), but the pattern for functions that acquire several resources is:

```c
bool load(void) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return false;
  char *buf = malloc(size);
  if (!buf)
    goto out_file;
  ...
  free(buf);
out_file:
  fclose(f);
  return ok;
}
```

One exit, resources freed in reverse order, no duplicated cleanup on each failure path. Many C projects ban `goto` except for this.

## New words

| Word | Meaning |
| --- | --- |
| error code | a value describing success or a failure kind |
| sentinel | a special value meaning failure (`-1`, `NULL`) |
| out-parameter | a pointer the function fills with a result |
| propagate | pass an error up to the caller |
| errno | the C library's global error number |
| parse error | input was not in the expected form |
| range error | input was well-formed but invalid |
| strong guarantee | state unchanged when an operation fails |
| cleanup path | code that frees acquired resources |
| fatal vs recoverable | cannot continue vs can be reported |

## The code

```
src/
  main.c      <- entry point
  game.c      <- reloads and displays the result
  game.h
  error.c     <- codes, messages, parsing and loading
  error.h
  textfile.c  <- file reading, reused from 0x12
  textfile.h
tests/
  error_test.c <- names, ok, parse, load, missing, bad values
assets/
  settings.cfg <- width = 640, height = 480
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
// src/error.h
#ifndef ERROR_H
#define ERROR_H

#include <stdbool.h>

/**
 * @brief Result codes for fallible operations
 */
typedef enum {
  ERR_NONE,   // Success.
  ERR_IO,     // File could not be read.
  ERR_PARSE,  // Text was not a number or a key was missing.
  ERR_RANGE,  // Number outside 1..9999.
  ERR_MEMORY, // Allocation failed.
  ERR_COUNT,  // Number of codes.
} err_t;

/**
 * @brief Two validated dimensions
 */
typedef struct {
  int width;  // Width in pixels.
  int height; // Height in pixels.
} settings_t;

/**
 * @brief Whether a result is success
 *
 * @param e result
 * @return true for ERR_NONE
 */
bool err_ok(err_t e);

/**
 * @brief Short machine name of a result
 *
 * @param e result
 * @return name, or "?" for an invalid value
 */
const char *err_name(err_t e);

/**
 * @brief Human-readable description of a result
 *
 * @param e result
 * @return description
 */
const char *err_text(err_t e);

/**
 * @brief Parse one dimension
 *
 * @param text digits only
 * @param out receives the value on success
 * @return ERR_NONE, ERR_PARSE or ERR_RANGE
 */
err_t parse_dim(const char *text, int *out);

/**
 * @brief Load width and height from "key = value" text
 *
 * @param out receives the values; unchanged unless ERR_NONE is returned
 * @param path file path
 * @return ERR_NONE or the first error found
 */
err_t settings_load(settings_t *out, const char *path);

#endif // ERROR_H
```

```c
// src/error.c
#include "error.h"
#include "textfile.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

// Smallest and largest accepted dimension.
#define DIM_MIN 1
#define DIM_MAX 9999
// Buffer for the settings file.
#define SETTINGS_MAX 1024
// Longest value on one line, plus the ending zero.
#define VALUE_MAX 32

// Settings file contents, single-threaded.
static char text[SETTINGS_MAX];

bool err_ok(err_t e) { return e == ERR_NONE; }

const char *err_name(err_t e) {
  static const char *NAMES[ERR_COUNT] = {"none", "io", "parse", "range",
                                         "memory"};
  if (e < 0 || e >= ERR_COUNT)
    return "?";
  return NAMES[e];
}

const char *err_text(err_t e) {
  static const char *TEXTS[ERR_COUNT] = {
      "no error", "cannot read the file", "expected a number",
      "number out of range", "out of memory"};
  if (e < 0 || e >= ERR_COUNT)
    return "unknown error";
  return TEXTS[e];
}

/**
 * @brief Whether only whitespace follows a parsed number
 *
 * @param start start of the text
 * @param end where strtol stopped
 * @return true when the whole text was consumed
 */
static bool whole_number(const char *start, char *end) {
  while (isspace((unsigned char)*end))
    ++end;
  return end != start && *end == '\0';
}

/**
 * @brief Range-check a parsed number and store it
 *
 * @param v parsed value
 * @param out receives the value
 * @return ERR_NONE or ERR_RANGE
 */
static err_t checked(long v, int *out) {
  if (v < DIM_MIN || v > DIM_MAX)
    return ERR_RANGE;
  *out = (int)v;
  return ERR_NONE;
}

err_t parse_dim(const char *text, int *out) {
  char *end;
  long v = strtol(text, &end, 10);
  if (!whole_number(text, end))
    return ERR_PARSE;
  return checked(v, out);
}

/**
 * @brief Step over spaces and tabs
 *
 * @param s text
 * @return first character that is neither
 */
static const char *skip_blank(const char *s) { return s + strspn(s, " \t"); }

/**
 * @brief The value on one line, when the line starts with the whole key
 *
 * @param line start of the line
 * @param key key to match
 * @return text after the equals sign, or NULL when the key is not here
 */
static const char *value_on(const char *line, const char *key) {
  size_t n = strlen(key);
  line = skip_blank(line);
  if (strncmp(line, key, n) != 0)
    return NULL;
  line = skip_blank(line + n);
  return *line == '=' ? line + 1 : NULL;
}

/**
 * @brief Look for a key at the start of every line
 *
 * @param text whole file
 * @param key key to find
 * @return its value, or NULL when no line has the key
 */
static const char *find_value(const char *text, const char *key) {
  const char *value = value_on(text, key);
  while (value == NULL && (text = strchr(text, '\n')) != NULL)
    value = value_on(++text, key);
  return value;
}

/**
 * @brief Read one "key = value" line
 *
 * @param text whole file
 * @param key key to find
 * @param out receives the value
 * @return error code
 */
static err_t read_field(const char *text, const char *key, int *out) {
  char value[VALUE_MAX] = {0};
  const char *at = find_value(text, key);
  if (at == NULL || strcspn(at, "\n") >= VALUE_MAX)
    return ERR_PARSE;
  memcpy(value, at, strcspn(at, "\n"));
  return parse_dim(value, out);
}

/**
 * @brief Read the settings file into the static buffer
 *
 * @param path file path
 * @return ERR_NONE or ERR_IO
 */
static err_t read_text(const char *path) {
  if (file_read(path, text, sizeof(text)) < 0)
    return ERR_IO;
  return ERR_NONE;
}

/**
 * @brief Read width, then height, stopping at the first error
 *
 * @param s receives the values
 * @return error code
 */
static err_t read_both(settings_t *s) {
  err_t e = read_field(text, "width", &s->width);
  return e == ERR_NONE ? read_field(text, "height", &s->height) : e;
}

err_t settings_load(settings_t *out, const char *path) {
  settings_t loaded = {0};
  err_t e = read_text(path);
  e = e == ERR_NONE ? read_both(&loaded) : e;
  if (e == ERR_NONE)
    *out = loaded;
  return e;
}
```

```c
// src/game.c
#include "game.h"
#include "error.h"
#include "raylib.h"

// Settings file, relative to the lesson folder.
#define SETTINGS_PATH "assets/settings.cfg"

// Loaded settings.
static settings_t settings = {800, 450};
// Result of the last load.
static err_t last = ERR_NONE;

/**
 * @brief Reload the settings file
 *
 * @param none
 * @return none
 */
static void reload(void) { last = settings_load(&settings, SETTINGS_PATH); }

/**
 * @brief Read the reload key
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_L))
    reload();
}

/**
 * @brief Draw a box whose size follows the settings
 *
 * @param none
 * @return none
 */
static void draw_box(void) {
  float w = (float)settings.width / 8.0f;
  float h = (float)settings.height / 8.0f;
  DrawRectangle((int)((SCREEN_W - w) / 2), 150, (int)w, (int)h, MAROON);
}

/**
 * @brief Draw the settings and the last error
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  Color c = err_ok(last) ? DARKGRAY : RED;
  DrawText(TextFormat("settings: %dx%d", settings.width, settings.height), 10,
           10, 16, DARKGRAY);
  DrawText(TextFormat("%s: %s", err_name(last), err_text(last)), 10, 30, 16, c);
  DrawText("L: reload   Esc: quit", 10, 50, 16, GRAY);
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
  draw_box();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x22: Errors");
  reload();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x22-error-handling
make run
```

Edit `assets/settings.cfg`, press `L`: a valid file updates the box, an invalid one shows a red message.

## Line by line

### `err_t`

The enum is the vocabulary of failure. Zero is success, so zero-initialized state is valid, and `ERR_COUNT` sizes the lookup tables.

### `err_name` and `err_text`

Parallel arrays indexed by the enum, with bounds checks. Two functions because two audiences: logs want `parse`, players want "expected a number".

### `whole_number`

```c
while (isspace((unsigned char)*end))
  ++end;
return end != start && *end == '\0';
```

Skip trailing whitespace, require that something was parsed and that nothing else remains. `end != start` rejects `"abc"` (where `strtol` consumed nothing); `*end == '\0'` rejects `"12x"`.

### `checked`

Range validation separated from parsing. Returns `ERR_RANGE` without touching `out`, or stores and returns `ERR_NONE`.

### `parse_dim`

`strtol` for the number, `whole_number` for the syntax, `checked` for the range. Three concerns, three helpers, seven lines.

### `skip_blank` and `value_on`

`skip_blank` steps over spaces and tabs: `strspn(s, " \t")` counts how many there are at the front. `value_on` checks one line. For `"  width = 640"` and the key `width` it skips the 2 spaces, compares 5 characters, skips the space after the key, finds `=` and returns a pointer to `" 640"`. For `"width2 = 6"` the first 5 characters match too, but the next one is `2`, not `=`, so it returns `NULL`.

### `find_value`

Try the first line, then use `strchr` to hop to each newline and try the text after it. The loop ends when a line has the key or when `strchr` finds no more newlines and returns `NULL`.

### `read_field`

Find the value, refuse it when it is missing or too long, copy it up to the end of its line, parse it. `value` starts as all zeros, so the copied text always ends with a zero byte.

### `read_text`

One bounded file read into a static buffer, returning `ERR_IO` on failure. The buffer is static so the returned text outlives nothing - it is used immediately.

### `settings_load`

Read the file, then let `read_both` read width and height, stopping at the first error. The values collect in `loaded` and are copied to `*out` in one step at the end, so a failed load leaves the caller's settings exactly as they were.

### `reload` and `draw_hud`

The game stores the last `err_t` and shows both strings. Green-gray for success, red for failure - the error is visible, not silent.

## Under the hood

- **Returning an enum** is returning an int in a register; the cost is nothing.
- **Every caller must check.** C does not force it. `(void)setting_load(...)` to silence a warning is a smell; logging at the boundary and returning is better.
- **`errno`** is the C library's mechanism for system calls: `fopen` returns `NULL` and sets `errno` to `ENOENT` or `EACCES`. It is thread-local and easily clobbered, so check it immediately.
- **Exhaustive switches.** `switch (e)` over an enum with all cases and no `default` lets `-Wswitch` warn when a new code is added but not handled - a cheap way to find forgotten paths.
- **Layered errors.** An engine often wraps a lower code in a higher one ("asset load failed" caused by "file IO"), keeping both. Our flat enum is enough here.
- **Fatal vs recoverable.** A missing settings file is recoverable (use defaults). A corrupted entity array is not. `assert` and error returns are for different kinds of failure, not competitors.
- **User vs developer messages.** `err_text` is developer-facing English. Shipping to players needs localization, and a separate layer for it.
- **The strong guarantee.** "On failure nothing changed" makes callers simpler. Implement it by computing into locals and committing once.
- **Static buffers.** `read_text` uses file-scope storage, which makes `settings_load` non-reentrant and not thread-safe. A caller-provided buffer would fix it.

## Testing

`make test` runs `tests/error_test.c` against the real `error.c`:

- names and texts exist for every code, invalid codes are safe
- only `ERR_NONE` is success
- `"640"` parses, `"abc"` and `"12x"` are parse errors, `"0"` and `"10000"` range errors
- whitespace around a number is allowed, including `\n` and `\r\n`
- a valid file loads both values
- a missing file is `ERR_IO`
- `width = x` is `ERR_PARSE`; `height = 0` is `ERR_RANGE`
- a key with no value, or with junk after it, is `ERR_PARSE`
- comments, `max_width` and `width2` are not mistaken for `width`
- a failed load leaves the old settings unchanged

The last three are the ones worth copying into your own projects. Files that are *almost* right are far more common than files that are completely wrong, and a loader that quietly accepts them hides the mistake from the person who made it.

## Common mistakes

- **Ignoring return values.** The most common C bug.
- **One sentinel for several failures.** `-1` cannot say why.
- **Using `out` without checking the status.** The contract says it is only valid on success.
- **Validating range before syntax.** `strtol` on `"abc"` gives 0, which may pass a range check.
- **Rejecting trailing whitespace.** A file value is not a bare number.
- **Searching a whole file with `strstr`.** It matches inside other words and across lines.
- **Writing results before every check has passed.** The caller ends up with half of a broken file.
- **Copying without a limit.** Check the length against the buffer first.
- **Asserting on user input.** Bad input is not a broken invariant.
- **Swallowing errors in a helper.** Log at the boundary, propagate in the middle.
- **Comparing against the wrong `errno`.** Check it immediately after the call.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make run` shows a box of the size in `assets/settings.cfg`.
- Change `width` to `abc`, press `L`: a red message appears and the box keeps its size.
- Put the value on the next line, as in `width` and then `= 640` below it, and press `L`: it is refused, because a key and its value belong on one line.
- Restore the file and press `L`: the message goes away.

## Exercises

1. Add a third key, `fps`, that must be between 1 and 240, and keep the strong guarantee.
2. Make `read_text` take a caller-provided buffer and remove the static.
3. Add `ERR_KEY` for a missing key, separate from `ERR_PARSE`.
4. Add a `switch` over `err_t` that maps to exit codes and verify `-Wswitch` catches a missing case.
5. Write a `goto` cleanup version of a function that opens two files.
6. Add line numbers to the error: `parse` on line 2.
7. Log every failure with `0x13`'s logger at the boundary and return it.
8. Write a fuzz test feeding random text to `settings_load` under ASan.

## Answers

1. Add `int fps;` to the settings and parse it with a function like `parse_dim` that accepts 1 to 240. Read it into the temporary copy, next to width and height. The live settings change only after all three succeeded.
2. Change it to `read_text(const char *path, char *buf, int cap)` and declare the buffer in `settings_load`. Now two files can be read at the same time, and nobody else can overwrite the text.
3. Return `ERR_KEY` where the search finds no line with that key, and `ERR_PARSE` where a value was found but is not a number. Add a name and a text for it, or the test over all codes fails.
4. Write `switch (e)` without a `default`. Remove one case and build: `-Wall` includes `-Wswitch`, and with `-Werror` the build stops with "enumeration value not handled in switch".
5. Open A; if that fails, return. Open B; if that fails, `goto close_a`. At the end, `close_b:` closes B and falls through to `close_a:`. The labels stand in reverse order of the opens, so only what was opened gets closed.
6. Count the line breaks before the value: start at 1 and add one for each `\n` between the start of the text and the position of the error. Return the number through a pointer, since the return value is the code.
7. Log once, in the function that decides what to do about the failure, and still return the code. If every level logs, one missing file gives you five messages.
8. Fill a buffer with random bytes, write it to a file and call `settings_load` in a loop, with `-fsanitize=address,undefined`. Check two things: no crash, and on failure the settings are the same as before. Print the seed so you can repeat a bad case.

## What you learned

- Failure must be explicit: an enum return plus out-parameters is the C workhorse.
- Success is zero, and a `ERR_COUNT` sentinel sizes the tables.
- Machine names and human messages are different strings for different audiences.
- Syntax errors and range errors are different failures with different fixes.
- Trailing whitespace matters when parsing values out of lines.
- Propagate the first error; let the caller decide policy.
- `goto` cleanup is the accepted pattern for multiple resources.
- Tests are how error paths stop being hypothetical.

## Next

[Lesson 0x23 - Palette](chapter-0x23-palette.md): the shared color palette as a
real engine resource, with lookups and swaps.
