# Lesson 0x14 - Config and Command Line

> **Before you start:** [Lesson 0x13 - Logging and Asserts](chapter-0x13-logging-and-asserts.md)
>
> **Goal:** take settings from three places - built-in defaults, a config file and the command line - apply them in priority order, validate them, and use them to open a window with the chosen size, frame cap and speed.
>
> **Files:** [`lessons/0x14-config-and-command-line/`](../lessons/0x14-config-and-command-line/)

Controls: `WASD` or arrows move the square, `R` recenters it, `Esc` exits.

By the end you will be able to explain what `argc` and `argv` are, how a shell turns a command into them, what `offsetof` does, why a settings table beats a chain of `if`s, and how validation keeps a bad config from breaking the game.

## What you need

- Lesson `0x13` finished
- `clang-format` for the format check

## Three sources of settings

A game's settings usually come from:

1. **Defaults** baked into the program: 800x450, 60 FPS, speed 240 pixels per second.
2. **A config file** the player can edit: `width = 1024`.
3. **The command line**, for this run only: `./config --width 1200`.

They are applied in that order, each overriding the previous:

```
defaults  ->  file  ->  command line  ->  final settings
```

Later sources win. A file value beats a default; an argument beats the file. This is why the argument parser runs last.

## Command-line arguments

When you run:

```sh
./config --width 1200 --speed 480
```

the shell splits the line and starts the program with an array of strings:

```
argc = 5

argv
+--------+      +------------------+
| argv[0]| ---> | "./config"       |  the program name
+--------+      +------------------+
| argv[1]| ---> | "--width"        |
+--------+      +------------------+
| argv[2]| ---> | "1200"           |
+--------+      +------------------+
| argv[3]| ---> | "--speed"        |
+--------+      +------------------+
| argv[4]| ---> | "480"            |
+--------+      +------------------+
| NULL   |       (end marker)
```

`argc` is the count, `argv` is an array of `char *` - pointers to the strings - terminated by a `NULL` pointer. `argv[0]` is the program name, so real arguments start at index 1.

The shell is not the program: it does the splitting (respecting quotes and escapes) and passes the pieces. Your program sees only the array.

`main` can receive them:

```c
int main(int argc, char **argv) { return game_run(argc, argv); }
```

It still does one thing - delegate - but now passes the arguments along.

## A data-driven settings table

The obvious `config_set` is a chain:

```c
if (strcmp(key, "width") == 0) c->width = atoi(value);
else if (strcmp(key, "height") == 0) c->height = atoi(value);
else if ...
```

Four settings already strain the 8-line limit, and each new setting copies the same shape. The table version stores the *description* of each setting:

```c
typedef struct {
  const char *name; // Key in the file or after --.
  size_t offset;    // Field offset in config_t.
  bool is_float;    // Field type.
  float min, max;   // Allowed range.
} config_key_t;
```

and one row per setting:

```c
static const config_key_t KEYS[] = {
    {"width", offsetof(config_t, width), false, 320.0f, 3840.0f},
    ...
};
```

`offsetof(type, member)` is a standard macro (from `<stddef.h>`) that gives the byte offset of a member inside a struct. For `config_t { int width; int height; int fps; float speed; }` on arm64:

```
offsetof(config_t, width)  = 0
offsetof(config_t, height) = 4
offsetof(config_t, fps)    = 8
offsetof(config_t, speed)  = 12
```

Given a pointer to a `config_t`, the address of a field is `(char *)c + offset` - pointer arithmetic on a byte pointer, exactly like `0x10`'s element slots. Cast that address to `int *` or `float *` and store.

Why is that safe? Because the address really is an `int` or `float` object inside the struct, and the offset came from `offsetof` for that exact member. Alignment is guaranteed by the struct layout. This is not type punning; it is reaching a real object through a computed address.

Adding a setting is now one row, and the loop, the parser and the clamp all work unchanged.

## Parsing and validating

`strtol` and `strtof` convert text to numbers and report where they stopped:

```c
char *end;
long v = strtol("1200", &end, 10);   // v = 1200, end points at '\0'
```

Checking `end != s && *end == '\0'` means the *whole* string was a number. `"12abc"` parses 12 and leaves `end` at `'a'` - rejected. `"abc"` parses nothing - rejected.

A parsed number is not automatically a good number. `--width 99999` would create an absurd window, so each setting has a range and the value is clamped:

```c
*(int *)field = n < min ? min : (n > max ? max : (int)n);
```

Validation is not optional: a config file is untrusted input. It can contain negatives, huge numbers, or words.

## The file format

```
# kENGINE settings
width = 800
speed = 240
```

Comments start with `#`, blank lines are ignored, and each line is `key = value`. The parser splits at the first `=`, trims both sides, and looks the key up in the table. Unknown keys are ignored, so an old config still works with a newer build.

## The code

```
src/
  main.c      <- entry point with arguments
  game.c      <- window, player and settings display
  game.h
  config.c    <- the settings table and parsers
  config.h
  textfile.c  <- file and line helpers, reused from 0x12
  textfile.h
tests/
  config_test.c <- defaults, set, clamp, invalid, load, args, precedence
kengine.cfg   <- the editable settings file
```

```c
// src/main.c
#include "game.h"

int main(int argc, char **argv) { return game_run(argc, argv); }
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
 * @param argc argument count
 * @param argv argument vector
 * @return 0 on success
 */
int game_run(int argc, char **argv);

#endif // GAME_H
```

```c
// src/textfile.h
#ifndef TEXTFILE_H
#define TEXTFILE_H

#include <stdbool.h>

/**
 * @brief Read a file into a bounded buffer
 *
 * @param path file path
 * @param buf destination, always terminated on success
 * @param cap buffer capacity in bytes
 * @return bytes read, or -1 when cap is not positive or the file will not open
 */
int file_read(const char *path, char *buf, int cap);

/**
 * @brief Write a string to a file
 *
 * @param path file path
 * @param text text to write
 * @return true when every byte reached the file, false on a full disk
 */
bool file_write(const char *path, const char *text);

/**
 * @brief Split text into trimmed lines in place
 *
 * @param text mutable text, modified
 * @param lines receives the line pointers
 * @param max maximum number of lines
 * @return number of lines stored
 */
int text_lines(char *text, char **lines, int max);

/**
 * @brief Trim whitespace from both ends in place
 *
 * @param s mutable string
 * @return none
 */
void text_trim(char *s);

#endif // TEXTFILE_H
```

```c
// src/textfile.c
#include "textfile.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

int file_read(const char *path, char *buf, int cap) {
  FILE *f = cap > 0 ? fopen(path, "rb") : NULL;
  if (!f)
    return -1;
  int n = (int)fread(buf, 1, (size_t)cap - 1, f);
  buf[n] = '\0', fclose(f);
  return n;
}

bool file_write(const char *path, const char *text) {
  FILE *f = fopen(path, "wb");
  if (!f)
    return false;
  size_t n = strlen(text);
  bool ok = fwrite(text, 1, n, f) == n;
  return fclose(f) == 0 && ok;
}

/**
 * @brief Trim leading whitespace in place
 *
 * @param s mutable string
 * @return none
 */
static void trim_left(char *s) {
  int n = 0;
  while (isspace((unsigned char)s[n]))
    ++n;
  if (n > 0)
    memmove(s, s + n, strlen(s + n) + 1);
}

void text_trim(char *s) {
  int len = (int)strlen(s);
  while (len > 0 && isspace((unsigned char)s[len - 1]))
    s[--len] = '\0';
  trim_left(s);
}

/**
 * @brief Cut one line and prepare the next
 *
 * @param p start of the line
 * @return start of the next line, or NULL at the end
 */
static char *cut_line(char *p) {
  char *end = strchr(p, '\n');
  if (end)
    *end = '\0';
  text_trim(p);
  return end ? end + 1 : NULL;
}

int text_lines(char *text, char **lines, int max) {
  int n = 0;
  char *p = text;
  while (n < max && p && *p)
    lines[n++] = p, p = cut_line(p);
  return n;
}
```

```c
// src/config.h
#ifndef CONFIG_H
#define CONFIG_H

#include <stdbool.h>

/**
 * @brief Run-time settings
 */
typedef struct {
  int width;   // Window width in pixels.
  int height;  // Window height in pixels.
  int fps;     // Frame cap.
  float speed; // Player speed in pixels per second.
} config_t;

/**
 * @brief The built-in defaults
 *
 * @param none
 * @return default settings
 */
config_t config_default(void);

/**
 * @brief Apply one key and value
 *
 * @param c settings
 * @param key setting name
 * @param value text value
 * @return true when the key is known and the value parses
 */
bool config_set(config_t *c, const char *key, const char *value);

/**
 * @brief Load "key = value" lines from a file, ignoring a missing file
 *
 * @param c settings
 * @param path file path
 * @return none
 */
void config_load(config_t *c, const char *path);

/**
 * @brief Apply "--key value" pairs from the command line
 *
 * @param c settings
 * @param argc argument count
 * @param argv argument vector
 * @return none
 */
void config_args(config_t *c, int argc, char **argv);

#endif // CONFIG_H
```

```c
// src/config.c
#include "config.h"
#include "textfile.h"
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

// Maximum config file size in bytes.
#define CONFIG_MAX 4096
// Maximum lines in a config file.
#define CONFIG_LINES 128

/**
 * @brief One recognized setting
 */
typedef struct {
  const char *name; // Key in the file or after --.
  size_t offset;    // Field offset in config_t.
  bool is_float;    // Field type.
  float min, max;   // Allowed range.
} config_key_t;

// Every setting, in display order.
static const config_key_t KEYS[] = {
    {"width", offsetof(config_t, width), false, 320.0f, 3840.0f},
    {"height", offsetof(config_t, height), false, 240.0f, 2160.0f},
    {"fps", offsetof(config_t, fps), false, 10.0f, 240.0f},
    {"speed", offsetof(config_t, speed), true, 30.0f, 1000.0f},
};
// Number of recognized settings.
#define KEY_COUNT (int)(sizeof(KEYS) / sizeof(KEYS[0]))

/**
 * @brief Parse a whole string as a whole number
 *
 * @param s text
 * @param out parsed value
 * @return true when the whole string is a number
 */
static bool parse_int(const char *s, long *out) {
  char *end;
  long v = strtol(s, &end, 10);
  if (end == s || *end != '\0')
    return false;
  *out = v;
  return true;
}

/**
 * @brief Parse a whole string as a finite float
 *
 * @param s text
 * @param out parsed value
 * @return true when the whole string is a number
 */
static bool parse_float(const char *s, float *out) {
  char *end;
  float v = strtof(s, &end);
  if (end == s || *end != '\0' || !isfinite(v))
    return false;
  *out = v;
  return true;
}

/**
 * @brief Store an int, clamped to its range
 *
 * @param field field address
 * @param v text value
 * @param min lowest allowed
 * @param max highest allowed
 * @return true when the value parsed
 */
static bool set_int(void *field, const char *v, int min, int max) {
  long n;
  if (!parse_int(v, &n))
    return false;
  *(int *)field = n < min ? min : (n > max ? max : (int)n);
  return true;
}

/**
 * @brief Store a float, clamped to its range
 *
 * @param field field address
 * @param v text value
 * @param min lowest allowed
 * @param max highest allowed
 * @return true when the value parsed
 */
static bool set_float(void *field, const char *v, float min, float max) {
  float n;
  if (!parse_float(v, &n))
    return false;
  *(float *)field = n < min ? min : (n > max ? max : n);
  return true;
}

/**
 * @brief Store one value into its field
 *
 * @param c settings
 * @param k setting description
 * @param v text value
 * @return true when the value parsed
 */
static bool set_value(config_t *c, const config_key_t *k, const char *v) {
  void *field = (char *)c + k->offset;
  if (k->is_float)
    return set_float(field, v, k->min, k->max);
  return set_int(field, v, (int)k->min, (int)k->max);
}

config_t config_default(void) { return (config_t){800, 450, 60, 240.0f}; }

bool config_set(config_t *c, const char *key, const char *value) {
  for (int i = 0; i < KEY_COUNT; ++i)
    if (strcmp(key, KEYS[i].name) == 0)
      return set_value(c, &KEYS[i], value);
  return false;
}

/**
 * @brief Apply one "key = value" line
 *
 * @param c settings
 * @param line mutable line
 * @return none
 */
static void config_line(config_t *c, char *line) {
  char *eq = strchr(line, '=');
  if (eq == NULL || line[0] == '#')
    return;
  *eq = '\0';
  text_trim(line), text_trim(eq + 1);
  config_set(c, line, eq + 1);
}

void config_load(config_t *c, const char *path) {
  char text[CONFIG_MAX], *lines[CONFIG_LINES];
  if (file_read(path, text, sizeof(text)) < 0)
    return;
  int n = text_lines(text, lines, CONFIG_LINES);
  for (int i = 0; i < n; ++i)
    config_line(c, lines[i]);
}

/**
 * @brief Apply the argument pair at the front of a list
 *
 * @param c settings
 * @param left arguments left, at least 1
 * @param argv first argument left
 * @return arguments used up: 2 for a good pair, otherwise 1
 */
static int config_pair(config_t *c, int left, char **argv) {
  if (left < 2 || strncmp(argv[0], "--", 2) != 0)
    return 1;
  return config_set(c, argv[0] + 2, argv[1]) ? 2 : 1;
}

void config_args(config_t *c, int argc, char **argv) {
  int i = 1;
  while (i < argc)
    i += config_pair(c, argc - i, argv + i);
}
```

```c
// src/game.c
#include "game.h"
#include "config.h"
#include "raylib.h"
#include "raymath.h"

// Config file, relative to the lesson folder.
#define CONFIG_PATH "kengine.cfg"
// Player square size in pixels.
#define PLAYER_SIZE 32.0f
// Half the player size.
#define HALF (PLAYER_SIZE / 2.0f)

// Loaded settings.
static config_t cfg;
// Player center in screen pixels.
static Vector2 player;

/**
 * @brief Center the player in the window
 *
 * @param none
 * @return none
 */
static void reset(void) {
  player = (Vector2){(float)GetScreenWidth() / 2.0f,
                     (float)GetScreenHeight() / 2.0f};
}

/**
 * @brief Apply one movement step and keep the player inside
 *
 * @param dx horizontal direction
 * @param dy vertical direction
 * @param dt seconds since the last frame
 * @return none
 */
static void move_player(float dx, float dy, float dt) {
  player.x = Clamp(player.x + dx * cfg.speed * dt, HALF,
                   (float)GetScreenWidth() - HALF);
  player.y = Clamp(player.y + dy * cfg.speed * dt, HALF,
                   (float)GetScreenHeight() - HALF);
}

/**
 * @brief Read the movement keys and move
 *
 * @param none
 * @return none
 */
static void update_player(void) {
  float dt = GetFrameTime();
  float dx = (float)(IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT));
  dx -= (float)(IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT));
  float dy = (float)(IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN));
  dy -= (float)(IsKeyDown(KEY_W) || IsKeyDown(KEY_UP));
  move_player(dx, dy, dt);
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_player();
  if (IsKeyPressed(KEY_R))
    reset();
}

/**
 * @brief Draw the active settings and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("%dx%d  fps %d  speed %.1f", cfg.width, cfg.height,
                      cfg.fps, cfg.speed),
           10, 10, 16, DARKGRAY);
  DrawText("edit kengine.cfg or pass --width/--height/--fps/--speed", 10, 30,
           16, GRAY);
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
  DrawRectangle((int)(player.x - HALF), (int)(player.y - HALF),
                (int)PLAYER_SIZE, (int)PLAYER_SIZE, MAROON);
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

/**
 * @brief Load settings, apply arguments and open the window
 *
 * @param argc argument count
 * @param argv argument vector
 * @return none
 */
static void setup(int argc, char **argv) {
  cfg = config_default();
  config_load(&cfg, CONFIG_PATH);
  config_args(&cfg, argc, argv);
  InitWindow(cfg.width, cfg.height, "kENGINE - Lesson 0x14: Config");
  SetTargetFPS(cfg.fps);
  reset();
}

int game_run(int argc, char **argv) {
  setup(argc, argv);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x14-config-and-command-line
make run
```

Then try overrides:

```sh
./config --width 1000 --height 700 --speed 480
```

The window changes size and the square moves twice as fast. Edit `kengine.cfg` and run
again to see the file values take effect.

## Line by line

### `main` with arguments

```c
int main(int argc, char **argv) { return game_run(argc, argv); }
```

`char **argv` is a pointer to pointers - the array of strings shown earlier. `main` stays a one-line delegation; the arguments flow into the game.

### `config_t`

Four fields: two ints for the window, one for the frame cap, one float for speed. The struct is the schema of the config file.

### `config_key_t` and the table

Each row describes one setting: its name, where it lives, its type and its range. The table is `static const` - fixed at compile time, private to the file.

`KEY_COUNT` uses the `sizeof(array) / sizeof(element)` idiom to count rows automatically. Adding a row changes everything that follows.

### `parse_int` and `parse_float`

`strtol`/`strtof` convert and set `end` to the first unconverted character. `end == s` means nothing was converted (`"abc"`); `*end != '\0'` means there was trailing junk (`"12abc"`). Both are rejected. `strtof` also understands the words `nan` and `inf`, and turns `1e999` into infinity. `isfinite` is false for all of them, so they are rejected too. That matters for NaN ("not a number"): every comparison with NaN is false, so it would slip through the clamp and freeze the player at an impossible position.

### `set_int` and `set_float`

Parse, then clamp, then store. If parsing fails, the field is untouched and `false` is returned. The ternary chain is a compact clamp.

The order of the last two steps matters in `set_int`. `strtol` returns a `long`, 64 bits here, but the field is a 32-bit `int`. Take `--width 4294967297`, which is 2^32 + 1. Converting first would keep only the low 32 bits, the number 1, and the clamp would give 320. Clamping the `long` first gives 3840, the right end of the range, and then the conversion is safe.

### `set_value`: the offset trick

```c
void *field = (char *)c + k->offset;
if (k->is_float)
  return set_float(field, v, k->min, k->max);
return set_int(field, v, (int)k->min, (int)k->max);
```

`(char *)c` makes the arithmetic byte-wise. Adding the offset lands on the member. The cast to `float *` or `int *` inside the setters is valid because that address really holds that type. The `void *` keeps one variable for both cases.

### `config_set`

Walk the table, compare names, and delegate. Unknown keys return `false` and change nothing.

### `config_line`

Split at `=`, trim both halves, delegate. Comment lines and lines without `=` are skipped. Modifying the line in place is `0x12`'s technique.

### `config_load`

Read the file, split it into lines, apply each. A missing file leaves the defaults - the game still runs.

### `config_args`

```c
int i = 1;
while (i < argc)
  i += config_pair(c, argc - i, argv + i);
```

Start at 1 to skip the program name. `config_pair` looks at the front of what is left and says how many arguments it used:

```c
if (left < 2 || strncmp(argv[0], "--", 2) != 0)
  return 1;
return config_set(c, argv[0] + 2, argv[1]) ? 2 : 1;
```

It needs two arguments and the `--` prefix; `argv[0] + 2` skips the dashes and points at the key name. A good pair uses 2, anything else is skipped as 1. Follow `./config oops --width 1200`:

| `i` | front | answer | next `i` |
| --- | --- | --- | --- |
| 1 | `oops` | 1, no dashes | 2 |
| 2 | `--width 1200` | 2, applied | 4, done |

Stepping by two every time would have paired `oops` with `--width` and lost the setting.

Unknown keys and malformed values are ignored, which is forgiving: a typo does not crash the game. A stricter version would report them.

### `setup`

The precedence in four lines: defaults, file, arguments, then the window is created from the result. `SetTargetFPS(cfg.fps)` and the player speed read the same struct.

### `move_player` and the rest

Movement is the `0x02` pattern: direction times speed times `dt`, clamped inside the actual window (`GetScreenWidth`/`GetScreenHeight`, which reflect any OS adjustment to the requested size).

## Under the hood

- **`argv` memory.** The shell builds the strings and the pointer array; the process starts with them on the stack. `argv[argc]` is guaranteed to be `NULL`, which is why code can also loop `while (*argv)`.
- **Quoting is the shell's job.** `--title "my game"` arrives as one argument because the shell removed the quotes. Your program never sees them.
- **`offsetof`** expands to something like `((size_t)&((type *)0)->member)`, a constant computed by the compiler. It is valid only for standard-layout structs, which all plain C structs are.
- **Struct layout and padding.** Fields sit in declaration order with padding for alignment. `offsetof` returns the true offsets, padding included.
- **Strict aliasing.** Accessing an `int` object through `int *` is exact. Casting the same address to `float *` and writing would be undefined - which is why the table records the type and the setter casts accordingly.
- **`strtol` details.** It skips leading whitespace, accepts a sign, and sets `end`. Overflow sets `errno` to `ERANGE` and returns `LONG_MAX` or `LONG_MIN`, which our clamp then pulls into the allowed range.
- **Validation is security.** A config file is untrusted input. Widths are clamped, and the window API itself rejects absurd values. Clamping at the boundary is the same discipline as the arena capacity check.
- **Precedence is order, not conditionals.** Applying sources in sequence gives override behavior for free. No `if (arg) else if (file) else default` chain is needed.
- **Environment variables** would be a fourth source; `getenv("KENGINE_WIDTH")` fits the same pattern, applied before arguments.

## Testing

`make test` runs `tests/config_test.c` against the real `config.c` and `textfile.c`:

- defaults are 800x450, 60 FPS, speed 240
- known keys are applied (`width`, `speed`)
- out-of-range values are clamped to 3840 and 10
- numbers too big for an `int` clamp to the correct end
- `nan`, `inf` and `1e999` are refused
- bad values and unknown keys change nothing
- a `key = value` file loads, with comments and spaces
- `--key value` pairs apply from an `argv` array
- a stray word, an unknown key or a flag without a value does not hide later pairs
- arguments override file values

The precedence test is the one that proves the ordering, and the clamp test proves validation.

## Common mistakes

- **Reading `argv[0]` as an argument.** It is the program name.
- **Reading past `argc`.** A flag at the end may have no value.
- **Trusting parsed numbers.** Clamp ranges.
- **`atoi` on garbage.** It returns 0 silently; `strtol` with `end` tells you the truth.
- **Applying sources in the wrong order.** Arguments must come last.
- **Forgetting the file may be missing.** Defaults must survive.
- **Hardcoding the window size in `InitWindow`.** It defeats the whole lesson.
- **Storing settings in many globals.** One struct is easier to save, log and reset.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `./config --width 1000 --height 700 --speed 480` opens a larger window and the square is twice as fast.
- A value in `kengine.cfg` changes the game, and the same option on the command line wins.
- `./config --speed nan` keeps the old speed.
- `make test` finishes without an assertion message.

## Exercises

1. Add a `fullscreen` boolean setting and apply it with `ToggleBorderlessWindowed`.
2. Report unknown keys and bad values to the terminal instead of ignoring them.
3. Add environment variables as a fourth source, applied before arguments.
4. Write the settings back to `kengine.cfg` on exit.
5. Add a `--help` flag that prints every key and its range.
6. Support `--width=1200` with an equals sign.
7. Check `errno` after `strtol` and reject overflow instead of clamping it.
8. Add a `background` color setting as three ints and use it in `ClearBackground`.

## Answers

1. Add the field, its default and a table row. Accept only 0 and 1, and apply it after `InitWindow`.
2. `config_set` already returns `false` for both. Print the key to `stderr` when it does.
3. `getenv("KENGINE_WIDTH")` returns `NULL` if the variable is missing. Call it between the file and the arguments, so arguments still win.
4. Build the text with `snprintf` and pass it to `file_write`. Comments in the old file are lost, and values given on the command line would be saved too.
5. Loop over the settings table and print name, minimum and maximum. New settings then appear in the help by themselves.
6. Look for `=` with `strchr`. If it is there, copy the name before it into a small buffer and use the text after it as the value.
7. Set `errno = 0` first, then test for `ERANGE`. Refusing is stricter: the user learns about the typo instead of getting the limit.
8. Use three settings from 0 to 255, or one text such as `40,40,60` read with `sscanf`, checking that it returns 3.

## What you learned

- Settings flow defaults -> file -> command line, later sources winning by order of application.
- `argc`/`argv` arrive from the shell as a NULL-terminated array of strings.
- A data-driven table with `offsetof` replaces repetitive parsing code and makes adding settings one row.
- `strtol`/`strtof` plus the end pointer distinguish real numbers from garbage.
- Parsed input is untrusted: clamp every value to its range.
- `void *` plus a type tag addresses any field of a struct safely.

## Next

[Lesson 0x15 - Game States](chapter-0x15-game-states.md): title, playing,
paused and game over - one state machine driving the whole game.
