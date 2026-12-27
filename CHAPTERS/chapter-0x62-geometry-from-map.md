# Lesson 0x62 - Geometry from Map

> **Before you start:** [Lesson 0x61 - Map Loader](chapter-0x61-map-loader.md)
>
> **Goal:** connect the loaded Tiled map to the sector mesh builder. Adapt the map into the sector view the span functions expect, generate flats and walls for every cell, and walk the result. The mesh the builder produces is tested by its vertex and triangle counts.
>
> **Files:** [`lessons/0x62-geometry-from-map/`](../lessons/0x62-geometry-from-map/)

Controls: `WASD` move, arrow keys look, `Esc` exits. Step onto the platform and into the low-ceiling sector.

By the end you will be able to explain how data becomes geometry, why an adapter view is needed, what each part of the level contributes to the vertex count, and how the collision rules read the same map.

## What you need

- Lessons `0x61` (map loader), `0x5B` (sector elevation) and `0x40` (mesh) finished
- `clang-format` for the format check

## The pipeline so far

```
Tiled JSON -> tiledmap_t -> ? -> mesh -> GPU
```

`0x61` produced `tiledmap_t`: cells, definitions, things, spawn. `0x5B` built geometry from a hard-coded `sectormap_t`. The missing piece is the adapter between them - this lesson.

```
tiled_map_t                    sectormap_t view
+------------------+          +------------------+
| cells[]          | -------> | cells[] (same)   |
| defs[] floor,ceil| convert  | defs[] floor,ceil|
| width, height    |          | width, height    |
+------------------+          +------------------+
                                     |
                          sector_lower / sector_upper
                                     |
                                  spans -> quads
```

## The adapter

`sectormap_t` (from `0x5B`) wants `const sector_t *defs`, where `sector_t` is `{float floor, float ceil;}`. The loaded map has `sector_def_t` - a *different struct type* that also carries a tag. C does not let you treat an array of one struct as an array of another, so the adapter converts:

```c
static sector_t converted[DEF_MAX];

static sectormap_t to_sectors(const tiled_map_t *map) {
  for (int i = 0; i < map->def_count; ++i)
    converted[i] = (sector_t){map->defs[i].floor, map->defs[i].ceil};
  return (sectormap_t){map->width, map->height, map->cells, converted,
                       map->def_count};
}
```

- `cells` is already `int[]`, so it is shared by pointer - the same data.
- `defs` is copied into a static buffer because the types differ and the view must outlive the call.
- The view borrows the map's cells and owns the converted heights.

This is the **adapter pattern**: one interface translated to another without touching either side. `0x5B`'s span functions do not know Tiled exists.

## The builder

Per open cell:

- a floor quad at its floor height,
- a ceiling quad at its ceiling height,
- for each of four edges, the lower and upper spans as wall quads.

All from the reused `sector_lower`/`sector_upper` (`0x5B`) and `quad_wall` (`0x41`), into the mesh builder (`0x40`). The builder is the same one `0x5B` used, now fed by file data.

## Counting vertices

The tests pin the arithmetic:

| Map | Flats | Walls | Vertices | Triangles |
| --- | --- | --- | --- | --- |
| 1x1, one sector | 2 | 4 | 24 | 12 |
| 2x1, same sector | 4 | 6 | 40 | 20 |
| 2x1, floor step | 4 | 6 + 2 steps | 48 | 24 |
| 2x1, ceiling step | 4 | 6 + 2 lintels | 48 | 24 |

Each flat is 4 vertices and 2 triangles; each wall quad the same. The shared edge between equal sectors produces nothing; a height difference produces a span from *each* side, so two quads. That doubling is the known inefficiency from `0x5B`, now visible in a number.

## The demo

Loads `assets/sample.json`, builds the mesh, and lets you walk it. The floor height and the step limit come from the loaded definitions:

```c
int id = cell_id(x, y);
if (!tiled_defined(&map, id))
  return false;
return map.defs[id].floor - floor_at(player) <= STEP;
```

One rule for walls (id 0), platforms (floor difference) and the low ceiling (which is only a ceiling, so it does not block the floor). The camera rides the floor.

The spawn is a cell, such as `(1, 1)`, and the corner of that cell is at `(1.0, 1.0)`. A player placed there would stand exactly on the line between four cells. `place_player` adds 0.5 to both numbers, so the walk starts in the middle, at `(1.5, 1.5)`.

## New words

| Word | Meaning |
| --- | --- |
| adapter | code translating one interface into another |
| view | a struct borrowing another's data |
| aliasing | two pointers to the same memory as different types |
| strict aliasing | the rule that such access is undefined |
| sector view | `sectormap_t` over the loaded map |
| vertex budget | how many vertices a level can hold |
| data-driven | geometry and rules coming from files |
| pipeline | the chain of stages from file to pixels |

## The code

```
src/
  main.c      <- entry point
  game.c      <- walking the generated level
  game.h
  levelmesh.c <- adapter and the mesh builder
  levelmesh.h
  tiledmap.c  <- Tiled loading, reused from 0x61
  tiledmap.h
  json.c      <- JSON parser, reused from 0x1B
  json.h
  sectors.c   <- heights and spans, reused from 0x5B
  mesh.c      <- mesh builder, reused from 0x40
  quad.c      <- quads, reused from 0x41
  camera3d.c  <- eye, reused from 0x1D
  textfile.c  <- file reading, reused from 0x12
assets/
  sample.json <- the map
  tiles.png   <- the tiles it is painted with, for Tiled
tests/
  levelmesh_test.c <- vertex and triangle counts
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
// src/levelmesh.h
#ifndef LEVELMESH_H
#define LEVELMESH_H

#include "mesh.h"
#include "tiledmap.h"

// World units per texture repeat.
#define LEVEL_TEX_SCALE 1.0f

/**
 * @brief Build the sector geometry of a loaded map
 *
 * @param m mesh, initialized and filled
 * @param map loaded map
 * @return none
 */
void build_level(mesh_t *m, const tiled_map_t *map);

#endif // LEVELMESH_H
```

```c
// src/levelmesh.c
#include "levelmesh.h"
#include "sectors.h"
#include "quad.h"

// Neighbor directions.
static const int DIRS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
// Sector view of the loaded map.
static sector_t converted[DEF_MAX];

/**
 * @brief Adapt the loaded map to the sector query type
 *
 * @param map loaded map
 * @return sector map view
 */
static sectormap_t to_sectors(const tiled_map_t *map) {
  for (int i = 0; i < map->def_count; ++i)
    converted[i] = (sector_t){map->defs[i].floor, map->defs[i].ceil};
  return (sectormap_t){map->width, map->height, map->cells, converted,
                       map->def_count};
}

/**
 * @brief Add one corner of a flat cell
 *
 * @param m mesh
 * @param x corner x
 * @param y corner y
 * @param h height
 * @param uv texture coordinate
 * @param c color
 * @return vertex index
 */
static int flat_vertex(mesh_t *m, int x, int y, float h, Vector2 uv, Color c) {
  return mesh_add_vertex(m, (Vector3){(float)x, h, (float)y}, uv, c);
}

/**
 * @brief Append one horizontal quad
 *
 * @param m mesh
 * @param x cell column
 * @param y cell row
 * @param h height
 * @param c color
 * @return none
 */
static void add_flat(mesh_t *m, int x, int y, float h, Color c) {
  int a = flat_vertex(m, x, y, h, (Vector2){0}, c);
  int b = flat_vertex(m, x + 1, y, h, (Vector2){1, 0}, c);
  int d = flat_vertex(m, x + 1, y + 1, h, (Vector2){1, 1}, c);
  int e = flat_vertex(m, x, y + 1, h, (Vector2){0, 1}, c);
  mesh_add_triangle(m, a, b, d), mesh_add_triangle(m, a, d, e);
}

/**
 * @brief Append a vertical quad
 *
 * @param m mesh
 * @param q corners
 * @param c color
 * @return none
 */
static void add_quad(mesh_t *m, const quad_t *q, Color c) {
  int a = mesh_add_vertex(m, q->corners[0], q->uvs[0], c);
  int b = mesh_add_vertex(m, q->corners[1], q->uvs[1], c);
  int d = mesh_add_vertex(m, q->corners[2], q->uvs[2], c);
  int e = mesh_add_vertex(m, q->corners[3], q->uvs[3], c);
  mesh_add_triangle(m, a, b, d), mesh_add_triangle(m, a, d, e);
}

/**
 * @brief Append a wall span between two floor points
 *
 * @param m mesh
 * @param a first floor point
 * @param b second floor point
 * @param sp span
 * @return none
 */
static void add_span(mesh_t *m, Vector2 a, Vector2 b, span_t sp) {
  if (sp.kind == SPAN_NONE)
    return;
  quad_t q = quad_wall(a, b, sp.top - sp.bottom, LEVEL_TEX_SCALE);
  for (int k = 0; k < 4; ++k)
    q.corners[k].y += sp.bottom;
  add_quad(m, &q, sp.kind == SPAN_CEIL ? DARKGRAY : GRAY);
}

/**
 * @brief Vertical edge segment
 *
 * @param x column
 * @param y row
 * @param dx step x
 * @param a first point
 * @param b second point
 * @return none
 */
static void edge_vertical(int x, int y, int dx, Vector2 *a, Vector2 *b) {
  float ex = (float)(x + (dx > 0));
  *a = (Vector2){ex, (float)y};
  *b = (Vector2){ex, (float)(y + 1)};
}

/**
 * @brief Horizontal edge segment
 *
 * @param x column
 * @param y row
 * @param dy step y
 * @param a first point
 * @param b second point
 * @return none
 */
static void edge_horizontal(int x, int y, int dy, Vector2 *a, Vector2 *b) {
  float ey = (float)(y + (dy > 0));
  *a = (Vector2){(float)x, ey};
  *b = (Vector2){(float)(x + 1), ey};
}

/**
 * @brief Edge between a cell and a neighbor
 *
 * @param x column
 * @param y row
 * @param dx step x
 * @param dy step y
 * @param a receives the first point
 * @param b receives the second point
 * @return none
 */
static void edge(int x, int y, int dx, int dy, Vector2 *a, Vector2 *b) {
  if (dx != 0)
    edge_vertical(x, y, dx, a, b);
  else
    edge_horizontal(x, y, dy, a, b);
}

/**
 * @brief Build the wall spans of one edge
 *
 * @param m mesh
 * @param sm sector view
 * @param x column
 * @param y row
 * @param d direction index
 * @return none
 */
static void build_edge(mesh_t *m, const sectormap_t *sm, int x, int y, int d) {
  Vector2 a, b;
  int dx = DIRS[d][0], dy = DIRS[d][1];
  edge(x, y, dx, dy, &a, &b);
  add_span(m, a, b, sector_lower(sm, x, y, dx, dy));
  add_span(m, a, b, sector_upper(sm, x, y, dx, dy));
}

/**
 * @brief Build one cell's flats and walls
 *
 * @param m mesh
 * @param sm sector view
 * @param x column
 * @param y row
 * @return none
 */
static void build_cell(mesh_t *m, const sectormap_t *sm, int x, int y) {
  sector_t s = sector_get(sm, sector_id(sm, x, y));
  add_flat(m, x, y, s.floor, LIGHTGRAY);
  add_flat(m, x, y, s.ceil, DARKGRAY);
  for (int d = 0; d < 4; ++d)
    build_edge(m, sm, x, y, d);
}

void build_level(mesh_t *m, const tiled_map_t *map) {
  sectormap_t sm = to_sectors(map);
  mesh_init(m);
  for (int y = 0; y < sm.height; ++y)
    for (int x = 0; x < sm.width; ++x)
      if (sector_id(&sm, x, y) != 0)
        build_cell(m, &sm, x, y);
}
```

```c
// src/game.c
#include "game.h"
#include "camera3d.h"
#include "levelmesh.h"
#include "mesh.h"
#include "tiledmap.h"
#include "textfile.h"
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>
#include <stddef.h>

// Map file, relative to the lesson folder.
#define MAP_PATH "assets/sample.json"
// Maximum file size.
#define TEXT_MAX 262144
// Eye height above the floor.
#define EYE 1.6f
// Maximum step up.
#define STEP 1.1f
// Player speed and turn speed.
#define SPEED 4.0f
#define TURN 2.0f
// Field of view in degrees.
#define FOVY 60.0f

// Loaded map and its text.
static tiled_map_t map;
static char text[TEXT_MAX];
// CPU mesh of the level.
static mesh_t cpu;
// GPU mesh and material.
static Mesh gpu;
static Material material;
// Checker texture.
static Texture2D tex;
// GPU arrays, kept alive while the mesh lives.
static float verts[MESH_MAX_VERTS * 3];
static float uvs[MESH_MAX_VERTS * 2];
static unsigned char colors[MESH_MAX_VERTS * 4];
// Camera and player.
static cam_t cam;
static Vector2 player;

/**
 * @brief Sector id at a cell
 *
 * @param x column
 * @param y row
 * @return id, 0 outside
 */
static int cell_id(int x, int y) {
  if (x < 0 || y < 0 || x >= map.width || y >= map.height)
    return 0;
  return map.cells[y * map.width + x];
}

/**
 * @brief Floor height under a position
 *
 * @param p position
 * @return floor height
 */
static float floor_at(Vector2 p) {
  int id = cell_id((int)floorf(p.x), (int)floorf(p.y));
  return tiled_defined(&map, id) ? map.defs[id].floor : 0.0f;
}

/**
 * @brief Whether a cell can be entered from here
 *
 * @param x column
 * @param y row
 * @return true when open and not too high
 */
static bool can_walk(int x, int y) {
  int id = cell_id(x, y);
  if (!tiled_defined(&map, id))
    return false;
  return map.defs[id].floor - floor_at(player) <= STEP;
}

/**
 * @brief Take one step if the destination is free
 *
 * @param step change along one axis
 * @return none
 */
static void try_move(Vector2 step) {
  Vector2 t = {player.x + step.x, player.y + step.y};
  if (can_walk((int)floorf(t.x), (int)floorf(t.y)))
    player = t;
}

/**
 * @brief Move and strafe with WASD
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void move_player(float dt) {
  float m = (float)(IsKeyDown(KEY_W) - IsKeyDown(KEY_S)) * SPEED * dt;
  float s = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)) * SPEED * dt;
  Vector2 f = {sinf(cam.yaw), -cosf(cam.yaw)};
  try_move((Vector2){f.x * m - f.y * s, 0.0f});
  try_move((Vector2){0.0f, f.y * m + f.x * s});
}

/**
 * @brief Advance camera and player
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update(float dt) {
  float turn = TURN * dt;
  cam_turn(&cam, ((float)IsKeyDown(KEY_RIGHT) - IsKeyDown(KEY_LEFT)) * turn,
           ((float)IsKeyDown(KEY_UP) - IsKeyDown(KEY_DOWN)) * turn);
  move_player(dt);
  cam.pos = (Vector3){player.x, floor_at(player) + EYE, player.y};
}

/**
 * @brief Copy one CPU vertex into the GPU arrays
 *
 * @param i vertex index
 * @return none
 */
static void fill_vertex(int i) {
  vertex_t *v = &cpu.verts[i];
  verts[i * 3] = v->pos.x, verts[i * 3 + 1] = v->pos.y,
            verts[i * 3 + 2] = v->pos.z;
  uvs[i * 2] = v->uv.x, uvs[i * 2 + 1] = v->uv.y;
  colors[i * 4] = v->color.r, colors[i * 4 + 1] = v->color.g;
  colors[i * 4 + 2] = v->color.b, colors[i * 4 + 3] = v->color.a;
}

/**
 * @brief GPU mesh view over the CPU buffers
 *
 * @param none
 * @return mesh description
 */
static Mesh gpu_mesh(void) {
  return (Mesh){.vertexCount = cpu.vcount,
                .triangleCount = mesh_triangles(&cpu),
                .vertices = verts,
                .texcoords = uvs,
                .colors = colors,
                .indices = cpu.idx};
}

/**
 * @brief Upload the CPU mesh to the GPU
 *
 * @param none
 * @return none
 */
static void upload(void) {
  for (int i = 0; i < cpu.vcount; ++i)
    fill_vertex(i);
  gpu = gpu_mesh();
  UploadMesh(&gpu, false);
}

/**
 * @brief Checker texture for the level
 *
 * @param none
 * @return texture
 */
static Texture2D make_checker(void) {
  Image img = GenImageChecked(64, 64, 8, 8, LIGHTGRAY, GRAY);
  Texture2D t = LoadTextureFromImage(img);
  UnloadImage(img);
  return t;
}

/**
 * @brief Draw the level
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  BeginMode3D(cam_view(&cam, FOVY));
  rlDisableBackfaceCulling();
  DrawMesh(gpu, material, MatrixIdentity());
  rlEnableBackfaceCulling();
  EndMode3D();
}

/**
 * @brief Draw the controls, or why there is no level
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText("WASD move   arrows look   Esc quit", 10, 10, 16, GRAY);
  if (map.error != TILED_OK)
    DrawText(tiled_error_name(map.error), 10, 40, 20, MAROON);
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
  draw_world();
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
    update(GetFrameTime());
    draw();
  }
}

/**
 * @brief Load the checker material
 *
 * @param none
 * @return none
 */
static void load_material(void) {
  tex = make_checker();
  material = LoadMaterialDefault();
  SetMaterialTexture(&material, MATERIAL_MAP_DIFFUSE, tex);
}

/**
 * @brief Place the player and the camera in the middle of the spawn cell
 *
 * @param none
 * @return none
 */
static void place_player(void) {
  player = Vector2AddValue(map.spawn, 0.5f);
  cam = (cam_t){{player.x, EYE, player.y}, 0.0f, 0.0f};
}

/**
 * @brief Read and parse the map, logging a failure
 *
 * @param none
 * @return none
 */
static void read_map(void) {
  if (file_read(MAP_PATH, text, sizeof(text)) < 0)
    text[0] = '\0';
  if (!tiled_load(&map, text))
    TraceLog(LOG_ERROR, "%s: %s", MAP_PATH, tiled_error_name(map.error));
}

/**
 * @brief Open the window and build the level
 *
 * @param none
 * @return none
 */
static void load(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x62: Geometry");
  read_map();
  build_level(&cpu, &map);
  upload();
  load_material();
  place_player();
}

/**
 * @brief Free a mesh whose CPU arrays are static
 *
 * UnloadMesh calls free on every array pointer. Static arrays must never be
 * freed, so the pointers are cleared first in this local copy.
 *
 * @param m mesh, passed by value
 * @return none
 */
static void mesh_release(Mesh m) {
  m.vertices = NULL, m.texcoords = NULL, m.normals = NULL;
  m.colors = NULL, m.indices = NULL;
  UnloadMesh(m);
}

/**
 * @brief Free the mesh, material, texture and window
 *
 * @param none
 * @return none
 */
static void unload(void) {
  mesh_release(gpu);
  UnloadMaterial(material);
  UnloadTexture(tex);
  CloseWindow();
}

int game_run(void) {
  load();
  SetTargetFPS(60);
  loop();
  unload();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x62-geometry-from-map
make run
```

The level is exactly the data in `sample.json` - walls, a platform, a low ceiling - and you can walk it.

## Line by line

### `to_sectors`

Creates the `sectormap_t` view. Cells are shared by pointer; definitions are converted into a static array because the types differ. The returned view borrows the map and owns the heights.

### `add_flat`, `add_quad`, `add_span`, `edge`, `build_edge`, `build_cell`

The builder from `0x5B`, unchanged in spirit: flats at heights, spans between them, four edges per cell.

### `build_level`

The adapter once, then every open cell. The entry point the game calls.

### The game

`cell_id`, `floor_at` and `can_walk` read the loaded map directly for movement, while `build_level` reads it for geometry - one data source, two consumers, the `0x5F` milestone idea with Tiled data.

`update` turns, moves with step limits and pins the camera to the floor. The right arrow adds to `yaw` and the up arrow adds to `pitch`, so the view turns the way the arrow points.

`move_player` needs the direction the camera looks, on the floor. At yaw 0 the camera looks along -z, so forward is `{sinf(yaw), -cosf(yaw)}` = `(0, -1)`. Turn a quarter to the right, yaw = 1.57, and forward becomes `(1, 0)`. The direction to the right is forward turned by a quarter: `(-f.y, f.x)`. That is why `W` uses `f` and `D` uses `-f.y` and `f.x`.

`try_move` takes one step at a time, first along x and then along y. Each step asks `can_walk` about the cell it would end in. When x is blocked by a wall, the y step still happens, so the player slides along the wall instead of sticking to it.

`mesh_release` empties the pointers in the `Mesh` before `UnloadMesh`. raylib frees those arrays with `free`, but ours are `static` and were never allocated; freeing them would stop the program with an error on exit. `upload` and `draw_world` put the mesh on the GPU.

## Under the hood

- **Adapters and views.** Translating one interface to another without modifying either is how large codebases compose modules. The static buffer is the cost of a C view that cannot alias.
- **Aliasing.** Even two structs with exactly the same fields may not be read through each other's pointer in C. Here the sizes differ as well: `sector_def_t` has a third field, so the second entry would be read from the wrong place. The copy is the fix.
- **Single source of truth.** Geometry and collision both read `map`; they cannot disagree about a floor height.
- **Mesh capacity.** `MESH_MAX_VERTS` bounds the level. The 8x6 sample needs 784 of its 1024 vertices, so a much larger map would lose geometry without a message; merging shared vertices and emitting each edge once would roughly halve it (`0x5B`).
- **Data-driven engines.** The map file now controls the level - the goal of the whole pipeline. Adding a room means editing JSON, not C.
- **What remains.** Textures and materials per surface, lights from properties, doors, entities - each a later lesson.

## Testing

`make test` runs `tests/levelmesh_test.c` against the real `levelmesh.c`:

- one cell: 24 vertices, 12 triangles (2 flats + 4 walls)
- two equal cells: 40 vertices, 20 triangles (4 flats + 6 walls; the shared edge adds nothing)
- a floor step: 48 and 24 (two extra step quads, one from each side)
- a ceiling step: the same counts from two lintel quads

The step test is the one that proves the span logic reached the adapter correctly: the doubling from both sides shows up as exactly eight more vertices.

## Common Mistakes

- **Aliasing the two definition types.** Undefined behavior; convert.
- **A view pointing at a temporary.** The converted array must outlive the build.
- **Forgetting ceilings.** The sky shows through.
- **Mixed winding with culling on.** Faces vanish; disable or wind consistently.
- **Mesh overflow.** Silent missing geometry.
- **Geometry and collision reading different data.**
- **No step limit.** Climbing walls.
- **Starting on a cell corner.** Add half a cell to the spawn.
- **Mixing up forward and right.** Check at yaw 0: `W` must lower z.
- **Reusing the static view from two threads.**

## Checkpoint

Before moving on, check that you can say yes to each line:

- `W` moves toward the middle of the screen, and `D` moves to the right.
- You start in the middle of a cell, on the raised floor, and the edge of the map is one step lower.
- Change `"floor"` of sector 2 in `sample.json` from 1 to 2 and run again: from the edge you can no longer step up. Change it back.
- You can explain why a floor step between two cells adds 8 vertices.
- `make test` passes, and `Esc` closes the program without an error.

## Exercises

1. Merge duplicate vertices before upload.
2. Emit each edge once with correct winding.
3. Texture walls and flats separately.
4. Read light levels from a map property and tint the vertices.
5. Spawn the things as entities.
6. Add door sectors from the map.
7. Convert the level to the 3D milestone's renderer.
8. Compare the vertex count with the mesh built by hand in `0x5B`.

## Answers

1. For each new vertex, search the ones already stored for the same position, UV and color, and reuse that index. Two floor quads side by side then need 6 vertices instead of 8, once their UVs come from the world position.
2. Look only at the neighbors to the right and below, plus the left and top edges of the map. Compare the two floors to decide which side the quad faces, and order its corners counter-clockwise as seen from there. Culling can then stay on.
3. Build two meshes, one with the flats and one with the walls, and draw each with its own material.
4. Add a `light` property to the sector objects, read it like `floor`, and multiply the vertex color by it: a light of 0.5 turns 200 into 100.
5. Call `DrawBillboard` or `DrawCube` at `(x + 0.5, floor, y + 0.5)` for every thing. Lesson `0x64` turns them into real entities.
6. Give the door sector a tag, start it with its ceiling at floor height, and rebuild the mesh whenever the ceiling moves. Lesson `0x6A` does the timing.
7. Replace the hard-coded map of `0x5F` with `tiled_load` and `build_level`; its lighting and fog work on the finished mesh.
8. Print `cpu.vcount` in both programs. Per cell the counts follow the same rule: 8 for the two flats, 4 for each wall, 8 for each step.

## What you learned

- Geometry can be generated entirely from loaded map data.
- An adapter view translates between struct types without modifying either.
- Shared cell arrays, converted definition arrays, and the lifetime of each.
- Span logic from a previous lesson applies unchanged to the new data source.
- Vertex counts follow the arithmetic: 4 vertices and 2 triangles per flat or wall quad, doubled spans at height differences.
- Geometry and collision consuming one map keeps them consistent.

## Next

[Lesson 0x63 - Map Validation](chapter-0x63-map-validation.md): checking a map before the engine trusts it.
