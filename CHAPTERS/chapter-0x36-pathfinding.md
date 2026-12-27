# Lesson 0x36 - Pathfinding

> **Before you start:** [Lesson 0x35 - Behavior Tree](chapter-0x35-behavior-tree.md)
>
> **Goal:** flood a grid with distances from a start cell, then reconstruct the shortest path to any reachable goal by walking downhill from it. Breadth-first search, a queue, and a distance field that doubles as an AI map.
>
> **Files:** [`lessons/0x36-pathfinding/`](../lessons/0x36-pathfinding/)

Controls: arrow keys move the player one cell, the mouse picks the goal, `Esc` exits.

By the end you will be able to explain breadth-first search, why a FIFO queue produces shortest paths, what a distance field is, how to reconstruct a path, and where Dijkstra and A* fit.

## What you need

- Lesson `0x35` finished
- `clang-format` for the format check

## Pathfinding as graph search

A grid is a graph: each walkable cell is a node, and each shared edge is a connection. Finding a path is searching that graph.

Three classic searches:

- **BFS** (breadth-first): explore in rings of distance 1, 2, 3... Shortest path when every step costs the same.
- **Dijkstra**: always expand the cheapest-so-far node. Shortest path with arbitrary non-negative costs.
- **A***: Dijkstra plus a heuristic estimating the distance to the goal. Explores less, still optimal if the heuristic never overestimates.

For a uniform grid, BFS is enough - and it produces something more useful than one path.

## Breadth-first search

```
queue = [start], dist[start] = 0
while queue not empty:
  cell = pop front
  for each walkable neighbor with dist == -1:
    dist[neighbor] = dist[cell] + 1
    push neighbor
```

The queue is FIFO, so cells leave in the order they were discovered: all distance 0, then all distance 1, then 2... like ripples in water. The first time a cell is reached is therefore along a shortest path, and it is marked so it is never revisited.

```
dist after flooding from the center:

  4 3 4
  3 2 3
  2 1 2
  1 0 1
  2 1 2
```

For a 20x12 grid that is at most 240 visits - linear in the cells, regardless of path length.

## The distance field

The result is not a single path but a **field**: every reachable cell knows its distance to the start.

```
field.dist[y * width + x] = steps, or -1
```

That is valuable beyond one route:

- **Chasing:** a monster moves to any neighbor with a smaller distance - it follows the gradient toward the player without ever planning a path.
- **Flow fields:** for many agents toward one goal, compute the field once and let all of them follow it.
- **Influence maps:** distance to a threat, a resource or a light.
- **Reachability:** `dist >= 0` answers "can I get there?" in O(1).

## Reconstructing a path

Begin at the goal and keep stepping to a neighbor whose distance is one less, until the distance is zero. That is the start, because only the start has distance zero.

```c
int n = route_len(f, goal, max);
int i = goal.y * f->width + goal.x;
for (int k = n - 1; k >= 0; --k)
  out[k] = cell_at(f, i), i = next_cell(f, i, k - 1);
return n;
```

We walk from the goal to the start, but the player wants the list from start to goal. So we fill `out` from its last place to its first, and the list comes out the right way around with no reversing step.

**Why not walk from the start?** It looks natural: stand at 0, step to a 1, then to a 2, and so on. It does not work. Here is the test map with distances from the start `S`:

```
#####        # # # # #
#S..#        # 0 1 2 #
#.#.#        # 1 # 3 #
#G..#        # 2 3 4 #
#####        # # # # #
```

The goal `G` is 2 steps away, straight down. Walking *up* the numbers from `S`, the first step can go right or down, because both cells hold a 1. Go right, take the next 2, and after two steps you are in the top right corner. The numbers were followed perfectly and the path ends in the wrong place, because climbing away from the start leads to *every* cell, not to yours.

Walking *down* from the goal has no such choice to get wrong. `G` holds a 2, a neighbor holds a 1, and one of that cell's neighbors holds the 0. Every way down ends at the start.

## Bounds, walls and capacity

Every cell access is guarded: outside the grid is solid, walls are solid, and `dist >= 0` marks already-visited. The grid must fit `PATH_MAX` cells, which is 4,096 or 64 by 64. A larger one is refused, and a path longer than the output array is refused rather than overflowed - the same capacity discipline as always.

## A* in one paragraph

BFS explores equally in all directions. A* picks the next cell with the smallest `dist + heuristic`, where the heuristic (Manhattan distance on a 4-neighbor grid) estimates the remaining cost. With an admissible heuristic - never overestimating - the first time the goal is expanded, the path is optimal. It explores fewer cells because it leans toward the goal. It needs a priority queue instead of a plain queue, which is why this lesson starts with BFS.

## The demo

The heat map colors each reachable cell by distance. The player floods the field, and the mouse selects a goal: the shortest path is drawn through the cells. The walls are the same `#`/`.` rows used in `0x1E`, so the two lessons fit together.

## New words

| Word | Meaning |
| --- | --- |
| graph search | exploring nodes connected by edges |
| BFS | explore by rings, shortest in unweighted graphs |
| queue | first-in, first-out list |
| distance field | distance from the start for every cell |
| frontier | the cells queued but not expanded |
| reconstruction | walking back from the goal to the start |
| reachable | distance not -1 |
| Dijkstra | cheapest-first search with costs |
| A* | Dijkstra plus a goal heuristic |
| admissible | a heuristic that never overestimates |
| flow field | shared distance field for many agents |
| navmesh | polygon representation of walkable space |

## The code

```
src/
  main.c      <- entry point
  game.c      <- level, heat map and path drawing
  game.h
  path.c      <- flood, route and the queue
  path.h
tests/
  path_test.c <- distances, route, unreachable, same cell, small output,
                  solid start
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
// src/path.h
#ifndef PATH_H
#define PATH_H

#include <stdbool.h>

// Maximum cells in one grid: 64 by 64, for example.
#define PATH_MAX 4096

/**
 * @brief A grid of cells, '#' solid
 */
typedef struct {
  int width;               // Columns.
  int height;              // Rows.
  const char *const *rows; // Row strings.
} grid_t;

/**
 * @brief One cell coordinate
 */
typedef struct {
  int x; // Column.
  int y; // Row.
} cell_t;

/**
 * @brief Distance field from one start cell
 */
typedef struct {
  int dist[PATH_MAX]; // Steps from start, -1 unreachable.
  int width;          // Columns.
  int height;         // Rows.
} field_t;

/**
 * @brief Flood the distance field from a start cell
 *
 * A grid with more than PATH_MAX cells is refused: the field comes back
 * empty, 0 by 0, and has no route to anywhere.
 *
 * @param f field
 * @param g grid
 * @param start start cell
 * @return none
 */
void path_field(field_t *f, const grid_t *g, cell_t start);

/**
 * @brief Build a shortest path to a goal cell
 *
 * @param f field
 * @param goal goal cell
 * @param out receives the cells from start to goal
 * @param max capacity of out
 * @return number of cells written, 0 when unreachable or too long
 */
int path_route(const field_t *f, cell_t goal, cell_t *out, int max);

#endif // PATH_H
```

```c
// src/path.c
#include "path.h"

// Breadth-first queue of cell indices.
static int queue[PATH_MAX];

/**
 * @brief Whether a cell can be entered
 *
 * @param g grid
 * @param x column
 * @param y row
 * @return true when inside and not solid
 */
static bool walkable(const grid_t *g, int x, int y) {
  if (x < 0 || y < 0 || x >= g->width || y >= g->height)
    return false;
  return g->rows[y][x] != '#';
}

/**
 * @brief Whether a grid has cells and fits the distance array
 *
 * @param g grid
 * @return true when every cell has a place
 */
static bool fits(const grid_t *g) {
  return g->width > 0 && g->height > 0 && g->width <= PATH_MAX / g->height;
}

/**
 * @brief Copy the size and mark every cell unreached
 *
 * @param f field
 * @param g grid
 * @return none
 */
static void field_reset(field_t *f, const grid_t *g) {
  bool ok = fits(g);
  f->width = ok ? g->width : 0, f->height = ok ? g->height : 0;
  for (int i = 0; i < f->width * f->height; ++i)
    f->dist[i] = -1;
}

/**
 * @brief Queue one neighbor at a distance
 *
 * @param f field
 * @param g grid
 * @param x column
 * @param y row
 * @param d distance
 * @param tail queue end
 * @return none
 */
static void visit_at(field_t *f, const grid_t *g, int x, int y, int d,
                     int *tail) {
  if (!walkable(g, x, y) || f->dist[y * g->width + x] >= 0)
    return;
  f->dist[y * g->width + x] = d;
  queue[(*tail)++] = y * g->width + x;
}

/**
 * @brief Queue every walkable neighbor of a cell
 *
 * @param f field
 * @param g grid
 * @param i cell index
 * @param tail queue end
 * @return none
 */
static void visit(field_t *f, const grid_t *g, int i, int *tail) {
  int x = i % g->width, y = i / g->width, d = f->dist[i] + 1;
  visit_at(f, g, x + 1, y, d, tail);
  visit_at(f, g, x - 1, y, d, tail);
  visit_at(f, g, x, y + 1, d, tail);
  visit_at(f, g, x, y - 1, d, tail);
}

/**
 * @brief Put the start cell in the queue
 *
 * @param f field
 * @param g grid
 * @param start start cell
 * @param tail queue end
 * @return false when the start is inside a wall
 */
static bool seed(field_t *f, const grid_t *g, cell_t start, int *tail) {
  int i = start.y * g->width + start.x;
  if (!walkable(g, start.x, start.y))
    return false;
  f->dist[i] = 0;
  queue[(*tail)++] = i;
  return true;
}

void path_field(field_t *f, const grid_t *g, cell_t start) {
  field_reset(f, g);
  int head = 0, tail = 0;
  if (!fits(g) || !seed(f, g, start, &tail))
    return;
  while (head < tail)
    visit(f, g, queue[head++], &tail);
}

/**
 * @brief The neighbor above or below with a wanted distance
 *
 * @param f field
 * @param i current cell
 * @param d distance wanted
 * @return neighbor index
 */
static int next_vertical(const field_t *f, int i, int d) {
  if (i / f->width > 0 && f->dist[i - f->width] == d)
    return i - f->width;
  return i + f->width;
}

/**
 * @brief The neighbor with a wanted distance
 *
 * @param f field
 * @param i current cell
 * @param d distance wanted
 * @return neighbor index
 */
static int next_cell(const field_t *f, int i, int d) {
  int x = i % f->width;
  if (x > 0 && f->dist[i - 1] == d)
    return i - 1;
  if (x + 1 < f->width && f->dist[i + 1] == d)
    return i + 1;
  return next_vertical(f, i, d);
}

/**
 * @brief Length of the path to a goal, 0 when invalid
 *
 * @param f field
 * @param goal goal cell
 * @param max capacity
 * @return cells including both ends
 */
static int route_len(const field_t *f, cell_t goal, int max) {
  if (goal.x < 0 || goal.y < 0 || goal.x >= f->width || goal.y >= f->height)
    return 0;
  int d = f->dist[goal.y * f->width + goal.x];
  return d >= 0 && d < max ? d + 1 : 0;
}

/**
 * @brief Turn an index back into a column and a row
 *
 * @param f field
 * @param i cell index
 * @return cell
 */
static cell_t cell_at(const field_t *f, int i) {
  return (cell_t){i % f->width, i / f->width};
}

int path_route(const field_t *f, cell_t goal, cell_t *out, int max) {
  int n = route_len(f, goal, max);
  int i = goal.y * f->width + goal.x;
  for (int k = n - 1; k >= 0; --k)
    out[k] = cell_at(f, i), i = next_cell(f, i, k - 1);
  return n;
}
```

```c
// src/game.c
#include "game.h"
#include "path.h"
#include "raylib.h"

// Cell size in pixels.
#define CELL 36

// The level: '#' is solid, '.' is walkable.
static const char *const LEVEL[] = {
    "####################", "#..................#", "#.##.#####.###.###.#",
    "#....#.......#.....#", "#.##.#.#####.#.###.#", "#.#..#.....#.#...#.#",
    "#.#.####.#.#.###.#.#", "#...#....#.#.....#.#", "###.#.####.#####.#.#",
    "#.....#..........#.#", "#.###############..#", "####################",
};
// Grid over the level.
static const grid_t grid = {20, 12, LEVEL};
// Distance field from the player.
static field_t field;
// Player cell.
static cell_t player = {1, 1};
// Length of the drawn path.
static int path_len;

/**
 * @brief Whether a cell can be entered
 *
 * @param x column
 * @param y row
 * @return true when inside and walkable
 */
static bool free_cell(int x, int y) {
  if (x < 0 || y < 0 || x >= grid.width || y >= grid.height)
    return false;
  return grid.rows[y][x] != '#';
}

/**
 * @brief Move the player one cell when possible
 *
 * @param dx column step
 * @param dy row step
 * @return none
 */
static void move_player(int dx, int dy) {
  int x = player.x + dx, y = player.y + dy;
  if (free_cell(x, y))
    player = (cell_t){x, y};
}

/**
 * @brief Read the arrow keys and recompute the field
 *
 * @param none
 * @return none
 */
static void update(void) {
  int dx = (int)(IsKeyPressed(KEY_RIGHT) - IsKeyPressed(KEY_LEFT));
  int dy = (int)(IsKeyPressed(KEY_DOWN) - IsKeyPressed(KEY_UP));
  move_player(dx, dy);
  path_field(&field, &grid, player);
}

/**
 * @brief Color for a distance
 *
 * @param d distance, -1 unreachable
 * @return fill color
 */
static Color heat(int d) {
  if (d < 0)
    return RAYWHITE;
  float k = (float)(d % 12) / 12.0f;
  return (Color){(unsigned char)(80.0f + 140.0f * k), 120,
                 (unsigned char)(200.0f - 120.0f * k), 255};
}

/**
 * @brief Draw the distance heat map
 *
 * @param none
 * @return none
 */
static void draw_heat(void) {
  for (int y = 0; y < grid.height; ++y)
    for (int x = 0; x < grid.width; ++x)
      DrawRectangle(x * CELL, y * CELL, CELL, CELL,
                    heat(field.dist[y * grid.width + x]));
}

/**
 * @brief Draw the solid cells
 *
 * @param none
 * @return none
 */
static void draw_walls(void) {
  for (int y = 0; y < grid.height; ++y)
    for (int x = 0; x < grid.width; ++x)
      if (grid.rows[y][x] == '#')
        DrawRectangle(x * CELL, y * CELL, CELL, CELL, DARKGRAY);
}

/**
 * @brief Center of a cell in pixels
 *
 * @param c cell
 * @return center
 */
static Vector2 center(cell_t c) {
  return (Vector2){c.x * CELL + CELL / 2.0f, c.y * CELL + CELL / 2.0f};
}

/**
 * @brief Draw the shortest path from the player to the mouse cell
 *
 * @param none
 * @return none
 */
static void draw_path(void) {
  cell_t path[PATH_MAX];
  Vector2 m = GetMousePosition();
  cell_t goal = {(int)m.x / CELL, (int)m.y / CELL};
  path_len = path_route(&field, goal, path, PATH_MAX);
  for (int i = 1; i < path_len; ++i)
    DrawLineV(center(path[i - 1]), center(path[i]), MAROON);
}

/**
 * @brief Draw the player
 *
 * @param none
 * @return none
 */
static void draw_player(void) {
  DrawCircleV(center(player), CELL / 3.0f, MAROON);
}

/**
 * @brief Draw the heat, walls, path and player
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  draw_heat();
  draw_walls();
  draw_path();
  draw_player();
}

/**
 * @brief Draw the path length and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawRectangle(0, 0, 320, 28, (Color){0, 0, 0, 120});
  DrawText(TextFormat("path %d   arrows move   Esc quit", path_len), 8, 6, 16,
           WHITE);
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
  draw_scene();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x36: Pathfinding");
  path_field(&field, &grid, player);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x36-pathfinding
make run
```

Move the player with the arrows: the heat map re-floods. Hover the mouse over any reachable cell to see the shortest path drawn to it.

## Line by line

### `walkable`

Bounds first, then the wall character. Outside is not walkable - the same rule as `0x1E`'s collision.

### `fits` and `field_reset`

`fits` asks whether every cell has a place in the array. It divides instead of multiplying: `width <= 4096 / height` gives the same answer as `width * height <= 4096`, and cannot overflow when the numbers are absurdly large.

`field_reset` copies the size and fills the used part of the distance array with `-1`. A grid that does not fit gives a field of 0 by 0, so every goal is outside of it and no route exists. A 65 by 64 grid has 4,160 cells; searching it anyway would write 64 numbers past the end of the array.

### `visit_at`

The core of BFS: if the neighbor is walkable and unvisited, set its distance and queue it. Marking on enqueue (not dequeue) is what keeps each cell from being queued twice.

### `visit`

Queues the four neighbors at `dist + 1`. The current cell's distance is already known.

### `seed`

Rejects a start inside a wall (everything stays `-1`), otherwise sets distance 0 and queues it.

### `path_field`

Reset, stop when the grid does not fit or the start is a wall, then drain the queue: pop the front and expand it. Head and tail indices are the simplest FIFO - no wraparound needed because each cell is queued once and tail ≤ cells.

### `next_cell`

Checks the four neighbors for the wanted distance. When walking downhill, any neighbor with the right number works, because all of them lead to the start. The order (left, right, up, down) decides which of several equally short paths you get.

### `route_len`

Validates the goal against the field, reads its distance, and returns the number of cells (`distance + 1`) only if it fits the output.

### `path_route`

Walk from the goal toward decreasing distance, writing cells from the back of `out` to the front. For the map above, `n` is 3: `out[2]` is the goal (1,3), `out[1]` is (1,2) and `out[0]` is the start (1,1). If `route_len` returned 0, the loop does nothing. On the very last turn `next_cell` is asked for distance -1 and its answer is thrown away.

### The game

`update` moves the player and re-floods. `draw_heat` colors by distance (`% 12` creates bands), `draw_walls` paints the solids, `draw_path` reconstructs to the mouse cell, `draw_player` marks the start. `draw_hud` reports the path length.

## Under the hood

- **BFS is optimal for unweighted graphs.** The first visit is via the fewest edges, because the queue processes by layers. With weighted edges that argument fails, and you need Dijkstra.
- **Complexity.** O(cells) for the flood - each cell is queued once and each edge examined once. Memory is one distance per cell plus the queue.
- **The field is reusable.** One flood serves every goal, every chasing agent and every reachability query. That is why flow fields power crowds.
- **Reconstruction direction.** The numbers measure distance from the start, so they lead back to the start from anywhere. To walk forward by following numbers, flood from the goal instead; that is exactly how a crowd of monsters follows one field to the player.
- **Tie-breaking.** Neighbor order decides which of several equal paths is returned. Deterministic order gives reproducible paths.
- **Diagonal movement** needs costs (Dijkstra/A*) and a corner-cutting rule; BFS cannot express `sqrt(2)`.
- **Navmeshes** model walkable space as convex polygons, far fewer nodes than a grid and better paths; grids are simpler to build and debug.
- **Hierarchical pathfinding** clusters large maps, plans on the cluster graph, then refines - for huge worlds.
- **Dynamic obstacles.** The field is recomputed when the player moves; a moving obstacle would need a dirty region or an incremental search.
- **Path smoothing.** Grid paths zig-zag; line-of-sight checks and string pulling turn them into natural lines.
- **A* and heuristics.** Manhattan distance is admissible on a 4-neighbor grid; Euclidean is for 8-neighbor free movement. An inadmissible heuristic is faster and may not be optimal.

## Testing

`make test` runs `tests/path_test.c` against the real `path.c`:

- distances are steps over walkable cells, and the wall is `-1`
- a route starts at the player, ends at the goal, and every consecutive pair is adjacent
- unreachable and out-of-bounds goals give no route
- a goal on the start cell is a one-cell route
- an output smaller than the path is refused
- a start inside a wall floods nothing
- every open cell reaches every other open cell, on the walled map and on an open 4x4 map: right start, right goal, one step at a time, never through a wall
- a 64x64 grid fits exactly, and a 64x65 grid is refused

The every-pair test is the important one. A single example can pass by luck: walking uphill from (1,1) happens to end at (3,3), because that corner is the farthest cell and all numbers lead there. Of the 64 start and goal pairs on this map, 24 fail with that method. When the input is small enough, test all of it.

## Common mistakes

- **Marking visited on dequeue.** Cells get queued several times.
- **Using a stack instead of a queue.** Depth-first search, not shortest.
- **Not resetting distances.** The previous flood's values corrupt the next.
- **Trusting the goal's distance as the path length.** It is distance + 1 cells.
- **Writing past the output.** Check capacity first.
- **Reading rows past their length.** Rows must match the declared width.
- **Using BFS with weighted edges.** It ignores cost.
- **Following the numbers uphill.** From the start they lead everywhere; from the goal they lead to the start.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Move the mouse over the map: the path always ends in the cell under it and never crosses a wall.
- Move the player next to a wall: the colors behind the wall show the longer way around.
- `make test` passes; it tries every start and goal on two small maps.
- You can say why the path is built from the goal: only the numbers going down lead to one place.

## Exercises

1. Implement A* with a binary heap and compare the cells visited.
2. Add 8-neighbor movement with diagonal costs.
3. Draw arrows pointing down the distance gradient.
4. Make an enemy that chases the player by following the field.
5. Add moving obstacles and recompute only the affected region.
6. Smooth the path with line-of-sight checks.
7. Compute a flow field for 100 agents and measure.
8. Load the grid from the Tiled map in `0x1B`.

## Answers

1. Take the cell with the smallest `steps so far + distance left`, where the distance left is columns apart plus rows apart. Count the cells taken out. On an open map A* visits far fewer; in a maze the two come close. Both must give the same path length.
2. Use Dijkstra with a cost of 10 for straight and 14 for diagonal steps, which is close to 1 and 1.41. Refuse a diagonal when one of the two cells beside it is a wall, or the player squeezes through corners.
3. For each reachable cell find the neighbor with a smaller distance and draw a short line towards it. Every arrow then leads to the player, from anywhere.
4. The enemy moves to a neighbor whose distance is one less than its own. It needs no path. Flood again only when the player enters another cell.
5. Flooding everything again is the honest start: 240 cells take microseconds. For a real update, cells behind a new wall must be cleared first and then filled again from their border. Compare your result with a full flood in a test.
6. From the first cell, look ahead for the farthest cell that can be reached in a straight line without touching a wall. Go there and repeat. Test the whole width of the player, not only its center.
7. Flood once from the goal and let all 100 agents read it. The cost is one flood plus 100 lookups. With one search per agent it would be 100 floods, about 100 times the work.
8. Read the wall layer and build one string per row, with `#` where the tile number is not 0. The strings must live as long as the grid, because `grid_t` only points to them.

## What you learned

- A grid is a graph, and pathfinding is graph search.
- BFS with a FIFO queue explores in rings and gives shortest paths when all steps cost the same.
- The result is a distance field, useful for chasing, reachability and many-agent flow.
- Reconstructing a path means stepping to neighbors with decreasing distance, from the goal back to the start, while filling the list from its end.
- Every cell access needs bounds and visited checks, and the output needs a capacity.
- Dijkstra and A* extend BFS to weighted edges and goal-directed search.

## Next

[Lesson 0x37 - Particles](chapter-0x37-particles.md): pools of short-lived effects, updated and drawn in bulk.
