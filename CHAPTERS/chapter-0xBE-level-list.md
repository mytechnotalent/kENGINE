# Lesson 0xBE - Level List

> **Before you start:** [Lesson 0xBD - Campaign Content](chapter-0xBD-campaign-content.md)
>
> **Goal:** move a selection up and down through the campaign, with the last level leading back to the first.
>
> **Files:** [`lessons/0xBE-level-list/`](../lessons/0xBE-level-list/)

Controls: `Up` and `Down` select, `Esc` quits.

By the end you will be able to explain how the remainder makes a list go round, why going up needs another rule than going down, and what an empty list must do.

## What you need

- Lesson `0xBD` (campaign content) finished
- `clang-format` for the format check

## A clock with three hours

After 12 on a clock comes 1. The hand does not fall off the edge. A menu feels good when it does the same: press `Down` on the last entry and you are on the first. This is called **wrapping around**.

With three levels, numbered 0, 1 and 2:

| Selected | `Down` | `Up` |
| --- | --- | --- |
| 0 dungeon | 1 | 2 |
| 1 ruins | 2 | 0 |
| 2 boss | 0 | 1 |

## State and picture

The selection is one number. It lives in `levellist_t`, not in the drawing code. The window only asks "which one is selected?" and draws that one in red. A test can press `Down` three times without any window, and that is how a mistake at the edge is found.

The levels come from `assets/content.txt`, by way of the campaign of the last lesson.

## New words

| Word | Meaning |
| --- | --- |
| selection | the current chosen item |
| index | position in a list |
| wrap | move past the end back to start |
| navigate | move through items |
| menu | a list the player can choose from |
| state | data that remembers selection |
| campaign | ordered level names |
| remainder | what is left after dividing: 3 divided by 3 leaves 0 |
| cursor | the mark that shows the selected entry |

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
  levellist.h       <- Header for level list navigation
  levellist.c       <- Level list navigation
  textfile.h        <- Header for bounded file and string helpers
  textfile.c        <- Bounded file and string helpers
  game.c            <- the demo window
assets/content.txt
tests/levellist_test.c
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
// src/levellist.h
#ifndef LEVELLIST_H
#define LEVELLIST_H

#include "campaign.h"
#include <stdbool.h>

/**
 * @brief Level list state
 */
typedef struct {
  const campaign_t *camp; // Campaign.
  int selected;           // Selected index.
} levellist_t;

/**
 * @brief Start a level list
 *
 * @param l list
 * @param c campaign
 * @return none
 */
void levellist_init(levellist_t *l, const campaign_t *c);

/**
 * @brief Move selection down
 *
 * @param l list
 * @return none
 */
void levellist_next(levellist_t *l);

/**
 * @brief Move selection up
 *
 * @param l list
 * @return none
 */
void levellist_prev(levellist_t *l);

/**
 * @brief Selected name
 *
 * @param l list
 * @return name, or NULL
 */
const char *levellist_selected(const levellist_t *l);

/**
 * @brief Selected index
 *
 * @param l list
 * @return index
 */
int levellist_index(const levellist_t *l);

#endif // LEVELLIST_H
```

```c
// src/levellist.c
#include "levellist.h"
#include <stddef.h>

void levellist_init(levellist_t *l, const campaign_t *c) {
  l->camp = c;
  l->selected = 0;
}

void levellist_next(levellist_t *l) {
  if (l->camp == NULL || l->camp->count <= 0)
    return;
  l->selected = (l->selected + 1) % l->camp->count;
}

void levellist_prev(levellist_t *l) {
  if (l->camp == NULL || l->camp->count <= 0)
    return;
  l->selected--;
  if (l->selected < 0)
    l->selected = l->camp->count - 1;
}

const char *levellist_selected(const levellist_t *l) {
  if (l->camp == NULL)
    return NULL;
  return campaign_get(l->camp, l->selected);
}

int levellist_index(const levellist_t *l) { return l->selected; }
```

```c
// src/game.c
#include "campaign.h"
#include "campaign_build.h"
#include "content.h"
#include "content_load.h"
#include "game.h"
#include "levellist.h"
#include "raylib.h"
#include <stddef.h>

// Title shown at the top of the window.
#define TITLE "Level List"
// Key help shown at the bottom.
#define KEYS "Up/Down select  Esc quit"

// Content file, relative to the lesson folder.
#define CONTENT_PATH "assets/content.txt"

// The campaign and the cursor on it.
static campaign_t camp;
static levellist_t list;

/**
 * @brief Build the campaign from the content file and put the cursor on the
 * first level
 *
 * @param none
 * @return none
 */
static void load(void) {
  content_table_t table;
  load_report_t report;
  content_load_file(&table, CONTENT_PATH, &report);
  campaign_from_table(&camp, &table);
  levellist_init(&list, &camp);
}

/**
 * @brief Read the arrow keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_DOWN))
    levellist_next(&list);
  if (IsKeyPressed(KEY_UP))
    levellist_prev(&list);
}

/**
 * @brief Draw one level, marked when it is selected
 *
 * @param i level index
 * @return none
 */
static void draw_level(int i) {
  bool here = i == levellist_index(&list);
  DrawText(here ? ">" : "", 40, 110 + i * 30, 20, MAROON);
  DrawText(campaign_get(&camp, i), 64, 110 + i * 30, 20,
           here ? MAROON : DARKGRAY);
}

/**
 * @brief Draw the list and the selected name
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  const char *name = levellist_selected(&list);
  for (int i = 0; i < camp.count; ++i)
    draw_level(i);
  DrawText(TextFormat("selected: %s", name != NULL ? name : "none"), 40, 360,
           20, DARKBLUE);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xBE");
  load();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0xBE-level-list
make run
```

Three levels appear, `dungeon` in red with a `>` in front. Press `Down` three times: ruins, boss, and dungeon again. Press `Up` once: boss.

## Line by line

### `levellist_t`

A pointer to the campaign and the selected number. The list does not copy the names. The campaign must therefore live at least as long as the list, and both are `static` in the demo.

### `levellist_next`

```c
void levellist_next(levellist_t *l) {
  if (l->camp == NULL || l->camp->count <= 0)
    return;
  l->selected = (l->selected + 1) % l->camp->count;
}
```

`%` gives the **remainder** of a division. With a count of 3:

- selected 0: (0 + 1) % 3 = 1
- selected 1: (1 + 1) % 3 = 2
- selected 2: (2 + 1) % 3 = 0, back at the start

The check before it is necessary. With 0 levels, `% 0` would be a division by zero, and that stops a program on many machines.

### `levellist_prev`

```c
void levellist_prev(levellist_t *l) {
  if (l->camp == NULL || l->camp->count <= 0)
    return;
  l->selected--;
  if (l->selected < 0)
    l->selected = l->camp->count - 1;
}
```

Why not `(selected - 1) % count` here? Because in C, -1 % 3 is -1 and not 2. So the function goes down by one and repairs the result if it fell below 0. Another way is `(selected + count - 1) % count`: for 0 that is (0 + 3 - 1) % 3 = 2.

### `levellist_selected`

```c
const char *levellist_selected(const levellist_t *l) {
  if (l->camp == NULL)
    return NULL;
  return campaign_get(l->camp, l->selected);
}
```

The name of the selected level, or `NULL` when there is no campaign or it is empty. `campaign_get` does the check of the number.

### `draw_level`

```c
static void draw_level(int i) {
  bool here = i == levellist_index(&list);
  DrawText(here ? ">" : "", 40, 110 + i * 30, 20, MAROON);
  DrawText(campaign_get(&camp, i), 64, 110 + i * 30, 20,
           here ? MAROON : DARKGRAY);
}
```

`here` is asked once and used for the mark and the colour. The names are drawn at the same distance from the edge whether selected or not, so nothing jumps when you move.

### `update`

```c
static void update(void) {
  if (IsKeyPressed(KEY_DOWN))
    levellist_next(&list);
  if (IsKeyPressed(KEY_UP))
    levellist_prev(&list);
}
```

`IsKeyPressed` is true for one frame only, when the key goes down. With `IsKeyDown`, the selection would race through the list 60 times per second.

## Under the hood

- **Reloading.** If the campaign gets shorter while the last level is selected, the number points past the end. `levellist_selected` then answers `NULL` and nothing breaks, but call `levellist_init` after a reload to start again at the top.
- **Key repeat.** Large menus move on while a key is held: once at once, then after 0.4 seconds, then every 0.1. raylib offers `IsKeyPressedRepeat` for that.
- **To wrap or not.** Wrapping is good for short lists. In a list of 200 songs, a hard stop at the end tells the user where they are.
- **Gamepad and mouse** end up calling the same three functions. The list does not know who asked.

## Testing

`make test` runs `tests/levellist_test.c`:

- a new list selects the first level
- next moves from 0 to 1
- next on the last level goes to 0
- previous on the first level goes to the last, "boss"
- an empty campaign has no selection, and moving in it does not crash

The third test is new. The earlier version had a test with this name, but it called `levellist_prev`. Nobody would have noticed if `next` had walked off the end.

## Common mistakes

- **No wrap check.** Index goes negative.
- **Modulo on empty list.** Division by zero.
- **No null check.** Crashes on missing campaign.
- **UI owns state.** Hard to test.
- **No bounds.** Selection escapes.
- **Magic indices.** Use the state object.
- **No tests.** Wrap bugs hide.
- **Mixing draw and logic.** Modules tangle.

## Checkpoint

1. `make test` ends without an error.
2. `Down` three times in the demo brings you back to `dungeon`.
3. In `levellist_next`, remove `% l->camp->count` and run `make test`. It must fail. Put it back.
4. Remove all level lines from the content file: the list is empty, `selected: none`, and the keys do nothing. Undo it.

## Exercises

1. A list has 5 entries and entry 0 is selected. Where are you after pressing `Up` twice?
2. Add `Home` and `End` to jump to the first and the last level.
3. Show `2 / 3` below the list.
4. Start the selected level with `Enter` by drawing its name large.
5. Mark levels as locked, and skip them when moving.

## Answers

1. 4, then 3.
2. Set `selected` to 0, or to `count - 1` when the count is above 0. Write two functions for it, so the test can call them.
3. `TextFormat("%d / %d", levellist_index(&list) + 1, camp.count)`.
4. Keep a pointer `started`, set it to `levellist_selected(&list)` on `KEY_ENTER`, and draw it when it is not `NULL`.
5. Repeat the step until the level is open, but at most `count` times, or a list of locked levels would loop forever.

## What you learned

- The selection is one number, kept away from the drawing code.
- The remainder makes `next` go round.
- In C, the remainder of a negative number is negative, so `prev` needs its own rule.
- An empty list is checked before dividing.
- The edges are where mistakes live, so test the edges.

## Next

[Lesson 0xBF - Content Milestone Complete](chapter-0xBF-content-milestone-complete.md): content, campaign and maps pass one last check together.
