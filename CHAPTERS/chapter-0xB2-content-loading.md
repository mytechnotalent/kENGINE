# Lesson 0xB2 - Content Loading

> **Before you start:** [Lesson 0xB1 - Content Validation](chapter-0xB1-content-validation.md)
>
> **Goal:** read content from a text file, so a value can change without compiling the game, and say exactly which line is wrong when one is.
>
> **Files:** [`lessons/0xB2-content-loading/`](../lessons/0xB2-content-loading/)

Controls: `R` reads the file again, `Esc` quits.

By the end you will be able to take a line of text apart into words, turn a word into a number safely, and explain why a loader reports bad lines instead of guessing.

## What you need

- Lesson `0xB1` (content validation) finished
- Lesson `0x12` (files and strings), whose `file_read` is used here
- `clang-format` for the format check

## Out of the code, into a file

Until now, changing a medkit from 25 to 30 meant changing C code and compiling. Now the rows live in `assets/content.txt`, which any text editor can change:

```text
# kind  name  value
item medkit 25
item armor 50
enemy imp 30
enemy brute 90
weapon pistol 12
weapon shotgun 35
```

Save the file, press `R`, and the game has the new numbers.

## The rules of a line

- A line has exactly three words: kind, name, value.
- Words are separated by spaces.
- The value is a whole number, 0 or more.
- An empty line is skipped, and so is a line that begins with `#`, a **comment** for people.
- Everything else is a mistake.

Taking text apart by such rules is called **parsing**.

## Strict, and helpful about it

What should happen to `item medkit 25abc`? A forgiving loader takes the 25 and says nothing. But maybe somebody meant 250 and slipped. A **strict** loader refuses the line and tells you its number, and you fix it in ten seconds.

So the loader counts. For this text:

```text
item medkit 25

itm armor 50
bad
```

the report is: 1 row, 2 bad lines, first bad line 3. The empty line 2 is counted as a line, so the number matches what your editor shows.

## New words

| Word | Meaning |
| --- | --- |
| parse | read text into structured data |
| line | one row of text |
| token | one word or field in a line |
| format | the expected shape of text |
| loader | code that reads data into memory |
| skip | ignore a bad row |
| buffer | local storage for mutable text |
| comment | a line for people that the program skips |
| strict | refuses everything that does not follow the rules |
| report | how many rows were read, how many lines were bad, and which was the first |
| out of range | too large or too small for its type |

## The code

```text
src/
  main.c          <- entry point
  game.h          <- window size and game_run
  content_load.h  <- Read content rows from text and files
  content_load.c  <- Read content rows from text and files
  content.h       <- A table of named game content
  content.c       <- A table of named game content
  textfile.h      <- Header for bounded file and string helpers
  textfile.c      <- Bounded file and string helpers
  game.c          <- the demo window
assets/content.txt
tests/content_load_test.c
```

`textfile.h`, `textfile.c` come unchanged from [Lesson 0x1B](chapter-0x1B-tiled-basics.md), which prints and explains every line, so they are not printed again here. Copy them into `src/`.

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
// src/content_load.h
#ifndef CONTENT_LOAD_H
#define CONTENT_LOAD_H

#include "content.h"
#include <stdbool.h>

// Longest line accepted, terminator included.
#define CONTENT_LINE 128
// Largest content file, terminator included.
#define CONTENT_FILE_MAX 8192

/**
 * @brief What happened while loading
 */
typedef struct {
  int rows;      // Rows added.
  int bad;       // Lines rejected.
  int first_bad; // First rejected line number, 0 when none.
} load_report_t;

/**
 * @brief Load content rows from text and report every rejected line
 *
 * @param t table, rows are appended
 * @param text source text, may be NULL
 * @return counts and the first bad line
 */
load_report_t content_load_report(content_table_t *t, const char *text);

/**
 * @brief Load content rows from text
 *
 * @param t table, rows are appended
 * @param text source text, may be NULL
 * @return number of rows loaded
 */
int content_load_text(content_table_t *t, const char *text);

/**
 * @brief Read a whole text file, refusing one that does not fit
 *
 * @param path file path
 * @param buf destination
 * @param cap buffer capacity
 * @return true when the whole file was read
 */
bool content_read_file(const char *path, char *buf, int cap);

/**
 * @brief Replace a table with the rows of a file
 *
 * @param t table, emptied first
 * @param path file path
 * @param r receives the report
 * @return true when the file was read, has rows and has no bad line
 */
bool content_load_file(content_table_t *t, const char *path, load_report_t *r);

#endif // CONTENT_LOAD_H
```

```c
// src/content_load.c
#include "content_load.h"
#include "textfile.h"
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Turn a word into a kind
 *
 * @param text word from the file
 * @param out receives the kind
 * @return true when the word names a kind
 */
static bool parse_kind(const char *text, content_kind_t *out) {
  for (int i = 0; i < CONTENT_KINDS; ++i)
    if (strcmp(text, content_kind_name((content_kind_t)i)) == 0) {
      *out = (content_kind_t)i;
      return true;
    }
  return false;
}

/**
 * @brief Turn a word into a whole number from 0 to INT_MAX
 *
 * @param text word from the file
 * @param out receives the number
 * @return true when every character was used
 */
static bool parse_value(const char *text, int *out) {
  char *end = NULL;
  errno = 0;
  long v = strtol(text, &end, 10);
  if (end == text || *end != '\0' || errno == ERANGE || v < 0 || v > INT_MAX)
    return false;
  return *out = (int)v, true;
}

/**
 * @brief Check the kind and value words, then store the row
 *
 * @param t table
 * @param kind first word
 * @param name second word
 * @param num third word
 * @return true when a row was added
 */
static bool store_words(content_table_t *t, const char *kind, const char *name,
                        const char *num) {
  int value = 0;
  content_kind_t k = CONTENT_ITEM;
  if (!parse_kind(kind, &k) || !parse_value(num, &value))
    return false;
  return content_add(t, name, k, value);
}

/**
 * @brief Parse one line of exactly three words
 *
 * @param t table
 * @param line one line
 * @return true when a row was added
 */
static bool parse_line(content_table_t *t, const char *line) {
  char kind[CONTENT_TEXT], name[CONTENT_TEXT], num[CONTENT_TEXT], more[2];
  int words = sscanf(line, "%31s %31s %31s %1s", kind, name, num, more);
  return words == 3 && store_words(t, kind, name, num);
}

/**
 * @brief Copy one line and find the next
 *
 * @param p start of the line
 * @param line destination of CONTENT_LINE bytes
 * @return start of the next line, or the final terminator
 */
static const char *copy_line(const char *p, char *line) {
  size_t n = strcspn(p, "\n");
  bool fits = n < CONTENT_LINE;
  snprintf(line, CONTENT_LINE, "%.*s", fits ? (int)n : 1, fits ? p : "?");
  return p[n] == '\n' ? p + n + 1 : p + n;
}

/**
 * @brief Whether a line is blank or a comment
 *
 * @param line one line
 * @return true when there is nothing to load
 */
static bool skip_line(const char *line) {
  char c = line[strspn(line, " \t\r")];
  return c == '\0' || c == '#';
}

/**
 * @brief Remember a rejected line
 *
 * @param r report to update
 * @param number line number from 1
 * @return none
 */
static void note_bad(load_report_t *r, int number) {
  if (r->bad++ == 0)
    r->first_bad = number;
}

/**
 * @brief Parse one line and count the result
 *
 * @param t table
 * @param line one line
 * @param number line number from 1
 * @param r report to update
 * @return none
 */
static void count_line(content_table_t *t, const char *line, int number,
                       load_report_t *r) {
  if (!skip_line(line) && !parse_line(t, line))
    note_bad(r, number);
  else if (!skip_line(line))
    r->rows++;
}

load_report_t content_load_report(content_table_t *t, const char *text) {
  load_report_t r = {0, 0, 0};
  char line[CONTENT_LINE];
  const char *p = text != NULL ? text : "";
  for (int number = 1; *p != '\0'; ++number)
    p = copy_line(p, line), count_line(t, line, number, &r);
  return r;
}

int content_load_text(content_table_t *t, const char *text) {
  return content_load_report(t, text).rows;
}

bool content_read_file(const char *path, char *buf, int cap) {
  int n = file_read(path, buf, cap);
  return n >= 0 && n < cap - 1;
}

bool content_load_file(content_table_t *t, const char *path, load_report_t *r) {
  char text[CONTENT_FILE_MAX];
  content_init(t), *r = (load_report_t){0, 0, 0};
  if (!content_read_file(path, text, sizeof(text)))
    return false;
  *r = content_load_report(t, text);
  return r->bad == 0 && r->rows > 0;
}
```

```c
// src/content.h
#ifndef CONTENT_H
#define CONTENT_H

#include <stdbool.h>

// Maximum entries.
#define CONTENT_MAX 16
// Maximum text length.
#define CONTENT_TEXT 32

/**
 * @brief Content kinds, in the same order as the names in content.c
 */
typedef enum {
  CONTENT_ITEM,   // Pickup item.
  CONTENT_ENEMY,  // Enemy type.
  CONTENT_WEAPON, // Weapon type.
  CONTENT_KINDS,  // Number of kinds.
} content_kind_t;

/**
 * @brief One content entry
 */
typedef struct {
  char name[CONTENT_TEXT]; // Entry name.
  content_kind_t kind;     // Kind.
  int value;               // Main value.
} content_entry_t;

/**
 * @brief A content table
 */
typedef struct {
  content_entry_t entries[CONTENT_MAX]; // Entries.
  int count;                            // Number used.
} content_table_t;

/**
 * @brief Start an empty table
 *
 * @param t table
 * @return none
 */
void content_init(content_table_t *t);

/**
 * @brief Add an entry
 *
 * @param t table
 * @param name name, shorter than CONTENT_TEXT
 * @param kind kind
 * @param value value, zero or more
 * @return true when added
 */
bool content_add(content_table_t *t, const char *name, content_kind_t kind,
                 int value);

/**
 * @brief Find an entry by name
 *
 * @param t table
 * @param name name
 * @return index, or -1 when missing
 */
int content_find(const content_table_t *t, const char *name);

/**
 * @brief Get an entry
 *
 * @param t table
 * @param index index
 * @return pointer, or NULL when out of range
 */
const content_entry_t *content_get(const content_table_t *t, int index);

/**
 * @brief Count entries of a kind
 *
 * @param t table
 * @param kind kind
 * @return count
 */
int content_count_kind(const content_table_t *t, content_kind_t kind);

/**
 * @brief Name for a kind
 *
 * @param kind kind
 * @return name, or "unknown" when out of range
 */
const char *content_kind_name(content_kind_t kind);

#endif // CONTENT_H
```

```c
// src/content.c
#include "content.h"
#include <stdio.h>
#include <string.h>

// Kind names, indexed by content_kind_t.
static const char *const kind_names[CONTENT_KINDS] = {"item", "enemy",
                                                      "weapon"};

void content_init(content_table_t *t) { t->count = 0; }

/**
 * @brief Whether an entry is valid
 *
 * @param t table
 * @param name name
 * @param value value
 * @return true when it can be stored
 */
static bool valid_entry(const content_table_t *t, const char *name, int value) {
  if (name == NULL || name[0] == '\0' || strlen(name) >= CONTENT_TEXT)
    return false;
  return t->count < CONTENT_MAX && value >= 0;
}

/**
 * @brief Write one entry into the next free slot
 *
 * @param t table with room
 * @param name checked name
 * @param kind kind
 * @param value value
 * @return none
 */
static void store_entry(content_table_t *t, const char *name,
                        content_kind_t kind, int value) {
  content_entry_t *e = &t->entries[t->count++];
  snprintf(e->name, CONTENT_TEXT, "%s", name);
  e->kind = kind;
  e->value = value;
}

bool content_add(content_table_t *t, const char *name, content_kind_t kind,
                 int value) {
  if (!valid_entry(t, name, value))
    return false;
  store_entry(t, name, kind, value);
  return true;
}

int content_find(const content_table_t *t, const char *name) {
  if (name == NULL)
    return -1;
  for (int i = 0; i < t->count; ++i)
    if (strcmp(t->entries[i].name, name) == 0)
      return i;
  return -1;
}

const content_entry_t *content_get(const content_table_t *t, int index) {
  if (index < 0 || index >= t->count)
    return NULL;
  return &t->entries[index];
}

int content_count_kind(const content_table_t *t, content_kind_t kind) {
  int n = 0;
  for (int i = 0; i < t->count; ++i)
    if (t->entries[i].kind == kind)
      n++;
  return n;
}

const char *content_kind_name(content_kind_t kind) {
  if ((int)kind < 0 || kind >= CONTENT_KINDS)
    return "unknown";
  return kind_names[kind];
}
```

```c
// src/game.c
#include "content.h"
#include "content_load.h"
#include "game.h"
#include "raylib.h"

// Title shown at the top of the window.
#define TITLE "Content Loading"
// Key help shown at the bottom.
#define KEYS "R read the file again  Esc quit"

// Content file, relative to the lesson folder.
#define CONTENT_PATH "assets/content.txt"

// The table and what the loader reported.
static content_table_t table;
static load_report_t report;
static bool good;

/**
 * @brief Read the content file
 *
 * @param none
 * @return none
 */
static void load(void) {
  good = content_load_file(&table, CONTENT_PATH, &report);
}

/**
 * @brief Read the file again when R is pressed
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_R))
    load();
}

/**
 * @brief Draw one row
 *
 * @param i row index
 * @return none
 */
static void draw_row(int i) {
  const content_entry_t *e = content_get(&table, i);
  int y = 90 + i * 26;
  DrawText(content_kind_name(e->kind), 40, y, 20, MAROON);
  DrawText(e->name, 180, y, 20, DARKGRAY);
  DrawText(TextFormat("%d", e->value), 360, y, 20, DARKGRAY);
}

/**
 * @brief Draw every row
 *
 * @param none
 * @return none
 */
static void draw_rows(void) {
  for (int i = 0; i < table.count; ++i)
    draw_row(i);
}

/**
 * @brief Draw the rows and the loader report
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  draw_rows();
  const char *text = TextFormat("rows %d  bad lines %d  first bad line %d",
                                report.rows, report.bad, report.first_bad);
  DrawText(text, 40, 350, 20, good ? DARKGREEN : MAROON);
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
  DrawText(TITLE, 40, 24, 36, MAROON);
  draw_body();
  DrawText(KEYS, 40, 416, 16, GRAY);
  EndDrawing();
}

/**
 * @brief Run the game loop until the window closes
 *
 * @param none
 * @return none
 */
static void loop(void) {
  SetTargetFPS(60);
  while (!WindowShouldClose()) {
    update();
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xB2");
  load();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xB2-content-loading
make run
```

Six rows appear, and below them `rows 6  bad lines 0  first bad line 0` in green. Leave the window open, change a value in `assets/content.txt`, save, and press `R`.

## Line by line

### `content_load_report`

```c
load_report_t content_load_report(content_table_t *t, const char *text) {
  load_report_t r = {0, 0, 0};
  char line[CONTENT_LINE];
  const char *p = text != NULL ? text : "";
  for (int number = 1; *p != '\0'; ++number)
    p = copy_line(p, line), count_line(t, line, number, &r);
  return r;
}
```

`p` points at the place in the text we have reached. Each round copies one line into `line`, looks at it, and moves `p` to the beginning of the next. The loop ends at the terminator, the `'\0'` byte. The text can be of any length, because only one line at a time is copied. `number` counts lines from 1, as editors do.

A missing text (`NULL`) is treated as an empty one.

### `copy_line`

```c
static const char *copy_line(const char *p, char *line) {
  size_t n = strcspn(p, "\n");
  bool fits = n < CONTENT_LINE;
  snprintf(line, CONTENT_LINE, "%.*s", fits ? (int)n : 1, fits ? p : "?");
  return p[n] == '\n' ? p + n + 1 : p + n;
}
```

`strcspn(p, "\n")` counts the characters before the next line break. For `item medkit 25` that is 14.

`%.*s` prints a text with a maximum length, and the length is given as an extra number. So `snprintf` copies exactly 14 characters and adds the terminator. A line of 128 characters or more cannot be a good row. It is replaced by `?`, which parses as a bad line. Cutting it would be dangerous: the cut could fall inside the number, and 1012 would load as 10.

The return value is the start of the next line: past the line break, or at the terminator when there is none.

### `skip_line`

```c
static bool skip_line(const char *line) {
  char c = line[strspn(line, " \t\r")];
  return c == '\0' || c == '#';
}
```

`strspn` counts spaces, tabs and the `\r` that Windows puts at the end of lines. The character after them decides: end of text means an empty line, `#` means a comment.

### `parse_line`

```c
static bool parse_line(content_table_t *t, const char *line) {
  char kind[CONTENT_TEXT], name[CONTENT_TEXT], num[CONTENT_TEXT], more[2];
  int words = sscanf(line, "%31s %31s %31s %1s", kind, name, num, more);
  return words == 3 && store_words(t, kind, name, num);
}
```

`sscanf` takes words out of a text. `%31s` means "skip spaces, then read a word of at most 31 characters". The arrays have 32 bytes: 31 for the word and 1 for the terminator. Without the 31, a long word would be written past the end of the array.

The fourth part, `%1s`, looks for one more word. `sscanf` returns how many words it found. Exactly 3 is right. 2 means the value is missing, 4 means something extra stands at the end.

A word longer than 31 characters is split: its rest becomes the next word. Then either the count is 4, or the rest ends up as the value and is not a number. Either way the line is refused.

### `parse_value`

```c
static bool parse_value(const char *text, int *out) {
  char *end = NULL;
  errno = 0;
  long v = strtol(text, &end, 10);
  if (end == text || *end != '\0' || errno == ERANGE || v < 0 || v > INT_MAX)
    return false;
  return *out = (int)v, true;
}
```

`strtol` turns text into a number and sets `end` to the place where it stopped.

| Text | Number | `end` points at | Verdict |
| --- | --- | --- | --- |
| `25` | 25 | the terminator | good |
| `25abc` | 25 | `a` | refused: something is left |
| `abc` | 0 | `a`, the beginning | refused: no digits at all |
| `-3` | -3 | the terminator | refused: below 0 |
| `99999999999` | 99999999999 | the terminator | refused: larger than `INT_MAX` |

`INT_MAX` is the largest `int`, 2147483647. For a number too large even for `long`, `strtol` sets `errno` to `ERANGE`, "out of range". `errno` must be 0 before the call, because `strtol` never clears it.

### `parse_kind`

```c
static bool parse_kind(const char *text, content_kind_t *out) {
  for (int i = 0; i < CONTENT_KINDS; ++i)
    if (strcmp(text, content_kind_name((content_kind_t)i)) == 0) {
      *out = (content_kind_t)i;
      return true;
    }
  return false;
}
```

The word is compared with the name of every kind. The names come from `content_kind_name`, not from a second list. A new kind in `content.c` is therefore understood by the loader at once.

### `count_line` and `note_bad`

```c
static void count_line(content_table_t *t, const char *line, int number,
                       load_report_t *r) {
  if (!skip_line(line) && !parse_line(t, line))
    note_bad(r, number);
  else if (!skip_line(line))
    r->rows++;
}
```

```c
static void note_bad(load_report_t *r, int number) {
  if (r->bad++ == 0)
    r->first_bad = number;
}
```

A line that is neither skipped nor good is noted. `r->bad++ == 0` is true only for the first bad line, so `first_bad` keeps that number.

### `content_read_file` and `content_load_file`

```c
bool content_read_file(const char *path, char *buf, int cap) {
  int n = file_read(path, buf, cap);
  return n >= 0 && n < cap - 1;
}
```

If the text fills the buffer to the last place, the file may be longer. A cut-off file is refused. The largest accepted file has 8190 bytes; ours has 112.

```c
bool content_load_file(content_table_t *t, const char *path, load_report_t *r) {
  char text[CONTENT_FILE_MAX];
  content_init(t), *r = (load_report_t){0, 0, 0};
  if (!content_read_file(path, text, sizeof(text)))
    return false;
  *r = content_load_report(t, text);
  return r->bad == 0 && r->rows > 0;
}
```

The table is emptied first. The function returns `true` only when there is at least one row and no bad line. The good rows are in the table either way, so the demo can show them next to the error.

## Under the hood

- **Why not `%d`?** `sscanf("4294967297", "%d", &v)` is undefined in C, because the number does not fit in an `int`. On one machine it gave 1. `strtol` with a check is defined for every input.
- **Why not `strtok`?** It writes into the text it takes apart. The caller's text would be destroyed, so you would need a copy, and a copy of fixed size cuts long texts.
- **`\r\n`.** Windows ends lines with two characters. `sscanf` treats `\r` as a space, and `skip_line` does too, so such files load correctly.
- **Two checks, two jobs.** The loader checks the *form* of each line. The validator from Lesson `0xB1` checks the *table*. A duplicate name is well formed, so the loader lets it through.

## Testing

`make test` runs `tests/content_load_test.c`:

- good lines become rows, bad ones and unknown kinds do not, no text gives 0 rows
- `25abc`, a missing value, a fourth word and 99999999999 are each one bad line
- the report names line 3 as the first bad one
- comments and empty lines are neither rows nor mistakes
- a row after 1000 bytes of comments is still found
- a line of 200 letters is one mistake, and the line after it is read
- the real file has 6 rows with "brute" at index 3, and a missing file returns `false`

## Common mistakes

- **No width limit.** `sscanf` can overflow strings.
- **Tokenizing the original string.** Callers lose their data.
- **Guessing kinds.** Unknown data becomes wrong data.
- **No return count.** Failures are invisible.
- **Ignoring add failures.** The table can fill silently.
- **Complex format too early.** Start with one clear line shape.
- **No tests.** Parser edges break.
- **Mixing parse and gameplay.** Modules tangle.

## Checkpoint

1. `make test` ends without an error.
2. `make run`, change `medkit 25` to `medkit 30` in the file, save, press `R`: the window shows 30. Nothing was compiled.
3. Write `enmy imp 30`. After `R` the report is red and names line 4.
4. Write `imp 30x`. Again line 4. Undo your changes, because a test uses the file.

## Exercises

1. What does the report say for the text `item a 1`, `item b`, `item c 3` on three lines?
2. Show the bad line itself, not only its number.
3. Write the table back to a file in the same format.
4. Allow a comment at the end of a line.
5. Allow a fourth word with the name of a picture.

## Answers

1. 2 rows, 1 bad line, first bad line 2.
2. Keep a copy of the line in the report: `char text[CONTENT_LINE];` filled in `note_bad`.
3. For every row, print kind, name and value with `snprintf` into a buffer, then use `file_write` from `textfile.c`. Loading the result must give the same table, which makes a good test.
4. Before parsing, find `#` with `strchr` and replace it with `'\0'` in the copied line.
5. Accept 3 or 4 words, make `more` 32 bytes long and read it with `%31s`, then add a fifth `%1s` to catch leftovers.

## What you learned

- Content in a file changes without a compiler.
- A line is copied, taken apart, checked and only then stored.
- `%31s` protects an array of 32 bytes.
- `strtol` with its end pointer finds leftovers, letters and numbers out of range.
- Refuse and report with a line number. Never guess, never cut.
- The loader and the table share one list of kind names.

## Next

[Lesson 0xB3 - Hot Reload](chapter-0xB3-hot-reload.md): notice by itself that the file has changed.
