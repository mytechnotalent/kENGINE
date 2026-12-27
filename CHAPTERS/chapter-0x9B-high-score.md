# Lesson 0x9B - High Score

> **Before you start:** [Lesson 0x9A - Options Menu](chapter-0x9A-options-menu.md)
>
> **Goal:** remember the best runs. A table holds up to five names and scores, always sorted from best to worst; a new score goes straight to its place, and a score that is too low is refused.
>
> **Files:** [`lessons/0x9B-high-score/`](../lessons/0x9B-high-score/)

Controls: `Space` adds a score, `C` clears, `Esc` quit.

By the end you will be able to explain how to insert into a sorted list, why the shift runs from the bottom up, what happens to equal scores, and how a full table forgets its last entry.

## What you need

- Lesson `0x9A` (options menu) finished
- `clang-format` for the format check

## The table

```c
typedef struct {
  char names[HIGHSCORE_MAX][HIGHSCORE_NAME]; // Names.
  int scores[HIGHSCORE_MAX];                 // Scores.
  int count;                                 // Number of entries.
} highscores_t;
```

Two arrays side by side. Row 2 of `names` belongs to row 2 of `scores`; such a pair is called **parallel arrays**. `HIGHSCORE_NAME` is 4: three letters, as on old arcade machines, and one byte for the end of the string.

## Inserting in order

Think of books on a shelf, sorted by height. You do not throw them down and sort again. You find the gap, push the smaller ones to the right, and put the new one in.

The table holds five scores and 35 arrives:

| row | before | shift | after |
| --- | --- | --- | --- |
| 0 | E50 50 | | E50 50 |
| 1 | D40 40 | | D40 40 |
| 2 | C30 30 | | **NEW 35** |
| 3 | B20 20 | row 2 moves here | C30 30 |
| 4 | A10 10 | row 3 moves here | B20 20 |

A10 falls off the end. The table keeps its size, and nobody had to sort.

## Finding the place

```c
static int find_spot(const highscores_t *h, int score) {
  for (int i = 0; i < h->count; ++i)
    if (score > h->scores[i])
      return i;
  return h->count;
}
```

Go down until the new score is *greater* than the one in the table. For 35: 50 no, 40 no, 30 yes, so row 2. The comparison is `>`, not `>=`. With an equal score the search goes on, and the new entry lands below the old one: who reached the score first stays ahead.

## Shifting from the bottom

```c
for (int i = h->count - 1; i > spot; --i) {
  h->scores[i] = h->scores[i - 1];
  strcpy(h->names[i], h->names[i - 1]);
}
```

The loop starts at the last row and works upward. Going down instead would copy row 2 over row 3, then row 3 (already overwritten) over row 4, and 30 would be there three times. Moving things out of the way starts at the free end.

## New words

| Word | Meaning |
| --- | --- |
| high score | one of the best results |
| entry | a name and its score |
| parallel arrays | arrays whose equal rows belong together |
| insert | put an element between others |
| shift | move elements by one row to make room |
| tie | two equal scores |
| cap | the largest allowed number of entries |

## The code

```
src/
  main.c        <- entry point
  game.c        <- shows the table and adds scores
  game.h
  highscore.c   <- the sorted table
  highscore.h
tests/
  highscore_test.c <- order, shift, full table, ties, long names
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
// src/highscore.h
#ifndef HIGHSCORE_H
#define HIGHSCORE_H

#include <stdbool.h>

// Maximum number of entries.
#define HIGHSCORE_MAX 5
// Maximum name length.
#define HIGHSCORE_NAME 4

/**
 * @brief A high-score table
 */
typedef struct {
  char names[HIGHSCORE_MAX][HIGHSCORE_NAME]; // Names.
  int scores[HIGHSCORE_MAX];                 // Scores.
  int count;                                 // Number of entries.
} highscores_t;

/**
 * @brief Start with an empty table
 *
 * @param h table
 * @return none
 */
void highscore_init(highscores_t *h);

/**
 * @brief Add an entry if it makes the table
 *
 * @param h table
 * @param name name
 * @param score score
 * @return true when added
 */
bool highscore_add(highscores_t *h, const char *name, int score);

/**
 * @brief Number of entries
 *
 * @param h table
 * @return count
 */
int highscore_count(const highscores_t *h);

/**
 * @brief Name at an index
 *
 * @param h table
 * @param i index
 * @return name
 */
const char *highscore_name(const highscores_t *h, int i);

/**
 * @brief Score at an index
 *
 * @param h table
 * @param i index
 * @return score
 */
int highscore_score(const highscores_t *h, int i);

#endif // HIGHSCORE_H
```

```c
// src/highscore.c
#include "highscore.h"
#include <stdio.h>
#include <string.h>

void highscore_init(highscores_t *h) { h->count = 0; }

/**
 * @brief Find the insert position
 *
 * @param h table
 * @param score score
 * @return index
 */
static int find_spot(const highscores_t *h, int score) {
  for (int i = 0; i < h->count; ++i)
    if (score > h->scores[i])
      return i;
  return h->count;
}

/**
 * @brief Insert an entry at an index
 *
 * @param h table
 * @param i index
 * @param name name
 * @param score score
 * @return none
 */
static void insert_at(highscores_t *h, int i, const char *name, int score) {
  h->scores[i] = score;
  snprintf(h->names[i], HIGHSCORE_NAME, "%s", name);
}

/**
 * @brief Insert an entry at a spot
 *
 * @param h table
 * @param spot index
 * @param name name
 * @param score score
 * @return none
 */
static void insert_entry(highscores_t *h, int spot, const char *name,
                         int score) {
  for (int i = h->count - 1; i > spot; --i) {
    h->scores[i] = h->scores[i - 1];
    strcpy(h->names[i], h->names[i - 1]);
  }
  insert_at(h, spot, name, score);
}

/**
 * @brief Make room for an entry
 *
 * @param h table
 * @return none
 */
static void make_room(highscores_t *h) {
  if (h->count < HIGHSCORE_MAX)
    h->count++;
}

bool highscore_add(highscores_t *h, const char *name, int score) {
  if (h->count == HIGHSCORE_MAX && score <= h->scores[HIGHSCORE_MAX - 1])
    return false;
  int spot = find_spot(h, score);
  make_room(h);
  insert_entry(h, spot, name, score);
  return true;
}

int highscore_count(const highscores_t *h) { return h->count; }

const char *highscore_name(const highscores_t *h, int i) {
  if (i < 0 || i >= h->count)
    return "";
  return h->names[i];
}

int highscore_score(const highscores_t *h, int i) {
  if (i < 0 || i >= h->count)
    return 0;
  return h->scores[i];
}
```

```c
// src/game.c
#include "game.h"
#include "highscore.h"
#include "raylib.h"

// The table.
static highscores_t h;
// Next score to add.
static int next_score = 100;

/**
 * @brief Read the add key
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_SPACE)) {
    highscore_add(&h, "AAA", next_score);
    next_score += 100;
  }
  if (IsKeyPressed(KEY_C))
    highscore_init(&h);
}

/**
 * @brief Update the loop
 *
 * @param none
 * @return none
 */
static void update(void) { read_keys(); }

/**
 * @brief Draw one entry
 *
 * @param i index
 * @return none
 */
static void draw_entry(int i) {
  DrawText(highscore_name(&h, i), 260, 140 + i * 30, 20, DARKGRAY);
  DrawText(TextFormat("%d", highscore_score(&h, i)), 420, 140 + i * 30, 20,
           MAROON);
}

/**
 * @brief Draw the table
 *
 * @param none
 * @return none
 */
static void draw_table(void) {
  for (int i = 0; i < highscore_count(&h); ++i)
    draw_entry(i);
}

/**
 * @brief Draw the title
 *
 * @param none
 * @return none
 */
static void draw_title(void) { DrawText("High Scores", 260, 80, 36, MAROON); }

/**
 * @brief Draw the hints
 *
 * @param none
 * @return none
 */
static void draw_hints(void) {
  DrawText("Space add  C clear  Esc quit", 220, 320, 16, GRAY);
}

/**
 * @brief Draw the body
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  draw_title();
  draw_table();
  draw_hints();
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
  draw_body();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x9B: High Score");
  highscore_init(&h);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x9B-high-score
make run
```

Each `Space` adds a score 100 higher than the last one, so new rows appear at the top. After the sixth, the lowest score is gone. `C` empties the table.

## Line by line

### `highscore_init`

Sets the count to 0. The old rows are still in memory, but nobody looks at rows past the count.

### `insert_at`

Writes the score and copies the name with `snprintf`. `snprintf` never writes more than the 4 bytes it is told, and always ends the string: "NEWEST" becomes "NEW".

### `insert_entry`

Shift from the bottom, then write the free row. `strcpy` is safe here, because both sides are names of the table and have the same size.

### `make_room`

Adds one to the count, but never beyond five. In a full table the count stays, and the shift overwrites the last row.

### `highscore_add`

```c
if (h->count == HIGHSCORE_MAX && score <= h->scores[HIGHSCORE_MAX - 1])
  return false;
```

A full table refuses a score that is not better than the last one. Then: find, make room, insert. The result tells the caller whether the run made the list, which is the moment for a fanfare.

### `highscore_count`, `highscore_name`, `highscore_score`

The two row functions check the row number and answer "" or 0 for a row that does not exist. A drawing loop with a wrong limit shows nothing strange.

### The demo

`draw_entry` puts names at x = 260 and scores at x = 420, 30 pixels per row.

## Under the hood

- **Work per insert.** At most five comparisons and four moves. A full sort after each insert would do more work for the same result.
- **The last step of insertion sort.** Sorting a whole list by inserting one element after the other is a well-known method, and this is its inner part.
- **Copied names.** The table stores letters, not a pointer. The caller may change or free its string afterwards.
- **One struct per row?** `struct {char name[4]; int score;}` would keep the pair together, and a shift would be one assignment. With two arrays you have to remember to move both; that is why the test checks names and scores.
- **Size.** 5 * 4 bytes of names, 5 * 4 bytes of scores and 4 for the count: 44 bytes.

## Testing

`make test` runs `tests/highscore_test.c`:

- a new table is empty, and one insert gives one row
- 10, 90, 50 come out as 90, 50, 10, each with its own name
- 35 in a full table lands in row 2 and pushes out the last row
- of two equal scores the older one stays above
- "NEWEST" is cut to "NEW"
- a full table refuses a lower score and never grows past five

## Common mistakes

- **Shifting from the top.** One row is copied over all the others.
- **Moving scores and forgetting names.** The best score suddenly belongs to somebody else.
- **`>=` in the search.** A tie pushes the older entry down.
- **Raising the count of a full table.** Row 5 lies outside the array.
- **`strcpy` for a name from outside.** A long name writes over the scores.
- **Testing only sorted input.** Rising or equal scores never need a real shift.

## Checkpoint

Before moving on, check that you can say yes to each line:

- After five presses the top row is 500 and the last 100; after the sixth, 600 and 200.
- Change `>` to `>=` in `find_spot`: `make test` fails. Change it back.
- Change the loop in `insert_entry` to count upward: `make test` fails. Change it back.
- `make test` prints no assertion message.

## Exercises

1. Let the player type three letters.
2. Show the place of the new run.
3. Mark rows in gold, silver and bronze.
4. Use one struct per row.
5. One table per difficulty.
6. Save the table.
7. Shift with `memmove`.
8. Test with random scores.

## Answers

1. Read `GetCharPressed()`, accept letters, store up to three in a `char name[4]`, and call `highscore_add` on `Enter`.
2. Return the row instead of a `bool`, and -1 for a refused score. Draw that row in another color.
3. Use an array of three colors and the row number; rows 3 and 4 stay gray.
4. Replace both arrays by `entry_t rows[HIGHSCORE_MAX]`. The shift becomes `h->rows[i] = h->rows[i - 1]`.
5. `highscores_t tables[DIFF_COUNT]`, and `highscore_add(&tables[level], ...)`. The module does not change.
6. Write the count, then for each row three letters, a zero and the score. On reading, refuse a count above 5 and add each row with `highscore_add`, so a damaged file cannot be out of order.
7. `memmove(&h->scores[spot + 1], &h->scores[spot], (h->count - 1 - spot) * sizeof(int))` moves all scores at once and is allowed to overlap. Do the same for the names.
8. Add 1000 scores from the generator of `0x0E` and check after each one that no row is greater than the row above it.

## What you learned

- A list that is sorted after every insert never needs sorting.
- Shifting starts at the free end.
- `>` or `>=` decides who wins a tie.
- A full table drops its last row and keeps its size.
- Parallel arrays must be moved together.
- Good test data is out of order and has ties.

## Next

[Lesson 0x9C - Save Game](chapter-0x9C-save-game.md): writing a run to disk so that a damaged file is never believed.
