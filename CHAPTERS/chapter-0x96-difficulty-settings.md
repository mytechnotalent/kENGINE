# Lesson 0x96 - Difficulty Settings

> **Before you start:** [Lesson 0x95 - Death and Restart](chapter-0x95-death-and-restart.md)
>
> **Goal:** one game, three feels. A difficulty is a table of multipliers - enemy health, speed, damage, player health, ammo and lives - for easy, normal and hard. Cycling, clamping and the monotonic ordering of the levels are all tested. The demo shows the three levels and their numbers.
>
> **Files:** [`lessons/0x96-difficulty-settings/`](../lessons/0x96-difficulty-settings/)

Controls: `Left`/`Right` chooses, `Enter` confirms, `Esc` exits.

By the end you will be able to explain difficulty as a table of multipliers, why normal is the identity, why the enum's underlying type matters when clamping, and how a difficulty value flows into every system.

## What you need

- Lessons `0x91` (three enemy types) and `0x95` (death) finished
- `clang-format` for the format check

## Difficulty is a table

```c
const diff_stats_t DIFF_STATS[DIFF_COUNT] = {
    {0.6f, 0.7f, 0.6f, 1.2f, 1.3f, 5},  // easy
    {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 3},  // normal
    {1.4f, 1.3f, 1.5f, 0.8f, 0.7f, 2},  // hard
};
```

Every number that changes with difficulty lives here. Easy enemies have 60 percent of their health and deal 60 percent of their damage; the player has 120 percent health and 130 percent ammo, plus five lives. Hard is the mirror. Normal is all ones - the identity, so normal play is exactly the tuned baseline.

The same data-driven idea as `0x91`'s enemy table: adding a difficulty level is adding a row, not a branch.

## The level is an enum

```c
typedef enum {
  DIFF_EASY,   // Forgiving.
  DIFF_NORMAL, // Default.
  DIFF_HARD,   // Punishing.
  DIFF_COUNT,  // Number of levels.
} diff_t;
```

The trailing `DIFF_COUNT` is the array size, so the table and the enum stay in sync when a level is added.

## Clamping and the enum trap

```c
static diff_t clamp(diff_t level) {
  int v = (int)level;
  if (v < DIFF_EASY)
    return DIFF_EASY;
  if (v > DIFF_HARD)
    return DIFF_HARD;
  return level;
}
```

The cast to `int` is the whole lesson. In C, an enum's underlying type is implementation-defined, and compilers may choose an unsigned type when all constants are non-negative. Passing `-1` to a function taking `diff_t` would then become a huge unsigned value - and `huge > DIFF_HARD` would clamp to hard, not easy. Casting to `int` first forces the comparison to be signed. The bug is silent and the test that pins it (`diff_set(&d, -1)` must yield easy) is the only thing that catches it.

## Cycling

```c
void diff_next(difficulty_t *d) {
  diff_t next = (diff_t)((d->level + 1) % DIFF_COUNT);
  diff_set(d, next);
}
```

Modulo wraps easy -> normal -> hard -> easy. `diff_set` re-clamps, so even a corrupted value is sanitized before it reaches the table.

## Applying the numbers

The difficulty is not applied inside this module - it is a value the rest of the game reads:

```c
const diff_stats_t *s = diff_stats(&d);
enemy_hp   = base_hp   * s->enemy_hp;
enemy_dmg  = base_dmg  * s->enemy_damage;
player_hp  = base_hp   * s->player_hp;
ammo_pickup = base_ammo * s->ammo;
lives      = s->lives;
```

Every system that cares reads the table. The difficulty module owns the selection; the systems own the application. That keeps the module small and the game's tuning in one place.

## The demo

Three buttons, one per level, with the selected one highlighted. The multipliers print below. Left and right cycle, and the numbers change at once. `Enter` confirms and prints, for example, `Confirmed: Hard`; choosing again takes the confirmation back.

## New words

| Word | Meaning |
| --- | --- |
| difficulty | how hard the game is |
| multiplier | a number that scales a value |
| identity | the level where every multiplier is 1 |
| clamp | force into a range |
| enum underlying type | the integer type a compiler picks for an enum |
| sign | whether a number can be negative |
| cycle | move to the next item, wrapping |
| tuning | adjusting numbers for feel |

## The code

```
src/
  main.c      <- entry point
  game.c      <- buttons and readout
  game.h
  diff.c      <- the table and the selection
  diff.h
tests/
  diff_test.c <- init, set, next, easy, normal, hard, stats, name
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
// src/diff.h
#ifndef DIFF_H
#define DIFF_H

#include <stdbool.h>

/**
 * @brief Difficulty levels
 */
typedef enum {
  DIFF_EASY,   // Forgiving.
  DIFF_NORMAL, // Default.
  DIFF_HARD,   // Punishing.
  DIFF_COUNT,  // Number of levels.
} diff_t;

/**
 * @brief Multipliers for one level
 */
typedef struct {
  float enemy_hp;     // Enemy health scale.
  float enemy_speed;  // Enemy speed scale.
  float enemy_damage; // Enemy damage scale.
  float player_hp;    // Player health scale.
  float ammo;         // Ammo pickup scale.
  int lives;          // Starting lives.
} diff_stats_t;

/**
 * @brief The current difficulty
 */
typedef struct {
  diff_t level; // Selected level.
} difficulty_t;

/**
 * @brief The stats table for all levels
 */
extern const diff_stats_t DIFF_STATS[DIFF_COUNT];

/**
 * @brief Start at normal
 *
 * @param d difficulty
 * @return none
 */
void diff_init(difficulty_t *d);

/**
 * @brief Set the level, clamped to the valid range
 *
 * @param d difficulty
 * @param level level
 * @return none
 */
void diff_set(difficulty_t *d, diff_t level);

/**
 * @brief Selected level
 *
 * @param d difficulty
 * @return level
 */
diff_t diff_level(const difficulty_t *d);

/**
 * @brief Stats for the selected level
 *
 * @param d difficulty
 * @return stats
 */
const diff_stats_t *diff_stats(const difficulty_t *d);

/**
 * @brief Name of a level
 *
 * @param level level, clamped to the valid range
 * @return name for menus
 */
const char *diff_name(diff_t level);

/**
 * @brief Cycle to the next level
 *
 * @param d difficulty
 * @return none
 */
void diff_next(difficulty_t *d);

#endif // DIFF_H
```

```c
// src/diff.c
#include "diff.h"

// Stats table: enemy_hp, enemy_speed, enemy_damage, player_hp, ammo, lives.
const diff_stats_t DIFF_STATS[DIFF_COUNT] = {
    {0.6f, 0.7f, 0.6f, 1.2f, 1.3f, 5},
    {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 3},
    {1.4f, 1.3f, 1.5f, 0.8f, 0.7f, 2},
};

void diff_init(difficulty_t *d) { d->level = DIFF_NORMAL; }

/**
 * @brief Clamp a level to the valid range
 *
 * @param level level
 * @return clamped level
 */
static diff_t clamp(diff_t level) {
  int v = (int)level;
  if (v < DIFF_EASY)
    return DIFF_EASY;
  if (v > DIFF_HARD)
    return DIFF_HARD;
  return level;
}

void diff_set(difficulty_t *d, diff_t level) { d->level = clamp(level); }

diff_t diff_level(const difficulty_t *d) { return d->level; }

const diff_stats_t *diff_stats(const difficulty_t *d) {
  return &DIFF_STATS[d->level];
}

const char *diff_name(diff_t level) {
  static const char *const NAMES[DIFF_COUNT] = {"Easy", "Normal", "Hard"};
  return NAMES[clamp(level)];
}

void diff_next(difficulty_t *d) {
  diff_t next = (diff_t)((d->level + 1) % DIFF_COUNT);
  diff_set(d, next);
}
```

```c
// src/game.c
#include "game.h"
#include "diff.h"
#include "raylib.h"

// The difficulty.
static difficulty_t diff;
// Whether the player confirmed the choice.
static bool confirmed;

/**
 * @brief Draw the three level buttons
 *
 * @param none
 * @return none
 */
static void draw_levels(void) {
  for (int i = 0; i < DIFF_COUNT; ++i) {
    Color c = i == (int)diff.level ? MAROON : LIGHTGRAY;
    DrawRectangle(100 + i * 200, 180, 160, 60, c);
    DrawText(diff_name((diff_t)i), 130 + i * 200, 200, 24, RAYWHITE);
  }
}

/**
 * @brief Draw the multipliers for the selected level
 *
 * @param s stats row
 * @return none
 */
static void draw_enemy_stats(const diff_stats_t *s) {
  DrawText(TextFormat("enemy hp x%.1f  speed x%.1f  damage x%.1f", s->enemy_hp,
                      s->enemy_speed, s->enemy_damage),
           100, 280, 18, DARKGRAY);
}

/**
 * @brief Draw the player multipliers for the selected level
 *
 * @param s stats row
 * @return none
 */
static void draw_player_stats(const diff_stats_t *s) {
  DrawText(TextFormat("player hp x%.1f  ammo x%.1f  lives %d", s->player_hp,
                      s->ammo, s->lives),
           100, 310, 18, DARKGRAY);
}

/**
 * @brief Draw both rows of numbers
 *
 * @param none
 * @return none
 */
static void draw_stats(void) {
  const diff_stats_t *s = diff_stats(&diff);
  draw_enemy_stats(s);
  draw_player_stats(s);
}

/**
 * @brief Draw the confirmed level and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText("Left/Right: choose   Enter: confirm   Esc quit", 100, 360, 18,
           GRAY);
  if (confirmed)
    DrawText(TextFormat("Confirmed: %s", diff_name(diff_level(&diff))), 100,
             390, 18, MAROON);
}

/**
 * @brief Draw the title
 *
 * @param none
 * @return none
 */
static void draw_title(void) { DrawText("Difficulty", 300, 100, 36, MAROON); }

/**
 * @brief Draw everything inside the window
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  draw_title();
  draw_levels();
  draw_stats();
  draw_hud();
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
 * @brief Select the level before the current one, wrapping
 *
 * @param none
 * @return none
 */
static void select_previous(void) {
  int level = (int)diff_level(&diff);
  diff_set(&diff, (diff_t)((level + DIFF_COUNT - 1) % DIFF_COUNT));
}

/**
 * @brief Read the selection and confirm keys
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_RIGHT))
    diff_next(&diff), confirmed = false;
  if (IsKeyPressed(KEY_LEFT))
    select_previous(), confirmed = false;
  if (IsKeyPressed(KEY_ENTER))
    confirmed = true;
}

/**
 * @brief Run the game loop until the window closes
 *
 * @param none
 * @return none
 */
static void loop(void) {
  while (!WindowShouldClose()) {
    read_keys();
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x96: Difficulty");
  diff_init(&diff);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x96-difficulty-settings
make run
```

Three buttons. `Right` cycles easy -> normal -> hard -> easy; the multipliers below update instantly.

## Line by line

### `diff_t`

The three levels plus the count sentinel.

### `diff_stats_t`

Five multipliers and a life count - the whole difficulty in one row.

### `DIFF_STATS`

The three rows. Normal is identity.

### `difficulty_t`

The selection.

### `diff_init`

Normal.

### `clamp`

The signed cast, then the range check.

### `diff_set`

Clamp and store.

### `diff_level` and `diff_stats`

The two accessors.

### `diff_name`

The text for a level: "Easy", "Normal" or "Hard". It clamps first, so a bad value still gives a real name. Buttons, HUD and result screens all ask this one function.

### `diff_next`

Modulo cycle through `diff_set`.

### The demo

`draw_levels` highlights the selected, `draw_enemy_stats` and `draw_player_stats` print the multipliers, and `read_keys` cycles both ways. `select_previous` adds `DIFF_COUNT - 1`, which is 2, before the modulo: from easy (0) that gives `(0 + 2) % 3 = 2`, hard. Subtracting 1 instead would give -1.

## Under the hood

- **Difficulty as data.** Adding a level is a row; the code never branches on the level.
- **Normal as identity.** Tuning normal is tuning the game; the other levels are scalars on top.
- **Enum underlying type.** The `-1` clamp bug is the lesson - cast to `int` before comparing.
- **Application elsewhere.** Each system reads the table: enemy stats, player health, ammo drops, lives.
- **Save files.** The selected level serializes as one byte.
- **Per-level content.** Later lessons gate content on difficulty - more enemies on hard, fewer on easy.
- **Testing.** Monotonic ordering and identity are the two invariants worth pinning.
- **Accessibility.** A "tourist" difficulty below easy is one more row.

## Testing

`make test` runs `tests/diff_test.c` against the real `diff.c`:

- init selects normal
- set clamps below, above and inside the range
- next cycles through all three levels
- easy is easier than hard in health, player health and lives
- normal is the identity
- hard is harder than normal in damage and ammo
- stats returns the selected level's row
- every level has its name, and values outside the range get the nearest one

The clamp test is the one that pins the signed comparison.

## Common mistakes

- **Comparing the enum directly to a negative.** Unsigned underlying type makes it huge.
- **No clamp on `diff_set`.** An out-of-range value reads past the table.
- **Hard-coding multipliers in the systems.** The table is the point.
- **Normal not identity.** Tuning becomes impossible.
- **Forgetting the lives field.** The counter uses a default.
- **Cycling without modulo.** Out of range.
- **No bounds on the table access.** A bad level corrupts memory.
- **Mutating the table.** It is `const` for a reason.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `Right` three times ends on the level where you started, and so does `Left` three times.
- On hard the demo prints `enemy hp x1.4`, and on normal every multiplier is `x1.0`.
- After `Enter` the confirmed name appears; after the next `Left` or `Right` it is gone.
- `make test` prints no assertion message.

## Exercises

1. Add a fourth level: tourist.
2. Apply the multipliers to the `0x91` enemy table.
3. Save the selected level with the `0x17` format.
4. Add per-level enemy counts.
5. Add a per-level ammo multiplier to the pickups.
6. Show the effective enemy health in the demo.
7. Add a "custom" level with sliders.
8. Profile the cost of reading the table per frame.

## Answers

1. Add `DIFF_TOURIST` before `DIFF_EASY`, a first row such as `{0.3f, 0.5f, 0.3f, 2.0f, 2.0f, 9}`, and a name. The clamp uses the first and last constants, so change its lower limit too.
2. After `typed_init`, multiply `hp`, `stats.speed` and `stats.damage` of the enemy. `0x97` does this in `place_enemy`.
3. Write `(uint32_t)diff_level(&diff)` and give the number to `diff_set` after reading: a damaged value is clamped.
4. Add an `int enemies` column, for example 2, 3 and 5, and loop to that count when placing them.
5. Multiply the shells of a crate by `ammo` and round: 12 shells on hard are `12 * 0.7 = 8.4`, so 8.
6. Print `80.0f * s->enemy_hp` for the grunt from `0x91`: 48, 80 and 112.
7. Keep a `diff_stats_t` that is not `const`, start it as a copy of normal, and let sliders change it.
8. It is one array access per call. Time a million calls as in `0x18`; the cost disappears next to drawing one circle.

## What you learned

- Difficulty is a table of multipliers, normal is identity.
- Adding a level is adding a row.
- Enum underlying type can be unsigned - cast before comparing to negatives.
- Cycling wraps with modulo through a clamped setter.
- The difficulty value flows into every system that reads it.
- Tests pin monotonic ordering and identity.

## Next

[Lesson 0x97 - Gameplay Milestone](chapter-0x97-gameplay-milestone.md): the full gameplay loop - enemies, boss, HUD, menus, death, difficulty together.
