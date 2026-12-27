# Lesson 0x03 - Data

> **Before you start:** [Lesson 0x02 - Time and Motion](chapter-0x02-time-and-motion.md)
>
> **Goal:** learn how a computer stores *many* things instead of one - with structs, arrays, an index and a count - by turning a single square into a small army of them.
>
> **Files:** [`lessons/0x03-data/`](../lessons/0x03-data/)

Controls: left click spawns a square at the cursor, `R` removes them all, `Esc`
exits.

By the end you will be able to explain what an array is in memory, what a struct
is, why a count is not the same as a capacity, how pointers reach into an array,
what undefined behavior means, and how a regression test protects a bug fix.

## What you need

- Lesson `0x02` finished
- `clang-format` for the format check

## The idea: one box versus a row of boxes

In `0x01` the player was a single variable:

```c
static player_t player;
```

One name, one value. But a game needs dozens of enemies, bullets and items.
Declaring `enemy1`, `enemy2`, ... up to `enemy64` would be unmanageable. C gives
us two tools:

- a **struct**: several values grouped under one name, like a labeled box with
  compartments;
- an **array**: many values of the same type laid out in a row, reached by a
  number called an **index**.

Together: `entity_t entities[64]` - 64 boxes, each holding a position, a
velocity and a color - plus one integer `count` saying how many are in use.

```
index:     0         1         2                63
        +---------+---------+---------+ ... +---------+
        |entity_t |entity_t |entity_t |     |entity_t |
        +---------+---------+---------+ ... +---------+

one entity_t (20 bytes on this machine):
  pos.x    pos.y    vel.x    vel.y    color.r color.g color.b color.a
  4 bytes  4 bytes  4 bytes  4 bytes  1 byte  1 byte  1 byte  1 byte
```

Everything at index `count` and above is ignored: the memory exists, but no code
reads it. That is why `count` is called the *live* count.

## Index, count and capacity

Three numbers that beginners mix up:

| Name | Value here | Meaning |
| --- | --- | --- |
| capacity | 64 | how many slots the array can ever hold |
| count | 0..64 | how many slots are in use right now |
| index | 0..count-1 | the number naming one live slot |

The legal indices are `0` through `count - 1`. Index `count` is the next free
slot. Index `64` is **outside the array** - the array's last slot is `63`,
because counting starts at zero.

```
64 slots, indices 0..63:

[0][1][2][3] ... [61][62][63]
 ^            ^
 |            last legal slot
 first slot
```

Writing to `entities[64]` does not write "one past the end" harmlessly. It
writes into whatever memory happens to follow the array - another variable, a
return address, a string. That is a **buffer overflow**, and it is how a large
share of security bugs happen.

## New words

| Word | Meaning |
| --- | --- |
| struct | a group of named values stored together |
| array | many values of one type in a row, indexed by number |
| index | the position number of one element, starting at 0 |
| element | one item of an array |
| capacity | the maximum number of elements |
| count | the number of elements currently in use |
| pointer | a value holding a memory address |
| `&` | address-of: produce a pointer to a variable |
| `*` | dereference: read or write the value at a pointer |
| `->` | dereference a struct pointer and take a member |
| `NULL` | the pointer that points to nothing |
| `const` | a promise not to modify through this name or pointer |
| modulo `%` | the remainder of an integer division |
| ternary `? :` | choose one of two values |
| undefined behavior | code C does not define; anything may happen |
| `.bss` | the section for zero-initialized globals and statics |
| padding | unused bytes inserted to align members |
| `sizeof` | the size of a type or value in bytes |

## The code

```
src/
  main.c      <- entry point
  game.c      <- window, loop and the bridge to entities
  game.h
  entity.c    <- the array, spawn, update, bounce and draw
  entity.h
  input.c     <- reset key and click
  input.h
tests/
  entity_test.c <- corner, capacity, reset, long run, access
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
// src/entity.h
#ifndef ENTITY_H
#define ENTITY_H

#include "raylib.h"

// Maximum number of live entities.
#define MAX_ENTITIES 64

/**
 * @brief One moving square
 */
typedef struct {
  Vector2 pos; // Center in screen pixels.
  Vector2 vel; // Velocity in pixels per second.
  Color color; // Fill color.
} entity_t;

/**
 * @brief Remove every entity
 *
 * @param none
 * @return none
 */
void entity_reset(void);

/**
 * @brief Add one entity at a position
 *
 * @param pos center in screen pixels
 * @return none
 */
void entity_spawn(Vector2 pos);

/**
 * @brief Move and bounce every entity
 *
 * @param dt seconds since the last frame
 * @param bounds rectangle to stay inside
 * @return none
 */
void entity_update(float dt, Rectangle bounds);

/**
 * @brief Draw every entity
 *
 * @param none
 * @return none
 */
void entity_draw(void);

/**
 * @brief Number of live entities
 *
 * @param none
 * @return count
 */
int entity_count(void);

/**
 * @brief Read-only access to one entity
 *
 * @param i index
 * @return entity, or NULL when i is out of range
 */
const entity_t *entity_at(int i);

#endif // ENTITY_H
```

```c
// src/entity.c
#include "entity.h"
#include "raylib.h"
#include "raymath.h"
#include <stddef.h>

// Entity square size in pixels.
#define ENTITY_SIZE 16.0f

// Colors cycled through as entities spawn.
static const Color palette[] = {MAROON, DARKGREEN, DARKBLUE, DARKPURPLE};
// Live entities, used from 0 to count - 1.
static entity_t entities[MAX_ENTITIES];
// Number of live entities.
static int count;

void entity_reset(void) { count = 0; }

void entity_spawn(Vector2 pos) {
  if (count >= MAX_ENTITIES)
    return;
  float dir = count % 2 ? -1.0f : 1.0f;
  entities[count] = (entity_t){pos, {120.0f * dir, 90.0f}, palette[count % 4]};
  ++count;
}

/**
 * @brief Bounce one axis and keep it inside its range
 *
 * @param pos position on the axis
 * @param vel velocity on the axis
 * @param min smallest allowed position
 * @param max largest allowed position
 * @return none
 */
static void entity_bounce_axis(float *pos, float *vel, float min, float max) {
  if (*pos < min || *pos > max) {
    *pos = Clamp(*pos, min, max);
    *vel = -*vel;
  }
}

/**
 * @brief Reverse a velocity when a square hits the bounds
 *
 * @param e entity
 * @param bounds rectangle to stay inside
 * @return none
 */
static void entity_bounce(entity_t *e, Rectangle bounds) {
  float half = ENTITY_SIZE / 2.0f;
  float min_x = bounds.x + half, max_x = bounds.x + bounds.width - half;
  float min_y = bounds.y + half, max_y = bounds.y + bounds.height - half;
  entity_bounce_axis(&e->pos.x, &e->vel.x, min_x, max_x);
  entity_bounce_axis(&e->pos.y, &e->vel.y, min_y, max_y);
}

void entity_update(float dt, Rectangle bounds) {
  for (int i = 0; i < count; ++i) {
    entities[i].pos.x += entities[i].vel.x * dt;
    entities[i].pos.y += entities[i].vel.y * dt;
    entity_bounce(&entities[i], bounds);
  }
}

/**
 * @brief Rectangle around one entity
 *
 * @param e entity
 * @return square in screen pixels
 */
static Rectangle entity_rect(const entity_t *e) {
  float half = ENTITY_SIZE / 2.0f;
  return (Rectangle){e->pos.x - half, e->pos.y - half, ENTITY_SIZE,
                     ENTITY_SIZE};
}

void entity_draw(void) {
  for (int i = 0; i < count; ++i)
    DrawRectangleRec(entity_rect(&entities[i]), entities[i].color);
}

int entity_count(void) { return count; }

const entity_t *entity_at(int i) {
  if (i < 0 || i >= count)
    return NULL;
  return &entities[i];
}
```

```c
// src/input.h
#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>

/**
 * @brief Whether the reset key was pressed this frame
 *
 * @param none
 * @return true on R
 */
bool input_reset(void);

/**
 * @brief Whether the left mouse button was pressed this frame
 *
 * @param none
 * @return true on the click edge
 */
bool input_click(void);

#endif // INPUT_H
```

```c
// src/input.c
#include "input.h"
#include "raylib.h"

bool input_reset(void) { return IsKeyPressed(KEY_R); }

bool input_click(void) { return IsMouseButtonPressed(MOUSE_BUTTON_LEFT); }
```

```c
// src/game.c
#include "game.h"
#include "entity.h"
#include "input.h"
#include "raylib.h"

// Play area inset from the window edge, in pixels.
#define MARGIN 20.0f

/**
 * @brief Rectangle entities bounce inside
 *
 * @param none
 * @return play area
 */
static Rectangle play_area(void) {
  float w = (float)SCREEN_W - 2.0f * MARGIN;
  float h = (float)SCREEN_H - 2.0f * MARGIN;
  return (Rectangle){MARGIN, MARGIN, w, h};
}

/**
 * @brief Spawn, reset and move entities
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  if (input_reset())
    entity_reset();
  if (input_click())
    entity_spawn(GetMousePosition());
  entity_update(dt, play_area());
}

/**
 * @brief Draw the entity count and the FPS counter
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("entities: %d / %d", entity_count(), MAX_ENTITIES), 10,
           SCREEN_H - 24, 16, DARKGRAY);
  DrawFPS(10, 10);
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
  DrawRectangleLinesEx(play_area(), 1.0f, LIGHTGRAY);
  entity_draw();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x03: Data");
  SetTargetFPS(60);
  entity_reset();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x03-data
make run
```

Click a few times. Each click adds one square. `R` clears them.

## Line by line

### `entity_t`: a struct

```c
typedef struct {
  Vector2 pos;  // Center in screen pixels.
  Vector2 vel;  // Velocity in pixels per second.
  Color color;  // Fill color.
} entity_t;
```

`Vector2` is raylib's pair of floats `{x, y}`. `Color` is four bytes
`{r, g, b, a}` - red, green, blue and alpha (opacity). A struct packs them in
declaration order into one block of memory.

`typedef` names the struct `entity_t`, so the rest of the code writes
`entity_t` instead of repeating `struct {...}`.

### The array and the count

```c
static entity_t entities[MAX_ENTITIES];
static int count;
```

`static` at file scope means the array exists for the whole run of the program
and only this file can see its name. C also **zero-initializes** it: every byte
starts as zero, before `main` runs. The array has exactly 64 slots, numbered
`0` through `63`.

`count` starts at `0` and means two things at once: the number of live
entities, and the index of the next free slot.

### `entity_spawn`: adding one

```c
if (count >= MAX_ENTITIES)
  return;
float dir = count % 2 ? -1.0f : 1.0f;
entities[count] = (entity_t){pos, {120.0f * dir, 90.0f}, palette[count % 4]};
++count;
```

- `if (count >= MAX_ENTITIES) return;` - there is no room past index 63.
  Writing `entities[64]` would touch memory that does not belong to the array.
  The check is not optional.
- `count % 2` is the remainder of dividing by two: `0, 1, 0, 1, ...`. The
  ternary `? :` turns it into a direction: even counts move right (`1.0f`),
  odd counts move left (`-1.0f`).
- `entities[count] = (entity_t){...}` writes a whole struct into one slot. The
  compound literal builds the value: `pos` copied from the argument,
  `{120.0f * dir, 90.0f}` as the velocity, `palette[count % 4]` as the color.
- `++count` grows the live region by one. Write first, then count.

`Vector2 pos` is passed **by value**: the function receives a copy of the two
floats. `GetMousePosition()` returns a fresh value anyway, so a copy is exactly
right.

### `entity_update`: visiting every element

```c
for (int i = 0; i < count; ++i) {
  entities[i].pos.x += entities[i].vel.x * dt;
  entities[i].pos.y += entities[i].vel.y * dt;
  entity_bounce(&entities[i], bounds);
}
```

A `for` loop has three parts: start (`int i = 0`), condition (`i < count`) and
step (`++i`). The body runs for `i = 0, 1, ... count - 1` - exactly the live
elements. The condition uses `count`, not `MAX_ENTITIES`: dead slots are never
touched.

`entities[i].pos.x` reads: take element `i`, its `pos` member, its `x` field.
`+=` adds to the existing value, so each square moves by
`velocity * seconds = pixels`.

`&entities[i]` is the **address** of element `i`. `entity_bounce` takes a
pointer, so it modifies the original element instead of a copy.

### `entity_bounce_axis`: pointers into floats

```c
static void entity_bounce_axis(float *pos, float *vel, float min, float max) {
  if (*pos < min || *pos > max) {
    *pos = Clamp(*pos, min, max);
    *vel = -*vel;
  }
}
```

`float *pos` holds the address of a float. `*pos` means "the value at that
address": writing `*pos = ...` changes the caller's variable. Without the
pointer, the helper would modify copies and nothing would move.

`Clamp(value, min, max)` comes from `raymath.h` and returns `min` when the value
is too small, `max` when it is too large, and the value otherwise.

The clamp is not decoration. A square spawned in a corner starts outside the
play area. If the code flipped the velocity without pulling the position back
inside, the square would flip every frame - out, flip, in, still out, flip - and
look stuck and jittering at the edge. Clamping the position in the same step
makes it bounce once and leave.

### `entity_bounce`

```c
float half = ENTITY_SIZE / 2.0f;
float min_x = bounds.x + half, max_x = bounds.x + bounds.width - half;
float min_y = bounds.y + half, max_y = bounds.y + bounds.height - half;
entity_bounce_axis(&e->pos.x, &e->vel.x, min_x, max_x);
entity_bounce_axis(&e->pos.y, &e->vel.y, min_y, max_y);
```

`e->pos.x` is shorthand for `(*e).pos.x`: follow the pointer, take `pos`, take
`x`. `&e->pos.x` is the address of that float - a `float *`, which is what the
axis helper wants.

The bounds are shrunk by `half` on every side because the entity position is its **center**, while the play area describes where its *edges* may reach.

### `entity_rect` and `entity_draw`

```c
static Rectangle entity_rect(const entity_t *e) {
  float half = ENTITY_SIZE / 2.0f;
  return (Rectangle){e->pos.x - half, e->pos.y - half, ENTITY_SIZE,
                     ENTITY_SIZE};
}
```

`const entity_t *e` promises the function will not modify the entity - a
read-only pointer. `Rectangle` is `{x, y, width, height}` describing a rectangle
by its top-left corner. The entity stores its center, so the corner is center
minus half.

`entity_draw` loops over the live elements and hands each rectangle and color
to `DrawRectangleRec`. One loop, many squares - the point of arrays.

### `entity_count` and `entity_at`

```c
const entity_t *entity_at(int i) {
  if (i < 0 || i >= count)
    return NULL;
  return &entities[i];
}
```

The accessor lets other modules (and the tests) read an entity without exposing
the array itself. It checks the index first: valid indices are `0..count-1`. For
anything else it returns `NULL`, the pointer to address zero, which callers check
before dereferencing. `NULL` comes from `<stddef.h>`.

Returning a `const` pointer means callers can read but not modify through it.

### `game.c`: who owns what

`play_area()` builds a `Rectangle` inset by 20 pixels and passes it to
`entity_update`. The entity module does not know about the window size; the game
tells it where the walls are. That separation is why `entity.c` does not include
`game.h`.

`update()` spawns on a click, resets on `R`, then advances everything by `dt`.
`input_click()` uses `IsMouseButtonPressed`, the edge that fires once per
click, not `IsMouseButtonDown`, which stays true while held and would spawn a
square every frame.

`draw_hud()` uses `TextFormat`, which works like `printf`: `%d` is replaced by
the integer that follows, so the counter shows how full the array is.

## Under the hood

- **Arrays are contiguous.** `entities[i]` is defined as `*(entities + i)`,
  which means "start at the array's address, add `i * sizeof(entity_t)` bytes,
  read a struct there". On this machine `sizeof(entity_t)` is 20 bytes: two
  `Vector2` (8 bytes each) plus a `Color` (4 bytes). 64 of them occupy 1280
  bytes.
- **Structs have an order.** Members are laid out in declaration order, with
  padding inserted so each member is aligned. Reverse-engineering tools show
  this layout as offsets: `pos` at 0, `vel` at 8, `color` at 16.
- **`static` storage lives in the binary's data sections**, zeroed before
  `main`, lasting until exit. `entities` and `count` are zero-initialized, so
  they live in `__DATA,__bss`; `palette` is `const` and never
  changes, so it lives with the code in the read-only `__TEXT,__const`. Without
  `const` its initial values would put it in `__DATA,__data`. A local variable instead lives on the stack and vanishes
  when its function returns.
- **`count` is an invariant.** Legal indices are `0..count-1`. Every function
  that touches the array must preserve that. Break it once and the program
  reads or writes garbage.
- **Pointers and `const`.** `entity_t *e` allows writes; `const entity_t *e`
  forbids them through that pointer. The compiler enforces the promise.
- **Undefined behavior.** C says what a program does only for programs that
  follow the rules. Writing `entities[64]`, or reading a variable twice around
  `++` without a sequence point (`entities[count++] = ... palette[count % 4]`),
  is outside the rules. The compiler may do anything: crash, work today and
  fail tomorrow, or quietly do something else. This is why the capacity check
  and the separate `++count` line exist.
- **Why `%` works for alternation.** `count % 2` cycles `0, 1`. `% 4` cycles
  `0, 1, 2, 3`, indexing the four-color palette. Modulo is the standard way to
  wrap an increasing number into a small range.

## Testing

`make test` runs `tests/entity_test.c` headless - raylib is linked, but no
window opens:

- spawning in both corners, then updating, leaves every entity inside the
  bounds
- spawning more than `MAX_ENTITIES` never exceeds the capacity
- reset empties the array
- a thousand simulated frames keep everything inside
- `entity_at` returns `NULL` for out-of-range indices

The corner test is the one that matters: it was written after a real jitter bug
in this lesson. To prove the test has teeth, remove the `Clamp` line in a
scratch copy, rebuild the test, and watch the assertion fail. A test that cannot
fail is not protection.

## Experiments and common mistakes

- **Writing one past the end.** `entities[count]` before checking
  `count < MAX_ENTITIES` corrupts memory. Check first, always.
- **Using `MAX_ENTITIES` instead of `count`.** Dead slots contain zeros; drawing
  them wastes work and may paint at `(0, 0)`.
- **Forgetting `&`.** `entity_bounce(entities[i], ...)` passes a copy; the
  square never bounces.
- **Confusing `*` and `&`.** `&x` is "address of x"; `*p` is "value at p". They
  undo each other: `*&x` is `x`.
- **Jitter at the edge.** Flipping velocity without correcting position leaves
  the square oscillating outside. Clamp and flip together.
- **Spawn outside the world.** `GetMousePosition` can be anywhere; the bounce
  is what brings the square back inside.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Each click adds one square and raises the counter by one.
- The counter stops at `MAX_ENTITIES`, and more clicks do no harm.
- `R` brings the counter back to 0, and new squares start with the first color again.
- `make test` finishes without an assertion message.

## Exercises

1. Raise `MAX_ENTITIES` to 256 and count squares until the counter stops.
2. Spawn while the mouse button is held, but at most once every 0.1 s.
3. Give each entity a speed derived from its index, so the army spreads out.
4. Use `GetRandomValue` to randomize each spawn's velocity and color.
5. Let the start direction cycle through four diagonals instead of alternating
   between two.
6. In a scratch copy, remove the `count >= MAX_ENTITIES` check, click 100
   times, and explain what memory got overwritten.
7. Add a `life` field in seconds: decrement it each update and remove dead
   entities by swapping the last live element into the hole, then decrementing
   `count`.
8. Draw entities as circles instead of squares.

## Answers

1. Only the macro changes. Every loop runs to `count`, and the spawn check uses the macro, so nothing else has to be edited.
2. Keep a `static float wait`, subtract `dt` each frame, and spawn when the button is down and `wait <= 0`; then set `wait = 0.1f`.
3. Use for example `120.0f + 5.0f * count` as the speed. Index 0 gets 120, index 10 gets 170.
4. `GetRandomValue(-150, 150)` returns an `int`; cast it to `float` for the velocity. Use `GetRandomValue(0, 3)` as the palette index.
5. Use two bits of the index: `count & 1` picks the sign of x and `count & 2` the sign of y. Indices 0 to 3 give four different diagonals, then it repeats.
6. The writes land after the array, in whatever the linker put there: perhaps `count` itself, perhaps another variable. It may even seem to work. Build with `-fsanitize=address` and it stops at the first bad write with `global-buffer-overflow`.
7. `entities[i] = entities[--count]` fills the hole with the last one. Do not increase `i` in that step, because the moved entity has not been checked yet.
8. Call `DrawCircleV(e->pos, ENTITY_SIZE / 2.0f, e->color)`.

## What you learned

- An array is a contiguous row of same-type values reached by index; `count` tracks how many are live and `capacity` how many can be.
- A struct groups related fields; `sizeof` tells you the bytes, including padding.
- `entities[i]` is `*(entities + i)`; pointers carry an address and `&` produces one.
- `->` reaches a member through a pointer; `const` makes the pointer read-only.
- `static` storage lasts the whole program and is zero-initialized.
- Out-of-bounds access and unsequenced modifications are undefined behavior.
- Bounce logic must clamp position and flip velocity together.
- A regression test plus a mutation check is what makes a fix trustworthy.

## Next

[Lesson 0x04 - Modules and the Build](chapter-0x04-modules-and-the-build.md):
what a translation unit is, why headers exist, and how the Makefile turns
several files into one program.
