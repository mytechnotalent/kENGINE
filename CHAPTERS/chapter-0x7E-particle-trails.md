# Lesson 0x7E - Particle Trails

> **Before you start:** [Lesson 0x7D - Particle Shapes](chapter-0x7D-particle-shapes.md)
>
> **Goal:** leave a ribbon behind a moving point. Keep the recent positions in a bounded ring, filter out points too close together, and turn consecutive points into fading segments - oldest dimmest, newest brightest. The ring and segments are tested; the demo is an orbiting (or mouse-driven) point with a tattered maroon trail.
>
> **Files:** [`lessons/0x7E-particle-trails/`](../lessons/0x7E-particle-trails/)

Controls: `M` switches orbit/mouse, `C` clears, `Esc` exits.

By the end you will be able to explain trail storage, why a minimum distance filter matters, how segments get their fade, and how line ribbons differ from textured trail meshes.

## What you need

- Lesson `0x7D` (particle shapes) finished
- `clang-format` for the format check

## A trail is a short history

A particle at one moment is a point; over time it is a path. A trail stores the last N positions and draws between them:

```c
typedef struct {
  Vector2 points[TRAIL_MAX]; // Ring slots.
  int head;                // Oldest slot.
  int count;               // Stored.
} trail_t;
```

The same ring as `0x13`, `0x2B` and `0x79`: push appends (dropping the oldest when full), and `trail_at(i)` maps logical age to a slot, so index 0 is always the oldest.

Bounded memory, O(1) append, oldest-first reads.

## Minimum distance

Recording every frame at any position gives clumps when the point moves slowly and zero-length segments when it stops:

```c
bool trail_push_if(trail_t *t, Vector2 p, float min_dist) {
  if (t->count > 0 && Vector2Distance(trail_at(t, t->count - 1), p) < min_dist)
    return false;
  return trail_push(t, p);
}
```

Reject points too close to the newest one. The first point is always accepted (there is nothing to compare), which the test pins. The effect is a trail that grows with *distance moved*, not with time elapsed, and has no degenerate segments. When the point stands still, the trail stays where it is.

## Segments with fade

```c
int trail_segments(const trail_t *t, seg_t *out, int max) {
  int n = 0;
  for (int i = 1; i < t->count && n < max; ++i)
    out[n++] = (seg_t){trail_at(t, i - 1), trail_at(t, i),
                       (float)i / (float)(t->count - 1)};
  return n;
}
```

`count` points give `count - 1` segments. Segment `i` runs from point `i-1` to point `i`, and its alpha is `i / (count - 1)` - the oldest segment is dim, the newest is 1. That normalized age is what makes a trail read as motion: it fades toward the tail and is solid at the head.

The capacity `max` is respected so a caller with a small buffer gets the first (oldest) segments rather than overflow.

## Drawing

```c
for (int i = 0; i < n; ++i)
  DrawLineEx(segs[i].p0, segs[i].p1, WIDTH * segs[i].alpha,
             Fade(MAROON, segs[i].alpha));
```

Width and alpha both scale with age: the ribbon tapers as it fades. `DrawLineEx` takes a thickness, so each segment is a capsule - good enough for a first ribbon, though joins will show gaps at sharp angles.

The head is drawn as a circle so the newest point reads as the emitter.

## The demo

A point orbits the center at a fixed radius (or follows the mouse with `M`), pushing into the trail each frame with an 8-pixel minimum distance. `C` clears the history. The orbit's curvature makes the fade obvious; the mouse shows how the minimum distance changes the density.

## New words

| Word | Meaning |
| --- | --- |
| trail | history of recent positions |
| ribbon | the strip drawn along a trail |
| segment | the span between two consecutive points |
| minimum distance | filter to drop near-duplicate points |
| taper | shrinking width toward the tail |
| fade | shrinking alpha toward the tail |
| join | where two segments meet |
| miter | the angled join of two thick segments |
| UV along | texture coordinate following the ribbon |
| head | the newest point |

## The code

```
src/
  main.c      <- entry point
  game.c      <- orbiting point and ribbon
  game.h
  trail.c     <- ring, filter and segments
  trail.h
tests/
  trail_test.c <- init, order, overflow, min distance, segments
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
// src/trail.h
#ifndef TRAIL_H
#define TRAIL_H

#include "raylib.h"
#include <stdbool.h>

// Maximum stored points.
#define TRAIL_MAX 16

/**
 * @brief Recent positions of a moving point, oldest first
 */
typedef struct {
  Vector2 points[TRAIL_MAX]; // Ring slots.
  int head;                  // Oldest slot.
  int count;                 // Stored.
} trail_t;

/**
 * @brief One ribbon segment
 */
typedef struct {
  Vector2 p0, p1; // Center line from older to newer.
  float alpha;    // 0 oldest, 1 newest.
} seg_t;

/**
 * @brief Empty the trail
 *
 * @param t trail
 * @return none
 */
void trail_init(trail_t *t);

/**
 * @brief Record a position, dropping the oldest when full
 *
 * @param t trail
 * @param p position
 * @return true always, for symmetry with trail_push_if
 */
bool trail_push(trail_t *t, Vector2 p);

/**
 * @brief Position by age
 *
 * @param t trail
 * @param i 0 is the oldest
 * @return position, zero when out of range
 */
Vector2 trail_at(const trail_t *t, int i);

/**
 * @brief Number of stored points
 *
 * @param t trail
 * @return count
 */
int trail_count(const trail_t *t);

/**
 * @brief Record a position only when it is far enough from the last
 *
 * @param t trail
 * @param p position
 * @param min_dist minimum distance, the first point is always accepted
 * @return true when stored
 */
bool trail_push_if(trail_t *t, Vector2 p, float min_dist);

/**
 * @brief Build the ribbon segments between stored points
 *
 * @param t trail
 * @param out receives the segments, oldest first
 * @param max capacity
 * @return number of segments written
 */
int trail_segments(const trail_t *t, seg_t *out, int max);

#endif // TRAIL_H
```

```c
// src/trail.c
#include "trail.h"
#include "raymath.h"

void trail_init(trail_t *t) {
  t->head = 0;
  t->count = 0;
}

/**
 * @brief Slot for the next point, dropping the oldest when full
 *
 * @param t trail
 * @return slot index
 */
static int next_slot(trail_t *t) {
  if (t->count < TRAIL_MAX)
    return (t->head + t->count++) % TRAIL_MAX;
  int slot = t->head;
  t->head = (t->head + 1) % TRAIL_MAX;
  return slot;
}

bool trail_push(trail_t *t, Vector2 p) {
  t->points[next_slot(t)] = p;
  return true;
}

Vector2 trail_at(const trail_t *t, int i) {
  if (i < 0 || i >= t->count)
    return (Vector2){0};
  return t->points[(t->head + i) % TRAIL_MAX];
}

int trail_count(const trail_t *t) { return t->count; }

bool trail_push_if(trail_t *t, Vector2 p, float min_dist) {
  if (t->count > 0 && Vector2Distance(trail_at(t, t->count - 1), p) < min_dist)
    return false;
  return trail_push(t, p);
}

int trail_segments(const trail_t *t, seg_t *out, int max) {
  int n = 0;
  for (int i = 1; i < t->count && n < max; ++i)
    out[n++] = (seg_t){trail_at(t, i - 1), trail_at(t, i),
                       (float)i / (float)(t->count - 1)};
  return n;
}
```

```c
// src/game.c
#include "game.h"
#include "trail.h"
#include "raylib.h"
#include <math.h>

// Orbit radius and speed for the automatic point.
#define ORBIT 140.0f
#define SPEED 1.4f
// Center of the orbit.
#define CX 400.0f
#define CY 250.0f
// Minimum distance between stored points.
#define MIN_DIST 8.0f
// Ribbon width in pixels.
#define WIDTH 10.0f

// The trail.
static trail_t trail;
// Seconds since start.
static float t;
// Follow the mouse instead of the orbit.
static bool mouse_mode;

/**
 * @brief Position of the moving point
 *
 * @param none
 * @return position
 */
static Vector2 head_pos(void) {
  if (mouse_mode)
    return GetMousePosition();
  return (Vector2){CX + cosf(t * SPEED) * ORBIT, CY + sinf(t * SPEED) * ORBIT};
}

/**
 * @brief Advance time, store the point and read keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  t += GetFrameTime();
  trail_push_if(&trail, head_pos(), MIN_DIST);
  if (IsKeyPressed(KEY_C))
    trail_init(&trail);
  if (IsKeyPressed(KEY_M))
    mouse_mode = !mouse_mode;
}

/**
 * @brief Draw the ribbon segments and the head
 *
 * @param none
 * @return none
 */
static void draw_trail(void) {
  seg_t segs[TRAIL_MAX];
  int n = trail_segments(&trail, segs, TRAIL_MAX);
  for (int i = 0; i < n; ++i)
    DrawLineEx(segs[i].p0, segs[i].p1, WIDTH * segs[i].alpha,
               Fade(MAROON, segs[i].alpha));
  DrawCircleV(head_pos(), 6.0f, DARKBLUE);
}

/**
 * @brief Draw the counters and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("points %d  %s", trail_count(&trail),
                      mouse_mode ? "mouse" : "orbit"),
           10, 10, 16, DARKGRAY);
  DrawText("M: mode  C: clear  Esc quit", 10, 30, 16, GRAY);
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
  draw_trail();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x7E: Trails");
  trail_init(&trail);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x7E-particle-trails
make run
```

Watch the orbiting point drag a tapering, fading ribbon. Press `M` and move the mouse slowly: the minimum distance keeps the trail from clumping.

## Line by line

### `trail_t`

The ring of positions, the oldest slot and the count - same shape as every ring in the book.

### `trail_init`

Empty.

### `next_slot`

The ring's write rule: while not full, the slot after the stored ones and the count grows; when full, overwrite the oldest and advance `head`. One function, both cases.

### `trail_push`

Store at the slot. The bool return exists so callers can treat it like `trail_push_if`.

### `trail_at`

Logical to physical with bounds: index 0 is the oldest.

### `trail_count`

The count.

### `trail_push_if`

Distance from the newest point; reject when too close. The `count > 0` guard makes the first point unconditional.

### `trail_segments`

Consecutive pairs with normalized age as alpha, bounded by `max`.

### The game

`head_pos` computes the orbit or mouse position, `update` stores it and handles keys, `draw_trail` builds the segments and draws each with width and alpha scaled by age, and the head circle anchors it.

## Under the hood

- **Line ribbons versus meshes.** `DrawLineEx` per segment is simple but the joins are separate capsules; a proper ribbon is a triangle strip with miter joins and UVs running along it, drawn as one mesh.
- **Length by points or by time.** A ring of 16 points gives a longer trail the faster the point moves. Slow movement stores a point every 8 pixels, so the trail is about 15 x 8 = 120 pixels long. A fast mouse that jumps 40 pixels per frame stores one point per jump, and the trail is 15 x 40 = 600 pixels long. Storing timestamps instead lets the trail be a fixed duration with points dropped by age.
- **Minimum distance versus fixed timestep.** With a fixed timestep the spacing is roughly constant already; `push_if` is the frame-rate-independent filter.
- **Trails on projectiles** are the same ring attached to a bullet's position history, often drawn additively.
- **Smooth curves.** Catmull-Rom through the stored points would round the polyline into a curve.
- **Performance.** One line per segment for one trail is trivial; thousands of trails want one batched buffer.
- **Memory.** `TRAIL_MAX` points per trail; a bigger history means longer trails but more work per draw.
- **Wrapping.** The ring's logical indexing is what makes `trail_at(0)` the oldest regardless of physical layout - the invariant every ring in the book shares.

## Testing

`make test` runs `tests/trail_test.c` against the real `trail.c`:

- a new trail is empty and index-safe
- positions come out oldest first
- overflow drops the oldest point (20 pushes keep the last 16)
- the minimum distance filter accepts the first, rejects near points and accepts far ones
- segments connect consecutive points, their alpha rises from 0.5 to 1 for three points, and `max` is respected

The overflow test is the one that pins the ring's head arithmetic.

## Common mistakes

- **Indexing physical slots directly.** Use the logical accessor.
- **Advancing head when not full.** The order breaks.
- **No minimum distance.** Clumps and zero-length segments.
- **Alpha increasing toward the tail.** It fades the wrong way.
- **Off-by-one in segment count.** `count - 1`, and zero for fewer than two points.
- **Overflowing the output array.**
- **Reusing the trail across unrelated objects.**

## Checkpoint

Before moving on, check that you can say yes to each line:

- The ribbon is widest and darkest at the blue head.
- In mouse mode a slow movement gives a short ribbon, a fast one a long ribbon.
- `points` never goes above 16.
- `make test` passes.

## Exercises

1. Store timestamps and drop by age.
2. Draw the ribbon as a triangle strip with miter joins.
3. Add UVs along the trail and a texture.
4. Smooth the path with Catmull-Rom.
5. Attach trails to projectiles.
6. Draw trails additively for glow.
7. Vary width by speed.
8. Batch many trails into one buffer.

## Answers

1. Store the time next to each point. Each frame, while the oldest is older than 0.5 seconds, advance `head` and lower `count`.
2. At each point take the direction from the previous to the next point, turn it by 90 degrees, and place one vertex on each side. Two neighbors share these vertices, so there are no gaps.
3. Let u be the distance along the trail divided by the texture length, and v be 0 on one side and 1 on the other.
4. Between points 1 and 2 use `GetSplinePointCatmullRom(p0, p1, p2, p3, k)` for k = 0.25, 0.5 and 0.75.
5. Put a `trail_t` into each projectile, call `trail_init` when it is fired and `trail_push_if` when it moves.
6. Use `BLEND_ADDITIVE` around the loop. Where the ribbon crosses itself it gets brighter.
7. The distance between two points tells the speed: use `WIDTH * alpha * fminf(distance / 20.0f, 1.0f)`.
8. Write the triangles of all trails into one vertex array and draw it once.

## What you learned

- A trail is a bounded ring of recent positions with oldest-first access.
- A minimum distance filter keeps points meaningful and segments non-degenerate.
- Segments connect consecutive points and fade by normalized age.
- Width and alpha can both taper with age for a ribbon look.
- The ring's logical indexing hides its physical wraparound.
- Real ribbons use joined triangle strips; line segments are the readable first version.

## Next

[Lesson 0x7F - Particle Pool Revisit](chapter-0x7F-particle-pool-revisit.md): combining the emitter, shapes and trails into one particle system, the last lesson of block 16.
