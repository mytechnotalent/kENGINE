# Lesson 0x64 - Entity Spawning

> **Before you start:** [Lesson 0x63 - Map Validation](chapter-0x63-map-validation.md)
>
> **Goal:** turn map objects into live entities. Classify a thing's type by prefix, give each kind a component mask, spawn it into the ECS at its cell, and fill its data. The classification and spawn conversion are tested; the demo draws the result over the map.
>
> **Files:** [`lessons/0x64-entity-spawning/`](../lessons/0x64-entity-spawning/)

By the end you will be able to explain how a data pipeline feeds an ECS, how type names become archetypes, why cells become continuous positions, and how spawn capacity is handled.

## What you need

- Lessons `0x61` (map loader), `0x63` (validation) and `0x31` (ECS) finished
- `clang-format` for the format check

## From map objects to entities

`0x61` produced things: a type name and a cell. `0x31` produced an ECS: entities are handles, components are data in slots. This lesson is the bridge:

```
thing_t { x, y, type }  ->  entity_t + components at (x+0.5, y+0.5)
```

A map is static data; an entity is a live, mutable object that systems can move, damage and destroy. Spawning is the moment one becomes the other.

## Type names as archetypes

Tiled objects carry a `type` string. A prefix convention maps it to a kind:

```c
static const char *PREFIXES[] = {"enemy_", "item_", "light_"};
static const thing_kind_t PREFIX_KINDS[] = {KIND_ENEMY, KIND_ITEM, KIND_LIGHT};

for (int i = 0; i < 3; ++i)
  if (strncmp(type, PREFIXES[i], strlen(PREFIXES[i])) == 0)
    return PREFIX_KINDS[i];
return KIND_UNKNOWN;
```

`enemy_imp` and `enemy_demon` share a kind - the suffix names the specific creature, handled later by a table. `player_start` is unknown because the spawn is not an entity; it was consumed by the loader.

Each kind maps to the components it needs:

```c
unsigned kind_mask(thing_kind_t k) {
  if (k == KIND_ENEMY)
    return COMP_POS | COMP_HP;
  return COMP_POS;
}
```

Enemies have health; items and lights only a position. That mapping *is* the archetype table in miniature - a data-driven way to describe entity types.

## Spawning

```c
static bool spawn_one(world_t *w, const thing_t *t) {
  thing_kind_t k = thing_kind(t->type);
  entity_t e = k == KIND_UNKNOWN ? (entity_t){.index = -1} : add_entity(w, k);
  if (e.index < 0)
    return false;
  fill_slot(w, e, t, k);
  return true;
}
```

- Unknown types are skipped - a modder adding `decor_chair` does not break the level.
- `world_spawn` returns `{-1,-1}` when full, and `world_add` fails on a stale handle - `add_entity` checks both and answers with index -1.
- `fill_slot` sets the position and health.

```c
s->pos = (Vector2){(float)t->x + 0.5f, (float)t->y + 0.5f};
s->hp = k == KIND_ENEMY ? ENEMY_HP : 0;
```

The `+ 0.5` is the cell center: the map grid is integer cells, but entities live in continuous space, and a dot at the corner of a cell would look and collide wrong.

`spawn_things` loops the map's things and counts successes. The return value is how many actually spawned - possibly fewer than the map holds if the world filled up.

## Determinism

Spawning in map order means the same map produces the same entities with the same handles every run - important for replays and tests. A randomized spawn order would make both flaky.

## The demo

Loads the sample map, spawns its things, and draws the grid with entities on top: enemies (health > 0) red, items and lights gold. The HUD shows live entities and the high-water slot index.

## New words

| Word | Meaning |
| --- | --- |
| spawning | creating live entities from data |
| archetype | a set of components defining a kind of entity |
| prefab | a template entity description |
| component mask | bits for the components an entity has |
| handle | entity index plus generation (`0x31`) |
| thing kind | classification of a map object |
| cell center | cell coordinate plus 0.5 |
| despawn | destroying an entity |
| pooling | reusing entities instead of creating |

## The code

```
src/
  main.c      <- entry point
  game.c      <- loads, spawns and draws
  game.h
  entities.c  <- kind classification and spawning
  entities.h
  ecs.c       <- entity world, reused from 0x31
  ecs.h
  tiledmap.c  <- Tiled loading, reused from 0x61
  tiledmap.h
  json.c      <- JSON parser, reused from 0x1B
  json.h
  textfile.c  <- file reading, reused from 0x12
assets/
  sample.json <- the map
  tiles.png   <- the tiles it is painted with, for Tiled
tests/
  entities_test.c <- kinds, masks, spawn, data, capacity, names
```

The reused modules are identical to their lessons and are not repeated here.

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
// src/entities.h
#ifndef ENTITIES_H
#define ENTITIES_H

#include "ecs.h"
#include "tiledmap.h"

// Hit points given to spawned enemies.
#define ENEMY_HP 20

/**
 * @brief Kinds of thing
 */
typedef enum {
  KIND_UNKNOWN, // Not spawnable.
  KIND_ENEMY,   // enemy_ prefix.
  KIND_ITEM,    // item_ prefix.
  KIND_LIGHT,   // light_ prefix.
  KIND_COUNT,   // Number of kinds.
} thing_kind_t;

/**
 * @brief Classify a thing type by its prefix
 *
 * @param type type string, may be NULL
 * @return kind
 */
thing_kind_t thing_kind(const char *type);

/**
 * @brief Component mask for a kind
 *
 * @param k kind
 * @return mask
 */
unsigned kind_mask(thing_kind_t k);

/**
 * @brief Spawn every recognizable thing as an entity
 *
 * Enemies get position and health, items and lights get position.
 *
 * @param w world
 * @param m map
 * @return number spawned
 */
int spawn_things(world_t *w, const tiled_map_t *m);

/**
 * @brief Display name of a kind
 *
 * @param k kind
 * @return name, or "?" when out of range
 */
const char *thing_kind_name(thing_kind_t k);

#endif // ENTITIES_H
```

```c
// src/entities.c
#include "entities.h"
#include <stddef.h>
#include <string.h>

// Names by kind.
static const char *NAMES[] = {"unknown", "enemy", "item", "light"};

// Prefixes by kind, in order.
static const char *PREFIXES[] = {"enemy_", "item_", "light_"};
static const thing_kind_t PREFIX_KINDS[] = {KIND_ENEMY, KIND_ITEM, KIND_LIGHT};

thing_kind_t thing_kind(const char *type) {
  if (type == NULL)
    return KIND_UNKNOWN;
  for (int i = 0; i < 3; ++i)
    if (strncmp(type, PREFIXES[i], strlen(PREFIXES[i])) == 0)
      return PREFIX_KINDS[i];
  return KIND_UNKNOWN;
}

unsigned kind_mask(thing_kind_t k) {
  if (k == KIND_ENEMY)
    return COMP_POS | COMP_HP;
  return COMP_POS;
}

/**
 * @brief Fill the spawned entity's data
 *
 * @param w world
 * @param e entity
 * @param t thing
 * @param k kind
 * @return none
 */
static void fill_slot(world_t *w, entity_t e, const thing_t *t,
                      thing_kind_t k) {
  slot_t *s = world_get(w, e);
  s->pos = (Vector2){(float)t->x + 0.5f, (float)t->y + 0.5f};
  s->hp = k == KIND_ENEMY ? ENEMY_HP : 0;
}

/**
 * @brief Spawn and register an entity for a kind
 *
 * @param w world
 * @param k kind
 * @return entity, index -1 when it does not fit
 */
static entity_t add_entity(world_t *w, thing_kind_t k) {
  entity_t e = world_spawn(w);
  if (e.index < 0 || !world_add(w, e, kind_mask(k)))
    return (entity_t){.index = -1};
  return e;
}

/**
 * @brief Spawn one thing
 *
 * @param w world
 * @param t thing
 * @return true when spawned
 */
static bool spawn_one(world_t *w, const thing_t *t) {
  thing_kind_t k = thing_kind(t->type);
  entity_t e = k == KIND_UNKNOWN ? (entity_t){.index = -1} : add_entity(w, k);
  if (e.index < 0)
    return false;
  fill_slot(w, e, t, k);
  return true;
}

int spawn_things(world_t *w, const tiled_map_t *m) {
  int n = 0;
  for (int i = 0; i < m->thing_count; ++i)
    n += spawn_one(w, &m->things[i]);
  return n;
}

const char *thing_kind_name(thing_kind_t k) {
  if (k < 0 || k >= KIND_COUNT)
    return "?";
  return NAMES[k];
}
```

```c
// src/game.c
#include "game.h"
#include "ecs.h"
#include "entities.h"
#include "tiledmap.h"
#include "textfile.h"
#include "raylib.h"

// Map file, relative to the lesson folder.
#define MAP_PATH "assets/sample.json"
// Maximum file size.
#define TEXT_MAX 262144
// Cell size on screen.
#define CELL 40

// Map, text and world.
static tiled_map_t map;
static char text[TEXT_MAX];
static world_t world;

/**
 * @brief Read the map file and log why it cannot be used
 *
 * @param none
 * @return true when the map is loaded
 */
static bool load_map(void) {
  if (file_read(MAP_PATH, text, sizeof(text)) < 0)
    text[0] = '\0';
  if (tiled_load(&map, text))
    return true;
  TraceLog(LOG_ERROR, "%s: %s", MAP_PATH, tiled_error_name(map.error));
  return false;
}

/**
 * @brief Load the map and spawn its things
 *
 * @param none
 * @return none
 */
static void load(void) {
  world_init(&world);
  if (load_map())
    spawn_things(&world, &map);
}

/**
 * @brief Draw the cells of a loaded map
 *
 * @param none
 * @return none
 */
static void draw_map(void) {
  for (int y = 0; y < map.height; ++y)
    for (int x = 0; x < map.width; ++x)
      DrawRectangle(x * CELL, y * CELL, CELL, CELL,
                    map.cells[y * map.width + x] ? SKYBLUE : DARKGRAY);
}

/**
 * @brief Draw the live entities, enemies red and the rest gold
 *
 * @param none
 * @return none
 */
static void draw_entities(void) {
  for (int i = 0; i < world.next; ++i)
    if (world.alive[i])
      DrawCircle((int)(world.slots[i].pos.x * (float)CELL),
                 (int)(world.slots[i].pos.y * (float)CELL), 8.0f,
                 world.slots[i].hp > 0 ? MAROON : GOLD);
}

/**
 * @brief Draw the entity counters
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("entities %d   next %d", world.live_count, world.next),
           10, 10, 16, DARKGRAY);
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
  draw_map();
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
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x64: Spawning");
  load();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x64-entity-spawning
make run
```

The entity dots sit over the grid - red where the map placed enemies, gold for items.

## Line by line

### `thing_kind`

Prefix matching with `strncmp`, which compares only the first letters: as many as the prefix has. The table holds the prefixes, and the table below it the kind for each. `NULL` is unknown, and the fallthrough is unknown - forgiving by design.

### `kind_mask`

The archetype table: enemies need position and health, others only position. Adding a new kind means one branch (or a table row).

### `fill_slot`

Cell center to continuous position, health by kind. `world_get` is safe here because the handle came from a successful `world_add`.

### `add_entity` and `spawn_one`

`add_entity` takes a slot from the world and adds the components, and returns index -1 when either fails. `spawn_one` classifies the thing, skips unknown kinds and fills the slot of the new entity.

### `spawn_things`

Loop and count. The count is the honest answer - the world may be full.

### `thing_kind_name`

Table lookup with a bounds check for the HUD and debug output.

### The game

`load_map` reads the file and logs the reason when it is refused. In that case nothing is spawned and the window stays empty. Otherwise the game spawns the things and draws cells and entity dots. Enemies are identified by `hp > 0` for coloring - a shortcut the chapter notes (a real engine would store a kind or a sprite component).

## Under the hood

- **Archetype tables.** A production ECS groups entities by their component set; `kind_mask` is the data that would drive that grouping.
- **Prefabs.** A prefab is a named template - components and default values - and spawning is "instantiate prefab at position". Our kind mapping is a tiny prefab table.
- **Spawn functions per type.** Some entities need callbacks (load a model, attach AI). A table of `spawn_fn` per kind is the natural extension.
- **Determinism.** Map order gives stable handles; randomizing would break replays.
- **Despawning.** Removing an entity bumps its generation, so stale handles fail (`0x31`). Items picked up, enemies killed.
- **Pooling.** Reusing entities instead of allocating is what the free list already does.
- **Cell centers.** Grid data is discrete; entity positions continuous. The half-cell offset aligns them.
- **Validation first.** `0x63` checked the map; spawning can trust its types and positions. Spawning an unvalidated map would need the same checks here.
- **Layering.** `tiledmap` knows files, `entities` knows the mapping, `ecs` knows storage - each replaceable.

## Testing

`make test` runs `tests/entities_test.c` against the real `entities.c` (with the real ECS):

- prefixes classify, unknown and NULL are safe
- enemy masks include health, item masks do not
- only recognizable things spawn (3 of 4), and the world holds them
- the first entity has position `(1.5, 1.5)` and `ENEMY_HP`, the item has 0
- a full world spawns nothing
- kind names are bounded

The capacity test is the important one: it proves the failure path returns instead of corrupting.

## Common mistakes

- **Spawning the player as an entity when the loader already made it a spawn point.**
- **Not checking `world_spawn` for -1.**
- **Using the cell corner instead of the center.**
- **Trusting an unvalidated map.**
- **Random spawn order.** Nondeterministic handles.
- **Leaking entities when a spawn fails halfway.**
- **Case-sensitive prefixes surprising content authors.**
- **Assuming the return count equals the thing count.**

## Checkpoint

Before moving on, check that you can say yes to each line:

- The window shows one red dot and one gold dot, and the text says `entities 2`.
- Change `enemy_imp` in `sample.json` to `demon_imp` and run again: one entity is left, because no prefix matches. Change it back.
- You can say where the entity for a thing in cell (5, 3) stands: at `(5.5, 3.5)`.
- `make test` passes.

## Exercises

1. Add a `decor_` kind that spawns without any component but position.
2. Store the kind in the entity (a component) and color by it.
3. Add per-kind prefabs with speed and sprite fields.
4. Despawn items when the player walks over them.
5. Spawn from a second map and merge the worlds.
6. Add a spawn callback table per kind.
7. Record the entity handles and replay the spawn.
8. Validate the map with `0x63` before spawning and refuse if invalid.

## Answers

1. Add `KIND_DECOR` to the enum, to `NAMES` and to the two prefix tables, and raise the loop limit to 4. `kind_mask` already gives it only a position.
2. Add an `int kind` to `slot_t` and set it in `fill_slot`. `draw_entities` then picks the color from a table instead of looking at the health.
3. Make a struct with `hp`, `speed` and `sprite`, and a table with one entry per type name. `fill_slot` copies the entry whose name matches.
4. Each frame, check every item: when its distance to the player is below 0.6, call `world_destroy` with its handle and add it to the inventory.
5. Load the second map into another `tiled_map_t` and call `spawn_things` again with the same world. Add the width of the first map to each `x` to put them side by side.
6. Declare `typedef void (*spawn_fn_t)(world_t *, entity_t);` and a table indexed by kind. Call the entry after `fill_slot` when it is not `NULL`.
7. Store the handles in an array while spawning, reset the world, spawn again and compare index and generation. They match, because the map order is the same.
8. Call `validate_map` after `tiled_load` and return `false` from `load_map` when `report_ok` says no. Add `validate.c` to `src/`; the Makefile picks it up.

## What you learned

- Spawning is the bridge from static map data to live entities.
- Type prefixes classify things into kinds, and kinds map to component masks - archetypes in miniature.
- Unknown things are skipped, keeping the pipeline forgiving.
- Cell coordinates become continuous positions at the cell center.
- Spawn failures (a full world, a stale handle) are checked and counted.
- Deterministic spawn order matters for replays and tests.
- Data, mapping and storage stay in separate modules.

## Next

[Lesson 0x65 - Tiled Objects as Entities](chapter-0x65-tiled-objects-as-entities.md): object properties becoming components.
