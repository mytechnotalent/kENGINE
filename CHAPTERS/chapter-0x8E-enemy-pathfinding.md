# Lesson 0x8E - Enemy Pathfinding

> **Before you start:** [Lesson 0x8D - Enemy State Machine](chapter-0x8D-enemy-state-machine.md)
>
> **Goal:** make the enemy walk around walls. The breadth-first search from `0x36` fills a grid with distances from the player, and a new small module, `chase`, turns them into steps: look at the four neighbors and enter the one that is one step closer. A walker with a timer moves the enemy at its own pace. The demo shows a maze, the distances as numbers, and the enemy coming for you.
>
> **Files:** [`lessons/0x8E-enemy-pathfinding/`](../lessons/0x8E-enemy-pathfinding/)

Controls: `WASD` moves the player, `Esc` exits.

By the end you will be able to explain why one distance field serves every enemy, how a neighbor test replaces a stored path, what a wall and an unreachable cell read, and why a step needs a timer.

## What you need

- Lessons `0x36` (pathfinding) and `0x8D` (enemy state machine) finished
- `clang-format` for the format check

## The field from `0x36`, turned around

`0x36` searched from the start of a route and then walked back from the goal to list the cells. That list is right for one unit and one order. An enemy that hunts you needs something else: you move all the time, so a list is old after one step.

The trick is to start the search **at the player**. Breadth-first search, BFS for short, visits the grid in waves: first the start with distance 0, then its neighbors with 1, then theirs with 2. After `path_field(&field, &MAZE, player.at)` every open cell knows how many steps it is away from the player. No enemy appears in that call, so one field serves one enemy or fifty.

The module `path` is copied from `0x36` without a change. This lesson adds only what is new.

## Reading the field

```c
int chase_dist(const field_t *f, cell_t c) {
  if (c.x < 0 || c.y < 0 || c.x >= f->width || c.y >= f->height)
    return -1;
  return f->dist[c.y * f->width + c.x];
}
```

A cell outside the grid answers -1. Inside, the field itself holds -1 for a wall and for a cell the wave never reached, for example a room without a door. So -1 always means "no way from here", and the caller needs one test instead of three.

## One step closer

```c
static cell_t neighbor(cell_t c, int i) {
  return (cell_t){c.x + DIRS[i].x, c.y + DIRS[i].y};
}

cell_t chase_next(const field_t *f, cell_t from) {
  int d = chase_dist(f, from);
  for (int i = 0; d > 0 && i < 4; ++i)
    if (chase_dist(f, neighbor(from, i)) == d - 1)
      return neighbor(from, i);
  return from;
}
```

If a cell has distance 13, a neighbor with distance 12 must exist, because the wave came from there. Entering it, and then the one with 11, and so on, leads to the player on a shortest way. Nobody ever stored that way.

- Often two neighbors are equally good. The order of `DIRS` decides: left, right, up, down. Any fixed order is fine; a changing one would make the enemy tremble.
- At the player `d` is 0, and in a sealed cell it is -1. In both cases `d > 0` is false, the loop does not run, and the enemy stays.
- Diagonal steps are not in the list, so the enemy never cuts a corner.

## A step takes time

The field says where to go, not how fast. A `walker_t` is a cell and a wait:

```c
void walker_tick(walker_t *w, float dt) { w->wait = fmaxf(0.0f, w->wait - dt); }

bool walker_step(walker_t *w, cell_t to, float period) {
  if (w->wait > 0.0f || (to.x == w->at.x && to.y == w->at.y))
    return false;
  w->at = to;
  w->wait = period;
  return true;
}

bool walker_step(walker_t *w, cell_t to, float period) {
  if (w->wait > 0.0f || (to.x == w->at.x && to.y == w->at.y))
    return false;
  w->at = to;
  w->wait = period;
  return true;
}
```

`walker_tick` counts the wait down on every fixed step. `walker_step` moves only when it is over, and then sets it again. The player waits 0.12 seconds between two cells, the enemy 0.3. The player makes about 8 cells per second and the enemy about 3, so you can get away.

Without the wait both would move one cell per step of the clock: 60 cells per second. The maze is 8 cells wide inside; the enemy would cross it in 0.13 seconds.

## The demo

```c
static void move_player(void) {
  cell_t to = wanted_cell();
  walker_tick(&player, TICK_DT);
  if (maze_open(to) && walker_step(&player, to, PLAYER_STEP))
    path_field(&field, &MAZE, player.at);
}

static void move_enemy(void) {
  walker_tick(&enemy, TICK_DT);
  walker_step(&enemy, chase_next(&field, enemy.at), ENEMY_STEP);
}
```

The field changes only when the player enters another cell, so `path_field` runs only then. The enemy asks `chase_next` whenever its wait is over. At the start it stands 13 steps away, at 0.3 seconds each: if you do not move, it reaches you in about 3.6 seconds, since the first step comes at once.

## New words

| Word | Meaning |
| --- | --- |
| BFS | breadth-first search, visiting a grid in waves |
| distance field | a grid that holds the number of steps to a target |
| wave | all cells at the same distance |
| neighbor | one of the four cells that share an edge |
| unreachable | a cell the wave never enters |
| tie-breaker | the rule that picks between two equally good options |
| walker | a cell position with a timer between steps |
| period | the time between two steps |

## The code

```
src/
  main.c      <- entry point
  game.c      <- player, enemy and drawing
  game.h
  chase.c     <- next step and walker
  chase.h
  maze.c      <- the grid of the demo
  maze.h
  path.c      <- the BFS, reused from 0x36
  path.h
  ticker.c    <- the fixed-step clock, reused from 0x0B
  ticker.h
tests/
  chase_test.c <- dist, unreachable, next, stay, walker, demo maze
```

`path` and `ticker` are the modules from their lessons and are not repeated here.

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
// src/chase.h
#ifndef CHASE_H
#define CHASE_H

#include "path.h"
#include <stdbool.h>

/**
 * @brief Something that walks from cell to cell
 */
typedef struct {
  cell_t at;  // Current cell.
  float wait; // Seconds until the next step is allowed.
} walker_t;

/**
 * @brief Distance from a cell to the field's start
 *
 * @param f field
 * @param c cell
 * @return steps, -1 when solid, unreachable or outside
 */
int chase_dist(const field_t *f, cell_t c);

/**
 * @brief Next cell on a shortest way to the field's start
 *
 * @param f field
 * @param from current cell
 * @return neighbor one step closer, or the same cell when there is none
 */
cell_t chase_next(const field_t *f, cell_t from);

/**
 * @brief Count down a walker's wait
 *
 * @param w walker
 * @param dt seconds
 * @return none
 */
void walker_tick(walker_t *w, float dt);

/**
 * @brief Step to a cell when the wait is over
 *
 * @param w walker
 * @param to cell to enter
 * @param period seconds to wait after the step
 * @return true when the walker moved
 */
bool walker_step(walker_t *w, cell_t to, float period);

#endif // CHASE_H
```

```c
// src/chase.c
#include "chase.h"
#include <math.h>

// The four neighbors in the order they are tried.
static const cell_t DIRS[4] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};

int chase_dist(const field_t *f, cell_t c) {
  if (c.x < 0 || c.y < 0 || c.x >= f->width || c.y >= f->height)
    return -1;
  return f->dist[c.y * f->width + c.x];
}

/**
 * @brief One of the four neighbors of a cell
 *
 * @param c cell
 * @param i direction, 0 to 3
 * @return neighbor cell, possibly outside the grid
 */
static cell_t neighbor(cell_t c, int i) {
  return (cell_t){c.x + DIRS[i].x, c.y + DIRS[i].y};
}

cell_t chase_next(const field_t *f, cell_t from) {
  int d = chase_dist(f, from);
  for (int i = 0; d > 0 && i < 4; ++i)
    if (chase_dist(f, neighbor(from, i)) == d - 1)
      return neighbor(from, i);
  return from;
}

void walker_tick(walker_t *w, float dt) { w->wait = fmaxf(0.0f, w->wait - dt); }

bool walker_step(walker_t *w, cell_t to, float period) {
  if (w->wait > 0.0f || (to.x == w->at.x && to.y == w->at.y))
    return false;
  w->at = to;
  w->wait = period;
  return true;
}
```

```c
// src/maze.h
#ifndef MAZE_H
#define MAZE_H

#include "path.h"
#include <stdbool.h>

// Maze size in cells.
#define MAZE_W 10
#define MAZE_H_CELLS 9
// Where the player and the enemy start.
#define MAZE_PLAYER ((cell_t){1, 1})
#define MAZE_ENEMY ((cell_t){8, 7})

/**
 * @brief The maze as a grid for path_field
 */
extern const grid_t MAZE;

/**
 * @brief Whether a cell can be entered
 *
 * @param c cell
 * @return true when inside and not a wall
 */
bool maze_open(cell_t c);

#endif // MAZE_H
```

```c
// src/maze.c
#include "maze.h"

// '#' is a wall, '.' is floor.
static const char *const ROWS[MAZE_H_CELLS] = {
    "##########", "#........#", "#.####.#.#", "#.#....#.#", "#.#.##.#.#",
    "#.#..#.#.#", "#.####...#", "#........#", "##########"};

const grid_t MAZE = {MAZE_W, MAZE_H_CELLS, ROWS};

bool maze_open(cell_t c) {
  if (c.x < 0 || c.y < 0 || c.x >= MAZE_W || c.y >= MAZE_H_CELLS)
    return false;
  return ROWS[c.y][c.x] != '#';
}
```

```c
// src/game.c
#include "game.h"
#include "chase.h"
#include "maze.h"
#include "ticker.h"
#include "raylib.h"

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Cell size in pixels.
#define CELL 40
// Seconds between two steps of the player and of the enemy.
#define PLAYER_STEP 0.12f
#define ENEMY_STEP 0.3f

// Distances from the player to every cell.
static field_t field;
// The two walkers.
static walker_t player = {MAZE_PLAYER, 0.0f};
static walker_t enemy = {MAZE_ENEMY, 0.0f};

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Cell the held keys ask for
 *
 * @param none
 * @return a neighbor of the player, or its own cell
 */
static cell_t wanted_cell(void) {
  int dx = IsKeyDown(KEY_D) - IsKeyDown(KEY_A);
  int dy = IsKeyDown(KEY_S) - IsKeyDown(KEY_W);
  if (dx != 0)
    dy = 0;
  return (cell_t){player.at.x + dx, player.at.y + dy};
}

/**
 * @brief Step the player and flood a new field when it moved
 *
 * @param none
 * @return none
 */
static void move_player(void) {
  cell_t to = wanted_cell();
  walker_tick(&player, TICK_DT);
  if (maze_open(to) && walker_step(&player, to, PLAYER_STEP))
    path_field(&field, &MAZE, player.at);
}

/**
 * @brief Step the enemy one cell down the field
 *
 * @param none
 * @return none
 */
static void move_enemy(void) {
  walker_tick(&enemy, TICK_DT);
  walker_step(&enemy, chase_next(&field, enemy.at), ENEMY_STEP);
}

/**
 * @brief Advance both walkers by one fixed step
 *
 * @param none
 * @return none
 */
static void tick(void) {
  move_player();
  move_enemy();
}

/**
 * @brief Run the fixed steps this frame owes
 *
 * @param none
 * @return none
 */
static void update(void) {
  int steps = ticker_update(&ticker, GetFrameTime(), MAX_TICKS);
  for (int i = 0; i < steps; ++i)
    tick();
}

/**
 * @brief Draw one maze cell, a wall or its distance
 *
 * @param c cell
 * @return none
 */
static void draw_cell(cell_t c) {
  int x = c.x * CELL, y = c.y * CELL, d = chase_dist(&field, c);
  if (!maze_open(c))
    DrawRectangle(x, y, CELL, CELL, DARKGRAY);
  else if (d >= 0)
    DrawText(TextFormat("%d", d), x + 14, y + 12, 12, GRAY);
}

/**
 * @brief Draw the walls and the distances
 *
 * @param none
 * @return none
 */
static void draw_maze(void) {
  for (int y = 0; y < MAZE_H_CELLS; ++y)
    for (int x = 0; x < MAZE_W; ++x)
      draw_cell((cell_t){x, y});
}

/**
 * @brief Draw one walker as a square in its cell
 *
 * @param c cell
 * @param color fill color
 * @return none
 */
static void draw_walker(cell_t c, Color color) {
  DrawRectangle(c.x * CELL + 8, c.y * CELL + 8, CELL - 16, CELL - 16, color);
}

/**
 * @brief Draw the readings and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("player %d,%d  enemy %d,%d  dist %d", player.at.x,
                      player.at.y, enemy.at.x, enemy.at.y,
                      chase_dist(&field, enemy.at)),
           10, 370, 16, DARKGRAY);
  DrawText("WASD move the player   Esc quit", 10, 390, 16, GRAY);
}

/**
 * @brief Draw the two walkers
 *
 * @param none
 * @return none
 */
static void draw_walkers(void) {
  draw_walker(player.at, DARKBLUE);
  draw_walker(enemy.at, MAROON);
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
  draw_maze();
  draw_walkers();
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

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x8E: Pathfinding");
  path_field(&field, &MAZE, player.at);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x8E-enemy-pathfinding
make run
```

You are the blue square at the upper left. The red one comes from the lower right, around the inner walls. The numbers are the distances to you, and they change with every step you take. Walk around the inner block and watch the enemy change its side.

## Line by line

### `walker_t`

A cell and the seconds until the next step is allowed.

### `chase_dist`

The bounds check, then the stored number.

### `neighbor`

A cell plus one of the four directions. The result may lie outside the grid; `chase_dist` answers -1 for it.

### `chase_next`

The first neighbor whose distance is one less. A worked example from the test: on a 5 by 5 ring with the player at (0,0), cell (4,4) has distance 8. Left of it is (3,4) with 7, so that is the answer.

### `walker_tick` and `walker_step`

Count down, and step when the wait is over. A step into the own cell is refused and costs no time.

### `MAZE` and `maze_open`

The grid as text, one string per row, and the question whether a cell can be entered. `MAZE_PLAYER` and `MAZE_ENEMY` are the start cells. The test checks that both are open: an enemy that starts inside a wall never moves.

### The demo

`wanted_cell` turns the held keys into a neighbor cell, one axis at a time. `move_player` and `move_enemy` step the walkers, `draw_cell` paints a wall or a distance, and `draw_hud` prints both cells and the distance between them.

### The fixed step

`ticker` is the clock from `0x0B`. Every frame hands its `GetFrameTime()` to `ticker_update`, which answers how many steps of 1/60 second are due, and `update` calls `tick` that many times. A frame of 0.034 s gives two steps (2/60 = 0.0333) and keeps the last 0.0007 s for the next frame. After a long stall `MAX_TICKS` stops at five steps and drops the rest, so nothing jumps ahead.

## Under the hood

- **BFS is right for equal steps.** Every step costs 1, so the first wave that reaches a cell comes along a shortest way. Mud or stairs with other costs need Dijkstra's algorithm, which visits the cheapest open cell first.
- **One field, many enemies.** The search is the expensive part, and it runs once. Each enemy then looks at four numbers.
- **When to search again.** Only when the target enters another cell or a wall changes. This maze has 90 cells; on a large level that rule matters.
- **Too large a grid** is refused by `path_field`: it holds at most 4096 cells, and a larger grid gives an empty field. `chase_dist` then answers -1 everywhere, and the enemies stand still instead of reading foreign memory.
- **Smooth walking.** The enemy jumps from cell to cell. `0x8F` uses the center of the next cell as a waypoint and lets the enemy from `0x8D` walk there pixel by pixel.
- **Doors.** A closed door is a wall in the grid. When it opens, search again, and the enemies find the new way. `0x8F` does that too.

## Testing

`make test` runs `tests/chase_test.c` against the real `chase.c`, `maze.c` and `path.c`:

- on a ring around a sealed cell the far corner is 8 steps away
- walls, the sealed cell and cells outside read -1
- the next cell is one step closer, and the left one is tried first
- the target, a wall and a sealed cell stay put
- a walker waits for its period, and a step into its own cell costs nothing
- both start cells of the demo are open
- from the enemy's start, 13 steps lead to the player, all of them on floor

The last test is the core: it plays the chase of the demo without a window.

## Common mistakes

- **Searching from the enemy.** Every enemy then needs its own search.
- **Starting an enemy inside a wall.** Its distance is -1 and it never moves.
- **Moving one cell per frame.** The speed then depends on the monitor.
- **Reading a neighbor without a bounds check.** The cell left of column 0 is the last cell of the row above.
- **Treating -1 as a small distance.** "Take the smallest neighbor" walks into walls. Ask for exactly one less.
- **Changing the order of the directions.** Ties are then decided differently each time.
- **Writing the search again.** It exists and is tested in `0x36`.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Standing still, you are reached in about four seconds.
- The number in your own cell is 0, and it grows by 1 with each cell of the way.
- The enemy never enters a wall.
- Holding a key moves you about eight cells per second.

## Exercises

1. Draw the enemy between its old and its new cell so that it glides.
2. Add a second enemy that uses the same field.
3. Add a door cell that opens on a key press, and search again when it does.
4. Make an enemy flee: it steps to a neighbor that is farther away.
5. Add diagonal steps that never cut a corner.
6. Let the enemy give up when the distance is more than 15.
7. Count how often `path_field` runs per minute, and compare with once per frame.
8. Show the way of the enemy as a line of dots.

## Answers

1. Keep the old cell. The share of the way is `1 - wait / period`; use it in `Vector2Lerp` between the two cell centers.
2. Add a `walker_t` and call `chase_next` with its cell. No second search is needed. Check that the two do not enter the same cell.
3. Keep the rows in a `char` array that can be changed. Replace the `#` by a dot and call `path_field`.
4. Look for a neighbor with `d + 1`. In a dead end there is none, so the enemy stays, which looks like fear.
5. Add four directions. Allow one only when both straight neighbors next to it are open. BFS then counts a diagonal as one step, which is a little too cheap.
6. Before stepping, compare `chase_dist(&field, enemy.at)` with 15 and return when it is larger.
7. Count the calls in a static variable. While you stand still the number does not grow at all; once per frame is 3600 per minute.
8. Start at the enemy and repeat `chase_next` until the distance is 0, drawing a dot in every cell.

## What you learned

- A search that starts at the target gives every cell its distance to it.
- The way is found step by step: enter the neighbor that is one closer.
- -1 covers walls, sealed cells and the outside with one answer.
- A timer turns "where to" into "how fast".
- A tested module is reused, and the new lesson adds only the new part.

## Next

[Lesson 0x8F - Combat and Items Milestone](chapter-0x8F-combat-and-items-milestone.md): block 18 closes with the full combat loop - weapons, enemies, pickups and keys together.
