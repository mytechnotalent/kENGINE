# Lesson 0x63 - Map Validation

> **Before you start:** [Lesson 0x62 - Geometry from Map](chapter-0x62-geometry-from-map.md)
>
> **Goal:** check a map before the engine trusts it. A validator runs a set of rules over a loaded map - size, defined sectors, sane heights, a usable spawn, things in bounds, reachable space - and records every problem it finds with its kind and location. The rules are tested, and the demo displays the report beside the map.
>
> **Files:** [`lessons/0x63-map-validation/`](../lessons/0x63-map-validation/)

Controls: `X` injects an error, `R` reloads, `Esc` exits.

By the end you will be able to explain why map data needs validation, how a rule-based validator reports multiple problems, how a flood fill proves reachability, and where validation belongs in a pipeline.

## What you need

- Lesson `0x62` finished
- `clang-format` for the format check

## Why validate map data

A map comes from an editor (Tiled), from a script, or from a person hand-editing JSON. It can be wrong: a cell pointing at a sector that was never defined, a floor above its ceiling, a spawn inside a wall, an item outside the grid, a room nobody can reach. Without checks the engine reads zeros, draws garbage or crashes halfway through - far from the cause.

Validation turns those into a named list before anything is built:

```
map has issues
  undefined at 0,0
  unreachable at 3,3
  spawn solid at 5,5
```

## Two layers of checking

This book already validates in two places:

- **Structural** (inside the loader, `0x61`): the JSON parses, `data` length matches, every used cell has a definition, a spawn exists. A map that fails is refused, and `m->error` says why.
- **Quality** (this lesson): heights make sense, things are in bounds, the level is connected. These are warnings - the map loads, but it has problems.

Both matter, and keeping them separate is useful: structural errors stop the load; quality issues are collected for the author.

## The report

```c
typedef struct {
  issue_kind_t kind; // What is wrong.
  int x, y;          // Where, -1 when global.
} issue_t;

typedef struct {
  issue_t list[ISSUE_MAX];
  int count;
} report_t;
```

`add_issue` appends while there is room and silently drops the rest - a bounded report, like every container here. The validator keeps going after an issue (unlike `assert`), so one pass lists everything.

Kinds: not loaded, size, undefined sector, bad heights, spawn missing, spawn solid, thing outside, unreachable, tag, dropped.

## The rules

**Load:** if the loader gave up before the layers were complete, there are no cells to check. Report that once and stop. If it stopped because of an undefined sector or a missing spawn, the layers are complete, and the rules below can say *where* the problem is.

**Size:** width and height positive and the grid within `MAP_MAX`. If not, stop - nothing else makes sense.

**Cells:** for each nonzero cell, the sector must be defined and its floor must be below its ceiling. Zero cells are solid and skipped.

**Things:** every thing's cell must be inside the grid.

**Tags:** a linedef with a tag needs at least one sector with the same tag, or using the line would do nothing.

**Dropped:** the loader counted objects it could not store. The author should know that something is missing.

**Spawn:** it must exist, and its cell must be inside the grid and open.

**Reachability:** flood fill from the spawn, but only when the spawn passed its rule. The flood writes `seen[start]` right away. With a spawn at cell (-10, 0) that would be `seen[-10]`, memory that belongs to something else.

```c
static void flood(const tiled_map_t *m, int start, bool *seen) {
  int queue[MAP_MAX], head = 0, tail = 0;
  seen[start] = true, queue[tail++] = start;
  while (head < tail)
    tail = push_neighbors(m, queue[head++], seen, queue, tail);
}
```

Breadth-first from the spawn cell over open neighbors whose floor step is allowed (the same 1.1-unit limit the player uses). Any open cell never visited is unreachable - a sealed room, a too-high ledge, a missing connection.

The queue is a plain array with head and tail: each cell enters once, so the size is bounded by the map. The `seen` array both prevents revisits and records the answer.

## Validation versus loading

```
Tiled JSON -> tiled_load (structural) -> tiled_map_t
                                          |
                                   validate_map (quality) -> report
```

The loader guarantees the data is safe to index; the validator judges it. A tool can show the report to the map author while the game refuses to start on structural errors.

## The demo

Loads the sample map, validates it and draws the grid with the report beside it. Press `X`: cell (0,0) is set to sector 9, which has no definition, and the report immediately shows `undefined at 0,0` while the cell turns red. `R` reloads and the report clears. If the file is missing or broken, the report says `not loaded`, so a map that was never read can not pass as good.

## New words

| Word | Meaning |
| --- | --- |
| validation | checking data against rules before use |
| rule | one condition a map must satisfy |
| report | bounded list of found issues |
| issue kind | category of problem |
| reachability | whether a cell can be reached from the spawn |
| flood fill | BFS over connected cells |
| structural error | data that cannot be loaded |
| quality issue | data that loads but is wrong |
| invariant | condition that must always hold |
| linting | checking assets for problems |

## The code

```
src/
  main.c      <- entry point
  game.c      <- loads, validates and draws
  game.h
  validate.c  <- the rules and the report
  validate.h
  tiledmap.c  <- Tiled loading, reused from 0x61
  tiledmap.h
  json.c      <- JSON parser, reused from 0x1B
  json.h
  textfile.c  <- file reading, reused from 0x12
assets/
  sample.json <- the map
  tiles.png   <- the tiles it is painted with, for Tiled
tests/
  validate_test.c <- one test per kind of issue, capacity, names
```

The reused modules are identical to their lessons and are not repeated here.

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
// src/validate.h
#ifndef VALIDATE_H
#define VALIDATE_H

#include "tiledmap.h"
#include <stdbool.h>

// Maximum issues recorded.
#define ISSUE_MAX 16

/**
 * @brief Kinds of map problem
 */
typedef enum {
  ISSUE_LOAD,          // The loader refused the map.
  ISSUE_SIZE,          // Dimensions missing or too large.
  ISSUE_UNDEFINED,     // Cell uses a sector with no definition.
  ISSUE_HEIGHTS,       // Floor is not below ceiling.
  ISSUE_SPAWN_MISSING, // No player_start thing.
  ISSUE_SPAWN_SOLID,   // Spawn is outside or in a wall.
  ISSUE_THING_OUTSIDE, // Thing lies outside the grid.
  ISSUE_UNREACHABLE,   // Open cell not reachable from the spawn.
  ISSUE_TAG,           // Linedef tag that no sector has.
  ISSUE_DROPPED,       // Objects the loader had no room for or could not read.
  ISSUE_KINDS,         // Number of kinds.
} issue_kind_t;

/**
 * @brief One problem
 */
typedef struct {
  issue_kind_t kind; // What is wrong.
  int x, y;          // Where, -1 when global.
} issue_t;

/**
 * @brief Everything found in one pass
 */
typedef struct {
  issue_t list[ISSUE_MAX]; // Problems in discovery order.
  int count;               // Problems recorded.
} report_t;

/**
 * @brief Run every rule over a map from tiled_load
 *
 * A map the loader gave up on early has no cells, so it gets one ISSUE_LOAD
 * and no other rule runs.
 *
 * @param m map
 * @param r report, reset first
 * @return none
 */
void validate_map(const tiled_map_t *m, report_t *r);

/**
 * @brief Whether a report found nothing
 *
 * @param r report
 * @return true when clean
 */
bool report_ok(const report_t *r);

/**
 * @brief Short name of an issue kind
 *
 * @param k kind
 * @return name, or "?" when out of range
 */
const char *issue_name(issue_kind_t k);

#endif // VALIDATE_H
```

```c
// src/validate.c
#include "validate.h"
#include <math.h>

// Maximum step used by the reach test.
#define STEP 1.1f

// Names by kind.
static const char *NAMES[] = {
    "not loaded",  "size",          "undefined",   "heights", "spawn missing",
    "spawn solid", "thing outside", "unreachable", "tag",     "dropped"};
// Neighbor directions.
static const int DIRS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

/**
 * @brief Record one issue when there is room
 *
 * @param r report
 * @param kind issue kind
 * @param x column, -1 global
 * @param y row, -1 global
 * @return none
 */
static void add_issue(report_t *r, issue_kind_t kind, int x, int y) {
  if (r->count < ISSUE_MAX)
    r->list[r->count++] = (issue_t){kind, x, y};
}

/**
 * @brief Whether the loader finished reading the layers
 *
 * @param m map
 * @param r report
 * @return true when there are cells to check
 */
static bool check_load(const tiled_map_t *m, report_t *r) {
  if (m->error == TILED_OK || m->error > TILED_LAYER)
    return true;
  add_issue(r, ISSUE_LOAD, -1, -1);
  return false;
}

/**
 * @brief Check the dimensions
 *
 * @param m map
 * @param r report
 * @return true when the cells can be read
 */
static bool check_header(const tiled_map_t *m, report_t *r) {
  if (m->width > 0 && m->height > 0 && m->width <= MAP_MAX / m->height)
    return true;
  add_issue(r, ISSUE_SIZE, -1, -1);
  return false;
}

/**
 * @brief Check the definition behind one cell
 *
 * @param m map
 * @param r report
 * @param id sector id
 * @param x column
 * @param y row
 * @return none
 */
static void check_def(const tiled_map_t *m, report_t *r, int id, int x, int y) {
  if (!tiled_defined(m, id))
    add_issue(r, ISSUE_UNDEFINED, x, y);
  else if (m->defs[id].floor >= m->defs[id].ceil)
    add_issue(r, ISSUE_HEIGHTS, x, y);
}

/**
 * @brief Check one cell's sector
 *
 * @param m map
 * @param r report
 * @param x column
 * @param y row
 * @return none
 */
static void check_cell(const tiled_map_t *m, report_t *r, int x, int y) {
  int id = m->cells[y * m->width + x];
  if (id == 0)
    return;
  check_def(m, r, id, x, y);
}

/**
 * @brief Check every cell
 *
 * @param m map
 * @param r report
 * @return none
 */
static void check_cells(const tiled_map_t *m, report_t *r) {
  for (int y = 0; y < m->height; ++y)
    for (int x = 0; x < m->width; ++x)
      check_cell(m, r, x, y);
}

/**
 * @brief Check that things lie inside the grid
 *
 * @param m map
 * @param r report
 * @return none
 */
static void check_things(const tiled_map_t *m, report_t *r) {
  for (int i = 0; i < m->thing_count; ++i) {
    const thing_t *t = &m->things[i];
    if (t->x < 0 || t->y < 0 || t->x >= m->width || t->y >= m->height)
      add_issue(r, ISSUE_THING_OUTSIDE, t->x, t->y);
  }
}

/**
 * @brief Whether a cell is inside the grid and not solid
 *
 * @param m map
 * @param x column
 * @param y row
 * @return true when open
 */
static bool open_cell(const tiled_map_t *m, int x, int y) {
  if (x < 0 || y < 0 || x >= m->width || y >= m->height)
    return false;
  return tiled_defined(m, m->cells[y * m->width + x]);
}

/**
 * @brief Whether the spawn exists and is in an open cell
 *
 * @param m map
 * @return true when the player can stand there
 */
static bool spawn_ok(const tiled_map_t *m) {
  return m->has_spawn && open_cell(m, (int)m->spawn.x, (int)m->spawn.y);
}

/**
 * @brief Check the spawn
 *
 * @param m map
 * @param r report
 * @return none
 */
static void check_spawn(const tiled_map_t *m, report_t *r) {
  if (!m->has_spawn)
    add_issue(r, ISSUE_SPAWN_MISSING, -1, -1);
  else if (!spawn_ok(m))
    add_issue(r, ISSUE_SPAWN_SOLID, (int)m->spawn.x, (int)m->spawn.y);
}

/**
 * @brief Floor height of an open cell
 *
 * @param m map
 * @param x column
 * @param y row
 * @return height
 */
static float floor_of(const tiled_map_t *m, int x, int y) {
  return m->defs[m->cells[y * m->width + x]].floor;
}

/**
 * @brief Whether a step between two cells is allowed
 *
 * @param m map
 * @param x from column
 * @param y from row
 * @param nx to column
 * @param ny to row
 * @return true when walkable
 */
static bool step_ok(const tiled_map_t *m, int x, int y, int nx, int ny) {
  return open_cell(m, nx, ny) &&
         floor_of(m, nx, ny) - floor_of(m, x, y) <= STEP;
}

/**
 * @brief Queue one neighbor from a cell in direction d
 *
 * @param m map
 * @param x column
 * @param y row
 * @param d direction index
 * @param seen visited flags
 * @param queue queue
 * @param tail queue end
 * @return none
 */
static void visit(const tiled_map_t *m, int x, int y, int d, bool *seen,
                  int *queue, int *tail) {
  int nx = x + DIRS[d][0], ny = y + DIRS[d][1];
  if (!step_ok(m, x, y, nx, ny) || seen[ny * m->width + nx])
    return;
  seen[ny * m->width + nx] = true, queue[(*tail)++] = ny * m->width + nx;
}

/**
 * @brief Queue every walkable neighbor of a cell
 *
 * @param m map
 * @param cell cell index
 * @param seen visited flags
 * @param queue queue
 * @param tail queue end
 * @return new queue end
 */
static int push_neighbors(const tiled_map_t *m, int cell, bool *seen,
                          int *queue, int tail) {
  int x = cell % m->width, y = cell / m->width;
  for (int d = 0; d < 4; ++d)
    visit(m, x, y, d, seen, queue, &tail);
  return tail;
}

/**
 * @brief Flood the walkable cells from a start
 *
 * @param m map
 * @param start start cell index
 * @param seen visited flags, updated
 * @return none
 */
static void flood(const tiled_map_t *m, int start, bool *seen) {
  int queue[MAP_MAX], head = 0, tail = 0;
  seen[start] = true, queue[tail++] = start;
  while (head < tail)
    tail = push_neighbors(m, queue[head++], seen, queue, tail);
}

/**
 * @brief Report the first open cell that was not reached
 *
 * @param m map
 * @param r report
 * @param seen reached cells
 * @return none
 */
static void report_unreached(const tiled_map_t *m, report_t *r,
                             const bool *seen) {
  for (int i = 0; i < m->width * m->height; ++i)
    if (open_cell(m, i % m->width, i / m->width) && !seen[i]) {
      add_issue(r, ISSUE_UNREACHABLE, i % m->width, i / m->width);
      return;
    }
}

/**
 * @brief Report the first open cell the spawn cannot reach
 *
 * @param m map
 * @param r report
 * @return none
 */
static void check_reach(const tiled_map_t *m, report_t *r) {
  bool seen[MAP_MAX] = {0};
  flood(m, (int)m->spawn.y * m->width + (int)m->spawn.x, seen);
  report_unreached(m, r, seen);
}

/**
 * @brief Whether any sector has a tag
 *
 * @param m map
 * @param tag tag to look for
 * @return true when found
 */
static bool tag_exists(const tiled_map_t *m, int tag) {
  for (int id = 1; id < m->def_count; ++id)
    if (m->defined[id] && m->defs[id].tag == tag)
      return true;
  return false;
}

/**
 * @brief Check that every linedef tag names a sector
 *
 * @param m map
 * @param r report
 * @return none
 */
static void check_tags(const tiled_map_t *m, report_t *r) {
  for (int i = 0; i < m->line_count; ++i) {
    const linedef_t *l = &m->lines[i];
    if (l->tag != 0 && !tag_exists(m, l->tag))
      add_issue(r, ISSUE_TAG, (int)floorf(l->a.x), (int)floorf(l->a.y));
  }
}

/**
 * @brief Check the object layers
 *
 * @param m map
 * @param r report
 * @return none
 */
static void check_objects(const tiled_map_t *m, report_t *r) {
  check_things(m, r);
  check_tags(m, r);
  if (m->dropped > 0)
    add_issue(r, ISSUE_DROPPED, -1, -1);
}

/**
 * @brief Run every rule that reads cells or objects
 *
 * @param m map
 * @param r report
 * @return none
 */
static void check_content(const tiled_map_t *m, report_t *r) {
  check_cells(m, r);
  check_objects(m, r);
  check_spawn(m, r);
  if (spawn_ok(m))
    check_reach(m, r);
}

void validate_map(const tiled_map_t *m, report_t *r) {
  r->count = 0;
  if (check_load(m, r) && check_header(m, r))
    check_content(m, r);
}

bool report_ok(const report_t *r) { return r->count == 0; }

const char *issue_name(issue_kind_t k) {
  if (k < 0 || k >= ISSUE_KINDS)
    return "?";
  return NAMES[k];
}
```

```c
// src/game.c
#include "game.h"
#include "tiledmap.h"
#include "validate.h"
#include "textfile.h"
#include "raylib.h"

// Map file, relative to the lesson folder.
#define MAP_PATH "assets/sample.json"
// Maximum file size.
#define TEXT_MAX 262144
// Cell size on screen.
#define CELL 40

// Map and its text.
static tiled_map_t map;
static char text[TEXT_MAX];
// Validation result.
static report_t report;
// Whether the error was injected.
static bool injected;

/**
 * @brief Read, load and validate the map, a missing file counts as empty text
 *
 * @param none
 * @return none
 */
static void load(void) {
  if (file_read(MAP_PATH, text, sizeof(text)) < 0)
    text[0] = '\0';
  tiled_load(&map, text);
  injected = false;
  validate_map(&map, &report);
}

/**
 * @brief Reload or inject one error
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_R))
    load();
  if (IsKeyPressed(KEY_X) && !injected && map.width > 0)
    map.cells[0] = 9, injected = true, validate_map(&map, &report);
}

/**
 * @brief Draw the sector grid
 *
 * @param none
 * @return none
 */
static void draw_map(void) {
  for (int y = 0; y < map.height; ++y)
    for (int x = 0; x < map.width; ++x) {
      int id = map.cells[y * map.width + x];
      Color c = id == 0 ? DARKGRAY : (tiled_defined(&map, id) ? SKYBLUE : RED);
      DrawRectangle(x * CELL, y * CELL, CELL, CELL, c);
    }
}

/**
 * @brief Draw the validation report
 *
 * @param none
 * @return none
 */
static void draw_report(void) {
  Color c = report_ok(&report) ? DARKGREEN : RED;
  DrawText(report_ok(&report) ? "map ok" : "map has issues", 10, 10, 20, c);
  for (int i = 0; i < report.count; ++i)
    DrawText(TextFormat("%s at %d,%d", issue_name(report.list[i].kind),
                        report.list[i].x, report.list[i].y),
             10, 40 + i * 18, 16, DARKGRAY);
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
  draw_report();
  DrawText("X: inject error  R: reload  Esc quit", 10, SCREEN_H - 24, 16, GRAY);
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
    update_keys();
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x63: Validation");
  load();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x63-map-validation
make run
```

Press `X`: cell (0,0) turns red and the report gains `undefined at 0,0`. Press `R` to clear it.

## Line by line

### `add_issue`

Bounds check and append. The report is capped; a map with 100 errors shows 16 and still counts as invalid.

### `check_load`

The results of `tiled_load` are in the order of its checks, so `m->error > TILED_LAYER` means "the layers were read". Otherwise one `ISSUE_LOAD` is all there is to say.

### `check_header`

Positive dimensions and a grid within capacity, tested with a division as in `0x61`. On failure the validator returns early - every other rule indexes cells.

### `check_cell`

Skip solid; undefined sector; then heights. `else if` because an undefined sector has no meaningful heights.

### `check_cells`

Every cell, row by row.

### `check_things`

Bounds per thing.

### `tag_exists`, `check_tags` and `check_objects`

For every linedef with a tag, look through the defined sectors for the same tag. The issue is placed at the cell where the line starts.

### `spawn_ok` and `check_spawn`

Missing, or outside or in a wall. `spawn_ok` answers the question once, and both `check_spawn` and `check_content` use the answer.

### `open_cell`, `floor_of`, `step_ok`

The same walkability rule as the player: open, defined, and a floor step within 1.1.

### `visit`, `push_neighbors`, `flood`

BFS from the spawn. Each cell queued once, `seen` marks on enqueue, and the queue is a plain array bounded by `MAP_MAX`.

### `check_reach`

Flood, then report the first open unvisited cell. One issue is enough to say "the map is disconnected" without listing every cell.

### `validate_map`

Reset, load, header, then the content: cells, objects, spawn and, when `spawn_ok` agrees, reach.

### `report_ok` and `issue_name`

The trivial queries with bounds checks.

### The demo

`load` reads and validates, and turns a missing file into empty text, which the loader refuses; `update_keys` injects an undefined sector or reloads; `draw_map` colors cells - red for undefined; `draw_report` prints the issues.

## Under the hood

- **Warnings versus errors.** Some issues should block the game (no spawn) and others only warn (unreachable secret). The report could carry a severity; this lesson treats all as issues and leaves the policy to the caller.
- **Validation in the pipeline.** A level editor, a CI step, or the game's startup can all run the same rules. Shipping games validate content in a build step.
- **Linting.** Static checkers for assets are linters - the same idea as `scripts/check.py` for code.
- **Invariants.** Each rule is an invariant the rest of the engine assumes. Checking them once up front is cheaper than defending everywhere.
- **Fuzzing.** Feeding random or mutated maps to the loader and validator (under ASan) is the natural extension - the `0x22` fuzz exercise.
- **Reachability nuances.** The flood uses the player's step limit; flying enemies, lifts or teleports would change the graph. Validation encodes the game's rules.
- **Reporting quality.** A good report says what, where and ideally why. Coordinates and kinds are the minimum.
- **Performance.** The flood is O(cells); validation is trivial next to building geometry.

## Testing

`make test` runs `tests/validate_test.c` against the real `validate.c`:

- a clean 2x2 map reports nothing
- an undefined sector is reported
- a ceiling at floor level is reported
- a missing spawn and a spawn in a wall are each reported
- a thing outside the grid is reported
- a walled-off open cell is reported unreachable
- a fully broken map stops at `ISSUE_MAX`
- names are bounded
- a spawn far outside the grid is reported, and the flood does not run
- a sector id below the highest one still needs its own definition
- a linedef tag that no sector has is reported
- a refused map gives one `not loaded`, and an overflowing size is caught
- dropped objects are reported

The unreachable test is the one that exercises the flood: without it the BFS could silently visit nothing and still pass.

## Common mistakes

- **Validating after building geometry.** Crash first.
- **Stopping at the first issue.** You want the full list.
- **Reading cells before checking the size.**
- **Flooding from an invalid spawn.**
- **Treating solid cells as unreachable.** They are not meant to be visited.
- **Unbounded reports.** Cap them.
- **No step limit in the flood.** It disagrees with the player.
- **Silent failure.** Return or display the report.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The window says `map ok` in green, and `X` turns it into `undefined at 0,0`.
- Rename `assets/sample.json` and press `R`: the report says `not loaded`. Rename it back and press `R` again.
- Change the linedef's tag in `sample.json` to 9 and press `R`: the report says `tag at 5,3`.
- You can explain why the flood must not start from a spawn outside the grid.
- `make test` passes.

## Exercises

1. Add severity levels (error, warning).
2. Validate that every thing type is known.
3. Report two `player_start` things in one map.
4. Fuzz the loader and validator under ASan.
5. Report all unreachable regions, not only the first.
6. Validate the map from the command line before packaging (`0x3E`).
7. Add a fix-it mode that suggests repairs.
8. Draw the reachable flood as a color overlay in the demo.

## Answers

1. Add a function `issue_severity(kind)` that returns a warning for `ISSUE_UNREACHABLE`, `ISSUE_TAG` and `ISSUE_DROPPED` and an error for the rest. The game starts when there are no errors.
2. Keep a table of known prefixes such as `enemy_`, `item_` and `light_`, and compare each `type` with `strncmp`. Add an `ISSUE_TYPE`.
3. Let `handle_thing` in the loader count starts, and report when the count is above 1. Without the check, the last one in the file wins.
4. Copy a good map text, change one random byte with a seeded generator, load and validate, and repeat 10,000 times. Build with `-fsanitize=address,undefined`, and print the seed when it stops.
5. After the first unreached cell, flood again from there with the same `seen` array, then continue the search. Each new flood is one region.
6. Write a `main` that takes a file name, prints the report and returns 1 when there are issues. `make` stops at a program that returns 1, so a bad map can not be packed.
7. Give every kind a sentence, for example "add a sector_defs object with this id" for `undefined`, and print it below the issue.
8. Make `seen` visible outside `check_reach`, for example as a field of the report, and draw a half-transparent green square over each visited cell.

## What you learned

- Map data needs validation before the engine trusts it.
- Structural checks belong in the loader; quality checks in a separate pass.
- A bounded report collects every issue with kind and location instead of stopping at the first.
- Each rule is an invariant the engine relies on.
- Reachability is a flood fill from the spawn using the same walkability rules as the player.
- Good reports name the problem and where it is.

## Next

[Lesson 0x64 - Entity Spawning](chapter-0x64-entity-spawning.md): turning map objects into live entities.
