# Lesson 0xB3 - Hot Reload

> **Before you start:** [Lesson 0xB2 - Content Loading](chapter-0xB2-content-loading.md)
>
> **Goal:** reload content while the game runs. When the file changes, the new version is read, checked, and used only if all of it is good.
>
> **Files:** [`lessons/0xB3-hot-reload/`](../lessons/0xB3-hot-reload/)

Controls: edit and save `assets/content.txt` while the window is open, `R` forces a reload, `Esc` quits.

By the end you will be able to explain how a program notices that a file has changed, why new content is built beside the old one, and why a bad version is tried only once.

## What you need

- Lesson `0xB2` (content loading) finished
- Lesson `0x39`, which reloaded a file for the first time, is a good refresher
- `clang-format` for the format check

## Changing a wheel while driving

Balancing a game means trying numbers: is the imp too strong with 30? What about 25? If each try costs a restart, you try five values. If a saved file shows up in the running game, you try fifty. That is **hot reload**.

The danger: you save the file in the middle of typing, with half a line in it. The game must not fall apart. So we never repair the wheel on the car. We build a complete new one beside it, check it, and swap only when it is good. Until then the car drives on the old one.

## Three steps

1. **Notice.** The operating system stores for every file when it was last changed, and how long it is. From both numbers we make one, the **version**. If it differs from the last one we saw, there is something new.
2. **Try.** Read the text into a *second* table. Every line must be good, and the table must pass the validator from Lesson `0xB1`.
3. **Swap.** Only then copy the second table over the first.

## Four numbers to remember

| Field | Meaning |
| --- | --- |
| `version` | the version in use |
| `seen` | the last version tried, good or bad |
| `bad_line` | the line that failed |
| `error` | why |

If `version` and `seen` differ, the file on disk is newer but broken, and the game is still using the older one.

## New words

| Word | Meaning |
| --- | --- |
| hot reload | replace content while running |
| version | a number that marks a source change |
| swap | replace old data with new data |
| commit | keep the new result |
| rollback | keep the old result after failure |
| stale | old data that should be replaced |
| safe swap | only replace when the new data is valid |
| time stamp | the moment a file was last changed, as a number |
| poll | ask again and again whether something has changed |

## The code

```text
src/
  main.c          <- entry point
  game.h          <- window size and game_run
  content_load.h  <- Read content rows from text and files
  content_load.c  <- Read content rows from text and files
  content.h       <- A table of named game content
  content.c       <- A table of named game content
  reload.h        <- Swap in new content only when it is good
  reload.c        <- Swap in new content only when it is good
  textfile.h      <- Header for bounded file and string helpers
  textfile.c      <- Bounded file and string helpers
  validate.h      <- Header for content validation
  validate.c      <- Content validation
  game.c          <- the demo window
assets/content.txt
tests/reload_test.c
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
// src/reload.h
#ifndef RELOAD_H
#define RELOAD_H

#include "content.h"
#include <stdbool.h>

/**
 * @brief Hot reload state
 */
typedef struct {
  unsigned version;  // Version now in use, 0 before the first load.
  unsigned seen;     // Last version tried, good or bad.
  int loaded;        // Rows in use.
  int reloads;       // Successful loads.
  int bad_line;      // Line that failed, 0 when none.
  const char *error; // Result of the last try.
} reload_state_t;

/**
 * @brief Start reload state
 *
 * @param r state
 * @return none
 */
void reload_init(reload_state_t *r);

/**
 * @brief Mix a file's time and size into one version number
 *
 * @param mod_time modification time in seconds
 * @param size size in bytes
 * @return version, never 0
 */
unsigned reload_stamp(long mod_time, long size);

/**
 * @brief Load content if the version changed, keeping the old table on any
 * error
 *
 * @param r state
 * @param t table to replace
 * @param text new source text
 * @param version version of the text, not 0
 * @return true when the table was replaced
 */
bool reload_apply(reload_state_t *r, content_table_t *t, const char *text,
                  unsigned version);

#endif // RELOAD_H
```

```c
// src/reload.c
#include "reload.h"
#include "content_load.h"
#include "validate.h"

void reload_init(reload_state_t *r) {
  *r = (reload_state_t){0, 0, 0, 0, 0, "nothing loaded"};
}

unsigned reload_stamp(long mod_time, long size) {
  unsigned v = (unsigned)mod_time * 31u + (unsigned)size;
  return v != 0 ? v : 1;
}

/**
 * @brief Parse and validate new text into a spare table
 *
 * @param r state, receives the error
 * @param next spare empty table
 * @param text new source text
 * @return true when every line and the whole table are good
 */
static bool check_next(reload_state_t *r, content_table_t *next,
                       const char *text) {
  load_report_t rep = content_load_report(next, text);
  validate_result_t v = content_validate(next);
  r->bad_line = rep.first_bad;
  r->error = rep.bad > 0 ? "bad line" : v.error;
  return rep.bad == 0 && v.ok;
}

/**
 * @brief Replace the table in use
 *
 * @param r state
 * @param t table to replace
 * @param next checked table
 * @param version version of the new content
 * @return none
 */
static void commit(reload_state_t *r, content_table_t *t,
                   const content_table_t *next, unsigned version) {
  *t = *next;
  r->version = version;
  r->loaded = next->count;
  r->reloads++;
}

/**
 * @brief Try one new version and swap it in when it is good
 *
 * @param r state
 * @param t table to replace
 * @param text new source text
 * @param version version of the text
 * @return true when the table was replaced
 */
static bool try_version(reload_state_t *r, content_table_t *t, const char *text,
                        unsigned version) {
  content_table_t next = {.count = 0};
  bool good = check_next(r, &next, text);
  if (good)
    commit(r, t, &next, version);
  return good;
}

bool reload_apply(reload_state_t *r, content_table_t *t, const char *text,
                  unsigned version) {
  if (version == r->seen)
    return false;
  r->seen = version;
  return try_version(r, t, text, version);
}
```

```c
// src/validate.h
#ifndef VALIDATE_H
#define VALIDATE_H

#include "content.h"
#include <stdbool.h>

/**
 * @brief Validation result
 */
typedef struct {
  bool ok;           // Overall result.
  int bad_index;     // First bad index, or -1.
  const char *error; // Error message.
} validate_result_t;

/**
 * @brief Validate a content table
 *
 * @param t table
 * @return result
 */
validate_result_t content_validate(const content_table_t *t);

#endif // VALIDATE_H
```

```c
// src/validate.c
#include "validate.h"
#include <string.h>

/**
 * @brief Make a failure result
 *
 * @param index bad index
 * @param error message
 * @return result
 */
static validate_result_t fail(int index, const char *error) {
  validate_result_t r;
  r.ok = false;
  r.bad_index = index;
  r.error = error;
  return r;
}

/**
 * @brief Make an ok result
 *
 * @param none
 * @return result
 */
static validate_result_t ok_result(void) {
  validate_result_t r;
  r.ok = true;
  r.bad_index = -1;
  r.error = "ok";
  return r;
}

/**
 * @brief Check for duplicate name
 *
 * @param t table
 * @param index index
 * @return true when duplicate
 */
static bool is_duplicate(const content_table_t *t, int index) {
  for (int i = 0; i < index; ++i)
    if (strcmp(t->entries[i].name, t->entries[index].name) == 0)
      return true;
  return false;
}

/**
 * @brief Validate one entry
 *
 * @param t table
 * @param i index
 * @return result
 */
static validate_result_t validate_entry(const content_table_t *t, int i) {
  if (t->entries[i].name[0] == '\0')
    return fail(i, "missing name");
  if (t->entries[i].value < 0)
    return fail(i, "negative value");
  return is_duplicate(t, i) ? fail(i, "duplicate name") : ok_result();
}

/**
 * @brief Scan all entries
 *
 * @param t table
 * @return result
 */
static validate_result_t scan_entries(const content_table_t *t) {
  for (int i = 0; i < t->count; ++i) {
    validate_result_t r = validate_entry(t, i);
    if (!r.ok)
      return r;
  }
  return ok_result();
}

validate_result_t content_validate(const content_table_t *t) {
  if (t->count <= 0)
    return fail(-1, "empty table");
  return scan_entries(t);
}
```

```c
// src/game.c
#include "content.h"
#include "content_load.h"
#include "game.h"
#include "raylib.h"
#include "reload.h"

// Title shown at the top of the window.
#define TITLE "Hot Reload"
// Key help shown at the bottom.
#define KEYS "Edit assets/content.txt and save  R force a reload  Esc quit"

// Content file, relative to the lesson folder.
#define CONTENT_PATH "assets/content.txt"

// The table in use and its reload state.
static content_table_t table;
static reload_state_t state;

/**
 * @brief Version of the content file as it is now
 *
 * @param none
 * @return version, or 0 when there is no file
 */
static unsigned file_version(void) {
  if (!FileExists(CONTENT_PATH))
    return 0;
  return reload_stamp(GetFileModTime(CONTENT_PATH),
                      GetFileLength(CONTENT_PATH));
}

/**
 * @brief Read the file and offer it as a new version
 *
 * @param version version of the file
 * @return none
 */
static void reload(unsigned version) {
  char text[CONTENT_FILE_MAX];
  if (content_read_file(CONTENT_PATH, text, sizeof(text)))
    reload_apply(&state, &table, text, version);
}

/**
 * @brief Load the file for the first time
 *
 * @param none
 * @return none
 */
static void setup(void) {
  content_init(&table);
  reload_init(&state);
  reload(file_version());
}

/**
 * @brief Reload when the file changed or R is pressed
 *
 * @param none
 * @return none
 */
static void update(void) {
  unsigned version = file_version();
  if (IsKeyPressed(KEY_R))
    state.seen = 0;
  if (version != 0 && version != state.seen)
    reload(version);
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
 * @brief Draw the rows and the reload state
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  bool good = state.version == state.seen;
  draw_rows();
  DrawText(TextFormat("rows %d  reloads %d", state.loaded, state.reloads), 40,
           340, 20, DARKGRAY);
  DrawText(TextFormat("last try: %s, bad line %d", state.error, state.bad_line),
           40, 370, 20, good ? DARKGREEN : MAROON);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xB3");
  setup();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xB3-hot-reload
make run
```

The window shows six rows and `rows 6  reloads 1`. Change a number in the file and save: the row changes at once and `reloads` becomes 2. Now misspell `enemy` and save: the rows stay, and the last line turns red with the line number.

## Line by line

### `file_version`

```c
static unsigned file_version(void) {
  if (!FileExists(CONTENT_PATH))
    return 0;
  return reload_stamp(GetFileModTime(CONTENT_PATH),
                      GetFileLength(CONTENT_PATH));
}
```

raylib's `GetFileModTime` gives the time of the last change in seconds since 1970, and `GetFileLength` the size in bytes. 0 is reserved for "there is no file".

### `reload_stamp`

```c
unsigned reload_stamp(long mod_time, long size) {
  unsigned v = (unsigned)mod_time * 31u + (unsigned)size;
  return v != 0 ? v : 1;
}
```

Why not use the time alone? It counts whole seconds. Save twice within one second and the time is the same. The size usually differs, so it is mixed in. Multiplying by 31 keeps the two apart: time 1000 and size 50 give 31050, while time 1001 and size 49 give 31080. Unsigned numbers that grow too large start over from 0, which C allows, and the last line makes sure the answer is never 0.

### `update`

```c
static void update(void) {
  unsigned version = file_version();
  if (IsKeyPressed(KEY_R))
    state.seen = 0;
  if (version != 0 && version != state.seen)
    reload(version);
}
```

This runs 60 times per second. Asking for a time stamp is cheap, and most of the time nothing has changed. `R` sets `seen` to 0, which forgets the last try, and so forces a new one.

### `reload_apply`

```c
bool reload_apply(reload_state_t *r, content_table_t *t, const char *text,
                  unsigned version) {
  if (version == r->seen)
    return false;
  r->seen = version;
  return try_version(r, t, text, version);
}
```

A version that was already tried is refused at once. This also covers *bad* versions. Without it, a broken file would be read and refused 60 times per second until you repair it.

### `try_version`

```c
static bool try_version(reload_state_t *r, content_table_t *t, const char *text,
                        unsigned version) {
  content_table_t next = {.count = 0};
  bool good = check_next(r, &next, text);
  if (good)
    commit(r, t, &next, version);
  return good;
}
```

`next` is the second table, a local variable. The live table `t` is not touched until `good` is known.

### `check_next`

```c
static bool check_next(reload_state_t *r, content_table_t *next,
                       const char *text) {
  load_report_t rep = content_load_report(next, text);
  validate_result_t v = content_validate(next);
  r->bad_line = rep.first_bad;
  r->error = rep.bad > 0 ? "bad line" : v.error;
  return rep.bad == 0 && v.ok;
}
```

Two judges: the loader counts bad lines, the validator looks for duplicates and empty tables. Both must agree. The message of the loader wins, because a missing line can cause a second, misleading complaint.

### `commit`

```c
static void commit(reload_state_t *r, content_table_t *t,
                   const content_table_t *next, unsigned version) {
  *t = *next;
  r->version = version;
  r->loaded = next->count;
  r->reloads++;
}
```

`*t = *next` copies the whole table, 644 bytes, in one go. No other code of the game can run in between, so nobody ever sees half a table.

## Under the hood

- **Editors save in different ways.** Some write a new file and rename it over the old one. The time stamp changes in both cases.
- **Half a file.** If the game reads while the editor is still writing, the text may be cut off. It is then refused or incomplete, and the finished file has another size or time and is tried again.
- **Same second, same length.** Changing 25 to 30 twice within one second gives the same stamp. This is rare when a person types, and `R` helps.
- **Pointers into the table.** After a swap, row 3 may be another row. Code that keeps a pointer to a row would now read something else. Look rows up by name after a reload.

## Testing

`make test` runs `tests/reload_test.c`. The tests pass text and a version number, no real clock:

- the first version loads, the same version again does nothing
- a new version replaces the table
- a text with one good and one misspelled line keeps the old table and names line 2
- a text with a duplicate name keeps the old table
- a bad version is remembered in `seen` and refused the second time, a repaired one is accepted
- another time or another size gives another stamp, and a stamp is never 0

## Common mistakes

- **Parsing into the live table.** A failure corrupts state.
- **No version check.** Reload work runs every frame.
- **Swapping on failure.** Good content is lost.
- **No count/status.** Reloads are invisible.
- **Watching files in tests.** Logic becomes hard to test.
- **No fallback.** Bad data stops the game.
- **Mixing watcher and parser.** Modules tangle.
- **No tests.** Reload regressions hide.

## Checkpoint

1. `make test` ends without an error.
2. With the window open, change `imp 30` to `imp 35` and save. The row changes without a key press.
3. Add a second line `item medkit 99` and save. The last line says `duplicate name` and the rows stay.
4. Remove it and save. The line turns green again.

## Exercises

1. The file is broken. What are `version` and `seen`, and which rows are shown?
2. Show "reloaded" for two seconds after a successful swap.
3. Check the file only twice per second.
4. Watch two files at once.
5. Keep the last three good tables and go back with a key.

## Answers

1. `seen` is the stamp of the broken file, `version` still the stamp of the last good one. The rows of the last good one are shown.
2. When `reload_apply` returns `true`, store `GetTime()`, and draw the text while less than 2 seconds have passed.
3. Add up `GetFrameTime()` and look at the file only when the sum passes 0.5, then subtract 0.5.
4. Each file needs its own `reload_state_t` and its own table.
5. Before the swap, copy the current table into a small array of three, in turn.

## What you learned

- Time stamp and size together tell whether a file has changed.
- New content is built beside the old one and swapped only when all of it is good.
- One bad line is enough to refuse a version.
- A bad version is tried once and then waited for.
- The game never runs without content that worked.

## Next

[Lesson 0xB4 - Content Packaging](chapter-0xB4-content-packaging.md): put several files into one package.
