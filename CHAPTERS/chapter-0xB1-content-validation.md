# Lesson 0xB1 - Content Validation

> **Before you start:** [Lesson 0xB0 - Content Table](chapter-0xB0-content-table.md)
>
> **Goal:** check a whole content table before the game uses it, and report the first problem with its row number and a clear message.
>
> **Files:** [`lessons/0xB1-content-validation/`](../lessons/0xB1-content-validation/)

Controls: `Esc` quits.

By the end you will be able to explain which mistakes only show when you look at the whole table, and why the check reports a row number and changes nothing.

## What you need

- Lesson `0xB0` (content table) finished
- `clang-format` for the format check

## Two kinds of mistakes

`content_add` looks at one row at a time. It can see that a value is below 0. It cannot see that a second "medkit" is a problem, because one row alone is fine. Some mistakes belong to the table, not to a row.

**Validation** is checking data against rules. Think of a teacher with a class list. Each name alone may be written well, but two pupils with the same number, or an empty list on the first day of school, only show when somebody reads the whole page.

## The rules

| Rule | Message |
| --- | --- |
| the table has at least one row | `empty table` |
| every row has a name | `missing name` |
| no value is below 0 | `negative value` |
| no name appears twice | `duplicate name` |

The middle two repeat what `content_add` checks. That is no waste. A table may one day be filled by other code, or read from a save file. The check does not trust the way the rows got in.

## Only the first problem

The check stops at the first problem and reports it. With the rows medkit, medkit, imp, imp the answer is "row 1, duplicate name", and the second pair is not mentioned. Repair, run again, and the next one appears. This keeps the result small: yes or no, a row number, a message.

## New words

| Word | Meaning |
| --- | --- |
| validation | checking data against rules |
| duplicate | the same name appears twice |
| result | a value describing success or failure |
| scan | check items in order |
| invariant | a rule that must always hold |
| first error | the earliest problem found |
| table | a list of rows |
| report | tell the author what is wrong and where |

## The code

```text
src/
  main.c      <- entry point
  game.h      <- window size and game_run
  content.h   <- A table of named game content
  content.c   <- A table of named game content
  validate.h  <- Header for content validation
  validate.c  <- Content validation
  game.c      <- the demo window
tests/validate_test.c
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
// src/game.c
#include "content.h"
#include "game.h"
#include "raylib.h"
#include "validate.h"

// Title shown at the top of the window.
#define TITLE "Content Validation"
// Key help shown at the bottom.
#define KEYS "Esc quit"

// Number of sample tables.
#define TABLES 4

// The sample tables: one good, three with one mistake each.
static content_table_t tables[TABLES];
// What each table shows.
static const char *const labels[TABLES] = {"good", "same row twice", "value -5",
                                           "no rows"};

/**
 * @brief Build the sample tables; the bad value is written past content_add
 *
 * @param none
 * @return none
 */
static void build_tables(void) {
  for (int i = 0; i < TABLES; ++i)
    content_init(&tables[i]);
  for (int i = 0; i < 3; ++i)
    content_add(&tables[i], "medkit", CONTENT_ITEM, 25);
  content_add(&tables[1], "medkit", CONTENT_ITEM, 25);
  tables[2].entries[0].value = -5;
}

/**
 * @brief Draw the verdict on one table
 *
 * @param i table index
 * @return none
 */
static void draw_table(int i) {
  validate_result_t r = content_validate(&tables[i]);
  int y = 110 + i * 40;
  DrawText(labels[i], 40, y, 20, DARKGRAY);
  DrawText(r.error, 260, y, 20, r.ok ? DARKGREEN : MAROON);
  DrawText(TextFormat("row %d", r.bad_index), 560, y, 20, GRAY);
}

/**
 * @brief Draw every verdict
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < TABLES; ++i)
    draw_table(i);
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
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xB1");
  build_tables();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xB1-content-validation
make run
```

Four tables are checked. `good` is `ok`. The others report `duplicate name` at row 1, `negative value` at row 0 and `empty table` at row -1, which means "no row in particular".

## Line by line

### `validate_result_t`

Three fields travel together: `ok`, `bad_index` and `error`. Returning a struct is the C way to give back more than one answer.

### `fail` and `ok_result`

```c
static validate_result_t fail(int index, const char *error) {
  validate_result_t r;
  r.ok = false;
  r.bad_index = index;
  r.error = error;
  return r;
}
```

```c
static validate_result_t ok_result(void) {
  validate_result_t r;
  r.ok = true;
  r.bad_index = -1;
  r.error = "ok";
  return r;
}
```

Two small makers of results. Without them, every check would have to fill three fields, and sooner or later one would be forgotten.

### `content_validate`

```c
validate_result_t content_validate(const content_table_t *t) {
  if (t->count <= 0)
    return fail(-1, "empty table");
  return scan_entries(t);
}
```

The empty table is checked first, because there is no row to look at. Row -1 means "the table itself".

### `scan_entries`

```c
static validate_result_t scan_entries(const content_table_t *t) {
  for (int i = 0; i < t->count; ++i) {
    validate_result_t r = validate_entry(t, i);
    if (!r.ok)
      return r;
  }
  return ok_result();
}
```

The loop asks for the result of each row and returns the first bad one. If no row was bad, the table is good.

### `validate_entry`

```c
static validate_result_t validate_entry(const content_table_t *t, int i) {
  if (t->entries[i].name[0] == '\0')
    return fail(i, "missing name");
  if (t->entries[i].value < 0)
    return fail(i, "negative value");
  return is_duplicate(t, i) ? fail(i, "duplicate name") : ok_result();
}
```

`name[0] == '\0'` asks whether the first byte is the terminator, in other words whether the text is empty. The backslash and the zero are together *one* character with the value 0. Then the value, then the duplicate.

### `is_duplicate`

```c
static bool is_duplicate(const content_table_t *t, int index) {
  for (int i = 0; i < index; ++i)
    if (strcmp(t->entries[i].name, t->entries[index].name) == 0)
      return true;
  return false;
}
```

Row `index` is compared with all rows *before* it. That is enough: if row 5 has the same name as row 2, this is noticed when row 5 is looked at. Row 5 is then named as the bad one, which is what the author expects, because it was added later.

### The demo

```c
static void build_tables(void) {
  for (int i = 0; i < TABLES; ++i)
    content_init(&tables[i]);
  for (int i = 0; i < 3; ++i)
    content_add(&tables[i], "medkit", CONTENT_ITEM, 25);
  content_add(&tables[1], "medkit", CONTENT_ITEM, 25);
  tables[2].entries[0].value = -5;
}
```

The first loop empties four tables, the second puts a medkit into the first three. The second table then gets another medkit. The last line writes -5 straight into row 0 of the third table. It has to go past `content_add`, which would refuse such a value. The fourth table stays empty.

## Under the hood

- **Comparisons.** With 16 rows, the duplicate check compares 0 + 1 + 2 + ... + 15 = 120 pairs. With 1000 rows it would be 499500, still quick. For very large tables you would sort first or use a hash map.
- **`const content_table_t *`** promises that the check does not change the table. A checker that repairs things silently hides mistakes from the person who could fix them.
- **Messages are fixed texts.** They live as long as the program, so the result can keep a pointer to them safely.
- **Where to call it.** Once after loading. From then on, the rest of the game can rely on the rules.

## Testing

`make test` runs `tests/validate_test.c`:

- a good table is `ok`
- an empty table, a duplicate, a missing name and a negative value give their own message
- the test writes the bad name and the bad value straight into the row, past `content_add`, to prove that the check does not rely on it
- with a duplicate in row 1 *and* a negative value in row 2, row 1 is reported

## Common mistakes

- **Only checking adds.** Bad data can arrive from files.
- **No index.** The error is hard to find.
- **Ignoring duplicates.** Lookup becomes ambiguous.
- **Mutating during validation.** The checker hides bugs.
- **No empty check.** A missing table passes.
- **Vague messages.** Authors cannot fix data.
- **No tests.** Rules drift.
- **Mixing validation and loading.** Modules tangle.

## Checkpoint

1. `make test` ends without an error.
2. `make run` shows one green and three red verdicts, with the rows 1, 0 and -1.
3. In `build_tables`, change the second `"medkit"` to `"armor"`. The second table becomes `ok`. Change it back.
4. Change -5 to 0. The third table becomes `ok`, because 0 is not below 0.

## Exercises

1. Which row is reported for the names a, b, c, b, a?
2. Report all problems, not only the first.
3. Refuse values above 1000.
4. Refuse names with capital letters.
5. Add a rule: the table needs at least one weapon.

## Answers

1. Row 3, the second b. Row 4 is a duplicate too, but the scan has already stopped.
2. Fill an array of results and return their number. In `scan_entries`, store and go on instead of returning.
3. Add `if (t->entries[i].value > 1000) return fail(i, "value too large");`. The function then has nine lines, so move the value checks into their own function.
4. Loop over the letters and test `isupper((unsigned char)c)`.
5. In `content_validate`, after the scan: `content_count_kind(t, CONTENT_WEAPON) == 0` gives `fail(-1, "no weapon")`.

## What you learned

- Some mistakes only show when you look at the whole table.
- A result has three parts: yes or no, where, and what.
- The scan stops at the first problem.
- A checker looks and does not touch.
- Check at the border, then the rest of the game may trust the data.

## Next

[Lesson 0xB2 - Content Loading](chapter-0xB2-content-loading.md): fill the table from a text file.
