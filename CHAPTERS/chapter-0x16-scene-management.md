# Lesson 0x16 - Scene Management

> **Before you start:** [Lesson 0x15 - Game States](chapter-0x15-game-states.md)
>
> **Goal:** give the game more than one world. A scene owns the entities and resources of one screen or level, loads them on entry, frees them on exit, and switches only at a safe point in the frame.
>
> **Files:** [`lessons/0x16-scene-management/`](../lessons/0x16-scene-management/)

Controls: `1` and `2` switch levels, `M` returns to the menu, `Esc` exits.

By the end you will be able to explain what a scene owns, why switching immediately is dangerous, what a deferred transition is, and how an old scene's memory can be freed before a new one is loaded.

## What you need

- Lesson `0x15` finished
- `clang-format` for the format check

## Scenes and states

Lesson `0x15` built a **state stack**: modes of behavior layered on top of each other. Pause overlays play; the play state survives underneath.

A **scene** is a different idea: a world with its own contents - entities, background, assets, rules - that replaces the previous one. A menu, level 1 and level 2 are not stacked; only one runs at a time. Leaving a level should release its memory entirely.

```
state stack (0x15):        scene switch (0x16):
+-----------+              menu ---> level 1 ---> level 2
|  pause    |                        (menu freed)
+-----------+              level 2 ---> menu
|  play     |
+-----------+
|  title    |
+-----------+
```

Scenes and states combine in a real engine: a `PLAY` state may host a scene manager that switches between levels. This lesson keeps the two ideas separate so each is clear.

## Why defer the switch

The naive version switches in the middle of an update:

```c
if (IsKeyPressed(KEY_ONE)) {
  darray_free(&bodies);       // free the current scene
  level_load(SCENE_LEVEL1);   // load the next
}
update_bodies(dt);           // still using the old bodies!
```

After `darray_free`, `bodies.data` points at freed memory. The next line reads it: **use after free**. It may crash, or worse, silently work with garbage.

Even without the free, switching mid-frame means half the frame ran in one world and half in another: input handled by the old scene, drawing by the new one, entities updated with the wrong rules.

The fix is a **deferred transition**: the request is recorded, and the switch happens at one known point - after all input has been read, before anything updates or draws.

```
frame N:   update_keys   sees key 1 -> scene_request(LEVEL1)  (only records it)
           update_scene  scene_apply -> free old, load new
           update_bodies moves the bodies of the NEW scene
           draw          shows the NEW scene
```

The switch happens in the same frame as the key press, but at a point where no code is in the middle of using the old bodies. A request made later in the frame, say by a body touching an exit during `update_bodies`, waits until the next frame's `update_scene`. The request is data; the switch is a step.

## The transition state

```c
typedef struct {
  scene_id_t current; // Scene running now.
  int pending;        // Requested scene, SCENE_COUNT for none.
} scene_state_t;
```

`pending` is an `int` rather than a `scene_id_t` so `SCENE_COUNT` can mean "nothing pending" - the sentinel pattern again. A request validates the id and stores it; the last request wins, because the field holds one value.

`scene_apply`:

- nothing pending -> clear and report `false`;
- pending equals current -> clear and report `false` (no reload);
- otherwise -> make it current, clear pending, report `true`.

Reporting `true` is what tells the game to run the unload/load sequence exactly once.

## Ownership

The current scene owns a dynamic array of bodies:

```c
static darray_t bodies;
static bool loaded;
```

On a switch:

```c
if (loaded)
  darray_free(&bodies);
level_load(scene_current(&state));
loaded = true;
```

`darray_free` releases the heap block from `0x10`; `level_load` initializes a fresh one and spawns the scene's bodies. The `loaded` flag prevents freeing an uninitialized array on the first frame.

This is the lifetime rule in one place: every scene allocates on entry and frees on exit. A scene that forgets leaks its world; one that frees twice corrupts the heap.

```
menu scene:      bodies = []            (capacity 0)

switch to level 1:
  free menu's bodies
  bodies = [40 bodies]                  (owned by level 1)

switch to level 2:
  free level 1's bodies
  bodies = [80 bodies]                  (owned by level 2)
```

## The scene table

```c
static const level_def_t LEVELS[SCENE_COUNT] = {
    [SCENE_MENU] = {"menu", RAYWHITE, 0, GRAY},
    [SCENE_LEVEL1] = {"level 1", (Color){30, 30, 40, 255}, 40, GREEN},
    [SCENE_LEVEL2] = {"level 2", (Color){40, 20, 30, 255}, 80, ORANGE},
};
```

Each scene's static description - name, background, body count, body color - sits in one table indexed by the enum. Adding a level is one row. Runtime state (the bodies) is separate from the description, which stays constant.

## New words

| Word | Meaning |
| --- | --- |
| scene | a world with its own contents and lifetime |
| ownership | which code is responsible for freeing a resource |
| lifetime | when a resource is created and destroyed |
| deferred transition | recording a switch to perform later |
| safe point | a place where no scene code is running mid-change |
| pending | requested but not yet applied |
| use after free | touching memory that was already released |
| double free | releasing the same memory twice |
| dangling pointer | a pointer to freed memory |
| load / unload | acquire and release a scene's resources |

## The code

```
src/
  main.c      <- entry point
  game.c      <- scenes, bodies and the loop
  game.h
  scene.c     <- deferred scene switching
  scene.h
  darray.c    <- growable array, reused from 0x10
  darray.h
tests/
  scene_test.c <- request, apply, last wins, same, invalid, none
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
// src/scene.h
#ifndef SCENE_H
#define SCENE_H

#include <stdbool.h>

/**
 * @brief The game's scenes
 */
typedef enum {
  SCENE_MENU,   // Title menu.
  SCENE_LEVEL1, // First level.
  SCENE_LEVEL2, // Second level.
  SCENE_COUNT,  // Number of scenes, not a scene.
} scene_id_t;

/**
 * @brief Active scene and the one requested for the next frame
 */
typedef struct {
  scene_id_t current; // Scene running now.
  int pending;        // Requested scene, SCENE_COUNT for none.
} scene_state_t;

/**
 * @brief Start on the menu with nothing pending
 *
 * @param s scene state
 * @return none
 */
void scene_init(scene_state_t *s);

/**
 * @brief Ask for a scene change at the next safe point
 *
 * @param s scene state
 * @param id scene, ignored when out of range
 * @return none
 */
void scene_request(scene_state_t *s, scene_id_t id);

/**
 * @brief Apply a pending change
 *
 * @param s scene state
 * @return true when the active scene changed
 */
bool scene_apply(scene_state_t *s);

/**
 * @brief Scene waiting to run
 *
 * @param s scene state
 * @return scene id, or SCENE_COUNT when nothing is pending
 */
int scene_pending(const scene_state_t *s);

/**
 * @brief Scene running now
 *
 * @param s scene state
 * @return scene id
 */
scene_id_t scene_current(const scene_state_t *s);

#endif // SCENE_H
```

```c
// src/scene.c
#include "scene.h"

void scene_init(scene_state_t *s) {
  s->current = SCENE_MENU;
  s->pending = SCENE_COUNT;
}

void scene_request(scene_state_t *s, scene_id_t id) {
  if (id >= 0 && id < SCENE_COUNT)
    s->pending = id;
}

bool scene_apply(scene_state_t *s) {
  if (s->pending == SCENE_COUNT || (scene_id_t)s->pending == s->current) {
    s->pending = SCENE_COUNT;
    return false;
  }
  s->current = (scene_id_t)s->pending, s->pending = SCENE_COUNT;
  return true;
}

int scene_pending(const scene_state_t *s) { return s->pending; }

scene_id_t scene_current(const scene_state_t *s) { return s->current; }
```

```c
// src/darray.h
#ifndef DARRAY_H
#define DARRAY_H

#include <stddef.h>

// Capacity of a new array once it first grows.
#define DARRAY_FIRST 8

/**
 * @brief A growable array of fixed-size elements
 */
typedef struct {
  void *data;   // Element storage.
  int count;    // Live elements.
  int capacity; // Allocated elements.
  size_t elem;  // Size of one element in bytes.
} darray_t;

/**
 * @brief Start an empty array
 *
 * @param a array
 * @param elem size of one element in bytes
 * @return none
 */
void darray_init(darray_t *a, size_t elem);

/**
 * @brief Release the storage
 *
 * @param a array
 * @return none
 */
void darray_free(darray_t *a);

/**
 * @brief Drop every element but keep the storage
 *
 * @param a array
 * @return none
 */
void darray_clear(darray_t *a);

/**
 * @brief Copy one element to the end, growing when full
 *
 * @param a array
 * @param value address of the element to copy, may be inside this array
 * @return pointer to the stored copy, or NULL when out of memory
 */
void *darray_push(darray_t *a, const void *value);

/**
 * @brief Address of one element
 *
 * @param a array
 * @param i index
 * @return element address, or NULL when out of range
 */
void *darray_at(darray_t *a, int i);

#endif // DARRAY_H
```

```c
// src/darray.c
#include "darray.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// Offset of a value that is not stored in the array.
#define OUTSIDE SIZE_MAX

/**
 * @brief Address of slot i, live or not
 *
 * @param a array
 * @param i index
 * @return byte address
 */
static unsigned char *darray_slot(const darray_t *a, int i) {
  return (unsigned char *)a->data + (size_t)i * a->elem;
}

/**
 * @brief Capacity after one growth
 *
 * @param a array
 * @return doubled capacity, or DARRAY_FIRST
 */
static int next_capacity(const darray_t *a) {
  return a->capacity ? a->capacity * 2 : DARRAY_FIRST;
}

/**
 * @brief Reallocate storage for a new capacity
 *
 * @param a array
 * @param cap new capacity in elements
 * @return new storage, or NULL on overflow or out of memory
 */
static void *grow_data(const darray_t *a, int cap) {
  if ((size_t)cap > SIZE_MAX / a->elem)
    return NULL;
  return realloc(a->data, (size_t)cap * a->elem);
}

/**
 * @brief Double the capacity, keeping the elements
 *
 * @param a array
 * @return true on success
 */
static bool darray_grow(darray_t *a) {
  int cap = next_capacity(a);
  void *data;
  if ((data = grow_data(a, cap)) == NULL)
    return false;
  a->data = data, a->capacity = cap;
  return true;
}

/**
 * @brief Byte offset of an address inside the live elements
 *
 * @param a array
 * @param value address to look for
 * @return offset in bytes, or OUTSIDE when the address is elsewhere
 */
static size_t offset_of(const darray_t *a, const void *value) {
  uintptr_t base = (uintptr_t)a->data, v = (uintptr_t)value;
  bool inside = v >= base && v - base < (size_t)a->count * a->elem;
  return inside ? (size_t)(v - base) : OUTSIDE;
}

/**
 * @brief Where a value lives now that the storage may have moved
 *
 * @param a array
 * @param value address before growing
 * @param off offset from offset_of
 * @return address to copy from
 */
static const void *value_now(const darray_t *a, const void *value, size_t off) {
  return off == OUTSIDE ? value : (const unsigned char *)a->data + off;
}

void darray_init(darray_t *a, size_t elem) {
  a->data = NULL;
  a->count = 0;
  a->capacity = 0;
  a->elem = elem;
}

void darray_free(darray_t *a) {
  free(a->data);
  a->data = NULL;
  a->count = 0;
  a->capacity = 0;
}

void darray_clear(darray_t *a) { a->count = 0; }

void *darray_push(darray_t *a, const void *value) {
  size_t off = offset_of(a, value);
  if (a->count == a->capacity && !darray_grow(a))
    return NULL;
  const void *from = value_now(a, value, off);
  return memcpy(darray_slot(a, a->count++), from, a->elem);
}

void *darray_at(darray_t *a, int i) {
  if (i < 0 || i >= a->count)
    return NULL;
  return darray_slot(a, i);
}
```

```c
// src/game.c
#include "game.h"
#include "scene.h"
#include "darray.h"
#include "raylib.h"
#include "raymath.h"

// Body radius in pixels.
#define RADIUS 6.0f
// Speed range in pixels per second.
#define SPEED 140

/**
 * @brief One bouncing body
 */
typedef struct {
  Vector2 pos; // Center in screen pixels.
  Vector2 vel; // Velocity in pixels per second.
  Color color; // Fill color.
} body_t;

/**
 * @brief Static description of a scene
 */
typedef struct {
  const char *name; // Display name.
  Color bg;         // Background color.
  int bodies;       // Bodies to spawn on enter.
  Color body_color; // Body color.
} level_def_t;

// Scene descriptions indexed by scene id.
static const level_def_t LEVELS[SCENE_COUNT] = {
    [SCENE_MENU] = {"menu", RAYWHITE, 0, GRAY},
    [SCENE_LEVEL1] = {"level 1", (Color){30, 30, 40, 255}, 40, GREEN},
    [SCENE_LEVEL2] = {"level 2", (Color){40, 20, 30, 255}, 80, ORANGE},
};

// Scene switcher.
static scene_state_t state;
// Bodies owned by the current scene.
static darray_t bodies;
// Whether bodies holds a loaded scene.
static bool loaded;

/**
 * @brief Add one body with a random position and velocity
 *
 * @param color fill color
 * @return none
 */
static void spawn(Color color) {
  Vector2 pos = {(float)GetRandomValue(0, SCREEN_W),
                 (float)GetRandomValue(0, SCREEN_H)};
  Vector2 vel = {(float)GetRandomValue(-SPEED, SPEED),
                 (float)GetRandomValue(-SPEED, SPEED)};
  body_t b = {pos, vel, color};
  darray_push(&bodies, &b);
}

/**
 * @brief Load the bodies of one scene
 *
 * @param id scene
 * @return none
 */
static void level_load(scene_id_t id) {
  const level_def_t *l = &LEVELS[id];
  darray_init(&bodies, sizeof(body_t));
  for (int i = 0; i < l->bodies; ++i)
    spawn(l->body_color);
}

/**
 * @brief Reverse a velocity and pull a coordinate back inside
 *
 * @param pos coordinate
 * @param vel velocity on that axis
 * @param min smallest allowed value
 * @param max largest allowed value
 * @return none
 */
static void bounce(float *pos, float *vel, float min, float max) {
  if (*pos < min || *pos > max)
    *vel = -*vel, *pos = Clamp(*pos, min, max);
}

/**
 * @brief Move one body and keep it inside the window
 *
 * @param b body
 * @param dt seconds since the last frame
 * @return none
 */
static void update_body(body_t *b, float dt) {
  b->pos.x += b->vel.x * dt;
  b->pos.y += b->vel.y * dt;
  bounce(&b->pos.x, &b->vel.x, 0.0f, (float)SCREEN_W);
  bounce(&b->pos.y, &b->vel.y, 0.0f, (float)SCREEN_H);
}

/**
 * @brief Move every body
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_bodies(float dt) {
  for (int i = 0; i < bodies.count; ++i)
    update_body(darray_at(&bodies, i), dt);
}

/**
 * @brief Draw every body
 *
 * @param none
 * @return none
 */
static void draw_bodies(void) {
  for (int i = 0; i < bodies.count; ++i) {
    body_t *b = darray_at(&bodies, i);
    DrawCircleV(b->pos, RADIUS, b->color);
  }
}

/**
 * @brief Read the scene keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_ONE))
    scene_request(&state, SCENE_LEVEL1);
  if (IsKeyPressed(KEY_TWO))
    scene_request(&state, SCENE_LEVEL2);
  if (IsKeyPressed(KEY_M))
    scene_request(&state, SCENE_MENU);
}

/**
 * @brief Apply a pending scene change, unloading the old scene
 *
 * @param none
 * @return none
 */
static void update_scene(void) {
  if (!scene_apply(&state))
    return;
  if (loaded)
    darray_free(&bodies);
  level_load(scene_current(&state));
  loaded = true;
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_keys();
  update_scene();
  update_bodies(dt);
}

/**
 * @brief Draw the scene statistics and the key hints
 *
 * @param l current level description
 * @return none
 */
static void draw_hud(const level_def_t *l) {
  DrawRectangle(0, 0, SCREEN_W, 50, (Color){0, 0, 0, 120});
  DrawText(TextFormat("scene: %s   bodies: %d", l->name, bodies.count), 10, 10,
           16, WHITE);
  DrawText("1/2: levels   M: menu   Esc: quit", 10, 30, 16, LIGHTGRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  const level_def_t *l = &LEVELS[scene_current(&state)];
  BeginDrawing();
  ClearBackground(l->bg);
  draw_bodies();
  draw_hud(l);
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
 * @brief Start the menu scene
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  scene_init(&state);
  level_load(SCENE_MENU);
  loaded = true;
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x16: Scenes");
  game_init();
  loop();
  darray_free(&bodies);
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x16-scene-management
make run
```

Press `1` and `2` to jump between levels: the background, the body count and their color change, and the HUD shows the scene name. `M` returns to the menu.

## Line by line

### `scene_state_t`

`current` is what runs; `pending` is what was requested. Keeping them separate is the entire safety mechanism. `pending` is an `int` so `SCENE_COUNT` can mean "none".

### `scene_init`

Menu active, nothing pending. The enum values are integers, so assigning `SCENE_MENU` is assigning `0`.

### `scene_request`

```c
if (id >= 0 && id < SCENE_COUNT)
  s->pending = id;
```

Validate, then record. It deliberately does not touch `current` - the request is not the switch. A second request overwrites the first: last wins.

### `scene_apply`

```c
if (s->pending == SCENE_COUNT || (scene_id_t)s->pending == s->current) {
  s->pending = SCENE_COUNT;
  return false;
}
s->current = (scene_id_t)s->pending, s->pending = SCENE_COUNT;
return true;
```

Three outcomes in one function: nothing pending, the same scene, or a real change. The pending field is always cleared. The `true` return is the caller's signal to unload and load.

### `scene_pending` and `scene_current`

Small accessors that keep the fields read-only from outside. The cast away from enum sidesteps a signed/unsigned warning.

### `level_def_t` and `LEVELS`

The static description of each scene. The table is indexed by enum and initialized with designated initializers, so row order does not matter and missing rows would be zeroed.

### `bodies` and `loaded`

The dynamic half: the entities owned by the current scene. `loaded` distinguishes "an initialized empty scene" from "nothing loaded yet", which prevents freeing garbage on the first frame.

### `spawn` and `level_load`

`spawn` builds a body with a random position and velocity and pushes a copy into the array. `level_load` initializes the array for this scene and spawns as many as the description says.

### `update_scene`

```c
if (!scene_apply(&state))
  return;
if (loaded)
  darray_free(&bodies);
level_load(scene_current(&state));
loaded = true;
```

This is the only place scenes are freed and loaded. Old first, then new. One function, one point of truth. `darray_free` releases the heap block from `0x10`; the new `level_load` calls `darray_init`.

### `update_keys` and `update`

Keys only *request*. `update` then applies, then updates the new scene's bodies - so the switch has one fixed place, and every body updated or drawn in a frame belongs to the same scene.

### `bounce`, `update_body`, `update_bodies`, `draw_bodies`

The clamp-and-flip pattern from `0x03` and the array walk from `0x10`.

### `draw_hud` and `draw`

The HUD sits on a translucent black bar so it reads on any background. `draw` looks up the current scene's description and paints its background.

### `game_init` and `game_run`

Load the menu once, then enter the loop. On exit the current scene's bodies are freed and the window closes.

## Under the hood

- **Use after free.** `free` does not erase memory or null pointers; it marks the block reusable. Reading through a stale pointer may return old bytes - which is why the bug can pass tests and fail later. ASan catches it; a plain run may not.
- **Double free.** Freeing the same block twice corrupts the allocator's bookkeeping. The `loaded` flag and the single `update_scene` path prevent it.
- **Why defer.** Applying a switch at one fixed point, before the bodies update, means no scene callback is on the stack when memory changes. That is the same reason event queues buffer actions until a safe point.
- **Loading screens.** A real engine may load the next scene asynchronously while the old one shows a "loading" state, then swap when ready. The pending field becomes a job handle and the swap waits for completion.
- **Assets shared between scenes.** Bodies are owned per scene, but textures and sounds are often shared. Managing them needs reference counts or a central asset cache - a later lesson.
- **Scene as struct.** Storing the description in a table and the runtime data in globals works for one active scene. A larger engine gives each scene a struct instance and stores it in an arena.
- **Enums as indices.** `LEVELS[scene_current(&state)]` is valid only because every scene has a row and the value is always in range. The sentinel is never used as an index.
- **The switch is a state machine.** Two fields, three outcomes, and a boolean saying whether to act. Small state machines are everywhere.

## Testing

`make test` runs `tests/scene_test.c` against the real `scene.c`:

- init starts on the menu with nothing pending
- a request changes only `pending`, and applying changes `current` and clears it
- the last of several requests wins
- requesting the current scene reports no change
- out-of-range ids are ignored
- applying with nothing pending reports no change

The same-scene test matters: without it, pressing `1` while on level 1 would free and reload the level for nothing.

## Common mistakes

- **Switching inside update.** Freeing the scene you are updating is use after free.
- **Forgetting to clear `pending`.** The switch repeats every frame.
- **Reloading the same scene.** Check `pending != current`.
- **Double free.** One owner and one unload path.
- **Freeing before loading.** If loading fails you have no scene; load into a fresh structure, then swap.
- **Exposing the raw array.** Accessors and bounds checks keep ownership clear.
- **Ignoring invalid ids.** A cast can produce any integer.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Level 1 shows 40 bodies and level 2 shows 80.
- `M` returns to the menu with no bodies.
- Switching back and forth many times does not slow the game down.
- `make test` finishes without an assertion message.

## Exercises

1. Add a third level with its own body count and color.
2. Add a "loading" scene shown for one frame between switches.
3. Keep the previous scene alive and draw it faded behind the new one.
4. Store the scene description inside a `scene_t` struct instance instead of a static table.
5. Refuse to switch while the current scene has unsaved changes, with a confirm state.
6. Add a transition counter to the HUD so you can see each switch happen once.
7. Load the bodies from a Tiled map later, when the map loader exists.
8. Write a test that requests and applies 100 switches and checks the current id.

## Answers

1. Add an id before `SCENE_COUNT`, a table row and a key. No function has to change.
2. Request the loading scene first, and let it request the real one after it has been drawn once.
3. You need two body arrays, and the old one may be freed only after the fade. This is why most games fade to black instead.
4. A table is fixed when compiling. A struct instance can be filled at run time, for example from a file.
5. Do not call `scene_request` yet. Push a confirm state from `0x15` and request the switch when the player says yes.
6. Count when `scene_apply` returns `true`. The number rises by exactly 1 per switch.
7. Replace the body count in the table by a file name, and let the enter function load it. The loader comes in `0x1B`.
8. Alternate between two ids. After each `scene_apply`, check `scene_current` and that `scene_pending` is `SCENE_COUNT`.

## What you learned

- A scene owns a world's contents and lifetime; switching unloads the old world and loads the new one.
- Deferred transitions record a request and apply it at a safe point, avoiding use after free and half-updated frames.
- `current` and `pending` keep "what runs" separate from "what was asked for".
- Ownership means one unload path and one load path, guarded by a `loaded` flag.
- A description table indexed by enum keeps static scene data out of the runtime state.
- A switch is a tiny state machine with three outcomes.

## Next

[Lesson 0x17 - Save and Load](chapter-0x17-save-and-load.md): writing versioned
save files that survive changes to the game.
