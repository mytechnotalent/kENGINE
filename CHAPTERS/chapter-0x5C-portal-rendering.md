# Lesson 0x5C - Portal Rendering

> **Before you start:** [Lesson 0x5B - Sector Elevation](chapter-0x5B-sector-elevation.md)
>
> **Goal:** model the openings that connect sectors and draw a room only where its doorways let you see it. The portal graph gives the rooms that are *connected*; clipping the picture at every doorway gives the rooms that are *visible*, and the demo draws them in first person.
>
> **Files:** [`lessons/0x5C-portal-rendering/`](../lessons/0x5C-portal-rendering/)

Controls: `WASD` walk, left and right arrows turn, `Tab` jumps to the next room, `Esc` exits.

By the end you will be able to explain what a portal is, why connected is not the same as visible, how a doorway narrows the picture for the room behind it, and how a renderer walks from room to room.

## What you need

- Lesson `0x5B` finished
- `clang-format` for the format check

## What a portal is

A **portal** is an opening between two spaces - a doorway, a window, a cave mouth, a mirror. In a sector engine it is the edge where two sectors connect with a gap.

```
+--------+   portal   +--------+
| sector | <========> | sector |
|   0    |  (doorway) |   1    |
+--------+            +--------+
```

Portals matter for two reasons:

- **Rendering:** you can only see sector 1 from sector 0 through the opening. Restricting the draw to what the openings allow is *portal culling*.
- **Effects:** portals are where you can render another view - a mirror, a camera feed, a recursive "portal" like the game of the same name.

This lesson builds the graph, computes both answers, and draws the result. Mirrors and other effects are discussed at the end.

## The portal graph

Nodes are sectors; edges are openings:

```c
typedef struct {
  int a;     // First sector.
  int b;     // Second sector.
  Vector2 p; // One side of the doorway.
  Vector2 q; // The other side.
} portal_t;

typedef struct {
  portal_t list[PORTAL_MAX];
  int count;
} portal_graph_t;
```

Links are two-way - if you can see from 0 to 1 you can see from 1 to 0. `portals_add` validates ids (0..31), rejects self-links (an opening to yourself adds nothing) and caps the list.

## Reachability as a bitmask

With at most 32 sectors, the reachable set is one `unsigned`:

```c
unsigned mask = 1u << start;
```

Then spread it across every link until nothing new appears:

```c
static bool grow(const portal_t *p, unsigned *mask) {
  unsigned a = *mask & (1u << p->a), b = *mask & (1u << p->b);
  if ((a != 0) == (b != 0))
    return false;
  *mask |= a ? 1u << p->b : 1u << p->a;
  return true;
}
```

- If neither end is reachable, or both are, the link adds nothing.
- Otherwise the reachable end pulls in the other.

Repeat passes until a pass changes nothing:

```c
for (int changes = 1; changes > 0;)
  changes = sweep(g, &mask);
```

This is a fixed-point computation, and it terminates because each change sets a bit that was zero and bits only ever turn on - at most 32 changes. Cycles are harmless: once every sector in the loop is set, the links stop changing anything - exactly what the cycle test checks.

BFS (breadth-first search) would do the same job with a queue; the bitmask version is shorter.

Reachable is a cheap first answer: a room that is not connected can never be seen. But a connected room can still be around a corner or behind your back.

## Seeing through a doorway

Lesson `0x58` described the picture as a flat screen 1 unit in front of the eye. Every screen column is a **sideways offset** on it: 0 in the middle, `-0.577` at the left border and `+0.577` at the right one for a 60-degree view.

A map point becomes an offset with one division:

```
ahead    = dot(point - eye, forward)
sideways = dot(point - eye, right)
offset   = sideways / ahead
```

A doorway has two sides, so it covers a **range** of offsets. Example: the eye is at `(1, 2)` and looks along +x. A doorway goes from `(5, 1)` to `(5, 4)`:

```
side 1: ahead 4, sideways -1   ->  offset -0.25
side 2: ahead 4, sideways  2   ->  offset  0.5
range:  -0.25 .. 0.5
```

The room behind the doorway can only appear inside that range. If the picture was already limited to a range, keep the part that lies in both:

```
lo = max(old lo, new lo)
hi = min(old hi, new hi)
visible when lo < hi
```

That is **portal clipping**. Looking through a second doorway narrows the range again, until nothing is left.

A side of the doorway can be behind the eye, for example when you stand next to it. Dividing by a negative distance would put it on the wrong side of the picture. So we first cut the doorway at a line right in front of the eye (`PORTAL_NEAR`) and use the cut point. If both sides are behind the eye, the doorway is invisible.

## Walking through the rooms

```
visit(room, range):
  draw the walls of the room inside the range
  for every other doorway of the room:
    narrow the range to the doorway
    if something is left: visit(room behind it, narrowed range)
```

The function calls itself, which is called **recursion**. The room you stand in is drawn first, with a closed wall where the doorway is. Then the room behind the doorway paints over exactly that part. Nothing else is touched, so no depth buffer is needed.

Three things end the recursion:

- We never go back through the doorway we came from.
- The range becomes empty.
- After `PORTAL_DEPTH` (8) doorways we stop, whatever happens. Rooms can form a circle.

## The demo

Four rooms. Rooms 0, 1 and 2 form a row, joined by two doorways that are not in line. Room 3 has no doorway at all.

The window shows the first-person view. The plan in the corner shows what the module answered:

- **colored:** visible now
- **gray:** reachable, but not in view
- **black:** not connected

At the start you stand in room 0 and look through the doorway into room 1. Room 2 is connected, but the second doorway lies outside the first one's range, so it stays gray. Now hold `A` and walk sideways toward the middle of the room: the two doorways line up, and a pink strip of room 2 appears. `Tab` is the only way into room 3.

## New words

| Word | Meaning |
| --- | --- |
| portal | opening connecting two spaces |
| sector | region with heights (`0x5B`) |
| portal graph | sectors as nodes, openings as edges |
| reachability | sectors connected through any chain |
| offset | sideways position on a screen 1 unit ahead |
| range | part of the picture between two offsets |
| clipping | cutting away what lies outside a range |
| recursion | a function calling itself |
| bitmask | set encoded in the bits of an integer |
| fixed point | repeat until nothing changes |
| portal culling | draw only what openings allow |
| stencil portal | clip the next view with the stencil buffer |
| render-to-texture portal | render the next view into a texture |
| recursion depth | how many portals deep to render |
| PVS | potentially visible set, precomputed visibility |

## The code

```
src/
  main.c      <- entry point
  game.c      <- rooms, player, first-person view and plan
  game.h
  portals.c   <- graph, reachability and clipping
  portals.h
tests/
  portals_test.c <- links, reachability, clipping, visibility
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
// src/portals.h
#ifndef PORTALS_H
#define PORTALS_H

#include "raylib.h"
#include <stdbool.h>

// Maximum sectors addressable by the reach mask.
#define SECTOR_MAX 32
// Maximum links.
#define PORTAL_MAX 32
// Doorways that can be looked through one after the other.
#define PORTAL_DEPTH 8
// Doorways closer to the eye than this are cut off.
#define PORTAL_NEAR 0.0001f

/**
 * @brief A two-way opening between sectors
 */
typedef struct {
  int a;     // First sector.
  int b;     // Second sector.
  Vector2 p; // One side of the doorway.
  Vector2 q; // The other side.
} portal_t;

/**
 * @brief Links between sectors
 */
typedef struct {
  portal_t list[PORTAL_MAX]; // Links.
  int count;                 // Links added.
} portal_graph_t;

/**
 * @brief Empty the graph
 *
 * @param g graph
 * @return none
 */
void portals_init(portal_graph_t *g);

/**
 * @brief Add a two-way opening
 *
 * @param g graph
 * @param a first sector
 * @param b second sector
 * @return false on invalid ids, self-links or a full graph
 */
bool portals_add(portal_graph_t *g, int a, int b);

/**
 * @brief Bitmask of sectors reachable from one
 *
 * Follows links repeatedly, so cycles terminate and every sector
 * connected through any chain of portals is set.
 *
 * @param g graph
 * @param start starting sector
 * @return bitmask, bit i for sector i, 0 when start is invalid
 */
unsigned portals_reach(const portal_graph_t *g, int start);

/**
 * @brief Add a doorway with its place on the map
 *
 * @param g graph
 * @param d both sectors and both sides of the doorway
 * @return false when portals_add refuses the link
 */
bool portals_door(portal_graph_t *g, portal_t d);

/**
 * @brief Where the viewer stands and looks
 */
typedef struct {
  Vector2 eye;     // Position on the map.
  Vector2 forward; // Unit view direction.
} view_t;

/**
 * @brief Part of the picture, as sideways offset at distance 1
 */
typedef struct {
  float lo; // Left border.
  float hi; // Right border.
} range_t;

/**
 * @brief Called for each sector that is seen, near ones first
 */
typedef void (*portal_fn)(int sector, range_t r, void *user);

/**
 * @brief Narrow a range to what is visible through a doorway
 *
 * @param d doorway
 * @param v viewer
 * @param r range, narrowed on success
 * @return false when nothing of the doorway is in the range
 */
bool portal_clip(const portal_t *d, view_t v, range_t *r);

/**
 * @brief Visit every sector that is visible from the viewer
 *
 * A sector seen through two doorways is visited twice, with two ranges.
 *
 * @param g graph
 * @param sector where the viewer stands
 * @param v viewer
 * @param r range of the whole picture
 * @param fn called for each sector and range, may be NULL
 * @param user passed to fn
 * @return bitmask of the visible sectors
 */
unsigned portals_see(const portal_graph_t *g, int sector, view_t v, range_t r,
                     portal_fn fn, void *user);

#endif // PORTALS_H
```

```c
// src/portals.c
#include "portals.h"
#include "raymath.h"
#include <math.h>
#include <stddef.h>

void portals_init(portal_graph_t *g) { g->count = 0; }

bool portals_add(portal_graph_t *g, int a, int b) {
  if (g->count >= PORTAL_MAX || a < 0 || b < 0 || a >= SECTOR_MAX ||
      b >= SECTOR_MAX || a == b)
    return false;
  g->list[g->count++] = (portal_t){a, b, {0, 0}, {0, 0}};
  return true;
}

/**
 * @brief Spread the mask across one link
 *
 * @param p link
 * @param mask reachable set, updated
 * @return true when a new sector was added
 */
static bool grow(const portal_t *p, unsigned *mask) {
  unsigned a = *mask & (1u << p->a), b = *mask & (1u << p->b);
  if ((a != 0) == (b != 0))
    return false;
  *mask |= a ? 1u << p->b : 1u << p->a;
  return true;
}

/**
 * @brief One pass over every link
 *
 * @param g graph
 * @param mask reachable set, updated
 * @return number of sectors added
 */
static int sweep(const portal_graph_t *g, unsigned *mask) {
  int changes = 0;
  for (int i = 0; i < g->count; ++i)
    changes += grow(&g->list[i], mask);
  return changes;
}

unsigned portals_reach(const portal_graph_t *g, int start) {
  if (start < 0 || start >= SECTOR_MAX)
    return 0;
  unsigned mask = 1u << start;
  for (int changes = 1; changes > 0;)
    changes = sweep(g, &mask);
  return mask;
}

bool portals_door(portal_graph_t *g, portal_t d) {
  if (!portals_add(g, d.a, d.b))
    return false;
  g->list[g->count - 1] = d;
  return true;
}

/**
 * @brief Rewrite a map point as sideways offset and distance ahead
 *
 * @param v viewer
 * @param p map point
 * @return x to the right, y straight ahead
 */
static Vector2 to_view(view_t v, Vector2 p) {
  Vector2 d = Vector2Subtract(p, v.eye), right = {-v.forward.y, v.forward.x};
  return (Vector2){Vector2DotProduct(d, right),
                   Vector2DotProduct(d, v.forward)};
}

/**
 * @brief Sideways offset of one doorway side, cut at the near line when behind
 *
 * @param a the side, in view space
 * @param b the other side, in front when a is behind
 * @return offset at distance 1
 */
static float side_offset(Vector2 a, Vector2 b) {
  if (a.y < PORTAL_NEAR)
    a = Vector2Lerp(a, b, (PORTAL_NEAR - a.y) / (b.y - a.y));
  return a.x / a.y;
}

bool portal_clip(const portal_t *d, view_t v, range_t *r) {
  Vector2 a = to_view(v, d->p), b = to_view(v, d->q);
  if (a.y < PORTAL_NEAR && b.y < PORTAL_NEAR)
    return false;
  float s = side_offset(a, b), t = side_offset(b, a);
  *r = (range_t){fmaxf(r->lo, fminf(s, t)), fminf(r->hi, fmaxf(s, t))};
  return r->lo < r->hi;
}

/**
 * @brief What stays the same during one walk through the graph
 */
typedef struct {
  const portal_graph_t *g; // Graph.
  view_t v;                // Viewer.
  portal_fn fn;            // Callback or NULL.
  void *user;              // Passed to fn.
} walk_t;

/**
 * @brief One step of the walk
 */
typedef struct {
  int sector; // Sector being looked at.
  int door;   // Doorway we came through, -1 at the start.
  int depth;  // Doorways passed so far.
  range_t r;  // Visible part of the picture.
} step_t;

/**
 * @brief Step through one doorway if it is visible
 *
 * @param w walk
 * @param s current step, changed to the next one
 * @param i doorway index
 * @return false when this doorway shows nothing
 */
static bool pass(const walk_t *w, step_t *s, int i) {
  const portal_t *d = &w->g->list[i];
  if (i == s->door || (d->a != s->sector && d->b != s->sector))
    return false;
  s->sector = d->a == s->sector ? d->b : d->a;
  s->door = i, ++s->depth;
  return portal_clip(d, w->v, &s->r);
}

// Defined below; look and visit call each other.
static unsigned visit(const walk_t *w, step_t s);

/**
 * @brief Visit whatever is behind one doorway
 *
 * @param w walk
 * @param s current step
 * @param i doorway index
 * @return bitmask of the visible sectors, 0 when nothing shows
 */
static unsigned look(const walk_t *w, step_t s, int i) {
  return pass(w, &s, i) ? visit(w, s) : 0u;
}

/**
 * @brief Visit a sector and everything behind its doorways
 *
 * @param w walk
 * @param s sector and range
 * @return bitmask of the visible sectors
 */
static unsigned visit(const walk_t *w, step_t s) {
  unsigned mask = 1u << s.sector;
  if (w->fn != NULL)
    w->fn(s.sector, s.r, w->user);
  for (int i = 0; i < w->g->count && s.depth < PORTAL_DEPTH; ++i)
    mask |= look(w, s, i);
  return mask;
}

unsigned portals_see(const portal_graph_t *g, int sector, view_t v, range_t r,
                     portal_fn fn, void *user) {
  if (sector < 0 || sector >= SECTOR_MAX)
    return 0;
  walk_t w = {g, v, fn, user};
  return visit(&w, (step_t){sector, -1, 0, r});
}
```

```c
// src/game.c
#include "game.h"
#include "portals.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include <stddef.h>

// Tangent of half the 60 degree field of view.
#define TAN_HALF 0.577350f
// Player speed, turn speed and distance kept from walls.
#define SPEED 3.0f
#define TURN 2.0f
#define RADIUS 0.2f
// Pixels per map unit on the floor plan, and its corner.
#define PLAN 14.0f
#define PLAN_X 10.0f
#define PLAN_Y 34.0f

// Rooms on the floor plan, in map units.
static const Rectangle ROOMS[] = {
    {0, 0, 4, 4}, {4, 0, 4, 4}, {8, 0, 4, 4}, {4, 4, 4, 3}};
// Number of rooms.
#define COUNT (int)(sizeof(ROOMS) / sizeof(ROOMS[0]))
// Wall color of each room.
static const Color PAINT[COUNT] = {BEIGE, SKYBLUE, PINK, LIME};
// Whole picture, from the left to the right border.
static const range_t WHOLE = {-TAN_HALF, TAN_HALF};

// The portal graph.
static portal_graph_t graph;
// The player.
static view_t view = {{1.5f, 3.2f}, {1.0f, 0.0f}};

/**
 * @brief Link the rooms through doorways
 *
 * @param none
 * @return none
 */
static void build(void) {
  portals_init(&graph);
  portals_door(&graph, (portal_t){0, 1, {4, 1.5f}, {4, 2.5f}});
  portals_door(&graph, (portal_t){1, 2, {8, 2.5f}, {8, 3.5f}});
}

/**
 * @brief Room containing a point
 *
 * @param p map position
 * @return room index, or -1 outside
 */
static int room_at(Vector2 p) {
  for (int i = 0; i < COUNT; ++i)
    if (CheckCollisionPointRec(p, ROOMS[i]))
      return i;
  return -1;
}

/**
 * @brief Floor of a doorway, without the space next to its posts
 *
 * @param d doorway, p above q on the plan
 * @return area on the map
 */
static Rectangle door_area(const portal_t *d) {
  return (Rectangle){d->p.x - RADIUS, d->p.y + RADIUS, 2 * RADIUS,
                     d->q.y - d->p.y - 2 * RADIUS};
}

/**
 * @brief Whether a point is inside a doorway, away from its posts
 *
 * @param p map position
 * @return true in a doorway
 */
static bool in_door(Vector2 p) {
  for (int i = 0; i < graph.count; ++i)
    if (CheckCollisionPointRec(p, door_area(&graph.list[i])))
      return true;
  return false;
}

/**
 * @brief Floor of a room, without the space next to its walls
 *
 * @param r room
 * @return area on the map
 */
static Rectangle room_area(Rectangle r) {
  return (Rectangle){r.x + RADIUS, r.y + RADIUS, r.width - 2 * RADIUS,
                     r.height - 2 * RADIUS};
}

/**
 * @brief Whether the player fits at a point
 *
 * @param p map position
 * @return true away from walls or in a doorway
 */
static bool is_free(Vector2 p) {
  for (int i = 0; i < COUNT; ++i)
    if (CheckCollisionPointRec(p, room_area(ROOMS[i])))
      return true;
  return in_door(p);
}

/**
 * @brief Move by a step if the player fits there
 *
 * @param step map movement
 * @return none
 */
static void try_move(Vector2 step) {
  Vector2 to = Vector2Add(view.eye, step);
  if (is_free(to))
    view.eye = to;
}

/**
 * @brief Walk with WASD, one axis at a time
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void walk(float dt) {
  float m = (float)(IsKeyDown(KEY_W) - IsKeyDown(KEY_S)) * SPEED * dt;
  float s = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)) * SPEED * dt;
  Vector2 f = view.forward;
  try_move((Vector2){f.x * m - f.y * s, 0.0f});
  try_move((Vector2){0.0f, f.y * m + f.x * s});
}

/**
 * @brief Put the player in the middle of the next room
 *
 * @param none
 * @return none
 */
static void next_room(void) {
  Rectangle r = ROOMS[(room_at(view.eye) + 1) % COUNT];
  view.eye = (Vector2){r.x + r.width / 2, r.y + r.height / 2};
}

/**
 * @brief Read the keys and move the player
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = fminf(GetFrameTime(), 0.05f);
  float a = (float)(IsKeyDown(KEY_RIGHT) - IsKeyDown(KEY_LEFT)) * TURN * dt;
  view.forward = Vector2Normalize(Vector2Rotate(view.forward, a));
  walk(dt);
  if (IsKeyPressed(KEY_TAB))
    next_room();
}

/**
 * @brief Distance at which a ray leaves a room
 *
 * @param r room
 * @param d ray direction
 * @param side set to true for a wall along x
 * @return distance in lengths of d
 */
static float wall_ahead(Rectangle r, Vector2 d, bool *side) {
  float x = d.x > 0 ? r.x + r.width : r.x, y = d.y > 0 ? r.y + r.height : r.y;
  float tx = fabsf(d.x) < 1e-6f ? INFINITY : (x - view.eye.x) / d.x;
  float ty = fabsf(d.y) < 1e-6f ? INFINITY : (y - view.eye.y) / d.y;
  *side = ty < tx;
  return fmaxf(fminf(tx, ty), 0.01f);
}

/**
 * @brief Wall color, darker far away and on walls along x
 *
 * @param room room index
 * @param t distance
 * @param side true for a wall along x
 * @return opaque color
 */
static Color shade(int room, float t, bool side) {
  float light = (side ? 0.7f : 1.0f) / (1.0f + t * 0.1f);
  return ColorLerp(BLACK, PAINT[room], light);
}

/**
 * @brief Draw the wall of one room in one screen column
 *
 * @param room room index
 * @param x screen column
 * @return none
 */
static void draw_strip(int room, int x) {
  float cam = (2.0f * ((float)x + 0.5f) / SCREEN_W - 1.0f) * TAN_HALF;
  Vector2 f = view.forward, d = {f.x - f.y * cam, f.y + f.x * cam};
  bool side;
  float t = wall_ahead(ROOMS[room], d, &side);
  float h = SCREEN_W / (2.0f * TAN_HALF) / t;
  DrawRectangle(x, (int)((SCREEN_H - h) / 2), 1, (int)h, shade(room, t, side));
}

/**
 * @brief First screen column whose center is right of a sideways offset
 *
 * @param cam offset at distance 1
 * @return column
 */
static int column(float cam) {
  return (int)ceilf((cam / TAN_HALF + 1.0f) * SCREEN_W / 2.0f - 0.5f);
}

/**
 * @brief Draw the part of a room that shows through the doorways before it
 *
 * @param room room index
 * @param r visible range
 * @param user not used
 * @return none
 */
static void draw_room(int room, range_t r, void *user) {
  (void)user;
  for (int x = column(r.lo); x < column(r.hi); ++x)
    draw_strip(room, x);
}

/**
 * @brief Draw the view of the player
 *
 * @param none
 * @return bitmask of the visible rooms
 */
static unsigned draw_view(void) {
  DrawRectangle(0, 0, SCREEN_W, SCREEN_H / 2, DARKGRAY);
  DrawRectangle(0, SCREEN_H / 2, SCREEN_W, SCREEN_H / 2, BROWN);
  return portals_see(&graph, room_at(view.eye), view, WHOLE, draw_room, NULL);
}

/**
 * @brief Map position on the floor plan
 *
 * @param p map position
 * @return screen position
 */
static Vector2 on_plan(Vector2 p) {
  return (Vector2){PLAN_X + p.x * PLAN, PLAN_Y + p.y * PLAN};
}

/**
 * @brief Draw one room on the plan: bright when seen, gray when only reachable
 *
 * @param i room index
 * @param seen visible rooms
 * @param reach reachable rooms
 * @return none
 */
static void plan_room(int i, unsigned seen, unsigned reach) {
  Vector2 p = on_plan((Vector2){ROOMS[i].x, ROOMS[i].y});
  Rectangle r = {p.x, p.y, ROOMS[i].width * PLAN, ROOMS[i].height * PLAN};
  Color dark = (reach >> i) & 1u ? GRAY : BLACK;
  DrawRectangleRec(r, (seen >> i) & 1u ? PAINT[i] : dark);
  DrawRectangleLinesEx(r, 1.0f, DARKBLUE);
}

/**
 * @brief Draw a line from the player to one border of the picture
 *
 * @param cam sideways offset at distance 1
 * @return none
 */
static void plan_ray(float cam) {
  Vector2 f = view.forward, d = {f.x - f.y * cam, f.y + f.x * cam};
  Vector2 end = Vector2Add(view.eye, Vector2Scale(d, 2.0f));
  DrawLineV(on_plan(view.eye), on_plan(end), MAROON);
}

/**
 * @brief Draw the rooms, the doorways and the player from above
 *
 * @param seen visible rooms
 * @return none
 */
static void draw_plan(unsigned seen) {
  unsigned reach = portals_reach(&graph, room_at(view.eye));
  for (int i = 0; i < COUNT; ++i)
    plan_room(i, seen, reach);
  for (int i = 0; i < graph.count; ++i)
    DrawLineEx(on_plan(graph.list[i].p), on_plan(graph.list[i].q), 3, GOLD);
  plan_ray(-TAN_HALF), plan_ray(TAN_HALF);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  draw_plan(draw_view());
  DrawText("WASD walk   arrows turn   Tab next room   Esc quit", 10, 10, 16,
           RAYWHITE);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x5C: Portals");
  build();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x5C-portal-rendering
make run
```

Walk through the first doorway and turn. Watch the plan: a room gets its color at the moment its first column appears in the view. Press `Tab` until you are in room 3: only 3 is lit, the others are black.

## Line by line

### `portal_t` and `portal_graph_t`

A link is a pair of sector ids; the graph is a bounded list. The two points matter for clipping only; `portals_reach` ignores them.

### `portals_add`

Validate both ends, reject self-links, cap the list, append.

### `grow`

The propagation rule in one place. The two masks test membership; the `==` on booleans says "both or neither". The ternary ORs in the missing end.

### `sweep`

Applies `grow` to every link and counts changes - one relaxation pass.

### `portals_reach`

Guard the start, seed the mask with the start bit, and relax until stable. The loop is a `for` with an empty increment because the body updates the condition variable - a compact fixed-point idiom.

### `portals_door`

Adds the link through `portals_add`, so the same checks apply, then stores the whole portal with its two points.

### `to_view` and `side_offset`

`to_view` rewrites a map point as "how far right, how far ahead". `side_offset` divides the two. If the point is behind the eye, it first slides along the doorway to the near line. With `a.y = -1`, `b.y = 3` that is a quarter of the way: `(0.0001 - -1) / (3 - -1) = 0.25`.

### `portal_clip`

The range of the doorway, narrowed by the range we already have. Which point is left and which is right depends on the side you look from, so `fminf` and `fmaxf` sort them.

### `walk_t` and `step_t`

`walk_t` holds what never changes during a walk. `step_t` is copied for each doorway, so every branch narrows its own range.

### `pass`, `look` and `visit`

`pass` tries one doorway. It refuses the one we came from and those of other rooms, switches to the room behind, and clips. `look` visits that room if something is left. `visit` reports the room and looks through all doorways. The two call each other, so `visit` is declared above `look`.

### `portals_see`

Starts the walk in the viewer's sector. The bitmask collects all visited rooms with `|=`.

### `build`, `room_at`, `door_area`, `room_area`, `is_free`

The plan and the collision. The player may stand in a room, 0.2 units from the walls, or in a doorway, 0.2 units from its posts. The areas overlap, so you can walk from one into the other.

### `wall_ahead` and `draw_strip`

A room is a rectangle, so a ray leaves it at the nearer of two walls: one along x, one along y. The rest is the wall strip of `0x58`. This also works for rooms the player is not in, because the ray passes through them.

### `column` and `draw_room`

`column` turns an offset into a pixel column: `(0 / 0.577 + 1) * 800 / 2 = 400` for the middle. Two rooms that share a border get the same number, one as the end and one as the start, so there is no gap and no overlap.

### `draw_view`

Ceiling, floor, then `portals_see` with `draw_room` as the callback. The returned mask goes to the plan.

### `plan_room`, `plan_ray`, `draw_plan`

The map with its three states, the golden doorways, and two lines for the borders of the view.

## Under the hood

- **Reachability is an over-approximation.** Being connected does not mean the opening is in view. `portals_see` gives the exact answer for walls of full height.
- **Stencil portals.** Draw the portal shape into the stencil, render the next sector with the stencil test, recurse. The stencil is the clipping.
- **Render-to-texture portals.** Render the next view into a texture from the mirrored/transformed camera and map it onto the opening - mirrors and the Portal game.
- **Recursion depth.** Two facing portals recurse infinitely. Cap it, or detect a repeated sector in the current path.
- **PVS versus portals.** Some engines precompute a potentially visible set per sector (BSP + flood fill), others traverse portals at run time. The graph here is the data both use.
- **Doors are portals that close.** A door sector's height (`0x5A`) can block the opening, changing the graph at run time.
- **Frustum interaction.** `0x46`'s planes clip the portal polygon; only the intersection matters.
- **Bitmask limits.** 32 sectors fit one word; more needs arrays or wider types. The algorithm is the same.

## Testing

`make test` runs `tests/portals_test.c` against the real `portals.c`:

- links are added and invalid ones (self, negative, out of range) refused
- a chain reaches all three sectors and nothing else
- a cycle terminates and a disconnected pair stays out
- a lone sector reaches itself
- invalid starts return 0
- the graph stops at capacity
- the doorway from the example covers -0.25 to 0.5, and an existing range stays the limit
- a doorway behind the eye shows nothing, and one that is half behind is cut
- of four connected rooms, only three are visible, and only one when looking away
- a second doorway narrows the range of the first
- three rooms in a circle do not loop forever

The cycle test is the important one: a naive loop that keeps expanding without a visited set would hang, while the bitmask fixed point terminates by construction.

## Common mistakes

- **No visited set.** Cycles loop forever.
- **Forgetting the start bit.** The origin sector is not lit.
- **Masking with the wrong bit width.** `1 << i` overflows for i >= 32.
- **Treating reachability as exact visibility.** It is only potential.
- **Self-links.** Harmless but noise; rejected.
- **Recursing portals without a depth limit.** Infinite rendering.
- **Drawing the next sector without clipping.** It covers the doorway's frame.
- **Dividing by a distance behind the eye.** The doorway jumps to the other side of the picture.

## Checkpoint

Before moving on, check that you can say yes to each line:

- At the start the plan shows rooms 0 and 1 in color, room 2 gray and room 3 black.
- No column of the picture is empty while you walk through a doorway.
- Turn around in room 0: only room 0 keeps its color.
- `make test` passes.

## Exercises

1. Show on the plan the narrowed range of every visited room.
2. Give doorways a height of 0.7, with a wall piece above them.
3. Add a mirror room that draws the same map reflected.
4. Model doors as portals that can be disabled.
5. Compute the reachable set once per room change and cache it.
6. Draw the portal graph as nodes and edges.
7. Change the depth limit and watch what the view shows.
8. Compare a precomputed PVS with runtime reachability.

## Answers

1. In `draw_room`, store `r` per room and draw two lines per entry with the code of `plan_ray`.
2. Let `draw_strip` of the room behind draw only up to 0.7 of the wall height. The wall of the front room stays visible above it.
3. Reflect the eye and the forward direction at the mirror wall, call `portals_see` again for the mirrored viewer, and limit the range to the mirror.
4. Add `bool closed` to `portal_t` and return false in `pass` when it is set. The closed wall is already drawn.
5. Store the last room and mask, and call `portals_reach` only when the room changes. The visible set changes with every turn of the head, so it cannot be cached this way.
6. Place the rooms at the centers of their rectangles and connect them with one line per portal.
7. Change `PORTAL_DEPTH` to 1. From room 0 you then see a closed wall in place of the second doorway.
8. Try many positions and directions per room and combine the masks with `|=`. The result is the list of rooms that can ever be seen from there.

## What you learned

- Portals are openings that connect sectors and constrain what can be seen.
- The portal graph turns visibility into reachability.
- A 32-bit mask plus propagation to a fixed point computes the reachable set, terminating on cycles.
- Reachability is necessary but not sufficient for visibility; clipping decides the rest.
- Each doorway narrows the visible range, and an empty range ends the walk.
- Stencil and render-to-texture are the two classic portal renderers.
- Recursion limits and frustum clipping are required for correctness and performance.

## Next

[Lesson 0x5D - Sprite Lighting](chapter-0x5D-sprite-lighting.md): shading billboards by the light where they stand.
