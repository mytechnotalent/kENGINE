# Lesson 0xB8 - Add a Weapon

> **Before you start:** [Lesson 0xB7 - Content Milestone](chapter-0xB7-content-milestone.md)
>
> **Goal:** add a weapon by writing one line in a text file, and fire it at a target.
>
> **Files:** [`lessons/0xB8-add-a-weapon/`](../lessons/0xB8-add-a-weapon/)

Controls: hold `Space` to fire, `Tab` next weapon, `R` reads the file again, `Esc` quits.

By the end you will be able to turn a general table row into a typed weapon, explain why the whole table is checked first, and add a third weapon without touching C.

## What you need

- Lesson `0xB7` (content milestone) finished
- Lesson `0x81` (weapon base): its weapon state machine is used here
- `clang-format` for the format check

## From a row to a weapon

A table row is general: kind, name, value. The code that fires a gun should not have to think about rows. It wants a weapon with a `damage`. So one small step in between turns the row

```text
weapon pistol 12
```

into a `weapon_def_t` with `name = "pistol"` and `damage = 12`. This is a **definition**: it describes the weapon and never changes during play. The weapon *in hand*, with its ammunition and timers, is the `weapon_t` from Lesson `0x81`. One describes the model, the other is the piece you are holding.

## Damage in numbers

The target has 100 hit points:

| Weapon | Damage | Shots to finish it |
| --- | --- | --- |
| pistol | 12 | 100 / 12 = 8.3, so 9 |
| shotgun | 35 | 100 / 35 = 2.9, so 3 |

Change the 12 to 25, press `R`, and four shots are enough. No compiler involved.

## Check first, then convert

If the table has any problem, no weapon at all is built. Imagine two rows called "pistol", one with 12 and one with 90. Which one did the author mean? The game cannot know, and picking one would hide the mistake.

## New words

| Word | Meaning |
| --- | --- |
| weapon def | a typed weapon definition |
| content row | one entry in the table |
| convert | turn generic data into a typed value |
| typed view | a struct with named fields |
| workflow | the steps to add content |
| validation | checking data before use |
| pipeline | load, validate, convert |
| definition | a description that does not change during play |
| instance | one thing in play, made after a definition |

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
  validate.h      <- Header for content validation
  validate.c      <- Content validation
  weapon_def.h    <- Turn content rows into weapon definitions
  weapon_def.c    <- Turn content rows into weapon definitions
  weapon.h        <- Header for the weapon state machine
  weapon.c        <- The weapon state machine
  game.c          <- the demo window
assets/content.txt
tests/weapon_def_test.c
```

`textfile.h`, `textfile.c` come unchanged from [Lesson 0x1B](chapter-0x1B-tiled-basics.md), which prints and explains every line, so they are not printed again here. Copy them into `src/`.

`weapon.h` and `weapon.c` come unchanged from [Lesson 0x81](chapter-0x81-weapon-base.md), the weapon state machine. Copy them into `src/`.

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
// src/weapon_def.h
#ifndef WEAPON_DEF_H
#define WEAPON_DEF_H

#include "content.h"
#include <stdbool.h>

/**
 * @brief A weapon definition
 */
typedef struct {
  char name[CONTENT_TEXT]; // Weapon name.
  int damage;              // Damage per shot.
} weapon_def_t;

/**
 * @brief Build one weapon from a content row
 *
 * @param e row, may be NULL
 * @param out receives the weapon
 * @return true for a weapon row with a value above zero
 */
bool weapon_from_entry(const content_entry_t *e, weapon_def_t *out);

/**
 * @brief Build every weapon of a table, only when the whole table is valid
 *
 * @param t table
 * @param out receives the weapons
 * @param max capacity of out
 * @return number built, 0 when validation fails
 */
int weapon_defs_from(const content_table_t *t, weapon_def_t *out, int max);

#endif // WEAPON_DEF_H
```

```c
// src/weapon_def.c
#include "weapon_def.h"
#include "validate.h"
#include <stdio.h>

bool weapon_from_entry(const content_entry_t *e, weapon_def_t *out) {
  if (e == NULL || out == NULL || e->kind != CONTENT_WEAPON || e->value <= 0)
    return false;
  snprintf(out->name, CONTENT_TEXT, "%s", e->name);
  out->damage = e->value;
  return true;
}

int weapon_defs_from(const content_table_t *t, weapon_def_t *out, int max) {
  int n = 0;
  int rows = content_validate(t).ok ? t->count : 0;
  for (int i = 0; i < rows && n < max; ++i)
    if (weapon_from_entry(content_get(t, i), &out[n]))
      n++;
  return n;
}
```

```c
// src/game.c
#include "content.h"
#include "content_load.h"
#include "game.h"
#include "raylib.h"
#include "validate.h"
#include "weapon.h"
#include "weapon_def.h"

// Title shown at the top of the window.
#define TITLE "Add a Weapon"
// Key help shown at the bottom.
#define KEYS                                                                   \
  "Hold Space to fire  Tab next weapon  R read the file again  Esc quit"

// Content file, relative to the lesson folder.
#define CONTENT_PATH "assets/content.txt"
// Health of a fresh target.
#define TARGET_HP 100

// Weapons from the file, the one in hand and the target.
static weapon_def_t defs[CONTENT_MAX];
static int count;
static int held;
static weapon_t gun;
static int target;
static const char *status;

/**
 * @brief Take a weapon in hand with a full magazine
 *
 * @param index weapon index
 * @return none
 */
static void take(int index) {
  held = count > 0 ? index % count : 0;
  weapon_init(&gun, 6, 0.3f, 1.0f);
}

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
 * @brief Take the weapons from the content file
 *
 * @param none
 * @return none
 */
static void load(void) {
  content_table_t table;
  bool good = read_table(&table);
  count = good ? weapon_defs_from(&table, defs, CONTENT_MAX) : 0;
  target = TARGET_HP;
  take(0);
}

/**
 * @brief Fire at the target; a dead target is replaced
 *
 * @param none
 * @return none
 */
static void shoot(void) {
  if (count == 0 || !weapon_fire(&gun))
    return;
  target -= defs[held].damage;
  if (target <= 0)
    target = TARGET_HP;
}

/**
 * @brief Fire while Space is held, reload an empty magazine and run the timers
 *
 * @param none
 * @return none
 */
static void advance_gun(void) {
  if (IsKeyDown(KEY_SPACE))
    shoot();
  if (weapon_ammo(&gun) == 0)
    weapon_reload(&gun);
  weapon_update(&gun, GetFrameTime());
}

/**
 * @brief Read the keys and advance the weapon
 *
 * @param none
 * @return none
 */
static void update(void) {
  int key = GetKeyPressed();
  if (key == KEY_R)
    load();
  if (key == KEY_TAB)
    take(held + 1);
  advance_gun();
}

/**
 * @brief Draw one weapon, marked when it is in hand
 *
 * @param i weapon index
 * @return none
 */
static void draw_weapon(int i) {
  Color color = i == held ? MAROON : DARKGRAY;
  DrawText(TextFormat("%s  damage %d", defs[i].name, defs[i].damage), 40,
           90 + i * 30, 20, color);
}

/**
 * @brief Draw the target as a health bar
 *
 * @param none
 * @return none
 */
static void draw_target(void) {
  DrawRectangle(440, 100, 200, 24, LIGHTGRAY);
  DrawRectangle(440, 100, target * 200 / TARGET_HP, 24, MAROON);
  DrawText(TextFormat("target %d of %d", target, TARGET_HP), 440, 132, 20,
           DARKGRAY);
}

/**
 * @brief Draw the weapons, the target and the file status
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < count; ++i)
    draw_weapon(i);
  draw_target();
  DrawText(TextFormat("ammo %d of %d", weapon_ammo(&gun), gun.mag), 440, 170,
           20, DARKGRAY);
  DrawText(status, 40, 360, 20, count > 0 ? DARKGREEN : MAROON);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xB8");
  load();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xB8-add-a-weapon
make run
```

Both weapons are listed, the one in hand in red. Hold `Space`: the bar of the target shrinks in steps of 12. Press `Tab` for the shotgun and the steps are 35. After six shots the weapon reloads by itself for one second.

## Line by line

### `weapon_from_entry`

```c
bool weapon_from_entry(const content_entry_t *e, weapon_def_t *out) {
  if (e == NULL || out == NULL || e->kind != CONTENT_WEAPON || e->value <= 0)
    return false;
  snprintf(out->name, CONTENT_TEXT, "%s", e->name);
  out->damage = e->value;
  return true;
}
```

Four questions guard the door: is there a row, is there a place for the answer, is it a weapon, and is the damage above 0? A medkit is not a weapon, even if it has a value. `content_add` allows the value 0, because for some kinds it may make sense. For a weapon it does not, so the rule stands here.

### `weapon_defs_from`

```c
int weapon_defs_from(const content_table_t *t, weapon_def_t *out, int max) {
  int n = 0;
  int rows = content_validate(t).ok ? t->count : 0;
  for (int i = 0; i < rows && n < max; ++i)
    if (weapon_from_entry(content_get(t, i), &out[n]))
      n++;
  return n;
}
```

`rows` is the number of rows to look at. If the validator says no, it is 0 and the loop never runs. `n < max` protects the array of the caller. `n` moves on only when a row really was a weapon, so the results lie next to each other without holes: rows 4 and 5 of the table become weapons 0 and 1.

### `read_table` and `load` in the demo

```c
static bool read_table(content_table_t *table) {
  load_report_t report;
  bool good = content_load_file(table, CONTENT_PATH, &report);
  status = good ? content_validate(table).error : "bad or missing file";
  return good;
}
```

The loader checks each line, the validator the table. `status` keeps the message for the screen.

```c
static void load(void) {
  content_table_t table;
  bool good = read_table(&table);
  count = good ? weapon_defs_from(&table, defs, CONTENT_MAX) : 0;
  target = TARGET_HP;
  take(0);
}
```

If anything is wrong, `count` is 0, and the status is drawn in red.

### `shoot`

```c
static void shoot(void) {
  if (count == 0 || !weapon_fire(&gun))
    return;
  target -= defs[held].damage;
  if (target <= 0)
    target = TARGET_HP;
}
```

`weapon_fire` from Lesson `0x81` answers whether a shot really happened. It says no while the weapon is between two shots, empty or reloading. Only a real shot does damage, and the amount comes from the file.

### `take`

```c
static void take(int index) {
  held = count > 0 ? index % count : 0;
  weapon_init(&gun, 6, 0.3f, 1.0f);
}
```

`index % count` goes back to 0 after the last weapon. With no weapons at all, a division by 0 would follow, so that case is checked first. Every weapon here has 6 rounds, 0.3 seconds between shots and 1 second to reload.

## Under the hood

- **Why a second struct?** `e->value` could mean anything. `def.damage` can only mean damage. The compiler finds `def.damge`, but nobody would find a wrong meaning of `value`.
- **One value is not much.** The fire rate and the magazine size are still fixed in C. Exercise 5 moves one of them to the file.
- **Reloading resets the weapon.** `load` calls `take(0)`, so an index that no longer exists is never used.

## Testing

`make test` runs `tests/weapon_def_test.c`:

- a weapon row becomes a weapon with name and damage
- an item row and a damage of 0 are refused
- the real file gives 2 weapons with 12 and 35 damage, in file order
- a table with a duplicate name gives no weapons
- an array with room for one weapon receives one

## Common mistakes

- **Hard-coding weapons.** Content cannot change.
- **Skipping validation.** Bad rows leak in.
- **No kind check.** Items become weapons.
- **No value check.** Zero damage slips through.
- **Using raw table everywhere.** Typed defs are clearer.
- **No tests.** Converters drift.
- **Mixing parse and gameplay.** Modules tangle.
- **No error path.** Bad content crashes.

## Checkpoint

1. `make test` ends without an error.
2. Add the line `weapon rifle 50` to `assets/content.txt` while the demo runs and press `R`. A third weapon appears. Two hits finish the target.
3. Change it to `weapon pistol 50`. After `R` the weapons are gone and the status is `duplicate name` in red.
4. Remove the line. A test counts the weapons.

## Exercises

1. How many shots does a weapon with 40 damage need for 100 hit points?
2. Show the number of hits on the target.
3. Play `shot.ogg` with every shot.
4. Select weapons with the number keys.
5. Add a fourth column for the magazine size.

## Answers

1. 100 / 40 = 2.5, so 3.
2. Raise a counter in `shoot` after `weapon_fire` said yes.
3. Use the bank of Lesson `0xAD`, and call `bank_play` in the same place.
4. Loop from 0 to `count` and call `take(i)` when `KEY_ONE + i` is pressed.
5. The line has four words then. Add a field to `content_entry_t`, let `parse_line` accept 3 or 4 words, copy the number in `weapon_from_entry`, and use it in `take`.

## What you learned

- A new weapon is one line in a file.
- A definition describes, an instance is played with.
- The typed struct gives the value its meaning.
- The whole table must be good before anything is built from it.
- The damage on screen comes straight from the file.

## Next

[Lesson 0xB9 - Add an Enemy](chapter-0xB9-add-an-enemy.md): the same path, and this time things that can be hurt.
