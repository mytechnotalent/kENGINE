# Lesson 0x6F - Secret Areas

> **Before you start:** [Lesson 0x6E - Trigger Chaining](chapter-0x6E-trigger-chaining.md)
>
> **Goal:** track hidden areas. Mark ids as secret, count each one the first time it is entered, and report a completion fraction. The tracker is tested; the demo walks a floor plan and turns discovered secret rooms gold. This closes block 14.
>
> **Files:** [`lessons/0x6F-secret-areas/`](../lessons/0x6F-secret-areas/)

Controls: `WASD` move, `Esc` exits.

By the end you will be able to explain what a secret is in a level, why marking and entering are separate, how the first-entry rule avoids double counting, and how completion statistics are built from it.

## What you need

- Lesson `0x6E` finished
- `clang-format` for the format check

## What a secret is

In DOOM some sectors are flagged **secret**. Entering one counts toward the level's "secrets found" statistic, shown with kills and items on the intermission screen. Secrets reward exploration: a hidden room behind a wall, a ledge reachable only by a lift, a stash.

A secret tracker needs:

- which areas are secret (marked, usually from map data),
- which have been found (entered),
- totals for the HUD and the completion percentage.

```c
typedef struct {
  bool secret[SECRET_MAX]; // Ids marked secret.
  bool found[SECRET_MAX];  // Ids entered.
  int total;              // Marked count.
  int hits;               // Found count.
} secrets_t;
```

Ids are `1..SECRET_MAX-1`, with 0 meaning none - the same convention as sectors and entities.

## Marking versus entering

```c
bool secrets_mark(secrets_t *s, int id) {
  if (id <= 0 || id >= SECRET_MAX || s->secret[id])
    return false;
  s->secret[id] = true, ++s->total;
  return true;
}

bool secrets_enter(secrets_t *s, int id) {
  if (id <= 0 || id >= SECRET_MAX || !s->secret[id] || s->found[id])
    return false;
  s->found[id] = true, ++s->hits;
  return true;
}
```

Two operations, two reasons:

- **Marking** comes from level data - the map says room 5 is secret. It is idempotent: marking twice does not inflate the total.
- **Entering** comes from gameplay - the player stands in it. It returns true only on the first entry of a marked id, so walking in and out repeatedly counts once.

The `found` array doubles as the "already counted" set, which is why no separate check is needed.

## The fraction

```c
float secrets_fraction(const secrets_t *s) {
  return s->total > 0 ? (float)s->hits / (float)s->total : 0.0f;
}
```

Found over total, with 0 when nothing was marked - the zero guard as always. The demo shows the raw counts; the fraction is what an intermission screen would display as a percentage.

## The demo

A small floor plan with two `S` cells. At startup the plan is scanned, each `S` gets the next id, and it is marked. As the player walks into an `S` cell, `secrets_enter` is called (harmlessly false after the first time), and the cell is drawn gold once found. The HUD shows `secrets found / total`.

The player cannot leave the plan: outside and `#` are walls - the same `free_cell` check as the raycaster's map.

## New words

| Word | Meaning |
| --- | --- |
| secret | a hidden area that counts toward completion |
| marker | a sector or cell flagged secret |
| first-entry rule | count only the first time |
| completion | fraction of secrets (and kills, items) found |
| intermission | the between-level stats screen |
| idempotent | repeating it changes nothing |
| tally | accumulated counts |
| achievement | persistent reward outside the level |

## The code

```
src/
  main.c      <- entry point
  game.c      <- plan, movement and display
  game.h
  secrets.c   <- mark, enter and fraction
  secrets.h
tests/
  secrets_test.c <- init, mark, enter, fraction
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
// src/secrets.h
#ifndef SECRETS_H
#define SECRETS_H

#include <stdbool.h>

// Maximum tracked secrets.
#define SECRET_MAX 8

/**
 * @brief Which areas are secret and which were found
 */
typedef struct {
  bool secret[SECRET_MAX]; // Ids marked secret.
  bool found[SECRET_MAX];  // Ids entered.
  int total;               // Marked count.
  int hits;                // Found count.
} secrets_t;

/**
 * @brief Clear all tracking
 *
 * @param s secrets
 * @return none
 */
void secrets_init(secrets_t *s);

/**
 * @brief Mark an id as secret
 *
 * @param s secrets
 * @param id id, 1..SECRET_MAX-1
 * @return false on an invalid or already-marked id
 */
bool secrets_mark(secrets_t *s, int id);

/**
 * @brief Record entering an id
 *
 * @param s secrets
 * @param id id
 * @return true only the first time a marked id is entered
 */
bool secrets_enter(secrets_t *s, int id);

/**
 * @brief Fraction of secrets found
 *
 * @param s secrets
 * @return 0..1, 0 when nothing is marked
 */
float secrets_fraction(const secrets_t *s);

#endif // SECRETS_H
```

```c
// src/secrets.c
#include "secrets.h"

void secrets_init(secrets_t *s) {
  for (int i = 0; i < SECRET_MAX; ++i)
    s->secret[i] = false, s->found[i] = false;
  s->total = 0, s->hits = 0;
}

bool secrets_mark(secrets_t *s, int id) {
  if (id <= 0 || id >= SECRET_MAX || s->secret[id])
    return false;
  s->secret[id] = true, ++s->total;
  return true;
}

bool secrets_enter(secrets_t *s, int id) {
  if (id <= 0 || id >= SECRET_MAX || !s->secret[id] || s->found[id])
    return false;
  s->found[id] = true, ++s->hits;
  return true;
}

float secrets_fraction(const secrets_t *s) {
  return s->total > 0 ? (float)s->hits / (float)s->total : 0.0f;
}
```

```c
// src/game.c
#include "game.h"
#include "secrets.h"
#include "raylib.h"

// Cell size in pixels.
#define CELL 80
// Grid size.
#define COLS 10
#define ROWS 5
// Player radius and speed.
#define RADIUS 8.0f
#define SPEED 320.0f

// The plan: '#' walls, '.' floor, 'S' secret.
static const char *PLAN[ROWS] = {"##########", "#....#...#", "#....#.S.#",
                                 "#....#...#", "#.S......#"};
// Secret id per cell, -1 for none.
static int SID[ROWS][COLS];
// Secret tracking.
static secrets_t sec;
// Player position.
static Vector2 pos = {120, 120};

/**
 * @brief Mark one cell if it is a secret
 *
 * @param x column
 * @param y row
 * @param next next id to hand out
 * @return none
 */
static void assign_cell(int x, int y, int *next) {
  SID[y][x] = -1;
  if (PLAN[y][x] != 'S' || *next >= SECRET_MAX)
    return;
  SID[y][x] = *next;
  secrets_mark(&sec, (*next)++);
}

/**
 * @brief Assign ids to the secret cells
 *
 * @param none
 * @return none
 */
static void assign_secrets(void) {
  int next = 1;
  for (int y = 0; y < ROWS; ++y)
    for (int x = 0; x < COLS; ++x)
      assign_cell(x, y, &next);
}

/**
 * @brief Whether a position is inside the walkable plan
 *
 * @param x x in pixels
 * @param y y in pixels
 * @return true when not a wall
 */
static bool free_cell(float x, float y) {
  int cx = (int)(x / CELL), cy = (int)(y / CELL);
  if (cx < 0 || cy < 0 || cx >= COLS || cy >= ROWS)
    return false;
  return PLAN[cy][cx] != '#';
}

/**
 * @brief Take one step if the destination is free
 *
 * @param step change along one axis
 * @return none
 */
static void try_move(Vector2 step) {
  Vector2 t = {pos.x + step.x, pos.y + step.y};
  if (free_cell(t.x, t.y))
    pos = t;
}

/**
 * @brief Move the player with WASD
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  float dx = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)) * SPEED * dt;
  float dy = (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W)) * SPEED * dt;
  try_move((Vector2){dx, 0.0f});
  try_move((Vector2){0.0f, dy});
}

/**
 * @brief Advance one frame and record secret entries
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_player(GetFrameTime());
  int cx = (int)(pos.x / CELL), cy = (int)(pos.y / CELL);
  if (SID[cy][cx] >= 0)
    secrets_enter(&sec, SID[cy][cx]);
}

/**
 * @brief Draw one plan cell
 *
 * @param x column
 * @param y row
 * @return none
 */
static void draw_cell(int x, int y) {
  char c = PLAN[y][x];
  Color fill = c == '#' ? DARKGRAY : RAYWHITE;
  if (SID[y][x] >= 0 && sec.found[SID[y][x]])
    fill = GOLD;
  DrawRectangle(x * CELL, y * CELL, CELL, CELL, fill);
}

/**
 * @brief Draw the whole plan
 *
 * @param none
 * @return none
 */
static void draw_map(void) {
  for (int y = 0; y < ROWS; ++y)
    for (int x = 0; x < COLS; ++x)
      draw_cell(x, y);
}

/**
 * @brief Draw the player dot
 *
 * @param none
 * @return none
 */
static void draw_player(void) { DrawCircleV(pos, RADIUS, MAROON); }

/**
 * @brief Draw the secret counter and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("secrets %d / %d", sec.hits, sec.total), 10, 10, 20,
           DARKGRAY);
  DrawText("WASD move  Esc quit", 10, 40, 16, GRAY);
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
  draw_map();
  draw_player();
  draw_hud();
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

/**
 * @brief Set up the secrets and the frame cap
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  secrets_init(&sec);
  assign_secrets();
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x6F: Secrets");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x6F-secret-areas
make run
```

Walk into the two `S` rooms: they turn gold and the counter climbs to `2 / 2`. Walk in again - it stays at two.

## Line by line

### `secrets_t`

Two flag arrays and two counts. The arrays are indexed by id; the counts are the summary the HUD needs.

### `secrets_init`

Clear every flag and both counts - the world starts with nothing found.

### `secrets_mark`

Range check, duplicate check, set, count. Idempotent by the duplicate check.

### `secrets_enter`

Range, marked, not already found, then set and count. The return value tells the caller a *new* secret was discovered - useful for playing a sound or showing a message exactly once.

### `secrets_fraction`

The ratio with the zero guard.

### `assign_cell` and `assign_secrets`

Scan the plan, hand ids to `S` cells in order, and mark each. The id is stored beside the cell so gameplay can look it up later - the same tag indirection as `0x6D`.

### `free_cell` and `try_move`

`free_cell` turns a position in pixels into a column and a row, and says whether that cell is floor. `try_move` takes one step: it works out the new position, asks `free_cell` about it, and moves only when the answer is yes. The step changes x or y, never both. That is why a blocked x step still lets the y step through, and the player slides along the wall.

### `update_player` and `update`

Movement, then the cell lookup and `secrets_enter`.

### `draw_cell`

Wall, floor, or gold when the cell's secret was found.

### `draw_map`, `draw_player`, `draw_hud`

The plan, the dot, the counter.

## Under the hood

- **DOOM's stats.** The intermission tallies kills, items and secrets, each with a percentage and a par time. The secret count is exactly this tracker driven by sector flags.
- **Marking from map data.** Sector flags come from the editor (`0x61`'s sector definitions could carry a secret property).
- **Persistence across levels.** Totals accumulate; achievements persist outside the game.
- **First-entry semantics.** The found array is the set; a hash set would scale past 8.
- **Discoverability.** A secret that is impossible to notice is bad design - visual cues, unusual geometry, and rewards are the craft around the counter.
- **Statistics beyond secrets.** Kills and items use the same shape: total, found, fraction.
- **Speedrunning.** Secret percentages appear in category rules, which makes the counting semantics (what counts as entering) a real design decision.
- **Accessibility.** Secrets should be findable, not pixel-perfect hunts; difficulty options can hint.

## Testing

`make test` runs `tests/secrets_test.c` against the real `secrets.c`:

- a new tracker is empty with fraction 0
- marking counts once and refuses duplicates and invalid ids
- entering counts only marked ids, and only the first time
- the fraction is found over total, reaching 1 when all are found

The first-entry test is the important one: it pins the no-double-count rule.

## Common Mistakes

- **Counting every entry.** The found array is the guard.
- **Counting unmarked ids.**
- **Marking twice.** Total inflates.
- **Treating id 0 as a secret.**
- **Dividing without the empty guard.**
- **Showing the secret before it is found** (or never showing the found state).
- **Forgetting to assign ids to cells.**

## Checkpoint

Before moving on, check that you can say yes to each line:

- The counter starts at `0 / 2`.
- Each `S` room turns gold when you enter it, and the counter goes up by 1.
- Walking out and in again changes nothing.
- `make test` passes.

## Exercises

1. Add kills and items trackers and show all three percentages.
2. Mark secrets from the Tiled map's sector properties (`0x61`).
3. Play a sound the first time a secret is entered.
4. Show a "secret found!" message for a second.
5. Persist found secrets with a save file (`0x17`).
6. Add a hint mode that outlines unfound secrets.
7. Track time to all secrets for speedrunning.
8. Draw the fraction as a progress bar.

## Answers

1. Use three trackers of the same type and print `100 * secrets_fraction(&t)` for each.
2. Loop over the sector definitions and call `secrets_mark(&s, id)` for those with the property. The player's sector id comes from the map cell.
3. Play it when `secrets_enter` returns true. It does so once per secret.
4. Set a timer to 1 when `secrets_enter` returns true, count it down by the frame time, and draw the text while it is above 0.
5. Write the `found` array as eight digits. When loading, call `secrets_enter` for every id that was found, so the count stays right.
6. While a key is held, draw an outline around every `S` cell whose secret is not found.
7. Add the frame time to a clock while `hits < total`.
8. Draw a frame 200 pixels wide and fill `200 * secrets_fraction(&s)` pixels of it.

## What you learned

- A secret is a marked area counted once when entered.
- Marking (from data) and entering (from gameplay) are separate, idempotent operations.
- The found array doubles as the already-counted set.
- Completion is found over total with a zero guard.
- Ids assigned by scanning the map connect cells to tracked secrets.
- The pattern generalizes to kills, items and achievements.

## Next

[Lesson 0x70 - Palette Shader](chapter-0x70-palette-shader.md): indexed color and palette lookups on the GPU - the start of block 15.
