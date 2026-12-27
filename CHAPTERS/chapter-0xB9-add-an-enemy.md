# Lesson 0xB9 - Add an Enemy

> **Before you start:** [Lesson 0xB8 - Add a Weapon](chapter-0xB8-add-a-weapon.md)
>
> **Goal:** add an enemy by writing one line in a text file, and put it on the field with the hit points from that line.
>
> **Files:** [`lessons/0xB9-add-an-enemy/`](../lessons/0xB9-add-an-enemy/)

Controls: `1` to `9` spawn an enemy, `Space` hits everyone for 10, `R` reads the file again, `Esc` quits.

By the end you will be able to tell a definition from a living enemy, remove dead enemies from an array without leaving holes, and reuse the pattern of the last lesson.

## What you need

- Lesson `0xB8` (add a weapon) finished
- `clang-format` for the format check

## The cookie cutter

A cookie cutter is not a cookie. One cutter makes many cookies, and biting one changes neither the cutter nor the other cookies.

The line `enemy imp 30` is the cutter. It becomes an `enemy_def_t`: name "imp", 30 hit points. Pressing `1` makes a cookie: an `enemy_t` on the field, with 30 hit points *of its own*. Press `1` three times and there are three imps. If they are hurt, the definition still says 30, and the next imp starts fresh.

## The pattern again

The path is the one from Lesson `0xB8`: load, validate, convert. Only the last step differs, because the value of an enemy means **hit points**. When you see the same pattern twice, writing the third one is quick.

## New words

| Word | Meaning |
| --- | --- |
| enemy def | a typed enemy definition |
| hit points | health value |
| convert | turn generic data into a typed value |
| workflow | the steps to add content |
| validation | checking data before use |
| pipeline | load, validate, convert |
| reuse | apply the same pattern again |
| spawn | put a new enemy into the game |
| field | the enemies that are in play now |
| compact | close the holes in an array |

## The code

```text
src/
  main.c          <- entry point
  game.h          <- window size and game_run
  content_load.h  <- Read content rows from text and files
  content_load.c  <- Read content rows from text and files
  content.h       <- A table of named game content
  content.c       <- A table of named game content
  enemy_def.h     <- Turn content rows into enemy definitions
  enemy_def.c     <- Turn content rows into enemy definitions
  textfile.h      <- Header for bounded file and string helpers
  textfile.c      <- Bounded file and string helpers
  validate.h      <- Header for content validation
  validate.c      <- Content validation
  game.c          <- the demo window
assets/content.txt
tests/enemy_def_test.c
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
// src/enemy_def.h
#ifndef ENEMY_DEF_H
#define ENEMY_DEF_H

#include "content.h"
#include <stdbool.h>

/**
 * @brief An enemy definition
 */
typedef struct {
  char name[CONTENT_TEXT]; // Enemy name.
  int hp;                  // Hit points.
} enemy_def_t;

/**
 * @brief Build one enemy from a content row
 *
 * @param e row, may be NULL
 * @param out receives the enemy
 * @return true for an enemy row with a value above zero
 */
bool enemy_from_entry(const content_entry_t *e, enemy_def_t *out);

/**
 * @brief Build every enemy of a table, only when the whole table is valid
 *
 * @param t table
 * @param out receives the enemies
 * @param max capacity of out
 * @return number built, 0 when validation fails
 */
int enemy_defs_from(const content_table_t *t, enemy_def_t *out, int max);

#endif // ENEMY_DEF_H
```

```c
// src/enemy_def.c
#include "enemy_def.h"
#include "validate.h"
#include <stdio.h>

bool enemy_from_entry(const content_entry_t *e, enemy_def_t *out) {
  if (e == NULL || out == NULL || e->kind != CONTENT_ENEMY || e->value <= 0)
    return false;
  snprintf(out->name, CONTENT_TEXT, "%s", e->name);
  out->hp = e->value;
  return true;
}

int enemy_defs_from(const content_table_t *t, enemy_def_t *out, int max) {
  int n = 0;
  int rows = content_validate(t).ok ? t->count : 0;
  for (int i = 0; i < rows && n < max; ++i)
    if (enemy_from_entry(content_get(t, i), &out[n]))
      n++;
  return n;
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
#include "enemy_def.h"
#include "game.h"
#include "raylib.h"
#include "validate.h"

// Title shown at the top of the window.
#define TITLE "Add an Enemy"
// Key help shown at the bottom.
#define KEYS                                                                   \
  "1-9 spawn  Space hit everyone for 10  R read the file again  Esc quit"

// Content file, relative to the lesson folder.
#define CONTENT_PATH "assets/content.txt"
// Most enemies on the field.
#define FIELD_MAX 12

/**
 * @brief One spawned enemy
 */
typedef struct {
  int def; // Index of its definition.
  int hp;  // Hit points left.
} enemy_t;

// Definitions from the file and the enemies on the field.
static enemy_def_t defs[CONTENT_MAX];
static int count;
static enemy_t field[FIELD_MAX];
static int alive;
static const char *status;

/**
 * @brief Read the content file into a table
 *
 * @param table receives the rows
 * @return true when the file is good
 */
static bool read_table(content_table_t *table) {
  load_report_t report;
  bool good = content_load_file(table, CONTENT_PATH, &report);
  status = good ? content_validate(table).error : "bad or missing file";
  return good;
}

/**
 * @brief Take the enemies from the content file and clear the field
 *
 * @param none
 * @return none
 */
static void load(void) {
  content_table_t table;
  bool good = read_table(&table);
  count = good ? enemy_defs_from(&table, defs, CONTENT_MAX) : 0;
  alive = 0;
}

/**
 * @brief Put one enemy on the field with the hit points from the file
 *
 * @param def definition index; any other number is ignored
 * @return none
 */
static void spawn(int def) {
  if (def >= 0 && def < count && alive < FIELD_MAX)
    field[alive++] = (enemy_t){def, defs[def].hp};
}

/**
 * @brief Hurt everyone and drop the dead
 *
 * @param damage hit points to remove
 * @return none
 */
static void hit_all(int damage) {
  int kept = 0;
  for (int i = 0; i < alive; ++i)
    if (field[i].hp > damage)
      field[kept++] = (enemy_t){field[i].def, field[i].hp - damage};
  alive = kept;
}

/**
 * @brief Read the keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_SPACE))
    hit_all(10);
  if (IsKeyPressed(KEY_R))
    load();
  spawn(GetKeyPressed() - KEY_ONE);
}

/**
 * @brief Draw one spawned enemy with its health bar
 *
 * @param i field index
 * @return none
 */
static void draw_enemy(int i) {
  const enemy_def_t *d = &defs[field[i].def];
  int x = 40 + i % 6 * 110, y = 190 + i / 6 * 90;
  DrawRectangle(x, y, 90, 40, Fade(MAROON, 0.4f));
  DrawRectangle(x, y + 44, field[i].hp * 90 / d->hp, 6, DARKGREEN);
  DrawText(TextFormat("%s %d", d->name, field[i].hp), x + 4, y + 12, 16,
           DARKGRAY);
}

/**
 * @brief Draw the definitions, the field and the file status
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < count; ++i)
    DrawText(TextFormat("%d  %s  hp %d", i + 1, defs[i].name, defs[i].hp), 40,
             80 + i * 26, 20, DARKGRAY);
  for (int i = 0; i < alive; ++i)
    draw_enemy(i);
  DrawText(status, 40, 384, 20, count > 0 ? DARKGREEN : MAROON);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xB9");
  load();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xB9-add-an-enemy
make run
```

Press `1` twice and `2` once: two imps with 30 and one brute with 90. Press `Space`: 20, 20, 80. After the third press both imps are gone and the brute has 60.

## Line by line

### `enemy_from_entry` and `enemy_defs_from`

```c
bool enemy_from_entry(const content_entry_t *e, enemy_def_t *out) {
  if (e == NULL || out == NULL || e->kind != CONTENT_ENEMY || e->value <= 0)
    return false;
  snprintf(out->name, CONTENT_TEXT, "%s", e->name);
  out->hp = e->value;
  return true;
}
```

```c
int enemy_defs_from(const content_table_t *t, enemy_def_t *out, int max) {
  int n = 0;
  int rows = content_validate(t).ok ? t->count : 0;
  for (int i = 0; i < rows && n < max; ++i)
    if (enemy_from_entry(content_get(t, i), &out[n]))
      n++;
  return n;
}
```

Compare them with `weapon_from_entry` and `weapon_defs_from`. The kind and the name of the field are different, nothing else. An enemy with 0 hit points would be dead before it moved, so 0 is refused.

### `spawn`

```c
static void spawn(int def) {
  if (def >= 0 && def < count && alive < FIELD_MAX)
    field[alive++] = (enemy_t){def, defs[def].hp};
}
```

`(enemy_t){def, defs[def].hp}` builds a new enemy: which definition it follows, and its own copy of the hit points. The key gives a number that may be anything, so it is checked against both ends of the list. The field holds 12 enemies, and a full field ignores the request.

### `hit_all`

```c
static void hit_all(int damage) {
  int kept = 0;
  for (int i = 0; i < alive; ++i)
    if (field[i].hp > damage)
      field[kept++] = (enemy_t){field[i].def, field[i].hp - damage};
  alive = kept;
}
```

This loop does two jobs. It lowers the hit points, and it closes the holes left by the dead. `kept` is the next free place for a survivor. An example with 10 damage:

| `i` | hp before | survives? | written to |
| --- | --- | --- | --- |
| 0 | 10 | no | - |
| 1 | 90 | yes, 80 | place 0 |
| 2 | 30 | yes, 20 | place 1 |

Afterwards `alive` is 2. `kept` can never be larger than `i`, so no enemy is overwritten before it was looked at.

### `draw_enemy`

```c
static void draw_enemy(int i) {
  const enemy_def_t *d = &defs[field[i].def];
  int x = 40 + i % 6 * 110, y = 190 + i / 6 * 90;
  DrawRectangle(x, y, 90, 40, Fade(MAROON, 0.4f));
  DrawRectangle(x, y + 44, field[i].hp * 90 / d->hp, 6, DARKGREEN);
  DrawText(TextFormat("%s %d", d->name, field[i].hp), x + 4, y + 12, 16,
           DARKGRAY);
}
```

`i % 6` is the column and `i / 6` the row, so 12 enemies form two rows of six. The green bar is `hp * 90 / d->hp` pixels wide. An imp with 20 of 30 has a bar of 60 pixels.

### `load`

```c
static void load(void) {
  content_table_t table;
  bool good = read_table(&table);
  count = good ? enemy_defs_from(&table, defs, CONTENT_MAX) : 0;
  alive = 0;
}
```

The field is emptied, because every living enemy remembers the *number* of its definition. After a reload that number may belong to another enemy, or to none.

## Under the hood

- **Index or pointer?** An enemy stores the number of its definition, 4 bytes, easy to save to a file. A pointer would become wrong as soon as the definitions move.
- **Order.** Closing the holes keeps the order of the survivors. Swapping the last enemy into the hole would be faster and would change the order.
- **Arenas and pools** from Block 1 solve the same problem for hundreds of objects.

## Testing

`make test` runs `tests/enemy_def_test.c`:

- an enemy row becomes an enemy with name and hit points
- an item row and 0 hit points are refused
- the real file gives 2 enemies with 30 and 90 hit points, in file order
- a table with a duplicate name gives no enemies
- an array with room for one enemy receives one

## Common mistakes

- **Hard-coding enemies.** Content cannot change.
- **Skipping kind check.** Wrong rows convert.
- **Zero HP.** Broken enemies slip in.
- **No validation.** Bad data leaks in.
- **No typed def.** Raw rows spread everywhere.
- **No tests.** Converters drift.
- **Mixing parse and gameplay.** Modules tangle.
- **No error path.** Bad content crashes.

## Checkpoint

1. `make test` ends without an error.
2. Press `2`, then `Space` nine times. The brute disappears with the ninth press.
3. Add `enemy ghoul 45`, press `R` and then `3`. A ghoul with 45 hit points stands on the field.
4. Change it to `enemy ghoul 0` and press `R`. The line is well formed, but no ghoul is built. Remove it.

## Exercises

1. Three imps and a brute are hit four times for 10. Who is left, with how many hit points?
2. Hit only the enemy under the mouse.
3. Use the weapons of the last lesson instead of a fixed 10.
4. Give each definition a colour.
5. Keep the field during a reload when all names still exist.

## Answers

1. The imps are gone after the third hit. The brute has 90 - 40 = 50.
2. Build the rectangle of each enemy as `draw_enemy` does and test it with `CheckCollisionPointRec`.
3. Copy `weapon_def.c` and pass `weapons[held].damage` to `hit_all`.
4. A small table from name to colour in the game, or a new column in the file as in exercise 5 of Lesson `0xB8`.
5. Before the reload, store the name of each living enemy. Afterwards, look the name up in the new definitions and store the new number.

## What you learned

- A new enemy is one line in a file.
- The definition is shared, the hit points belong to each enemy.
- Removing from an array in one pass keeps the survivors together.
- After a reload, old numbers must not be used.
- The same pattern serves weapons, enemies and, next, levels.

## Next

[Lesson 0xBA - Add a Level](chapter-0xBA-add-a-level.md): a new kind of row, and a map file that must match it.
