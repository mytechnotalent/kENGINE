# Lesson 0x31 - Entity Component System

> **Before you start:** [Lesson 0x30 - Text Renderer](chapter-0x30-text-renderer.md)
>
> **Goal:** structure a game world as entities (ids), components (data) and systems (behavior). Spawn and destroy entities with reusable slots and generation-checked handles, attach components by bitmask, and run systems that iterate matching entities.
>
> **Files:** [`lessons/0x31-entity-component-system/`](../lessons/0x31-entity-component-system/)

Controls: hold left mouse to spawn particles, `Esc` exits. The HUD shows live entities and free slots.

By the end you will be able to explain why composition beats deep inheritance, what an entity handle is, how a generation counter prevents stale-handle bugs, how a component mask works, and what a system iterates.

## What you need

- Lesson `0x30` finished
- `clang-format` for the format check

## The problem with deep hierarchies

Object-oriented game code tends to grow like this:

```
GameObject
  Actor
    Enemy
      FlyingEnemy
        FlyingEnemyWithGun
    Player
    Item
```

Every new combination needs a new class, behavior gets duplicated across branches, and a "flying enemy that is also a pickup" cannot exist. Multiple inheritance makes it worse.

Composition says: build objects from parts.

```
entity 17 = [position] [velocity] [health] [ai]
entity 23 = [position] [sprite]
entity 42 = [position] [velocity] [sprite] [lifetime]
```

An entity is an id; the parts are data; behavior lives in systems that process every entity having the parts they need. Adding a capability is adding a component, not editing a class tree.

## The three parts

```
entities:  17, 23, 42 ...               only numbers
components: pos, vel, hp ...            plain data attached to an entity
systems:    move, cull, render ...      loops over entities with a mask
```

- **Entity:** a handle, not an object. It has no behavior and no data of its own.
- **Component:** a struct of data. `Vector2 pos`, `Vector2 vel`, `int hp`.
- **System:** a function. For each entity with `POS | VEL`, integrate.

This is data-oriented design: the data is in arrays, and code walks it in cache-friendly order.

## Handles and generations

The subtle part is destruction. If an entity is index 3 and it dies, index 3 is reused. An old pointer or id "3" would silently control the new entity - the classic **ABA problem**.

The fix is a **generation counter**:

```c
typedef struct {
  int index;      // Slot index.
  int generation; // Validity stamp.
} entity_t;
```

Each slot stores its generation. Spawning returns `{index, generation}`. Destroying increments the slot's generation and recycles the index. A stale handle has the old generation and is rejected:

```
spawn  -> {3, 0}
destroy   slot 3 generation becomes 1, index recycled
spawn  -> {3, 1}
{3, 0} is dead: wrong generation
{3, 1} is alive
```

The same idea appeared for assets in `0x21`'s exercises and is how file handles, HTTP caches and allocators detect use-after-free.

## Slots, free list and high-water mark

```c
slot_t slots[ECS_MAX];
bool alive[ECS_MAX];
int free_list[ECS_MAX];
int free_count;
int live_count;
int next;
```

- `next` is the first never-used index - allocation when the free list is empty.
- `free_list` holds recycled indices; destroy pushes, spawn pops.
- `alive` marks used slots.
- `live_count` is the number of live entities.

Spawn: pop the free list if possible, otherwise take `next`. Destroy: mark dead, bump the generation, push to the free list.

`world_init` must zero everything. Resetting only the counters would leave old `alive` flags and generations behind. The test `test_init` fills a whole world with the byte `0x5A` first, the way leftover memory looks, and checks that nothing of it survives.

## Component masks

One bit per component:

```c
#define COMP_POS 1u
#define COMP_VEL 2u
#define COMP_HP  4u
```

Attach with `mask |= bits`; query with `(mask & want) == want`. The query asks "has all of these". A system for movement wants `POS | VEL`:

```
entity A: mask 0b011  (POS | VEL)  -> moves
entity B: mask 0b001  (POS)        -> skipped
entity C: mask 0b111  (POS|VEL|HP) -> moves
```

Masks make membership a single bitwise test, and a system's requirement is one constant.

## Systems

A system is a function over the world:

```c
void system_move(world_t *w, float dt) {
  for (int i = 0; i < w->next; ++i)
    if (w->alive[i] && has_motion(&w->slots[i])) {
      w->slots[i].pos.x += w->slots[i].vel.x * dt;
      w->slots[i].pos.y += w->slots[i].vel.y * dt;
    }
}
```

It iterates slots, checks liveness and the component mask, and updates data. The system knows nothing about particles specifically - `system_cull` destroys anything that has a position outside the bounds, regardless of type.

This AoS layout (all components of one entity together) is simple but not the fastest: a move system touches pos and vel interleaved with hp and mask. A real ECS stores each component in its own contiguous array (SoA), so a system reads exactly the arrays it needs.

## The demo

Clicking spawns particles - entities with position and velocity. `system_move` integrates them, `system_cull` destroys those that leave the window, and the renderer draws every live entity. The HUD shows live and free counts, which move as entities are born and die.

## New words

| Word | Meaning |
| --- | --- |
| entity | an id with no data or behavior of its own |
| component | a struct of data attached to an entity |
| system | a function iterating entities that match a mask |
| handle | entity id plus generation |
| generation | counter that invalidates stale handles |
| slot | array position holding one entity's data |
| free list | recycled slot indices |
| mask | bitset of attached components |
| archetype | (advanced) group of entities with identical masks |
| SoA / AoS | struct-of-arrays / array-of-structs layout |
| data-oriented design | organize data for the systems that walk it |

## The code

```
src/
  main.c      <- entry point
  game.c      <- spawn bursts, run systems, draw
  game.h
  ecs.c       <- world, handles, components and systems
  ecs.h
tests/
  ecs_test.c  <- spawn, destroy, reuse, double destroy, capacity,
                  components, move, cull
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
// src/ecs.h
#ifndef ECS_H
#define ECS_H

#include "raylib.h"
#include <stdbool.h>

// Maximum entities at once.
#define ECS_MAX 256

// Component bits.
#define COMP_POS 1u
#define COMP_VEL 2u
#define COMP_HP 4u

/**
 * @brief An entity handle: a slot and the generation it had
 */
typedef struct {
  int index;      // Slot index.
  int generation; // Validity stamp.
} entity_t;

/**
 * @brief Component data for one slot
 */
typedef struct {
  Vector2 pos;    // Position.
  Vector2 vel;    // Velocity.
  int hp;         // Health.
  unsigned mask;  // Components present.
  int generation; // Validity stamp.
} slot_t;

/**
 * @brief All entities and their component data
 */
typedef struct {
  slot_t slots[ECS_MAX];  // Data per slot.
  bool alive[ECS_MAX];    // Slot in use.
  int free_list[ECS_MAX]; // Recycled indices.
  int free_count;         // Recycled count.
  int live_count;         // Live entities.
  int next;               // First never-used index.
} world_t;

/**
 * @brief Axis-aligned bounds for culling
 */
typedef struct {
  float min_x, min_y; // Lower corner.
  float max_x, max_y; // Upper corner.
} bounds_t;

/**
 * @brief Empty the world
 *
 * @param w world
 * @return none
 */
void world_init(world_t *w);

/**
 * @brief Create an entity, reusing a slot when possible
 *
 * @param w world
 * @return handle, or {-1, -1} when full
 */
entity_t world_spawn(world_t *w);

/**
 * @brief Whether a handle still refers to a live entity
 *
 * @param w world
 * @param e handle
 * @return true when alive and matching generation
 */
bool world_alive(const world_t *w, entity_t e);

/**
 * @brief Destroy an entity, invalidating its handles
 *
 * @param w world
 * @param e handle
 * @return none
 */
void world_destroy(world_t *w, entity_t e);

/**
 * @brief Component data for a live entity
 *
 * @param w world
 * @param e handle
 * @return slot, or NULL when stale
 */
slot_t *world_get(world_t *w, entity_t e);

/**
 * @brief Add components to an entity
 *
 * @param w world
 * @param e handle
 * @param mask bits to add
 * @return false when the handle is stale
 */
bool world_add(world_t *w, entity_t e, unsigned mask);

/**
 * @brief Whether an entity has all the components in a mask
 *
 * @param w world
 * @param e handle
 * @param mask wanted bits
 * @return true when all are present
 */
bool world_has(const world_t *w, entity_t e, unsigned mask);

/**
 * @brief Move every entity that has position and velocity
 *
 * @param w world
 * @param dt seconds since the last frame
 * @return none
 */
void system_move(world_t *w, float dt);

/**
 * @brief Destroy every entity outside the bounds
 *
 * @param w world
 * @param b bounds
 * @return none
 */
void system_cull(world_t *w, const bounds_t *b);

#endif // ECS_H
```

```c
// src/ecs.c
#include "ecs.h"
#include <stddef.h>
#include <string.h>

void world_init(world_t *w) { memset(w, 0, sizeof(*w)); }

/**
 * @brief Take a recycled slot, or the first never-used one
 *
 * @param w world
 * @return slot index, or -1 when full
 */
static int take_slot(world_t *w) {
  if (w->free_count > 0)
    return w->free_list[--w->free_count];
  return w->next < ECS_MAX ? w->next++ : -1;
}

entity_t world_spawn(world_t *w) {
  int i = take_slot(w);
  if (i < 0)
    return (entity_t){-1, -1};
  w->slots[i] = (slot_t){.generation = w->slots[i].generation};
  w->alive[i] = true, ++w->live_count;
  return (entity_t){i, w->slots[i].generation};
}

bool world_alive(const world_t *w, entity_t e) {
  return e.index >= 0 && e.index < ECS_MAX && w->alive[e.index] &&
         w->slots[e.index].generation == e.generation;
}

void world_destroy(world_t *w, entity_t e) {
  if (!world_alive(w, e))
    return;
  w->alive[e.index] = false;
  ++w->slots[e.index].generation;
  w->free_list[w->free_count++] = e.index;
  --w->live_count;
}

slot_t *world_get(world_t *w, entity_t e) {
  if (!world_alive(w, e))
    return NULL;
  return &w->slots[e.index];
}

bool world_add(world_t *w, entity_t e, unsigned mask) {
  slot_t *s = world_get(w, e);
  if (s == NULL)
    return false;
  s->mask |= mask;
  return true;
}

bool world_has(const world_t *w, entity_t e, unsigned mask) {
  if (!world_alive(w, e))
    return false;
  return (w->slots[e.index].mask & mask) == mask;
}

/**
 * @brief Whether a slot has position and velocity
 *
 * @param s slot
 * @return true when both are present
 */
static bool has_motion(const slot_t *s) {
  return (s->mask & (COMP_POS | COMP_VEL)) == (COMP_POS | COMP_VEL);
}

void system_move(world_t *w, float dt) {
  for (int i = 0; i < w->next; ++i)
    if (w->alive[i] && has_motion(&w->slots[i])) {
      w->slots[i].pos.x += w->slots[i].vel.x * dt;
      w->slots[i].pos.y += w->slots[i].vel.y * dt;
    }
}

/**
 * @brief Whether a slot has a position outside the bounds
 *
 * @param s slot
 * @param b bounds
 * @return true when it has a position and that position is outside
 */
static bool outside(const slot_t *s, const bounds_t *b) {
  if (!(s->mask & COMP_POS))
    return false;
  return s->pos.x < b->min_x || s->pos.y < b->min_y || s->pos.x > b->max_x ||
         s->pos.y > b->max_y;
}

void system_cull(world_t *w, const bounds_t *b) {
  for (int i = 0; i < w->next; ++i)
    if (w->alive[i] && outside(&w->slots[i], b))
      world_destroy(w, (entity_t){i, w->slots[i].generation});
}
```

```c
// src/game.c
#include "game.h"
#include "ecs.h"
#include "raylib.h"
#include <stddef.h>

// Particles spawned per frame while the mouse is held.
#define BURST 8
// Speed range in pixels per second.
#define SPEED 220
// Particle radius in pixels.
#define RADIUS 4.0f

// The world.
static world_t world;

/**
 * @brief Random velocity for a particle
 *
 * @param none
 * @return velocity in pixels per second
 */
static Vector2 random_velocity(void) {
  return (Vector2){(float)GetRandomValue(-SPEED, SPEED),
                   (float)GetRandomValue(-SPEED, SPEED)};
}

/**
 * @brief Spawn one particle with position and velocity
 *
 * @param at center in screen pixels
 * @return none
 */
static void spawn_one(Vector2 at) {
  entity_t e = world_spawn(&world);
  if (e.index < 0 || !world_add(&world, e, COMP_POS | COMP_VEL))
    return;
  slot_t *s = world_get(&world, e);
  s->pos = at, s->vel = random_velocity();
}

/**
 * @brief Spawn a burst of particles
 *
 * @param at center in screen pixels
 * @return none
 */
static void spawn_burst(Vector2 at) {
  for (int i = 0; i < BURST; ++i)
    spawn_one(at);
}

/**
 * @brief Spawn, move and cull this frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    spawn_burst(GetMousePosition());
  system_move(&world, GetFrameTime());
  bounds_t box = {0, 0, (float)SCREEN_W, (float)SCREEN_H};
  system_cull(&world, &box);
}

/**
 * @brief Draw every live entity
 *
 * @param none
 * @return none
 */
static void draw_entities(void) {
  for (int i = 0; i < world.next; ++i)
    if (world.alive[i])
      DrawCircleV(world.slots[i].pos, RADIUS, MAROON);
}

/**
 * @brief Draw the statistics and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(
      TextFormat("entities %d   free %d", world.live_count, world.free_count),
      10, 10, 16, DARKGRAY);
  DrawText("hold click to spawn   Esc: quit", 10, 30, 16, GRAY);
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
  draw_entities();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x31: ECS");
  world_init(&world);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x31-entity-component-system
make run
```

Hold the mouse: particles appear, fly, leave the window and are destroyed. The free count rises as they die.

## Line by line

### `world_init`

`memset` zeroes the whole world: slots, alive flags, counters and generations. A partial reset leaves garbage that `world_alive` might accept.

### `take_slot`

Three cases: pop a recycled index when there is one, otherwise hand out the next never-used index, otherwise -1 because the world is full.

### `world_spawn`

Take a slot, wipe it, mark it alive, count it, and return the handle with the slot's current generation.

The wipe is one line: `(slot_t){.generation = ...}` builds a slot where every field is zero except the generation, which is copied from the old one. Position, velocity, health and mask all start clean. Suppose the last owner of slot 0 died at (500, 500) with 7 health. Without the wipe, a new door spawned into slot 0 would begin life at (500, 500) with 7 health that nobody gave it.

### `world_alive`

The heart of the handle system: index in range, slot alive, **and the generation matches**. Any one failing means the handle is stale.

### `world_destroy`

Validate the handle first (destroying twice is a no-op), mark dead, **bump the generation**, recycle the index, decrement the count. The generation bump is what invalidates old handles.

### `world_get`, `world_add`, `world_has`

`get` returns the slot or `NULL` for stale handles. `add` ORs the mask in. `has` checks `(mask & want) == want` - all requested bits.

### `has_motion` and `system_move`

The system's query is one predicate. It iterates the used range, skips dead slots, and integrates matching ones. A slot with position but no velocity is untouched.

### `outside` and `system_cull`

`outside` first asks whether the entity *has* a position. A score counter or a timer is an entity without a place in the world, so it cannot be outside of it, and `system_cull` leaves it alone. This is the same rule as `has_motion`: a system touches only entities that carry the component it reads.

Builds a handle from the slot's index and generation and calls `world_destroy` - the entity API, not direct field pokes. Destroying during the forward loop is safe because we never revisit indices.

### The game

Spawning attaches `POS | VEL` and fills the data. The systems run every frame. Drawing walks the slots and draws the alive ones - rendering is itself a system, reading the same world.

## Under the hood

- **Archetypes.** A full ECS groups entities by their exact mask (an archetype), storing components in per-archetype arrays. Iterating a system walks only matching archetypes - no per-entity mask check. This lesson's single array with a mask is the simple version.
- **Sparse sets.** Another layout: each component type has a dense array plus a sparse index from entity to array position. Fast add/remove, fast queries, some indirection.
- **SoA and cache.** Separate arrays per component mean a move system streams pos and vel contiguously instead of pulling whole slots. For millions of entities that is the difference between seconds and milliseconds.
- **Generation wrap.** After 2^31 destructions of one slot the generation could wrap into the past. Real engines use 32-bit generations and accept the astronomically unlikely case, or never reuse.
- **Free list order.** LIFO reuse is cache-friendly (recently freed slots are hot) but makes iteration order nondeterministic across runs if spawning order varies. Determinism-minded engines sort or use a stable allocator.
- **Destroy during iteration.** Forward loops are safe if you do not revisit. Backward loops or deferred destruction lists are common too.
- **Serialization.** Saving a world means saving slots, masks and counters - or reconstructing it from spawn records. The handle system makes references in save data possible (with a validation pass on load).
- **ECS vs OOP vs actors.** ECS favors data and batch processing; actors favor message passing; plain structs favor small games. ECS shines with many similar objects and systems - which is exactly a game.
- **When not to use it.** A ten-entity game does not need a framework. The concept - composition over inheritance - matters more than the machinery.

## Testing

`make test` runs `tests/ecs_test.c` against the real `ecs.c`:

- spawn returns a live handle
- destroy invalidates it
- a reused slot gets a new generation and the old handle dies
- double destroy changes nothing
- spawn stops at `ECS_MAX`
- component masks add and query correctly
- only entities with position and velocity move
- entities outside the bounds are culled, others survive

The reuse test is the important one: it proves old handles cannot touch new entities. Two more guard the data inside the slot: a recycled slot starts with zero health and no position, and an entity without a position is never culled.

## Common mistakes

- **Not bumping the generation on destroy.** Old handles control new entities.
- **Forgetting to zero the world on init.** Garbage generations and alive flags.
- **Comparing only the index.** The handle is index plus generation.
- **Checking `mask & want` instead of `(mask & want) == want`.** Any bit passes.
- **A full table that keeps spawning.** Check capacity.
- **Destroying during iteration without care.** Forward loops never revisit, but other patterns do.
- **Interleaving component data and hurting cache.** Know the layout cost.
- **Using ECS for a tiny game.** The idea matters more than the framework.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Hold the left button: the number of live entities rises until all slots are used, and then stops.
- Particles that leave the window free their slots, and the number falls again.
- `make test` passes, including a world that is filled with garbage before `world_init`.
- You can say what the generation is for: a handle to a dead entity must not reach the new one in the same slot.

## Exercises

1. Add a `COMP_SPRITE` component with a color and draw it in a render system.
2. Add a lifetime component and a system that destroys expired entities.
3. Store positions and velocities in separate arrays (SoA) and compare.
4. Add an archetype grouping by mask.
5. Serialize the world to a file with `0x17`'s format and load it back.
6. Add a query helper that returns matching handles into a list.
7. Spawn a particle on click and apply gravity in a system.
8. Profile 10,000 entities moving with `0x18`.

## Answers

1. Add the next bit to the component list and an array of colors to the world. The render system draws entities that have both `COMP_POS` and `COMP_SPRITE`, and skips the rest.
2. Store the seconds left. The system lowers them by `dt` and destroys the entity at 0. Destroying while you loop is safe here, because entities stay in their slots and only the slot's state changes.
3. Put all x values in one array, all y in the next, and so on. The movement loop then reads only what it needs, and the compiler can handle several numbers at once. Measure with many entities; with a few hundred you will not see it.
4. Keep entities with the same mask in the same block of memory. A system then picks whole blocks and needs no test per entity. The price: adding a component moves the entity to another block.
5. Write a version, the number of entities, and for each one its mask and data. Handles must be saved as slot and generation, or references between entities point to the wrong one after loading.
6. Pass the wanted mask, an array and its size, and return how many were found. Test `(mask & wanted) == wanted`, not `mask & wanted`: the second is true when only one of the components matches.
7. On a click spawn an entity with position and velocity. The gravity system adds `300 * dt` to the vertical velocity of every entity that has one. Run it before the movement system.
8. Raise the entity limit and time the movement system over 1,000 frames. Divide by the number of frames and entities to get nanoseconds per entity. Build with `-O2`; the numbers without it say little.

## What you learned

- ECS composes objects from entities, components and systems instead of inheritance.
- An entity is a handle: a slot index plus a generation.
- Generations make stale handles detectable, solving the ABA problem.
- A free list recycles slots, and a high-water mark tracks new ones.
- Component masks make "has all of these" a single bitwise test.
- Systems iterate matching entities and own behavior; the data stays plain.
- SoA and archetypes are the performance refinements of this simple model.

## Next

[Lesson 0x32 - Scene Graph](chapter-0x32-scene-graph.md): parent/child transforms and a hierarchy of objects.
