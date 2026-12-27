# Lesson 0x20 - Engine Skeleton

> **Before you start:** [Lesson 0x1F - First Billboard](chapter-0x1F-first-billboard.md)
>
> **Goal:** start Part II by turning the scattered modules into one engine: a loop that owns the window and the frame, plus an ordered list of pluggable systems that the game registers into it.
>
> **Files:** [`lessons/0x20-engine-skeleton/`](../lessons/0x20-engine-skeleton/)

Controls: `WASD` or arrows move the square, `Esc` exits.

By the end you will be able to explain the engine/game split, inversion of control, what a system is, why update and draw are separate phases, how function-pointer tables dispatch behavior, and why registration order matters.

## What you need

- Lesson `0x1F` finished
- `clang-format` for the format check

## The engine and the game

An **engine** is the reusable machinery: window, loop, timing, input, rendering, audio, assets. A **game** is the content and rules that run on it.

Part I built pieces: a window, a loop, timing, input, 2D drawing, textures, text, audio, animation, math, data structures, files, arenas, assets, a 3D camera, a scene with collision, billboards. Part II assembles them.

The key architectural choice is **inversion of control**. In earlier lessons the game owned the loop and called the library. Now the engine owns the loop and calls the game:

```
before:  main -> game loop -> raylib calls
after:   main -> engine loop -> game systems
```

The game does not decide when frames happen. It registers what should happen each frame, and the engine runs them.

That is the same shape as `0x15`'s state tables and `0x1F`'s callbacks: behavior stored as data, invoked by a central loop.

## Systems

A **system** is one named piece of per-frame behavior:

```c
typedef struct {
  const char *name;        // Unique name.
  system_update_fn update; // Optional update.
  system_draw_fn draw;     // Optional draw.
  bool active;             // Whether it runs.
} system_t;
```

The engine holds an ordered list of them. Each frame it calls every active `update`, then every active `draw`.

```
frame:
  update input      -> moves the player
  update physics    -> ...
  update audio      -> ...
  ---
  draw world
  draw hud
```

Order is behavior. Input must run before movement; movement before drawing; the HUD after the world so it is on top. The list's order is the dependency order, and registration order defines it.

`active` allows a system to be switched off - a menu system off while playing - without removing it and losing its position.

Duplicate names are rejected so `systems_find` is unambiguous, and the list has a fixed capacity because it is an array.

## Function pointers

The types are the heart:

```c
typedef void (*system_update_fn)(float dt);
typedef void (*system_draw_fn)(void);
```

`system_update_fn` is a pointer to a function taking a float and returning nothing. A struct member of that type holds a function's address, and `s->items[i].update(dt)` calls whichever function is stored.

`0x15` used the same idea for state callbacks. This is the engine-wide version: any subsystem can be plugged in without the engine knowing its name at compile time.

## The frame

```c
float dt = GetFrameTime();
systems_update(&e->systems, dt);
BeginDrawing();
ClearBackground(RAYWHITE);
systems_draw(&e->systems);
EndDrawing();
```

Update first, draw second. Updates change state; draws only read it and emit geometry. Keeping them separate is what lets you later run update at a fixed rate while drawing runs at the display rate (`0x0B`).

The draw phase is bracketed by `BeginDrawing`/`EndDrawing`, because raylib batches GPU commands; the update phase has no such bracket.

## The engine

```c
typedef struct {
  const char *title;
  int width, height;
  systems_t systems;
} engine_t;
```

`engine_init` stores the window settings and empties the system list. `engine_run` opens the window, loops until close, and shuts down.

The game fills the list between the two:

```c
engine_init(&engine, "title", 800, 450);
game_register(&engine);
engine_run(&engine);
```

That five-line `game_run` is the whole integration.

## New words

| Word | Meaning |
| --- | --- |
| engine | reusable game machinery |
| inversion of control | the engine calls the game, not the reverse |
| system | one named per-frame behavior |
| phase | update or draw, run for all systems in order |
| registration | adding a system to the engine's list |
| dispatch | calling through a stored function pointer |
| plugin architecture | behavior added without changing the host |
| ordered list | the sequence defines the behavior |

## The code

```
src/
  main.c      <- entry point
  game.c      <- registers input and render systems
  game.h
  engine.c    <- window and frame loop
  engine.h
  systems.c   <- the ordered system list
  systems.h
tests/
  systems_test.c <- add, duplicate, capacity, order, draw, inactive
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
 * @brief Set up the engine with the game's systems and run it
 *
 * @param none
 * @return 0 on success
 */
int game_run(void);

#endif // GAME_H
```

```c
// src/systems.h
#ifndef SYSTEMS_H
#define SYSTEMS_H

#include <stdbool.h>

// Maximum number of systems.
#define SYSTEMS_MAX 8

/**
 * @brief Per-frame update callback
 */
typedef void (*system_update_fn)(float dt);

/**
 * @brief Per-frame draw callback
 */
typedef void (*system_draw_fn)(void);

/**
 * @brief One pluggable engine system
 */
typedef struct {
  const char *name;        // Unique name.
  system_update_fn update; // Optional update.
  system_draw_fn draw;     // Optional draw.
  bool active;             // Whether it runs.
} system_t;

/**
 * @brief An ordered list of systems
 */
typedef struct {
  system_t items[SYSTEMS_MAX]; // Systems in run order.
  int count;                   // Number registered.
} systems_t;

/**
 * @brief Empty the list
 *
 * @param s systems
 * @return none
 */
void systems_init(systems_t *s);

/**
 * @brief Append a system
 *
 * @param s systems
 * @param sys system to copy, must have a name
 * @return false when full or the name exists
 */
bool systems_add(systems_t *s, const system_t *sys);

/**
 * @brief Index of a system by name
 *
 * @param s systems
 * @param name name
 * @return index, or -1
 */
int systems_find(const systems_t *s, const char *name);

/**
 * @brief Turn a system on or off
 *
 * @param s systems
 * @param name name
 * @param on new active flag
 * @return false when the name is unknown
 */
bool systems_set_active(systems_t *s, const char *name, bool on);

/**
 * @brief Run every active update in order
 *
 * @param s systems
 * @param dt seconds since the last frame
 * @return none
 */
void systems_update(systems_t *s, float dt);

/**
 * @brief Run every active draw in order
 *
 * @param s systems
 * @return none
 */
void systems_draw(systems_t *s);

/**
 * @brief Number of registered systems
 *
 * @param s systems
 * @return count
 */
int systems_count(const systems_t *s);

#endif // SYSTEMS_H
```

```c
// src/systems.c
#include "systems.h"
#include <string.h>

void systems_init(systems_t *s) { s->count = 0; }

int systems_find(const systems_t *s, const char *name) {
  for (int i = 0; i < s->count; ++i)
    if (strcmp(s->items[i].name, name) == 0)
      return i;
  return -1;
}

bool systems_add(systems_t *s, const system_t *sys) {
  if (s->count >= SYSTEMS_MAX || sys->name == NULL)
    return false;
  if (systems_find(s, sys->name) >= 0)
    return false;
  s->items[s->count++] = *sys;
  return true;
}

bool systems_set_active(systems_t *s, const char *name, bool on) {
  int i = systems_find(s, name);
  if (i < 0)
    return false;
  s->items[i].active = on;
  return true;
}

void systems_update(systems_t *s, float dt) {
  for (int i = 0; i < s->count; ++i)
    if (s->items[i].active && s->items[i].update)
      s->items[i].update(dt);
}

void systems_draw(systems_t *s) {
  for (int i = 0; i < s->count; ++i)
    if (s->items[i].active && s->items[i].draw)
      s->items[i].draw();
}

int systems_count(const systems_t *s) { return s->count; }
```

```c
// src/engine.h
#ifndef ENGINE_H
#define ENGINE_H

#include "systems.h"

/**
 * @brief Window settings and the registered systems
 */
typedef struct {
  const char *title; // Window title.
  int width;         // Window width in pixels.
  int height;        // Window height in pixels.
  systems_t systems; // Systems in run order.
} engine_t;

/**
 * @brief Fill the settings and empty the systems
 *
 * @param e engine
 * @param title window title
 * @param width window width in pixels
 * @param height window height in pixels
 * @return none
 */
void engine_init(engine_t *e, const char *title, int width, int height);

/**
 * @brief Open the window and run until it closes
 *
 * @param e engine
 * @return none
 */
void engine_run(engine_t *e);

#endif // ENGINE_H
```

```c
// src/engine.c
#include "engine.h"
#include "raylib.h"

void engine_init(engine_t *e, const char *title, int width, int height) {
  e->title = title, e->width = width, e->height = height;
  systems_init(&e->systems);
}

/**
 * @brief Run one frame: update, then draw
 *
 * @param e engine
 * @return none
 */
static void frame(engine_t *e) {
  float dt = GetFrameTime();
  systems_update(&e->systems, dt);
  BeginDrawing();
  ClearBackground(RAYWHITE);
  systems_draw(&e->systems);
  EndDrawing();
}

void engine_run(engine_t *e) {
  InitWindow(e->width, e->height, e->title);
  SetTargetFPS(60);
  while (!WindowShouldClose())
    frame(e);
  CloseWindow();
}
```

```c
// src/game.c
#include "game.h"
#include "engine.h"
#include "raylib.h"
#include "raymath.h"
#include <stddef.h>

// Player square size in pixels.
#define PLAYER_SIZE 32.0f
// Half the player size.
#define HALF (PLAYER_SIZE / 2.0f)
// Player speed in pixels per second.
#define SPEED 260.0f

// Player center in screen pixels.
static Vector2 player;

/**
 * @brief Move the player from the keys
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void input_update(float dt) {
  float dx = (float)(IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT));
  dx -= (float)(IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT));
  float dy = (float)(IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN));
  dy -= (float)(IsKeyDown(KEY_W) || IsKeyDown(KEY_UP));
  player.x = Clamp(player.x + dx * SPEED * dt, HALF, SCREEN_W - HALF);
  player.y = Clamp(player.y + dy * SPEED * dt, HALF, SCREEN_H - HALF);
}

/**
 * @brief Draw the player and the hint
 *
 * @param none
 * @return none
 */
static void render_draw(void) {
  DrawRectangle((int)(player.x - HALF), (int)(player.y - HALF),
                (int)PLAYER_SIZE, (int)PLAYER_SIZE, MAROON);
  DrawText("WASD move   Esc quit", 10, 10, 16, GRAY);
}

/**
 * @brief Register the game's systems
 *
 * @param e engine
 * @return none
 */
static void game_register(engine_t *e) {
  systems_add(&e->systems, &(system_t){"input", input_update, NULL, true});
  systems_add(&e->systems, &(system_t){"render", NULL, render_draw, true});
}

int game_run(void) {
  engine_t engine;
  player = (Vector2){SCREEN_W / 2.0f, SCREEN_H / 2.0f};
  engine_init(&engine, "kENGINE - Lesson 0x20: Engine", SCREEN_W, SCREEN_H);
  game_register(&engine);
  engine_run(&engine);
  return 0;
}
```

## Build and run

```sh
cd lessons/0x20-engine-skeleton
make run
```

## Line by line

### `system_t`

A name for lookup, two optional function pointers, and an active flag. Both callbacks may be `NULL`; a system can be update-only, draw-only, or both.

The struct is copied into the list, so the caller's compound literal `(system_t){...}` can be temporary.

### `systems_find`

Linear scan with `strcmp`. At most eight systems, so O(n) is irrelevant. Returns `-1` for missing.

### `systems_add`

```c
if (s->count >= SYSTEMS_MAX || sys->name == NULL)
  return false;
if (systems_find(s, sys->name) >= 0)
  return false;
s->items[s->count++] = *sys;
return true;
```

Capacity, name, duplicate, then copy. The `count++` appends. Returning `bool` makes failure visible instead of corrupting the list.

### `systems_set_active`

Find, then flip the flag. Unknown names return `false`. Inactive systems keep their position, so switching them back on needs no re-registration.

### `systems_update` and `systems_draw`

```c
for (int i = 0; i < s->count; ++i)
  if (s->items[i].active && s->items[i].update)
    s->items[i].update(dt);
```

Two guards: active and non-null. Then an indirect call. The draw version is identical with `draw()`.

### `engine_t` and `engine_init`

Window settings plus the system list. Init copies the settings and empties the list - the engine knows nothing about any particular game.

### `frame`

The whole engine in seven lines: measure time, update everything, bracket the draw phase, draw everything.

### `engine_run`

Open the window, cap the frame rate, loop while it should stay open, close. `WindowShouldClose` is the same input check as `0x00`.

### The game side

`player` is the only state. `input_update` moves it, `render_draw` paints it, and `game_register` adds both to the list in the right order. `game_run` wires it together in eight lines.

## Under the Hood

- **Indirect calls.** `s->items[i].update(dt)` loads the function address from memory and jumps to it. The CPU predicts it less well than a direct call, which matters at millions of calls per frame, not at eight.
- **The vtable analogy.** A struct of function pointers dispatched by index is exactly what C++ virtual tables are: per-object behavior looked up at run time. We are writing it by hand.
- **Order as dependency.** The list encodes "input before movement before draw". There is no dependency solver here; the order you register is the order that runs.
- **Active vs removed.** Deactivating keeps the slot and the order; removing would compact the array and change indices. Choose based on whether the system returns.
- **Static registration.** Systems are registered from code, not loaded from disk. A plugin architecture with `dlopen` is an exercise and brings a lifetime and ABI problem.
- **One translation unit per module.** Each `.c` is compiled alone and linked, as `0x04` explained. Headers are the interfaces between engine and game.
- **Namespace collisions.** `0x13` learned that enum constants share one namespace; engine-wide headers make prefixed names (`ENGINE_`, `SYS_`) more important, not less.
- **Where this goes.** The next lessons add asset management, error handling, palette, math, rendering, audio and entities as more systems and services. The skeleton is the shape that holds them.

## Testing

`make test` runs `tests/systems_test.c` against the real `systems.c`:

- a new list is empty
- a system is added and found by name
- a duplicate name is refused
- the list stops at `SYSTEMS_MAX`
- updates run in insertion order, recorded as `a` then `b`
- draw callbacks run
- an inactive system is skipped while the other still runs

The order test is the one that matters: the engine's correctness depends on the sequence, and a recorded trace proves it.

## Common Mistakes

- **Registering in the wrong order.** Movement before input reads stale keys.
- **Doing draw work in update or the reverse.** State changes during draw break the frame.
- **No null check before calling a callback.** `NULL` function pointers crash.
- **Duplicate names.** Lookup becomes ambiguous.
- **Removing systems mid-iteration.** The list shifts under the loop.
- **Letting the game own the loop again.** The engine's whole point is inversion of control.
- **Forgetting to include the engine header in the game.** The compiler needs the types.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make run` opens a window with a red square in the middle, and `WASD` moves it.
- In `game_register`, change the last `true` of the "render" line to `false`: the window stays empty, yet the square still moves in memory. Change it back.
- Register two systems with the same name and print what the second `systems_add` returns: it is 0, which means false.
- You can point at the only place that calls `InitWindow`. It is in `engine.c`, not in the game.

## Exercises

1. Add a `priority` field and keep the list sorted by it.
2. Add `systems_remove` and update the tests.
3. Add a fixed-timestep update using `0x0B`'s ticker inside the engine.
4. Add a per-system timer with `0x18`'s profiler and draw it.
5. Load a system from a shared library with `dlopen` and discuss the ABI risk.
6. Make the game define its systems in a `game_systems.c` and the engine stay untouched.
7. Add an event queue between systems (input pushes, movement drains).
8. Compare this architecture with an ECS: what is a system there?

## Answers

1. Add `int priority;` to `system_t`. In `systems_add`, walk back from the end while the entry before has a larger priority, moving entries up by one, and store the new one in the gap. Equal priorities then keep their registration order.
2. Find the index, move every later entry down by one, and lower `count`. Do not swap the last entry into the hole: that would change the run order. Test it with a, b, c: after removing b, the calls must be a then c.
3. Keep the ticker in `engine_t`. In `frame`, let it tell you how many ticks are due, call `systems_update` with the fixed step that many times, and draw once. At 60 ticks per second the step is always 1/60 s, whatever the frame rate.
4. Read `GetTime()` before and after each `update` call and store the difference in the system's entry. A HUD system can then draw one bar per name. It should come last, so it draws on top.
5. `dlopen` loads the file and `dlsym` returns the address of a function that fills in a `system_t`. The risk is the ABI: if the library was built when `system_t` had other fields, both sides disagree about where the data is, and the program reads garbage or crashes. Export a version number and check it first.
6. Move `input_update`, `render_draw` and `game_register` to `game_systems.c` and declare only `game_register` in its header. `engine.c` and `systems.c` do not change, which shows that the split works.
7. Put a queue in the game, let "input" push moves and let "movement" take them out. Register "input" first, or every move arrives one frame late. Lesson `0x2B` builds the queue and `0x3B` uses it this way.
8. In an ECS a system is also a function that runs every frame, but it works on all entities that have certain components. Here a system knows its own data. The ordered list of functions is the same idea in both.

## What you learned

- An engine is reusable machinery; a game is content and rules plugged into it.
- Inversion of control flips the loop: the engine calls the game.
- A system is a named update/draw callback with an active flag, stored in an ordered list.
- Function-pointer structs dispatch behavior at run time, the manual version of a vtable.
- Registration order encodes dependencies.
- Update and draw are separate phases, which later allows different rates.
- The engine/game boundary is a set of headers, compiled as separate translation units.

## Next

[Lesson 0x21 - Asset Manager](chapter-0x21-asset-manager.md): loading, caching and
releasing textures, sounds and fonts by name.
