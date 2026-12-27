# Lesson 0x9D - Load Game

> **Before you start:** [Lesson 0x9C - Save Game](chapter-0x9C-save-game.md)
>
> **Goal:** load a run and tell the player the truth about it. A missing file is normal, a damaged file is bad news, and a complete file may still hold impossible values. A status tells the three apart, and the running game changes only after a success.
>
> **Files:** [`lessons/0x9D-load-game/`](../lessons/0x9D-load-game/)

Controls: `Up` score, `S` save, `L` load, `R` fresh run, `Esc` quit.

By the end you will be able to explain why one `bool` is not enough for loading, the difference between a damaged file and a wrong one, where the limits for level and lives come from, and why a failed load must not reset the game.

## What you need

- Lesson `0x9C` (save game) finished
- `clang-format` for the format check

## Three answers

`save_read` from `0x9C` says yes or no. The player deserves more:

```c
typedef enum {
  LOAD_OK,      // Loaded successfully.
  LOAD_MISSING, // There is no file.
  LOAD_BAD,     // The file is damaged or its values make no sense.
} load_status_t;
```

On the first start there is no save. That is not an error, and a red message would only worry people. A damaged save is different: something was there and is lost.

## Undamaged is not the same as sensible

The checksum answers "are these the bytes that were written?". It cannot answer "should anybody have written that?". Think of a letter that arrives sealed and clean, and says you are 900 years old.

So there is a second check, on the values:

| value | allowed | why |
| --- | --- | --- |
| score | 0 or more | points are never taken away below zero |
| level | 1 to 11 | ten levels and the boss level |
| lives | 1 to 9 | with 0 lives the run was over; 9 is `LIVES_MAX` from `0x95` |

The limit for lives must fit the rest of the game. Easy starts with 5 lives. If the loader allowed at most 3, every save made on easy would be called damaged. The test therefore loads a save with 5 and one with 9.

Why check at all, if only our game writes these files? Because a level number is used to pick from an array. Level 200 would read far outside of it.

## A failed load changes nothing

```c
load_status_t load_game(save_t *out, const char *path) {
  save_t tmp;
  if (!exists(path))
    return LOAD_MISSING;
  if (!save_read(path, &tmp) || !valid(&tmp))
    return LOAD_BAD;
  return *out = tmp, LOAD_OK;
}
```

You have 500 points and press `L`, but the file is damaged. What should happen? You keep playing with 500 points. An earlier version filled in the start values on every failure; one wrong key and the run was gone.

Start values are still needed, once: when the program begins. That is the job of `load_defaults`, and the *caller* decides when to use it.

## New words

| Word | Meaning |
| --- | --- |
| status | an answer with more than two possible values |
| defaults | the values of a fresh start |
| validate | check whether values make sense |
| range check | is the number between the smallest and the largest allowed one? |
| caller | the code that calls a function |
| out parameter | a pointer through which a function hands back a result |

## The code

```
src/
  main.c      <- entry point
  game.c      <- save, load, fresh run
  game.h
  load.c      <- status, range checks, start values
  load.h
  save.c      <- 0x9C
  save.h      <- 0x9C
tests/
  load_test.c <- good, missing, out of range, damaged
```

These files are copied without a change from earlier lessons, where every line is explained. Only the names are listed here:

| Files | From |
| --- | --- |
| `src/save.h`, `src/save.c` | `0x9C`: the KENG file |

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
// src/load.h
#ifndef LOAD_H
#define LOAD_H

#include "save.h"

// Highest level number: ten levels and the boss level.
#define LOAD_LEVEL_MAX 11
// Most lives a run can have, the same cap as LIVES_MAX in 0x95.
#define LOAD_LIVES_MAX 9

/**
 * @brief Result of a load attempt
 */
typedef enum {
  LOAD_OK,      // Loaded successfully.
  LOAD_MISSING, // There is no file.
  LOAD_BAD,     // The file is damaged or its values make no sense.
} load_status_t;

/**
 * @brief Load and validate a save
 *
 * @param out receives the data, unchanged unless LOAD_OK
 * @param path file path
 * @return status
 */
load_status_t load_game(save_t *out, const char *path);

/**
 * @brief Message for a status
 *
 * @param s status
 * @return text for the player
 */
const char *load_status_name(load_status_t s);

/**
 * @brief Values of a fresh run
 *
 * @param out receives the data
 * @return none
 */
void load_defaults(save_t *out);

#endif // LOAD_H
```

```c
// src/load.c
#include "load.h"
#include <stdio.h>

void load_defaults(save_t *out) { *out = (save_t){0, 1, 3}; }

/**
 * @brief Whether a value lies in a range
 *
 * @param v value
 * @param lo lowest
 * @param hi highest
 * @return true when inside
 */
static bool within(int v, int lo, int hi) { return v >= lo && v <= hi; }

/**
 * @brief Whether a run with these values can be played
 *
 * @param s save data
 * @return true when every field makes sense
 */
static bool valid(const save_t *s) {
  return s->score >= 0 && within(s->level, 1, LOAD_LEVEL_MAX) &&
         within(s->lives, 1, LOAD_LIVES_MAX);
}

/**
 * @brief Whether a file can be opened
 *
 * @param path file path
 * @return true when it exists
 */
static bool exists(const char *path) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return false;
  fclose(f);
  return true;
}

load_status_t load_game(save_t *out, const char *path) {
  save_t tmp;
  if (!exists(path))
    return LOAD_MISSING;
  if (!save_read(path, &tmp) || !valid(&tmp))
    return LOAD_BAD;
  return *out = tmp, LOAD_OK;
}

const char *load_status_name(load_status_t s) {
  if (s == LOAD_OK)
    return "loaded";
  if (s == LOAD_MISSING)
    return "no save file";
  return "save file is damaged";
}
```

```c
// src/game.c
#include "game.h"
#include "load.h"
#include "raylib.h"
#include "save.h"

// Save file, relative to the lesson folder.
#define SAVE_PATH "kengine.sav"

// The run being played.
static save_t s;
// Result of the last key.
static const char *msg = "Ready";

/**
 * @brief Save, load or start fresh
 *
 * @param none
 * @return none
 */
static void read_file_keys(void) {
  if (IsKeyPressed(KEY_S))
    msg = save_write(SAVE_PATH, &s) ? "saved" : "save failed";
  if (IsKeyPressed(KEY_L))
    msg = load_status_name(load_game(&s, SAVE_PATH));
  if (IsKeyPressed(KEY_R))
    load_defaults(&s), msg = "fresh run";
}

/**
 * @brief Read every key
 *
 * @param none
 * @return none
 */
static void update(void) {
  read_file_keys();
  if (IsKeyPressed(KEY_UP))
    s.score += 10;
}

/**
 * @brief Draw the run and the last result
 *
 * @param none
 * @return none
 */
static void draw_run(void) {
  DrawText("Load Game", 280, 80, 36, MAROON);
  DrawText(
      TextFormat("score %d   level %d   lives %d", s.score, s.level, s.lives),
      100, 170, 20, DARKGRAY);
  DrawText(msg, 100, 210, 20, MAROON);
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
  draw_run();
  DrawText("Up score   S save   L load   R fresh run   Esc quit", 100, 300, 16,
           GRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x9D: Load");
  load_defaults(&s);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x9D-load-game
make run
```

Press `L` first: "no save file". Raise the score, press `S`, then `R` and `L`: the score is back. To see the third answer, type `echo hello > kengine.sav` in another terminal and press `L`: "save file is damaged", and your score stays.

## Line by line

### `load_defaults`

Score 0, level 1, 3 lives. The demo calls it at the start and on `R`.

### `within`

`v >= lo && v <= hi`: both ends belong to the range. Level 1 and level 11 are fine, 0 and 12 are not.

### `valid`

Three questions joined with `&&`. One "no" is enough to refuse the file.

### `exists`

Tries to open the file for reading and closes it again. Only this step can say "missing". A file that you are not allowed to open is reported as missing, too.

### `load_game`

The order matters: is there a file, is it undamaged, are its values possible? `tmp` is filled on the side. The last line uses the comma operator: it does `*out = tmp` first and then returns `LOAD_OK`. It is the only line that touches the caller's run.

### `load_status_name`

Turns the status into text. The words live here, so the demo and the game in `0x9F` say the same.

### The demo

`read_file_keys` handles `S`, `L` and `R` and keeps the answer in `msg`; `draw_run` shows the run and the message.

## Under the hood

- **Between the two opens.** `exists` opens the file, then `save_read` opens it again. If someone deletes it in between, the answer is `LOAD_BAD` instead of `LOAD_MISSING`: a wrong word, but no damage.
- **Two layers.** `save.c` knows bytes and nothing about levels. `load.c` knows levels and nothing about bytes. When level 12 is added, one number changes.
- **Clamp or refuse?** The options in `0x9A` clamp: a volume of 1.1 is a harmless request. A save with 900 lives is a sign that something is wrong, so it is refused.
- **Values from outside.** Files, network messages and command lines all get the same treatment: check the form, check the values, then use them.
- **Errors without exceptions.** C has none. A status as the return value and the result through a pointer is the usual pattern.

## Testing

`make test` runs `tests/load_test.c`. Each load goes over a run with 500 points, level 2 and 1 life:

- good values load, up to 9 lives and level 11, and also the 5 lives of easy
- a missing file is reported, and the 500 points are still there
- a negative score, levels 0 and 12, and lives 0 and 10 are refused, and the run stays
- a text file is damaged, not missing
- every status has its own message

## Common mistakes

- **Only `bool` as an answer.** The player cannot know whether there was a save.
- **Start values after a failed load.** The run in progress is lost.
- **Limits that do not fit the game.** Saves from easy are refused.
- **Trusting the checksum for everything.** It protects bytes, not sense.
- **Loading level 0.** `levels[level - 1]` then reads in front of the array.
- **Writing into `out` before the checks.** Half a load remains.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `L` without a file says "no save file".
- After `echo hello > kengine.sav`, `L` says "save file is damaged" and the score does not change.
- `R` followed by `L` brings back the saved score.
- Change `LOAD_LIVES_MAX` to 3: `make test` fails. Change it back.

## Exercises

1. Tell damaged and out of range apart.
2. Offer a second chance.
3. Show the save before loading it.
4. Load at the start of the program.
5. Count the lives of the difficulty.
6. Test a file without permission.
7. Delete the save with a key.
8. Upgrade an old version.

## Answers

1. Add `LOAD_RANGE` to the enum, split the `if` in two, and add a message such as "save file has impossible values".
2. If the answer is `LOAD_BAD`, try `kengine.bak` from exercise 4 in `0x9C`.
3. Call `load_game` into a second `save_t` and draw "level 3, 1250 points: load? Y/N".
4. In `game_run`: `load_defaults(&s);` and then `load_game(&s, SAVE_PATH);`. If the second one fails, the start values remain. That is why a failure must not touch them.
5. Refuse more than 5 lives, or better: save the difficulty and compare with its row in `0x96`.
6. `chmod 000 kengine.sav` and press `L`: "no save file". `errno == ENOENT` after `fopen` would tell "missing" from "forbidden".
7. `remove(SAVE_PATH)` returns 0 on success. Ask first: this cannot be undone.
8. If the version in the header is 1 and the game writes 2, read the old chunk, fill the new members with defaults, and save again.

## What you learned

- Missing, damaged and impossible are three different things.
- The checksum protects bytes; range checks protect the game.
- Limits must match the rules of all difficulties.
- A failed load leaves everything as it was.
- The caller decides when to use start values.

## Next

[Lesson 0x9E - Full Game Loop](chapter-0x9E-full-game-loop.md): title, play, pause, options, scores and the end, held together by one shell.
