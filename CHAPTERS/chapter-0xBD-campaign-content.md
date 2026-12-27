# Lesson 0xBD - Campaign Content

> **Before you start:** [Lesson 0xBC - Content Tooling Review](chapter-0xBC-content-tooling-review.md)
>
> **Goal:** build the campaign, the levels in the order of play, from the level rows of the content file.
>
> **Files:** [`lessons/0xBD-campaign-content/`](../lessons/0xBD-campaign-content/)

Controls: `R` reads the file again, `Esc` quits.

By the end you will be able to explain why the order of lines can be content too, copy matching rows from one table into a list, and say when a campaign can be played.

## What you need

- Lesson `0xBC` (content tooling review) finished
- `clang-format` for the format check

## A playlist

A shelf of records has no order of play. A **playlist** has: first this song, then that one. A **campaign** is the playlist of a game: first the dungeon, then the ruins, then the boss.

Where should the order come from? A list in C would work, but then moving a level means compiling, and the names stand in two places: in the code and in `assets/content.txt`. Two places can disagree. So the campaign is built from the file:

```text
level dungeon 3
level ruins 4
level boss 2
```

The first `level` line is the first level, the second is the second. Move a line up in your editor, and the campaign has another order. The other rows, medkits and pistols, may stand between them and are skipped.

## What a campaign knows

Only names, in order. Not the map, not the rooms. Everything else can be looked up *by* the name. A small thing with one job is easy to keep right.

## New words

| Word | Meaning |
| --- | --- |
| campaign | an ordered set of levels |
| level name | the identifier for a level |
| order | the sequence of play |
| list | a collection in sequence |
| bounded | has a maximum size |
| valid | has at least one level |
| flow | how the game moves forward |
| playlist | a list with an order of play |
| filter | keep only the rows that match |

## The code

```text
src/
  main.c            <- entry point
  game.h            <- window size and game_run
  campaign_build.h  <- Build a campaign from content rows
  campaign_build.c  <- Build a campaign from content rows
  campaign.h        <- Header for campaign content
  campaign.c        <- Campaign content
  content_load.h    <- Read content rows from text and files
  content_load.c    <- Read content rows from text and files
  content.h         <- A table of named game content
  content.c         <- A table of named game content
  textfile.h        <- Header for bounded file and string helpers
  textfile.c        <- Bounded file and string helpers
  game.c            <- the demo window
assets/content.txt
tests/campaign_test.c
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
// src/campaign_build.h
#ifndef CAMPAIGN_BUILD_H
#define CAMPAIGN_BUILD_H

#include "campaign.h"
#include "content.h"

/**
 * @brief Fill a campaign with the level rows of a table, in table order
 *
 * @param c campaign, started again
 * @param t table
 * @return number of levels added
 */
int campaign_from_table(campaign_t *c, const content_table_t *t);

#endif // CAMPAIGN_BUILD_H
```

```c
// src/campaign_build.c
#include "campaign_build.h"

int campaign_from_table(campaign_t *c, const content_table_t *t) {
  campaign_init(c);
  for (int i = 0; i < t->count; ++i)
    if (t->entries[i].kind == CONTENT_LEVEL)
      campaign_add(c, t->entries[i].name);
  return c->count;
}
```

```c
// src/campaign.h
#ifndef CAMPAIGN_H
#define CAMPAIGN_H

#include <stdbool.h>

// Maximum levels.
#define CAMPAIGN_MAX 16
// Maximum name length.
#define CAMPAIGN_NAME 32

/**
 * @brief A campaign level entry
 */
typedef struct {
  char name[CAMPAIGN_NAME]; // Level name.
} campaign_level_t;

/**
 * @brief A campaign
 */
typedef struct {
  campaign_level_t levels[CAMPAIGN_MAX]; // Levels in order.
  int count;                             // Number of levels.
} campaign_t;

/**
 * @brief Start an empty campaign
 *
 * @param c campaign
 * @return none
 */
void campaign_init(campaign_t *c);

/**
 * @brief Add a level name
 *
 * @param c campaign
 * @param name level name
 * @return true when added
 */
bool campaign_add(campaign_t *c, const char *name);

/**
 * @brief Get a level name
 *
 * @param c campaign
 * @param index index
 * @return name, or NULL
 */
const char *campaign_get(const campaign_t *c, int index);

/**
 * @brief Whether campaign is valid
 *
 * @param c campaign
 * @return true when valid
 */
bool campaign_valid(const campaign_t *c);

#endif // CAMPAIGN_H
```

```c
// src/campaign.c
#include "campaign.h"
#include <stdio.h>
#include <string.h>

void campaign_init(campaign_t *c) { c->count = 0; }

bool campaign_add(campaign_t *c, const char *name) {
  if (name == NULL || name[0] == '\0' || c->count >= CAMPAIGN_MAX)
    return false;
  snprintf(c->levels[c->count].name, CAMPAIGN_NAME, "%s", name);
  c->count++;
  return true;
}

const char *campaign_get(const campaign_t *c, int index) {
  if (index < 0 || index >= c->count)
    return NULL;
  return c->levels[index].name;
}

bool campaign_valid(const campaign_t *c) { return c->count > 0; }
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
  CONTENT_LEVEL,  // Level definition.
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
static const char *const kind_names[CONTENT_KINDS] = {"item", "enemy", "weapon",
                                                      "level"};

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
#include "campaign.h"
#include "campaign_build.h"
#include "content.h"
#include "content_load.h"
#include "game.h"
#include "raylib.h"

// Title shown at the top of the window.
#define TITLE "Campaign Content"
// Key help shown at the bottom.
#define KEYS "R read the file again  Esc quit"

// Content file, relative to the lesson folder.
#define CONTENT_PATH "assets/content.txt"

// The campaign.
static campaign_t camp;

/**
 * @brief Build the campaign from the level rows of the content file
 *
 * @param none
 * @return none
 */
static void load(void) {
  content_table_t table;
  load_report_t report;
  content_load_file(&table, CONTENT_PATH, &report);
  campaign_from_table(&camp, &table);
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
 * @brief Draw one level with its place in the order
 *
 * @param i level index
 * @return none
 */
static void draw_level(int i) {
  const char *text = TextFormat("%d. %s", i + 1, campaign_get(&camp, i));
  DrawText(text, 40, 90 + i * 24, 20, DARKGRAY);
}

/**
 * @brief Draw the levels in play order and the verdict
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  bool ok = campaign_valid(&camp);
  const char *verdict = ok ? "ready to play" : "not a campaign yet";
  for (int i = 0; i < camp.count; ++i)
    draw_level(i);
  DrawText(verdict, 400, 90, 20, ok ? DARKGREEN : MAROON);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xBD");
  load();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xBD-campaign-content
make run
```

The window lists `1. dungeon`, `2. ruins`, `3. boss` and says `ready to play`. Swap two level lines in the file and press `R`: the order changes.

## Line by line

### `campaign_t`

An array of 16 names with 32 bytes each, and a count. The names are copies, so the content table may be emptied afterwards.

### `campaign_from_table`

```c
int campaign_from_table(campaign_t *c, const content_table_t *t) {
  campaign_init(c);
  for (int i = 0; i < t->count; ++i)
    if (t->entries[i].kind == CONTENT_LEVEL)
      campaign_add(c, t->entries[i].name);
  return c->count;
}
```

Start empty, walk over the table from top to bottom, and take only rows of the kind `CONTENT_LEVEL`. For the nine rows of our file, the first six are skipped and the last three added. The return value is the number of levels.

Because the walk goes from top to bottom, the order of the lines *is* the order of play. No sorting, no numbers in the file.

### `campaign_add`

```c
bool campaign_add(campaign_t *c, const char *name) {
  if (name == NULL || name[0] == '\0' || c->count >= CAMPAIGN_MAX)
    return false;
  snprintf(c->levels[c->count].name, CAMPAIGN_NAME, "%s", name);
  c->count++;
  return true;
}
```

A missing or empty name is refused, and so is level 17. `snprintf` never writes more than `CAMPAIGN_NAME` bytes. Names from the table always fit, because `content_add` refuses names that are too long and both fields have 32 bytes.

### `campaign_get`

```c
const char *campaign_get(const campaign_t *c, int index) {
  if (index < 0 || index >= c->count)
    return NULL;
  return c->levels[index].name;
}
```

Outside the list there is no level, and the answer is `NULL`. A game that asks for the level after the last one learns this way that the campaign is over.

### `campaign_valid`

```c
bool campaign_valid(const campaign_t *c) { return c->count > 0; }
```

A campaign without levels has nowhere to start.

### `load` in the demo

```c
static void load(void) {
  content_table_t table;
  load_report_t report;
  content_load_file(&table, CONTENT_PATH, &report);
  campaign_from_table(&camp, &table);
}
```

`content_load_file` empties the table first. If the file is missing, the table stays empty, the campaign gets no levels, and the window says `not a campaign yet`.

## Under the hood

- **Sizes that match.** The table holds 16 rows and the campaign 16 names, so every level row has a place. If you raise one limit, raise the other.
- **Order in a file** is easy to see and to change. The other way, a number per level, tends to end with two levels number 4.
- **Branches.** Some games let the player choose the next level. Then every level names its possible successors, and the list becomes a map of roads.
- **Saving progress.** A save file should store the *name* of the level, not its number. After a level was inserted, the numbers mean something else.

## Testing

`make test` runs `tests/campaign_test.c`:

- a new campaign is empty and not valid
- a name can be added and read back, missing and empty names are refused
- the real file gives 3 levels, and the last one is "boss"
- a table without level rows gives an empty campaign that is not valid

## Common mistakes

- **Hard-coded order.** Changes need code edits.
- **No bounds.** Names overflow.
- **Empty campaign.** Game has nowhere to go.
- **Index errors.** Bad access crashes.
- **No tests.** Order bugs hide.
- **Mixing names and paths.** Keep them separate.
- **No validation.** Broken campaigns load.
- **Magic numbers.** Use a max constant.

## Checkpoint

1. `make test` ends without an error.
2. Move the line `level boss 2` above `level dungeon 3` and press `R`. The boss comes first.
3. Put `#` in front of all three level lines: `not a campaign yet` in red.
4. Undo your changes and run `make test` once more.

## Exercises

1. The file has the lines `level a 1`, `item b 1`, `level c 1`. What is level 2 of the campaign?
2. Write `campaign_next(c, name)` that gives the name of the following level.
3. Show the number of rooms next to each name.
4. Refuse a campaign with the same level twice.
5. Let the player choose between two campaigns in two files.

## Answers

1. `c`. The item is skipped.
2. Find the index of `name` in a loop and return `campaign_get(c, i + 1)`. After the last level this is `NULL` by itself.
3. Keep the table, look the name up with `content_find` and draw the value.
4. `content_validate` already refuses two rows with the same name. Call it before building the campaign.
5. Load the chosen file with `content_load_file` and call `campaign_from_table` again.

## What you learned

- A campaign is an ordered list of level names.
- The order of lines in the file is the order of play.
- One source for the names means nothing can disagree.
- Asking past the end gives `NULL`, which means "finished".
- Save names, not numbers.

## Next

[Lesson 0xBE - Level List](chapter-0xBE-level-list.md): let the player move through the levels with the arrow keys.
