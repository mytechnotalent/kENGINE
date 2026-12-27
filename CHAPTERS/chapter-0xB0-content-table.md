# Lesson 0xB0 - Content Table

> **Before you start:** [Lesson 0xAF - Sound and Metadata Milestone](chapter-0xAF-sound-metadata-milestone.md)
>
> **Goal:** describe game content as rows in a table. Adding an enemy then means adding a row, not writing new code.
>
> **Files:** [`lessons/0xB0-content-table/`](../lessons/0xB0-content-table/)

Controls: `Esc` quits.

By the end you will be able to explain what data-driven means, find a row by its name, and say why the table refuses some rows at the door.

## What you need

- Lesson `0xAF` (sound and metadata milestone) finished
- `clang-format` for the format check

## The school list

A teacher does not write a new program for every new pupil. There is a list: name, class, number. A new pupil is a new line. The rules for the list stay the same.

Game content works the same way. This is the list of this lesson:

| Kind | Name | Value |
| --- | --- | --- |
| item | medkit | 25 |
| enemy | imp | 30 |
| weapon | pistol | 12 |
| enemy | brute | 90 |

The meaning of the value depends on the kind: how much a medkit heals, how many hit points an imp has, how much damage a pistol does. Code that is steered by such rows is called **data-driven**.

## In memory

One row is a `content_entry_t`: 32 bytes for the name, the kind and the value. The table is an array of 16 rows and a count. After the four rows above, `count` is 4, and rows 4 to 15 are unused space.

In this lesson the rows are still written in C, in `build_table`. That is on purpose: first the table, then its rules (Lesson `0xB1`), then a text file that fills it (Lesson `0xB2`).

## New words

| Word | Meaning |
| --- | --- |
| content | game data like items and enemies |
| data-driven | behavior controlled by data |
| table | a list of rows |
| entry | one row in a table |
| kind | the category of an entry |
| lookup | find a row by name |
| validation | reject bad data |
| row | one line of a table, here one piece of content |
| enum | a C type whose values are a short list of named numbers |

## The code

```text
src/
  main.c     <- entry point
  game.h     <- window size and game_run
  content.h  <- A table of named game content
  content.c  <- A table of named game content
  game.c     <- the demo window
tests/content_test.c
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
// src/game.c
#include "content.h"
#include "game.h"
#include "raylib.h"

// Title shown at the top of the window.
#define TITLE "Content Table"
// Key help shown at the bottom.
#define KEYS "Esc quit"

// The content table.
static content_table_t table;

/**
 * @brief Add the rows; from Lesson 0xB2 on they come from a file
 *
 * @param none
 * @return none
 */
static void build_table(void) {
  content_init(&table);
  content_add(&table, "medkit", CONTENT_ITEM, 25);
  content_add(&table, "imp", CONTENT_ENEMY, 30);
  content_add(&table, "pistol", CONTENT_WEAPON, 12);
  content_add(&table, "brute", CONTENT_ENEMY, 90);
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
 * @brief Draw every row and the enemy count
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < table.count; ++i)
    draw_row(i);
  int enemies = content_count_kind(&table, CONTENT_ENEMY);
  DrawText(TextFormat("enemies: %d", enemies), 40, 320, 20, DARKGRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xB0");
  build_table();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xB0-content-table
make run
```

The window lists four rows with kind, name and value, and says `enemies: 2`.

## Line by line

### `content_kind_t`

The kinds are an `enum`: `CONTENT_ITEM` is 0, `CONTENT_ENEMY` is 1, `CONTENT_WEAPON` is 2. The last name, `CONTENT_KINDS`, is not a kind. Because counting starts at 0, it is 3, exactly the number of kinds. Put a new kind before it and the number is right again by itself.

### `content_add`

```c
bool content_add(content_table_t *t, const char *name, content_kind_t kind,
                 int value) {
  if (!valid_entry(t, name, value))
    return false;
  store_entry(t, name, kind, value);
  return true;
}
```

Check first, then store. The caller learns from the return value whether the row is in the table.

### `valid_entry`

```c
static bool valid_entry(const content_table_t *t, const char *name, int value) {
  if (name == NULL || name[0] == '\0' || strlen(name) >= CONTENT_TEXT)
    return false;
  return t->count < CONTENT_MAX && value >= 0;
}
```

Four reasons to refuse a row: no name, a name that is too long, a full table, a value below 0. `strlen(name) >= CONTENT_TEXT` refuses 32 letters, because the field has 32 bytes and one of them is needed for the terminator, the `'\0'` byte at the end of every text in C.

Why not cut a long name to fit? Then "giant-spider-of-the-northern-cave" and "giant-spider-of-the-northern-caves" would become the same name, and looking one up could give you the other.

### `store_entry`

```c
static void store_entry(content_table_t *t, const char *name,
                        content_kind_t kind, int value) {
  content_entry_t *e = &t->entries[t->count++];
  snprintf(e->name, CONTENT_TEXT, "%s", name);
  e->kind = kind;
  e->value = value;
}
```

`&t->entries[t->count++]` takes the address of the first free row and then raises the count. With 4 rows in use, it fills row 4 and the count becomes 5.

### `content_find` and `content_get`

```c
int content_find(const content_table_t *t, const char *name) {
  if (name == NULL)
    return -1;
  for (int i = 0; i < t->count; ++i)
    if (strcmp(t->entries[i].name, name) == 0)
      return i;
  return -1;
}
```

The search compares names one after another and gives the row number, or -1 for "not here". -1 can never be a real row number.

```c
const content_entry_t *content_get(const content_table_t *t, int index) {
  if (index < 0 || index >= t->count)
    return NULL;
  return &t->entries[index];
}
```

This is the safe way to a row. A number outside the table gives `NULL`, a pointer to nothing, so `content_get(t, content_find(t, "ghost"))` is `NULL` and not a random piece of memory.

### `content_count_kind`

```c
int content_count_kind(const content_table_t *t, content_kind_t kind) {
  int n = 0;
  for (int i = 0; i < t->count; ++i)
    if (t->entries[i].kind == kind)
      n++;
  return n;
}
```

It walks over the used rows and counts the matching ones.

### `content_kind_name`

```c
const char *content_kind_name(content_kind_t kind) {
  if ((int)kind < 0 || kind >= CONTENT_KINDS)
    return "unknown";
  return kind_names[kind];
}
```

The names stand in one small array, in the same order as the enum. The check in front refuses numbers outside the list.

## Under the hood

- **Size.** A row has 32 bytes for the name, 4 for the kind and 4 for the value: 40 bytes. The whole table is 16 x 40 + 4 = 644 bytes, less than half a page of text.
- **Fixed size or growing?** A fixed array cannot run out of memory halfway, and can be copied with one `=`. The price is a limit, and the table tells you when it is reached.
- **Searching 16 names** takes far less than a millionth of a second on a modern computer. For thousands of rows you would use the hash map from Lesson `0x11`.
- **One value per row** is little. Real games have many columns: speed, sprite, sound. The idea stays the same.

## Testing

`make test` runs `tests/content_test.c`:

- a new table is empty and row 0 is `NULL`
- a row can be added, found and read
- a missing name, an empty name and a value of -1 are refused
- a name of 31 letters fits, one of 32 is refused
- the 17th row is refused
- two enemies among three rows are counted as 2
- every kind has a name, and a number outside the list is "unknown"

## Common mistakes

- **Hard-coded content.** Every change needs code.
- **Magic indices.** Reordering breaks references.
- **No validation.** Bad rows leak in.
- **Unbounded names.** Copies overflow.
- **No kind.** Queries become messy.
- **Null returns ignored.** Bad access crashes.
- **No tests.** Table bugs spread.
- **Mixing table and gameplay.** Modules tangle.

## Checkpoint

1. `make test` ends without an error.
2. `make run` shows `enemies: 2`.
3. Add `content_add(&table, "spider", CONTENT_ENEMY, 15);` to `build_table`. The window shows a fifth row and `enemies: 3`.
4. Change 15 to -15. The row is refused and the count is 2 again. Remove the line.

## Exercises

1. What is `table.count` after adding three good rows and one with an empty name?
2. Write `content_remove(t, index)` that keeps the order of the others.
3. Show the sum of all enemy hit points.
4. Add a kind `CONTENT_KEY` with the name "key".
5. Sort the table by name.

## Answers

1. 3. The refused row changes nothing.
2. For every row after `index`, copy it one place forward: `t->entries[i - 1] = t->entries[i];`. Then lower the count by 1. Refuse an index outside the table.
3. Loop over the rows and add `e->value` where `e->kind == CONTENT_ENEMY`: 30 + 90 = 120.
4. Put it before `CONTENT_KINDS` and add `"key"` at the end of `kind_names`. Nothing else changes.
5. `qsort(t->entries, (size_t)t->count, sizeof(t->entries[0]), by_name)`, where `by_name` compares two names with `strcmp`.

## What you learned

- Content is a table, and a new enemy is a new row.
- The kind says what the value means.
- Rows are found by name, not by number.
- Bad rows are refused at the door, and long names are never cut.
- `CONTENT_KINDS` at the end of the enum counts the kinds by itself.

## Next

[Lesson 0xB1 - Content Validation](chapter-0xB1-content-validation.md): check the table as a whole, for example for two rows with the same name.
