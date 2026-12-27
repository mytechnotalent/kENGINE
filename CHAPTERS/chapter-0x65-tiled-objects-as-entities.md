# Lesson 0x65 - Tiled Objects as Entities

> **Before you start:** [Lesson 0x64 - Entity Spawning](chapter-0x64-entity-spawning.md)
>
> **Goal:** turn Tiled custom properties into component data. Parse each object's `type`, cell, `hp` and `speed` (with defaults), spawn ECS entities carrying them, and let the velocity component move them. The property reader is tested; the demo spawns and animates the entities.
>
> **Files:** [`lessons/0x65-tiled-objects-as-entities/`](../lessons/0x65-tiled-objects-as-entities/)

By the end you will be able to explain how authored properties become components, why properties need defaults, how the same object data feeds both parsing and spawning, and where a prefab table would replace the hand-written mapping.

## What you need

- Lessons `0x61` (map loader), `0x64` (spawning) and `0x31` (ECS) finished
- `clang-format` for the format check

## Properties are the authoring interface

A map object carries a type and a bag of custom properties:

```json
{ "type": "enemy_imp", "x": 320, "y": 192,
  "properties": [ { "name": "hp", "value": 30 },
                  { "name": "speed", "value": 1.5 } ] }
```

The designer tunes gameplay data in the editor; the engine reads names it knows and ignores the rest. That contract - **named properties with defaults** - is what makes the data pipeline extendable: adding a `damage` property later touches no existing code.

## Reading properties

The `properties` array holds `{name, type, value}` objects. Lookup is a name match:

```c
static double prop_num(const json_t *j, const json_node_t *obj, const char *key,
                       double fallback) {
  const json_node_t *p = named(j, json_get(j, obj, "properties"), key);
  return number_of(json_get(j, p, "value"), fallback);
}
```

`named` returns the entry with that name, or `NULL`. Every JSON function accepts `NULL` and finds nothing in it, so three different situations end at the same fallback: the object has no `properties`, the property is missing, or its value is not a number.

## Cells and types

Object positions are pixels; divide by the map's `tilewidth` and round down to get cells - the same conversion as `0x61`. A `tilewidth` of 0 would mean dividing by zero, so `props_load` refuses a map whose tile size is below 1. The type string is copied into the record because JSON strings are slices into the document text (`0x1B`).

```c
static void fill_props(props_t *p, const json_t *j, const json_node_t *o,
                       double tile) {
  p->x = (int)floor(number_of(json_get(j, o, "x"), 0) / tile);
  p->y = (int)floor(number_of(json_get(j, o, "y"), 0) / tile);
  p->hp = (int)prop_num(j, o, "hp", 1);
  p->speed = (float)prop_num(j, o, "speed", 0);
}
```

Defaults: `hp = 1`, `speed = 0`. An object without properties is still a valid entity - a static decoration.

`read_thing` writes into the next free slot and only increments the count after the type was read successfully, so a malformed object leaves no hole. The `player_start` object is skipped as well: the player is not one of these entities, and `0x61` already turned it into the spawn.

## From properties to components

The world from `0x31` has position, velocity and health components. Spawning maps the parsed record into them:

```c
s->pos = (Vector2){(float)p->x + 0.5f, (float)p->y + 0.5f};
s->vel = (Vector2){p->speed, 0.0f};
s->hp = p->hp;
```

Then `system_move(&world, dt)` integrates velocity - the property becomes motion with no extra code. Health colors and sizes the dot. The map file now drives gameplay values, not only placement.

## Wrapping

Entities moving right would leave the window, so a small system wraps them:

```c
if (world.alive[i] && world.slots[i].pos.x * CELL > SCREEN_W)
  world.slots[i].pos.x = 0.0f;
```

A one-line wrap keeps the demo showing motion forever.

## The demo

Loads the sample map twice from the same text: `tiled_load` (`0x61`) gives the grid in the background and `props_load` the objects. It parses the properties - the imp has `hp 30, speed 1.5`, the shotgun `speed 0.5` - then spawns entities and moves them by their speeds. The imp is larger and red; the item is small and gold.

## New words

| Word | Meaning |
| --- | --- |
| custom property | named value authored in Tiled |
| default | value used when a property is absent |
| property schema | the set of names the engine understands |
| prefab | a named entity template |
| component mapping | properties to component fields |
| data-driven | behavior configured by data, not code |
| authored data | content produced in a tool |
| wrap | teleport across an edge |

## The code

```
src/
  main.c      <- entry point
  game.c      <- loads, spawns and animates
  game.h
  props.c     <- things with properties
  props.h
  tiledmap.c  <- the grid, reused from 0x61
  tiledmap.h
  ecs.c       <- entity world, reused from 0x31
  ecs.h
  json.c      <- JSON parser, reused from 0x1B
  json.h
  textfile.c  <- file reading, reused from 0x12
  textfile.h
assets/
  sample.json <- the map with properties
  tiles.png   <- the tiles it is painted with, for Tiled
tests/
  props_test.c <- load, defaults, missing layer, bad JSON, bad tile
                   size, edge cases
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
// src/props.h
#ifndef PROPS_H
#define PROPS_H

#include <stdbool.h>

// Maximum objects read.
#define PROPS_MAX 32
// Maximum type length including the terminator.
#define PROPS_TYPE 32

/**
 * @brief One object with its gameplay properties
 */
typedef struct {
  int x, y;              // Cell.
  char type[PROPS_TYPE]; // Copied type name.
  int hp;                // Health, default 1.
  float speed;           // Speed, default 0.
} props_t;

/**
 * @brief All objects from the things layer
 */
typedef struct {
  props_t items[PROPS_MAX]; // Objects.
  int count;                // Objects read.
} props_list_t;

/**
 * @brief Parse the things layer with its custom properties
 *
 * Missing hp and speed properties take defaults. The layer may be absent.
 * The player_start object is skipped, because the player is not one of these
 * entities.
 *
 * @param out list
 * @param json map text
 * @return false when the JSON does not parse or tilewidth is below 1
 */
bool props_load(props_list_t *out, const char *json);

#endif // PROPS_H
```

```c
// src/props.c
#include "props.h"
#include "json.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Largest number accepted from the file, far inside the range of an int.
#define NUM_LIMIT 1.0e9

/**
 * @brief Read a number, refusing infinite, not-a-number and huge values
 *
 * @param v node, or NULL
 * @param fallback value when absent or refused
 * @return number
 */
static double number_of(const json_node_t *v, double fallback) {
  double n = json_number(v, fallback);
  return n >= -NUM_LIMIT && n <= NUM_LIMIT ? n : fallback;
}

/**
 * @brief Whether an object's name equals a string
 *
 * @param j document
 * @param obj object node
 * @param want expected name
 * @return true on a match
 */
static bool name_is(const json_t *j, const json_node_t *obj, const char *want) {
  char buf[PROPS_TYPE];
  return json_string(json_get(j, obj, "name"), buf, sizeof(buf)) != NULL &&
         strcmp(buf, want) == 0;
}

/**
 * @brief First child of an array with a given name
 *
 * @param j document
 * @param arr array node, or NULL
 * @param name wanted name
 * @return child, or NULL
 */
static const json_node_t *named(const json_t *j, const json_node_t *arr,
                                const char *name) {
  for (int i = 0; i < json_child_count(j, arr); ++i)
    if (name_is(j, json_at(j, arr, i), name))
      return json_at(j, arr, i);
  return NULL;
}

/**
 * @brief Read a numeric custom property
 *
 * @param j document
 * @param obj object with a properties array
 * @param key property name
 * @param fallback value when absent
 * @return number
 */
static double prop_num(const json_t *j, const json_node_t *obj, const char *key,
                       double fallback) {
  const json_node_t *p = named(j, json_get(j, obj, "properties"), key);
  return number_of(json_get(j, p, "value"), fallback);
}

/**
 * @brief Copy a string member when it is present and not empty
 *
 * @param v node, or NULL
 * @param buf destination
 * @param cap capacity
 * @return true when copied
 */
static bool read_text(const json_node_t *v, char *buf, int cap) {
  return json_string(v, buf, cap) != NULL && buf[0] != '\0';
}

/**
 * @brief Copy an object's type, or its name when the type is empty
 *
 * @param j document
 * @param o object
 * @param buf destination
 * @param cap capacity
 * @return true when one was found
 */
static bool read_type(const json_t *j, const json_node_t *o, char *buf,
                      int cap) {
  return read_text(json_get(j, o, "type"), buf, cap) ||
         read_text(json_get(j, o, "name"), buf, cap);
}

/**
 * @brief Fill the cell and the property values of a record
 *
 * @param p record
 * @param j document
 * @param o object
 * @param tile tile size in pixels, above 0
 * @return none
 */
static void fill_props(props_t *p, const json_t *j, const json_node_t *o,
                       double tile) {
  p->x = (int)floor(number_of(json_get(j, o, "x"), 0) / tile);
  p->y = (int)floor(number_of(json_get(j, o, "y"), 0) / tile);
  p->hp = (int)prop_num(j, o, "hp", 1);
  p->speed = (float)prop_num(j, o, "speed", 0);
}

/**
 * @brief Read one object into the next slot, skipping the player start
 *
 * @param out list with a free slot
 * @param j document
 * @param o object
 * @param tile tile size in pixels, above 0
 * @return none
 */
static void read_thing(props_list_t *out, const json_t *j, const json_node_t *o,
                       double tile) {
  props_t *p = &out->items[out->count];
  bool named_type = read_type(j, o, p->type, sizeof(p->type));
  if (named_type && strcmp(p->type, "player_start") != 0)
    fill_props(p, j, o, tile), ++out->count;
}

/**
 * @brief Read objects until the array or the list ends
 *
 * @param out list
 * @param j document
 * @param objs objects array, or NULL
 * @param tile tile size in pixels, above 0
 * @return none
 */
static void read_all(props_list_t *out, const json_t *j,
                     const json_node_t *objs, double tile) {
  for (int i = 0; i < json_child_count(j, objs) && out->count < PROPS_MAX; ++i)
    read_thing(out, j, json_at(j, objs, i), tile);
}

// Document of the map being read.
static json_t doc;

/**
 * @brief Things array of the parsed map
 *
 * @param none
 * @return objects array, or NULL
 */
static const json_node_t *things_of(void) {
  const json_node_t *layers = json_get(&doc, json_root(&doc), "layers");
  return json_get(&doc, named(&doc, layers, "things"), "objects");
}

bool props_load(props_list_t *out, const char *json) {
  out->count = 0;
  bool parsed = json_parse(&doc, json);
  double tile = number_of(json_get(&doc, json_root(&doc), "tilewidth"), 0);
  if (parsed && tile >= 1)
    read_all(out, &doc, things_of(), tile);
  return parsed && tile >= 1;
}
```

```c
// src/game.c
#include "game.h"
#include "ecs.h"
#include "props.h"
#include "tiledmap.h"
#include "textfile.h"
#include "raylib.h"

// Map file, relative to the lesson folder.
#define MAP_PATH "assets/sample.json"
// Maximum file size.
#define TEXT_MAX 262144
// Cell size on screen.
#define CELL 40

// Map, its text, the properties and the world.
static tiled_map_t map;
static char text[TEXT_MAX];
static props_list_t things;
static world_t world;

/**
 * @brief Read the map file twice over: the grid, then the properties
 *
 * @param none
 * @return none
 */
static void load(void) {
  world_init(&world);
  if (file_read(MAP_PATH, text, sizeof(text)) < 0)
    text[0] = '\0';
  if (!tiled_load(&map, text) || !props_load(&things, text))
    TraceLog(LOG_ERROR, "%s: %s", MAP_PATH, tiled_error_name(map.error));
}

/**
 * @brief Copy properties into a slot
 *
 * @param s slot
 * @param p object
 * @return none
 */
static void set_slot(slot_t *s, const props_t *p) {
  s->pos = (Vector2){(float)p->x + 0.5f, (float)p->y + 0.5f};
  s->vel = (Vector2){p->speed, 0.0f};
  s->hp = p->hp;
}

/**
 * @brief Spawn one object as an entity
 *
 * @param p object
 * @return true when spawned
 */
static bool spawn_one(const props_t *p) {
  entity_t e = world_spawn(&world);
  if (e.index < 0 || !world_add(&world, e, COMP_POS | COMP_VEL | COMP_HP))
    return false;
  set_slot(world_get(&world, e), p);
  return true;
}

/**
 * @brief Spawn every parsed object
 *
 * @param none
 * @return none
 */
static void spawn_all(void) {
  for (int i = 0; i < things.count; ++i)
    spawn_one(&things.items[i]);
}

/**
 * @brief Wrap entities leaving the right edge
 *
 * @param none
 * @return none
 */
static void wrap_entities(void) {
  for (int i = 0; i < world.next; ++i)
    if (world.alive[i] && world.slots[i].pos.x * (float)CELL > (float)SCREEN_W)
      world.slots[i].pos.x = 0.0f;
}

/**
 * @brief Move and wrap the entities
 *
 * @param none
 * @return none
 */
static void update(void) {
  system_move(&world, GetFrameTime());
  wrap_entities();
}

/**
 * @brief Draw one entity as a disc sized by health
 *
 * @param s slot
 * @return none
 */
static void draw_disc(const slot_t *s) {
  float r = 5.0f + (float)s->hp * 0.2f;
  Color c = s->hp > 10 ? MAROON : GOLD;
  DrawCircle((int)(s->pos.x * (float)CELL), (int)(s->pos.y * (float)CELL), r,
             c);
}

/**
 * @brief Draw the entities, radius and color from their health
 *
 * @param none
 * @return none
 */
static void draw_entities(void) {
  for (int i = 0; i < world.next; ++i)
    if (world.alive[i])
      draw_disc(&world.slots[i]);
}

/**
 * @brief Draw the counters
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(
      TextFormat("objects %d   entities %d", things.count, world.live_count),
      10, 10, 16, DARKGRAY);
}

/**
 * @brief Draw the cells the entities move over
 *
 * @param none
 * @return none
 */
static void draw_map(void) {
  for (int y = 0; y < map.height; ++y)
    for (int x = 0; x < map.width; ++x)
      DrawRectangle(x * CELL, y * CELL, CELL - 1, CELL - 1,
                    map.cells[y * map.width + x] ? LIGHTGRAY : DARKGRAY);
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
    update();
    draw();
  }
}

/**
 * @brief Open the window and spawn the entities
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x65: Objects");
  load();
  spawn_all();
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
cd lessons/0x65-tiled-objects-as-entities
make run
```

The imp slides right faster than the shotgun because its `speed` property is larger, and it is drawn bigger because its `hp` is higher - all from the map file.

## Line by line

### `name_is`

Matches a name string against a target, used for layers and properties.

### `number_of`

Reads a number and refuses anything beyond plus or minus one billion, infinity included, because such a value can not be converted to an `int`.

### `named`

The first child of an array with a given name. It finds the `things` layer among the layers, and a property among the properties.

### `prop_num`

Find the property, read its value, or use the fallback.

### `read_type`

`type` first, then `name`. Tiled writes `"type": ""` when the author left the box empty, so `read_text` counts an empty text as missing.

### `fill_props`

Pixel to cell, then `hp` and `speed` with defaults. Four lines define the entire property schema of this demo.

### `read_thing`

Write into the next slot, only count on success. The slot-then-commit order means a malformed object leaves no gap.

### `read_all` and `things_of`

The walk over the objects. It stops at the end of the array or when the list is full. `things_of` finds the objects array of the parsed map.

### `props_load`

Parse into a static document, reset the count, read. Slices stay valid for the duration.

### `set_slot`, `spawn_one`, `spawn_all`

The ECS side: allocate, add components, fill position/velocity/health from the properties.

### `wrap_entities`, `update`

Motion from `system_move`, wrapping at the edge.

### `draw_entities`, `draw_hud`

Radius and color from health - a quick way to make properties visible.

## Under the hood

- **Property schemas.** The engine understands a set of names. Unknown properties are ignored, so the editor can carry more data than the engine uses - forward compatible by design.
- **Defaults matter.** Optional properties keep old maps working when new ones are added.
- **Prefab tables.** A production engine maps a type to a prefab struct (components, sprite, AI, defaults) instead of the `if` chains here. The properties override the prefab.
- **Authored versus code data.** Map properties are tuned by designers without recompiling - the whole point of the pipeline.
- **Validation.** `hp` could be negative or `speed` enormous; `0x63`'s validator is where such ranges belong.
- **Hot reload.** Re-reading the map on file change (`0x39`) updates entities live - the natural extension.
- **Type strings.** Matching on prefixes couples content to naming conventions; editor-defined enums or a registry would be stricter.
- **Component mapping.** One property to one field is simple; real prefabs need rules (sprite from type, AI from type, health from property).
- **Determinism.** Spawning in map order keeps entity handles stable.

## Testing

`make test` runs `tests/props_test.c` against the real `props.c`:

- two objects keep their type, cell (pixels divided by tile size) and properties
- missing properties take their defaults
- a map with no things layer is empty but valid
- invalid JSON is an error
- a tile size of 0, or none at all, is an error
- the player start is skipped, an empty type falls back to the name, and `x = -10` is cell -1

The pixel conversion and defaults tests are the ones that pin the pipeline's contract.

## Common mistakes

- **Forgetting the tile size division.**
- **No defaults.** Old maps lose entities when a property is added.
- **Storing the JSON slice for the type.** It dangles.
- **Counting a slot before the type was read.**
- **Ignoring a NULL properties array.**
- **Trusting types and ranges blindly.**
- **Assuming a thing layer always exists.**

## Checkpoint

Before moving on, check that you can say yes to each line:

- A big red dot and a small gold dot move to the right over the grid, and the red one is faster.
- The text says `objects 2   entities 2`, although the `things` layer has three objects.
- Set the imp's `speed` to 4 in `sample.json` and run again: nothing was recompiled, and the imp is faster. Set it back.
- `make test` passes.

## Exercises

1. Add a `damage` property and a component.
2. Map types to prefabs with a table instead of `if`s.
3. Validate property ranges with `0x63`.
4. Hot reload the map on change (`0x39`).
5. Render entities with rotation frames from `0x50`.
6. Add color and sprite properties.
7. Spawn lights from `light_` objects with a radius property.
8. Save modified entity state back to a map.

## Answers

1. Add `int damage` to `props_t`, read it with `prop_num(j, o, "damage", 0)` in `fill_props`, and add a field to `slot_t`. Old maps still load, because the default is 0.
2. A table row holds a type name and default values. Find the row by `strcmp`, copy its values, then let the object's own properties replace them.
3. After loading, check each record: `hp` from 1 to 1000 and `speed` from 0 to 20, for example. Report the cell of the object that breaks the rule.
4. Remember the file's modification time from `GetFileModTime`. When it changes, call `load` and `spawn_all` again; `world_init` in `load` removes the old entities.
5. Give each entity a facing angle and pick the frame with the function from `0x50`, using the angle between the facing and the direction to the camera.
6. Tiled writes colors as text such as `"#ffcc2222"`. Copy it with `json_string` and convert it with `strtoul(text + 1, NULL, 16)`. A sprite name is plain text.
7. Check the type for the prefix `light_`, read `radius` with a default of 3, and draw a circle with that radius in cells.
8. Write the map with `fprintf` and put each entity's `pos` times the tile size into `x` and `y`. Keep the other layers by copying their text from the original file.

## What you learned

- Custom properties are the authoring interface for gameplay data.
- Named lookups with defaults make the schema extendable and backward compatible.
- Object pixel positions become cells by dividing by the tile size.
- Type strings must be copied out of the JSON document.
- Writing into a slot and committing the count only on success keeps lists dense.
- Property values flow into ECS components, and existing systems then animate them.
- A prefab table is the next step beyond hand-written kind chains.

## Next

[Lesson 0x66 - Asset Packing](chapter-0x66-asset-packing.md): bundling art, maps and sounds into one file the game can read.
