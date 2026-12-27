# Lesson 0x33 - Spatial Hash

> **Before you start:** [Lesson 0x32 - Scene Graph](chapter-0x32-scene-graph.md)
>
> **Goal:** find neighbors without comparing every pair. Insert points into a hashed grid of chained buckets, query only the cells that overlap a radius, and draw links between nearby dots.
>
> **Files:** [`lessons/0x33-spatial-hash/`](../lessons/0x33-spatial-hash/)

Controls: `Esc` exits. The demo shows 400 moving points with a line between every pair closer than 36 pixels.

By the end you will be able to explain broad phase vs narrow phase, why a grid beats all-pairs, how hashing maps unbounded coordinates into a fixed table, why a distance check is still required, and how cell size trades memory for work.

## What you need

- Lesson `0x32` finished
- `clang-format` for the format check

## The all-pairs problem

To find every pair of objects that might collide, the naive method is:

```c
for (i = 0; i < n; ++i)
  for (k = i + 1; k < n; ++k)
    if (close(a[i], a[k])) collide(a[i], a[k]);
```

That is `n(n-1)/2` checks:

| n | pairs |
| --- | --- |
| 100 | 4,950 |
| 1,000 | 499,500 |
| 10,000 | 49,995,000 |
| 100,000 | 4,999,950,000 |

Doubling the objects quadruples the work. At 60 FPS a big scene cannot afford it.

Most pairs are far apart, and checking them is wasted. **Broad phase** cheaply rejects almost everything; **narrow phase** does the expensive exact test on the few survivors.

```
all objects -> broad phase (spatial hash) -> few candidate pairs -> narrow phase (distance, shapes)
```

## The grid idea

Divide space into square cells. Put each object in the cell containing its position. To find neighbors within radius `r`, inspect only the cells overlapping the square `[x-r, x+r] x [y-r, y+r]`.

```
+----+----+----+----+
|    |  o | o  |    |
+----+----+----+----+
|  o |  * |    |    |   * = query point, r spans 3x3 cells
+----+----+----+----+
|    |    |  o |    |
+----+----+----+----+
```

Instead of `n` objects to check, you check the handful in a few cells. Expected cost is O(k) for `k` nearby objects, plus the fixed cells scanned.

## Hashing unbounded coordinates

A grid array works only for a bounded world. A game world can be negative and huge. The fix: hash the cell coordinates into a fixed table.

```c
unsigned h = (unsigned)cx * 73856093u ^ (unsigned)cy * 19349663u;
int bucket = (int)(h & SPATIAL_MASK);
```

Large primes spread coordinates so neighboring cells land in different buckets, and the mask (for a power-of-two size) keeps the index in range. Unsigned arithmetic avoids signed overflow, which is undefined.

**Different cells can hash to the same bucket.** That is a collision, and it is why the query still checks the real distance - the hash only narrows the candidates.

## Buckets by chaining

Each bucket is a linked list stored in arrays, with no allocation:

```c
int head[SPATIAL_CELLS]; // first item per bucket
int next[SPATIAL_MAX];  // next item in its bucket
```

Insertion is at the head:

```c
s->next[s->count] = s->head[b];
s->head[b] = s->count++;
```

```
head[7] -> 12 -> 4 -> -1
```

This is an intrusive list: the link lives beside the data, indices are the "pointers", and there is no allocator. The order within a bucket is LIFO - which matters if you assume query results come out sorted by distance.

## Insert, query, rebuild

- **Insert:** floor the position to a cell, hash it, push onto the bucket. O(1).
- **Query:** for each cell in the radius box, scan its bucket, reject items farther than `r` (squared distance), append ids. The result order is bucket order, not distance order.
- **Rebuild:** moving objects must be removed and reinserted, or the whole hash rebuilt each frame. Rebuilding 400 items is trivial; a persistent hash would need a remove operation that searches its bucket. This demo rebuilds every frame.

## Cell size

The cell size is a tuning parameter:

- Cells much larger than the radius: every query scans one huge bucket - close to all-pairs.
- Cells much smaller: a query touches many cells, mostly empty.
- Cell size near the query radius: a query touches about 3x3 to 4x4 cells, each with a few objects.

`SPATIAL_CELL` is 32 and the radius is 36, so queries cover 3-4 cells per axis.

## Alternatives

| Structure | Strength | Weakness |
| --- | --- | --- |
| uniform grid | simple, fast when density is even | bad with wildly varying density |
| spatial hash | unbounded world, fixed memory | collisions, tuning cell size |
| quadtree | adapts to density | pointer overhead, rebuild cost |
| k-d tree | good for nearest-neighbor | rebuild when objects move |
| BVH | standard for ray tracing and big scenes | construction cost |
| sweep and prune | cheap for few moving boxes | degrades in dense areas |

The hash is the simplest thing that works for a moving 2D world - which is why engines start there.

## The demo

400 dots move and wrap around the window. Each frame:

1. Clear the hash and insert every dot.
2. For each dot, query within 36 pixels.
3. Draw a line to each neighbor with a higher id (so each pair is drawn once).

The HUD shows the point count and how many links were drawn. Without the hash that would be 79,800 distance checks; with it, a few thousand.

## New words

| Word | Meaning |
| --- | --- |
| broad phase | cheap rejection before exact tests |
| narrow phase | the exact collision test |
| spatial hash | hashed grid of buckets |
| bucket | list of items sharing a hash value |
| chaining | resolving collisions with a linked list |
| intrusive list | links stored beside the data |
| hash collision | different cells mapping to one bucket |
| cell size | grid resolution in world units |
| rebuild | reinsert everything after movement |

## The code

```
src/
  main.c      <- entry point
  game.c      <- dots, links and drawing
  game.h
  spatial.c   <- hashing, buckets and queries
  spatial.h
tests/
  spatial_test.c <- empty, one, far, negative, radius, max, capacity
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
// src/spatial.h
#ifndef SPATIAL_H
#define SPATIAL_H

#include "raylib.h"
#include <stdbool.h>

// Maximum stored items.
#define SPATIAL_MAX 1024
// Number of hash buckets, a power of two.
#define SPATIAL_CELLS 256
// Bucket index mask.
#define SPATIAL_MASK (SPATIAL_CELLS - 1)
// Size of one hash cell in world units.
#define SPATIAL_CELL 32.0f

/**
 * @brief Hash buckets with chained items
 */
typedef struct {
  int head[SPATIAL_CELLS];  // First item per bucket, -1 when empty.
  int next[SPATIAL_MAX];    // Next item in the bucket, -1 at the end.
  int id[SPATIAL_MAX];      // Caller id per item.
  Vector2 pos[SPATIAL_MAX]; // Position per item.
  int stamp[SPATIAL_MAX];   // Last query that saw each item.
  int query;                // Query counter.
  int count;                // Items stored.
} spatial_t;

/**
 * @brief Empty the hash
 *
 * @param s hash
 * @return none
 */
void spatial_init(spatial_t *s);

/**
 * @brief Drop every item but keep the structure
 *
 * @param s hash
 * @return none
 */
void spatial_clear(spatial_t *s);

/**
 * @brief Store one item
 *
 * @param s hash
 * @param id caller id
 * @param pos world position
 * @return false when full
 */
bool spatial_insert(spatial_t *s, int id, Vector2 pos);

/**
 * @brief Collect items within a radius
 *
 * @param s hash
 * @param pos query center
 * @param radius search radius in world units
 * @param out receives the ids
 * @param max capacity of out
 * @return number of ids written
 */
int spatial_query(spatial_t *s, Vector2 pos, float radius, int *out, int max);

#endif // SPATIAL_H
```

```c
// src/spatial.c
#include "spatial.h"
#include <math.h>
#include <string.h>

/**
 * @brief Bucket for a grid cell
 *
 * @param cx cell x
 * @param cy cell y
 * @return bucket index
 */
static int hash_cell(int cx, int cy) {
  unsigned h = (unsigned)cx * 73856093u ^ (unsigned)cy * 19349663u;
  return (int)(h & SPATIAL_MASK);
}

/**
 * @brief Bucket for a world position
 *
 * @param pos position
 * @return bucket index
 */
static int cell_of(Vector2 pos) {
  int cx = (int)floorf(pos.x / SPATIAL_CELL);
  int cy = (int)floorf(pos.y / SPATIAL_CELL);
  return hash_cell(cx, cy);
}

/**
 * @brief Squared distance between two points
 *
 * @param a first point
 * @param b second point
 * @return squared distance
 */
static float dist2(Vector2 a, Vector2 b) {
  float dx = a.x - b.x, dy = a.y - b.y;
  return dx * dx + dy * dy;
}

void spatial_init(spatial_t *s) {
  s->count = 0, s->query = 0;
  memset(s->stamp, 0, sizeof(s->stamp));
  for (int i = 0; i < SPATIAL_CELLS; ++i)
    s->head[i] = -1;
}

void spatial_clear(spatial_t *s) { spatial_init(s); }

bool spatial_insert(spatial_t *s, int id, Vector2 pos) {
  if (s->count >= SPATIAL_MAX)
    return false;
  s->id[s->count] = id, s->pos[s->count] = pos;
  int b = cell_of(pos);
  s->next[s->count] = s->head[b], s->head[b] = s->count++;
  return true;
}

/**
 * @brief Query context shared by the scan helpers
 */
typedef struct {
  spatial_t *s; // Source hash.
  Vector2 pos;  // Query center.
  float r2;     // Squared radius.
  int *out;     // Result ids.
  int max;      // Result capacity.
  int found;    // Results so far.
} query_t;

/**
 * @brief Scan one bucket
 *
 * @param q query context
 * @param b bucket index
 * @return none
 */
static void scan_bucket(query_t *q, int b) {
  for (int i = q->s->head[b]; i >= 0; i = q->s->next[i])
    if (q->s->stamp[i] != q->s->query && q->found < q->max &&
        dist2(q->s->pos[i], q->pos) <= q->r2) {
      q->s->stamp[i] = q->s->query;
      q->out[q->found++] = q->s->id[i];
    }
}

/**
 * @brief Scan every cell in a rectangle
 *
 * @param q query context
 * @param x0 first cell column
 * @param x1 last cell column
 * @param y0 first cell row
 * @param y1 last cell row
 * @return none
 */
static void scan_cells(query_t *q, int x0, int x1, int y0, int y1) {
  for (int y = y0; y <= y1; ++y)
    for (int x = x0; x <= x1; ++x)
      scan_bucket(q, hash_cell(x, y));
}

/**
 * @brief Cell range covered by a query
 *
 * @param pos center
 * @param radius search radius
 * @param x0 first column
 * @param x1 last column
 * @param y0 first row
 * @param y1 last row
 * @return none
 */
static void cell_range(Vector2 pos, float radius, int *x0, int *x1, int *y0,
                       int *y1) {
  *x0 = (int)floorf((pos.x - radius) / SPATIAL_CELL);
  *x1 = (int)floorf((pos.x + radius) / SPATIAL_CELL);
  *y0 = (int)floorf((pos.y - radius) / SPATIAL_CELL);
  *y1 = (int)floorf((pos.y + radius) / SPATIAL_CELL);
}

int spatial_query(spatial_t *s, Vector2 pos, float radius, int *out, int max) {
  query_t q = {s, pos, radius * radius, out, max, 0};
  int x0, x1, y0, y1;
  ++s->query;
  cell_range(pos, radius, &x0, &x1, &y0, &y1);
  scan_cells(&q, x0, x1, y0, y1);
  return q.found;
}
```

```c
// src/game.c
#include "game.h"
#include "spatial.h"
#include "raylib.h"
#include <math.h>

// Number of moving points.
#define POINTS 400
// Neighbor radius in pixels.
#define RADIUS 36.0f
// Speed range in pixels per second.
#define SPEED 60.0f

/**
 * @brief One moving point
 */
typedef struct {
  Vector2 pos; // Center in screen pixels.
  Vector2 vel; // Velocity in pixels per second.
} dot_t;

// Every point.
static dot_t dots[POINTS];
// Hash rebuilt each frame.
static spatial_t grid;
// Scratch for one query.
static int found[POINTS];
// Links drawn this frame.
static int links;

/**
 * @brief Randomize every point
 *
 * @param none
 * @return none
 */
static void reset(void) {
  for (int i = 0; i < POINTS; ++i)
    dots[i] = (dot_t){{(float)GetRandomValue(0, SCREEN_W),
                       (float)GetRandomValue(0, SCREEN_H)},
                      {(float)GetRandomValue(-SPEED, SPEED),
                       (float)GetRandomValue(-SPEED, SPEED)}};
}

/**
 * @brief Move one point and wrap it around the window
 *
 * @param d point
 * @param dt seconds since the last frame
 * @return none
 */
static void update_dot(dot_t *d, float dt) {
  d->pos.x = fmodf(d->pos.x + d->vel.x * dt + SCREEN_W, SCREEN_W);
  d->pos.y = fmodf(d->pos.y + d->vel.y * dt + SCREEN_H, SCREEN_H);
}

/**
 * @brief Refill the hash with every point
 *
 * @param none
 * @return none
 */
static void build_hash(void) {
  spatial_clear(&grid);
  for (int i = 0; i < POINTS; ++i)
    spatial_insert(&grid, i, dots[i].pos);
}

/**
 * @brief Draw links from one point to its later neighbours
 *
 * @param i point index
 * @param n neighbors found
 * @return number of links drawn
 */
static int link_from(int i, int n) {
  int made = 0;
  for (int k = 0; k < n; ++k)
    if (found[k] > i)
      DrawLineV(dots[i].pos, dots[found[k]].pos, LIGHTGRAY), ++made;
  return made;
}

/**
 * @brief Query every point and draw its links
 *
 * @param none
 * @return none
 */
static void draw_links(void) {
  links = 0;
  for (int i = 0; i < POINTS; ++i) {
    int n = spatial_query(&grid, dots[i].pos, RADIUS, found, POINTS);
    links += link_from(i, n);
  }
}

/**
 * @brief Draw every point
 *
 * @param none
 * @return none
 */
static void draw_dots(void) {
  for (int i = 0; i < POINTS; ++i)
    DrawCircleV(dots[i].pos, 2.0f, MAROON);
}

/**
 * @brief Draw the counts and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("points %d   links %d", POINTS, links), 10, 10, 16,
           DARKGRAY);
  DrawText("Esc: quit", 10, 30, 16, GRAY);
}

/**
 * @brief Advance the points and rebuild the hash
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  for (int i = 0; i < POINTS; ++i)
    update_dot(&dots[i], dt);
  build_hash();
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
  draw_links();
  draw_dots();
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
 * @brief Open the window and fill the hash
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x33: Spatial Hash");
  spatial_init(&grid);
  reset();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x33-spatial-hash
make run
```

The number of links hovers around 850. A naive check would test all 79,800 pairs to find those same few hundred.

Where does 850 come from? Each dot looks at a circle of radius 36, an area of `3.14 * 36 * 36 = 4,070` pixels. The window has 360,000, so a circle covers about 1.1% of it and holds about 4.5 of the 399 other dots. 400 dots times 4.5, divided by 2 because each pair is seen from both ends, is about 900. Dots near the window's edge see less, because their circle hangs outside, which brings it down to about 850.

## Line by line

### `hash_cell`

Two large odd primes XORed and masked. XOR mixes the two coordinates; the mask wraps to the table size. Unsigned arithmetic is defined even when it overflows.

### `cell_of`

`floorf(pos / CELL)` gives the cell index, and flooring (not truncating) is what makes negative coordinates correct: `-0.5` floors to cell `-1`, while a cast would give `0`.

### `dist2`

Squared distance - no `sqrt`, and comparison against `radius²` preserves ordering.

### `spatial_init` and `spatial_clear`

Reset the count, the query counter and the stamps to 0, and every head to `-1`. The ids, positions and links are left stale; `count` defines what is live. The stamps must be cleared together with the query counter: a leftover stamp of 5 would hide its item from the fifth query of the next frame.

### `spatial_insert`

Capacity check, store the id and position at the next free index, hash the position, link the new index at the bucket head, increment. The post-increment in the last line uses the old count as both the link source and the new head.

### `query_t`

The query state bundled so helpers take one pointer: source, center, squared radius, output, capacity, and how many are already found.

### `scan_bucket`

Walk the bucket chain, check capacity, test the true distance, append the id. The distance check is the narrow phase that rejects hash collisions. Each item also carries the last query that saw it: two different cells can hash to the same bucket, and a query spanning both would otherwise count an item twice. The stamp makes each item count once per query.

### `scan_cells`

Every cell in the rectangle, hashed and scanned. The double loop is the broad-phase coverage.

### `spatial_query`

Bump the query counter, build the context, compute the cell range with `floorf` on both sides, scan, return the count. The source is non-const because the query writes the stamps. Result order is bucket traversal order - LIFO within a bucket - not distance order.

### `update_dot`

Add velocity times `dt`, add the window size, and `fmodf` to wrap into `[0, size)`. The `+ SCREEN` keeps the argument positive so the remainder is positive.

### `build_hash`, `draw_links`, `link_from`

Clear and reinsert every frame. For each dot, query and draw links only to higher ids so each pair is drawn once. The `found` scratch array is reused per query.

## Under the hood

- **Expected complexity.** Insert is O(1). A query scans the cells covering the radius - a constant - and each bucket's chain. With a good hash and balanced density that is O(1 + k) for k results. The worst case, everything in one bucket, is O(n) per query.
- **The hash is only a filter.** Two objects in the same bucket may be far apart; the distance test is mandatory. A hash returning a superset is correct; one returning a subset is not.
- **Cell size tuning.** Too big means long chains; too small means many empty cells. Matching the query radius is the usual starting point.
- **Negative coordinates.** `floorf` for cells and unsigned hashing for the index - two separate places where signedness matters.
- **Rebuilding.** Moving objects invalidate their bucket. Clear-and-reinsert is O(n) and simple; a remove operation would need to find the item's bucket and unlink it from a singly linked list.
- **Memory.** 256 heads (1 KB), plus 1024 items x 20 bytes (4 for the link, 4 for the id, 8 for the position, 4 for the stamp) = 20 KB - about 21 KB in total, fixed, no allocation, which is why the structure is embeddable.
- **Broad phase in real engines.** Physics engines use exactly this to produce candidate pairs, then test boxes and shapes. Rendering uses similar grids for culling.
- **Order and determinism.** Bucket chains are LIFO and depend on insertion order, so query results are unordered. Sort them if a system is order-sensitive.
- **Other dimensions.** The same scheme works in 3D with three coordinates hashed together, and a cell size matched to the collision radius.

## Testing

`make test` runs `tests/spatial_test.c` against the real `spatial.c`:

- an empty hash finds nothing
- an inserted item is found at its position
- distant items are not returned
- negative coordinates work
- the radius is exact, not the cell size (a point 40 away is excluded from a 25 radius)
- the result capacity is respected
- insertion stops at `SPATIAL_MAX`
- for 500 scattered points and three radii, every query finds exactly as many points as a slow loop over all of them

The radius test first failed because it assumed results came out in distance order. They come out in bucket order - the chain is LIFO - so the test now checks the set, not the order. That is a real property of the structure worth knowing.

The last test is the strongest. A slow loop with no cells and no hashing is too short to hide a bug, so it plays the referee. Delete the stamp check from `scan_bucket` and this test fails: with 256 buckets and queries that cover around 100 cells, two cells of one query often share a bucket, and its items would be counted twice.

## Common mistakes

- **No distance check after hashing.** Collisions return wrong neighbors.
- **Truncating instead of flooring cell coordinates.** Negative positions land in the wrong cell.
- **Signed overflow in the hash.** Use unsigned.
- **Forgetting to clear before rebuilding.** Old items linger, duplicates appear.
- **Assuming result order.** It is bucket order.
- **A cell size far from the radius.** Performance collapses either way.
- **Hashing only `x`.** All rows collide.
- **Querying too few cells.** The box must cover `pos ± radius` in both axes.
- **Keeping pointers into buckets across inserts.** Indices shift.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make run` shows 400 moving dots with lines between close ones, and a link count around 850.
- Delete the stamp check in `scan_bucket`, run `make test`, and see it fail. Put it back.
- `make test` passes, including the comparison with the slow loop at three radii.
- You can say what happens to item 1,025: `spatial_insert` returns false.

## Exercises

1. Add `spatial_remove` and avoid rebuilding every frame.
2. Count how many distance checks the hash performs versus all-pairs, and show both in the HUD.
3. Tune `SPATIAL_CELL` and plot the link count / query cost trade-off.
4. Use the hash to detect colliding circles and resolve overlaps.
5. Build a 3D version for the walkable room in `0x1E`.
6. Replace the hash with a uniform grid over a bounded world and compare.
7. Add a quadtree and compare query times.
8. Use the hash for bullet-vs-enemy broad phase.

## Answers

1. Unlink the item from its bucket's chain: walk from the head until the entry before it is found, and point that entry past it. Put the slot on a free list. An item that stays in its cell needs no change at all, and most do.
2. Count one for every distance test in `scan_bucket`. All pairs would be 79,800 for 400 dots. The hash tests more than the links it finds, because the cells cover a square and not a circle, and because buckets are shared.
3. Small cells mean many buckets to visit, large ones mean many items per bucket. A cell near the query radius is a good start: 32 here, with a radius of 36. Measure 16, 32, 64 and 128.
4. Query with twice the radius, so no touching neighbor is missed. When two overlap by d, push each away by d / 2 along the line between them. Handle each pair once: only when the other id is larger.
5. Add z to the cell and a third large number to the hash. A query then covers up to 27 cells instead of 9 when the radius is not larger than a cell. In a flat room the 2D version on x and z is enough.
6. With 800x450 pixels and cells of 32 you need 25 x 15 = 375 cells, one list each. There are no collisions and no stamps. The hash is better when the world has no fixed size.
7. A quadtree splits a square into four when it holds too many items. It wins when items crowd in some places and others are empty. With evenly spread points, the hash is usually faster, because it has no tree to walk.
8. Insert the enemies, then query around each bullet with the sum of the radii. A fast bullet moves far in one frame, so query around the middle of its path with half the path's length added, and test the path itself afterwards.

## What you learned

- All-pairs neighbor checks are O(n²) and untenable for thousands of objects.
- Broad phase rejects cheaply; narrow phase tests exactly.
- A spatial hash maps unbounded cell coordinates into a fixed bucket table.
- Collisions are expected, so the distance test remains.
- Chained buckets in arrays give O(1) insert with no allocation.
- Query cost is bounded by cell size, density and the number of results.
- Moving objects require rebuilding or removal and reinsertion.

## Next

[Lesson 0x34 - State Machine](chapter-0x34-state-machine.md): data-driven states and transitions for AI and menus.
