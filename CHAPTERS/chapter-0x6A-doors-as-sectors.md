# Lesson 0x6A - Doors as Sectors

> **Before you start:** [Lesson 0x69 - Sector UVs](chapter-0x69-sector-uvs.md)
>
> **Goal:** make doors real. A door is a sector column whose ceiling moves; the manager drives its mover, reports when anything moved (so geometry can be rebuilt), and answers whether a body fits through. The manager is tested; the demo walks under a tall door and is blocked by a low one.
>
> **Files:** [`lessons/0x6A-doors-as-sectors/`](../lessons/0x6A-doors-as-sectors/)

Controls: `A`/`D` move, `Esc` exits.

By the end you will be able to explain doors as moving sector ceilings, the dirty flag for geometry updates, passability from opening height, and how this combines `0x5A`, `0x68` and `0x5B`.

## What you need

- Lessons `0x5A` (movers), `0x68` (heights) and `0x69` (sector UVs) finished
- `clang-format` for the format check

## Doors are sectors

In DOOM a door is not an object that slides - it is a **sector whose ceiling rises**. When the ceiling goes up, the upper wall texture between the door sector and its neighbors shrinks, the opening grows, and you can walk through. A lift is the same with the floor.

```
door sector: floor 0, ceiling 0 (closed) -> 3 (open)
```

That is why a door needs:

- a **mover** for its ceiling (`0x5A`),
- its **geometry** regenerated as the height changes (`0x5B`, `0x62`),
- a **passability** rule for the body (`0x68`).

The door manager ties them together:

```c
typedef struct {
  int x;         // Column on the map.
  float floor;   // Floor height.
  mover_t mover; // Ceiling mover.
} door_t;

typedef struct {
  door_t doors[DOOR_MAX];
  int count;
} doors_t;
```

## The dirty flag

Rebuilding a sector's walls every frame is wasteful; rebuilding only when the ceiling changed is the dirty-flag pattern from `0x07`, `0x39` and `0x53`.

```c
bool doors_update(doors_t *d, float dt) {
  bool moved = false;
  for (int i = 0; i < d->count; ++i)
    moved |= step_door(&d->doors[i], dt);
  return moved;
}
```

`step_door` remembers the height, updates the mover and reports whether the height changed by more than an epsilon. The loop ORs the answers. The demo does:

```c
if (doors_update(&doors, dt))
  build_slabs();
```

One boolean drives the expensive work. The epsilon prevents a rebuild for sub-pixel changes.

## Queries

```c
float doors_ceil(const doors_t *d, int x, float fallback) {
  for (int i = 0; i < d->count; ++i)
    if (d->doors[i].x == x)
      return d->doors[i].mover.height;
  return fallback;
}
```

The geometry builder asks "what is the ceiling at this column right now?" and gets either the door's live height or the map's value. That is the whole interface between the door system and the mesh.

```c
bool doors_passable(const doors_t *d, int x, float body_height) {
  for (int i = 0; i < d->count; ++i)
    if (d->doors[i].x == x)
      return d->doors[i].mover.height - d->doors[i].floor >= body_height;
  return true;
}
```

Collision asks "can a body of this height fit?". A door that opens only 1.2 units is never passable for a 1.8-unit body - it looks open but blocks, which the demo's second door shows.

## Triggers

`doors_trigger(d, x)` finds the door at a column and calls `mover_trigger` - which, from `0x5A`, reverses a closing door, restarts the wait on an open one, and starts a closed one. Proximity in the demo triggers every frame near a door; the mover handles the state.

## The demo

A side view of two door columns at x = 300 and x = 600, on a floor at 0:

- door 0 opens to 3.0 units - passable for the 1.8-unit player,
- door 1 opens to 1.2 units - never passable.

Walk right: the first door rises and lets you through; at the second the ceiling rises but the player is stopped. The HUD shows both live ceiling heights.

The player is a box 1.8 units tall. Each door hangs from a wall 4 units high, and only its solid part is drawn, from the door's ceiling up to the top. The empty space under it is the opening. With the ceiling at 3.0 the solid part is `4 - 3 = 1` unit, or 60 pixels, and the gap below is 180 pixels.

The solid parts are stored in `slabs` and rebuilt only when `doors_update` returns true. The `rebuilds` number in the HUD climbs while a door moves and stands still when nothing does.

## New words

| Word | Meaning |
| --- | --- |
| door sector | sector whose ceiling moves to open |
| ceiling height | top of the opening |
| dirty flag | flag meaning "something changed, rebuild" |
| passability | whether a body fits through |
| opening height | ceiling minus floor |
| proximity trigger | opening when the player is near |
| crusher | door that damages while closing |
| tag | id linking a switch to sectors |

## The code

```
src/
  main.c      <- entry point
  game.c      <- two doors and the player
  game.h
  doors.c     <- add, trigger, update and queries
  doors.h
  mover.c     <- the moving height, reused from 0x5A
  mover.h
tests/
  doors_test.c <- add, closed, open, settle, low, unknown
```

`mover.c/.h` are identical to Lesson `0x5A` and are not repeated here.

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
// src/doors.h
#ifndef DOORS_H
#define DOORS_H

#include "mover.h"
#include <stdbool.h>

// Maximum doors.
#define DOOR_MAX 4

/**
 * @brief A door sector with a moving ceiling
 */
typedef struct {
  int x;         // Column on the map.
  float floor;   // Floor height.
  mover_t mover; // Ceiling mover.
} door_t;

/**
 * @brief A set of door sectors
 */
typedef struct {
  door_t doors[DOOR_MAX]; // Doors.
  int count;              // Doors added.
} doors_t;

/**
 * @brief Empty the set
 *
 * @param d doors
 * @return none
 */
void doors_init(doors_t *d);

/**
 * @brief Add a door
 *
 * @param d doors
 * @param x column
 * @param floor floor height
 * @param closed closed ceiling
 * @param open open ceiling
 * @return false when full
 */
bool doors_add(doors_t *d, int x, float floor, float closed, float open);

/**
 * @brief Trigger the door at a column
 *
 * @param d doors
 * @param x column
 * @return none
 */
void doors_trigger(doors_t *d, int x);

/**
 * @brief Advance every door
 *
 * @param d doors
 * @param dt seconds since the last frame
 * @return true when any ceiling moved, so geometry needs a rebuild
 */
bool doors_update(doors_t *d, float dt);

/**
 * @brief Ceiling at a column
 *
 * @param d doors
 * @param x column
 * @param fallback value when no door is there
 * @return ceiling height
 */
float doors_ceil(const doors_t *d, int x, float fallback);

/**
 * @brief Whether a body of a given height fits through the door
 *
 * @param d doors
 * @param x column
 * @param body_height height to fit
 * @return true when the opening is tall enough
 */
bool doors_passable(const doors_t *d, int x, float body_height);

#endif // DOORS_H
```

```c
// src/doors.c
#include "doors.h"
#include <math.h>
#include <stddef.h>

// Movement below this is no change.
#define EPS 0.0001f

/**
 * @brief Door at a column, or NULL
 *
 * @param d doors
 * @param x column
 * @return door
 */
static door_t *at(doors_t *d, int x) {
  for (int i = 0; i < d->count; ++i)
    if (d->doors[i].x == x)
      return &d->doors[i];
  return NULL;
}

void doors_init(doors_t *d) { d->count = 0; }

bool doors_add(doors_t *d, int x, float floor, float closed, float open) {
  if (d->count >= DOOR_MAX)
    return false;
  door_t *door = &d->doors[d->count++];
  door->x = x, door->floor = floor;
  mover_init(&door->mover, closed, open, 3.0f, 1.0f);
  return true;
}

void doors_trigger(doors_t *d, int x) {
  door_t *door = at(d, x);
  if (door != NULL)
    mover_trigger(&door->mover);
}

/**
 * @brief Update one door and report whether it moved
 *
 * @param door door
 * @param dt seconds
 * @return true when the height changed
 */
static bool step_door(door_t *door, float dt) {
  float before = door->mover.height;
  mover_update(&door->mover, dt);
  return fabsf(door->mover.height - before) > EPS;
}

bool doors_update(doors_t *d, float dt) {
  bool moved = false;
  for (int i = 0; i < d->count; ++i)
    moved |= step_door(&d->doors[i], dt);
  return moved;
}

float doors_ceil(const doors_t *d, int x, float fallback) {
  for (int i = 0; i < d->count; ++i)
    if (d->doors[i].x == x)
      return d->doors[i].mover.height;
  return fallback;
}

bool doors_passable(const doors_t *d, int x, float body_height) {
  for (int i = 0; i < d->count; ++i)
    if (d->doors[i].x == x)
      return d->doors[i].mover.height - d->doors[i].floor >= body_height;
  return true;
}
```

```c
// src/game.c
#include "game.h"
#include "doors.h"
#include "mover.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Player height in world units.
#define PLAYER_H 1.8f
// Player half width and speed.
#define HALF 10.0f
#define SPEED 260.0f
// Pixels per world unit.
#define SCALE 60.0f
// Ground line.
#define GROUND ((float)SCREEN_H - 40.0f)
// Height of the wall the doors hang in.
#define WALL_TOP 4.0f
// Longest step the simulation takes, so the player can not jump past a door.
#define DT_MAX 0.05f
// Trigger distance.
#define NEAR 70.0f

// Door set.
static doors_t doors;
// Player x.
static float px = 100.0f;
// Door columns.
static const int COLS[] = {300, 600};
// Solid part of each door, and how often it was rebuilt.
static Rectangle slabs[2];
static int rebuilds;

/**
 * @brief Screen y of a world height
 *
 * @param h height
 * @return pixel row
 */
static float screen_y(float h) { return GROUND - h * SCALE; }

/**
 * @brief Whether a position is blocked by a closed door
 *
 * @param x position
 * @return true when blocked
 */
static bool blocked_at(float x) {
  for (int i = 0; i < 2; ++i)
    if (fabsf(x - (float)COLS[i]) < 18.0f)
      return !doors_passable(&doors, COLS[i], PLAYER_H);
  return false;
}

/**
 * @brief Move the player unless blocked
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  float d = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  float nx = Clamp(px + d * SPEED * dt, HALF, (float)SCREEN_W - HALF);
  if (!blocked_at(nx))
    px = nx;
}

/**
 * @brief Rebuild the solid part of each door from its live ceiling
 *
 * @param none
 * @return none
 */
static void build_slabs(void) {
  for (int i = 0; i < 2; ++i) {
    float gap = doors_ceil(&doors, COLS[i], 0.0f);
    slabs[i] = (Rectangle){(float)COLS[i] - 10.0f, screen_y(WALL_TOP), 20.0f,
                           (WALL_TOP - gap) * SCALE};
  }
  ++rebuilds;
}

/**
 * @brief Trigger nearby doors, advance them and rebuild when one moved
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_doors(float dt) {
  for (int i = 0; i < 2; ++i)
    if (fabsf(px - (float)COLS[i]) < NEAR)
      doors_trigger(&doors, COLS[i]);
  if (doors_update(&doors, dt))
    build_slabs();
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = fminf(GetFrameTime(), DT_MAX);
  update_player(dt);
  update_doors(dt);
}

/**
 * @brief Draw the solid part of a door, the gap below it is the opening
 *
 * @param i door index
 * @return none
 */
static void draw_door(int i) {
  DrawRectangleRec(slabs[i], MAROON);
  DrawRectangleLinesEx(slabs[i], 1.0f, DARKGRAY);
}

/**
 * @brief Draw the player square
 *
 * @param none
 * @return none
 */
static void draw_player(void) {
  DrawRectangle((int)(px - HALF), (int)screen_y(PLAYER_H), (int)(2 * HALF),
                (int)(PLAYER_H * SCALE), ORANGE);
}

/**
 * @brief Draw the ground, doors and player
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  DrawLine(0, (int)GROUND, SCREEN_W, (int)GROUND, DARKGRAY);
  draw_door(0);
  draw_door(1);
  draw_player();
}

/**
 * @brief Draw the ceiling heights, the rebuild count and the keys
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("door 0 ceil %.2f  door 1 ceil %.2f  rebuilds %d",
                      doors_ceil(&doors, COLS[0], 0.0f),
                      doors_ceil(&doors, COLS[1], 0.0f), rebuilds),
           10, 10, 16, DARKGRAY);
  DrawText("A/D move  Esc quit", 10, 30, 16, GRAY);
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

/**
 * @brief Create the two doors and start the loop
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  doors_init(&doors);
  doors_add(&doors, COLS[0], 0.0f, 0.0f, 3.0f);
  doors_add(&doors, COLS[1], 0.0f, 0.0f, 1.2f);
  build_slabs();
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x6A: Door Sectors");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x6A-doors-as-sectors
make run
```

Walk right into door 0: it rises and you pass. Walk further into door 1: it rises only to 1.2 and you are stopped.

## Line by line

### `door_t` and `doors_t`

A column, a floor and a mover for the ceiling - exactly the data a sector door needs - in a bounded set.

### `at`

Find by column, `NULL` when missing. Used by trigger only.

### `doors_init` and `doors_add`

Empty, then append with a mover configured from the closed and open heights, a fixed speed and wait.

### `doors_trigger`

Delegates to the mover's trigger - reversal and wait restart come from `0x5A` unchanged.

### `doors_update`

The dirty flag: remember each ceiling, update, compare. Returns whether any moved. This is the function that keeps geometry rebuilds rare.

### `doors_ceil`

The live ceiling for geometry or rendering, with a fallback for columns without doors.

### `doors_passable`

Opening height against body height. A door that is "open" but too low is still impassable - and a column with no door is always passable.

### The demo

`blocked_at` checks the player's neighborhood against each door's passability; `update_player` refuses blocked moves; `update_doors` re-triggers near doors, advances them and calls `build_slabs` when one moved. `build_slabs` computes the solid part of each door, from its ceiling to `WALL_TOP`.

`update` limits the time step to `DT_MAX`, 0.05 seconds. A door blocks a strip 36 pixels wide. At 260 pixels per second a frame of 0.2 seconds, which happens when the window is dragged, would move the player 52 pixels and set them down behind a closed door. With the limit the longest move is 13 pixels.

## Under the hood

- **Sector heights as state.** DOOM's doors change a sector's ceiling; walls, textures and collision all read that one number. Our `doors_ceil` is that read.
- **Geometry updates.** A real engine updates the affected wall vertices or rebuilds that sector's subsector when `doors_update` reports a change - `0x5B`/`0x62`'s builders with the door height substituted.
- **Collision with moving sectors.** A closing door must push or crush a body in its way (`0x68`'s ceiling clamp plus damage), and an opening one must not.
- **Keys and tags.** A linedef special with a tag opens every sector with that tag; keys gate the trigger.
- **One-shot and stay-open doors.** Flags on the mover's wait (infinite) or a state that never closes.
- **Interpolation.** Rendering between fixed ticks smooths the ceiling motion (`0x0B`).
- **Proximity triggering** is a demo convenience; real doors use switches, walk-over lines or keys.
- **The dirty flag in general.** Rebuilding on change instead of every frame is the same pattern as texture updates (`0x07`), hot reload (`0x39`) and post-effect chains (`0x53`).

## Testing

`make test` runs `tests/doors_test.c` against the real `doors.c` and `mover.c`:

- doors add up to capacity
- a closed door is impassable while a column without one is passable, and `doors_ceil` falls back
- triggering raises the ceiling over time until a body fits, with `doors_update` reporting movement
- a settled door reports no movement
- a door whose open height is below the body stays impassable
- triggering an unknown column does nothing

The "moved" test is the one that pins the dirty flag, and the low-door test pins passability against height rather than state.

## Common mistakes

- **Treating "open" as "passable".** A low ceiling blocks.
- **Rebuilding geometry every frame.** Use the changed flag.
- **Forgetting the floor in passability.**
- **Not reversing a closing door on re-trigger.** The mover handles it if you delegate.
- **Advancing doors in draw.** State changes belong in update.
- **Comparing floats exactly for "moved".** Use an epsilon.
- **A trigger loop that calls `doors_trigger` and then resets the wait every frame.** The door never closes while you stand there - often desired, but be aware.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Next to door 0 the solid part moves up and the gap under it grows.
- You can walk under door 0, and door 1 stops you while its gap is open.
- `rebuilds` stops counting while you hold a door open and stand still.
- `make test` passes.

## Exercises

1. Drive the geometry: rebuild the sector mesh from `0x62` when `doors_update` is true.
2. Add a keyed door.
3. Add a crushing close that damages the player.
4. Add a switch line that opens all doors with a tag.
5. Add a lift: a floor mover with the player carried.
6. Add stay-open doors.
7. Interpolate the ceiling for rendering between ticks.
8. Draw the door texture with `0x69`'s aligned V.

## Answers

1. Replace the call to `build_slabs` with a rebuild of the sector mesh, taking the ceiling of door cells from `doors_ceil(&doors, x, map_ceiling)`.
2. Add `int key` to `door_t` and a set of owned keys to the player. Call `doors_trigger` only when the key is owned or 0.
3. When a closing door's gap is smaller than the body of a player inside it, subtract health and call `doors_trigger` so it opens again.
4. Add `int tag` to `door_t` and loop over the doors, triggering every one whose tag matches.
5. Lesson `0x6B` builds this.
6. Use a very long wait, such as `1e9f`, or a flag that keeps the mover in `MOVE_OPEN`.
7. Keep the previous height next to the current one and draw `previous + (current - previous) * alpha`, as in `0x0B`.
8. Fill the wall with `wall_uvs` from the door's ceiling to the top. With world-aligned V the picture stays still while the door moves over it. A door texture should move with the door, so measure V from the door's ceiling instead.

## What you learned

- A door is a sector whose ceiling height moves - geometry, collision and rendering all read that height.
- A mover from `0x5A` drives it; the manager adds columns, triggers and queries.
- `doors_update` returns a dirty flag so expensive geometry work happens only on change.
- Passability is opening height versus body height, not the door's state.
- Unknown columns fall back and are passable.
- The dirty-flag pattern recurs across the engine.

## Next

[Lesson 0x6B - Lifts and Stairs](chapter-0x6B-lifts-and-stairs.md): floors that carry the player and sequences of steps.
